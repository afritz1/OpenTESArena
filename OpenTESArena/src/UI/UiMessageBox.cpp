#include <algorithm>

#include "FontLibrary.h"
#include "UiMessageBox.h"
#include "../Rendering/Renderer.h"

MessageBoxBackgroundProperties::MessageBoxBackgroundProperties(UiTexturePatternType patternType,
	int extraTitleWidth, int extraTitleHeight, const std::optional<int> &widthOverride,
	const std::optional<int> &heightOverride, int itemTextureHeight)
	: widthOverride(widthOverride), heightOverride(heightOverride)
{
	this->patternType = patternType;
	this->extraTitleWidth = extraTitleWidth;
	this->extraTitleHeight = extraTitleHeight;
	this->itemTextureHeight = itemTextureHeight;
}

MessageBoxTitleProperties::MessageBoxTitleProperties(const std::string &fontName,
	const TextRenderTextureGenInfo &textureGenInfo, const Color &textColor, int lineSpacing)
	: fontName(fontName), textureGenInfo(textureGenInfo), textColor(textColor)
{
	this->lineSpacing = lineSpacing;
}

MessageBoxItemsProperties::MessageBoxItemsProperties(int count, const std::string &fontName,
	const TextRenderTextureGenInfo &textureGenInfo, const Color &textColor)
	: fontName(fontName), textureGenInfo(textureGenInfo), textColor(textColor)
{
	this->count = count;
}

UiMessageBoxInitInfo::UiMessageBoxInitInfo()
{
	this->titleMinWidth = 0;
	this->titleMinHeight = 0;
	this->titleLineSpacing = 0;

	std::fill(std::begin(this->buttonCallbacks), std::end(this->buttonCallbacks), [](MouseButtonType) { });
	this->buttonMinHeight = 0;
	this->buttonCount = 0;

	this->patternType = static_cast<UiTexturePatternType>(-1);
	this->paddingWidth = 0;
	this->paddingHeight = 0;
}

void UiMessageBoxInitInfo::addButton(const std::string &text, const UiMessageBoxButtonCallback &callback)
{
	if (this->buttonCount >= UI_MESSAGE_BOX_MAX_BUTTONS)
	{
		DebugLogErrorFormat("Can't add any more message box buttons (text: %s).", text.c_str());
		return;
	}

	this->buttonTexts[this->buttonCount] = text;
	this->buttonCallbacks[this->buttonCount] = callback;
	this->buttonCount++;
}

UiMessageBox::UiMessageBox()
{
	this->textureID = -1;
	this->paletteID = -1;

	this->titleFontDefIndex = -1;
	this->titleMinWidth = 0;
	this->titleMinHeight = 0;
	this->titleLineSpacing = 0;

	std::fill(std::begin(this->buttonCallbacks), std::end(this->buttonCallbacks), [](MouseButtonType) { });
	this->buttonFontDefIndex = -1;
	this->buttonMinHeight = 0;
	this->buttonCount = 0;

	this->patternType = static_cast<UiTexturePatternType>(-1);
	this->paddingWidth = 0;
	this->paddingHeight = 0;

	this->dirty = false;
}

void UiMessageBox::init(UiTextureID textureID, PaletteID paletteID, const std::string &titleText, int titleFontDefIndex, Color titleTextColor,
	int titleMinWidth, int titleMinHeight, int titleLineSpacing, Span<const std::string> buttonTexts,
	Span<const UiMessageBoxButtonCallback> buttonCallbacks, int buttonFontDefIndex, Color buttonTextColor, int buttonMinHeight,
	int buttonCount, UiTexturePatternType patternType, int paddingWidth, int paddingHeight)
{
	this->textureID = textureID;
	this->paletteID = paletteID;

	this->titleText = titleText;
	this->titleFontDefIndex = titleFontDefIndex;
	this->titleTextColor = titleTextColor;
	this->titleMinWidth = titleMinWidth;
	this->titleMinHeight = titleMinHeight;
	this->titleLineSpacing = titleLineSpacing;

	DebugAssert(buttonTexts.getCount() <= UI_MESSAGE_BOX_MAX_BUTTONS);
	DebugAssert(buttonCallbacks.getCount() <= UI_MESSAGE_BOX_MAX_BUTTONS);
	std::copy(buttonTexts.begin(), buttonTexts.end(), std::begin(this->buttonTexts));
	std::copy(buttonCallbacks.begin(), buttonCallbacks.end(), std::begin(this->buttonCallbacks));

	this->buttonFontDefIndex = buttonFontDefIndex;
	this->buttonTextColor = buttonTextColor;
	this->buttonMinHeight = buttonMinHeight;
	this->buttonCount = buttonCount;

	this->patternType = patternType;
	this->paddingWidth = paddingWidth;
	this->paddingHeight = paddingHeight;

	this->dirty = true;
}

void UiMessageBox::free(Renderer &renderer)
{
	if (this->textureID >= 0)
	{
		renderer.freeUiTexture(this->textureID);
		this->textureID = -1;
	}
}

Int2 UiMessageBox::getTitleTextureSize() const
{
	const FontDefinition &fontDef = FontLibrary::getInstance().getDefinition(this->titleFontDefIndex);
	const TextRenderTextureGenInfo textureGenInfo = TextRenderUtils::makeTextureGenInfo(this->titleText, fontDef, std::nullopt, this->titleLineSpacing);
	const int textureWidth = std::max(textureGenInfo.width + (this->paddingWidth * 2), this->titleMinWidth);
	const int textureHeight = std::max(textureGenInfo.height + (this->paddingHeight * 2), this->titleMinHeight);
	return Int2(textureWidth, textureHeight);
}

Int2 UiMessageBox::getButtonTextureSize(int buttonIndex) const
{
	const FontDefinition &fontDef = FontLibrary::getInstance().getDefinition(this->buttonFontDefIndex);
	DebugAssertIndex(this->buttonTexts, buttonIndex);
	const std::string &buttonText = this->buttonTexts[buttonIndex];
	const TextRenderTextureGenInfo textureGenInfo = TextRenderUtils::makeTextureGenInfo(buttonText, fontDef);
	const int textureWidth = std::max(textureGenInfo.width + (this->paddingWidth * 2), this->titleMinWidth);
	const int textureHeight = std::max(textureGenInfo.height + (this->paddingHeight * 2), this->buttonMinHeight);
	return Int2(textureWidth, textureHeight);
}

int UiMessageBox::getTotalTextureWidth() const
{
	const Int2 titleTextureSize = this->getTitleTextureSize();

	int maxButtonTextureWidth = 0;
	for (int i = 0; i < this->buttonCount; i++)
	{
		const Int2 buttonTextureSize = this->getButtonTextureSize(i);
		maxButtonTextureWidth = std::max(maxButtonTextureWidth, buttonTextureSize.x);
	}

	return std::max(titleTextureSize.x, maxButtonTextureWidth);
}

int UiMessageBox::getTotalTextureHeight() const
{
	const Int2 titleTextureSize = this->getTitleTextureSize();

	int totalButtonTextureHeight = 0;
	for (int i = 0; i < this->buttonCount; i++)
	{
		const Int2 buttonTextureSize = this->getButtonTextureSize(i);
		totalButtonTextureHeight += buttonTextureSize.y;
	}

	return titleTextureSize.y + totalButtonTextureHeight;
}

Int2 UiMessageBox::getTotalTextureSize() const
{
	return Int2(this->getTotalTextureWidth(), this->getTotalTextureHeight());
}

Rect UiMessageBox::getTitleTextureRect() const
{
	const Int2 titleTextureSize = this->getTitleTextureSize();

	Rect rect;
	rect.x = 0;
	rect.y = 0;
	rect.width = titleTextureSize.x;
	rect.height = titleTextureSize.y;
	return rect;
}

Rect UiMessageBox::getButtonTextureRect(int buttonIndex) const
{
	const Int2 titleTextureSize = this->getTitleTextureSize();

	int yOffset = titleTextureSize.y;
	for (int i = 0; i < buttonIndex; i++)
	{
		yOffset += this->getButtonTextureSize(i).y;
	}

	const Int2 buttonTextureSize = this->getButtonTextureSize(buttonIndex);

	Rect rect;
	rect.x = 0;
	rect.y = yOffset;
	rect.width = this->getTotalTextureWidth();
	rect.height = buttonTextureSize.y;
	return rect;
}
