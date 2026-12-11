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
	UiContextInstanceID textPopUpContextInstID;
	UiContextInstanceID searchInputPopUpContextInstID;
	UiContextInstanceID searchResultsPopUpContextInstID;
	UiContextInstanceID diseaseWarningPopUpContextInstID;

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
	void showTextPopUp(const char *str);
	void showDiseaseWarningPopUp();
	void onPauseChanged(bool paused);

	void onSearchResultsListLocationSelected(int locationID);

	void onMouseMotion(Game &game, int dx, int dy);

	void onFullscreenButtonSelected(MouseButtonType mouseButtonType);

	void onBackInputAction(const InputActionCallbackValues &values);

	void onTextPopUpBackButtonSelected(MouseButtonType mouseButtonType);
	void onTextPopUpBackInputAction(const InputActionCallbackValues &values);

	void onSearchInputBackButtonSelected(MouseButtonType mouseButtonType);
	void onSearchInputTextInput(const std::string_view text);
	void onSearchInputAcceptInputAction(const InputActionCallbackValues &values);
	void onSearchInputBackInputAction(const InputActionCallbackValues &values);
	void onSearchInputBackspaceInputAction(const InputActionCallbackValues &values);

	void onSearchResultsListBoxUpButtonSelected(MouseButtonType mouseButtonType);
	void onSearchResultsListBoxDownButtonSelected(MouseButtonType mouseButtonType);
	void onSearchResultsBackButtonSelected(MouseButtonType mouseButtonType);
	void onSearchResultsMouseScrollChanged(Game &game, MouseWheelScrollType type, Int2 position);
	void onSearchResultsBackInputAction(const InputActionCallbackValues &values);

	void onDiseaseWarningYesButtonSelected(MouseButtonType mouseButtonType);
	void onDiseaseWarningNoButtonSelected(MouseButtonType mouseButtonType);
	void onDiseaseWarningBackInputAction(const InputActionCallbackValues &values);

	constexpr std::pair<const char*, UiButtonDefinitionCallback> ButtonCallbacks[] =
	{
		DECLARE_UI_FUNC(ProvinceMapUI, onFullscreenButtonSelected),
		
		DECLARE_UI_FUNC(ProvinceMapUI, onTextPopUpBackButtonSelected),
		
		DECLARE_UI_FUNC(ProvinceMapUI, onSearchInputBackButtonSelected),
		
		DECLARE_UI_FUNC(ProvinceMapUI, onSearchResultsListBoxUpButtonSelected),
		DECLARE_UI_FUNC(ProvinceMapUI, onSearchResultsListBoxDownButtonSelected),
		DECLARE_UI_FUNC(ProvinceMapUI, onSearchResultsBackButtonSelected),
		
		DECLARE_UI_FUNC(ProvinceMapUI, onDiseaseWarningYesButtonSelected),
		DECLARE_UI_FUNC(ProvinceMapUI, onDiseaseWarningNoButtonSelected)
	};

	constexpr std::pair<const char*, UiInputListenerDefinitionCallback> InputActionCallbacks[] =
	{
		DECLARE_UI_FUNC(ProvinceMapUI, onBackInputAction),
		
		DECLARE_UI_FUNC(ProvinceMapUI, onTextPopUpBackInputAction),
		
		DECLARE_UI_FUNC(ProvinceMapUI, onSearchInputAcceptInputAction),
		DECLARE_UI_FUNC(ProvinceMapUI, onSearchInputBackInputAction),
		DECLARE_UI_FUNC(ProvinceMapUI, onSearchInputBackspaceInputAction),
		
		DECLARE_UI_FUNC(ProvinceMapUI, onSearchResultsBackInputAction),
		
		DECLARE_UI_FUNC(ProvinceMapUI, onDiseaseWarningBackInputAction)
	};
}
