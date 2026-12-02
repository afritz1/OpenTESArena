#include <algorithm>
#include <array>
#include <cmath>
#include <optional>
#include <type_traits>

#include "InputActionType.h"
#include "InputManager.h"
#include "InputStateType.h"
#include "../Game/Game.h"
#include "../Rendering/Renderer.h"

#include "components/debug/Debug.h"

namespace
{
	// Supported mouse buttons used by the game.
	constexpr std::array<MouseButtonType, 2> MouseButtonTypes =
	{
		MouseButtonType::Left,
		MouseButtonType::Right
	};

	uint16_t GetFilteredSdlKeymod(uint16_t keymod)
	{
		// Ignore Num/Caps/Scroll Lock.
		return keymod & 0x0FFF;
	}

	int GetSdlMouseButton(MouseButtonType buttonType)
	{
		switch (buttonType)
		{
		case MouseButtonType::Left:
			return SDL_BUTTON_LEFT;
		case MouseButtonType::Right:
			return SDL_BUTTON_RIGHT;
		default:
			DebugUnhandledReturnMsg(int, std::to_string(static_cast<int>(buttonType)));
		}
	}

	std::optional<MouseButtonType> GetMouseButtonType(int sdlMouseButton)
	{
		switch (sdlMouseButton)
		{
		case SDL_BUTTON_LEFT:
			return MouseButtonType::Left;
		case SDL_BUTTON_RIGHT:
			return MouseButtonType::Right;
		default:
			return std::nullopt;
		}
	}
}

void InputListenerLookupEntry::init(InputListenerType type, int index)
{
	this->type = type;
	this->index = index;
}

void InputActionListenerEntry::init(const std::string &actionName, const InputActionCallback &callback, const std::string &contextName)
{
	this->actionName = actionName;
	this->callback = callback;
	this->contextName = contextName;
	this->enabled = true;
}

void InputActionListenerEntry::reset()
{
	this->actionName.clear();
	this->callback = [](const InputActionCallbackValues&) { };
	this->contextName.clear();
	this->enabled = false;
}

void MouseButtonChangedListenerEntry::init(const MouseButtonChangedCallback &callback, const std::string &contextName)
{
	this->callback = callback;
	this->contextName = contextName;
	this->enabled = true;
}

void MouseButtonChangedListenerEntry::reset()
{
	this->callback = [](Game&, MouseButtonType, const Int2&, bool) { };
	this->contextName.clear();
	this->enabled = false;
}

void MouseButtonHeldListenerEntry::init(const MouseButtonHeldCallback &callback, const std::string &contextName)
{
	this->callback = callback;
	this->contextName = contextName;
	this->enabled = true;
}

void MouseButtonHeldListenerEntry::reset()
{
	this->callback = [](Game&, MouseButtonType, const Int2&, double) { };
	this->contextName.clear();
	this->enabled = false;
}

void MouseScrollChangedListenerEntry::init(const MouseScrollChangedCallback &callback, const std::string &contextName)
{
	this->callback = callback;
	this->contextName = contextName;
	this->enabled = true;
}

void MouseScrollChangedListenerEntry::reset()
{
	this->callback = [](Game&, MouseWheelScrollType, const Int2&) { };
	this->contextName.clear();
	this->enabled = false;
}

void MouseMotionListenerEntry::init(const MouseMotionCallback &callback, const std::string &contextName)
{
	this->callback = callback;
	this->contextName = contextName;
	this->enabled = true;
}

void MouseMotionListenerEntry::reset()
{
	this->callback = [](Game&, int, int) { };
	this->contextName.clear();
	this->enabled = false;
}

void ApplicationExitListenerEntry::init(const ApplicationExitCallback &callback, const std::string &contextName)
{
	this->callback = callback;
	this->contextName = contextName;
	this->enabled = true;
}

void ApplicationExitListenerEntry::reset()
{
	this->callback = []() { };
	this->contextName.clear();
	this->enabled = false;
}

void WindowResizedListenerEntry::init(const WindowResizedCallback &callback, const std::string &contextName)
{
	this->callback = callback;
	this->contextName = contextName;
	this->enabled = true;
}

void WindowResizedListenerEntry::reset()
{
	this->callback = [](int, int) { };
	this->contextName.clear();
	this->enabled = false;
}

void RenderTargetsResetListenerEntry::init(const RenderTargetsResetCallback &callback, const std::string &contextName)
{
	this->callback = callback;
	this->contextName = contextName;
	this->enabled = true;
}

void RenderTargetsResetListenerEntry::reset()
{
	this->callback = []() { };
	this->contextName.clear();
	this->enabled = false;
}

void TextInputListenerEntry::init(const TextInputCallback &callback, const std::string &contextName)
{
	this->callback = callback;
	this->contextName = contextName;
	this->enabled = true;
}

void TextInputListenerEntry::reset()
{
	this->callback = [](const std::string_view&) { };
	this->contextName.clear();
	this->enabled = false;
}

InputManager::InputManager()
	: mouseDelta(0, 0)
{
	this->nextListenerID = 0;
	this->logicalToPixelScale = 0.0;
	this->secondsSincePreviousCombatMousePosition = 0.0;
}

void InputManager::init(double logicalToPixelScale)
{
	DebugLog("Initializing.");

	// Add input action maps to be enabled/disabled as needed.
	this->inputActionMaps = InputActionMap::loadDefaultMaps();

	this->logicalToPixelScale = logicalToPixelScale;

	// Disable text input mode (for some reason it's on by default)?
	this->setTextInputMode(false);
}

bool InputManager::isKeyEvent(const SDL_Event &e) const
{
	return ((e.type == SDL_KEYDOWN) || (e.type == SDL_KEYUP)) && (e.key.repeat == 0);
}

bool InputManager::keyPressed(const SDL_Event &e, SDL_Keycode keycode) const
{
	return (e.type == SDL_KEYDOWN) && (e.key.keysym.sym == keycode) && (e.key.repeat == 0);
}

bool InputManager::keyReleased(const SDL_Event &e, SDL_Keycode keycode) const
{
	return (e.type == SDL_KEYUP) && (e.key.keysym.sym == keycode);
}

bool InputManager::keyIsDown(SDL_Scancode scancode) const
{
	const uint8_t *keys = SDL_GetKeyboardState(nullptr);
	return keys[scancode] != 0;
}

bool InputManager::keyIsUp(SDL_Scancode scancode) const
{
	const uint8_t *keys = SDL_GetKeyboardState(nullptr);
	return keys[scancode] == 0;
}

bool InputManager::isMouseButtonEvent(const SDL_Event &e) const
{
	return (e.type == SDL_MOUSEBUTTONDOWN) || (e.type == SDL_MOUSEBUTTONUP);
}

bool InputManager::isMouseWheelEvent(const SDL_Event &e) const
{
	return e.type == SDL_MOUSEWHEEL;
}

bool InputManager::isMouseMotionEvent(const SDL_Event &e) const
{
	return e.type == SDL_MOUSEMOTION;
}

bool InputManager::mouseButtonPressed(const SDL_Event &e, uint8_t button) const
{
	return (e.type == SDL_MOUSEBUTTONDOWN) && (e.button.button == button);
}

bool InputManager::mouseButtonReleased(const SDL_Event &e, uint8_t button) const
{
	return (e.type == SDL_MOUSEBUTTONUP) && (e.button.button == button);
}

bool InputManager::mouseButtonIsDown(uint8_t button) const
{
	const uint32_t mouse = SDL_GetMouseState(nullptr, nullptr);
	return (mouse & SDL_BUTTON(button)) != 0;
}

bool InputManager::mouseButtonIsUp(uint8_t button) const
{
	const uint32_t mouse = SDL_GetMouseState(nullptr, nullptr);
	return (mouse & SDL_BUTTON(button)) == 0;
}

bool InputManager::mouseWheeledUp(const SDL_Event &e) const
{
	return (e.type == SDL_MOUSEWHEEL) && (e.wheel.y > 0);
}

bool InputManager::mouseWheeledDown(const SDL_Event &e) const
{
	return (e.type == SDL_MOUSEWHEEL) && (e.wheel.y < 0);
}

bool InputManager::applicationExit(const SDL_Event &e) const
{
	return e.type == SDL_QUIT;
}

bool InputManager::windowResized(const SDL_Event &e) const
{
	return (e.type == SDL_WINDOWEVENT) && ((e.window.event == SDL_WINDOWEVENT_RESIZED) || (e.window.event == SDL_WINDOWEVENT_SIZE_CHANGED));
}

bool InputManager::renderTargetsReset(const SDL_Event &e) const
{
	return e.type == SDL_RENDER_TARGETS_RESET;
}

bool InputManager::renderDeviceReset(const SDL_Event &e) const
{
	return e.type == SDL_RENDER_DEVICE_RESET;
}

bool InputManager::isTextInput(const SDL_Event &e) const
{
	return e.type == SDL_TEXTINPUT;
}

InputListenerID InputManager::getNextListenerID()
{
	InputListenerID listenerID;
	if (!this->freedListenerIDs.empty())
	{
		listenerID = this->freedListenerIDs.back();
		this->freedListenerIDs.pop_back();
	}
	else
	{
		listenerID = this->nextListenerID;
		this->nextListenerID++;
	}

	return listenerID;
}

Int2 InputManager::getMousePosition() const
{
	int logicalX, logicalY;
	SDL_GetMouseState(&logicalX, &logicalY);

	const int pixelX = static_cast<int>(static_cast<double>(logicalX) * this->logicalToPixelScale);
	const int pixelY = static_cast<int>(static_cast<double>(logicalY) * this->logicalToPixelScale);
	return Int2(pixelX, pixelY);
}

Int2 InputManager::getMouseDelta() const
{
	return this->mouseDelta;
}

Int2 InputManager::getPreviousCombatMousePosition() const
{
	return this->previousCombatMousePosition;
}

bool InputManager::setInputActionMapActive(const std::string &name, bool active)
{
	const auto iter = std::find_if(this->inputActionMaps.begin(), this->inputActionMaps.end(),
		[&name](const InputActionMap &map)
	{
		return map.name == name;
	});

	if (iter != this->inputActionMaps.end())
	{
		InputActionMap &map = *iter;
		map.active = active;
		return true;
	}
	else
	{
		DebugLogWarning("Couldn't find input action map \"" + name + "\".");
		return false;
	}
}

template<typename EntryType, typename CallbackType>
InputListenerID InputManager::addListenerInternal(CallbackType &&callback, InputListenerType listenerType, const std::string &contextName,
	std::vector<EntryType> &listeners, std::vector<int> &freedListenerIndices)
{
	int insertIndex;
	if (!freedListenerIndices.empty())
	{
		insertIndex = freedListenerIndices.back();
		freedListenerIndices.pop_back();
	}
	else
	{
		insertIndex = static_cast<int>(listeners.size());
		listeners.emplace_back(EntryType());
	}

	DebugAssertIndex(listeners, insertIndex);
	EntryType &listenerEntry = listeners[insertIndex];
	listenerEntry.init(callback, contextName);

	const InputListenerID listenerID = this->getNextListenerID();

	InputListenerLookupEntry lookupEntry;
	lookupEntry.init(listenerType, insertIndex);
	this->listenerLookupEntries.emplace(listenerID, std::move(lookupEntry));

	return listenerID;
}

InputListenerID InputManager::addInputActionListener(const std::string &actionName, const InputActionCallback &callback, const std::string &contextName)
{
	int insertIndex;
	if (!this->freedInputActionListenerIndices.empty())
	{
		insertIndex = this->freedInputActionListenerIndices.back();
		this->freedInputActionListenerIndices.pop_back();
	}
	else
	{
		insertIndex = static_cast<int>(this->inputActionListeners.size());
		this->inputActionListeners.emplace_back(InputActionListenerEntry());
	}

	DebugAssertIndex(this->inputActionListeners, insertIndex);
	InputActionListenerEntry &listenerEntry = this->inputActionListeners[insertIndex];
	listenerEntry.init(actionName, callback, contextName);

	const InputListenerID listenerID = this->getNextListenerID();

	InputListenerLookupEntry lookupEntry;
	lookupEntry.init(InputListenerType::InputAction, insertIndex);
	this->listenerLookupEntries.emplace(listenerID, std::move(lookupEntry));

	return listenerID;
}

InputListenerID InputManager::addMouseButtonChangedListener(const MouseButtonChangedCallback &callback, const std::string &contextName)
{
	return this->addListenerInternal(callback, InputListenerType::MouseButtonChanged, contextName,
		this->mouseButtonChangedListeners, this->freedMouseButtonChangedListenerIndices);
}

InputListenerID InputManager::addMouseButtonHeldListener(const MouseButtonHeldCallback &callback, const std::string &contextName)
{
	return this->addListenerInternal(callback, InputListenerType::MouseButtonHeld, contextName,
		this->mouseButtonHeldListeners, this->freedMouseButtonHeldListenerIndices);
}

InputListenerID InputManager::addMouseScrollChangedListener(const MouseScrollChangedCallback &callback, const std::string &contextName)
{
	return this->addListenerInternal(callback, InputListenerType::MouseScrollChanged, contextName,
		this->mouseScrollChangedListeners, this->freedMouseScrollChangedListenerIndices);
}

InputListenerID InputManager::addMouseMotionListener(const MouseMotionCallback &callback, const std::string &contextName)
{
	return this->addListenerInternal(callback, InputListenerType::MouseMotion, contextName,
		this->mouseMotionListeners, this->freedMouseMotionListenerIndices);
}

InputListenerID InputManager::addApplicationExitListener(const ApplicationExitCallback &callback, const std::string &contextName)
{
	return this->addListenerInternal(callback, InputListenerType::ApplicationExit, contextName,
		this->applicationExitListeners, this->freedApplicationExitListenerIndices);
}

InputListenerID InputManager::addWindowResizedListener(const WindowResizedCallback &callback, const std::string &contextName)
{
	return this->addListenerInternal(callback, InputListenerType::WindowResized, contextName,
		this->windowResizedListeners, this->freedWindowResizedListenerIndices);
}

InputListenerID InputManager::addRenderTargetsResetListener(const RenderTargetsResetCallback &callback, const std::string &contextName)
{
	return this->addListenerInternal(callback, InputListenerType::RenderTargetsReset, contextName,
		this->renderTargetsResetListeners, this->freedRenderTargetsResetListenerIndices);
}

InputListenerID InputManager::addTextInputListener(const TextInputCallback &callback, const std::string &contextName)
{
	return this->addListenerInternal(callback, InputListenerType::TextInput, contextName,
		this->textInputListeners, this->freedTextInputListenerIndices);
}

bool InputManager::isInTextEntryMode() const
{
	const SDL_bool inTextEntryMode = SDL_IsTextInputActive();
	return inTextEntryMode == SDL_TRUE;
}

void InputManager::setTextInputMode(bool active)
{
	if (active)
	{
		SDL_StartTextInput();
	}
	else
	{
		SDL_StopTextInput();
	}
}

void InputManager::removeListener(InputListenerID id)
{
	auto resetListenerEntry = [](auto &listeners, auto &freedIndices, int removeIndex)
	{
		// Need to reset the entry itself so we don't have to add isValid conditions when iterating them
		// in update().
		DebugAssertIndex(listeners, removeIndex);
		auto &entry = listeners[removeIndex];
		entry.reset();

		freedIndices.emplace_back(removeIndex);
	};

	const auto iter = this->listenerLookupEntries.find(id);
	if (iter != this->listenerLookupEntries.end())
	{
		const InputListenerLookupEntry &lookupEntry = iter->second;
		const InputListenerType listenerType = lookupEntry.type;
		const int index = lookupEntry.index;
		if (listenerType == InputListenerType::InputAction)
		{
			resetListenerEntry(this->inputActionListeners, this->freedInputActionListenerIndices, index);
		}
		else if (listenerType == InputListenerType::MouseButtonChanged)
		{
			resetListenerEntry(this->mouseButtonChangedListeners, this->freedMouseButtonChangedListenerIndices, index);
		}
		else if (listenerType == InputListenerType::MouseButtonHeld)
		{
			resetListenerEntry(this->mouseButtonHeldListeners, this->freedMouseButtonHeldListenerIndices, index);
		}
		else if (listenerType == InputListenerType::MouseScrollChanged)
		{
			resetListenerEntry(this->mouseScrollChangedListeners, this->freedMouseScrollChangedListenerIndices, index);
		}
		else if (listenerType == InputListenerType::MouseMotion)
		{
			resetListenerEntry(this->mouseMotionListeners, this->freedMouseMotionListenerIndices, index);
		}
		else if (listenerType == InputListenerType::ApplicationExit)
		{
			resetListenerEntry(this->applicationExitListeners, this->freedApplicationExitListenerIndices, index);
		}
		else if (listenerType == InputListenerType::WindowResized)
		{
			resetListenerEntry(this->windowResizedListeners, this->freedWindowResizedListenerIndices, index);
		}
		else if (listenerType == InputListenerType::RenderTargetsReset)
		{
			resetListenerEntry(this->renderTargetsResetListeners, this->freedRenderTargetsResetListenerIndices, index);
		}
		else if (listenerType == InputListenerType::TextInput)
		{
			resetListenerEntry(this->textInputListeners, this->freedTextInputListenerIndices, index);
		}
		else
		{
			DebugNotImplementedMsg(std::to_string(static_cast<int>(listenerType)));
		}

		this->freedListenerIDs.emplace_back(id);

		// Remove the means of looking up this entry.
		this->listenerLookupEntries.erase(iter);
	}
	else
	{
		DebugLogWarning("No entry to remove for listener " + std::to_string(id) + ".");
	}
}

void InputManager::setListenerEnabled(InputListenerID id, bool enabled)
{
	const auto iter = this->listenerLookupEntries.find(id);
	if (iter == this->listenerLookupEntries.end())
	{
		DebugLogError("Couldn't find listener " + std::to_string(id) + " to set enabled/disabled.");
		return;
	}

	auto setEnabled = [enabled](auto &vec, int index)
	{
		DebugAssertIndex(vec, index);
		vec[index].enabled = enabled;
	};

	const InputListenerLookupEntry &lookupEntry = iter->second;
	const InputListenerType listenerType = lookupEntry.type;
	const int index = lookupEntry.index;
	if (listenerType == InputListenerType::InputAction)
	{
		setEnabled(this->inputActionListeners, index);
	}
	else if (listenerType == InputListenerType::MouseButtonChanged)
	{
		setEnabled(this->mouseButtonChangedListeners, index);
	}
	else if (listenerType == InputListenerType::MouseButtonHeld)
	{
		setEnabled(this->mouseButtonHeldListeners, index);
	}
	else if (listenerType == InputListenerType::MouseScrollChanged)
	{
		setEnabled(this->mouseScrollChangedListeners, index);
	}
	else if (listenerType == InputListenerType::MouseMotion)
	{
		setEnabled(this->mouseMotionListeners, index);
	}
	else if (listenerType == InputListenerType::ApplicationExit)
	{
		setEnabled(this->applicationExitListeners, index);
	}
	else if (listenerType == InputListenerType::WindowResized)
	{
		setEnabled(this->windowResizedListeners, index);
	}
	else if (listenerType == InputListenerType::TextInput)
	{
		setEnabled(this->textInputListeners, index);
	}
	else
	{
		DebugNotImplementedMsg(std::to_string(static_cast<int>(listenerType)));
	}
}

void InputManager::setRelativeMouseMode(bool active)
{
	const SDL_bool enabled = active ? SDL_TRUE : SDL_FALSE;
	SDL_SetRelativeMouseMode(enabled);
}

void InputManager::handleHeldInputs(Game &game, Span<const InputActionMap*> activeMaps,
	Span<const InputActionListenerEntry*> enabledInputActionListeners,
	Span<const MouseButtonHeldListenerEntry*> enabledMouseButtonHeldListeners,
	uint32_t mouseState, Int2 mousePosition, double dt)
{
	auto handleHeldMouseButton = [this, &game, enabledMouseButtonHeldListeners, mouseState, &mousePosition, dt](MouseButtonType buttonType)
	{
		const int sdlMouseButton = GetSdlMouseButton(buttonType);
		const bool isButtonHeld = (mouseState & SDL_BUTTON(sdlMouseButton)) != 0;
		if (isButtonHeld)
		{
			for (const MouseButtonHeldListenerEntry *entry : enabledMouseButtonHeldListeners)
			{
				entry->callback(game, buttonType, mousePosition, dt);
			}
		}
	};

	for (const MouseButtonType buttonType : MouseButtonTypes)
	{
		handleHeldMouseButton(buttonType);
	}

	const uint8_t *keyboardState = SDL_GetKeyboardState(nullptr);
	const SDL_Keymod keyboardMod = SDL_GetModState();

	for (const InputActionMap *map : activeMaps)
	{
		if (map->active && (!this->isInTextEntryMode() || map->allowedDuringTextEntry))
		{
			for (const InputActionDefinition &def : map->defs)
			{
				if (def.stateType == InputStateType::Performing)
				{
					if (def.type == InputActionType::MouseButton)
					{
						const InputActionMouseButtonDefinition &mouseButtonDef = def.mouseButtonDef;
						handleHeldMouseButton(mouseButtonDef.type);
					}
					else if (def.type == InputActionType::Key)
					{
						const InputActionKeyDefinition &keyDef = def.keyDef;
						const SDL_Scancode scancode = SDL_GetScancodeFromKey(keyDef.keycode);
						const bool isKeyHeld = (keyboardState[scancode] != 0) && (keyDef.keymod == keyboardMod);
						if (isKeyHeld)
						{
							for (const InputActionListenerEntry *entry : enabledInputActionListeners)
							{
								if (entry->actionName == def.name)
								{
									InputActionCallbackValues values(game, false, true, false);
									entry->callback(values);
								}
							}
						}
					}
				}
			}
		}
	}
}

void InputManager::update(Game &game, double dt, UiManager &uiManager, const std::function<void()> &onFinishedProcessingEvent)
{
	int logicalMouseDeltaX, logicalMouseDeltaY;
	SDL_GetRelativeMouseState(&logicalMouseDeltaX, &logicalMouseDeltaY);
	this->mouseDelta.x = static_cast<int>(static_cast<double>(logicalMouseDeltaX) * this->logicalToPixelScale);
	this->mouseDelta.y = static_cast<int>(static_cast<double>(logicalMouseDeltaY) * this->logicalToPixelScale);

	constexpr double targetSecondsSincePreviousMousePosition = 1.0 / 30.0; // 30 fps weapon swing snapshots
	this->secondsSincePreviousCombatMousePosition += dt;
	if (this->secondsSincePreviousCombatMousePosition >= targetSecondsSincePreviousMousePosition)
	{
		this->previousCombatMousePosition = this->getMousePosition();
		this->secondsSincePreviousCombatMousePosition = std::fmod(this->secondsSincePreviousCombatMousePosition, targetSecondsSincePreviousMousePosition);
	}

	// Cache active maps and listeners before looping over them since callbacks can change which ones are active.
	std::vector<const InputActionMap*> activeMaps;
	for (const InputActionMap &map : this->inputActionMaps)
	{
		if (map.active)
		{
			activeMaps.emplace_back(&map);
		}
	}

	std::vector<const InputActionListenerEntry*> enabledInputActionListeners;
	for (const InputActionListenerEntry &entry : this->inputActionListeners)
	{
		if (entry.enabled && uiManager.isContextTopMostActive(entry.contextName.c_str()))
		{
			enabledInputActionListeners.emplace_back(&entry);
		}
	}

	std::vector<const MouseButtonChangedListenerEntry*> enabledMouseButtonChangedListeners;
	for (const MouseButtonChangedListenerEntry &entry : this->mouseButtonChangedListeners)
	{
		if (entry.enabled && uiManager.isContextTopMostActive(entry.contextName.c_str()))
		{
			enabledMouseButtonChangedListeners.emplace_back(&entry);
		}
	}

	std::vector<const MouseButtonHeldListenerEntry*> enabledMouseButtonHeldListeners;
	for (const MouseButtonHeldListenerEntry &entry : this->mouseButtonHeldListeners)
	{
		if (entry.enabled && uiManager.isContextTopMostActive(entry.contextName.c_str()))
		{
			enabledMouseButtonHeldListeners.emplace_back(&entry);
		}
	}

	std::vector<const MouseScrollChangedListenerEntry*> enabledMouseScrollChangedListeners;
	for (const MouseScrollChangedListenerEntry &entry : this->mouseScrollChangedListeners)
	{
		if (entry.enabled && uiManager.isContextTopMostActive(entry.contextName.c_str()))
		{
			enabledMouseScrollChangedListeners.emplace_back(&entry);
		}
	}

	std::vector<const MouseMotionListenerEntry*> enabledMouseMotionListeners;
	for (const MouseMotionListenerEntry &entry : this->mouseMotionListeners)
	{
		if (entry.enabled && uiManager.isContextTopMostActive(entry.contextName.c_str()))
		{
			enabledMouseMotionListeners.emplace_back(&entry);
		}
	}

	std::vector<const ApplicationExitListenerEntry*> enabledApplicationExitListeners;
	for (const ApplicationExitListenerEntry &entry : this->applicationExitListeners)
	{
		if (entry.enabled) // Always broadcast even if context is not top-most.
		{
			enabledApplicationExitListeners.emplace_back(&entry);
		}
	}

	std::vector<const WindowResizedListenerEntry*> enabledWindowResizedListeners;
	for (const WindowResizedListenerEntry &entry : this->windowResizedListeners)
	{
		if (entry.enabled) // Always broadcast even if context is not top-most.
		{
			enabledWindowResizedListeners.emplace_back(&entry);
		}
	}

	std::vector<const RenderTargetsResetListenerEntry*> enabledRenderTargetsResetListeners;
	for (const RenderTargetsResetListenerEntry &entry : this->renderTargetsResetListeners)
	{
		if (entry.enabled) // Always broadcast even if context is not top-most.
		{
			enabledRenderTargetsResetListeners.emplace_back(&entry);
		}
	}

	std::vector<const TextInputListenerEntry*> enabledTextInputListeners;
	for (const TextInputListenerEntry &entry : this->textInputListeners)
	{
		if (entry.enabled && uiManager.isContextTopMostActive(entry.contextName.c_str()))
		{
			enabledTextInputListeners.emplace_back(&entry);
		}
	}

	// Handle held mouse buttons and keys.
	const uint32_t mouseState = SDL_GetMouseState(nullptr, nullptr);
	const Int2 mousePosition = this->getMousePosition();
	this->handleHeldInputs(game, activeMaps, enabledInputActionListeners, enabledMouseButtonHeldListeners, mouseState, mousePosition, dt);

	// Handle SDL events.
	// @todo: make sure to not fire duplicate callbacks for the same input action if it is registered to multiple
	// keys/mouse buttons like Skip.
	SDL_Event e;
	while (SDL_PollEvent(&e) != 0)
	{
		if (this->isKeyEvent(e))
		{
			static_assert(std::is_same_v<KeyDefinitionKeymod, decltype(e.key.keysym.mod)>);

			const SDL_Keycode keycode = e.key.keysym.sym;
			const KeyDefinitionKeymod keymod = GetFilteredSdlKeymod(e.key.keysym.mod);
			const bool isKeyDown = e.type == SDL_KEYDOWN;
			const bool isKeyUp = e.type == SDL_KEYUP;

			for (const InputActionMap *map : activeMaps)
			{
				if (!this->isInTextEntryMode() || map->allowedDuringTextEntry)
				{
					for (const InputActionDefinition &def : map->defs)
					{
						const bool matchesStateType = (isKeyDown && def.stateType == InputStateType::BeginPerform) ||
							(isKeyUp && def.stateType == InputStateType::EndPerform);

						if ((def.type == InputActionType::Key) && matchesStateType)
						{
							const InputActionKeyDefinition &keyDef = def.keyDef;

							// Handle the keymod as an exact comparison; if the definition specifies LCtrl and RCtrl,
							// both must be held, so combinations like Ctrl + Alt + Delete are possible.
							if ((keyDef.keycode == keycode) && (keyDef.keymod == keymod))
							{
								for (const InputActionListenerEntry *entry : enabledInputActionListeners)
								{
									if (entry->actionName == def.name)
									{
										InputActionCallbackValues values(game, isKeyDown, false, isKeyUp);
										entry->callback(values);
									}
								}
							}
						}
					}
				}
			}
		}
		else if (this->isMouseButtonEvent(e))
		{
			const std::optional<MouseButtonType> buttonType = GetMouseButtonType(e.button.button);

			if (buttonType.has_value())
			{
				const bool isButtonPress = e.type == SDL_MOUSEBUTTONDOWN;
				const bool isButtonRelease = e.type == SDL_MOUSEBUTTONUP;

				if (isButtonPress)
				{
					// Check for clicked buttons in the UI.
					// @improvement: if wanting "button click capture", check if button press is in rect, then save it, and if button release is also in that rect, then click.
					const Int2 classicMousePosition = game.window.nativeToOriginal(mousePosition);
					const std::vector<UiElementInstanceID> activeButtonInstIDs = uiManager.getTopMostActiveElementsOfType(UiElementType::Button);
					const std::vector<UiElementInstanceID> activeListBoxInstIDs = uiManager.getTopMostActiveElementsOfType(UiElementType::ListBox);
					const std::vector<UiElementInstanceID> activeMessageBoxInstIDs = uiManager.getTopMostActiveElementsOfType(UiElementType::MessageBox);

					bool anyCallbackExecuted = false;
					for (const UiElementInstanceID buttonElementInstID : activeButtonInstIDs)
					{
						const Rect buttonRect = uiManager.getTransformGlobalRect(buttonElementInstID);
						const bool isValidMouseSelection = buttonRect.contains(classicMousePosition); // Doesn't need parent rect check anymore since list boxes are handled separately.
						const bool isMouseButtonValid = uiManager.isMouseButtonValidForButton(buttonElementInstID, *buttonType);
						if (isValidMouseSelection && isMouseButtonValid)
						{
							const UiButtonCallback &buttonCallback = uiManager.getButtonCallback(buttonElementInstID);
							buttonCallback(*buttonType);
							anyCallbackExecuted = true;
							break;
						}
					}

					if (!anyCallbackExecuted)
					{
						for (const UiElementInstanceID listBoxElementInstID : activeListBoxInstIDs)
						{
							const Rect listBoxRect = uiManager.getTransformGlobalRect(listBoxElementInstID);
							const bool isMouseWithinListBoxRect = listBoxRect.contains(classicMousePosition);
							if (!isMouseWithinListBoxRect)
							{
								continue;
							}

							const int listBoxItemCount = uiManager.getListBoxItemCount(listBoxElementInstID);
							for (int i = 0; i < listBoxItemCount; i++)
							{
								const Rect listBoxItemRect = uiManager.getListBoxItemGlobalRect(listBoxElementInstID, i);
								const bool isValidMouseSelection = listBoxItemRect.contains(classicMousePosition);
								const bool isMouseButtonValid = uiManager.isMouseButtonValidForListBox(listBoxElementInstID, *buttonType);
								if (isValidMouseSelection && isMouseButtonValid)
								{
									uiManager.selectListBoxItem(listBoxElementInstID, i, *buttonType);
									anyCallbackExecuted = true;
									break;
								}
							}

							if (anyCallbackExecuted)
							{
								break;
							}
						}
					}

					if (!anyCallbackExecuted)
					{
						for (const UiElementInstanceID messageBoxElementInstID : activeMessageBoxInstIDs)
						{
							const Rect messageBoxRect = uiManager.getTransformGlobalRect(messageBoxElementInstID);
							const bool isMouseWithinMessageBoxRect = messageBoxRect.contains(classicMousePosition);
							if (!isMouseWithinMessageBoxRect)
							{
								continue;
							}

							const int messageBoxButtonCount = uiManager.getMessageBoxButtonCount(messageBoxElementInstID);
							for (int i = 0; i < messageBoxButtonCount; i++)
							{
								const Rect messageBoxButtonRect = uiManager.getMessageBoxButtonGlobalRect(messageBoxElementInstID, i);
								const bool isValidMouseSelection = messageBoxButtonRect.contains(classicMousePosition);
								const bool isMouseButtonValid = uiManager.isMouseButtonValidForMessageBoxButtons(messageBoxElementInstID, *buttonType);
								if (isValidMouseSelection && isMouseButtonValid)
								{
									const UiMessageBoxButtonCallback &messageBoxButtonCallback = uiManager.getMessageBoxButtonCallback(messageBoxElementInstID, i);
									messageBoxButtonCallback(*buttonType);
									anyCallbackExecuted = true;
									break;
								}
							}

							if (anyCallbackExecuted)
							{
								break;
							}
						}
					}
				}

				for (const MouseButtonChangedListenerEntry *entry : enabledMouseButtonChangedListeners)
				{
					entry->callback(game, *buttonType, mousePosition, isButtonPress);
				}

				for (const InputActionMap *map : activeMaps)
				{
					for (const InputActionDefinition &def : map->defs)
					{
						const bool matchesStateType = (isButtonPress && def.stateType == InputStateType::BeginPerform) ||
							(isButtonRelease && def.stateType == InputStateType::EndPerform);

						if ((def.type == InputActionType::MouseButton) && matchesStateType)
						{
							const InputActionMouseButtonDefinition &mouseButtonDef = def.mouseButtonDef;
							if (mouseButtonDef.type == *buttonType)
							{
								for (const InputActionListenerEntry *entry : enabledInputActionListeners)
								{
									if (entry->actionName == def.name)
									{
										const InputActionCallbackValues values(game, isButtonPress, false, isButtonRelease);
										entry->callback(values);
									}
								}
							}
						}
					}
				}
			}
		}
		else if (this->isMouseWheelEvent(e))
		{
			const std::optional<MouseWheelScrollType> scrollType = [&e]() -> std::optional<MouseWheelScrollType>
			{
				if (e.wheel.y < 0)
				{
					return MouseWheelScrollType::Down;
				}
				else if (e.wheel.y > 0)
				{
					return MouseWheelScrollType::Up;
				}
				else
				{
					return std::nullopt;
				}
			}();

			if (scrollType.has_value())
			{
				for (const MouseScrollChangedListenerEntry *entry : enabledMouseScrollChangedListeners)
				{
					entry->callback(game, *scrollType, mousePosition);
				}

				for (const InputActionMap *map : activeMaps)
				{
					for (const InputActionDefinition &def : map->defs)
					{
						const bool matchesStateType = !def.stateType.has_value();

						if ((def.type == InputActionType::MouseWheel) && matchesStateType)
						{
							const InputActionMouseScrollDefinition &mouseScrollDef = def.mouseScrollDef;
							if (mouseScrollDef.type == *scrollType)
							{
								for (const InputActionListenerEntry *entry : enabledInputActionListeners)
								{
									if (entry->actionName == def.name)
									{
										InputActionCallbackValues values(game, true, false, false);
										entry->callback(values);
									}
								}
							}
						}
					}
				}
			}
		}
		else if (this->isMouseMotionEvent(e))
		{
			for (const MouseMotionListenerEntry *entry : enabledMouseMotionListeners)
			{
				entry->callback(game, this->mouseDelta.x, this->mouseDelta.y);
			}
		}
		else if (this->applicationExit(e))
		{
			for (const ApplicationExitListenerEntry *entry : enabledApplicationExitListeners)
			{
				entry->callback();
			}
		}
		else if (this->windowResized(e))
		{
			const int width = e.window.data1;
			const int height = e.window.data2;
			for (const WindowResizedListenerEntry *entry : enabledWindowResizedListeners)
			{
				entry->callback(width, height);
			}
		}
		else if (this->renderTargetsReset(e))
		{
			for (const RenderTargetsResetListenerEntry *entry : enabledRenderTargetsResetListeners)
			{
				entry->callback();
			}
		}
		else if (this->renderDeviceReset(e))
		{
			DebugLogError("Render device reset not implemented.");
		}
		else if (this->isTextInput(e))
		{
			const std::string_view text = e.text.text;
			for (const TextInputListenerEntry *entry : enabledTextInputListeners)
			{
				entry->callback(text);
			}
		}

		onFinishedProcessingEvent();
	}
}
