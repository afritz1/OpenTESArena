#include "CharacterCreationUiMVC.h"
#include "ChooseAttributesUiState.h"
#include "ChooseGenderUiState.h"
#include "ChooseRaceUiState.h"
#include "CommonUiMVC.h"
#include "WorldMapUiMVC.h"
#include "../Assets/ArenaTextureName.h"
#include "../Game/Game.h"
#include "../Input/InputActionName.h"
#include "../UI/UiPivotType.h"

namespace
{
	constexpr char ElementName_Background[] = "ChooseRaceBackground";
	constexpr char ElementName_NoExitImage[] = "ChooseRaceNoExitImage";
	constexpr char ElementName_OpeningScrollImage[] = "ChooseRaceOpeningScrollImage";

	constexpr double OPENING_SCROLL_TOTAL_SECONDS = 1.0;
	constexpr double OPENING_SCROLL_ANIM_PERIOD_SECONDS = OPENING_SCROLL_TOTAL_SECONDS / 10.0;
}

ChooseRaceUiState::ChooseRaceUiState()
{
	this->game = nullptr;
	this->contextInstID = -1;
	this->initialModalContextInstID = -1;
	this->provinceConfirmModalContextInstID = -1;
	this->provinceConfirmed1ModalContextInstID = -1;
	this->provinceConfirmed2ModalContextInstID = -1;
	this->provinceConfirmed3ModalContextInstID = -1;
	this->provinceConfirmed4ModalContextInstID = -1;
	this->openingScrollCurrentSeconds = 0.0;
}

void ChooseRaceUiState::init(Game &game)
{
	this->game = &game;
	this->openingScrollCurrentSeconds = 0.0;
}

void ChooseRaceUI::create(Game &game)
{
	ChooseRaceUiState &state = ChooseRaceUI::state;
	state.init(game);

	UiManager &uiManager = game.uiManager;
	InputManager &inputManager = game.inputManager;
	TextureManager &textureManager = game.textureManager;
	Renderer &renderer = game.renderer;

	const UiLibrary &uiLibrary = UiLibrary::getInstance();
	const UiContextDefinition &contextDef = uiLibrary.getDefinition(ChooseRaceUI::ContextName);
	state.contextInstID = uiManager.createContext(contextDef, inputManager, textureManager, renderer);

	uiManager.addMouseButtonChangedListener(ChooseRaceUI::onMouseButtonChanged, contextDef.name.c_str(), inputManager);

	const UiContextDefinition &initialModalContextDef = uiLibrary.getDefinition(ChooseRaceInitialModalUI::ContextName);
	state.initialModalContextInstID = uiManager.createContext(initialModalContextDef, inputManager, textureManager, renderer);

	const UiElementInstanceID initialModalTextBoxElementInstID = uiManager.getElementByName("ChooseRaceInitialModalTextBox");
	uiManager.setTextBoxText(initialModalTextBoxElementInstID, ChooseRaceUiModel::getTitleText(game).c_str());
	uiManager.shrinkTextBoxToFit(initialModalTextBoxElementInstID, renderer);

	const UiContextDefinition &provinceConfirmModalContextDef = uiLibrary.getDefinition(ChooseRaceProvinceConfirmModalUI::ContextName);
	const UiContextDefinition &provinceConfirmed1ModalContextDef = uiLibrary.getDefinition(ChooseRaceProvinceConfirmed1ModalUI::ContextName);
	const UiContextDefinition &provinceConfirmed2ModalContextDef = uiLibrary.getDefinition(ChooseRaceProvinceConfirmed2ModalUI::ContextName);
	const UiContextDefinition &provinceConfirmed3ModalContextDef = uiLibrary.getDefinition(ChooseRaceProvinceConfirmed3ModalUI::ContextName);
	const UiContextDefinition &provinceConfirmed4ModalContextDef = uiLibrary.getDefinition(ChooseRaceProvinceConfirmed4ModalUI::ContextName);
	state.provinceConfirmModalContextInstID = uiManager.createContext(provinceConfirmModalContextDef, inputManager, textureManager, renderer);
	state.provinceConfirmed1ModalContextInstID = uiManager.createContext(provinceConfirmed1ModalContextDef, inputManager, textureManager, renderer);
	state.provinceConfirmed2ModalContextInstID = uiManager.createContext(provinceConfirmed2ModalContextDef, inputManager, textureManager, renderer);
	state.provinceConfirmed3ModalContextInstID = uiManager.createContext(provinceConfirmed3ModalContextDef, inputManager, textureManager, renderer);
	state.provinceConfirmed4ModalContextInstID = uiManager.createContext(provinceConfirmed4ModalContextDef, inputManager, textureManager, renderer);

	uiManager.setContextEnabled(state.initialModalContextInstID, false);
	uiManager.setContextEnabled(state.provinceConfirmModalContextInstID, false);
	uiManager.setContextEnabled(state.provinceConfirmed1ModalContextInstID, false);
	uiManager.setContextEnabled(state.provinceConfirmed2ModalContextInstID, false);
	uiManager.setContextEnabled(state.provinceConfirmed3ModalContextInstID, false);
	uiManager.setContextEnabled(state.provinceConfirmed4ModalContextInstID, false);
}

void ChooseRaceUI::destroy()
{
	ChooseRaceUiState &state = ChooseRaceUI::state;
	Game &game = *state.game;
	UiManager &uiManager = game.uiManager;
	InputManager &inputManager = game.inputManager;
	Renderer &renderer = game.renderer;

	if (state.contextInstID >= 0)
	{
		uiManager.freeContext(state.contextInstID, inputManager, renderer);
		state.contextInstID = -1;
	}

	if (state.initialModalContextInstID >= 0)
	{
		uiManager.freeContext(state.initialModalContextInstID, inputManager, renderer);
		state.initialModalContextInstID = -1;
	}

	if (state.provinceConfirmModalContextInstID >= 0)
	{
		uiManager.freeContext(state.provinceConfirmModalContextInstID, inputManager, renderer);
		state.provinceConfirmModalContextInstID = -1;
	}

	if (state.provinceConfirmed1ModalContextInstID >= 0)
	{
		uiManager.freeContext(state.provinceConfirmed1ModalContextInstID, inputManager, renderer);
		state.provinceConfirmed1ModalContextInstID = -1;
	}

	if (state.provinceConfirmed2ModalContextInstID >= 0)
	{
		uiManager.freeContext(state.provinceConfirmed2ModalContextInstID, inputManager, renderer);
		state.provinceConfirmed2ModalContextInstID = -1;
	}

	if (state.provinceConfirmed3ModalContextInstID >= 0)
	{
		uiManager.freeContext(state.provinceConfirmed3ModalContextInstID, inputManager, renderer);
		state.provinceConfirmed3ModalContextInstID = -1;
	}

	if (state.provinceConfirmed4ModalContextInstID >= 0)
	{
		uiManager.freeContext(state.provinceConfirmed4ModalContextInstID, inputManager, renderer);
		state.provinceConfirmed4ModalContextInstID = -1;
	}
}

double ChooseRaceUI::getOpeningScrollProgressPercent()
{
	const ChooseRaceUiState &state = ChooseRaceUI::state;
	return std::clamp(state.openingScrollCurrentSeconds / OPENING_SCROLL_TOTAL_SECONDS, 0.0, 1.0);
}

bool ChooseRaceUI::isOpeningScrollAnimating()
{
	return ChooseRaceUI::getOpeningScrollProgressPercent() < 1.0;
}

void ChooseRaceUI::update(double dt)
{
	ChooseRaceUiState &state = ChooseRaceUI::state;
	Game &game = *state.game;
	UiManager &uiManager = game.uiManager;

	if (ChooseRaceUI::isOpeningScrollAnimating())
	{
		const UiElementInstanceID openingScrollImageElementInstID = uiManager.getElementByName(ElementName_OpeningScrollImage);

		const char *scrollAnimFilename = "TOP.DFA";
		TextureManager &textureManager = game.textureManager;
		const TextureMetadataID scrollTextureMetadataID = textureManager.getMetadataID(scrollAnimFilename);
		DebugAssert(scrollTextureMetadataID >= 0);
		const TextureMetadata &scrollTextureMetadata = textureManager.getMetadataHandle(scrollTextureMetadataID);

		const double scrollProgressPercent = ChooseRaceUI::getOpeningScrollProgressPercent();
		const int scrollAnimTextureHeight = scrollTextureMetadata.getHeight(0);
		const int startY = -scrollAnimTextureHeight;
		const int endY = ArenaRenderUtils::SCREEN_HEIGHT;
		const int currentY = startY + static_cast<int>(static_cast<double>(endY - startY) * scrollProgressPercent);
		uiManager.setTransformPosition(openingScrollImageElementInstID, Int2(0, currentY));

		const double scrollAnimPercent = std::clamp(std::fmod(state.openingScrollCurrentSeconds, OPENING_SCROLL_ANIM_PERIOD_SECONDS) / OPENING_SCROLL_ANIM_PERIOD_SECONDS, 0.0, 1.0);
		const int scrollAnimFrameIndex = MathUtils::getInterpolatedIndex(scrollTextureMetadata.getTextureCount(), scrollAnimPercent);
		const TextureAsset scrollTextureAsset(scrollAnimFilename, scrollAnimFrameIndex);
		const TextureAsset scrollPaletteAsset(ArenaTextureName::CharacterCreation);
		const UiTextureID scrollAnimFrameTextureID = uiManager.getOrAddTexture(scrollTextureAsset, scrollPaletteAsset, textureManager, game.renderer);
		uiManager.setImageTexture(openingScrollImageElementInstID, scrollAnimFrameTextureID);

		const UiElementInstanceID bgImageElementInstID = uiManager.getElementByName(ElementName_Background);
		const UiElementInstanceID noExitImageElementInstID = uiManager.getElementByName(ElementName_NoExitImage);
		const Rect bgClipRect(0, 0, ArenaRenderUtils::SCREEN_WIDTH, std::max(currentY, 1)); // Minor height hack so clip rect always applies.
		uiManager.setElementClipRect(bgImageElementInstID, bgClipRect);
		uiManager.setElementClipRect(noExitImageElementInstID, bgClipRect);

		state.openingScrollCurrentSeconds += dt;

		if (!ChooseRaceUI::isOpeningScrollAnimating())
		{
			uiManager.setElementActive(openingScrollImageElementInstID, false);
			uiManager.setContextEnabled(state.initialModalContextInstID, true);
			uiManager.setElementClipRect(bgImageElementInstID, Rect());
			uiManager.setElementClipRect(noExitImageElementInstID, Rect());
		}
	}
}

void ChooseRaceUI::onMouseButtonChanged(Game &game, MouseButtonType mouseButtonType, Int2 position, bool pressed)
{
	if (ChooseRaceUI::isOpeningScrollAnimating())
	{
		return;
	}

	if (mouseButtonType == MouseButtonType::Left)
	{
		if (pressed)
		{
			const std::optional<int> originalProvinceIndex = WorldMapUiModel::getMaskID(game, position, true, true);
			if (!originalProvinceIndex.has_value())
			{
				return;
			}

			const ProvinceDefinitionID provinceDefID = ProvinceLibrary::getInstance().findDefinitionIdIf(
				[originalProvinceIndex](const ProvinceDefinition &provinceDef)
			{
				return provinceDef.originalProvinceIndex == *originalProvinceIndex;
			});

			CharacterCreationState &charCreationState = game.getCharacterCreationState();
			charCreationState.raceDefID = CharacterRaceLibrary::getInstance().findDefinitionIdIf(
				[provinceDefID](const CharacterRaceDefinition &raceDef)
			{
				return raceDef.provinceDefID == provinceDefID;
			});

			ChooseRaceUiState &state = ChooseRaceUI::state;
			UiManager &uiManager = game.uiManager;

			const UiElementInstanceID messageBoxElementInstID = uiManager.getElementByName("ChooseRaceProvinceConfirmModalMessageBox");
			uiManager.setMessageBoxTitleText(messageBoxElementInstID, ChooseRaceUiModel::getProvinceConfirmTitleText(game).c_str());
			uiManager.setMessageBoxButtonText(messageBoxElementInstID, 0, ChooseRaceUiModel::getProvinceConfirmYesText(game).c_str());
			uiManager.setMessageBoxButtonText(messageBoxElementInstID, 1, ChooseRaceUiModel::getProvinceConfirmNoText(game).c_str());

			uiManager.setContextEnabled(state.provinceConfirmModalContextInstID, true);
		}
	}
}

void ChooseRaceUI::onBackInputAction(const InputActionCallbackValues &values)
{
	if (ChooseRaceUI::isOpeningScrollAnimating())
	{
		return;
	}

	if (values.performed)
	{
		Game &game = values.game;
		game.setNextContext(ChooseGenderUI::ContextName);
	}
}

void ChooseRaceInitialModalUI::onBackButtonSelected(MouseButtonType mouseButtonType)
{
	ChooseRaceUiState &state = ChooseRaceUI::state;
	Game &game = *state.game;
	UiManager &uiManager = game.uiManager;
	uiManager.disableTopMostContext();
}

void ChooseRaceInitialModalUI::onBackInputAction(const InputActionCallbackValues &values)
{
	if (values.performed)
	{
		ChooseRaceInitialModalUI::onBackButtonSelected(MouseButtonType::Left);
	}
}

void ChooseRaceProvinceConfirmModalUI::onAcceptButtonSelected(MouseButtonType mouseButtonType)
{
	ChooseRaceUiState &state = ChooseRaceUI::state;
	Game &game = *state.game;
	UiManager &uiManager = game.uiManager;
	uiManager.disableTopMostContext();

	const UiElementInstanceID textBoxElementInstID = uiManager.getElementByName("ChooseRaceProvinceConfirmed1ModalTextBox");
	uiManager.setTextBoxText(textBoxElementInstID, ChooseRaceUiModel::getProvinceConfirmedFirstText(game).c_str());
	uiManager.shrinkTextBoxToFit(textBoxElementInstID, game.renderer);

	uiManager.setContextEnabled(state.provinceConfirmed1ModalContextInstID, true);
}

void ChooseRaceProvinceConfirmModalUI::onCancelButtonSelected(MouseButtonType mouseButtonType)
{
	ChooseRaceUiState &state = ChooseRaceUI::state;
	Game &game = *state.game;
	UiManager &uiManager = game.uiManager;
	uiManager.disableTopMostContext();
	uiManager.setContextEnabled(state.initialModalContextInstID, true);
}

void ChooseRaceProvinceConfirmModalUI::onBackInputAction(const InputActionCallbackValues &values)
{
	if (values.performed)
	{
		ChooseRaceProvinceConfirmModalUI::onCancelButtonSelected(MouseButtonType::Left);
	}
}

void ChooseRaceProvinceConfirmed1ModalUI::onBackButtonSelected(MouseButtonType mouseButtonType)
{
	ChooseRaceUiState &state = ChooseRaceUI::state;
	Game &game = *state.game;
	UiManager &uiManager = game.uiManager;
	uiManager.disableTopMostContext();

	const UiElementInstanceID textBoxElementInstID = uiManager.getElementByName("ChooseRaceProvinceConfirmed2ModalTextBox");
	uiManager.setTextBoxText(textBoxElementInstID, ChooseRaceUiModel::getProvinceConfirmedSecondText(game).c_str());
	uiManager.shrinkTextBoxToFit(textBoxElementInstID, game.renderer);

	uiManager.setContextEnabled(state.provinceConfirmed2ModalContextInstID, true);
}

void ChooseRaceProvinceConfirmed1ModalUI::onBackInputAction(const InputActionCallbackValues &values)
{
	if (values.performed)
	{
		ChooseRaceProvinceConfirmed1ModalUI::onBackButtonSelected(MouseButtonType::Left);
	}
}

void ChooseRaceProvinceConfirmed2ModalUI::onBackButtonSelected(MouseButtonType mouseButtonType)
{
	ChooseRaceUiState &state = ChooseRaceUI::state;
	Game &game = *state.game;
	UiManager &uiManager = game.uiManager;
	uiManager.disableTopMostContext();

	const UiElementInstanceID textBoxElementInstID = uiManager.getElementByName("ChooseRaceProvinceConfirmed3ModalTextBox");
	uiManager.setTextBoxText(textBoxElementInstID, ChooseRaceUiModel::getProvinceConfirmedThirdText(game).c_str());
	uiManager.shrinkTextBoxToFit(textBoxElementInstID, game.renderer);

	uiManager.setContextEnabled(state.provinceConfirmed3ModalContextInstID, true);
}

void ChooseRaceProvinceConfirmed2ModalUI::onBackInputAction(const InputActionCallbackValues &values)
{
	if (values.performed)
	{
		ChooseRaceProvinceConfirmed2ModalUI::onBackButtonSelected(MouseButtonType::Left);
	}
}

void ChooseRaceProvinceConfirmed3ModalUI::onBackButtonSelected(MouseButtonType mouseButtonType)
{
	ChooseRaceUiState &state = ChooseRaceUI::state;
	Game &game = *state.game;
	UiManager &uiManager = game.uiManager;
	uiManager.disableTopMostContext();

	const UiElementInstanceID textBoxElementInstID = uiManager.getElementByName("ChooseRaceProvinceConfirmed4ModalTextBox");
	uiManager.setTextBoxText(textBoxElementInstID, ChooseRaceUiModel::getProvinceConfirmedFourthText(game).c_str());
	uiManager.shrinkTextBoxToFit(textBoxElementInstID, game.renderer);

	uiManager.setContextEnabled(state.provinceConfirmed4ModalContextInstID, true);
}

void ChooseRaceProvinceConfirmed3ModalUI::onBackInputAction(const InputActionCallbackValues &values)
{
	if (values.performed)
	{
		ChooseRaceProvinceConfirmed3ModalUI::onBackButtonSelected(MouseButtonType::Left);
	}
}

void ChooseRaceProvinceConfirmed4ModalUI::onBackButtonSelected(MouseButtonType mouseButtonType)
{
	ChooseRaceUiState &state = ChooseRaceUI::state;
	Game &game = *state.game;
	UiManager &uiManager = game.uiManager;
	uiManager.disableTopMostContext();

	game.setNextContext(ChooseAttributesUI::ContextName);
}

void ChooseRaceProvinceConfirmed4ModalUI::onBackInputAction(const InputActionCallbackValues &values)
{
	if (values.performed)
	{
		ChooseRaceProvinceConfirmed4ModalUI::onBackButtonSelected(MouseButtonType::Left);
	}
}
