#pragma once

#include <optional>
#include <string>
#include <vector>

#include "TextRenderUtils.h"
#include "../Assets/TextureAsset.h"
#include "../Math/Vector2.h"

#include "components/utilities/Singleton.h"

enum class MouseButtonType;
enum class TextAlignment;
enum class UiPivotType;
enum class UiRenderSpace;
enum class UiTexturePatternType;
enum class UiTransformSizeType;

struct InputActionCallbackValues;

// @todo these defs will replace InitInfos eventually
struct UiElementDefinition
{
	std::string name;
	Int2 position;
	UiTransformSizeType sizeType;
	Int2 size;
	UiPivotType pivotType;
	Rect clipRect;
	int drawOrder;
	UiRenderSpace renderSpace;

	UiElementDefinition();

	void clear();
};

enum class UiImageDefinitionType
{
	Empty,
	Asset,
	Generated
};

struct UiImageDefinition
{
	UiElementDefinition element;

	UiImageDefinitionType type;

	// Asset
	TextureAsset texture;
	TextureAsset palette;

	// Generated
	UiTexturePatternType patternType;
	int generatedWidth;
	int generatedHeight;

	UiImageDefinition();

	void clear();
};

struct UiImageSlicedDefinition
{
	UiElementDefinition element;
	TextureAsset texture; // Must be a sequence of 9 textures.
	TextureAsset palette;
	std::string contentElementName;
	int minimumWidth;
	int minimumHeight;
	int paddingWidth;
	int paddingHeight;

	UiImageSlicedDefinition();

	void clear();
};

struct UiTextBoxDefinition
{
	UiElementDefinition element;
	std::string worstCaseText;
	std::string text;
	std::string fontName;
	Color defaultColor;
	TextAlignment alignment;
	std::optional<TextRenderShadowInfo> shadowInfo;
	int lineSpacing;
	bool hasCursor;

	UiTextBoxDefinition();

	void clear();
};

struct UiListBoxDefinition
{
	UiElementDefinition element;
	int textureWidth;
	int textureHeight;
	int itemPixelSpacing;
	std::string fontName;
	Color defaultTextColor;
	bool isHighlightEnabled;
	std::optional<Color> highlightedTextColor;
	MouseButtonTypeFlags buttonFlags;
	double scrollDeltaScale;

	UiListBoxDefinition();

	void clear();
};

static constexpr int UI_MESSAGE_BOX_DEFINITION_MAX_BUTTONS = 8;

using UiMessageBoxDefinitionCallback = void(*)(MouseButtonType);

struct UiMessageBoxDefinition
{
	UiElementDefinition element;
	std::string titleText;
	std::string titleFontName;
	Color titleTextColor;
	int titleMinWidth;
	int titleMinHeight;
	int titleLineSpacing;

	std::string buttonTexts[UI_MESSAGE_BOX_DEFINITION_MAX_BUTTONS];
	UiMessageBoxDefinitionCallback buttonCallbacks[UI_MESSAGE_BOX_DEFINITION_MAX_BUTTONS];
	int buttonCount;
	std::string buttonFontName;
	Color buttonTextColor;
	int buttonMinHeight;

	UiTexturePatternType patternType;
	int paddingWidth;
	int paddingHeight;

	UiMessageBoxDefinition();

	void clear();
};

using UiButtonDefinitionCallback = void(*)(MouseButtonType);

struct UiButtonDefinition
{
	UiElementDefinition element;
	MouseButtonTypeFlags buttonFlags;
	UiButtonDefinitionCallback callback;
	std::string contentElementName;

	UiButtonDefinition();
	
	void clear();
};

using UiInputListenerDefinitionCallback = void(*)(const InputActionCallbackValues&);

struct UiInputListenerDefinition
{
	std::string name;
	std::string inputActionName;
	UiInputListenerDefinitionCallback callback;

	UiInputListenerDefinition();

	void clear();
};

struct UiContextDefinition
{
	std::string name;
	int drawOrder;
	std::vector<UiImageDefinition> imageDefs;
	std::vector<UiImageSlicedDefinition> imageSlicedDefs;
	std::vector<UiTextBoxDefinition> textBoxDefs;
	std::vector<UiListBoxDefinition> listBoxDefs;
	std::vector<UiMessageBoxDefinition> messageBoxDefs;
	std::vector<UiButtonDefinition> buttonDefs;
	std::vector<UiInputListenerDefinition> inputListenerDefs;

	UiContextDefinition();

	void clear();
};

class UiLibrary : public Singleton<UiLibrary>
{
private:
	std::vector<UiContextDefinition> contextDefs; // To be instantiated by UI manager.
public:
	static constexpr char GlobalContextName[] = "Global";

	bool init(const char *folderPath);

	const UiContextDefinition &getDefinition(const char *contextName) const;
};
