#include <algorithm>

#include "TextAlignment.h"
#include "UiContext.h"
#include "UiLibrary.h"
#include "UiPivotType.h"
#include "UiRenderSpace.h"
#include "../Assets/TextureUtils.h"
#include "../Interface/AutomapUiState.h"
#include "../Interface/CharacterUiState.h"
#include "../Interface/CharacterEquipmentUiState.h"
#include "../Interface/ChooseAttributesUiState.h"
#include "../Interface/ChooseClassUiState.h"
#include "../Interface/ChooseClassCreationUiState.h"
#include "../Interface/ChooseClassQuestionsUiState.h"
#include "../Interface/ChooseGenderUiState.h"
#include "../Interface/ChooseNameUiState.h"
#include "../Interface/ChooseRaceUiState.h"
#include "../Interface/CinematicUiState.h"
#include "../Interface/GameWorldUiState.h"
#include "../Interface/ImageUiState.h"
#include "../Interface/ImageSequenceUiState.h"
#include "../Interface/LevelUpUiState.h"
#include "../Interface/LoadSaveUiState.h"
#include "../Interface/LogbookUiState.h"
#include "../Interface/MainMenuUiState.h"
#include "../Interface/MainQuestSplashUiState.h"
#include "../Interface/OptionsUiState.h"
#include "../Interface/PauseMenuUiState.h"
#include "../Interface/ProvinceMapUiState.h"
#include "../Interface/TextCinematicUiState.h"
#include "../Interface/WorldMapUiState.h"

#include "components/debug/Debug.h"
#include "components/utilities/Directory.h"
#include "components/utilities/KeyValueFile.h"
#include "components/utilities/String.h"

namespace
{
	const std::string ContextSectionName = "Context";
	const std::string Keyword_ContextName = "ContextName";
	const std::string Keyword_ContextDrawOrder = "DrawOrder";

	const std::string Keyword_EntryType = "Type";
	const std::string Keyword_EntryType_Image = "Image";
	const std::string Keyword_EntryType_ImageSliced = "ImageSliced";
	const std::string Keyword_EntryType_TextBox = "TextBox";
	const std::string Keyword_EntryType_ListBox = "ListBox";
	const std::string Keyword_EntryType_MessageBox = "MessageBox";
	const std::string Keyword_EntryType_Button = "Button";
	const std::string Keyword_EntryType_InputListener = "InputListener";
	const std::string ValidEntryTypeKeys[] = { Keyword_EntryType_Image, Keyword_EntryType_ImageSliced, Keyword_EntryType_TextBox, Keyword_EntryType_ListBox, Keyword_EntryType_MessageBox, Keyword_EntryType_Button, Keyword_EntryType_InputListener };

	const std::string Keyword_ElementPosition = "Position";
	const std::string Keyword_ElementSize = "Size";
	const std::string Keyword_ElementPivot = "Pivot";
	const std::string Keyword_ElementClipRect = "ClipRect";
	const std::string Keyword_ElementDrawOrder = "DrawOrder";
	const std::string Keyword_ElementRenderSpace = "RenderSpace";
	const std::string ValidElementKeys[] = { Keyword_ElementPosition, Keyword_ElementSize, Keyword_ElementPivot, Keyword_ElementClipRect, Keyword_ElementDrawOrder, Keyword_ElementRenderSpace };

	const std::string Keyword_ImageTexture = "Texture";
	const std::string Keyword_ImagePalette = "Palette";
	const std::string ValidImageKeys[] = { Keyword_ImageTexture, Keyword_ImagePalette };

	const std::string Keyword_ImageSlicedPatternType = "PatternType";
	const std::string Keyword_ImageSlicedContentElementName = "ContentElementName";
	const std::string Keyword_ImageSlicedMinimumWidth = "MinimumWidth";
	const std::string Keyword_ImageSlicedMinimumHeight = "MinimumHeight";
	const std::string Keyword_ImageSlicedPaddingWidth = "PaddingWidth";
	const std::string Keyword_ImageSlicedPaddingHeight = "PaddingHeight";
	const std::string ValidImageSlicedKeys[] = { Keyword_ImageSlicedPatternType, Keyword_ImageSlicedContentElementName, Keyword_ImageSlicedMinimumWidth, Keyword_ImageSlicedMinimumHeight, Keyword_ImageSlicedPaddingWidth, Keyword_ImageSlicedPaddingHeight };

	const std::string Keyword_TextBoxWorstCaseText = "WorstCaseText";
	const std::string Keyword_TextBoxText = "Text";
	const std::string Keyword_TextBoxFontName = "FontName";
	const std::string Keyword_TextBoxDefaultColor = "TextColor";
	const std::string Keyword_TextBoxAlignment = "TextAlignment";
	const std::string Keyword_TextBoxShadowInfo = "Shadow";
	const std::string Keyword_TextBoxLineSpacing = "LineSpacing";
	const std::string Keyword_TextBoxHasCursor = "HasCursor";
	const std::string ValidTextBoxKeys[] = { Keyword_TextBoxWorstCaseText, Keyword_TextBoxText, Keyword_TextBoxFontName, Keyword_TextBoxDefaultColor, Keyword_TextBoxAlignment, Keyword_TextBoxShadowInfo, Keyword_TextBoxLineSpacing, Keyword_TextBoxHasCursor };

	const std::string Keyword_ListBoxTextureSize = "TextureSize";
	const std::string Keyword_ListBoxItemPixelSpacing = "ItemSpacing";
	const std::string Keyword_ListBoxFontName = "FontName";
	const std::string Keyword_ListBoxDefaultTextColor = "TextColor";
	const std::string Keyword_ListBoxIsHighlightEnabled = "IsHighlightEnabled";
	const std::string Keyword_ListBoxHighlightedTextColor = "HighlightedTextColor";
	const std::string Keyword_ListBoxMouseButtons = "MouseButtons";
	const std::string Keyword_ListBoxScrollDeltaScale = "ScrollDeltaScale";
	const std::string ValidListBoxKeys[] = { Keyword_ListBoxTextureSize, Keyword_ListBoxItemPixelSpacing, Keyword_ListBoxFontName, Keyword_ListBoxDefaultTextColor, Keyword_ListBoxIsHighlightEnabled, Keyword_ListBoxHighlightedTextColor, Keyword_ListBoxMouseButtons, Keyword_ListBoxScrollDeltaScale };

	const std::string Keyword_MessageBoxTitleText = "TitleText";
	const std::string Keyword_MessageBoxTitleFontName = "TitleFontName";
	const std::string Keyword_MessageBoxTitleTextColor = "TitleTextColor";
	const std::string Keyword_MessageBoxTitleMinWidth = "TitleMinWidth";
	const std::string Keyword_MessageBoxTitleMinHeight = "TitleMinHeight";
	const std::string Keyword_MessageBoxTitleLineSpacing = "TitleLineSpacing";
	const std::string Keyword_MessageBoxButtonText = "ButtonText";
	const std::string Keyword_MessageBoxButtonCallback = "ButtonCallback";
	const std::string Keyword_MessageBoxButtonFontName = "ButtonFontName";
	const std::string Keyword_MessageBoxButtonTextColor = "ButtonTextColor";
	const std::string Keyword_MessageBoxButtonMinHeight = "ButtonMinHeight";
	const std::string Keyword_MessageBoxPatternType = "PatternType";
	const std::string Keyword_MessageBoxPaddingWidth = "PaddingWidth";
	const std::string Keyword_MessageBoxPaddingHeight = "PaddingHeight";
	const std::string ValidMessageBoxKeys[] = { Keyword_MessageBoxTitleText, Keyword_MessageBoxTitleFontName, Keyword_MessageBoxTitleTextColor, Keyword_MessageBoxTitleMinWidth, Keyword_MessageBoxTitleMinHeight, Keyword_MessageBoxTitleLineSpacing, Keyword_MessageBoxButtonText, Keyword_MessageBoxButtonCallback,Keyword_MessageBoxButtonFontName, Keyword_MessageBoxButtonTextColor, Keyword_MessageBoxButtonMinHeight, Keyword_MessageBoxPatternType, Keyword_MessageBoxPaddingWidth, Keyword_MessageBoxPaddingHeight };

	const std::string Keyword_ButtonMouseButtons = "MouseButtons";
	const std::string Keyword_ButtonCallback = "Callback";
	const std::string Keyword_ButtonContentElementName = Keyword_ImageSlicedContentElementName;
	const std::string ValidButtonKeys[] = { Keyword_ButtonMouseButtons, Keyword_ButtonCallback, Keyword_ButtonContentElementName };

	const std::string Keyword_InputListenerInputActionName = "InputActionName";
	const std::string Keyword_InputListenerCallback = "Callback";
	const std::string ValidInputListenerKeys[] = { Keyword_InputListenerInputActionName, Keyword_InputListenerCallback };

	enum class UiParseEntryType
	{
		None,
		Image,
		ImageSliced,
		TextBox,
		ListBox,
		MessageBox,
		Button,
		InputListener
	};

	struct UiParseState
	{
		UiParseEntryType entryType;
		UiImageDefinition imageDef;
		UiImageSlicedDefinition imageSlicedDef;
		UiTextBoxDefinition textBoxDef;
		UiListBoxDefinition listBoxDef;
		UiMessageBoxDefinition messageBoxDef;
		UiButtonDefinition buttonDef;
		UiInputListenerDefinition inputListenerDef;

		UiParseState()
		{
			this->clear();
		}

		void clear()
		{
			this->entryType = UiParseEntryType::None;
			this->imageDef.clear();
			this->imageSlicedDef.clear();
			this->textBoxDef.clear();
			this->listBoxDef.clear();
			this->messageBoxDef.clear();
			this->buttonDef.clear();
			this->inputListenerDef.clear();
		}
	};

#define DEFINE_TEXT_MAPPING(typeName, value) { #value, typeName::value }

	constexpr std::pair<const char*, UiPivotType> PivotTypeMappings[] =
	{
		DEFINE_TEXT_MAPPING(UiPivotType, TopLeft),
		DEFINE_TEXT_MAPPING(UiPivotType, Top),
		DEFINE_TEXT_MAPPING(UiPivotType, TopRight),
		DEFINE_TEXT_MAPPING(UiPivotType, MiddleLeft),
		DEFINE_TEXT_MAPPING(UiPivotType, Middle),
		DEFINE_TEXT_MAPPING(UiPivotType, MiddleRight),
		DEFINE_TEXT_MAPPING(UiPivotType, BottomLeft),
		DEFINE_TEXT_MAPPING(UiPivotType, Bottom),
		DEFINE_TEXT_MAPPING(UiPivotType, BottomRight)
	};

	constexpr std::pair<const char*, UiRenderSpace> RenderSpaceMappings[] =
	{
		DEFINE_TEXT_MAPPING(UiRenderSpace, Native),
		DEFINE_TEXT_MAPPING(UiRenderSpace, Classic)
	};

	constexpr std::pair<const char*, UiTexturePatternType> TexturePatternTypeMappings[] =
	{
		DEFINE_TEXT_MAPPING(UiTexturePatternType, Parchment),
		DEFINE_TEXT_MAPPING(UiTexturePatternType, Dark),
		DEFINE_TEXT_MAPPING(UiTexturePatternType, ShopkeeperTitle),
		DEFINE_TEXT_MAPPING(UiTexturePatternType, PlayerInventoryHighlight),
		DEFINE_TEXT_MAPPING(UiTexturePatternType, Custom1)
	};

	constexpr std::pair<const char*, TextAlignment> TextAlignmentMappings[] =
	{
		DEFINE_TEXT_MAPPING(TextAlignment, TopLeft),
		DEFINE_TEXT_MAPPING(TextAlignment, TopCenter),
		DEFINE_TEXT_MAPPING(TextAlignment, TopRight),
		DEFINE_TEXT_MAPPING(TextAlignment, MiddleLeft),
		DEFINE_TEXT_MAPPING(TextAlignment, MiddleCenter),
		DEFINE_TEXT_MAPPING(TextAlignment, MiddleRight),
		DEFINE_TEXT_MAPPING(TextAlignment, BottomLeft),
		DEFINE_TEXT_MAPPING(TextAlignment, BottomCenter),
		DEFINE_TEXT_MAPPING(TextAlignment, BottomRight)
	};

	constexpr std::pair<const char*, MouseButtonTypeFlags> MouseButtonTypeFlagsMappings[] =
	{
		{ "Left", MouseButtonTypeFlags(MouseButtonType::Left) },
		{ "Right", MouseButtonTypeFlags(MouseButtonType::Right) },
		{ "Both", MouseButtonTypeFlags(MouseButtonType::Left | MouseButtonType::Right) }
	};

#define DEFINE_CALLBACK_TUPLE(namespaceName) { namespaceName::NamespaceString, namespaceName::ButtonCallbacks, namespaceName::InputActionCallbacks }

	const std::tuple<const char*, Span<const std::pair<const char*, UiButtonDefinitionCallback>>, Span<const std::pair<const char*, UiInputListenerDefinitionCallback>>> ContextNamespaceCallbacks[] =
	{
		DEFINE_CALLBACK_TUPLE(AutomapUI),
		DEFINE_CALLBACK_TUPLE(CharacterUI),
		DEFINE_CALLBACK_TUPLE(CharacterEquipmentUI),
		DEFINE_CALLBACK_TUPLE(CharacterEquipmentItemDetailModalUI),
		DEFINE_CALLBACK_TUPLE(CharacterEquipmentDropItemModalUI),
		DEFINE_CALLBACK_TUPLE(ChooseAttributesUI),
		DEFINE_CALLBACK_TUPLE(ChooseAttributesInitialModalUI),
		DEFINE_CALLBACK_TUPLE(ChooseAttributesSaveRerollModalUI),
		DEFINE_CALLBACK_TUPLE(ChooseAttributesRemainingPointsModalUI),
		DEFINE_CALLBACK_TUPLE(ChooseAttributesPortraitModalUI),
		DEFINE_CALLBACK_TUPLE(ChooseClassUI),
		DEFINE_CALLBACK_TUPLE(ChooseClassCreationUI),
		DEFINE_CALLBACK_TUPLE(ChooseClassQuestionsUI),
		DEFINE_CALLBACK_TUPLE(ChooseClassQuestionsInitialModalUI),
		DEFINE_CALLBACK_TUPLE(ChooseClassQuestionsSuggestedClassModalUI),
		DEFINE_CALLBACK_TUPLE(ChooseGenderUI),
		DEFINE_CALLBACK_TUPLE(ChooseNameUI),
		DEFINE_CALLBACK_TUPLE(ChooseRaceUI),
		DEFINE_CALLBACK_TUPLE(ChooseRaceInitialModalUI),
		DEFINE_CALLBACK_TUPLE(ChooseRaceProvinceConfirmModalUI),
		DEFINE_CALLBACK_TUPLE(ChooseRaceProvinceConfirmed1ModalUI),
		DEFINE_CALLBACK_TUPLE(ChooseRaceProvinceConfirmed2ModalUI),
		DEFINE_CALLBACK_TUPLE(ChooseRaceProvinceConfirmed3ModalUI),
		DEFINE_CALLBACK_TUPLE(ChooseRaceProvinceConfirmed4ModalUI),
		DEFINE_CALLBACK_TUPLE(CinematicUI),
		DEFINE_CALLBACK_TUPLE(GameWorldUI),
		DEFINE_CALLBACK_TUPLE(GameWorldTextModalUI),
		DEFINE_CALLBACK_TUPLE(GameWorldLootModalUI),
		DEFINE_CALLBACK_TUPLE(GameWorldCampModalUI),
		DEFINE_CALLBACK_TUPLE(GameWorldCampManualHoursModalUI),
		DEFINE_CALLBACK_TUPLE(GameWorldConversationTopicsModalUI),
		DEFINE_CALLBACK_TUPLE(GameWorldConversationListModalUI),
		DEFINE_CALLBACK_TUPLE(GameWorldShopkeeperBackgroundModalUI),
		DEFINE_CALLBACK_TUPLE(ImageUI),
		DEFINE_CALLBACK_TUPLE(ImageSequenceUI),
		DEFINE_CALLBACK_TUPLE(LevelUpUI),
		DEFINE_CALLBACK_TUPLE(LevelUpRemainingPointsModalUI),
		DEFINE_CALLBACK_TUPLE(LoadSaveUI),
		DEFINE_CALLBACK_TUPLE(LoadSaveModalUI),
		DEFINE_CALLBACK_TUPLE(LogbookUI),
		DEFINE_CALLBACK_TUPLE(MainMenuUI),
		DEFINE_CALLBACK_TUPLE(MainQuestSplashUI),
		DEFINE_CALLBACK_TUPLE(OptionsUI),
		DEFINE_CALLBACK_TUPLE(PauseMenuUI),
		DEFINE_CALLBACK_TUPLE(ProvinceMapUI),
		DEFINE_CALLBACK_TUPLE(ProvinceMapTextModalUI),
		DEFINE_CALLBACK_TUPLE(ProvinceMapSearchInputModalUI),
		DEFINE_CALLBACK_TUPLE(ProvinceMapSearchResultsModalUI),
		DEFINE_CALLBACK_TUPLE(ProvinceMapDiseaseWarningModalUI),
		DEFINE_CALLBACK_TUPLE(TextCinematicUI),
		DEFINE_CALLBACK_TUPLE(WorldMapUI)
	};

	bool TryGetPivotTypeMapping(const std::string &str, UiPivotType *outPivotType)
	{
		const auto mappingsBegin = std::begin(PivotTypeMappings);
		const auto mappingsEnd = std::end(PivotTypeMappings);
		const auto iter = std::find_if(mappingsBegin, mappingsEnd,
			[&str](const std::pair<const char*, UiPivotType> &pair)
		{
			return pair.first == str;
		});

		if (iter == mappingsEnd)
		{
			return false;
		}

		*outPivotType = iter->second;
		return true;
	}

	bool TryGetRenderSpaceMapping(const std::string &str, UiRenderSpace *outRenderSpace)
	{
		const auto mappingsBegin = std::begin(RenderSpaceMappings);
		const auto mappingsEnd = std::end(RenderSpaceMappings);
		const auto iter = std::find_if(mappingsBegin, mappingsEnd,
			[&str](const std::pair<const char*, UiRenderSpace> &pair)
		{
			return pair.first == str;
		});

		if (iter == mappingsEnd)
		{
			return false;
		}

		*outRenderSpace = iter->second;
		return true;
	}

	bool TryGetTexturePatternTypeMapping(const std::string &str, UiTexturePatternType *outPatternType)
	{
		const auto mappingsBegin = std::begin(TexturePatternTypeMappings);
		const auto mappingsEnd = std::end(TexturePatternTypeMappings);
		const auto iter = std::find_if(mappingsBegin, mappingsEnd,
			[&str](const std::pair<const char*, UiTexturePatternType> &pair)
		{
			return pair.first == str;
		});

		if (iter == mappingsEnd)
		{
			return false;
		}

		*outPatternType = iter->second;
		return true;
	}

	bool TryGetTextAlignmentMapping(const std::string &str, TextAlignment *outAlignment)
	{
		const auto mappingsBegin = std::begin(TextAlignmentMappings);
		const auto mappingsEnd = std::end(TextAlignmentMappings);
		const auto iter = std::find_if(mappingsBegin, mappingsEnd,
			[&str](const std::pair<const char*, TextAlignment> &pair)
		{
			return pair.first == str;
		});

		if (iter == mappingsEnd)
		{
			return false;
		}

		*outAlignment = iter->second;
		return true;
	}

	bool TryGetMouseButtonTypeFlags(const std::string &str, MouseButtonTypeFlags *outFlags)
	{
		const auto mappingsBegin = std::begin(MouseButtonTypeFlagsMappings);
		const auto mappingsEnd = std::end(MouseButtonTypeFlagsMappings);
		const auto iter = std::find_if(mappingsBegin, mappingsEnd,
			[&str](const std::pair<const char*, MouseButtonTypeFlags> &pair)
		{
			return pair.first == str;
		});

		if (iter == mappingsEnd)
		{
			return false;
		}

		*outFlags = iter->second;
		return true;
	}

	bool TryGetButtonCallback(const std::string &namespaceStr, const std::string &functionName, UiButtonDefinitionCallback *outCallback)
	{
		const auto mappingsBegin = std::begin(ContextNamespaceCallbacks);
		const auto mappingsEnd = std::end(ContextNamespaceCallbacks);
		const auto namespaceIter = std::find_if(mappingsBegin, mappingsEnd,
			[&namespaceStr](const auto &tuple)
		{
			return std::get<0>(tuple) == namespaceStr;
		});

		if (namespaceIter == mappingsEnd)
		{
			return false;
		}

		Span<const std::pair<const char*, UiButtonDefinitionCallback>> callbackPairs = std::get<1>(*namespaceIter);
		const auto functionIter = std::find_if(callbackPairs.begin(), callbackPairs.end(),
			[&functionName](const std::pair<const char*, UiButtonDefinitionCallback> &pair)
		{
			return pair.first == functionName;
		});

		if (functionIter == callbackPairs.end())
		{
			return false;
		}

		*outCallback = functionIter->second;
		return true;
	}

	bool TryGetInputActionCallback(const std::string &namespaceStr, const std::string &functionName, UiInputListenerDefinitionCallback *outCallback)
	{
		const auto mappingsBegin = std::begin(ContextNamespaceCallbacks);
		const auto mappingsEnd = std::end(ContextNamespaceCallbacks);
		const auto namespaceIter = std::find_if(mappingsBegin, mappingsEnd,
			[&namespaceStr](const auto &tuple)
		{
			return std::get<0>(tuple) == namespaceStr;
		});

		if (namespaceIter == mappingsEnd)
		{
			return false;
		}

		Span<const std::pair<const char*, UiInputListenerDefinitionCallback>> callbackPairs = std::get<2>(*namespaceIter);
		const auto functionIter = std::find_if(callbackPairs.begin(), callbackPairs.end(),
			[&functionName](const std::pair<const char*, UiInputListenerDefinitionCallback> &pair)
		{
			return pair.first == functionName;
		});

		if (functionIter == callbackPairs.end())
		{
			return false;
		}

		*outCallback = functionIter->second;
		return true;
	}

	bool IsKeyValidForElementEntry(const std::string &key)
	{
		return std::find(std::begin(ValidElementKeys), std::end(ValidElementKeys), key) != std::end(ValidElementKeys);
	}

	bool IsKeyValidForImageEntry(const std::string &key)
	{
		return std::find(std::begin(ValidImageKeys), std::end(ValidImageKeys), key) != std::end(ValidImageKeys);
	}

	bool IsKeyValidForImageSlicedEntry(const std::string &key)
	{
		return std::find(std::begin(ValidImageSlicedKeys), std::end(ValidImageSlicedKeys), key) != std::end(ValidImageSlicedKeys);
	}

	bool IsKeyValidForTextBoxEntry(const std::string &key)
	{
		return std::find(std::begin(ValidTextBoxKeys), std::end(ValidTextBoxKeys), key) != std::end(ValidTextBoxKeys);
	}

	bool IsKeyValidForListBoxEntry(const std::string &key)
	{
		return std::find(std::begin(ValidListBoxKeys), std::end(ValidListBoxKeys), key) != std::end(ValidListBoxKeys);
	}

	bool IsKeyValidForMessageBoxEntry(const std::string &key)
	{
		if (key.starts_with(Keyword_MessageBoxButtonText) || key.starts_with(Keyword_MessageBoxButtonCallback))
		{
			return true;
		}

		return std::find(std::begin(ValidMessageBoxKeys), std::end(ValidMessageBoxKeys), key) != std::end(ValidMessageBoxKeys);
	}

	bool IsKeyValidForButtonEntry(const std::string &key)
	{
		return std::find(std::begin(ValidButtonKeys), std::end(ValidButtonKeys), key) != std::end(ValidButtonKeys);
	}

	bool IsKeyValidForInputListenerEntry(const std::string &key)
	{
		return std::find(std::begin(ValidInputListenerKeys), std::end(ValidInputListenerKeys), key) != std::end(ValidInputListenerKeys);
	}

	bool TryParseBoolean(const std::string &str, bool *outValue)
	{
		if (StringView::caseInsensitiveEquals(str, "true"))
		{
			*outValue = true;
			return true;
		}
		else if (StringView::caseInsensitiveEquals(str, "false"))
		{
			*outValue = false;
			return true;
		}
		else
		{
			DebugLogErrorFormat("Couldn't parse \"%s\" as a boolean.", str.c_str());
			return false;
		}
	}

	bool TryParseInteger(const std::string &str, int *outValue)
	{
		try
		{
			size_t index = 0;
			*outValue = std::stoi(str, &index);
			return index == str.size();
		}
		catch (const std::exception&)
		{
			DebugLogErrorFormat("Couldn't parse \"%s\" as an integer.", str.c_str());
			return false;
		}
	}

	bool TryParseDouble(const std::string &str, double *outValue)
	{
		try
		{
			size_t index = 0;
			*outValue = std::stod(str, &index);
			return index == str.size();
		}
		catch (const std::exception&)
		{
			DebugLogErrorFormat("Couldn't parse \"%s\" as a double.", str.c_str());
			return false;
		}
	}

	static constexpr char KEY_INDEX_SEPARATOR = '_';

	bool TryParseKeyListIndex(const std::string &key, int *outIndex)
	{
		std::string tokens[2];
		if (!String::splitExpected<2>(key, KEY_INDEX_SEPARATOR, tokens))
		{
			DebugLogErrorFormat("Couldn't split key \"%s\" to get index.", key.c_str());
			return false;
		}

		const std::string &indexStr = tokens[1];
		int index = 0;
		if (!TryParseInteger(indexStr, &index))
		{
			DebugLogErrorFormat("Couldn't parse key index \"%s\".", indexStr.c_str());
			return false;
		}

		*outIndex = index;
		return true;
	}

	std::string UnescapeText(const std::string &text)
	{
		std::string resultText;

		for (size_t i = 0; i < text.length(); i++)
		{
			const char c = text[i];
			const bool isNewline = (c == '\\') && (i < (text.length() - 1)) && (text[i + 1] == 'n');
			if (isNewline)
			{
				resultText.push_back('\n');
			}
			else
			{
				resultText.push_back(c);
			}
		}

		return resultText;
	}

	bool TryParseContextLine(const std::string &key, const std::string &value, UiContextDefinition *outContextDef)
	{
		if (key == Keyword_ContextName)
		{
			outContextDef->name = value;
		}
		else if (key == Keyword_ContextDrawOrder)
		{
			int drawOrder;
			if (!TryParseInteger(value, &drawOrder))
			{
				DebugLogErrorFormat("Couldn't parse draw order value \"%s\".", value.c_str());
				return false;
			}

			outContextDef->drawOrder = drawOrder;
		}
		else
		{
			DebugLogErrorFormat("Unrecognized context key \"%s\".", key.c_str());
			return false;
		}

		return true;
	}

	bool TryParseElementLine(const std::string &key, const std::string &value, UiElementDefinition *outElementDef)
	{
		if (!IsKeyValidForElementEntry(key))
		{
			return false;
		}

		if (key == Keyword_ElementPosition)
		{
			std::string positionTokens[2];
			if (!String::splitExpected<2>(value, ',', positionTokens))
			{
				DebugLogErrorFormat("Couldn't split position value \"%s\" into X,Y.", value.c_str());
				return false;
			}

			int positionX = 0;
			int positionY = 0;

			bool success = true;
			success &= TryParseInteger(positionTokens[0], &positionX);
			success &= TryParseInteger(positionTokens[1], &positionY);
			if (!success)
			{
				DebugLogErrorFormat("Couldn't parse position value \"%s\".", value.c_str());
				return false;
			}

			outElementDef->position.x = positionX;
			outElementDef->position.y = positionY;
		}
		else if (key == Keyword_ElementSize)
		{
			std::string sizeTokens[2];
			if (!String::splitExpected<2>(value, ',', sizeTokens))
			{
				DebugLogErrorFormat("Couldn't split size value \"%s\" into X,Y.", value.c_str());
				return false;
			}

			int sizeX = 0;
			int sizeY = 0;

			bool success = true;
			success &= TryParseInteger(sizeTokens[0], &sizeX);
			success &= TryParseInteger(sizeTokens[1], &sizeY);
			if (!success)
			{
				DebugLogErrorFormat("Couldn't parse size value \"%s\".", value.c_str());
				return false;
			}

			outElementDef->sizeType = UiTransformSizeType::Manual;
			outElementDef->size.x = sizeX;
			outElementDef->size.y = sizeY;
		}
		else if (key == Keyword_ElementPivot)
		{
			UiPivotType pivotType = static_cast<UiPivotType>(-1);
			if (!TryGetPivotTypeMapping(value, &pivotType))
			{
				DebugLogErrorFormat("Couldn't parse pivot value \"%s\".", value.c_str());
				return false;
			}

			outElementDef->pivotType = pivotType;
		}
		else if (key == Keyword_ElementClipRect)
		{
			std::string rectTokens[4];
			if (!String::splitExpected<4>(value, ',', rectTokens))
			{
				DebugLogErrorFormat("Couldn't split clip rect value \"%s\" into X,Y,width,height.", value.c_str());
				return false;
			}

			int rectX = 0;
			int rectY = 0;
			int rectWidth = 0;
			int rectHeight = 0;

			bool success = true;
			success &= TryParseInteger(rectTokens[0], &rectX);
			success &= TryParseInteger(rectTokens[1], &rectY);
			success &= TryParseInteger(rectTokens[2], &rectWidth);
			success &= TryParseInteger(rectTokens[3], &rectHeight);
			if (!success)
			{
				DebugLogErrorFormat("Couldn't parse clip rect value \"%s\".", value.c_str());
				return false;
			}

			outElementDef->clipRect.x = rectX;
			outElementDef->clipRect.y = rectY;
			outElementDef->clipRect.width = rectWidth;
			outElementDef->clipRect.height = rectHeight;
		}
		else if (key == Keyword_ElementDrawOrder)
		{
			int drawOrder = 0;
			if (!TryParseInteger(value, &drawOrder))
			{
				DebugLogErrorFormat("Couldn't parse draw order value \"%s\".", value.c_str());
				return false;
			}

			outElementDef->drawOrder = drawOrder;
		}
		else if (key == Keyword_ElementRenderSpace)
		{
			UiRenderSpace renderSpace = static_cast<UiRenderSpace>(-1);
			if (!TryGetRenderSpaceMapping(value, &renderSpace))
			{
				DebugLogErrorFormat("Couldn't parse render space value \"%s\".", value.c_str());
				return false;
			}

			outElementDef->renderSpace = renderSpace;
		}
		else
		{
			DebugLogErrorFormat("Unrecognized element key \"%s\".", key.c_str());
			return false;
		}

		return true;
	}

	bool TryParseImageLine(const std::string &key, const std::string &value, UiImageDefinition *outImageDef)
	{
		if (TryParseElementLine(key, value, &outImageDef->element))
		{
			return true;
		}

		if (!IsKeyValidForImageEntry(key))
		{
			return false;
		}

		if (key == Keyword_ImageTexture)
		{
			// @todo support TextureAsset index optional argument (check for 1 comma)
			const bool isGeneratedTexture = std::count(value.begin(), value.end(), ',') == 2;

			if (isGeneratedTexture)
			{
				std::string textureTokens[3];
				if (!String::splitExpected<3>(value, ',', textureTokens))
				{
					DebugLogErrorFormat("Couldn't split generated texture value \"%s\" into PatternType,Width,Height.", value.c_str());
					return false;
				}

				UiTexturePatternType patternType = static_cast<UiTexturePatternType>(-1);
				if (!TryGetTexturePatternTypeMapping(textureTokens[0], &patternType))
				{
					DebugLogErrorFormat("Couldn't parse generated texture pattern type value \"%s\".", value.c_str());
					return false;
				}

				int generatedWidth = 0;
				int generatedHeight = 0;

				bool success = true;
				success &= TryParseInteger(textureTokens[1], &generatedWidth);
				success &= TryParseInteger(textureTokens[2], &generatedHeight);
				if (!success)
				{
					DebugLogErrorFormat("Couldn't parse generated texture width/height values \"%s\".", value.c_str());
					return false;
				}

				outImageDef->type = UiImageDefinitionType::Generated;
				outImageDef->patternType = patternType;
				outImageDef->generatedWidth = generatedWidth;
				outImageDef->generatedHeight = generatedHeight;
			}
			else
			{
				outImageDef->type = UiImageDefinitionType::Asset;
				outImageDef->texture = TextureAsset(value);

				if (outImageDef->palette.filename.empty())
				{
					outImageDef->palette = outImageDef->texture;
				}
			}
		}
		else if (key == Keyword_ImagePalette)
		{
			outImageDef->palette = TextureAsset(value);
		}
		else
		{
			DebugLogErrorFormat("Unrecognized image key \"%s\".", key.c_str());
			return false;
		}

		return true;
	}

	bool TryParseImageSlicedLine(const std::string &key, const std::string &value, UiImageSlicedDefinition *outImageSlicedDef)
	{
		if (TryParseElementLine(key, value, &outImageSlicedDef->element))
		{
			return true;
		}

		if (!IsKeyValidForImageSlicedEntry(key))
		{
			return false;
		}

		if (key == Keyword_ImageSlicedPatternType)
		{
			UiTexturePatternType patternType = static_cast<UiTexturePatternType>(-1);
			if (!TryGetTexturePatternTypeMapping(value, &patternType))
			{
				DebugLogErrorFormat("Couldn't parse pattern type value \"%s\".", value.c_str());
				return false;
			}

			outImageSlicedDef->patternType = patternType;
		}
		else if (key == Keyword_ImageSlicedContentElementName)
		{
			outImageSlicedDef->contentElementName = value;
		}
		else if (key == Keyword_ImageSlicedMinimumWidth)
		{
			int minimumWidth = 0;
			if (!TryParseInteger(value, &minimumWidth))
			{
				DebugLogErrorFormat("Couldn't parse minimum width value \"%s\".", value.c_str());
				return false;
			}

			outImageSlicedDef->minimumWidth = minimumWidth;
		}
		else if (key == Keyword_ImageSlicedMinimumHeight)
		{
			int minimumHeight = 0;
			if (!TryParseInteger(value, &minimumHeight))
			{
				DebugLogErrorFormat("Couldn't parse minimum height value \"%s\".", value.c_str());
				return false;
			}

			outImageSlicedDef->minimumHeight = minimumHeight;
		}
		else if (key == Keyword_ImageSlicedPaddingWidth)
		{
			int paddingWidth = 0;
			if (!TryParseInteger(value, &paddingWidth))
			{
				DebugLogErrorFormat("Couldn't parse padding width value \"%s\".", value.c_str());
				return false;
			}

			outImageSlicedDef->paddingWidth = paddingWidth;
		}
		else if (key == Keyword_ImageSlicedPaddingHeight)
		{
			int paddingHeight = 0;
			if (!TryParseInteger(value, &paddingHeight))
			{
				DebugLogErrorFormat("Couldn't parse padding height value \"%s\".", value.c_str());
				return false;
			}

			outImageSlicedDef->paddingHeight = paddingHeight;
		}
		else
		{
			DebugLogErrorFormat("Unrecognized image sliced key \"%s\".", key.c_str());
			return false;
		}

		return true;
	}

	bool TryParseTextBoxLine(const std::string &key, const std::string &value, UiTextBoxDefinition *outTextBoxDef)
	{
		if (TryParseElementLine(key, value, &outTextBoxDef->element))
		{
			return true;
		}

		if (!IsKeyValidForTextBoxEntry(key))
		{
			return false;
		}

		if (key == Keyword_TextBoxWorstCaseText)
		{
			outTextBoxDef->worstCaseText = UnescapeText(value);
		}
		else if (key == Keyword_TextBoxText)
		{
			outTextBoxDef->text = UnescapeText(value);
		}
		else if (key == Keyword_TextBoxFontName)
		{
			outTextBoxDef->fontName = value;
		}
		else if (key == Keyword_TextBoxDefaultColor)
		{
			std::string colorTokens[4];
			if (!String::splitExpected<4>(value, ',', colorTokens))
			{
				DebugLogErrorFormat("Couldn't split color value \"%s\" into r,g,b,a.", value.c_str());
				return false;
			}

			int r = 0;
			int g = 0;
			int b = 0;
			int a = 0;

			bool success = true;
			success &= TryParseInteger(colorTokens[0], &r);
			success &= TryParseInteger(colorTokens[1], &g);
			success &= TryParseInteger(colorTokens[2], &b);
			success &= TryParseInteger(colorTokens[3], &a);
			if (!success)
			{
				DebugLogErrorFormat("Couldn't parse color value \"%s\".", value.c_str());
				return false;
			}

			outTextBoxDef->defaultColor = Color(r, g, b, a);
		}
		else if (key == Keyword_TextBoxAlignment)
		{
			TextAlignment alignment = static_cast<TextAlignment>(-1);
			if (!TryGetTextAlignmentMapping(value, &alignment))
			{
				DebugLogErrorFormat("Couldn't parse render space value \"%s\".", value.c_str());
				return false;
			}

			outTextBoxDef->alignment = alignment;
		}
		else if (key == Keyword_TextBoxShadowInfo)
		{
			std::string shadowTokens[6];
			if (!String::splitExpected<6>(value, ',', shadowTokens))
			{
				DebugLogErrorFormat("Couldn't split shadow value \"%s\" into offsetX,offsetY,r,g,b,a.", value.c_str());
				return false;
			}

			int offsetX = 0;
			int offsetY = 0;
			int r = 0;
			int g = 0;
			int b = 0;
			int a = 0;

			bool success = true;
			success &= TryParseInteger(shadowTokens[0], &offsetX);
			success &= TryParseInteger(shadowTokens[1], &offsetY);
			success &= TryParseInteger(shadowTokens[2], &r);
			success &= TryParseInteger(shadowTokens[3], &g);
			success &= TryParseInteger(shadowTokens[4], &b);
			success &= TryParseInteger(shadowTokens[5], &a);
			if (!success)
			{
				DebugLogErrorFormat("Couldn't parse shadow value \"%s\".", value.c_str());
				return false;
			}

			TextRenderShadowInfo shadowInfo;
			shadowInfo.offsetX = offsetX;
			shadowInfo.offsetY = offsetY;
			shadowInfo.color = Color(r, g, b, a);

			outTextBoxDef->shadowInfo = shadowInfo;
		}
		else if (key == Keyword_TextBoxLineSpacing)
		{
			int lineSpacing = 0;
			if (!TryParseInteger(value, &lineSpacing))
			{
				DebugLogErrorFormat("Couldn't parse line spacing value \"%s\".", value.c_str());
				return false;
			}

			outTextBoxDef->lineSpacing = lineSpacing;
		}
		else if (key == Keyword_TextBoxHasCursor)
		{
			bool hasCursor;
			if (!TryParseBoolean(value, &hasCursor))
			{
				DebugLogErrorFormat("Couldn't parse has cursor value \"%s\".", value.c_str());
				return false;
			}

			outTextBoxDef->hasCursor = hasCursor;
		}
		else
		{
			DebugLogErrorFormat("Unrecognized text box key \"%s\".", key.c_str());
			return false;
		}

		return true;
	}

	bool TryParseListBoxLine(const std::string &key, const std::string &value, UiListBoxDefinition *outListBoxDef)
	{
		if (TryParseElementLine(key, value, &outListBoxDef->element))
		{
			return true;
		}

		if (!IsKeyValidForListBoxEntry(key))
		{
			return false;
		}

		if (key == Keyword_ListBoxTextureSize)
		{
			std::string sizeTokens[2];
			if (!String::splitExpected<2>(value, ',', sizeTokens))
			{
				DebugLogErrorFormat("Couldn't split texture size value \"%s\" into width,height.", value.c_str());
				return false;
			}

			int textureWidth = 0;
			int textureHeight = 0;

			bool success = true;
			success &= TryParseInteger(sizeTokens[0], &textureWidth);
			success &= TryParseInteger(sizeTokens[1], &textureHeight);
			if (!success)
			{
				DebugLogErrorFormat("Couldn't parse texture size value \"%s\".", value.c_str());
				return false;
			}

			outListBoxDef->textureWidth = textureWidth;
			outListBoxDef->textureHeight = textureHeight;
		}
		else if (key == Keyword_ListBoxItemPixelSpacing)
		{
			int itemPixelSpacing = 0;
			if (!TryParseInteger(value, &itemPixelSpacing))
			{
				DebugLogErrorFormat("Couldn't parse item pixel spacing value \"%s\".", value.c_str());
				return false;
			}

			outListBoxDef->itemPixelSpacing = itemPixelSpacing;
		}
		else if (key == Keyword_ListBoxFontName)
		{
			outListBoxDef->fontName = value;
		}
		else if (key == Keyword_ListBoxDefaultTextColor)
		{
			std::string colorTokens[4];
			if (!String::splitExpected<4>(value, ',', colorTokens))
			{
				DebugLogErrorFormat("Couldn't split color value \"%s\" into r,g,b,a.", value.c_str());
				return false;
			}

			int r = 0;
			int g = 0;
			int b = 0;
			int a = 0;

			bool success = true;
			success &= TryParseInteger(colorTokens[0], &r);
			success &= TryParseInteger(colorTokens[1], &g);
			success &= TryParseInteger(colorTokens[2], &b);
			success &= TryParseInteger(colorTokens[3], &a);
			if (!success)
			{
				DebugLogErrorFormat("Couldn't parse color value \"%s\".", value.c_str());
				return false;
			}

			outListBoxDef->defaultTextColor = Color(r, g, b, a);
		}
		else if (key == Keyword_ListBoxIsHighlightEnabled)
		{
			bool isHighlightEnabled;
			if (!TryParseBoolean(value, &isHighlightEnabled))
			{
				DebugLogErrorFormat("Couldn't parse list box is highlight enabled value \"%s\".", value.c_str());
				return false;
			}

			outListBoxDef->isHighlightEnabled = isHighlightEnabled;
		}
		else if (key == Keyword_ListBoxHighlightedTextColor)
		{
			std::string colorTokens[4];
			if (!String::splitExpected<4>(value, ',', colorTokens))
			{
				DebugLogErrorFormat("Couldn't split highlighted color value \"%s\" into r,g,b,a.", value.c_str());
				return false;
			}

			int r = 0;
			int g = 0;
			int b = 0;
			int a = 0;

			bool success = true;
			success &= TryParseInteger(colorTokens[0], &r);
			success &= TryParseInteger(colorTokens[1], &g);
			success &= TryParseInteger(colorTokens[2], &b);
			success &= TryParseInteger(colorTokens[3], &a);
			if (!success)
			{
				DebugLogErrorFormat("Couldn't parse highlighted color value \"%s\".", value.c_str());
				return false;
			}

			outListBoxDef->highlightedTextColor = Color(r, g, b, a);
		}
		else if (key == Keyword_ListBoxMouseButtons)
		{
			MouseButtonTypeFlags mouseButtonTypeFlags;
			if (!TryGetMouseButtonTypeFlags(value, &mouseButtonTypeFlags))
			{
				DebugLogErrorFormat("Couldn't parse mouse button type flags value \"%s\".", value.c_str());
				return false;
			}

			outListBoxDef->buttonFlags = mouseButtonTypeFlags;
		}
		else if (key == Keyword_ListBoxScrollDeltaScale)
		{
			double scrollDeltaScale = 0.0;
			if (!TryParseDouble(value, &scrollDeltaScale))
			{
				DebugLogErrorFormat("Couldn't parse scroll delta scale value \"%s\".", value.c_str());
				return false;
			}

			outListBoxDef->scrollDeltaScale = scrollDeltaScale;
		}
		else
		{
			DebugLogErrorFormat("Unrecognized list box key \"%s\".", key.c_str());
			return false;
		}

		return true;
	}

	bool TryParseMessageBoxLine(const std::string &key, const std::string &value, UiMessageBoxDefinition *outMessageBoxDef)
	{
		if (TryParseElementLine(key, value, &outMessageBoxDef->element))
		{
			return true;
		}

		if (!IsKeyValidForMessageBoxEntry(key))
		{
			return false;
		}

		if (key == Keyword_MessageBoxTitleText)
		{
			outMessageBoxDef->titleText = UnescapeText(value);
		}
		else if (key == Keyword_MessageBoxTitleFontName)
		{
			outMessageBoxDef->titleFontName = value;
		}
		else if (key == Keyword_MessageBoxTitleTextColor)
		{
			std::string colorTokens[4];
			if (!String::splitExpected<4>(value, ',', colorTokens))
			{
				DebugLogErrorFormat("Couldn't split color value \"%s\" into r,g,b,a.", value.c_str());
				return false;
			}

			int r = 0;
			int g = 0;
			int b = 0;
			int a = 0;

			bool success = true;
			success &= TryParseInteger(colorTokens[0], &r);
			success &= TryParseInteger(colorTokens[1], &g);
			success &= TryParseInteger(colorTokens[2], &b);
			success &= TryParseInteger(colorTokens[3], &a);
			if (!success)
			{
				DebugLogErrorFormat("Couldn't parse color value \"%s\".", value.c_str());
				return false;
			}

			outMessageBoxDef->titleTextColor = Color(r, g, b, a);
		}
		else if (key == Keyword_MessageBoxTitleMinWidth)
		{
			int minWidth = 0;
			if (!TryParseInteger(value, &minWidth))
			{
				DebugLogErrorFormat("Couldn't parse min width value \"%s\".", value.c_str());
				return false;
			}

			outMessageBoxDef->titleMinWidth = minWidth;
		}
		else if (key == Keyword_MessageBoxTitleMinHeight)
		{
			int minHeight = 0;
			if (!TryParseInteger(value, &minHeight))
			{
				DebugLogErrorFormat("Couldn't parse min height value \"%s\".", value.c_str());
				return false;
			}

			outMessageBoxDef->titleMinHeight = minHeight;
		}
		else if (key == Keyword_MessageBoxTitleLineSpacing)
		{
			int lineSpacing = 0;
			if (!TryParseInteger(value, &lineSpacing))
			{
				DebugLogErrorFormat("Couldn't parse line spacing value \"%s\".", value.c_str());
				return false;
			}

			outMessageBoxDef->titleLineSpacing = lineSpacing;
		}
		else if (key.starts_with(Keyword_MessageBoxButtonText) && key.find(KEY_INDEX_SEPARATOR) != std::string::npos)
		{
			int buttonIndex = 0;
			if (!TryParseKeyListIndex(key, &buttonIndex))
			{
				DebugLogErrorFormat("Couldn't parse button text index in key \"%s\".", key.c_str());
				return false;
			}

			DebugAssertIndex(outMessageBoxDef->buttonTexts, buttonIndex);
			outMessageBoxDef->buttonTexts[buttonIndex] = UnescapeText(value);
			outMessageBoxDef->buttonCount = std::max(outMessageBoxDef->buttonCount, buttonIndex + 1);
		}
		else if (key.starts_with(Keyword_MessageBoxButtonCallback) && key.find(KEY_INDEX_SEPARATOR) != std::string::npos)
		{
			int buttonIndex = 0;
			if (!TryParseKeyListIndex(key, &buttonIndex))
			{
				DebugLogErrorFormat("Couldn't parse button callback index in key \"%s\".", key.c_str());
				return false;
			}

			std::string functionTokens[2];
			if (!String::splitExpected<2>(value, '.', functionTokens))
			{
				DebugLogErrorFormat("Couldn't split message box callback value \"%s\" into Namespace,Function.", value.c_str());
				return false;
			}

			UiMessageBoxDefinitionCallback callback;
			if (!TryGetButtonCallback(functionTokens[0], functionTokens[1], &callback))
			{
				DebugLogErrorFormat("Couldn't parse message box callback value \"%s\".", value.c_str());
				return false;
			}

			DebugAssertIndex(outMessageBoxDef->buttonCallbacks, buttonIndex);
			outMessageBoxDef->buttonCallbacks[buttonIndex] = std::move(callback);
			outMessageBoxDef->buttonCount = std::max(outMessageBoxDef->buttonCount, buttonIndex + 1);
		}
		else if (key == Keyword_MessageBoxButtonFontName)
		{
			outMessageBoxDef->buttonFontName = value;
		}
		else if (key == Keyword_MessageBoxButtonTextColor)
		{
			std::string colorTokens[4];
			if (!String::splitExpected<4>(value, ',', colorTokens))
			{
				DebugLogErrorFormat("Couldn't split color value \"%s\" into r,g,b,a.", value.c_str());
				return false;
			}

			int r = 0;
			int g = 0;
			int b = 0;
			int a = 0;

			bool success = true;
			success &= TryParseInteger(colorTokens[0], &r);
			success &= TryParseInteger(colorTokens[1], &g);
			success &= TryParseInteger(colorTokens[2], &b);
			success &= TryParseInteger(colorTokens[3], &a);
			if (!success)
			{
				DebugLogErrorFormat("Couldn't parse color value \"%s\".", value.c_str());
				return false;
			}

			outMessageBoxDef->buttonTextColor = Color(r, g, b, a);
		}
		else if (key == Keyword_MessageBoxButtonMinHeight)
		{
			int minHeight = 0;
			if (!TryParseInteger(value, &minHeight))
			{
				DebugLogErrorFormat("Couldn't parse min height value \"%s\".", value.c_str());
				return false;
			}

			outMessageBoxDef->buttonMinHeight = minHeight;
		}
		else if (key == Keyword_MessageBoxPatternType)
		{
			UiTexturePatternType patternType = static_cast<UiTexturePatternType>(-1);
			if (!TryGetTexturePatternTypeMapping(value, &patternType))
			{
				DebugLogErrorFormat("Couldn't parse pattern type value \"%s\".", value.c_str());
				return false;
			}

			outMessageBoxDef->patternType = patternType;
		}
		else if (key == Keyword_MessageBoxPaddingWidth)
		{
			int paddingWidth = 0;
			if (!TryParseInteger(value, &paddingWidth))
			{
				DebugLogErrorFormat("Couldn't parse padding width value \"%s\".", value.c_str());
				return false;
			}

			outMessageBoxDef->paddingWidth = paddingWidth;
		}
		else if (key == Keyword_MessageBoxPaddingHeight)
		{
			int paddingHeight = 0;
			if (!TryParseInteger(value, &paddingHeight))
			{
				DebugLogErrorFormat("Couldn't parse padding height value \"%s\".", value.c_str());
				return false;
			}

			outMessageBoxDef->paddingHeight = paddingHeight;
		}
		else
		{
			DebugLogErrorFormat("Unrecognized message box key \"%s\".", key.c_str());
			return false;
		}

		return true;
	}

	bool TryParseButtonLine(const std::string &key, const std::string &value, UiButtonDefinition *outButtonDef)
	{
		if (TryParseElementLine(key, value, &outButtonDef->element))
		{
			return true;
		}

		if (!IsKeyValidForButtonEntry(key))
		{
			return false;
		}

		if (key == Keyword_ButtonMouseButtons)
		{
			MouseButtonTypeFlags mouseButtonTypeFlags;
			if (!TryGetMouseButtonTypeFlags(value, &mouseButtonTypeFlags))
			{
				DebugLogErrorFormat("Couldn't parse mouse button type flags value \"%s\".", value.c_str());
				return false;
			}

			outButtonDef->buttonFlags = mouseButtonTypeFlags;
		}
		else if (key == Keyword_ButtonCallback)
		{
			std::string functionTokens[2];
			if (!String::splitExpected<2>(value, '.', functionTokens))
			{
				DebugLogErrorFormat("Couldn't split button callback value \"%s\" into Namespace,Function.", value.c_str());
				return false;
			}

			UiButtonDefinitionCallback callback;
			if (!TryGetButtonCallback(functionTokens[0], functionTokens[1], &callback))
			{
				DebugLogErrorFormat("Couldn't parse button callback value \"%s\".", value.c_str());
				return false;
			}

			outButtonDef->callback = callback;
		}
		else if (key == Keyword_ButtonContentElementName)
		{
			outButtonDef->contentElementName = value;
		}
		else
		{
			DebugLogErrorFormat("Unrecognized button key \"%s\".", key.c_str());
			return false;
		}

		return true;
	}

	bool TryParseInputListenerLine(const std::string &key, const std::string &value, UiInputListenerDefinition *outInputListenerDef)
	{
		if (!IsKeyValidForInputListenerEntry(key))
		{
			return false;
		}

		if (key == Keyword_InputListenerInputActionName)
		{
			outInputListenerDef->inputActionName = value;
		}
		else if (key == Keyword_InputListenerCallback)
		{
			std::string functionTokens[2];
			if (!String::splitExpected<2>(value, '.', functionTokens))
			{
				DebugLogErrorFormat("Couldn't split input action callback value \"%s\" into Namespace,Function.", value.c_str());
				return false;
			}

			UiInputListenerDefinitionCallback callback;
			if (!TryGetInputActionCallback(functionTokens[0], functionTokens[1], &callback))
			{
				DebugLogErrorFormat("Couldn't parse input action callback value \"%s\".", value.c_str());
				return false;
			}

			outInputListenerDef->callback = callback;
		}
		else
		{
			DebugLogErrorFormat("Unrecognized input listener key \"%s\".", key.c_str());
			return false;
		}

		return true;
	}
}

UiElementDefinition::UiElementDefinition()
{
	this->clear();
}

void UiElementDefinition::clear()
{
	this->name.clear();
	this->position = Int2::Zero;
	this->sizeType = UiTransformSizeType::Content;
	this->size = Int2::Zero;
	this->pivotType = UiPivotType::TopLeft;
	this->clipRect = Rect();
	this->drawOrder = 0;
	this->renderSpace = UiRenderSpace::Classic;
}

UiImageDefinition::UiImageDefinition()
{
	this->type = UiImageDefinitionType::Empty;
	this->patternType = static_cast<UiTexturePatternType>(-1);
	this->generatedWidth = -1;
	this->generatedHeight = -1;
}

void UiImageDefinition::clear()
{
	this->element.clear();
	this->type = UiImageDefinitionType::Empty;
	this->patternType = static_cast<UiTexturePatternType>(-1);
	this->texture = TextureAsset();
	this->palette = TextureAsset();
	this->generatedWidth = -1;
	this->generatedHeight = -1;
}

UiImageSlicedDefinition::UiImageSlicedDefinition()
{
	this->patternType = static_cast<UiTexturePatternType>(-1);
	this->minimumWidth = 0;
	this->minimumHeight = 0;
	this->paddingWidth = 0;
	this->paddingHeight = 0;
}

void UiImageSlicedDefinition::clear()
{
	this->element.clear();
	this->patternType = static_cast<UiTexturePatternType>(-1);
	this->contentElementName.clear();
	this->minimumWidth = 0;
	this->minimumHeight = 0;
	this->paddingWidth = 0;
	this->paddingHeight = 0;
}

UiTextBoxDefinition::UiTextBoxDefinition()
{
	this->alignment = static_cast<TextAlignment>(-1);
	this->lineSpacing = 0;
	this->hasCursor = false;
}

void UiTextBoxDefinition::clear()
{
	this->element.clear();
	this->worstCaseText.clear();
	this->text.clear();
	this->fontName.clear();
	this->defaultColor = Colors::Black;
	this->alignment = TextAlignment::TopLeft;
	this->shadowInfo = std::nullopt;
	this->lineSpacing = 0;
	this->hasCursor = false;
}

UiListBoxDefinition::UiListBoxDefinition()
{
	this->textureWidth = 0;
	this->textureHeight = 0;
	this->itemPixelSpacing = 0;
	this->isHighlightEnabled = true;
	this->buttonFlags = MouseButtonTypeFlags(MouseButtonType::Left);
	this->scrollDeltaScale = 1.0;
}

void UiListBoxDefinition::clear()
{
	this->element.clear();
	this->textureWidth = 0;
	this->textureHeight = 0;
	this->itemPixelSpacing = 0;
	this->fontName.clear();
	this->defaultTextColor = Colors::Black;
	this->isHighlightEnabled = true;
	this->highlightedTextColor = std::nullopt;
	this->buttonFlags = MouseButtonTypeFlags(MouseButtonType::Left);
	this->scrollDeltaScale = 1.0;
}

UiMessageBoxDefinition::UiMessageBoxDefinition()
{
	this->titleMinWidth = 0;
	this->titleMinHeight = 0;
	this->titleLineSpacing = 0;

	this->buttonCount = 0;
	this->buttonMinHeight = 0;

	this->patternType = static_cast<UiTexturePatternType>(-1);
	this->paddingWidth = 0;
	this->paddingHeight = 0;
}

void UiMessageBoxDefinition::clear()
{
	this->element.clear();
	this->titleText.clear();
	this->titleFontName.clear();
	this->titleTextColor = Color();
	this->titleMinWidth = 0;
	this->titleMinHeight = 0;
	this->titleLineSpacing = 0;
	std::fill(std::begin(this->buttonTexts), std::end(this->buttonTexts), std::string());
	std::fill(std::begin(this->buttonCallbacks), std::end(this->buttonCallbacks), [](MouseButtonType) { });
	this->buttonCount = 0;
	this->buttonFontName.clear();
	this->buttonTextColor = Color();
	this->buttonMinHeight = 0;
	this->patternType = static_cast<UiTexturePatternType>(-1);
	this->paddingWidth = 0;
	this->paddingHeight = 0;
}

UiButtonDefinition::UiButtonDefinition()
{
	this->buttonFlags = MouseButtonTypeFlags(MouseButtonType::Left);
	this->callback = nullptr;
}

void UiButtonDefinition::clear()
{
	this->element.clear();
	this->buttonFlags = MouseButtonTypeFlags(MouseButtonType::Left);
	this->callback = nullptr;
	this->contentElementName.clear();
}

UiInputListenerDefinition::UiInputListenerDefinition()
{
	this->callback = nullptr;
}

void UiInputListenerDefinition::clear()
{
	this->name.clear();
	this->callback = nullptr;
}

UiContextDefinition::UiContextDefinition()
{
	this->clear();
}

void UiContextDefinition::clear()
{
	this->name.clear();
	this->drawOrder = 0;
	this->imageDefs.clear();
	this->imageSlicedDefs.clear();
	this->textBoxDefs.clear();
	this->listBoxDefs.clear();
	this->messageBoxDefs.clear();
	this->buttonDefs.clear();
	this->inputListenerDefs.clear();
}

bool UiLibrary::init(const char *folderPath)
{
	if (String::isNullOrEmpty(folderPath))
	{
		DebugLogError("Missing UI assets directory path.");
		return false;
	}

	const std::vector<std::string> filenames = Directory::getFilesWithExtension(folderPath, ".txt");
	if (filenames.empty())
	{
		DebugLogErrorFormat("Couldn't find UI assets in \"%s\".", folderPath);
		return false;
	}

	for (const std::string &filename : filenames)
	{
		KeyValueFile keyValueFile;
		if (!keyValueFile.init(filename.c_str()))
		{
			DebugLogErrorFormat("Couldn't read \"%s\" as key value file for UI library.", filename.c_str());
			continue;
		}

		const bool isContextSectionDefined = keyValueFile.findSection(ContextSectionName) != nullptr;
		if (!isContextSectionDefined)
		{
			DebugLogErrorFormat("Missing %s section from \"%s\".", ContextSectionName.c_str(), filename.c_str());
			continue;
		}

		UiParseState parseState;
		UiContextDefinition contextDef;
		for (int sectionIndex = 0; sectionIndex < keyValueFile.getSectionCount(); sectionIndex++)
		{
			const KeyValueFileSection &section = keyValueFile.getSection(sectionIndex);
			const std::string &sectionName = section.getName();

			parseState.clear();

			for (int pairIndex = 0; pairIndex < section.getPairCount(); pairIndex++)
			{
				const std::pair<std::string, std::string> &pair = section.getPair(pairIndex);
				const std::string &key = pair.first;
				const std::string &value = pair.second;

				if (sectionName == ContextSectionName)
				{
					if (!TryParseContextLine(key, value, &contextDef))
					{
						DebugLogErrorFormat("Couldn't parse \"%s\" and \"%s\" for context \"%s\".", key.c_str(), value.c_str(), sectionName.c_str());
					}
				}
				else if (key == Keyword_EntryType)
				{
					if (parseState.entryType != UiParseEntryType::None)
					{
						DebugLogErrorFormat("Can't change parse entry type while parsing an element (key \"%s\" and value \"%s\" for entry \"%s\").", key.c_str(), value.c_str(), sectionName.c_str());
						continue;
					}

					if (value == Keyword_EntryType_Image)
					{
						parseState.entryType = UiParseEntryType::Image;
					}
					else if (value == Keyword_EntryType_ImageSliced)
					{
						parseState.entryType = UiParseEntryType::ImageSliced;
					}
					else if (value == Keyword_EntryType_TextBox)
					{
						parseState.entryType = UiParseEntryType::TextBox;
					}
					else if (value == Keyword_EntryType_ListBox)
					{
						parseState.entryType = UiParseEntryType::ListBox;
					}
					else if (value == Keyword_EntryType_MessageBox)
					{
						parseState.entryType = UiParseEntryType::MessageBox;
					}
					else if (value == Keyword_EntryType_Button)
					{
						parseState.entryType = UiParseEntryType::Button;
					}
					else if (value == Keyword_EntryType_InputListener)
					{
						parseState.entryType = UiParseEntryType::InputListener;
					}
					else
					{
						DebugLogWarningFormat("Unrecognized type \"%s\" for entry \"%s\".", value.c_str(), sectionName.c_str());
					}
				}
				else
				{
					switch (parseState.entryType)
					{
					case UiParseEntryType::None:
						DebugLogErrorFormat("No active parse entry type yet for entry \"%s\".", sectionName.c_str());
						break;
					case UiParseEntryType::Image:
						if (!TryParseImageLine(key, value, &parseState.imageDef))
						{
							DebugLogErrorFormat("Couldn't parse \"%s\" and \"%s\" for image entry \"%s\".", key.c_str(), value.c_str(), sectionName.c_str());
						}
						break;
					case UiParseEntryType::ImageSliced:
						if (!TryParseImageSlicedLine(key, value, &parseState.imageSlicedDef))
						{
							DebugLogErrorFormat("Couldn't parse \"%s\" and \"%s\" for image sliced entry \"%s\".", key.c_str(), value.c_str(), sectionName.c_str());
						}
						break;
					case UiParseEntryType::TextBox:
						if (!TryParseTextBoxLine(key, value, &parseState.textBoxDef))
						{
							DebugLogErrorFormat("Couldn't parse \"%s\" and \"%s\" for text box entry \"%s\".", key.c_str(), value.c_str(), sectionName.c_str());
						}
						break;
					case UiParseEntryType::ListBox:
						if (!TryParseListBoxLine(key, value, &parseState.listBoxDef))
						{
							DebugLogErrorFormat("Couldn't parse \"%s\" and \"%s\" for list box entry \"%s\".", key.c_str(), value.c_str(), sectionName.c_str());
						}
						break;
					case UiParseEntryType::MessageBox:
						if (!TryParseMessageBoxLine(key, value, &parseState.messageBoxDef))
						{
							DebugLogErrorFormat("Couldn't parse \"%s\" and \"%s\" for message box entry \"%s\".", key.c_str(), value.c_str(), sectionName.c_str());
						}
						break;
					case UiParseEntryType::Button:
						if (!TryParseButtonLine(key, value, &parseState.buttonDef))
						{
							DebugLogErrorFormat("Couldn't parse \"%s\" and \"%s\" for button entry \"%s\".", key.c_str(), value.c_str(), sectionName.c_str());
						}
						break;
					case UiParseEntryType::InputListener:
						if (!TryParseInputListenerLine(key, value, &parseState.inputListenerDef))
						{
							DebugLogErrorFormat("Couldn't parse \"%s\" and \"%s\" for input listener entry \"%s\".", key.c_str(), value.c_str(), sectionName.c_str());
						}
						break;
					default:
						DebugNotImplementedMsg(std::to_string(static_cast<int>(parseState.entryType)));
						break;
					}
				}
			}

			switch (parseState.entryType)
			{
			case UiParseEntryType::None:
				break;
			case UiParseEntryType::Image:
				parseState.imageDef.element.name = sectionName;
				contextDef.imageDefs.emplace_back(parseState.imageDef);
				break;
			case UiParseEntryType::ImageSliced:
				parseState.imageSlicedDef.element.name = sectionName;
				contextDef.imageSlicedDefs.emplace_back(parseState.imageSlicedDef);
				break;
			case UiParseEntryType::TextBox:
				parseState.textBoxDef.element.name = sectionName;
				contextDef.textBoxDefs.emplace_back(parseState.textBoxDef);
				break;
			case UiParseEntryType::ListBox:
				parseState.listBoxDef.element.name = sectionName;
				contextDef.listBoxDefs.emplace_back(parseState.listBoxDef);
				break;
			case UiParseEntryType::MessageBox:
				parseState.messageBoxDef.element.name = sectionName;
				contextDef.messageBoxDefs.emplace_back(parseState.messageBoxDef);
				break;
			case UiParseEntryType::Button:
				parseState.buttonDef.element.name = sectionName;
				contextDef.buttonDefs.emplace_back(parseState.buttonDef);
				break;
			case UiParseEntryType::InputListener:
				parseState.inputListenerDef.name = sectionName;
				contextDef.inputListenerDefs.emplace_back(parseState.inputListenerDef);
				break;
			default:
				DebugNotImplementedMsg(std::to_string(static_cast<int>(parseState.entryType)));
				break;
			}
		}

		this->contextDefs.emplace_back(std::move(contextDef));
	}

	return true;
}

const UiContextDefinition &UiLibrary::getDefinition(const char *contextName) const
{
	for (const UiContextDefinition &def : this->contextDefs)
	{
		if (StringView::equals(def.name, contextName))
		{
			return def;
		}
	}

	DebugCrashFormat("Couldn't find context definition for type %s.", contextName);
	return this->contextDefs[0];
}
