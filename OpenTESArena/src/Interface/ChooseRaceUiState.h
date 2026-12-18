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
	UiContextInstanceID initialModalContextInstID;
	UiContextInstanceID provinceConfirmModalContextInstID;
	UiContextInstanceID provinceConfirmed1ModalContextInstID;
	UiContextInstanceID provinceConfirmed2ModalContextInstID;
	UiContextInstanceID provinceConfirmed3ModalContextInstID;
	UiContextInstanceID provinceConfirmed4ModalContextInstID;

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

	constexpr std::pair<const char*, UiButtonDefinitionCallback> ButtonCallbacks[] =
	{
		{ "", UiButtonDefinitionCallback() }
	};

	constexpr std::pair<const char*, UiInputListenerDefinitionCallback> InputActionCallbacks[] =
	{
		DECLARE_UI_FUNC(ChooseRaceUI, onBackInputAction)
	};
}

namespace ChooseRaceInitialModalUI
{
	DECLARE_UI_CONTEXT_MODAL(ChooseRace, InitialModal);

	void onBackButtonSelected(MouseButtonType mouseButtonType);

	void onBackInputAction(const InputActionCallbackValues &values);

	constexpr std::pair<const char*, UiButtonDefinitionCallback> ButtonCallbacks[] =
	{
		DECLARE_UI_FUNC(ChooseRaceInitialModalUI, onBackButtonSelected)
	};

	constexpr std::pair<const char*, UiInputListenerDefinitionCallback> InputActionCallbacks[] =
	{
		DECLARE_UI_FUNC(ChooseRaceInitialModalUI, onBackInputAction)
	};
}

namespace ChooseRaceProvinceConfirmModalUI
{
	DECLARE_UI_CONTEXT_MODAL(ChooseRace, ProvinceConfirmModal);

	void onAcceptButtonSelected(MouseButtonType mouseButtonType);
	void onCancelButtonSelected(MouseButtonType mouseButtonType);

	void onBackInputAction(const InputActionCallbackValues &values);

	constexpr std::pair<const char*, UiButtonDefinitionCallback> ButtonCallbacks[] =
	{
		DECLARE_UI_FUNC(ChooseRaceProvinceConfirmModalUI, onAcceptButtonSelected),
		DECLARE_UI_FUNC(ChooseRaceProvinceConfirmModalUI, onCancelButtonSelected)
	};

	constexpr std::pair<const char*, UiInputListenerDefinitionCallback> InputActionCallbacks[] =
	{
		DECLARE_UI_FUNC(ChooseRaceProvinceConfirmModalUI, onBackInputAction)
	};
}

namespace ChooseRaceProvinceConfirmed1ModalUI
{
	DECLARE_UI_CONTEXT_MODAL(ChooseRace, ProvinceConfirmed1Modal);

	void onBackButtonSelected(MouseButtonType mouseButtonType);

	void onBackInputAction(const InputActionCallbackValues &values);

	constexpr std::pair<const char*, UiButtonDefinitionCallback> ButtonCallbacks[] =
	{
		DECLARE_UI_FUNC(ChooseRaceProvinceConfirmed1ModalUI, onBackButtonSelected)
	};

	constexpr std::pair<const char*, UiInputListenerDefinitionCallback> InputActionCallbacks[] =
	{
		DECLARE_UI_FUNC(ChooseRaceProvinceConfirmed1ModalUI, onBackInputAction)
	};
}

namespace ChooseRaceProvinceConfirmed2ModalUI
{
	DECLARE_UI_CONTEXT_MODAL(ChooseRace, ProvinceConfirmed2Modal);

	void onBackButtonSelected(MouseButtonType mouseButtonType);

	void onBackInputAction(const InputActionCallbackValues &values);

	constexpr std::pair<const char*, UiButtonDefinitionCallback> ButtonCallbacks[] =
	{
		DECLARE_UI_FUNC(ChooseRaceProvinceConfirmed2ModalUI, onBackButtonSelected)
	};

	constexpr std::pair<const char*, UiInputListenerDefinitionCallback> InputActionCallbacks[] =
	{
		DECLARE_UI_FUNC(ChooseRaceProvinceConfirmed2ModalUI, onBackInputAction)
	};
}

namespace ChooseRaceProvinceConfirmed3ModalUI
{
	DECLARE_UI_CONTEXT_MODAL(ChooseRace, ProvinceConfirmed3Modal);

	void onBackButtonSelected(MouseButtonType mouseButtonType);

	void onBackInputAction(const InputActionCallbackValues &values);

	constexpr std::pair<const char*, UiButtonDefinitionCallback> ButtonCallbacks[] =
	{
		DECLARE_UI_FUNC(ChooseRaceProvinceConfirmed3ModalUI, onBackButtonSelected)
	};

	constexpr std::pair<const char*, UiInputListenerDefinitionCallback> InputActionCallbacks[] =
	{
		DECLARE_UI_FUNC(ChooseRaceProvinceConfirmed3ModalUI, onBackInputAction)
	};
}

namespace ChooseRaceProvinceConfirmed4ModalUI
{
	DECLARE_UI_CONTEXT_MODAL(ChooseRace, ProvinceConfirmed4Modal);

	void onBackButtonSelected(MouseButtonType mouseButtonType);

	void onBackInputAction(const InputActionCallbackValues &values);

	constexpr std::pair<const char*, UiButtonDefinitionCallback> ButtonCallbacks[] =
	{
		DECLARE_UI_FUNC(ChooseRaceProvinceConfirmed4ModalUI, onBackButtonSelected)
	};

	constexpr std::pair<const char*, UiInputListenerDefinitionCallback> InputActionCallbacks[] =
	{
		DECLARE_UI_FUNC(ChooseRaceProvinceConfirmed4ModalUI, onBackInputAction)
	};
}
