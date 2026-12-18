#pragma once

#include <functional>

#include "../Rendering/RenderTextureUtils.h"
#include "../UI/UiContext.h"
#include "../UI/UiElement.h"
#include "../UI/UiLibrary.h"

class Game;

enum class MouseButtonType;

struct CharacterEquipmentUiState
{
	Game *game;
	UiContextInstanceID contextInstID;
	UiContextInstanceID itemDetailContextInstID;
	UiContextInstanceID dropItemModalContextInstID;

	bool isArmorRatingsDirty;

	std::function<void()> dropItemCallback;

	CharacterEquipmentUiState();

	void init(Game &game);
};

namespace CharacterEquipmentUI
{
	DECLARE_UI_CONTEXT(CharacterEquipment);

	void updateArmorRatingTextBoxes();

	void onMouseScrollChanged(Game &game, MouseWheelScrollType type, Int2 position);

	void onInventoryListBoxUpButtonSelected(MouseButtonType mouseButtonType);
	void onInventoryListBoxDownButtonSelected(MouseButtonType mouseButtonType);
	void onExitButtonSelected(MouseButtonType mouseButtonType);
	void onSpellbookButtonSelected(MouseButtonType mouseButtonType);
	void onDropButtonSelected(MouseButtonType mouseButtonType);

	void onBackInputAction(const InputActionCallbackValues &values);

	constexpr std::pair<const char*, UiButtonDefinitionCallback> ButtonCallbacks[] =
	{
		DECLARE_UI_FUNC(CharacterEquipmentUI, onInventoryListBoxUpButtonSelected),
		DECLARE_UI_FUNC(CharacterEquipmentUI, onInventoryListBoxDownButtonSelected),
		DECLARE_UI_FUNC(CharacterEquipmentUI, onExitButtonSelected),
		DECLARE_UI_FUNC(CharacterEquipmentUI, onSpellbookButtonSelected),
		DECLARE_UI_FUNC(CharacterEquipmentUI, onDropButtonSelected)
	};

	constexpr std::pair<const char*, UiInputListenerDefinitionCallback> InputActionCallbacks[] =
	{
		DECLARE_UI_FUNC(CharacterEquipmentUI, onBackInputAction)
	};
}

namespace CharacterEquipmentItemDetailModalUI
{
	DECLARE_UI_CONTEXT_MODAL(CharacterEquipment, ItemDetailModal);

	void show(const char *text, Color textColor);

	void onBackButtonSelected(MouseButtonType mouseButtonType);

	void onBackInputAction(const InputActionCallbackValues &values);

	constexpr std::pair<const char*, UiButtonDefinitionCallback> ButtonCallbacks[] =
	{
		DECLARE_UI_FUNC(CharacterEquipmentItemDetailModalUI, onBackButtonSelected)
	};

	constexpr std::pair<const char*, UiInputListenerDefinitionCallback> InputActionCallbacks[] =
	{
		DECLARE_UI_FUNC(CharacterEquipmentItemDetailModalUI, onBackInputAction)
	};
}

namespace CharacterEquipmentDropItemModalUI
{
	DECLARE_UI_CONTEXT_MODAL(CharacterEquipment, DropItemModal);

	void show(const char *titleText, const std::function<void()> &confirmCallback);

	void onYesButtonSelected(MouseButtonType mouseButtonType);
	void onNoButtonSelected(MouseButtonType mouseButtonType);

	void onBackInputAction(const InputActionCallbackValues &values);

	constexpr std::pair<const char*, UiButtonDefinitionCallback> ButtonCallbacks[] =
	{
		DECLARE_UI_FUNC(CharacterEquipmentDropItemModalUI, onYesButtonSelected),
		DECLARE_UI_FUNC(CharacterEquipmentDropItemModalUI, onNoButtonSelected)
	};

	constexpr std::pair<const char*, UiInputListenerDefinitionCallback> InputActionCallbacks[] =
	{
		DECLARE_UI_FUNC(CharacterEquipmentDropItemModalUI, onBackInputAction)
	};
}
