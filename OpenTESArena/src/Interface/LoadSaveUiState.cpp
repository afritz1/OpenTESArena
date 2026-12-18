#include "CommonUiMVC.h"
#include "LoadSaveUiMVC.h"
#include "LoadSaveUiState.h"
#include "MainMenuUiState.h"
#include "PauseMenuUiState.h"
#include "../Game/Game.h"
#include "../Input/InputActionName.h"
#include "../UI/UiPivotType.h"

#include "components/utilities/String.h"

namespace
{
	std::string GetEntryTextBoxElementName(int index)
	{
		return String::format("LoadSaveEntryTextBox%d", index);
	}

	std::string GetEntryButtonElementName(int index)
	{
		return String::format("LoadSaveEntryButton%d", index);
	}
}

LoadSaveUiState::LoadSaveUiState()
{
	this->game = nullptr;
	this->contextInstID = -1;
	this->modalContextInstID = -1;
	this->type = LoadSaveType::Load;
}

void LoadSaveUiState::init(Game &game)
{
	this->game = &game;
}

void LoadSaveUI::create(Game &game)
{
	LoadSaveUiState &state = LoadSaveUI::state;
	state.init(game);

	UiManager &uiManager = game.uiManager;
	InputManager &inputManager = game.inputManager;
	TextureManager &textureManager = game.textureManager;
	Renderer &renderer = game.renderer;

	const UiLibrary &uiLibrary = UiLibrary::getInstance();
	const UiContextDefinition &contextDef = uiLibrary.getDefinition(LoadSaveUI::ContextName);
	state.contextInstID = uiManager.createContext(contextDef, inputManager, textureManager, renderer);

	const UiContextDefinition &modalContextDef = uiLibrary.getDefinition(LoadSaveModalUI::ContextName);
	state.modalContextInstID = uiManager.createContext(modalContextDef, inputManager, textureManager, renderer);
	uiManager.setContextEnabled(state.modalContextInstID, false);

	for (int i = 0; i < LoadSaveUiModel::SlotCount; i++)
	{
		UiElementInitInfo entryTextBoxElementInitInfo;
		entryTextBoxElementInitInfo.name = GetEntryTextBoxElementName(i);
		entryTextBoxElementInitInfo.position = LoadSaveUiView::getEntryCenterPoint(i);
		entryTextBoxElementInitInfo.drawOrder = 1;

		UiTextBoxInitInfo entryTextBoxInitInfo;
		entryTextBoxInitInfo.worstCaseText = TextRenderUtils::makeWorstCaseText(20);
		entryTextBoxInitInfo.fontName = LoadSaveUiView::EntryFontName;
		entryTextBoxInitInfo.defaultColor = LoadSaveUiView::getEntryTextColor();
		entryTextBoxInitInfo.alignment = LoadSaveUiView::EntryTextAlignment;
		uiManager.createTextBox(entryTextBoxElementInitInfo, entryTextBoxInitInfo, state.contextInstID, renderer);

		const Rect entryButtonRect = LoadSaveUiModel::getSlotRect(i);
		UiElementInitInfo entryButtonElementInitInfo;
		entryButtonElementInitInfo.name = GetEntryButtonElementName(i);
		entryButtonElementInitInfo.position = entryButtonRect.getCenter();
		entryButtonElementInitInfo.sizeType = UiTransformSizeType::Manual;
		entryButtonElementInitInfo.size = entryButtonRect.getSize();
		entryButtonElementInitInfo.pivotType = UiPivotType::Middle;

		UiButtonInitInfo entryButtonInitInfo;
		entryButtonInitInfo.callback = [i](MouseButtonType) { LoadSaveUI::onEntrySelected(i); };
		uiManager.createButton(entryButtonElementInitInfo, entryButtonInitInfo, state.contextInstID);
	}

	const std::vector<LoadSaveUiEntry> entries = LoadSaveUiModel::getSaveEntries(game);
	for (int i = 0; i < static_cast<int>(entries.size()); i++)
	{
		const LoadSaveUiEntry &entry = entries[i];
		const std::string entryTextBoxElementName = GetEntryTextBoxElementName(i);
		const UiElementInstanceID entryTextBoxElementInstID = uiManager.getElementByName(entryTextBoxElementName.c_str());
		uiManager.setTextBoxText(entryTextBoxElementInstID, entry.text.c_str());
	}
}

void LoadSaveUI::destroy()
{
	LoadSaveUiState &state = LoadSaveUI::state;
	Game &game = *state.game;
	UiManager &uiManager = game.uiManager;
	InputManager &inputManager = game.inputManager;
	Renderer &renderer = game.renderer;

	if (state.contextInstID >= 0)
	{
		uiManager.freeContext(state.contextInstID, inputManager, renderer);
		state.contextInstID = -1;
	}

	if (state.modalContextInstID >= 0)
	{
		uiManager.freeContext(state.modalContextInstID, inputManager, renderer);
		state.modalContextInstID = -1;
	}
}

void LoadSaveUI::update(double dt)
{
	// Do nothing.
}

void LoadSaveUI::onEntrySelected(int index)
{
	LoadSaveUiState &state = LoadSaveUI::state;
	Game &game = *state.game;
	UiManager &uiManager = game.uiManager;
	InputManager &inputManager = game.inputManager;
	TextureManager &textureManager = game.textureManager;
	Renderer &renderer = game.renderer;

	uiManager.clearContextElements(state.modalContextInstID, inputManager, renderer);
	uiManager.setContextEnabled(state.modalContextInstID, true);

	UiElementInitInfo modalTextBoxElementInitInfo;
	modalTextBoxElementInitInfo.name = "LoadSaveModalTextBox";
	modalTextBoxElementInitInfo.position = ArenaRenderUtils::SCREEN_CENTER;
	modalTextBoxElementInitInfo.pivotType = UiPivotType::Middle;
	modalTextBoxElementInitInfo.drawOrder = 1;

	UiTextBoxInitInfo modalTextBoxInitInfo;
	modalTextBoxInitInfo.text = "Not implemented\n(save slot " + std::to_string(index) + ")";
	modalTextBoxInitInfo.fontName = ArenaFontName::Arena;
	modalTextBoxInitInfo.defaultColor = Color(150, 97, 0);
	modalTextBoxInitInfo.alignment = TextAlignment::MiddleCenter;
	modalTextBoxInitInfo.lineSpacing = 1;
	const UiElementInstanceID modalTextBoxElementInstID = uiManager.createTextBox(modalTextBoxElementInitInfo, modalTextBoxInitInfo, state.modalContextInstID, renderer);
	const Rect modalTextBoxRect = uiManager.getTransformGlobalRect(modalTextBoxElementInstID);

	UiElementInitInfo modalImageElementInitInfo;
	modalImageElementInitInfo.name = "LoadSaveModalImage";
	modalImageElementInitInfo.position = modalTextBoxElementInitInfo.position;
	modalImageElementInitInfo.pivotType = modalTextBoxElementInitInfo.pivotType;
	modalImageElementInitInfo.drawOrder = 0;

	const int modalTextureWidth = modalTextBoxRect.width + 10;
	const int modalTextureHeight = modalTextBoxRect.height + 10;
	const UiTextureID modalTextureID = uiManager.getOrAddTexture(UiTexturePatternType::Dark, modalTextureWidth, modalTextureHeight, textureManager, renderer);
	uiManager.createImage(modalImageElementInitInfo, modalTextureID, state.modalContextInstID, renderer);

	UiElementInitInfo modalBackButtonElementInitInfo;
	modalBackButtonElementInitInfo.name = "LoadSaveModalBackButton";
	modalBackButtonElementInitInfo.sizeType = UiTransformSizeType::Manual;
	modalBackButtonElementInitInfo.size = ArenaRenderUtils::SCREEN_SIZE;

	UiButtonInitInfo modalBackButtonInitInfo;
	modalBackButtonInitInfo.callback = LoadSaveModalUI::onBackButtonSelected;
	modalBackButtonInitInfo.mouseButtonFlags = CommonUiView::ModalMouseButtonTypeFlags;
	uiManager.createButton(modalBackButtonElementInitInfo, modalBackButtonInitInfo, state.modalContextInstID);

	uiManager.addInputActionListener(InputActionName::Back, LoadSaveModalUI::onBackInputAction, LoadSaveModalUI::ContextName, inputManager);
}

void LoadSaveUI::onBackInputAction(const InputActionCallbackValues &values)
{
	if (values.performed)
	{
		Game &game = values.game;
		const GameState &gameState = game.gameState;
		if (gameState.isActiveMapValid())
		{
			game.setNextContext(PauseMenuUI::ContextName);
		}
		else
		{
			game.setNextContext(MainMenuUI::ContextName);
		}
	}
}

void LoadSaveModalUI::onBackButtonSelected(MouseButtonType mouseButtonType)
{
	LoadSaveUiState &state = LoadSaveUI::state;
	Game &game = *state.game;
	UiManager &uiManager = game.uiManager;
	uiManager.setContextEnabled(state.modalContextInstID, false);
}

void LoadSaveModalUI::onBackInputAction(const InputActionCallbackValues &values)
{
	if (values.performed)
	{
		LoadSaveModalUI::onBackButtonSelected(MouseButtonType::Left);
	}
}
