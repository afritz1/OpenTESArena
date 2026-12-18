#pragma once

#include <vector>

#include "UiElement.h"
#include "../Input/InputManager.h"

class Game;
class Renderer;
class UiManager;

#define DECLARE_UI_CONTEXT(name) \
static constexpr const char ContextName[] = #name; \
static constexpr const char NamespaceString[] = #name "UI"; \
inline name##UiState state; \
void create(Game &game); \
void destroy(); \
void update(double dt)

#define DECLARE_UI_CONTEXT_MODAL(parentName, modalName) \
static constexpr const char ContextName[] = #parentName "_" #modalName; \
static constexpr const char NamespaceString[] = #parentName #modalName "UI"

// For buttons and input actions.
#define DECLARE_UI_FUNC(contextName, functionName) { #functionName, contextName::functionName }

using UiContextInstanceID = int;

using UiContextBeginCallback = void(*)(Game &game);
using UiContextEndCallback = void(*)();
using UiContextUpdateCallback = void(*)(double dt);

struct UiContextInitInfo
{
	std::string name;
	int drawOrder;

	UiContextInitInfo();
};

// Owns various handles for a UI context which can be used with game logic for activating/deactivating elements, etc..
struct UiContext
{
	std::string name;
	int drawOrder;
	bool enabled; // Allowed to draw, and if top-most, allowed to update and hear input events.

	std::vector<UiElementInstanceID> imageElementInstIDs;
	std::vector<UiElementInstanceID> imageSlicedElementInstIDs;
	std::vector<UiElementInstanceID> textBoxElementInstIDs;
	std::vector<UiElementInstanceID> listBoxElementInstIDs;
	std::vector<UiElementInstanceID> messageBoxElementInstIDs;
	std::vector<UiElementInstanceID> buttonElementInstIDs;

	std::vector<InputListenerID> inputActionListenerIDs;
	std::vector<InputListenerID> mouseButtonChangedListenerIDs;
	std::vector<InputListenerID> mouseButtonHeldListenerIDs;
	std::vector<InputListenerID> mouseScrollChangedListenerIDs;
	std::vector<InputListenerID> mouseMotionListenerIDs;
	std::vector<InputListenerID> applicationExitListenerIDs;
	std::vector<InputListenerID> windowResizedListenerIDs;
	std::vector<InputListenerID> renderTargetsResetListenerIDs;
	std::vector<InputListenerID> textInputListenerIDs;

	UiContext();
};
