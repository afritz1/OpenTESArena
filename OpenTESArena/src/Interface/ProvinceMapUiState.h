#pragma once

#include "../Rendering/RenderTextureUtils.h"
#include "../UI/AnimationState.h"
#include "../UI/UiContext.h"
#include "../UI/UiElement.h"
#include "../UI/UiLibrary.h"

class Game;

enum class MouseButtonType;

struct ProvinceMapLocationTextures
{
	UiTextureID textureID, playerCurrentTextureID, travelDestinationTextureID;

	ProvinceMapLocationTextures();

	void init(UiTextureID textureID, UiTextureID playerCurrentTextureID, UiTextureID travelDestinationTextureID, Renderer &renderer);
	void free(Renderer &renderer);
};

struct ProvinceMapUiState
{
	Game *game;
	UiContextInstanceID contextInstID;
	UiContextInstanceID textModalContextInstID;
	UiContextInstanceID searchInputModalContextInstID;
	UiContextInstanceID searchResultsModalContextInstID;
	UiContextInstanceID diseaseWarningModalContextInstID;

	UiTextureID backgroundTextureID;

	ProvinceMapLocationTextures cityStateTextures, townTextures, villageTextures, dungeonTextures, staffDungeonTextures;
	AnimationState blinkState;
	ProvinceDefinitionID provinceDefID;
	int hoveredLocationID;

	ProvinceMapUiState();

	void init(Game &game);
	void freeTextures(Renderer &renderer);
};

namespace ProvinceMapUI
{
	DECLARE_UI_CONTEXT(ProvinceMap);

	void initLocationIconUI(ProvinceDefinitionID provinceDefID);
	void updateHoveredLocationID(Int2 originalPosition);
	void updateLocationHighlights();
	void trySelectLocation(int selectedLocationID);
	void beginFastTravel();
	void onPauseChanged(bool paused);

	void onMouseMotion(Game &game, int dx, int dy);

	void onFullscreenButtonSelected(MouseButtonType mouseButtonType);

	void onBackInputAction(const InputActionCallbackValues &values);

	constexpr std::pair<const char*, UiButtonDefinitionCallback> ButtonCallbacks[] =
	{
		DECLARE_UI_FUNC(ProvinceMapUI, onFullscreenButtonSelected)
	};

	constexpr std::pair<const char*, UiInputListenerDefinitionCallback> InputActionCallbacks[] =
	{
		DECLARE_UI_FUNC(ProvinceMapUI, onBackInputAction)
	};
}

namespace ProvinceMapTextModalUI
{
	DECLARE_UI_CONTEXT_MODAL(ProvinceMap, TextModal);

	void show(const char *str);

	void onBackButtonSelected(MouseButtonType mouseButtonType);
	void onBackInputAction(const InputActionCallbackValues &values);

	constexpr std::pair<const char*, UiButtonDefinitionCallback> ButtonCallbacks[] =
	{
		DECLARE_UI_FUNC(ProvinceMapTextModalUI, onBackButtonSelected)
	};

	constexpr std::pair<const char*, UiInputListenerDefinitionCallback> InputActionCallbacks[] =
	{
		DECLARE_UI_FUNC(ProvinceMapTextModalUI, onBackInputAction)
	};
}

namespace ProvinceMapSearchInputModalUI
{
	DECLARE_UI_CONTEXT_MODAL(ProvinceMap, SearchInputModal);

	void onBackButtonSelected(MouseButtonType mouseButtonType);

	void onAcceptInputAction(const InputActionCallbackValues &values);
	void onBackInputAction(const InputActionCallbackValues &values);
	void onBackspaceInputAction(const InputActionCallbackValues &values);

	void onTextInput(const std::string_view text);

	constexpr std::pair<const char*, UiButtonDefinitionCallback> ButtonCallbacks[] =
	{
		DECLARE_UI_FUNC(ProvinceMapSearchInputModalUI, onBackButtonSelected)
	};

	constexpr std::pair<const char*, UiInputListenerDefinitionCallback> InputActionCallbacks[] =
	{
		DECLARE_UI_FUNC(ProvinceMapSearchInputModalUI, onAcceptInputAction),
		DECLARE_UI_FUNC(ProvinceMapSearchInputModalUI, onBackInputAction),
		DECLARE_UI_FUNC(ProvinceMapSearchInputModalUI, onBackspaceInputAction)
	};
}

namespace ProvinceMapSearchResultsModalUI
{
	DECLARE_UI_CONTEXT_MODAL(ProvinceMap, SearchResultsModal);

	void onListLocationSelected(int locationID);

	void onListBoxUpButtonSelected(MouseButtonType mouseButtonType);
	void onListBoxDownButtonSelected(MouseButtonType mouseButtonType);
	void onBackButtonSelected(MouseButtonType mouseButtonType);

	void onBackInputAction(const InputActionCallbackValues &values);

	void onMouseScrollChanged(Game &game, MouseWheelScrollType type, Int2 position);

	constexpr std::pair<const char*, UiButtonDefinitionCallback> ButtonCallbacks[] =
	{
		DECLARE_UI_FUNC(ProvinceMapSearchResultsModalUI, onListBoxUpButtonSelected),
		DECLARE_UI_FUNC(ProvinceMapSearchResultsModalUI, onListBoxDownButtonSelected),
		DECLARE_UI_FUNC(ProvinceMapSearchResultsModalUI, onBackButtonSelected)
	};

	constexpr std::pair<const char*, UiInputListenerDefinitionCallback> InputActionCallbacks[] =
	{
		DECLARE_UI_FUNC(ProvinceMapSearchResultsModalUI, onBackInputAction)
	};
}

namespace ProvinceMapDiseaseWarningModalUI
{
	DECLARE_UI_CONTEXT_MODAL(ProvinceMap, DiseaseWarningModal);

	void show();

	void onYesButtonSelected(MouseButtonType mouseButtonType);
	void onNoButtonSelected(MouseButtonType mouseButtonType);

	void onBackInputAction(const InputActionCallbackValues &values);

	constexpr std::pair<const char*, UiButtonDefinitionCallback> ButtonCallbacks[] =
	{
		DECLARE_UI_FUNC(ProvinceMapDiseaseWarningModalUI, onYesButtonSelected),
		DECLARE_UI_FUNC(ProvinceMapDiseaseWarningModalUI, onNoButtonSelected)
	};

	constexpr std::pair<const char*, UiInputListenerDefinitionCallback> InputActionCallbacks[] =
	{
		DECLARE_UI_FUNC(ProvinceMapDiseaseWarningModalUI, onBackInputAction)
	};
}
