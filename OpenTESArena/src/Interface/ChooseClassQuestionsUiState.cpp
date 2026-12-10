#include <numeric>

#include "components/utilities/String.h"

#include "CharacterCreationUiMVC.h"
#include "ChooseClassQuestionsUiState.h"
#include "ChooseClassUiState.h"
#include "ChooseNameUiState.h"
#include "CommonUiMVC.h"
#include "../Assets/ArenaSoundName.h"
#include "../Assets/ArenaTextureName.h"
#include "../Assets/BinaryAssetLibrary.h"
#include "../Assets/TextAssetLibrary.h"
#include "../Game/Game.h"
#include "../Input/InputActionMapName.h"
#include "../Input/InputActionName.h"
#include "../Math/RandomUtils.h"
#include "../Stats/CharacterClassLibrary.h"

namespace
{
	static constexpr const char ContextName_InitialPopUp[] = "ChooseClassQuestions_InitialPopUp";
	static constexpr const char ContextName_SuggestedClassPopUp[] = "ChooseClassQuestions_SuggestedClassPopUp";

	static constexpr const char ElementName_QuestionsScrollImage[] = "ChooseClassQuestionsScrollImage";
	static constexpr const char ElementName_QuestionsTextBox[] = "ChooseClassQuestionsTextBox";
	static constexpr const char ElementName_VfxImage[] = "ChooseClassQuestionsVfxImage";

	static constexpr double SCROLL_DELTA_PER_SECOND = 75.0;
	static constexpr double SCROLL_ANIM_REPEAT_AMOUNT = 16.0; // # of scrolled pixels per animation repeat.
}

ChooseClassQuestionsUiState::ChooseClassQuestionsUiState()
{
	this->game = nullptr;
	this->contextInstID = -1;
	this->initialPopUpContextInstID = -1;
	this->suggestedClassPopUpContextInstID = -1;
	this->bgImageTextureBuilderID = -1;
	this->bgImagePaletteID = -1;
	this->bgImageTextureID = -1;
	std::fill(std::begin(this->questionIndices), std::end(this->questionIndices), -1);
	this->questionIndexCount = 0;
	this->currentQuestion = -1;
	std::fill(std::begin(this->categoryAnswerCounts), std::end(this->categoryAnswerCounts), 0);
	this->suggestedCharClassDefID = -1;
	this->currentScrollAmount = 0.0;
	this->vfxClassCategoryID = -1;
	this->vfxCurrentSeconds = 0.0;
}

void ChooseClassQuestionsUiState::init(Game &game)
{
	this->game = &game;
}

void ChooseClassQuestionsUI::create(Game &game)
{
	ChooseClassQuestionsUiState &state = ChooseClassQuestionsUI::state;
	state.init(game);

	UiManager &uiManager = game.uiManager;
	InputManager &inputManager = game.inputManager;
	TextureManager &textureManager = game.textureManager;
	Renderer &renderer = game.renderer;

	const UiLibrary &uiLibrary = UiLibrary::getInstance();
	const UiContextDefinition &contextDef = uiLibrary.getDefinition(ChooseClassQuestionsUI::ContextName);
	state.contextInstID = uiManager.createContext(contextDef, inputManager, textureManager, renderer);

	const std::string &bgImageTextureFilename = ArenaTextureName::CharacterCreation;
	const TextureBuilderID bgImageTextureBuilderID = textureManager.getTextureBuilderID(bgImageTextureFilename.c_str());
	const PaletteID bgImagePaletteID = textureManager.getPaletteID(bgImageTextureFilename.c_str());
	if (bgImageTextureBuilderID < 0 || bgImagePaletteID < 0)
	{
		DebugLogErrorFormat("Missing background texture or palette.");
		return;
	}

	const TextureBuilder &bgImageTextureBuilder = textureManager.getTextureBuilderHandle(bgImageTextureBuilderID);
	state.bgImageTextureBuilderID = bgImageTextureBuilderID;
	state.bgImagePaletteID = bgImagePaletteID;
	state.bgImageTextureID = renderer.createUiTexture(bgImageTextureBuilder.width, bgImageTextureBuilder.height);

	const UiElementInstanceID bgImageElementInstID = uiManager.getElementByName("ChooseClassQuestionsBackground");
	uiManager.setImageTexture(bgImageElementInstID, state.bgImageTextureID);

	const UiContextDefinition &initialPopUpContextDef = uiLibrary.getDefinition(ContextName_InitialPopUp);
	state.initialPopUpContextInstID = uiManager.createContext(initialPopUpContextDef, inputManager, textureManager, renderer);

	const UiElementInstanceID initialPopUpTextBoxElementInstID = uiManager.getElementByName("ChooseClassQuestionsInitialPopUpTextBox");
	uiManager.setTextBoxText(initialPopUpTextBoxElementInstID, ChooseClassQuestionsUiModel::getInitialPopUpText(game).c_str());
	uiManager.shrinkTextBoxToFit(initialPopUpTextBoxElementInstID, renderer);
	uiManager.setContextEnabled(state.initialPopUpContextInstID, false);

	const UiContextDefinition &suggestedClassPopUpContextDef = uiLibrary.getDefinition(ContextName_SuggestedClassPopUp);
	state.suggestedClassPopUpContextInstID = uiManager.createContext(suggestedClassPopUpContextDef, inputManager, textureManager, renderer);
	uiManager.setContextEnabled(state.suggestedClassPopUpContextInstID, false);

	Span<const CharacterQuestion> questions = TextAssetLibrary::getInstance().questionTxt;
	Buffer<int> questionIndices(questions.getCount());
	std::iota(questionIndices.begin(), questionIndices.end(), 0);
	RandomUtils::shuffle<int>(questionIndices, game.random);

	state.questionIndexCount = std::min(questions.getCount(), ChooseClassQuestionsUiState::MAX_QUESTIONS);
	for (int i = 0; i < state.questionIndexCount; i++)
	{
		state.questionIndices[i] = questionIndices[i];
	}

	state.currentQuestion = 0;
	std::fill(std::begin(state.categoryAnswerCounts), std::end(state.categoryAnswerCounts), 0);
	state.suggestedCharClassDefID = -1;

	const CharacterQuestion &firstQuestion = questions[state.questionIndices[0]];
	ChooseClassQuestionsUI::setQuestionsTextBoxContent(firstQuestion);
	ChooseClassQuestionsUI::setQuestionsPresentationVisible(false);

	state.currentScrollAmount = 0.0;
	state.vfxClassCategoryID = -1;
	state.vfxCurrentSeconds = 0.0;

	uiManager.addMouseButtonHeldListener(ChooseClassQuestionsUI::onMouseButtonHeld, contextDef.name.c_str(), inputManager);
	uiManager.addMouseScrollChangedListener(ChooseClassQuestionsUI::onMouseScrollChanged, contextDef.name.c_str(), inputManager);

	game.setCursorOverride(std::nullopt);

	inputManager.setInputActionMapActive(InputActionMapName::CharacterCreation, true);

	ChooseClassQuestionsUI::updateBackgroundTexture();
	ChooseClassQuestionsUI::showInitialPopUp();
}

void ChooseClassQuestionsUI::destroy()
{
	ChooseClassQuestionsUiState &state = ChooseClassQuestionsUI::state;
	Game &game = *state.game;
	UiManager &uiManager = game.uiManager;
	InputManager &inputManager = game.inputManager;
	Renderer &renderer = game.renderer;

	if (state.contextInstID >= 0)
	{
		uiManager.freeContext(state.contextInstID, inputManager, renderer);
		state.contextInstID = -1;
	}

	if (state.initialPopUpContextInstID >= 0)
	{
		uiManager.freeContext(state.initialPopUpContextInstID, inputManager, renderer);
		state.initialPopUpContextInstID = -1;
	}

	if (state.suggestedClassPopUpContextInstID >= 0)
	{
		uiManager.freeContext(state.suggestedClassPopUpContextInstID, inputManager, renderer);
		state.suggestedClassPopUpContextInstID = -1;
	}

	state.bgImageTextureBuilderID = -1;
	state.bgImagePaletteID = -1;

	if (state.bgImageTextureID >= 0)
	{
		renderer.freeUiTexture(state.bgImageTextureID);
		state.bgImageTextureID = -1;
	}

	inputManager.setInputActionMapActive(InputActionMapName::CharacterCreation, false);
}

void ChooseClassQuestionsUI::update(double dt)
{
	ChooseClassQuestionsUiState &state = ChooseClassQuestionsUI::state;
	Game &game = *state.game;
	UiManager &uiManager = game.uiManager;
	TextureManager &textureManager = game.textureManager;
	Renderer &renderer = game.renderer;

	const UiElementInstanceID questionsTextBoxElementInstID = uiManager.getElementByName(ElementName_QuestionsTextBox);
	const int currentScrollPixelAmount = static_cast<int>(state.currentScrollAmount);
	const Int2 questionsTextBoxPosition(ArenaRenderUtils::SCREEN_CENTER.x, 142 - currentScrollPixelAmount);
	uiManager.setTransformPosition(questionsTextBoxElementInstID, questionsTextBoxPosition);

	const double scrollAnimPercent = std::clamp(std::fmod(state.currentScrollAmount, SCROLL_ANIM_REPEAT_AMOUNT) / SCROLL_ANIM_REPEAT_AMOUNT, 0.0, 1.0);

	double scrollAnimSubPercent = 0.0;
	const char *scrollAnimFilename = nullptr;
	if (scrollAnimPercent < 0.50)
	{
		scrollAnimSubPercent = std::clamp(scrollAnimPercent * 2.0, 0.0, 1.0);
		scrollAnimFilename = "SCROLL01.DFA";
	}
	else
	{
		scrollAnimSubPercent = std::clamp((scrollAnimPercent - 0.50) * 2.0, 0.0, 1.0);
		scrollAnimFilename = "SCROLL02.DFA";
	}

	const TextureMetadataID scrollAnimTextureMetadataID = textureManager.getMetadataID(scrollAnimFilename);
	const TextureMetadata &scrollAnimTextureMetadata = textureManager.getMetadataHandle(scrollAnimTextureMetadataID);
	const int scrollAnimFrameCount = scrollAnimTextureMetadata.getTextureCount();
	const int scrollAnimFrameIndex = MathUtils::getInterpolatedIndex(scrollAnimFrameCount, scrollAnimSubPercent);
	const TextureAsset scrollAnimTextureAsset(scrollAnimFilename, scrollAnimFrameIndex);
	const TextureAsset scrollAnimPaletteAsset(ArenaTextureName::CharacterCreation);
	const UiTextureID scrollAnimTextureID = uiManager.getOrAddTexture(scrollAnimTextureAsset, scrollAnimPaletteAsset, textureManager, renderer);
	const UiElementInstanceID scrollAnimImageElementInstID = uiManager.getElementByName(ElementName_QuestionsScrollImage);
	uiManager.setImageTexture(scrollAnimImageElementInstID, scrollAnimTextureID);

	if (state.vfxClassCategoryID >= 0)
	{
		const char *vfxSequenceNames[] =
		{
			ArenaTextureSequenceName::Mage.c_str(),
			ArenaTextureSequenceName::Rogue.c_str(),
			ArenaTextureSequenceName::Warrior.c_str()
		};

		constexpr Int2 vfxSequencePositions[] =
		{
			Int2(79, 1),
			Int2(1, 1),
			Int2(110, 1)
		};

		DebugAssertIndex(vfxSequenceNames, state.vfxClassCategoryID);
		const char *vfxSequenceName = vfxSequenceNames[state.vfxClassCategoryID];

		const TextureMetadataID vfxTextureMetadataID = textureManager.getMetadataID(vfxSequenceName);
		if (vfxTextureMetadataID < 0)
		{
			DebugLogErrorFormat("Couldn't get VFX texture sequence %s.", vfxSequenceName);
			return;
		}

		const TextureMetadata &vfxTextureMetadata = textureManager.getMetadataHandle(vfxTextureMetadataID);
		const int vfxFrameCount = vfxTextureMetadata.getTextureCount();
		const double vfxTargetSeconds = vfxTextureMetadata.secondsPerFrame * vfxFrameCount;
		const double vfxAnimPercent = std::clamp(state.vfxCurrentSeconds / vfxTargetSeconds, 0.0, 1.0);
		const int vfxTextureIndex = MathUtils::getInterpolatedIndex(vfxFrameCount, vfxAnimPercent);
		const TextureAsset vfxAnimTextureAsset(vfxSequenceName, vfxTextureIndex);
		const TextureAsset vfxAnimPaletteAsset(ArenaTextureName::CharacterCreation);
		const UiTextureID vfxAnimTextureID = uiManager.getOrAddTexture(vfxAnimTextureAsset, vfxAnimPaletteAsset, textureManager, renderer);

		UiElementInstanceID vfxImageElementInstID = uiManager.getElementByName(ElementName_VfxImage);
		if (vfxImageElementInstID < 0)
		{
			UiElementInitInfo vfxImageElementInitInfo;
			vfxImageElementInitInfo.name = ElementName_VfxImage;
			vfxImageElementInitInfo.drawOrder = 1;
			vfxImageElementInstID = uiManager.createImage(vfxImageElementInitInfo, vfxAnimTextureID, state.contextInstID, renderer);
		}
		else
		{
			uiManager.setElementActive(vfxImageElementInstID, true);
			uiManager.setImageTexture(vfxImageElementInstID, vfxAnimTextureID);
		}

		DebugAssertIndex(vfxSequencePositions, state.vfxClassCategoryID);
		const Int2 vfxAnimPosition = vfxSequencePositions[state.vfxClassCategoryID];
		uiManager.setTransformPosition(vfxImageElementInstID, vfxAnimPosition);

		state.vfxCurrentSeconds += dt;
		if (state.vfxCurrentSeconds >= vfxTargetSeconds)
		{
			ChooseClassQuestionsUI::onVfxFinished();
			uiManager.setElementActive(vfxImageElementInstID, false);

			state.vfxClassCategoryID = -1;
			state.vfxCurrentSeconds = 0.0;
		}
	}
}

int ChooseClassQuestionsUI::getMaxScrollAmount()
{
	ChooseClassQuestionsUiState &state = ChooseClassQuestionsUI::state;
	Game &game = *state.game;
	UiManager &uiManager = game.uiManager;

	const UiElementInstanceID textBoxElementInstID = uiManager.getElementByName(ElementName_QuestionsTextBox);
	const Rect textBoxRect = uiManager.getTransformGlobalRect(textBoxElementInstID);
	const Rect textBoxClipRect = uiManager.getElementClipRect(textBoxElementInstID);

	const int extraBottomWhitespace = 8; // Some padding at the bottom equal to font character height.

	const int maxScrollAmount = std::max(textBoxRect.height - textBoxClipRect.height + extraBottomWhitespace, 0);
	return maxScrollAmount;
}

void ChooseClassQuestionsUI::onAnswerChosen(int optionIndex)
{
	ChooseClassQuestionsUiState &state = ChooseClassQuestionsUI::state;
	if (state.vfxClassCategoryID >= 0)
	{
		// Currently animating.
		return;
	}

	Span<const CharacterQuestion> questions = TextAssetLibrary::getInstance().questionTxt;
	DebugAssertIndex(state.questionIndices, state.currentQuestion);
	const int currentQuestionIndex = state.questionIndices[state.currentQuestion];
	const CharacterQuestion &currentQuestion = questions[currentQuestionIndex];

	const CharacterQuestionChoice *choice = nullptr;
	switch (optionIndex)
	{
	case 0:
		choice = &currentQuestion.a;
		break;
	case 1:
		choice = &currentQuestion.b;
		break;
	case 2:
		choice = &currentQuestion.c;
		break;
	default:
		DebugLogErrorFormat("Invalid question choice index %d.", optionIndex);
		return;
	}

	state.categoryAnswerCounts[choice->categoryID]++;
	state.vfxClassCategoryID = choice->categoryID;

	AudioManager &audioManager = state.game->audioManager;
	audioManager.playSoundOneShot(ArenaSoundName::Burst);
}

void ChooseClassQuestionsUI::onVfxFinished()
{
	ChooseClassQuestionsUiState &state = ChooseClassQuestionsUI::state;
	Game &game = *state.game;
	UiManager &uiManager = game.uiManager;

	ChooseClassQuestionsUI::updateBackgroundTexture();

	if (state.currentQuestion < (ChooseClassQuestionsUiState::MAX_QUESTIONS - 1))
	{
		state.currentQuestion++;

		const int nextQuestionIndex = state.questionIndices[state.currentQuestion];
		Span<const CharacterQuestion> questions = TextAssetLibrary::getInstance().questionTxt;
		const CharacterQuestion &nextQuestion = questions[nextQuestionIndex];

		ChooseClassQuestionsUI::setQuestionsTextBoxContent(nextQuestion);
		state.currentScrollAmount = 0.0;
	}
	else
	{
		const CharacterClassGeneration &charClassGen = BinaryAssetLibrary::getInstance().getClassGenData();
		static_assert(std::size(state.categoryAnswerCounts) == 3);
		const int suggestedClassIndex = charClassGen.getClassIndex(state.categoryAnswerCounts[0], state.categoryAnswerCounts[1], state.categoryAnswerCounts[2]);

		const CharacterClassLibrary &charClassLibrary = CharacterClassLibrary::getInstance();
		state.suggestedCharClassDefID = charClassLibrary.findDefinitionIdIf(
			[suggestedClassIndex](const CharacterClassDefinition &charClassDef)
		{
			return charClassDef.originalClassIndex == suggestedClassIndex;
		});

		if (state.suggestedCharClassDefID < 0)
		{
			DebugLogErrorFormat("Couldn't find character class definition matching original class index %d.", suggestedClassIndex);
			return;
		}

		const CharacterClassDefinition &suggestedCharClassDef = charClassLibrary.getDefinition(state.suggestedCharClassDefID);
		ChooseClassQuestionsUI::showSuggestedClassPopUp(suggestedCharClassDef);
	}
}

void ChooseClassQuestionsUI::setQuestionsPresentationVisible(bool visible)
{
	ChooseClassQuestionsUiState &state = ChooseClassQuestionsUI::state;
	Game &game = *state.game;
	UiManager &uiManager = game.uiManager;
	const UiElementInstanceID textBoxElementInstID = uiManager.getElementByName(ElementName_QuestionsTextBox);
	uiManager.setElementActive(textBoxElementInstID, visible);

	const UiElementInstanceID scrollAnimImageElementInstID = uiManager.getElementByName(ElementName_QuestionsScrollImage);
	uiManager.setElementActive(scrollAnimImageElementInstID, visible);
}

void ChooseClassQuestionsUI::setQuestionsTextBoxContent(const CharacterQuestion &question)
{
	ChooseClassQuestionsUiState &state = ChooseClassQuestionsUI::state;
	Game &game = *state.game;
	UiManager &uiManager = game.uiManager;

	std::string text;
	text += question.description;
	text += question.a.text;
	text += question.b.text;
	text += question.c.text;

	const UiElementInstanceID textBoxElementInstID = uiManager.getElementByName(ElementName_QuestionsTextBox);
	const Rect textBoxOldRect = uiManager.getTransformGlobalRect(textBoxElementInstID);
	uiManager.setTextBoxText(textBoxElementInstID, text.c_str());

	// Update max scroll height.
	const Int2 textBoxOldDims = textBoxOldRect.getSize();
	const Int2 textBoxMinimumDims = uiManager.getTextBoxMinimumDimensions(textBoxElementInstID);
	uiManager.resizeTextBox(textBoxElementInstID, textBoxOldDims.x, textBoxMinimumDims.y, game.renderer);
}

void ChooseClassQuestionsUI::updateBackgroundTexture()
{
	ChooseClassQuestionsUiState &state = ChooseClassQuestionsUI::state;
	Game &game = *state.game;
	TextureManager &textureManager = game.textureManager;
	Renderer &renderer = game.renderer;

	const ExeData &exeData = BinaryAssetLibrary::getInstance().getExeData();
	Span<const uint8_t> classCategoryColors = exeData.charCreation.constellationColors;
	Span<const uint8_t> constellationIntensities = exeData.charCreation.constellationIntensities;
	constexpr int classCategorySwapIndices[] = { 2, 1, 0 }; // Category order doesn't match .exe color order.

	// Modify background palette based on constellation intensities.
	Palette palette = textureManager.getPaletteHandle(state.bgImagePaletteID);
	for (int i = 0; i < static_cast<int>(std::size(classCategoryColors)); i++)
	{
		const uint8_t classCategoryColor = classCategoryColors[classCategorySwapIndices[i]];
		Color constellationColor = palette[60];

		const int categoryAnswerCount = state.categoryAnswerCounts[i];
		if (categoryAnswerCount > 0)
		{
			const int intensityIndex = categoryAnswerCount - 1;
			const uint8_t constellationIntensity6Bit = constellationIntensities[intensityIndex];
			const uint8_t constellationIntensity8Bit = (constellationIntensity6Bit << 2) | (constellationIntensity6Bit >> 4);
			constellationColor.b = constellationIntensity8Bit;
		}

		DebugAssertIndex(palette, classCategoryColor);
		palette[classCategoryColor] = constellationColor;
	}

	const TextureBuilder &textureBuilder = textureManager.getTextureBuilderHandle(state.bgImageTextureBuilderID);
	Span2D<const uint8_t> srcTexels = textureBuilder.getTexels8();

	LockedTexture lockedTexture = renderer.lockUiTexture(state.bgImageTextureID);
	Span2D<uint32_t> dstTexels = lockedTexture.getTexels32();

	std::transform(srcTexels.begin(), srcTexels.end(), dstTexels.begin(),
		[&palette](const uint8_t color)
	{
		return palette[color].toRGBA();
	});

	renderer.unlockUiTexture(state.bgImageTextureID);
}

void ChooseClassQuestionsUI::showInitialPopUp()
{
	ChooseClassQuestionsUiState &state = ChooseClassQuestionsUI::state;
	Game &game = *state.game;
	UiManager &uiManager = game.uiManager;
	uiManager.setContextEnabled(state.initialPopUpContextInstID, true);
}

void ChooseClassQuestionsUI::showSuggestedClassPopUp(const CharacterClassDefinition &charClassDef)
{
	ChooseClassQuestionsUiState &state = ChooseClassQuestionsUI::state;
	Game &game = *state.game;
	UiManager &uiManager = game.uiManager;
	
	const ExeData &exeData = BinaryAssetLibrary::getInstance().getExeData();
	const UiElementInstanceID suggestedClassPopUpMessageBoxElementInstID = uiManager.getElementByName("ChooseClassQuestionsSuggestedClassPopUpMessageBox");
	uiManager.setMessageBoxTitleText(suggestedClassPopUpMessageBoxElementInstID, ChooseClassQuestionsUiModel::getSuggestedClassPopUpText(charClassDef).c_str());
	uiManager.setMessageBoxButtonText(suggestedClassPopUpMessageBoxElementInstID, 0, exeData.travel.diseaseRiskOfDeathYes.c_str());
	uiManager.setMessageBoxButtonText(suggestedClassPopUpMessageBoxElementInstID, 1, exeData.travel.diseaseRiskOfDeathNo.c_str());

	uiManager.setContextEnabled(state.suggestedClassPopUpContextInstID, true);
}

void ChooseClassQuestionsUI::onMouseButtonHeld(Game &game, MouseButtonType type, Int2 position, double dt)
{
	ChooseClassQuestionsUiState &state = ChooseClassQuestionsUI::state;
	if (state.vfxClassCategoryID >= 0)
	{
		// Currently animating.
		return;
	}

	if (type != MouseButtonType::Left)
	{
		return;
	}

	UiManager &uiManager = game.uiManager;

	const UiElementInstanceID scrollDownButtonElementInstID = uiManager.getElementByName("ChooseClassQuestionsScrollDownButton");
	const UiElementInstanceID scrollUpButtonElementInstID = uiManager.getElementByName("ChooseClassQuestionsScrollUpButton");
	const Rect scrollDownButtonRect = uiManager.getTransformGlobalRect(scrollDownButtonElementInstID);
	const Rect scrollUpButtonRect = uiManager.getTransformGlobalRect(scrollUpButtonElementInstID);

	const Int2 classicPosition = game.window.nativeToOriginal(position);
	const int maxScrollAmount = ChooseClassQuestionsUI::getMaxScrollAmount();

	if (scrollDownButtonRect.contains(classicPosition))
	{
		state.currentScrollAmount = std::min<double>(state.currentScrollAmount + (SCROLL_DELTA_PER_SECOND * dt), maxScrollAmount);
	}
	else if (scrollUpButtonRect.contains(classicPosition))
	{
		state.currentScrollAmount = std::max<double>(state.currentScrollAmount - (SCROLL_DELTA_PER_SECOND * dt), 0.0);
	}
}

void ChooseClassQuestionsUI::onMouseScrollChanged(Game &game, MouseWheelScrollType type, Int2 position)
{
	ChooseClassQuestionsUiState &state = ChooseClassQuestionsUI::state;
	if (state.vfxClassCategoryID >= 0)
	{
		// Currently animating.
		return;
	}

	constexpr double scrollDeltaTime = 0.125;
	const int maxScrollAmount = ChooseClassQuestionsUI::getMaxScrollAmount();

	if (type == MouseWheelScrollType::Down)
	{
		state.currentScrollAmount = std::min<double>(state.currentScrollAmount + (SCROLL_DELTA_PER_SECOND * scrollDeltaTime), maxScrollAmount);
	}
	else if (type == MouseWheelScrollType::Up)
	{
		state.currentScrollAmount = std::max<double>(state.currentScrollAmount - (SCROLL_DELTA_PER_SECOND * scrollDeltaTime), 0.0);
	}
}

void ChooseClassQuestionsUI::onScrollDownButtonSelected(MouseButtonType mouseButtonType)
{
	// Do nothing (handled by mouse scroll changed).
}

void ChooseClassQuestionsUI::onScrollUpButtonSelected(MouseButtonType mouseButtonType)
{
	// Do nothing (handled by mouse scroll changed).
}

void ChooseClassQuestionsUI::onBackInputAction(const InputActionCallbackValues &values)
{
	ChooseClassQuestionsUiController::onBackToChooseClassCreationInputAction(values);
}

void ChooseClassQuestionsUI::onAInputAction(const InputActionCallbackValues &values)
{
	if (values.performed)
	{
		ChooseClassQuestionsUI::onAnswerChosen(0);
	}
}

void ChooseClassQuestionsUI::onBInputAction(const InputActionCallbackValues &values)
{
	if (values.performed)
	{
		ChooseClassQuestionsUI::onAnswerChosen(1);
	}
}

void ChooseClassQuestionsUI::onCInputAction(const InputActionCallbackValues &values)
{
	if (values.performed)
	{
		ChooseClassQuestionsUI::onAnswerChosen(2);
	}
}

void ChooseClassQuestionsUI::onInitialPopUpBackButtonSelected(MouseButtonType mouseButtonType)
{
	ChooseClassQuestionsUiState &state = ChooseClassQuestionsUI::state;
	Game &game = *state.game;
	UiManager &uiManager = game.uiManager;
	uiManager.disableTopMostContext();

	ChooseClassQuestionsUI::setQuestionsPresentationVisible(true);
}

void ChooseClassQuestionsUI::onInitialPopUpBackInputAction(const InputActionCallbackValues &values)
{
	if (values.performed)
	{
		ChooseClassQuestionsUI::onInitialPopUpBackButtonSelected(MouseButtonType::Left);
	}
}

void ChooseClassQuestionsUI::onSuggestedClassPopUpYesButtonSelected(MouseButtonType mouseButtonType)
{
	ChooseClassQuestionsUiState &state = ChooseClassQuestionsUI::state;
	Game &game = *state.game;
	UiManager &uiManager = game.uiManager;
	uiManager.disableTopMostContext();
	game.setNextContext(ChooseNameUI::ContextName);

	DebugAssert(state.suggestedCharClassDefID >= 0);
	game.charCreationState->charClassDefID = state.suggestedCharClassDefID;
}

void ChooseClassQuestionsUI::onSuggestedClassPopUpNoButtonSelected(MouseButtonType mouseButtonType)
{
	ChooseClassQuestionsUiState &state = ChooseClassQuestionsUI::state;
	Game &game = *state.game;
	UiManager &uiManager = game.uiManager;
	uiManager.disableTopMostContext();
	game.setNextContext(ChooseClassUI::ContextName);
}

void ChooseClassQuestionsUI::onSuggestedClassPopUpBackInputAction(const InputActionCallbackValues &values)
{
	if (values.performed)
	{
		ChooseClassQuestionsUI::onSuggestedClassPopUpNoButtonSelected(MouseButtonType::Left);
	}
}
