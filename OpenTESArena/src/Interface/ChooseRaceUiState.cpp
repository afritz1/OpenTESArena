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
	constexpr char ContextName_InitialPopup[] = "ChooseRace_InitialPopUp";
	constexpr char ContextName_ProvinceConfirm[] = "ChooseRace_ProvinceConfirmPopUp";
	constexpr char ContextName_ProvinceConfirmed1[] = "ChooseRace_ProvinceConfirmed1PopUp";
	constexpr char ContextName_ProvinceConfirmed2[] = "ChooseRace_ProvinceConfirmed2PopUp";
	constexpr char ContextName_ProvinceConfirmed3[] = "ChooseRace_ProvinceConfirmed3PopUp";
	constexpr char ContextName_ProvinceConfirmed4[] = "ChooseRace_ProvinceConfirmed4PopUp";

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
	this->initialPopUpContextInstID = -1;
	this->provinceConfirmContextInstID = -1;
	this->provinceConfirmed1ContextInstID = -1;
	this->provinceConfirmed2ContextInstID = -1;
	this->provinceConfirmed3ContextInstID = -1;
	this->provinceConfirmed4ContextInstID = -1;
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

	const UiContextDefinition &initialPopUpContextDef = uiLibrary.getDefinition(ContextName_InitialPopup);
	state.initialPopUpContextInstID = uiManager.createContext(initialPopUpContextDef, inputManager, textureManager, renderer);

	const UiElementInstanceID initialPopUpTextBoxElementInstID = uiManager.getElementByName("ChooseRaceInitialPopUpTextBox");
	uiManager.setTextBoxText(initialPopUpTextBoxElementInstID, ChooseRaceUiModel::getTitleText(game).c_str());
	uiManager.shrinkTextBoxToFit(initialPopUpTextBoxElementInstID, renderer);

	const UiContextDefinition &provinceConfirmPopUpContextDef = uiLibrary.getDefinition(ContextName_ProvinceConfirm);
	const UiContextDefinition &provinceConfirmed1PopUpContextDef = uiLibrary.getDefinition(ContextName_ProvinceConfirmed1);
	const UiContextDefinition &provinceConfirmed2PopUpContextDef = uiLibrary.getDefinition(ContextName_ProvinceConfirmed2);
	const UiContextDefinition &provinceConfirmed3PopUpContextDef = uiLibrary.getDefinition(ContextName_ProvinceConfirmed3);
	const UiContextDefinition &provinceConfirmed4PopUpContextDef = uiLibrary.getDefinition(ContextName_ProvinceConfirmed4);
	state.provinceConfirmContextInstID = uiManager.createContext(provinceConfirmPopUpContextDef, inputManager, textureManager, renderer);
	state.provinceConfirmed1ContextInstID = uiManager.createContext(provinceConfirmed1PopUpContextDef, inputManager, textureManager, renderer);
	state.provinceConfirmed2ContextInstID = uiManager.createContext(provinceConfirmed2PopUpContextDef, inputManager, textureManager, renderer);
	state.provinceConfirmed3ContextInstID = uiManager.createContext(provinceConfirmed3PopUpContextDef, inputManager, textureManager, renderer);
	state.provinceConfirmed4ContextInstID = uiManager.createContext(provinceConfirmed4PopUpContextDef, inputManager, textureManager, renderer);

	uiManager.setContextEnabled(state.initialPopUpContextInstID, false);
	uiManager.setContextEnabled(state.provinceConfirmContextInstID, false);
	uiManager.setContextEnabled(state.provinceConfirmed1ContextInstID, false);
	uiManager.setContextEnabled(state.provinceConfirmed2ContextInstID, false);
	uiManager.setContextEnabled(state.provinceConfirmed3ContextInstID, false);
	uiManager.setContextEnabled(state.provinceConfirmed4ContextInstID, false);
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

	if (state.initialPopUpContextInstID >= 0)
	{
		uiManager.freeContext(state.initialPopUpContextInstID, inputManager, renderer);
		state.initialPopUpContextInstID = -1;
	}

	if (state.provinceConfirmContextInstID >= 0)
	{
		uiManager.freeContext(state.provinceConfirmContextInstID, inputManager, renderer);
		state.provinceConfirmContextInstID = -1;
	}

	if (state.provinceConfirmed1ContextInstID >= 0)
	{
		uiManager.freeContext(state.provinceConfirmed1ContextInstID, inputManager, renderer);
		state.provinceConfirmed1ContextInstID = -1;
	}

	if (state.provinceConfirmed2ContextInstID >= 0)
	{
		uiManager.freeContext(state.provinceConfirmed2ContextInstID, inputManager, renderer);
		state.provinceConfirmed2ContextInstID = -1;
	}

	if (state.provinceConfirmed3ContextInstID >= 0)
	{
		uiManager.freeContext(state.provinceConfirmed3ContextInstID, inputManager, renderer);
		state.provinceConfirmed3ContextInstID = -1;
	}

	if (state.provinceConfirmed4ContextInstID >= 0)
	{
		uiManager.freeContext(state.provinceConfirmed4ContextInstID, inputManager, renderer);
		state.provinceConfirmed4ContextInstID = -1;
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
			uiManager.setContextEnabled(state.initialPopUpContextInstID, true);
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

			const UiElementInstanceID messageBoxElementInstID = uiManager.getElementByName("ChooseRaceProvinceConfirmPopUpMessageBox");
			uiManager.setMessageBoxTitleText(messageBoxElementInstID, ChooseRaceUiModel::getProvinceConfirmTitleText(game).c_str());
			uiManager.setMessageBoxButtonText(messageBoxElementInstID, 0, ChooseRaceUiModel::getProvinceConfirmYesText(game).c_str());
			uiManager.setMessageBoxButtonText(messageBoxElementInstID, 1, ChooseRaceUiModel::getProvinceConfirmNoText(game).c_str());

			uiManager.setContextEnabled(state.provinceConfirmContextInstID, true);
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

void ChooseRaceUI::onInitialPopUpBackButtonSelected(MouseButtonType mouseButtonType)
{
	ChooseRaceUiState &state = ChooseRaceUI::state;
	Game &game = *state.game;
	UiManager &uiManager = game.uiManager;
	uiManager.disableTopMostContext();
}

void ChooseRaceUI::onInitialPopUpBackInputAction(const InputActionCallbackValues &values)
{
	if (values.performed)
	{
		ChooseRaceUI::onInitialPopUpBackButtonSelected(MouseButtonType::Left);
	}
}

void ChooseRaceUI::onProvinceConfirmPopUpAcceptButtonSelected(MouseButtonType mouseButtonType)
{
	ChooseRaceUiState &state = ChooseRaceUI::state;
	Game &game = *state.game;
	UiManager &uiManager = game.uiManager;
	uiManager.disableTopMostContext();

	const UiElementInstanceID textBoxElementInstID = uiManager.getElementByName("ChooseRaceProvinceConfirmed1PopUpTextBox");
	uiManager.setTextBoxText(textBoxElementInstID, ChooseRaceUiModel::getProvinceConfirmedFirstText(game).c_str());
	uiManager.shrinkTextBoxToFit(textBoxElementInstID, game.renderer);

	uiManager.setContextEnabled(state.provinceConfirmed1ContextInstID, true);
}

void ChooseRaceUI::onProvinceConfirmPopUpCancelButtonSelected(MouseButtonType mouseButtonType)
{
	ChooseRaceUiState &state = ChooseRaceUI::state;
	Game &game = *state.game;
	UiManager &uiManager = game.uiManager;
	uiManager.disableTopMostContext();
	uiManager.setContextEnabled(state.initialPopUpContextInstID, true);
}

void ChooseRaceUI::onProvinceConfirmPopUpBackInputAction(const InputActionCallbackValues &values)
{
	if (values.performed)
	{
		ChooseRaceUI::onProvinceConfirmPopUpCancelButtonSelected(MouseButtonType::Left);
	}
}

void ChooseRaceUI::onProvinceConfirmed1PopUpBackButtonSelected(MouseButtonType mouseButtonType)
{
	ChooseRaceUiState &state = ChooseRaceUI::state;
	Game &game = *state.game;
	UiManager &uiManager = game.uiManager;
	uiManager.disableTopMostContext();

	const UiElementInstanceID textBoxElementInstID = uiManager.getElementByName("ChooseRaceProvinceConfirmed2PopUpTextBox");
	uiManager.setTextBoxText(textBoxElementInstID, ChooseRaceUiModel::getProvinceConfirmedSecondText(game).c_str());
	uiManager.shrinkTextBoxToFit(textBoxElementInstID, game.renderer);

	uiManager.setContextEnabled(state.provinceConfirmed2ContextInstID, true);
}

void ChooseRaceUI::onProvinceConfirmed2PopUpBackButtonSelected(MouseButtonType mouseButtonType)
{
	ChooseRaceUiState &state = ChooseRaceUI::state;
	Game &game = *state.game;
	UiManager &uiManager = game.uiManager;
	uiManager.disableTopMostContext();

	const UiElementInstanceID textBoxElementInstID = uiManager.getElementByName("ChooseRaceProvinceConfirmed3PopUpTextBox");
	uiManager.setTextBoxText(textBoxElementInstID, ChooseRaceUiModel::getProvinceConfirmedThirdText(game).c_str());
	uiManager.shrinkTextBoxToFit(textBoxElementInstID, game.renderer);

	uiManager.setContextEnabled(state.provinceConfirmed3ContextInstID, true);
}

void ChooseRaceUI::onProvinceConfirmed3PopUpBackButtonSelected(MouseButtonType mouseButtonType)
{
	ChooseRaceUiState &state = ChooseRaceUI::state;
	Game &game = *state.game;
	UiManager &uiManager = game.uiManager;
	uiManager.disableTopMostContext();

	const UiElementInstanceID textBoxElementInstID = uiManager.getElementByName("ChooseRaceProvinceConfirmed4PopUpTextBox");
	uiManager.setTextBoxText(textBoxElementInstID, ChooseRaceUiModel::getProvinceConfirmedFourthText(game).c_str());
	uiManager.shrinkTextBoxToFit(textBoxElementInstID, game.renderer);

	uiManager.setContextEnabled(state.provinceConfirmed4ContextInstID, true);
}

void ChooseRaceUI::onProvinceConfirmed4PopUpBackButtonSelected(MouseButtonType mouseButtonType)
{
	ChooseRaceUiState &state = ChooseRaceUI::state;
	Game &game = *state.game;
	UiManager &uiManager = game.uiManager;
	uiManager.disableTopMostContext();

	game.setNextContext(ChooseAttributesUI::ContextName);
}

void ChooseRaceUI::onProvinceConfirmed1PopUpBackInputAction(const InputActionCallbackValues &values)
{
	if (values.performed)
	{
		ChooseRaceUI::onProvinceConfirmed1PopUpBackButtonSelected(MouseButtonType::Left);
	}
}

void ChooseRaceUI::onProvinceConfirmed2PopUpBackInputAction(const InputActionCallbackValues &values)
{
	if (values.performed)
	{
		ChooseRaceUI::onProvinceConfirmed2PopUpBackButtonSelected(MouseButtonType::Left);
	}
}

void ChooseRaceUI::onProvinceConfirmed3PopUpBackInputAction(const InputActionCallbackValues &values)
{
	if (values.performed)
	{
		ChooseRaceUI::onProvinceConfirmed3PopUpBackButtonSelected(MouseButtonType::Left);
	}
}

void ChooseRaceUI::onProvinceConfirmed4PopUpBackInputAction(const InputActionCallbackValues &values)
{
	if (values.performed)
	{
		ChooseRaceUI::onProvinceConfirmed4PopUpBackButtonSelected(MouseButtonType::Left);
	}
}
