#pragma once

#include <functional>
#include <string>

#include "FontLibrary.h"
#include "TextRenderUtils.h"
#include "../Assets/TextureUtils.h"
#include "../Input/PointerTypes.h"
#include "../Utilities/Color.h"

static constexpr int UI_MESSAGE_BOX_MAX_BUTTONS = 8;

using UiMessageBoxButtonCallback = std::function<void(MouseButtonType mouseButtonType)>;

struct UiMessageBoxInitInfo
{
	std::string titleText;
	std::string titleFontName;
	Color titleTextColor;
	int titleMinWidth;
	int titleMinHeight;
	int titleLineSpacing;

	std::string buttonTexts[UI_MESSAGE_BOX_MAX_BUTTONS];
	UiMessageBoxButtonCallback buttonCallbacks[UI_MESSAGE_BOX_MAX_BUTTONS];
	int buttonCount;
	std::string buttonFontName;
	Color buttonTextColor;
	int buttonMinHeight;

	UiTexturePatternType patternType;
	int paddingWidth;
	int paddingHeight;

	UiMessageBoxInitInfo();

	void addButton(const std::string &text, const UiMessageBoxButtonCallback &callback);
};

struct UiMessageBox
{
	UiTextureID textureID; // Owned by this message box, must be freed.
	PaletteID paletteID; // For tab color text.

	std::string titleText;
	FontDefinitionID titleFontDefID;
	Color titleTextColor;
	int titleMinWidth;
	int titleMinHeight;
	int titleLineSpacing;

	std::string buttonTexts[UI_MESSAGE_BOX_MAX_BUTTONS];
	UiMessageBoxButtonCallback buttonCallbacks[UI_MESSAGE_BOX_MAX_BUTTONS];
	int buttonCount;
	FontDefinitionID buttonFontDefID;
	Color buttonTextColor;
	int buttonMinHeight;

	UiTexturePatternType patternType;
	int paddingWidth; // Extra pixels added to left and right sides.
	int paddingHeight; // Extra pixels added to top and bottom sides.

	bool dirty;

	UiMessageBox();

	void init(UiTextureID textureID, PaletteID paletteID, const std::string &titleText, FontDefinitionID titleFontDefID, Color titleTextColor,
		int titleMinWidth, int titleMinHeight, int titleLineSpacing, Span<const std::string> buttonTexts,
		Span<const UiMessageBoxButtonCallback> buttonCallbacks, FontDefinitionID buttonFontDefID, Color buttonTextColor, int buttonMinHeight,
		int buttonCount, UiTexturePatternType patternType, int paddingWidth, int paddingHeight);

	void free(Renderer &renderer);

	Int2 getTitleTextureSize() const;
	Int2 getButtonTextureSize(int buttonIndex) const;
	int getTotalTextureWidth() const;
	int getTotalTextureHeight() const;
	Int2 getTotalTextureSize() const;

	Rect getTitleTextureRect() const;
	Rect getButtonTextureRect(int buttonIndex) const;
};
