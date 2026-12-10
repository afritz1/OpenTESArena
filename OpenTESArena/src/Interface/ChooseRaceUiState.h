#pragma once

#include "../UI/UiContext.h"
#include "../UI/UiElement.h"
#include "../UI/UiLibrary.h"

class Game;

enum class MouseButtonType;

struct ChooseRaceUiState
{
	Game *game;
	UiContextInstanceID contextInstID;
	UiContextInstanceID initialPopUpContextInstID;
	UiContextInstanceID provinceConfirmContextInstID;
	UiContextInstanceID provinceConfirmed1ContextInstID;
	UiContextInstanceID provinceConfirmed2ContextInstID;
	UiContextInstanceID provinceConfirmed3ContextInstID;
	UiContextInstanceID provinceConfirmed4ContextInstID;

	double openingScrollCurrentSeconds;

	ChooseRaceUiState();

	void init(Game &game);
};

namespace ChooseRaceUI
{
	DECLARE_UI_CONTEXT(ChooseRace);

	double getOpeningScrollProgressPercent();
	bool isOpeningScrollAnimating();

	void onMouseButtonChanged(Game &game, MouseButtonType mouseButtonType, Int2 position, bool pressed);

	void onBackInputAction(const InputActionCallbackValues &values);

	void onInitialPopUpBackButtonSelected(MouseButtonType mouseButtonType);
	void onInitialPopUpBackInputAction(const InputActionCallbackValues &values);

	void onProvinceConfirmPopUpAcceptButtonSelected(MouseButtonType mouseButtonType);
	void onProvinceConfirmPopUpCancelButtonSelected(MouseButtonType mouseButtonType);
	void onProvinceConfirmPopUpBackInputAction(const InputActionCallbackValues &values);

	void onProvinceConfirmed1PopUpBackButtonSelected(MouseButtonType mouseButtonType);
	void onProvinceConfirmed2PopUpBackButtonSelected(MouseButtonType mouseButtonType);
	void onProvinceConfirmed3PopUpBackButtonSelected(MouseButtonType mouseButtonType);
	void onProvinceConfirmed4PopUpBackButtonSelected(MouseButtonType mouseButtonType);
	void onProvinceConfirmed1PopUpBackInputAction(const InputActionCallbackValues &values);
	void onProvinceConfirmed2PopUpBackInputAction(const InputActionCallbackValues &values);
	void onProvinceConfirmed3PopUpBackInputAction(const InputActionCallbackValues &values);
	void onProvinceConfirmed4PopUpBackInputAction(const InputActionCallbackValues &values);

	constexpr std::pair<const char*, UiButtonDefinitionCallback> ButtonCallbacks[] =
	{
		DECLARE_UI_FUNC(ChooseRaceUI, onInitialPopUpBackButtonSelected),
		
		DECLARE_UI_FUNC(ChooseRaceUI, onProvinceConfirmPopUpAcceptButtonSelected),
		DECLARE_UI_FUNC(ChooseRaceUI, onProvinceConfirmPopUpCancelButtonSelected),

		DECLARE_UI_FUNC(ChooseRaceUI, onProvinceConfirmed1PopUpBackButtonSelected),
		DECLARE_UI_FUNC(ChooseRaceUI, onProvinceConfirmed2PopUpBackButtonSelected),
		DECLARE_UI_FUNC(ChooseRaceUI, onProvinceConfirmed3PopUpBackButtonSelected),
		DECLARE_UI_FUNC(ChooseRaceUI, onProvinceConfirmed4PopUpBackButtonSelected)
	};

	constexpr std::pair<const char*, UiInputListenerDefinitionCallback> InputActionCallbacks[] =
	{
		DECLARE_UI_FUNC(ChooseRaceUI, onBackInputAction),
		
		DECLARE_UI_FUNC(ChooseRaceUI, onInitialPopUpBackInputAction),
		
		DECLARE_UI_FUNC(ChooseRaceUI, onProvinceConfirmPopUpBackInputAction),
		
		DECLARE_UI_FUNC(ChooseRaceUI, onProvinceConfirmed1PopUpBackInputAction),
		DECLARE_UI_FUNC(ChooseRaceUI, onProvinceConfirmed2PopUpBackInputAction),
		DECLARE_UI_FUNC(ChooseRaceUI, onProvinceConfirmed3PopUpBackInputAction),
		DECLARE_UI_FUNC(ChooseRaceUI, onProvinceConfirmed4PopUpBackInputAction)
	};
}
