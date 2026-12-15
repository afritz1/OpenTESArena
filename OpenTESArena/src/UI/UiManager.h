#pragma once

#include <string>
#include <unordered_map>
#include <vector>

#include "TextRenderUtils.h"
#include "UiButton.h"
#include "UiContext.h"
#include "UiElement.h"
#include "UiImage.h"
#include "UiListBox.h"
#include "UiMessageBox.h"
#include "UiTextBox.h"
#include "UiTransform.h"
#include "../Assets/TextureAsset.h"
#include "../Items/ItemDefinition.h"
#include "../Rendering/Renderer.h"

#include "components/utilities/KeyValuePool.h"

class Game;
class InputManager;
class TextureManager;

struct UiContextDefinition;
struct UiDrawCommandList;
struct Window;

struct LoadedUiTexture
{
	// @todo use context type as well so it's not taking up space forever
	TextureAsset textureAsset;
	TextureAsset paletteAsset;
	UiTextureID textureID;

	LoadedUiTexture();
};

struct GeneratedUiTexture
{
	// @todo use context type as well so it's not taking up space forever
	UiTexturePatternType patternType;
	int width;
	int height;
	UiTextureID textureID;

	GeneratedUiTexture();
};

struct SpellAnimationUiTexture
{
	TextureAsset textureAsset;
	TextureAsset paletteAsset;
	UiTextureID textureID; // Contains fully populated texture (normal half + mirrored half).

	SpellAnimationUiTexture();
};

// @todo instead of adding more of these structs, probably want to consolidate them all in LoadedUiTexture using a
// LoadedUiTextureOperationType enum like { None, Generated, HorizontalMirror, PlateMaterial } that describes how
// the pixels have been produced and stores a discriminated union of the necessary IDs etc.
// - also probably need to pass LoadedUiTextureOperationInitInfo to getOrAddTexture()
struct PlateMaterialUiTexture
{
	TextureAsset textureAsset;
	TextureAsset paletteAsset;
	ItemMaterialDefinitionID materialDefID;
	UiTextureID textureID; // Overridden colors depending on the plate material.

	PlateMaterialUiTexture();
};

struct UiCursorOverrideState
{
	UiTextureID textureID;
	UiPivotType pivotType;

	UiCursorOverrideState(UiTextureID textureID, UiPivotType pivotType);
};

class UiManager
{
private:
	KeyValuePool<UiContextInstanceID, UiContext> contexts;
	KeyValuePool<UiTransformInstanceID, UiTransform> transforms;
	KeyValuePool<UiElementInstanceID, UiElement> elements;
	KeyValuePool<UiImageInstanceID, UiImage> images;
	KeyValuePool<UiImageSlicedInstanceID, UiImageSliced> imageSliceds;
	KeyValuePool<UiTextBoxInstanceID, UiTextBox> textBoxes;
	KeyValuePool<UiListBoxInstanceID, UiListBox> listBoxes;
	KeyValuePool<UiMessageBoxInstanceID, UiMessageBox> messageBoxes;
	KeyValuePool<UiButtonInstanceID, UiButton> buttons;

	std::vector<LoadedUiTexture> loadedTextures;
	std::vector<GeneratedUiTexture> generatedTextures;
	std::vector<SpellAnimationUiTexture> spellAnimTextures;
	std::vector<PlateMaterialUiTexture> plateMaterialTextures;
	UiTextureID invalidTextureID; // For empty image elements.

	std::unordered_map<std::string, UiContextBeginCallback> beginContextCallbacks;
	std::unordered_map<std::string, UiContextUpdateCallback> updateContextCallbacks;
	std::unordered_map<std::string, UiContextEndCallback> endContextCallbacks;

	std::vector<RenderElement2D> renderElementsCache; // To be drawn. Updated every frame.

	UiContextInstanceID getContextByName(const char *name) const;

	// Context callbacks are necessary for bootstrapping the begin/end context API.
	void setBeginContextCallback(const char *contextName, const UiContextBeginCallback &callback);
	void setEndContextCallback(const char *contextName, const UiContextEndCallback &callback);
	void setUpdateContextCallback(const char *contextName, const UiContextUpdateCallback &callback);
public:
	bool init(Renderer &renderer);
	void shutdown(Renderer &renderer);

	UiTextureID getOrAddTexture(const TextureAsset &textureAsset, const TextureAsset &paletteAsset, TextureManager &textureManager, Renderer &renderer);
	UiTextureID getOrAddTexture(UiTexturePatternType patternType, int width, int height, TextureManager &textureManager, Renderer &renderer);
	UiTextureID getOrAddSpellAnimationTexture(const TextureAsset &textureAsset, const TextureAsset &paletteAsset, TextureManager &textureManager, Renderer &renderer);
	UiTextureID getOrAddPlateMaterialTexture(const TextureAsset &textureAsset, const TextureAsset &paletteAsset, ItemMaterialDefinitionID materialDefID, TextureManager &textureManager, Renderer &renderer);

	UiElementInstanceID getElementByName(const char *name) const;
	void setElementActive(UiElementInstanceID elementInstID, bool active);
	Rect getElementClipRect(UiElementInstanceID elementInstID) const;
	void setElementClipRect(UiElementInstanceID elementInstID, Rect clipRect);
	void setElementDrawOrder(UiElementInstanceID elementInstID, int drawOrder);
	void setElementRenderSpace(UiElementInstanceID elementInstID, UiRenderSpace renderSpace);
	std::vector<UiElementInstanceID> getTopMostActiveElementsOfType(UiElementType elementType) const;

	Rect getTransformGlobalRect(UiElementInstanceID elementInstID) const; // Includes local-to-parent transform.
	void setTransformPosition(UiElementInstanceID elementInstID, Int2 position);
	void setTransformSizeType(UiElementInstanceID elementInstID, UiTransformSizeType sizeType);
	void setTransformSize(UiElementInstanceID elementInstID, Int2 size);
	void setTransformPivot(UiElementInstanceID elementInstID, UiPivotType pivotType);

	const UiButtonCallback &getButtonCallback(UiElementInstanceID elementInstID) const;
	bool isMouseButtonValidForButton(UiElementInstanceID elementInstID, MouseButtonType mouseButtonType) const;

	UiElementInstanceID createImage(const UiElementInitInfo &initInfo, UiTextureID textureID, UiContextInstanceID contextInstID, const Renderer &renderer);
	void setImageTexture(UiElementInstanceID elementInstID, UiTextureID textureID);
	void freeImage(UiElementInstanceID elementInstID);

	UiElementInstanceID createImageSliced(const UiElementInitInfo &initInfo, const UiImageSlicedInitInfo &imageSlicedInitInfo, UiContextInstanceID contextInstID, TextureManager &textureManager, Renderer &renderer);
	void freeImageSliced(UiElementInstanceID elementInstID, Renderer &renderer);

	UiElementInstanceID createTextBox(const UiElementInitInfo &initInfo, const UiTextBoxInitInfo &textBoxInitInfo, UiContextInstanceID contextInstID, Renderer &renderer);
	std::string getTextBoxText(UiElementInstanceID elementInstID) const;
	void setTextBoxText(UiElementInstanceID elementInstID, const char *str);
	void setTextBoxFont(UiElementInstanceID elementInstID, const char *fontName);
	void setTextBoxColor(UiElementInstanceID elementInstID, Color color);
	void setTextBoxAlignment(UiElementInstanceID elementInstID, TextAlignment alignment);
	Int2 getTextBoxMinimumDimensions(UiElementInstanceID elementInstID) const;
	void resizeTextBox(UiElementInstanceID elementInstID, int newWidth, int newHeight, Renderer &renderer);
	void shrinkTextBoxToFit(UiElementInstanceID elementInstID, Renderer &renderer);
	void setTextBoxHasCursor(UiElementInstanceID elementInstID, bool hasCursor);
	void freeTextBox(UiElementInstanceID elementInstID, Renderer &renderer);

	UiElementInstanceID createListBox(const UiElementInitInfo &initInfo, const UiListBoxInitInfo &listBoxInitInfo, UiContextInstanceID contextInstID, Renderer &renderer);
	int getListBoxItemCount(UiElementInstanceID elementInstID) const;
	int getListBoxColumnCount(UiElementInstanceID elementInstID) const;
	int getListBoxColumnPixelXOffset(UiElementInstanceID elementInstID, int column) const;
	Rect getListBoxItemGlobalRect(UiElementInstanceID elementInstID, int itemIndex) const;
	const UiListBoxItemCallback &getListBoxItemCallback(UiElementInstanceID elementInstID, int itemIndex) const;
	int getListBoxHighlightedItemIndex(UiElementInstanceID elementInstID) const;
	void setListBoxItemTextAtColumn(UiElementInstanceID elementInstID, int index, int column, const char *text);
	void setListBoxItemText(UiElementInstanceID elementInstID, int index, const char *text);
	void setListBoxItemColorOverride(UiElementInstanceID elementInstID, int index, const std::optional<Color> &color);
	int getListBoxHoveredItemIndex(UiElementInstanceID elementInstID, const InputManager &inputManager, const Window &window) const;
	bool isMouseButtonValidForListBox(UiElementInstanceID elementInstID, MouseButtonType mouseButtonType) const;
	void insertListBoxItem(UiElementInstanceID elementInstID, int index, UiListBoxItem &&item);
	void insertBackListBoxItem(UiElementInstanceID elementInstID, UiListBoxItem &&item);
	void eraseListBoxItem(UiElementInstanceID elementInstID, int index);
	void clearListBox(UiElementInstanceID elementInstID);
	void selectListBoxItem(UiElementInstanceID elementInstID, int index, MouseButtonType mouseButtonType);
	void scrollListBoxDown(UiElementInstanceID elementInstID);
	void scrollListBoxUp(UiElementInstanceID elementInstID);
	void freeListBox(UiElementInstanceID elementInstID, Renderer &renderer);

	UiElementInstanceID createMessageBox(const UiElementInitInfo &initInfo, const UiMessageBoxInitInfo &messageBoxInitInfo, UiContextInstanceID contextInstID, TextureManager &textureManager, Renderer &renderer);
	int getMessageBoxButtonCount(UiElementInstanceID elementInstID) const;
	Rect getMessageBoxButtonGlobalRect(UiElementInstanceID elementInstID, int buttonIndex) const;
	const UiMessageBoxButtonCallback &getMessageBoxButtonCallback(UiElementInstanceID elementInstID, int buttonIndex) const;
	bool isMouseButtonValidForMessageBoxButtons(UiElementInstanceID elementInstID, MouseButtonType mouseButtonType) const;
	void setMessageBoxTitleText(UiElementInstanceID elementInstID, const char *text);
	void setMessageBoxButtonCount(UiElementInstanceID elementInstID, int buttonCount);
	void setMessageBoxButtonText(UiElementInstanceID elementInstID, int buttonIndex, const char *text);
	void setMessageBoxButtonCallback(UiElementInstanceID elementInstID, int buttonIndex, const UiMessageBoxButtonCallback &callback);
	void clearMessageBoxButtons(UiElementInstanceID elementInstID);
	void freeMessageBox(UiElementInstanceID elementInstID, Renderer &renderer);

	UiElementInstanceID createButton(const UiElementInitInfo &initInfo, const UiButtonInitInfo &buttonInitInfo, UiContextInstanceID contextInstID);
	void freeButton(UiElementInstanceID elementInstID);

	void addInputActionListener(const char *actionName, const InputActionCallback &callback, const char *contextName, InputManager &inputManager);
	void addMouseButtonChangedListener(const MouseButtonChangedCallback &callback, const char *contextName, InputManager &inputManager);
	void addMouseButtonHeldListener(const MouseButtonHeldCallback &callback, const char *contextName, InputManager &inputManager);
	void addMouseScrollChangedListener(const MouseScrollChangedCallback &callback, const char *contextName, InputManager &inputManager);
	void addMouseMotionListener(const MouseMotionCallback &callback, const char *contextName, InputManager &inputManager);
	void addApplicationExitListener(const ApplicationExitCallback &callback, const char *contextName, InputManager &inputManager);
	void addWindowResizedListener(const WindowResizedCallback &callback, const char *contextName, InputManager &inputManager);
	void addRenderTargetsResetListener(const RenderTargetsResetCallback &callback, const char *contextName, InputManager &inputManager);
	void addTextInputListener(const TextInputCallback &callback, const char *contextName, InputManager &inputManager);

	void clearInputActionListeners(const char *contextName, InputManager &inputManager);
	void clearMouseScrollChangedListeners(const char *contextName, InputManager &inputManager);

	UiContextInstanceID createContext(const UiContextInitInfo &initInfo);
	UiContextInstanceID createContext(const UiContextDefinition &contextDef, InputManager &inputManager, TextureManager &textureManager, Renderer &renderer);
	bool isContextEnabled(const char *contextName) const;
	const std::string &getContextName(UiContextInstanceID contextInstID) const;
	void setContextEnabled(UiContextInstanceID contextInstID, bool enabled);
	UiContextInstanceID getTopMostActiveContext() const;
	bool isContextTopMostActive(const char *contextName) const;
	void disableTopMostContext();
	void clearContextElements(UiContextInstanceID contextInstID, InputManager &inputManager, Renderer &renderer);
	void freeContext(UiContextInstanceID contextInstID, InputManager &inputManager, Renderer &renderer);

	// Intended for text file contexts registered at manager startup.
	void beginContext(const char *contextName, Game &game);
	void endContext(const char *contextName, Game &game);

	void updateContexts(double dt);
	void updateComponents(double dt);
	void updateTexturesPreLayout(TextureManager &textureManager, Renderer &renderer);
	void updateLayoutFromContent(const Renderer &renderer);
	void updateTexturesPostLayout(TextureManager &textureManager, Renderer &renderer);
	void updateDrawList(const Window &window);

	void populateCommandList(UiDrawCommandList &commandList);
};
