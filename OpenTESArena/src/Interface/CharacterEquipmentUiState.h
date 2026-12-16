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

	void showItemDetail(const char *text, Color textColor);
	void showDropItemMessageBox(const char *titleText, const std::function<void()> &confirmCallback);

	void onMouseScrollChanged(Game &game, MouseWheelScrollType type, Int2 position);

	void onInventoryListBoxUpButtonSelected(MouseButtonType mouseButtonType);
	void onInventoryListBoxDownButtonSelected(MouseButtonType mouseButtonType);
	void onExitButtonSelected(MouseButtonType mouseButtonType);
	void onSpellbookButtonSelected(MouseButtonType mouseButtonType);
	void onDropButtonSelected(MouseButtonType mouseButtonType);

	void onBackInputAction(const InputActionCallbackValues &values);
	
	void onItemDetailBackButtonSelected(MouseButtonType mouseButtonType);
	void onItemDetailBackInputAction(const InputActionCallbackValues &values);

	void onDropItemModalYesButtonSelected(MouseButtonType mouseButtonType);
	void onDropItemModalNoButtonSelected(MouseButtonType mouseButtonType);
	void onDropItemModalBackInputAction(const InputActionCallbackValues &values);

	constexpr std::pair<const char*, UiButtonDefinitionCallback> ButtonCallbacks[] =
	{
		DECLARE_UI_FUNC(CharacterEquipmentUI, onInventoryListBoxUpButtonSelected),
		DECLARE_UI_FUNC(CharacterEquipmentUI, onInventoryListBoxDownButtonSelected),
		DECLARE_UI_FUNC(CharacterEquipmentUI, onExitButtonSelected),
		DECLARE_UI_FUNC(CharacterEquipmentUI, onSpellbookButtonSelected),
		DECLARE_UI_FUNC(CharacterEquipmentUI, onDropButtonSelected),

		DECLARE_UI_FUNC(CharacterEquipmentUI, onItemDetailBackButtonSelected),
		
		DECLARE_UI_FUNC(CharacterEquipmentUI, onDropItemModalYesButtonSelected),
		DECLARE_UI_FUNC(CharacterEquipmentUI, onDropItemModalNoButtonSelected)
	};

	constexpr std::pair<const char*, UiInputListenerDefinitionCallback> InputActionCallbacks[] =
	{
		DECLARE_UI_FUNC(CharacterEquipmentUI, onBackInputAction),
		
		DECLARE_UI_FUNC(CharacterEquipmentUI, onItemDetailBackInputAction),

		DECLARE_UI_FUNC(CharacterEquipmentUI, onDropItemModalBackInputAction)
	};
}
