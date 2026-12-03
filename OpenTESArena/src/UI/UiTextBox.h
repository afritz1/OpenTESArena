#pragma once

#include <optional>
#include <string>

#include "FontLibrary.h"
#include "TextRenderUtils.h"
#include "../Assets/TextureUtils.h"
#include "../Rendering/RenderTextureUtils.h"
#include "../Utilities/Color.h"

class Renderer;

enum class TextAlignment;

struct UiTextBoxInitInfo
{
	std::string worstCaseText; // Determines texture dimensions if actual text is empty (intended for frequently modified text boxes).
	std::string text; // Actual text for presentation.
	std::string fontName;
	Color defaultColor;
	PaletteID tabColorPaletteID;
	TextAlignment alignment;
	std::optional<TextRenderShadowInfo> shadowInfo;
	int lineSpacing;
	bool hasCursor;

	UiTextBoxInitInfo();
};

struct UiTextBox
{
	static constexpr double CURSOR_PERIOD_SECONDS = 1.0;

	std::string text;
	bool dirty;

	UiTextureID textureID; // Owned by this text box, must be freed.
	int textureWidth;
	int textureHeight;

	FontDefinitionID fontDefID;
	Color defaultColor;
	PaletteID tabColorPaletteID; // Provides a palette for tab color ('\t') lookups.
	TextAlignment alignment;
	std::optional<TextRenderShadowInfo> shadowInfo;
	int lineSpacing; // Pixels between each line of text.

	bool hasCursor;
	double cursorCurrentSeconds;

	UiTextBox();

	void init(UiTextureID textureID, int textureWidth, int textureHeight, FontDefinitionID fontDefID, const Color &defaultColor,
		PaletteID tabColorPaletteID, TextAlignment alignment, const std::optional<TextRenderShadowInfo> &shadowInfo, int lineSpacing,
		bool hasCursor);

	void free(Renderer &renderer);

	bool isCursorVisible() const;
};
