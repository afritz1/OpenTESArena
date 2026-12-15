#include <algorithm>
#include <cstring>
#include <numeric>

#include "FontLibrary.h"
#include "GuiUtils.h"
#include "Surface.h"
#include "TextRenderUtils.h"
#include "UiButton.h"
#include "UiContext.h"
#include "UiDrawCommand.h"
#include "UiImage.h"
#include "UiLibrary.h"
#include "UiManager.h"
#include "UiRenderSpace.h"
#include "UiTextBox.h"
#include "../Assets/ArenaPaletteName.h"
#include "../Game/Game.h"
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
#include "../Items/ItemMaterialLibrary.h"
#include "../Rendering/Window.h"

#include "components/debug/Debug.h"
#include "components/utilities/String.h"

namespace
{
	Int2 GetImageContentSize(const UiImage &image, const Renderer &renderer)
	{
		const std::optional<Int2> size = renderer.tryGetUiTextureDims(image.textureID);
		DebugAssert(size.has_value());
		return *size;
	}

	Int2 GetTextBoxContentSize(const UiTextBox &textBox)
	{
		return Int2(textBox.textureWidth, textBox.textureHeight);
	}

	Int2 GetListBoxContentSize(const UiListBox &listBox)
	{
		return Int2(listBox.textureWidth, listBox.textureHeight);
	}

	Int2 GetMessageBoxContentSize(const UiMessageBox &messageBox, const Renderer &renderer)
	{
		const std::optional<Int2> size = renderer.tryGetUiTextureDims(messageBox.textureID);
		DebugAssert(size.has_value());
		return *size;
	}
}

#define REGISTER_SCOPE_CALLBACKS(contextName) \
this->setBeginContextCallback(contextName::ContextName, contextName::create); \
this->setEndContextCallback(contextName::ContextName, contextName::destroy); \
this->setUpdateContextCallback(contextName::ContextName, contextName::update);

LoadedUiTexture::LoadedUiTexture()
{
	this->textureID = -1;
}

GeneratedUiTexture::GeneratedUiTexture()
{
	this->patternType = static_cast<UiTexturePatternType>(-1);
	this->width = -1;
	this->height = -1;
	this->textureID = -1;
}

SpellAnimationUiTexture::SpellAnimationUiTexture()
{
	this->textureID = -1;
}

PlateMaterialUiTexture::PlateMaterialUiTexture()
{
	this->materialDefID = -1;
	this->textureID = -1;
}

UiCursorOverrideState::UiCursorOverrideState(UiTextureID textureID, UiPivotType pivotType)
{
	DebugAssert(textureID >= 0);
	this->textureID = textureID;
	this->pivotType = pivotType;
}

bool UiManager::init(Renderer &renderer)
{
	REGISTER_SCOPE_CALLBACKS(AutomapUI);
	REGISTER_SCOPE_CALLBACKS(CharacterUI);
	REGISTER_SCOPE_CALLBACKS(CharacterEquipmentUI);
	REGISTER_SCOPE_CALLBACKS(ChooseAttributesUI);
	REGISTER_SCOPE_CALLBACKS(ChooseClassUI);
	REGISTER_SCOPE_CALLBACKS(ChooseClassCreationUI);
	REGISTER_SCOPE_CALLBACKS(ChooseClassQuestionsUI);
	REGISTER_SCOPE_CALLBACKS(ChooseGenderUI);
	REGISTER_SCOPE_CALLBACKS(ChooseNameUI);
	REGISTER_SCOPE_CALLBACKS(ChooseRaceUI);
	REGISTER_SCOPE_CALLBACKS(CinematicUI);
	REGISTER_SCOPE_CALLBACKS(GameWorldUI);
	REGISTER_SCOPE_CALLBACKS(ImageUI);
	REGISTER_SCOPE_CALLBACKS(ImageSequenceUI);
	REGISTER_SCOPE_CALLBACKS(LevelUpUI);
	REGISTER_SCOPE_CALLBACKS(LoadSaveUI);
	REGISTER_SCOPE_CALLBACKS(LogbookUI);
	REGISTER_SCOPE_CALLBACKS(MainMenuUI);
	REGISTER_SCOPE_CALLBACKS(MainQuestSplashUI);
	REGISTER_SCOPE_CALLBACKS(OptionsUI);
	REGISTER_SCOPE_CALLBACKS(PauseMenuUI);
	REGISTER_SCOPE_CALLBACKS(ProvinceMapUI);
	REGISTER_SCOPE_CALLBACKS(TextCinematicUI);
	REGISTER_SCOPE_CALLBACKS(WorldMapUI);

	constexpr int invalidTextureDim = 4;
	constexpr uint32_t invalidTextureColors[] =
	{
		Colors::MagentaRGBA, Colors::BlackRGBA, Colors::MagentaRGBA, Colors::BlackRGBA,
		Colors::BlackRGBA, Colors::MagentaRGBA, Colors::BlackRGBA, Colors::MagentaRGBA,
		Colors::MagentaRGBA, Colors::BlackRGBA, Colors::MagentaRGBA, Colors::BlackRGBA,
		Colors::BlackRGBA, Colors::MagentaRGBA, Colors::BlackRGBA, Colors::MagentaRGBA
	};

	this->invalidTextureID = renderer.createUiTexture(invalidTextureDim, invalidTextureDim);
	renderer.populateUiTextureNoPalette(this->invalidTextureID, Span2D<const uint32_t>(invalidTextureColors, invalidTextureDim, invalidTextureDim));

	return true;
}

void UiManager::shutdown(Renderer &renderer)
{
	this->contexts.clear();
	this->transforms.clear();
	this->elements.clear();
	this->images.clear();
	this->imageSliceds.clear();
	this->textBoxes.clear();
	this->listBoxes.clear();
	this->buttons.clear();

	for (LoadedUiTexture &texture : this->loadedTextures)
	{
		renderer.freeUiTexture(texture.textureID);
	}

	this->loadedTextures.clear();

	for (GeneratedUiTexture &texture : this->generatedTextures)
	{
		renderer.freeUiTexture(texture.textureID);
	}

	this->generatedTextures.clear();

	if (this->invalidTextureID >= 0)
	{
		renderer.freeUiTexture(this->invalidTextureID);
		this->invalidTextureID = -1;
	}

	this->beginContextCallbacks.clear();
	this->updateContextCallbacks.clear();
	this->endContextCallbacks.clear();
	this->renderElementsCache.clear();
}

UiTextureID UiManager::getOrAddTexture(const TextureAsset &textureAsset, const TextureAsset &paletteAsset, TextureManager &textureManager, Renderer &renderer)
{
	for (const LoadedUiTexture &texture : this->loadedTextures)
	{
		if ((texture.textureAsset == textureAsset) && (texture.paletteAsset == paletteAsset))
		{
			return texture.textureID;
		}
	}

	UiTextureID textureID;
	if (!TextureUtils::tryAllocUiTexture(textureAsset, paletteAsset, textureManager, renderer, &textureID))
	{
		DebugLogErrorFormat("Couldn't create UI texture \"%s\" with palette \"%s\".", textureAsset.filename.c_str(), paletteAsset.filename.c_str());
		return -1;
	}

	LoadedUiTexture newTexture;
	newTexture.textureAsset = textureAsset;
	newTexture.paletteAsset = paletteAsset;
	newTexture.textureID = textureID;
	this->loadedTextures.emplace_back(std::move(newTexture));

	return textureID;
}

UiTextureID UiManager::getOrAddTexture(UiTexturePatternType patternType, int width, int height, TextureManager &textureManager, Renderer &renderer)
{
	for (const GeneratedUiTexture &texture : this->generatedTextures)
	{
		if ((texture.patternType == patternType) && (texture.width == width) && (texture.height == height))
		{
			return texture.textureID;
		}
	}

	UiTextureID textureID = renderer.createUiTexture(width, height);
	if (textureID < 0)
	{
		DebugLogErrorFormat("Couldn't allocate UI texture with dimensions %dx%d for pattern %d.", width, height, patternType);
		return -1;
	}

	LockedTexture lockedTexture = renderer.lockUiTexture(textureID);
	if (!lockedTexture.isValid())
	{
		DebugLogErrorFormat("Couldn't lock UI texture with dimensions %dx%d for pattern %d.", width, height, patternType);
		return -1;
	}

	Span2D<uint32_t> lockedTexels = lockedTexture.getTexels32();
	TextureUtils::populateGeneratedTexture(patternType, lockedTexels, textureManager, renderer);
	renderer.unlockUiTexture(textureID);

	GeneratedUiTexture newTexture;
	newTexture.patternType = patternType;
	newTexture.width = width;
	newTexture.height = height;
	newTexture.textureID = textureID;
	this->generatedTextures.emplace_back(std::move(newTexture));

	return textureID;
}

UiTextureID UiManager::getOrAddSpellAnimationTexture(const TextureAsset &textureAsset, const TextureAsset &paletteAsset, TextureManager &textureManager, Renderer &renderer)
{
	for (const SpellAnimationUiTexture &texture : this->spellAnimTextures)
	{
		if ((texture.textureAsset == textureAsset) && (texture.paletteAsset == paletteAsset))
		{
			return texture.textureID;
		}
	}

	const std::string &animFilename = textureAsset.filename;
	const TextureMetadataID metadataID = textureManager.getMetadataID(animFilename.c_str());
	if (metadataID < 0)
	{
		DebugLogErrorFormat("Couldn't get texture metadata ID for spell animation \"%s\".", animFilename.c_str());
		return -1;
	}

	const TextureMetadata &metadata = textureManager.getMetadataHandle(metadataID);
	const PaletteID paletteID = textureManager.getPaletteID(paletteAsset);
	if (paletteID < 0)
	{
		DebugLogErrorFormat("Couldn't get palette ID for spell animation \"%s\".", paletteAsset.filename.c_str());
		return -1;
	}

	const Palette &palette = textureManager.getPaletteHandle(paletteID);
	const TextureBuilderID textureBuilderID = textureManager.getTextureBuilderID(textureAsset);
	if (textureBuilderID < 0)
	{
		DebugLogErrorFormat("Couldn't get texture builder ID for spell animation \"%s\".", textureAsset.filename.c_str());
		return -1;
	}

	const TextureBuilder &textureBuilder = textureManager.getTextureBuilderHandle(textureBuilderID);

	// Spell animation files store the left half. Need to mirror the right half.
	const int metadataWidth = metadata.getWidth(0);
	const int metadataHeight = metadata.getHeight(0);
	const int textureWidth = metadataWidth * 2;
	const int textureHeight = metadataHeight;

	UiTextureID textureID = renderer.createUiTexture(textureWidth, textureHeight);
	if (textureID < 0)
	{
		DebugLogErrorFormat("Couldn't allocate UI texture with dimensions %dx%d for spell animation \"%s\".", textureWidth, textureHeight, animFilename.c_str());
		return -1;
	}

	LockedTexture lockedTexture = renderer.lockUiTexture(textureID);
	if (!lockedTexture.isValid())
	{
		DebugLogErrorFormat("Couldn't lock UI texture with dimensions %dx%d for spell animation \"%s\".", textureWidth, textureHeight, animFilename.c_str());
		return -1;
	}

	// Some of the original art has a blank pixel column on the right edge.
	const bool isSpecialCase = textureAsset.filename.find("fire.cfa") != std::string::npos;

	Span2D<uint32_t> lockedTexels = lockedTexture.getTexels32();
	Span2D<const uint8_t> srcTexels = textureBuilder.getTexels8();
	for (int y = 0; y < metadataHeight; y++)
	{
		for (int x = 0; x < metadataWidth; x++)
		{
			const int srcX = isSpecialCase ? std::min(x, metadataWidth - 2) : x;
			const uint8_t srcTexel = srcTexels.get(srcX, y);
			const uint32_t dstTexel = palette[srcTexel].toRGBA();
			lockedTexels.set(x, y, dstTexel);
			lockedTexels.set(textureWidth - 1 - x, y, dstTexel);
		}
	}

	renderer.unlockUiTexture(textureID);

	SpellAnimationUiTexture newTexture;
	newTexture.textureAsset = textureAsset;
	newTexture.paletteAsset = paletteAsset;
	newTexture.textureID = textureID;
	this->spellAnimTextures.emplace_back(std::move(newTexture));

	return textureID;
}

UiTextureID UiManager::getOrAddPlateMaterialTexture(const TextureAsset &textureAsset, const TextureAsset &paletteAsset, ItemMaterialDefinitionID materialDefID, TextureManager &textureManager, Renderer &renderer)
{
	for (const PlateMaterialUiTexture &texture : this->plateMaterialTextures)
	{
		if ((texture.textureAsset == textureAsset) && (texture.paletteAsset == paletteAsset) && (texture.materialDefID == materialDefID))
		{
			return texture.textureID;
		}
	}

	const PaletteID paletteID = textureManager.getPaletteID(paletteAsset);
	if (paletteID < 0)
	{
		DebugLogErrorFormat("Couldn't get palette ID for plate material \"%s\".", paletteAsset.filename.c_str());
		return -1;
	}

	const Palette &palette = textureManager.getPaletteHandle(paletteID);
	const TextureBuilderID textureBuilderID = textureManager.getTextureBuilderID(textureAsset);
	if (textureBuilderID < 0)
	{
		DebugLogErrorFormat("Couldn't get texture builder ID for plate material \"%s\".", textureAsset.filename.c_str());
		return -1;
	}

	const TextureBuilder &textureBuilder = textureManager.getTextureBuilderHandle(textureBuilderID);
	if (textureBuilder.bytesPerTexel != 1)
	{
		DebugLogErrorFormat("Couldn't remap UI texture for plate material \"%s\", texels must be paletted.", textureAsset.filename.c_str());
		return -1;
	}

	const int textureWidth = textureBuilder.width;
	const int textureHeight = textureBuilder.height;
	UiTextureID textureID = renderer.createUiTexture(textureWidth, textureHeight);
	if (textureID < 0)
	{
		DebugLogErrorFormat("Couldn't allocate UI texture with dimensions %dx%d for plate material \"%s\".", textureWidth, textureHeight, textureAsset.filename.c_str());
		return -1;
	}

	LockedTexture lockedTexture = renderer.lockUiTexture(textureID);
	if (!lockedTexture.isValid())
	{
		DebugLogErrorFormat("Couldn't lock UI texture with dimensions %dx%d for plate material \"%s\".", textureWidth, textureHeight, textureAsset.filename.c_str());
		return -1;
	}

	Span2D<const uint8_t> srcTexels = textureBuilder.getTexels8();
	Span2D<uint32_t> dstTexels = lockedTexture.getTexels32();

	if (materialDefID >= 0)
	{
		const ItemMaterialDefinition &materialDef = ItemMaterialLibrary::getInstance().getDefinition(materialDefID);

		constexpr int metalRampIndex = 0xEE;
		constexpr int metalRampLength = 13;
		constexpr ArenaPlateMaterialID silverMaterialID = 2;
		constexpr int silverRampLength = 7;
		constexpr int silverDarkIndex = 0x80;
		constexpr int silverDarkLength = 5;

		uint8_t indexMap[256];
		std::iota(std::begin(indexMap), std::end(indexMap), 0);

		uint8_t paletteColorIndex = materialDef.paletteBaseIndex;
		if (materialDef.materialID == silverMaterialID)
		{
			for (int i = 0; i < silverRampLength; i++)
			{
				const int replacementIndex = metalRampIndex + i;
				DebugAssertIndex(indexMap, replacementIndex);
				indexMap[replacementIndex] = paletteColorIndex;
				paletteColorIndex++;
			}

			paletteColorIndex = silverDarkIndex;
			for (int i = 0; i < silverDarkLength; i++)
			{
				const int replacementIndex = metalRampIndex + silverRampLength + i;
				DebugAssertIndex(indexMap, replacementIndex);
				indexMap[replacementIndex] = paletteColorIndex;
				paletteColorIndex++;
			}
		}
		else
		{
			for (int i = 0; i < metalRampLength; i++)
			{
				const int replacementIndex = metalRampIndex + i;
				DebugAssertIndex(indexMap, replacementIndex);
				indexMap[replacementIndex] = paletteColorIndex;
				paletteColorIndex++;
			}
		}

		std::transform(srcTexels.begin(), srcTexels.end(), dstTexels.begin(),
			[&palette, &indexMap](const uint8_t srcTexel)
		{
			const uint8_t remappedPaletteIndex = indexMap[srcTexel];
			return palette[remappedPaletteIndex].toRGBA();
		});
	}
	else
	{
		std::transform(srcTexels.begin(), srcTexels.end(), dstTexels.begin(),
			[&palette](const uint8_t srcTexel)
		{
			return palette[srcTexel].toRGBA();
		});
	}

	renderer.unlockUiTexture(textureID);

	PlateMaterialUiTexture newTexture;
	newTexture.textureAsset = textureAsset;
	newTexture.paletteAsset = paletteAsset;
	newTexture.materialDefID = materialDefID;
	newTexture.textureID = textureID;
	this->plateMaterialTextures.emplace_back(std::move(newTexture));

	return textureID;
}

void UiManager::setBeginContextCallback(const char *contextName, const UiContextBeginCallback &callback)
{
	const std::string contextNameStr = contextName;
	const auto iter = this->beginContextCallbacks.find(contextNameStr);
	if (iter != this->beginContextCallbacks.end())
	{
		DebugLogErrorFormat("Already set begin context callback for %s.", contextName);
		return;
	}

	this->beginContextCallbacks.emplace(contextNameStr, callback);
}

void UiManager::setEndContextCallback(const char *contextName, const UiContextEndCallback &callback)
{
	const std::string contextNameStr = contextName;
	const auto iter = this->endContextCallbacks.find(contextNameStr);
	if (iter != this->endContextCallbacks.end())
	{
		DebugLogErrorFormat("Already set end context callback for %s.", contextName);
		return;
	}

	this->endContextCallbacks.emplace(contextNameStr, callback);
}

void UiManager::setUpdateContextCallback(const char *contextName, const UiContextUpdateCallback &callback)
{
	const std::string contextNameStr = contextName;
	const auto iter = this->updateContextCallbacks.find(contextNameStr);
	if (iter != this->updateContextCallbacks.end())
	{
		DebugLogErrorFormat("Already set update context callback for %s.", contextName);
		return;
	}

	this->updateContextCallbacks.emplace(contextNameStr, callback);
}

UiContextInstanceID UiManager::getContextByName(const char *name) const
{
	if (String::isNullOrEmpty(name))
	{
		DebugLogError("Can't search for context with no name.");
		return -1;
	}

	for (const UiContextInstanceID contextInstID : this->contexts.keys)
	{
		const UiContext &context = this->contexts.get(contextInstID);
		if (StringView::equals(context.name, name))
		{
			return contextInstID;
		}
	}

	return -1;
}

UiElementInstanceID UiManager::getElementByName(const char *name) const
{
	if (String::isNullOrEmpty(name))
	{
		DebugLogError("Can't search for element with no name.");
		return -1;
	}

	for (const UiElementInstanceID elementInstID : this->elements.keys)
	{
		const UiElement &element = this->elements.get(elementInstID);
		if (StringView::equals(element.name, name))
		{
			return elementInstID;
		}
	}

	return -1;
}

void UiManager::setElementActive(UiElementInstanceID elementInstID, bool active)
{
	UiElement &element = this->elements.get(elementInstID);
	element.active = active;
}

Rect UiManager::getElementClipRect(UiElementInstanceID elementInstID) const
{
	const UiElement &element = this->elements.get(elementInstID);
	return element.clipRect;
}

void UiManager::setElementClipRect(UiElementInstanceID elementInstID, Rect clipRect)
{
	UiElement &element = this->elements.get(elementInstID);
	element.clipRect = clipRect;
}

void UiManager::setElementDrawOrder(UiElementInstanceID elementInstID, int drawOrder)
{
	UiElement &element = this->elements.get(elementInstID);
	element.drawOrder = drawOrder;
}

void UiManager::setElementRenderSpace(UiElementInstanceID elementInstID, UiRenderSpace renderSpace)
{
	UiElement &element = this->elements.get(elementInstID);
	element.renderSpace = renderSpace;
}

std::vector<UiElementInstanceID> UiManager::getTopMostActiveElementsOfType(UiElementType elementType) const
{
	std::vector<UiElementInstanceID> activeInstIDs;

	const UiContextInstanceID topMostContextInstID = this->getTopMostActiveContext();

	for (const UiElementInstanceID instID : this->elements.keys)
	{
		const UiElement &element = this->elements.get(instID);
		if (!element.active)
		{
			continue;
		}

		if (element.type != elementType)
		{
			continue;
		}

		const UiContextInstanceID contextInstID = this->getContextByName(element.contextName);
		if (contextInstID != topMostContextInstID)
		{
			continue;
		}

		activeInstIDs.emplace_back(instID);
	}

	return activeInstIDs;
}

Rect UiManager::getTransformGlobalRect(UiElementInstanceID elementInstID) const
{
	const UiElement &element = this->elements.get(elementInstID);
	const UiTransform &transform = this->transforms.get(element.transformInstID);
	// @todo parent transform calculation if any

	const Rect globalRect = GuiUtils::getPivotCorrectedRect(transform.position, transform.size, transform.pivotType);
	return globalRect;
}

void UiManager::setTransformPosition(UiElementInstanceID elementInstID, Int2 position)
{
	UiElement &element = this->elements.get(elementInstID);
	UiTransform &transform = this->transforms.get(element.transformInstID);
	transform.position = position;
}

void UiManager::setTransformSizeType(UiElementInstanceID elementInstID, UiTransformSizeType sizeType)
{
	UiElement &element = this->elements.get(elementInstID);
	UiTransform &transform = this->transforms.get(element.transformInstID);
	transform.sizeType = sizeType;
}

void UiManager::setTransformSize(UiElementInstanceID elementInstID, Int2 size)
{
	UiElement &element = this->elements.get(elementInstID);
	UiTransform &transform = this->transforms.get(element.transformInstID);
	transform.size = size;
}

void UiManager::setTransformPivot(UiElementInstanceID elementInstID, UiPivotType pivotType)
{
	UiElement &element = this->elements.get(elementInstID);
	UiTransform &transform = this->transforms.get(element.transformInstID);
	transform.pivotType = pivotType;
}

const UiButtonCallback &UiManager::getButtonCallback(UiElementInstanceID elementInstID) const
{
	const UiElement &element = this->elements.get(elementInstID);
	DebugAssert(element.type == UiElementType::Button);
	const UiButton &button = this->buttons.get(element.buttonInstID);
	return button.callback;
}

bool UiManager::isMouseButtonValidForButton(UiElementInstanceID elementInstID, MouseButtonType mouseButtonType) const
{
	const UiElement &element = this->elements.get(elementInstID);
	DebugAssert(element.type == UiElementType::Button);
	const UiButton &button = this->buttons.get(element.buttonInstID);
	return MouseButtonTypeFlags(mouseButtonType).any(button.mouseButtonFlags);
}

UiElementInstanceID UiManager::createImage(const UiElementInitInfo &initInfo, UiTextureID textureID, UiContextInstanceID contextInstID, const Renderer &renderer)
{
	UiContext &context = this->contexts.get(contextInstID);
	const char *contextName = context.name.c_str();

	const UiElementInstanceID elementInstID = this->elements.alloc();
	if (elementInstID < 0)
	{
		DebugLogErrorFormat("Couldn't allocate element for image (context %s, texture ID %d).", contextName, textureID);
		return -1;
	}

	const UiTransformInstanceID transformInstID = this->transforms.alloc();
	if (transformInstID < 0)
	{
		DebugLogErrorFormat("Couldn't allocate transform for image (context %s, texture ID %d).", contextName, textureID);
		this->elements.free(elementInstID);
		return -1;
	}

	const UiImageInstanceID imageInstID = this->images.alloc();
	if (imageInstID < 0)
	{
		DebugLogErrorFormat("Couldn't allocate image (context %s, texture ID %d).", contextName, textureID);
		this->transforms.free(transformInstID);
		this->elements.free(elementInstID);
		return -1;
	}

	// Allow placeholder texture if one is not provided.
	if (textureID < 0)
	{
		textureID = this->invalidTextureID;
	}

	UiImage &image = this->images.get(imageInstID);
	image.init(textureID);

	Int2 contentSize = initInfo.size;
	if (initInfo.sizeType == UiTransformSizeType::Content)
	{
		contentSize = GetImageContentSize(image, renderer);
	}

	UiTransform &transform = this->transforms.get(transformInstID);
	transform.init(initInfo.position, contentSize, initInfo.sizeType, initInfo.pivotType);

	UiElement &element = this->elements.get(elementInstID);
	element.initImage(initInfo.name.c_str(), contextName, initInfo.clipRect, initInfo.drawOrder, initInfo.renderSpace, transformInstID, imageInstID);

	context.imageElementInstIDs.emplace_back(elementInstID);

	return elementInstID;
}

void UiManager::setImageTexture(UiElementInstanceID elementInstID, UiTextureID textureID)
{
	UiElement &element = this->elements.get(elementInstID);

	DebugAssert(element.type == UiElementType::Image);
	UiImage &image = this->images.get(element.imageInstID);
	image.textureID = textureID;
}

void UiManager::freeImage(UiElementInstanceID elementInstID)
{
	UiElement *element = this->elements.tryGet(elementInstID);
	if (element == nullptr)
	{
		return;
	}

	DebugAssert(element->type == UiElementType::Image);

	const UiContextInstanceID contextInstID = this->getContextByName(element->contextName);
	if (contextInstID >= 0)
	{
		UiContext &context = this->contexts.get(contextInstID);
		const auto iter = std::find(context.imageElementInstIDs.begin(), context.imageElementInstIDs.end(), elementInstID);
		if (iter != context.imageElementInstIDs.end())
		{
			context.imageElementInstIDs.erase(iter);
		}
	}

	this->images.free(element->imageInstID);
	this->transforms.free(element->transformInstID);
	this->elements.free(elementInstID);
}

UiElementInstanceID UiManager::createImageSliced(const UiElementInitInfo &initInfo, const UiImageSlicedInitInfo &imageSlicedInitInfo,
	UiContextInstanceID contextInstID, TextureManager &textureManager, Renderer &renderer)
{
	UiContext &context = this->contexts.get(contextInstID);
	const char *contextName = context.name.c_str();

	const UiElementInstanceID elementInstID = this->elements.alloc();
	if (elementInstID < 0)
	{
		DebugLogErrorFormat("Couldn't allocate element for image sliced (context %s).", contextName);
		return -1;
	}

	const UiTransformInstanceID transformInstID = this->transforms.alloc();
	if (transformInstID < 0)
	{
		DebugLogErrorFormat("Couldn't allocate transform for image sliced (context %s).", contextName);
		this->elements.free(elementInstID);
		return -1;
	}

	const UiImageSlicedInstanceID imageSlicedInstID = this->imageSliceds.alloc();
	if (imageSlicedInstID < 0)
	{
		DebugLogErrorFormat("Couldn't allocate image sliced (context %s).", contextName);
		this->transforms.free(transformInstID);
		this->elements.free(elementInstID);
		return -1;
	}

	Int2 contentSize = initInfo.size; // Can't rely on content element having been created yet so can't support Content type here.	
	if (contentSize != Int2::Zero)
	{
		contentSize.x += imageSlicedInitInfo.paddingWidth * 2;
		contentSize.y += imageSlicedInitInfo.paddingHeight * 2;
	}

	const UiTextureID textureID = this->invalidTextureID; // To be generated later this frame.

	UiImageSliced &imageSliced = this->imageSliceds.get(imageSlicedInstID);
	imageSliced.init(textureID, imageSlicedInitInfo.patternType, imageSlicedInitInfo.contentElementName, imageSlicedInitInfo.minimumWidth, imageSlicedInitInfo.minimumHeight, imageSlicedInitInfo.paddingWidth, imageSlicedInitInfo.paddingHeight);

	UiTransform &transform = this->transforms.get(transformInstID);
	transform.init(initInfo.position, contentSize, initInfo.sizeType, initInfo.pivotType);

	UiElement &element = this->elements.get(elementInstID);
	element.initImageSliced(initInfo.name.c_str(), contextName, initInfo.clipRect, initInfo.drawOrder, initInfo.renderSpace, transformInstID, imageSlicedInstID);

	context.imageSlicedElementInstIDs.emplace_back(elementInstID);

	return elementInstID;
}

void UiManager::freeImageSliced(UiElementInstanceID elementInstID, Renderer &renderer)
{
	UiElement *element = this->elements.tryGet(elementInstID);
	if (element == nullptr)
	{
		return;
	}

	DebugAssert(element->type == UiElementType::ImageSliced);

	const UiContextInstanceID contextInstID = this->getContextByName(element->contextName);
	if (contextInstID >= 0)
	{
		UiContext &context = this->contexts.get(contextInstID);
		const auto iter = std::find(context.imageSlicedElementInstIDs.begin(), context.imageSlicedElementInstIDs.end(), elementInstID);
		if (iter != context.imageSlicedElementInstIDs.end())
		{
			context.imageSlicedElementInstIDs.erase(iter);
		}
	}

	UiImageSliced &imageSliced = this->imageSliceds.get(element->imageSlicedInstID);
	if (imageSliced.textureID != this->invalidTextureID)
	{
		imageSliced.free(renderer);
	}

	this->imageSliceds.free(element->imageSlicedInstID);
	this->transforms.free(element->transformInstID);
	this->elements.free(elementInstID);
}

UiElementInstanceID UiManager::createTextBox(const UiElementInitInfo &initInfo, const UiTextBoxInitInfo &textBoxInitInfo,
	UiContextInstanceID contextInstID, Renderer &renderer)
{
	UiContext &context = this->contexts.get(contextInstID);
	const char *contextName = context.name.c_str();

	const UiElementInstanceID elementInstID = this->elements.alloc();
	if (elementInstID < 0)
	{
		DebugLogErrorFormat("Couldn't allocate element for text box (context %s).", contextName);
		return -1;
	}

	const UiTransformInstanceID transformInstID = this->transforms.alloc();
	if (transformInstID < 0)
	{
		DebugLogErrorFormat("Couldn't allocate transform for text box (context %s).", contextName);
		this->elements.free(elementInstID);
		return -1;
	}

	const UiTextBoxInstanceID textBoxInstID = this->textBoxes.alloc();
	if (textBoxInstID < 0)
	{
		DebugLogErrorFormat("Couldn't allocate text box (context %s).", contextName);
		this->transforms.free(transformInstID);
		this->elements.free(elementInstID);
		return -1;
	}

	const FontLibrary &fontLibrary = FontLibrary::getInstance();
	const FontDefinitionID fontDefID = fontLibrary.getDefinitionID(textBoxInitInfo.fontName.c_str());
	if (fontDefID < 0)
	{
		DebugLogErrorFormat("Couldn't get font definition index for \"%s\".", textBoxInitInfo.fontName.c_str());
		this->textBoxes.free(textBoxInstID);
		this->transforms.free(transformInstID);
		this->elements.free(elementInstID);
		return -1;
	}

	const FontDefinition &fontDef = fontLibrary.getDefinition(fontDefID);

	TextRenderTextureGenInfo textureGenInfo = TextRenderUtils::makeTextureGenInfo(textBoxInitInfo.text, fontDef, textBoxInitInfo.shadowInfo, textBoxInitInfo.lineSpacing);
	if (!textBoxInitInfo.worstCaseText.empty())
	{
		const TextRenderTextureGenInfo worstCaseTextureGenInfo = TextRenderUtils::makeTextureGenInfo(textBoxInitInfo.worstCaseText, fontDef, textBoxInitInfo.shadowInfo, textBoxInitInfo.lineSpacing);

		if ((textureGenInfo.width > worstCaseTextureGenInfo.width) || (textureGenInfo.height > worstCaseTextureGenInfo.height))
		{
			DebugLogWarningFormat("Text box texture %dx%d is bigger than worst case text %dx%d, worst case text should be lengthened (text: %s).",
				textureGenInfo.width, textureGenInfo.height, worstCaseTextureGenInfo.width, worstCaseTextureGenInfo.height, textBoxInitInfo.text.c_str());
		}

		textureGenInfo.width = std::max(textureGenInfo.width, worstCaseTextureGenInfo.width);
		textureGenInfo.height = std::max(textureGenInfo.height, worstCaseTextureGenInfo.height);
	}

	const UiTextureID textBoxTextureID = renderer.createUiTexture(textureGenInfo.width, textureGenInfo.height);

	UiTextBox &textBox = this->textBoxes.get(textBoxInstID);
	textBox.init(textBoxTextureID, textureGenInfo.width, textureGenInfo.height, fontDefID, textBoxInitInfo.defaultColor, textBoxInitInfo.tabColorPaletteID, textBoxInitInfo.alignment, textBoxInitInfo.shadowInfo, textBoxInitInfo.lineSpacing, textBoxInitInfo.hasCursor);
	textBox.text = textBoxInitInfo.text;

	Int2 contentSize = initInfo.size;
	if (initInfo.sizeType == UiTransformSizeType::Content)
	{
		contentSize = GetTextBoxContentSize(textBox);
	}

	UiTransform &transform = this->transforms.get(transformInstID);
	transform.init(initInfo.position, contentSize, initInfo.sizeType, initInfo.pivotType);

	UiElement &element = this->elements.get(elementInstID);
	element.initTextBox(initInfo.name.c_str(), contextName, initInfo.clipRect, initInfo.drawOrder, initInfo.renderSpace, transformInstID, textBoxInstID);

	context.textBoxElementInstIDs.emplace_back(elementInstID);

	return elementInstID;
}

std::string UiManager::getTextBoxText(UiElementInstanceID elementInstID) const
{
	const UiElement &element = this->elements.get(elementInstID);

	DebugAssert(element.type == UiElementType::TextBox);
	const UiTextBox &textBox = this->textBoxes.get(element.textBoxInstID);
	return textBox.text;
}

void UiManager::setTextBoxText(UiElementInstanceID elementInstID, const char *str)
{
	UiElement &element = this->elements.get(elementInstID);

	DebugAssert(element.type == UiElementType::TextBox);
	UiTextBox &textBox = this->textBoxes.get(element.textBoxInstID);

	const bool isTextGrowing = std::strlen(str) > textBox.text.length();
	textBox.text = str;

	if (textBox.hasCursor && isTextGrowing)
	{
		textBox.cursorCurrentSeconds = 0.0; // Reset blink for visual stability.
	}

	textBox.dirty = true;
}

void UiManager::setTextBoxFont(UiElementInstanceID elementInstID, const char *fontName)
{
	UiElement &element = this->elements.get(elementInstID);

	DebugAssert(element.type == UiElementType::TextBox);
	UiTextBox &textBox = this->textBoxes.get(element.textBoxInstID);
	textBox.fontDefID = FontLibrary::getInstance().getDefinitionID(fontName);
	textBox.dirty = true;
}

void UiManager::setTextBoxColor(UiElementInstanceID elementInstID, Color color)
{
	UiElement &element = this->elements.get(elementInstID);

	DebugAssert(element.type == UiElementType::TextBox);
	UiTextBox &textBox = this->textBoxes.get(element.textBoxInstID);
	textBox.defaultColor = color;
	textBox.dirty = true;
}

void UiManager::setTextBoxAlignment(UiElementInstanceID elementInstID, TextAlignment alignment)
{
	UiElement &element = this->elements.get(elementInstID);

	DebugAssert(element.type == UiElementType::TextBox);
	UiTextBox &textBox = this->textBoxes.get(element.textBoxInstID);
	textBox.alignment = alignment;
	textBox.dirty = true;
}

Int2 UiManager::getTextBoxMinimumDimensions(UiElementInstanceID elementInstID) const
{
	const UiElement &element = this->elements.get(elementInstID);

	DebugAssert(element.type == UiElementType::TextBox);
	const UiTextBox &textBox = this->textBoxes.get(element.textBoxInstID);
	const FontDefinition &fontDef = FontLibrary::getInstance().getDefinition(textBox.fontDefID);
	const TextRenderTextureGenInfo textureGenInfo = TextRenderUtils::makeTextureGenInfo(textBox.text, fontDef, textBox.shadowInfo, textBox.lineSpacing);
	return Int2(textureGenInfo.width, textureGenInfo.height);
}

void UiManager::resizeTextBox(UiElementInstanceID elementInstID, int newWidth, int newHeight, Renderer &renderer)
{
	UiElement &element = this->elements.get(elementInstID);

	DebugAssert(element.type == UiElementType::TextBox);
	UiTextBox &textBox = this->textBoxes.get(element.textBoxInstID);

	if (newWidth <= 0 || newHeight <= 0)
	{
		DebugLogErrorFormat("Can't resize text box \"%s\" to invalid dimensions %dx%d.", element.name, newWidth, newHeight);
		return;
	}

	if ((textBox.textureWidth != newWidth) || (textBox.textureHeight != newHeight))
	{
		if (textBox.textureID >= 0)
		{
			renderer.freeUiTexture(textBox.textureID);
		}

		textBox.textureID = renderer.createUiTexture(newWidth, newHeight);
		textBox.textureWidth = newWidth;
		textBox.textureHeight = newHeight;
	}

	textBox.dirty = true;
}

void UiManager::shrinkTextBoxToFit(UiElementInstanceID elementInstID, Renderer &renderer)
{
	const Int2 minimumDimensions = this->getTextBoxMinimumDimensions(elementInstID);
	this->resizeTextBox(elementInstID, minimumDimensions.x, minimumDimensions.y, renderer);
}

void UiManager::setTextBoxHasCursor(UiElementInstanceID elementInstID, bool hasCursor)
{
	UiElement &element = this->elements.get(elementInstID);

	DebugAssert(element.type == UiElementType::TextBox);
	UiTextBox &textBox = this->textBoxes.get(element.textBoxInstID);
	textBox.hasCursor = hasCursor;
	textBox.dirty = true;
}

void UiManager::freeTextBox(UiElementInstanceID elementInstID, Renderer &renderer)
{
	UiElement *element = this->elements.tryGet(elementInstID);
	if (element == nullptr)
	{
		return;
	}

	DebugAssert(element->type == UiElementType::TextBox);

	const UiContextInstanceID contextInstID = this->getContextByName(element->contextName);
	if (contextInstID >= 0)
	{
		UiContext &context = this->contexts.get(contextInstID);
		const auto iter = std::find(context.textBoxElementInstIDs.begin(), context.textBoxElementInstIDs.end(), elementInstID);
		if (iter != context.textBoxElementInstIDs.end())
		{
			context.textBoxElementInstIDs.erase(iter);
		}
	}

	UiTextBox &textBox = this->textBoxes.get(element->textBoxInstID);
	textBox.free(renderer);

	this->textBoxes.free(element->textBoxInstID);
	this->transforms.free(element->transformInstID);
	this->elements.free(elementInstID);
}

UiElementInstanceID UiManager::createListBox(const UiElementInitInfo &initInfo, const UiListBoxInitInfo &listBoxInitInfo,
	UiContextInstanceID contextInstID, Renderer &renderer)
{
	UiContext &context = this->contexts.get(contextInstID);
	const char *contextName = context.name.c_str();

	const UiElementInstanceID elementInstID = this->elements.alloc();
	if (elementInstID < 0)
	{
		DebugLogErrorFormat("Couldn't allocate element for list box (context %s).", contextName);
		return -1;
	}

	const UiTransformInstanceID transformInstID = this->transforms.alloc();
	if (transformInstID < 0)
	{
		DebugLogErrorFormat("Couldn't allocate transform for list box (context %s).", contextName);
		this->elements.free(elementInstID);
		return -1;
	}

	const UiListBoxInstanceID listBoxInstID = this->listBoxes.alloc();
	if (listBoxInstID < 0)
	{
		DebugLogErrorFormat("Couldn't allocate list box (context %s).", contextName);
		this->transforms.free(transformInstID);
		this->elements.free(elementInstID);
		return -1;
	}

	const FontLibrary &fontLibrary = FontLibrary::getInstance();
	const FontDefinitionID fontDefID = fontLibrary.getDefinitionID(listBoxInitInfo.fontName.c_str());
	if (fontDefID < 0)
	{
		DebugLogErrorFormat("Couldn't get font definition index for \"%s\".", listBoxInitInfo.fontName.c_str());
		this->listBoxes.free(listBoxInstID);
		this->transforms.free(transformInstID);
		this->elements.free(elementInstID);
		return -1;
	}

	const UiTextureID listBoxTextureID = renderer.createUiTexture(listBoxInitInfo.textureWidth, listBoxInitInfo.textureHeight);

	UiListBox &listBox = this->listBoxes.get(listBoxInstID);
	listBox.init(listBoxTextureID, listBoxInitInfo.textureWidth, listBoxInitInfo.textureHeight, listBoxInitInfo.columnPixelXOffsets,
		listBoxInitInfo.itemPixelSpacing, fontDefID, listBoxInitInfo.defaultTextColor, listBoxInitInfo.isHighlightEnabled,
		listBoxInitInfo.highlightedTextColor, listBoxInitInfo.mouseButtonFlags, listBoxInitInfo.scrollDeltaScale);

	Int2 contentSize = initInfo.size;
	if (initInfo.sizeType == UiTransformSizeType::Content)
	{
		contentSize = GetListBoxContentSize(listBox);
	}

	UiTransform &transform = this->transforms.get(transformInstID);
	transform.init(initInfo.position, initInfo.size, initInfo.sizeType, initInfo.pivotType);

	UiElement &element = this->elements.get(elementInstID);
	element.initListBox(initInfo.name.c_str(), contextName, initInfo.clipRect, initInfo.drawOrder, initInfo.renderSpace, transformInstID, listBoxInstID);

	context.listBoxElementInstIDs.emplace_back(elementInstID);

	return elementInstID;
}

int UiManager::getListBoxItemCount(UiElementInstanceID elementInstID) const
{
	const UiElement &element = this->elements.get(elementInstID);

	DebugAssert(element.type == UiElementType::ListBox);
	const UiListBox &listBox = this->listBoxes.get(element.listBoxInstID);
	return static_cast<int>(listBox.items.size());
}

int UiManager::getListBoxColumnCount(UiElementInstanceID elementInstID) const
{
	const UiElement &element = this->elements.get(elementInstID);

	DebugAssert(element.type == UiElementType::ListBox);
	const UiListBox &listBox = this->listBoxes.get(element.listBoxInstID);
	return static_cast<int>(listBox.columnPixelXOffsets.size());
}

int UiManager::getListBoxColumnPixelXOffset(UiElementInstanceID elementInstID, int column) const
{
	const UiElement &element = this->elements.get(elementInstID);

	DebugAssert(element.type == UiElementType::ListBox);
	const UiListBox &listBox = this->listBoxes.get(element.listBoxInstID);
	DebugAssertIndex(listBox.columnPixelXOffsets, column);
	return listBox.columnPixelXOffsets[column];
}

Rect UiManager::getListBoxItemGlobalRect(UiElementInstanceID elementInstID, int itemIndex) const
{
	const UiElement &element = this->elements.get(elementInstID);
	const UiTransform &listBoxTransform = this->transforms.get(element.transformInstID);

	DebugAssert(element.type == UiElementType::ListBox);
	const UiListBox &listBox = this->listBoxes.get(element.listBoxInstID);

	const FontLibrary &fontLibrary = FontLibrary::getInstance();
	const FontDefinition &fontDef = fontLibrary.getDefinition(listBox.fontDefID);
	const int itemHeight = fontDef.characterHeight;
	const double itemCurrentLocalY = listBox.getItemCurrentLocalY(itemIndex);
	const Rect itemLocalRect(
		0,
		static_cast<int>(itemCurrentLocalY),
		listBoxTransform.size.x,
		itemHeight);
	const Rect itemGlobalRect(
		listBoxTransform.position.x + itemLocalRect.getLeft(),
		listBoxTransform.position.y + itemLocalRect.getTop(),
		itemLocalRect.width,
		itemLocalRect.height);

	return itemGlobalRect;
}

const UiListBoxItemCallback &UiManager::getListBoxItemCallback(UiElementInstanceID elementInstID, int itemIndex) const
{
	const UiElement &element = this->elements.get(elementInstID);

	DebugAssert(element.type == UiElementType::ListBox);
	const UiListBox &listBox = this->listBoxes.get(element.listBoxInstID);
	DebugAssertIndex(listBox.items, itemIndex);
	return listBox.items[itemIndex].callback;
}

int UiManager::getListBoxHighlightedItemIndex(UiElementInstanceID elementInstID) const
{
	const UiElement &element = this->elements.get(elementInstID);

	DebugAssert(element.type == UiElementType::ListBox);
	const UiListBox &listBox = this->listBoxes.get(element.listBoxInstID);
	return listBox.highlightedItemIndex;
}

void UiManager::setListBoxItemTextAtColumn(UiElementInstanceID elementInstID, int index, int column, const char *text)
{
	UiElement &element = this->elements.get(elementInstID);

	DebugAssert(element.type == UiElementType::ListBox);
	UiListBox &listBox = this->listBoxes.get(element.listBoxInstID);

	DebugAssertIndex(listBox.items, index);
	UiListBoxItem &item = listBox.items[index];
	DebugAssertIndex(item.textColumns, column);
	item.textColumns[column] = std::string(text);

	listBox.dirty = true;
}

void UiManager::setListBoxItemText(UiElementInstanceID elementInstID, int index, const char *text)
{
	this->setListBoxItemTextAtColumn(elementInstID, index, 0, text);
}

void UiManager::setListBoxItemColorOverride(UiElementInstanceID elementInstID, int index, const std::optional<Color> &color)
{
	UiElement &element = this->elements.get(elementInstID);

	DebugAssert(element.type == UiElementType::ListBox);
	UiListBox &listBox = this->listBoxes.get(element.listBoxInstID);

	DebugAssertIndex(listBox.items, index);
	UiListBoxItem &item = listBox.items[index];
	item.overrideColor = color;

	listBox.dirty = true;
}

int UiManager::getListBoxHoveredItemIndex(UiElementInstanceID elementInstID, const InputManager &inputManager, const Window &window) const
{
	const UiElement &element = this->elements.get(elementInstID);

	DebugAssert(element.type == UiElementType::ListBox);
	const UiListBox &listBox = this->listBoxes.get(element.listBoxInstID);

	Int2 mousePosition = inputManager.getMousePosition();
	if (element.renderSpace == UiRenderSpace::Classic)
	{
		const Int2 classicMousePosition = window.nativeToOriginal(mousePosition);
		mousePosition = classicMousePosition;
	}

	const Rect listBoxRect = this->getTransformGlobalRect(elementInstID);
	if (!listBoxRect.contains(mousePosition))
	{
		return -1;
	}

	const int listBoxItemCount = this->getListBoxItemCount(elementInstID);
	for (int i = 0; i < listBoxItemCount; i++)
	{
		const Rect itemGlobalRect = this->getListBoxItemGlobalRect(elementInstID, i);
		if (itemGlobalRect.contains(mousePosition))
		{
			return i;
		}
	}

	return -1;
}

bool UiManager::isMouseButtonValidForListBox(UiElementInstanceID elementInstID, MouseButtonType mouseButtonType) const
{
	const UiElement &element = this->elements.get(elementInstID);
	DebugAssert(element.type == UiElementType::ListBox);
	const UiListBox &listBox = this->listBoxes.get(element.listBoxInstID);
	return MouseButtonTypeFlags(mouseButtonType).any(listBox.mouseButtonFlags);
}

void UiManager::insertListBoxItem(UiElementInstanceID elementInstID, int index, UiListBoxItem &&item)
{
	UiElement &element = this->elements.get(elementInstID);

	DebugAssert(element.type == UiElementType::ListBox);
	UiListBox &listBox = this->listBoxes.get(element.listBoxInstID);

	DebugAssert(index >= 0);
	DebugAssert(index <= listBox.items.size());
	listBox.items.emplace(listBox.items.begin() + index, std::move(item));
	listBox.dirty = true;
}

void UiManager::insertBackListBoxItem(UiElementInstanceID elementInstID, UiListBoxItem &&item)
{
	UiElement &element = this->elements.get(elementInstID);

	DebugAssert(element.type == UiElementType::ListBox);
	UiListBox &listBox = this->listBoxes.get(element.listBoxInstID);
	listBox.items.emplace_back(std::move(item));
	listBox.dirty = true;
}

void UiManager::eraseListBoxItem(UiElementInstanceID elementInstID, int index)
{
	UiElement &element = this->elements.get(elementInstID);

	DebugAssert(element.type == UiElementType::ListBox);
	UiListBox &listBox = this->listBoxes.get(element.listBoxInstID);

	DebugAssert(index >= 0);
	DebugAssert(index < listBox.items.size());
	listBox.items.erase(listBox.items.begin() + index);
	listBox.dirty = true;

	const int newItemsCount = static_cast<int>(listBox.items.size());
	if (listBox.highlightedItemIndex == newItemsCount)
	{
		listBox.highlightedItemIndex = std::max(listBox.highlightedItemIndex - 1, 0);
	}
}

void UiManager::clearListBox(UiElementInstanceID elementInstID)
{
	UiElement &element = this->elements.get(elementInstID);

	DebugAssert(element.type == UiElementType::ListBox);
	UiListBox &listBox = this->listBoxes.get(element.listBoxInstID);
	listBox.items.clear();
	listBox.dirty = true;
}

void UiManager::selectListBoxItem(UiElementInstanceID elementInstID, int index, MouseButtonType mouseButtonType)
{
	UiElement &element = this->elements.get(elementInstID);

	DebugAssert(element.type == UiElementType::ListBox);
	UiListBox &listBox = this->listBoxes.get(element.listBoxInstID);
	listBox.dirty = true; // Always set dirty in case callback modifies this list box.

	if (listBox.isHighlightEnabled)
	{
		if (index != listBox.highlightedItemIndex)
		{
			listBox.highlightedItemIndex = index;
			return;
		}
	}

	DebugAssertIndex(listBox.items, index);
	const UiListBoxItemCallback &callback = listBox.items[index].callback;
	callback(mouseButtonType);

	if (listBox.isHighlightEnabled)
	{
		const int newItemsCount = static_cast<int>(listBox.items.size());
		if (listBox.highlightedItemIndex == newItemsCount)
		{
			listBox.highlightedItemIndex = std::max(listBox.highlightedItemIndex - 1, 0);
		}
	}
}

void UiManager::scrollListBoxDown(UiElementInstanceID elementInstID)
{
	UiElement &element = this->elements.get(elementInstID);
	UiTransform &listBoxTransform = this->transforms.get(element.transformInstID);

	DebugAssert(element.type == UiElementType::ListBox);
	UiListBox &listBox = this->listBoxes.get(element.listBoxInstID);
	const int itemCount = static_cast<int>(listBox.items.size());

	const FontLibrary &fontLibrary = FontLibrary::getInstance();
	const FontDefinition &fontDef = fontLibrary.getDefinition(listBox.fontDefID);
	const int itemHeight = fontDef.characterHeight;

	const int itemHeightSum = itemHeight * itemCount;
	const int itemPaddingSum = listBox.itemPixelSpacing * std::max(0, itemCount - 1);
	const int totalItemSizeSum = itemHeightSum + itemPaddingSum;
	const double maxScrollPixelOffset = std::max(0.0, static_cast<double>(totalItemSizeSum - listBoxTransform.size.y));
	listBox.scrollPixelOffset = std::min(listBox.scrollPixelOffset + listBox.getScrollDeltaPixels(), maxScrollPixelOffset);
	listBox.dirty = true;
}

void UiManager::scrollListBoxUp(UiElementInstanceID elementInstID)
{
	UiElement &element = this->elements.get(elementInstID);

	DebugAssert(element.type == UiElementType::ListBox);
	UiListBox &listBox = this->listBoxes.get(element.listBoxInstID);
	listBox.scrollPixelOffset = std::max(0.0, listBox.scrollPixelOffset - listBox.getScrollDeltaPixels());
	listBox.dirty = true;
}

void UiManager::freeListBox(UiElementInstanceID elementInstID, Renderer &renderer)
{
	UiElement *element = this->elements.tryGet(elementInstID);
	if (element == nullptr)
	{
		return;
	}

	DebugAssert(element->type == UiElementType::ListBox);

	const UiContextInstanceID contextInstID = this->getContextByName(element->contextName);
	if (contextInstID >= 0)
	{
		UiContext &context = this->contexts.get(contextInstID);
		const auto iter = std::find(context.listBoxElementInstIDs.begin(), context.listBoxElementInstIDs.end(), elementInstID);
		if (iter != context.listBoxElementInstIDs.end())
		{
			context.listBoxElementInstIDs.erase(iter);
		}
	}

	UiListBox &listBox = this->listBoxes.get(element->listBoxInstID);
	listBox.free(renderer);

	this->listBoxes.free(element->listBoxInstID);
	this->transforms.free(element->transformInstID);
	this->elements.free(elementInstID);
}

UiElementInstanceID UiManager::createMessageBox(const UiElementInitInfo &initInfo, const UiMessageBoxInitInfo &messageBoxInitInfo, UiContextInstanceID contextInstID, TextureManager &textureManager, Renderer &renderer)
{
	UiContext &context = this->contexts.get(contextInstID);
	const char *contextName = context.name.c_str();

	const UiElementInstanceID elementInstID = this->elements.alloc();
	if (elementInstID < 0)
	{
		DebugLogErrorFormat("Couldn't allocate element for message box (context %s).", contextName);
		return -1;
	}

	const UiTransformInstanceID transformInstID = this->transforms.alloc();
	if (transformInstID < 0)
	{
		DebugLogErrorFormat("Couldn't allocate transform for message box (context %s).", contextName);
		this->elements.free(elementInstID);
		return -1;
	}

	const UiMessageBoxInstanceID messageBoxInstID = this->messageBoxes.alloc();
	if (messageBoxInstID < 0)
	{
		DebugLogErrorFormat("Couldn't allocate message box (context %s).", contextName);
		this->transforms.free(transformInstID);
		this->elements.free(elementInstID);
		return -1;
	}

	const PaletteID paletteID = textureManager.getPaletteID(ArenaPaletteName::Default);

	const FontLibrary &fontLibrary = FontLibrary::getInstance();
	const FontDefinitionID titleFontDefID = fontLibrary.getDefinitionID(messageBoxInitInfo.titleFontName.c_str());
	const FontDefinitionID buttonFontDefID = fontLibrary.getDefinitionID(messageBoxInitInfo.buttonFontName.c_str());

	UiMessageBox &messageBox = this->messageBoxes.get(messageBoxInstID);
	messageBox.init(this->invalidTextureID, paletteID, messageBoxInitInfo.titleText, titleFontDefID, messageBoxInitInfo.titleTextColor,
		messageBoxInitInfo.titleMinWidth, messageBoxInitInfo.titleMinHeight, messageBoxInitInfo.titleLineSpacing, messageBoxInitInfo.buttonTexts,
		messageBoxInitInfo.buttonCallbacks, buttonFontDefID, messageBoxInitInfo.buttonTextColor, messageBoxInitInfo.buttonMinHeight,
		messageBoxInitInfo.buttonCount, messageBoxInitInfo.patternType, messageBoxInitInfo.paddingWidth, messageBoxInitInfo.paddingHeight);

	UiTransform &transform = this->transforms.get(transformInstID);
	transform.init(initInfo.position, initInfo.size, initInfo.sizeType, initInfo.pivotType);

	UiElement &element = this->elements.get(elementInstID);
	element.initMessageBox(initInfo.name.c_str(), contextName, initInfo.clipRect, initInfo.drawOrder, initInfo.renderSpace, transformInstID, messageBoxInstID);

	context.messageBoxElementInstIDs.emplace_back(elementInstID);

	return elementInstID;
}

int UiManager::getMessageBoxButtonCount(UiElementInstanceID elementInstID) const
{
	const UiElement &element = this->elements.get(elementInstID);

	DebugAssert(element.type == UiElementType::MessageBox);
	const UiMessageBox &messageBox = this->messageBoxes.get(element.messageBoxInstID);
	return messageBox.buttonCount;
}

Rect UiManager::getMessageBoxButtonGlobalRect(UiElementInstanceID elementInstID, int buttonIndex) const
{
	const UiElement &element = this->elements.get(elementInstID);

	DebugAssert(element.type == UiElementType::MessageBox);
	const UiMessageBox &messageBox = this->messageBoxes.get(element.messageBoxInstID);

	const Rect messageBoxGlobalRect = this->getTransformGlobalRect(elementInstID);
	const Rect buttonLocalRect = messageBox.getButtonTextureRect(buttonIndex);
	const Rect buttonGlobalRect(
		messageBoxGlobalRect.x,
		messageBoxGlobalRect.y + buttonLocalRect.y,
		buttonLocalRect.width,
		buttonLocalRect.height);
	return buttonGlobalRect;
}

const UiMessageBoxButtonCallback &UiManager::getMessageBoxButtonCallback(UiElementInstanceID elementInstID, int buttonIndex) const
{
	const UiElement &element = this->elements.get(elementInstID);

	DebugAssert(element.type == UiElementType::MessageBox);
	const UiMessageBox &messageBox = this->messageBoxes.get(element.messageBoxInstID);
	DebugAssertIndex(messageBox.buttonCallbacks, buttonIndex);
	return messageBox.buttonCallbacks[buttonIndex];
}

bool UiManager::isMouseButtonValidForMessageBoxButtons(UiElementInstanceID elementInstID, MouseButtonType mouseButtonType) const
{
	const UiElement &element = this->elements.get(elementInstID);

	DebugAssert(element.type == UiElementType::MessageBox);
	const UiMessageBox &messageBox = this->messageBoxes.get(element.messageBoxInstID);
	return mouseButtonType == MouseButtonType::Left;
}

void UiManager::setMessageBoxTitleText(UiElementInstanceID elementInstID, const char *text)
{
	UiElement &element = this->elements.get(elementInstID);

	DebugAssert(element.type == UiElementType::MessageBox);
	UiMessageBox &messageBox = this->messageBoxes.get(element.messageBoxInstID);
	messageBox.titleText = text;
	messageBox.dirty = true;
}

void UiManager::setMessageBoxButtonCount(UiElementInstanceID elementInstID, int buttonCount)
{
	UiElement &element = this->elements.get(elementInstID);

	DebugAssert(element.type == UiElementType::MessageBox);
	UiMessageBox &messageBox = this->messageBoxes.get(element.messageBoxInstID);
	DebugAssert(buttonCount >= 0);
	DebugAssert(buttonCount <= UI_MESSAGE_BOX_MAX_BUTTONS);
	messageBox.buttonCount = buttonCount;
	messageBox.dirty = true;
}

void UiManager::setMessageBoxButtonText(UiElementInstanceID elementInstID, int buttonIndex, const char *text)
{
	UiElement &element = this->elements.get(elementInstID);

	DebugAssert(element.type == UiElementType::MessageBox);
	UiMessageBox &messageBox = this->messageBoxes.get(element.messageBoxInstID);
	DebugAssertIndex(messageBox.buttonTexts, buttonIndex);
	messageBox.buttonTexts[buttonIndex] = text;
	messageBox.dirty = true;
}

void UiManager::setMessageBoxButtonCallback(UiElementInstanceID elementInstID, int buttonIndex, const UiMessageBoxButtonCallback &callback)
{
	UiElement &element = this->elements.get(elementInstID);

	DebugAssert(element.type == UiElementType::MessageBox);
	UiMessageBox &messageBox = this->messageBoxes.get(element.messageBoxInstID);
	DebugAssertIndex(messageBox.buttonTexts, buttonIndex);
	messageBox.buttonCallbacks[buttonIndex] = callback;
	messageBox.dirty = true;
}

void UiManager::clearMessageBoxButtons(UiElementInstanceID elementInstID)
{
	UiElement &element = this->elements.get(elementInstID);

	DebugAssert(element.type == UiElementType::MessageBox);
	UiMessageBox &messageBox = this->messageBoxes.get(element.messageBoxInstID);
	std::fill(std::begin(messageBox.buttonTexts), std::end(messageBox.buttonTexts), "");
	std::fill(std::begin(messageBox.buttonCallbacks), std::end(messageBox.buttonCallbacks), [](MouseButtonType) { });
	messageBox.buttonCount = 0;
	messageBox.dirty = true;
}

void UiManager::freeMessageBox(UiElementInstanceID elementInstID, Renderer &renderer)
{
	UiElement *element = this->elements.tryGet(elementInstID);
	if (element == nullptr)
	{
		return;
	}

	DebugAssert(element->type == UiElementType::MessageBox);

	const UiContextInstanceID contextInstID = this->getContextByName(element->contextName);
	if (contextInstID >= 0)
	{
		UiContext &context = this->contexts.get(contextInstID);
		const auto iter = std::find(context.messageBoxElementInstIDs.begin(), context.messageBoxElementInstIDs.end(), elementInstID);
		if (iter != context.messageBoxElementInstIDs.end())
		{
			context.messageBoxElementInstIDs.erase(iter);
		}
	}

	UiMessageBox &messageBox = this->messageBoxes.get(element->messageBoxInstID);
	messageBox.free(renderer);

	this->messageBoxes.free(element->messageBoxInstID);
	this->transforms.free(element->transformInstID);
	this->elements.free(elementInstID);
}

UiElementInstanceID UiManager::createButton(const UiElementInitInfo &initInfo, const UiButtonInitInfo &buttonInitInfo, UiContextInstanceID contextInstID)
{
	UiContext &context = this->contexts.get(contextInstID);
	const char *contextName = context.name.c_str();

	const UiElementInstanceID elementInstID = this->elements.alloc();
	if (elementInstID < 0)
	{
		DebugLogErrorFormat("Couldn't allocate element for button (context %s).", contextName);
		return -1;
	}

	const UiTransformInstanceID transformInstID = this->transforms.alloc();
	if (transformInstID < 0)
	{
		DebugLogErrorFormat("Couldn't allocate transform for button (context %s).", contextName);
		this->elements.free(elementInstID);
		return -1;
	}

	const UiButtonInstanceID buttonInstID = this->buttons.alloc();
	if (buttonInstID < 0)
	{
		DebugLogErrorFormat("Couldn't allocate button (context %s).", contextName);
		this->transforms.free(transformInstID);
		this->elements.free(elementInstID);
		return -1;
	}

	UiButton &button = this->buttons.get(buttonInstID);
	button.init(buttonInitInfo.mouseButtonFlags, buttonInitInfo.callback, buttonInitInfo.contentElementName);

	UiTransform &transform = this->transforms.get(transformInstID);
	transform.init(initInfo.position, initInfo.size, initInfo.sizeType, initInfo.pivotType);

	UiElement &element = this->elements.get(elementInstID);
	element.initButton(initInfo.name.c_str(), contextName, initInfo.clipRect, initInfo.drawOrder, initInfo.renderSpace, transformInstID, buttonInstID);

	context.buttonElementInstIDs.emplace_back(elementInstID);

	return elementInstID;
}

void UiManager::freeButton(UiElementInstanceID elementInstID)
{
	UiElement *element = this->elements.tryGet(elementInstID);
	if (element == nullptr)
	{
		return;
	}

	DebugAssert(element->type == UiElementType::Button);

	const UiContextInstanceID contextInstID = this->getContextByName(element->contextName);
	if (contextInstID >= 0)
	{
		UiContext &context = this->contexts.get(contextInstID);
		const auto iter = std::find(context.buttonElementInstIDs.begin(), context.buttonElementInstIDs.end(), elementInstID);
		if (iter != context.buttonElementInstIDs.end())
		{
			context.buttonElementInstIDs.erase(iter);
		}
	}

	this->buttons.free(element->buttonInstID);
	this->transforms.free(element->transformInstID);
	this->elements.free(elementInstID);
}

void UiManager::addInputActionListener(const char *actionName, const InputActionCallback &callback, const char *contextName, InputManager &inputManager)
{
	const InputListenerID listenerID = inputManager.addInputActionListener(actionName, callback, contextName);
	const UiContextInstanceID contextInstID = this->getContextByName(contextName);
	UiContext &context = this->contexts.get(contextInstID);
	context.inputActionListenerIDs.emplace_back(listenerID);
}

void UiManager::addMouseButtonChangedListener(const MouseButtonChangedCallback &callback, const char *contextName, InputManager &inputManager)
{
	const InputListenerID listenerID = inputManager.addMouseButtonChangedListener(callback, contextName);
	const UiContextInstanceID contextInstID = this->getContextByName(contextName);
	UiContext &context = this->contexts.get(contextInstID);
	context.mouseButtonChangedListenerIDs.emplace_back(listenerID);
}

void UiManager::addMouseButtonHeldListener(const MouseButtonHeldCallback &callback, const char *contextName, InputManager &inputManager)
{
	const InputListenerID listenerID = inputManager.addMouseButtonHeldListener(callback, contextName);
	const UiContextInstanceID contextInstID = this->getContextByName(contextName);
	UiContext &context = this->contexts.get(contextInstID);
	context.mouseButtonHeldListenerIDs.emplace_back(listenerID);
}

void UiManager::addMouseScrollChangedListener(const MouseScrollChangedCallback &callback, const char *contextName, InputManager &inputManager)
{
	const InputListenerID listenerID = inputManager.addMouseScrollChangedListener(callback, contextName);
	const UiContextInstanceID contextInstID = this->getContextByName(contextName);
	UiContext &context = this->contexts.get(contextInstID);
	context.mouseScrollChangedListenerIDs.emplace_back(listenerID);
}

void UiManager::addMouseMotionListener(const MouseMotionCallback &callback, const char *contextName, InputManager &inputManager)
{
	const InputListenerID listenerID = inputManager.addMouseMotionListener(callback, contextName);
	const UiContextInstanceID contextInstID = this->getContextByName(contextName);
	UiContext &context = this->contexts.get(contextInstID);
	context.mouseMotionListenerIDs.emplace_back(listenerID);
}

void UiManager::addApplicationExitListener(const ApplicationExitCallback &callback, const char *contextName, InputManager &inputManager)
{
	const InputListenerID listenerID = inputManager.addApplicationExitListener(callback, contextName);
	const UiContextInstanceID contextInstID = this->getContextByName(contextName);
	UiContext &context = this->contexts.get(contextInstID);
	context.applicationExitListenerIDs.emplace_back(listenerID);
}

void UiManager::addWindowResizedListener(const WindowResizedCallback &callback, const char *contextName, InputManager &inputManager)
{
	const InputListenerID listenerID = inputManager.addWindowResizedListener(callback, contextName);
	const UiContextInstanceID contextInstID = this->getContextByName(contextName);
	UiContext &context = this->contexts.get(contextInstID);
	context.windowResizedListenerIDs.emplace_back(listenerID);
}

void UiManager::addRenderTargetsResetListener(const RenderTargetsResetCallback &callback, const char *contextName, InputManager &inputManager)
{
	const InputListenerID listenerID = inputManager.addRenderTargetsResetListener(callback, contextName);
	const UiContextInstanceID contextInstID = this->getContextByName(contextName);
	UiContext &context = this->contexts.get(contextInstID);
	context.renderTargetsResetListenerIDs.emplace_back(listenerID);
}

void UiManager::addTextInputListener(const TextInputCallback &callback, const char *contextName, InputManager &inputManager)
{
	const InputListenerID listenerID = inputManager.addTextInputListener(callback, contextName);
	const UiContextInstanceID contextInstID = this->getContextByName(contextName);
	UiContext &context = this->contexts.get(contextInstID);
	context.textInputListenerIDs.emplace_back(listenerID);
}

void UiManager::clearInputActionListeners(const char *contextName, InputManager &inputManager)
{
	const UiContextInstanceID contextInstID = this->getContextByName(contextName);
	UiContext &context = this->contexts.get(contextInstID);

	for (const InputListenerID id : context.inputActionListenerIDs)
	{
		inputManager.removeListener(id);
	}

	context.inputActionListenerIDs.clear();
}

void UiManager::clearMouseScrollChangedListeners(const char *contextName, InputManager &inputManager)
{
	const UiContextInstanceID contextInstID = this->getContextByName(contextName);
	UiContext &context = this->contexts.get(contextInstID);

	for (const InputListenerID id : context.mouseScrollChangedListenerIDs)
	{
		inputManager.removeListener(id);
	}

	context.mouseScrollChangedListenerIDs.clear();
}

UiContextInstanceID UiManager::createContext(const UiContextInitInfo &initInfo)
{
	if (initInfo.name.empty())
	{
		DebugLogError("Can't create context with no name.");
		return -1;
	}

	if (initInfo.drawOrder < 0)
	{
		DebugLogErrorFormat("Can't create context with negative draw order %d.", initInfo.drawOrder);
		return -1;
	}

	const UiContextInstanceID contextInstID = this->contexts.alloc();
	if (contextInstID < 0)
	{
		DebugLogErrorFormat("Couldn't allocate context for %s.", initInfo.name.c_str());
		return -1;
	}

	UiContext &context = this->contexts.get(contextInstID);
	context.name = initInfo.name;
	context.drawOrder = initInfo.drawOrder;
	context.enabled = true;

	return contextInstID;
}

UiContextInstanceID UiManager::createContext(const UiContextDefinition &contextDef, InputManager &inputManager, TextureManager &textureManager, Renderer &renderer)
{
	UiContextInitInfo contextInitInfo;
	contextInitInfo.name = contextDef.name;
	contextInitInfo.drawOrder = contextDef.drawOrder;

	UiContextInstanceID contextInstID = this->createContext(contextInitInfo);
	if (contextInstID < 0)
	{
		return -1;
	}

	auto elementDefToInitInfo = [](const UiElementDefinition &def)
	{
		UiElementInitInfo initInfo;
		initInfo.name = def.name;
		initInfo.position = def.position;
		initInfo.sizeType = def.sizeType;
		initInfo.size = def.size;
		initInfo.pivotType = def.pivotType;
		initInfo.clipRect = def.clipRect;
		initInfo.drawOrder = def.drawOrder;
		initInfo.renderSpace = def.renderSpace;
		return initInfo;
	};

	auto imageSlicedDefToInitInfo = [](const UiImageSlicedDefinition &def)
	{
		UiImageSlicedInitInfo initInfo;
		initInfo.patternType = def.patternType;
		initInfo.contentElementName = def.contentElementName;
		initInfo.minimumWidth = def.minimumWidth;
		initInfo.minimumHeight = def.minimumHeight;
		initInfo.paddingWidth = def.paddingWidth;
		initInfo.paddingHeight = def.paddingHeight;
		return initInfo;
	};

	auto textBoxDefToInitInfo = [](const UiTextBoxDefinition &def)
	{
		UiTextBoxInitInfo initInfo;
		initInfo.worstCaseText = def.worstCaseText;
		initInfo.text = def.text;
		initInfo.fontName = def.fontName;
		initInfo.defaultColor = def.defaultColor;
		initInfo.alignment = def.alignment;
		initInfo.shadowInfo = def.shadowInfo;
		initInfo.lineSpacing = def.lineSpacing;
		initInfo.hasCursor = def.hasCursor;
		return initInfo;
	};

	auto listBoxDefToInitInfo = [](const UiListBoxDefinition &def)
	{
		UiListBoxInitInfo initInfo;
		initInfo.textureWidth = def.textureWidth;
		initInfo.textureHeight = def.textureHeight;
		initInfo.itemPixelSpacing = def.itemPixelSpacing;
		initInfo.fontName = def.fontName;
		initInfo.defaultTextColor = def.defaultTextColor;
		initInfo.isHighlightEnabled = def.isHighlightEnabled;
		initInfo.highlightedTextColor = def.highlightedTextColor;
		initInfo.mouseButtonFlags = def.buttonFlags;
		initInfo.scrollDeltaScale = def.scrollDeltaScale;
		return initInfo;
	};

	auto messageBoxDefToInitInfo = [](const UiMessageBoxDefinition &def)
	{
		UiMessageBoxInitInfo initInfo;
		initInfo.titleText = def.titleText;
		initInfo.titleFontName = def.titleFontName;
		initInfo.titleTextColor = def.titleTextColor;
		initInfo.titleMinWidth = def.titleMinWidth;
		initInfo.titleMinHeight = def.titleMinHeight;
		initInfo.titleLineSpacing = def.titleLineSpacing;

		DebugAssert(def.buttonCount <= UI_MESSAGE_BOX_MAX_BUTTONS);
		Span<const std::string> srcButtonTexts(std::begin(def.buttonTexts), def.buttonCount);
		Span<const UiMessageBoxDefinitionCallback> srcButtonCallbacks(std::begin(def.buttonCallbacks), def.buttonCount);
		std::copy(srcButtonTexts.begin(), srcButtonTexts.end(), std::begin(initInfo.buttonTexts));
		std::copy(srcButtonCallbacks.begin(), srcButtonCallbacks.end(), std::begin(initInfo.buttonCallbacks));
		initInfo.buttonCount = def.buttonCount;

		initInfo.buttonFontName = def.buttonFontName;
		initInfo.buttonTextColor = def.buttonTextColor;
		initInfo.buttonMinHeight = def.buttonMinHeight;
		initInfo.patternType = def.patternType;
		initInfo.paddingWidth = def.paddingWidth;
		initInfo.paddingHeight = def.paddingHeight;
		return initInfo;
	};

	auto buttonDefToInitInfo = [](const UiButtonDefinition &def)
	{
		UiButtonInitInfo initInfo;
		initInfo.mouseButtonFlags = def.buttonFlags;
		initInfo.callback = def.callback;
		initInfo.contentElementName = def.contentElementName;
		return initInfo;
	};

	for (const UiImageDefinition &imageDef : contextDef.imageDefs)
	{
		const UiElementInitInfo elementInitInfo = elementDefToInitInfo(imageDef.element);

		UiTextureID textureID = -1;
		switch (imageDef.type)
		{
		case UiImageDefinitionType::Empty:
			textureID = this->invalidTextureID;
			break;
		case UiImageDefinitionType::Asset:
			textureID = this->getOrAddTexture(imageDef.texture, imageDef.palette, textureManager, renderer);
			break;
		case UiImageDefinitionType::Generated:
			textureID = this->getOrAddTexture(imageDef.patternType, imageDef.generatedWidth, imageDef.generatedHeight, textureManager, renderer);
			break;
		default:
			DebugNotImplementedMsg(std::to_string(static_cast<int>(imageDef.type)));
			break;
		}

		this->createImage(elementInitInfo, textureID, contextInstID, renderer);
	}

	for (const UiImageSlicedDefinition &imageSlicedDef : contextDef.imageSlicedDefs)
	{
		const UiElementInitInfo elementInitInfo = elementDefToInitInfo(imageSlicedDef.element);
		const UiImageSlicedInitInfo imageSlicedInitInfo = imageSlicedDefToInitInfo(imageSlicedDef);
		this->createImageSliced(elementInitInfo, imageSlicedInitInfo, contextInstID, textureManager, renderer);
	}

	for (const UiTextBoxDefinition &textBoxDef : contextDef.textBoxDefs)
	{
		const UiElementInitInfo elementInitInfo = elementDefToInitInfo(textBoxDef.element);
		const UiTextBoxInitInfo textBoxInitInfo = textBoxDefToInitInfo(textBoxDef);
		this->createTextBox(elementInitInfo, textBoxInitInfo, contextInstID, renderer);
	}

	for (const UiListBoxDefinition &listBoxDef : contextDef.listBoxDefs)
	{
		const UiElementInitInfo elementInitInfo = elementDefToInitInfo(listBoxDef.element);
		const UiListBoxInitInfo listBoxInitInfo = listBoxDefToInitInfo(listBoxDef);
		this->createListBox(elementInitInfo, listBoxInitInfo, contextInstID, renderer);
	}

	for (const UiMessageBoxDefinition &messageBoxDef : contextDef.messageBoxDefs)
	{
		const UiElementInitInfo elementInitInfo = elementDefToInitInfo(messageBoxDef.element);
		const UiMessageBoxInitInfo messageBoxInitInfo = messageBoxDefToInitInfo(messageBoxDef);
		this->createMessageBox(elementInitInfo, messageBoxInitInfo, contextInstID, textureManager, renderer);
	}

	for (const UiButtonDefinition &buttonDef : contextDef.buttonDefs)
	{
		const UiElementInitInfo elementInitInfo = elementDefToInitInfo(buttonDef.element);
		const UiButtonInitInfo buttonInitInfo = buttonDefToInitInfo(buttonDef);
		this->createButton(elementInitInfo, buttonInitInfo, contextInstID);
	}

	for (const UiInputListenerDefinition &inputListenerDef : contextDef.inputListenerDefs)
	{
		const char *inputActionName = inputListenerDef.inputActionName.c_str();
		const InputActionCallback inputActionCallback = inputListenerDef.callback;
		this->addInputActionListener(inputActionName, inputActionCallback, contextInitInfo.name.c_str(), inputManager);
	}

	return contextInstID;
}

bool UiManager::isContextEnabled(const char *contextName) const
{
	const UiContextInstanceID contextInstID = this->getContextByName(contextName);
	if (contextInstID < 0)
	{
		return false;
	}

	const UiContext &context = this->contexts.get(contextInstID);
	return context.enabled;
}

const std::string &UiManager::getContextName(UiContextInstanceID contextInstID) const
{
	const UiContext &context = this->contexts.get(contextInstID);
	return context.name;
}

void UiManager::setContextEnabled(UiContextInstanceID contextInstID, bool enabled)
{
	UiContext &context = this->contexts.get(contextInstID);
	context.enabled = enabled;
}

UiContextInstanceID UiManager::getTopMostActiveContext() const
{
	UiContextInstanceID topMostContextInstID = -1;

	for (const UiContextInstanceID contextInstID : this->contexts.keys)
	{
		const UiContext &context = this->contexts.get(contextInstID);
		if (!context.enabled)
		{
			continue;
		}

		if (StringView::equals(context.name, UiLibrary::GlobalContextName))
		{
			// Global cannot block other contexts.
			continue;
		}

		if (topMostContextInstID < 0)
		{
			topMostContextInstID = contextInstID;
			continue;
		}

		const UiContext &topMostContext = this->contexts.get(topMostContextInstID);
		if (context.drawOrder > topMostContext.drawOrder)
		{
			topMostContextInstID = contextInstID;
		}
	}

	if (topMostContextInstID < 0)
	{
		topMostContextInstID = this->getContextByName(UiLibrary::GlobalContextName);
	}

	return topMostContextInstID;
}

bool UiManager::isContextTopMostActive(const char *contextName) const
{
	if (String::isNullOrEmpty(contextName))
	{
		return false;
	}

	const UiContextInstanceID contextInstID = this->getContextByName(contextName);
	const UiContext &context = this->contexts.get(contextInstID);
	if (!context.enabled)
	{
		return false;
	}

	// Global behaves as always top-most active but doesn't block the one below it.
	if (context.name == UiLibrary::GlobalContextName)
	{
		return true;
	}

	const UiContextInstanceID topMostContextInstID = this->getTopMostActiveContext();
	return contextInstID == topMostContextInstID;
}

void UiManager::disableTopMostContext()
{
	UiContextInstanceID topMostContextInstID = this->getTopMostActiveContext();
	if (topMostContextInstID < 0)
	{
		DebugLogError("No top-most context to disable.");
		return;
	}

	this->setContextEnabled(topMostContextInstID, false);
}

void UiManager::clearContextElements(UiContextInstanceID contextInstID, InputManager &inputManager, Renderer &renderer)
{
	UiContext &context = this->contexts.get(contextInstID);

	// Reverse iterate due to free functions modifying the ID lists.
	for (int i = static_cast<int>(context.imageElementInstIDs.size()) - 1; i >= 0; i--)
	{
		const UiElementInstanceID instID = context.imageElementInstIDs[i];
		this->freeImage(instID);
	}

	for (int i = static_cast<int>(context.imageSlicedElementInstIDs.size()) - 1; i >= 0; i--)
	{
		const UiElementInstanceID instID = context.imageSlicedElementInstIDs[i];
		this->freeImageSliced(instID, renderer);
	}

	for (int i = static_cast<int>(context.textBoxElementInstIDs.size()) - 1; i >= 0; i--)
	{
		const UiElementInstanceID instID = context.textBoxElementInstIDs[i];
		this->freeTextBox(instID, renderer);
	}

	for (int i = static_cast<int>(context.listBoxElementInstIDs.size()) - 1; i >= 0; i--)
	{
		const UiElementInstanceID instID = context.listBoxElementInstIDs[i];
		this->freeListBox(instID, renderer);
	}

	for (int i = static_cast<int>(context.messageBoxElementInstIDs.size()) - 1; i >= 0; i--)
	{
		const UiElementInstanceID instID = context.messageBoxElementInstIDs[i];
		this->freeMessageBox(instID, renderer);
	}

	for (int i = static_cast<int>(context.buttonElementInstIDs.size()) - 1; i >= 0; i--)
	{
		const UiElementInstanceID instID = context.buttonElementInstIDs[i];
		this->freeButton(instID);
	}

	for (const InputListenerID listenerID : context.inputActionListenerIDs)
	{
		inputManager.removeListener(listenerID);
	}

	context.inputActionListenerIDs.clear();

	for (const InputListenerID listenerID : context.mouseButtonChangedListenerIDs)
	{
		inputManager.removeListener(listenerID);
	}

	context.mouseButtonChangedListenerIDs.clear();

	for (const InputListenerID listenerID : context.mouseButtonHeldListenerIDs)
	{
		inputManager.removeListener(listenerID);
	}

	context.mouseButtonHeldListenerIDs.clear();

	for (const InputListenerID listenerID : context.mouseScrollChangedListenerIDs)
	{
		inputManager.removeListener(listenerID);
	}

	context.mouseScrollChangedListenerIDs.clear();

	for (const InputListenerID listenerID : context.mouseMotionListenerIDs)
	{
		inputManager.removeListener(listenerID);
	}

	context.mouseMotionListenerIDs.clear();

	for (const InputListenerID listenerID : context.applicationExitListenerIDs)
	{
		inputManager.removeListener(listenerID);
	}

	context.applicationExitListenerIDs.clear();

	for (const InputListenerID listenerID : context.windowResizedListenerIDs)
	{
		inputManager.removeListener(listenerID);
	}

	context.windowResizedListenerIDs.clear();

	for (const InputListenerID listenerID : context.renderTargetsResetListenerIDs)
	{
		inputManager.removeListener(listenerID);
	}

	context.renderTargetsResetListenerIDs.clear();

	for (const InputListenerID listenerID : context.textInputListenerIDs)
	{
		inputManager.removeListener(listenerID);
	}

	context.textInputListenerIDs.clear();
}

void UiManager::freeContext(UiContextInstanceID contextInstID, InputManager &inputManager, Renderer &renderer)
{
	this->clearContextElements(contextInstID, inputManager, renderer);
	this->contexts.free(contextInstID);
}

void UiManager::beginContext(const char *contextName, Game &game)
{
	if (this->isContextEnabled(contextName))
	{
		DebugLogErrorFormat("UI context \"%s\" already enabled.", contextName);
		return;
	}

	const std::string contextNameStr = contextName;
	const auto callbackIter = this->beginContextCallbacks.find(contextNameStr);
	if (callbackIter != this->beginContextCallbacks.end())
	{
		const UiContextBeginCallback &callback = callbackIter->second;
		callback(game);
	}
}

void UiManager::endContext(const char *contextName, Game &game)
{
	const bool isEnabled = this->isContextEnabled(contextName);
	if (!isEnabled)
	{
		DebugLogErrorFormat("Expected UI context \"%s\" to be enabled.", contextName);
		return;
	}

	const std::string contextNameStr = contextName;
	const auto callbackIter = this->endContextCallbacks.find(contextNameStr);
	if (callbackIter != this->endContextCallbacks.end())
	{
		const UiContextEndCallback &callback = callbackIter->second;
		callback();
	}

	// @todo clear loaded textures for this context
}

void UiManager::updateContexts(double dt)
{
	// Gather all visible contexts. Only the top-most context can update (plus global context).
	std::vector<UiContextInstanceID> activeContextInstIDs;
	for (const UiContextInstanceID contextInstID : this->contexts.keys)
	{
		const UiContext &context = this->contexts.get(contextInstID);
		if (context.enabled)
		{
			activeContextInstIDs.emplace_back(contextInstID);
		}
	}

	std::sort(activeContextInstIDs.begin(), activeContextInstIDs.end(),
		[this](const UiContextInstanceID a, const UiContextInstanceID b)
	{
		const UiContext &contextA = this->contexts.get(a);
		const UiContext &contextB = this->contexts.get(b);
		return contextA.drawOrder < contextB.drawOrder;
	});

	if (!activeContextInstIDs.empty())
	{
		// Update global context as it's always technically top-most, then update the one below it.
		const UiContextInstanceID globalContextInstID = activeContextInstIDs.back();
		DebugAssert(globalContextInstID == this->getContextByName(UiLibrary::GlobalContextName));

		UiContextInstanceID updatableContextInstIDs[] = { globalContextInstID, -1 };
		if (activeContextInstIDs.size() > 1)
		{
			updatableContextInstIDs[1] = activeContextInstIDs[activeContextInstIDs.size() - 2];
		}

		for (const UiContextInstanceID contextInstID : updatableContextInstIDs)
		{
			if (contextInstID < 0)
			{
				continue;
			}

			const UiContext &context = this->contexts.get(contextInstID);
			const auto updateIter = this->updateContextCallbacks.find(context.name);
			if (updateIter != this->updateContextCallbacks.end())
			{
				const UiContextUpdateCallback &updateCallback = updateIter->second;
				updateCallback(dt);
			}
		}
	}
}

void UiManager::updateComponents(double dt)
{
	for (UiTextBox &textBox : this->textBoxes.values)
	{
		if (textBox.hasCursor)
		{
			constexpr double cursorPeriodSeconds = UiTextBox::CURSOR_PERIOD_SECONDS;
			const double oldCursorSeconds = textBox.cursorCurrentSeconds;
			textBox.cursorCurrentSeconds += dt;
			const double newCursorSeconds = textBox.cursorCurrentSeconds;

			constexpr double cursorHalfPeriodSeconds = cursorPeriodSeconds / 2.0;
			const bool isCursorTurningOn = (oldCursorSeconds < cursorPeriodSeconds) && (newCursorSeconds >= cursorPeriodSeconds);
			const bool isCursorTurningOff = (oldCursorSeconds < cursorHalfPeriodSeconds) && (newCursorSeconds >= cursorHalfPeriodSeconds);
			textBox.dirty |= isCursorTurningOn || isCursorTurningOff;

			if (textBox.cursorCurrentSeconds >= cursorPeriodSeconds)
			{
				textBox.cursorCurrentSeconds = std::fmod(textBox.cursorCurrentSeconds, cursorPeriodSeconds);
			}
		}
	}
}

void UiManager::updateTexturesPreLayout(TextureManager &textureManager, Renderer &renderer)
{
	const FontLibrary &fontLibrary = FontLibrary::getInstance();

	for (UiTextBox &textBox : this->textBoxes.values)
	{
		if (!textBox.dirty)
		{
			continue;
		}

		const UiTextureID textBoxTextureID = textBox.textureID;
		LockedTexture lockedTexture = renderer.lockUiTexture(textBoxTextureID);
		if (!lockedTexture.isValid())
		{
			DebugLogError("Couldn't lock text box UI texture for updating.");
			return;
		}

		Span2D<uint32_t> texels = lockedTexture.getTexels32();
		texels.fill(0);

		const Buffer<std::string_view> textLines = TextRenderUtils::getTextLines(textBox.text);
		const FontDefinition &fontDef = fontLibrary.getDefinition(textBox.fontDefID);
		const Palette *tabColorPalette = (textBox.tabColorPaletteID >= 0) ? &textureManager.getPaletteHandle(textBox.tabColorPaletteID) : nullptr;
		const TextRenderShadowInfo *shadowInfoPtr = textBox.shadowInfo.has_value() ? &(*textBox.shadowInfo) : nullptr;
		const bool isCursorVisible = textBox.isCursorVisible();

		TextRenderUtils::drawTextLines(textLines, fontDef, 0, 0, textBox.defaultColor, tabColorPalette, textBox.alignment, textBox.lineSpacing, shadowInfoPtr, isCursorVisible, texels);

		renderer.unlockUiTexture(textBoxTextureID);
		textBox.dirty = false;
	}

	for (UiListBox &listBox : this->listBoxes.values)
	{
		if (!listBox.dirty)
		{
			continue;
		}

		const UiTextureID listBoxTextureID = listBox.textureID;
		LockedTexture lockedTexture = renderer.lockUiTexture(listBoxTextureID);
		if (!lockedTexture.isValid())
		{
			DebugLogError("Couldn't lock list box UI texture for updating.");
			return;
		}

		Span2D<uint32_t> texels = lockedTexture.getTexels32();
		texels.fill(0);

		const FontDefinition &fontDef = fontLibrary.getDefinition(listBox.fontDefID);
		const int itemHeight = fontDef.characterHeight;

		for (int i = 0; i < static_cast<int>(listBox.items.size()); i++)
		{
			const UiListBoxItem &item = listBox.items[i];
			const int listBoxColumnCount = static_cast<int>(listBox.columnPixelXOffsets.size());

			for (int columnIndex = 0; columnIndex < listBoxColumnCount; columnIndex++)
			{
				const std::string &itemColumnText = item.textColumns[columnIndex];
				const int itemColumnX = listBox.columnPixelXOffsets[columnIndex];
				const double itemCurrentLocalY = listBox.getItemCurrentLocalY(i);
				const Rect itemLocalRect(
					itemColumnX,
					static_cast<int>(itemCurrentLocalY),
					listBox.textureWidth - itemColumnX,
					itemHeight);

				Color itemColor = item.overrideColor.value_or(listBox.defaultTextColor);
				if ((i == listBox.highlightedItemIndex) && listBox.highlightedTextColor.has_value())
				{
					itemColor = *listBox.highlightedTextColor;
				}

				const Palette *tabColorPalette = nullptr; // No tab colors supported in list box text.
				constexpr TextRenderShadowInfo *shadowInfo = nullptr;
				TextRenderUtils::drawTextLine(itemColumnText, fontDef, itemLocalRect.getLeft(), itemLocalRect.getTop(), itemColor, tabColorPalette, shadowInfo, texels);
			}
		}

		renderer.unlockUiTexture(listBoxTextureID);
		listBox.dirty = false;
	}

	for (UiMessageBox &messageBox : this->messageBoxes.values)
	{
		if (!messageBox.dirty)
		{
			continue;
		}

		const Int2 textureDims = messageBox.getTotalTextureSize();
		if (messageBox.textureID >= 0)
		{
			if (messageBox.textureID != this->invalidTextureID)
			{
				renderer.freeUiTexture(messageBox.textureID);
			}

			messageBox.textureID = renderer.createUiTexture(textureDims.x, textureDims.y);
		}

		const UiTextureID messageBoxTextureID = messageBox.textureID;
		LockedTexture lockedTexture = renderer.lockUiTexture(messageBoxTextureID);
		if (!lockedTexture.isValid())
		{
			DebugLogError("Couldn't lock message box UI texture for updating.");
			return;
		}

		Span2D<uint32_t> texels = lockedTexture.getTexels32();
		texels.fill(0);

		const Int2 titleTextureSize = messageBox.getTitleTextureSize();
		Span2D<uint32_t> titleTexelsSubSpan(texels.begin(), texels.getWidth(), texels.getHeight(), 0, 0, textureDims.x, titleTextureSize.y);
		TextureUtils::populateGeneratedTexture(messageBox.patternType, titleTexelsSubSpan, textureManager, renderer);

		for (int i = 0; i < messageBox.buttonCount; i++)
		{
			const Rect buttonRect = messageBox.getButtonTextureRect(i);
			Span2D<uint32_t> buttonTexelsSubSpan(texels.begin(), texels.getWidth(), texels.getHeight(), 0, buttonRect.y, textureDims.x, buttonRect.height);
			TextureUtils::populateGeneratedTexture(messageBox.patternType, buttonTexelsSubSpan, textureManager, renderer);
		}

		const Palette &palette = textureManager.getPaletteHandle(messageBox.paletteID);
		const TextAlignment textAlignment = TextAlignment::MiddleCenter;

		const FontDefinition &titleFontDef = fontLibrary.getDefinition(messageBox.titleFontDefID);
		const Buffer<std::string_view> titleTextLines = TextRenderUtils::getTextLines(messageBox.titleText);
		TextRenderUtils::drawTextLines(titleTextLines, titleFontDef, 0, 0, messageBox.titleTextColor, &palette, textAlignment, messageBox.titleLineSpacing, nullptr, false, titleTexelsSubSpan);

		const FontDefinition &buttonFontDef = fontLibrary.getDefinition(messageBox.buttonFontDefID);
		for (int i = 0; i < messageBox.buttonCount; i++)
		{
			const Rect buttonRect = messageBox.getButtonTextureRect(i);
			Span2D<uint32_t> buttonTexelsSubSpan(texels.begin(), texels.getWidth(), texels.getHeight(), 0, buttonRect.y, textureDims.x, buttonRect.height);
			const Buffer<std::string_view> buttonTextLines = TextRenderUtils::getTextLines(messageBox.buttonTexts[i]);
			TextRenderUtils::drawTextLines(buttonTextLines, buttonFontDef, 0, 0, messageBox.buttonTextColor, &palette, textAlignment, messageBox.titleLineSpacing, nullptr, false, buttonTexelsSubSpan);
		}

		renderer.unlockUiTexture(messageBoxTextureID);
		messageBox.dirty = false;
	}
}

void UiManager::updateLayoutFromContent(const Renderer &renderer)
{
	// Update element sizes with no dependency.
	for (UiElement &element : this->elements.values)
	{
		UiTransform &transform = this->transforms.get(element.transformInstID);
		if (transform.sizeType == UiTransformSizeType::Content)
		{
			switch (element.type)
			{
			case UiElementType::Image:
			{
				const UiImage &image = this->images.get(element.imageInstID);
				transform.size = GetImageContentSize(image, renderer);
				break;
			}
			case UiElementType::TextBox:
			{
				const UiTextBox &textBox = this->textBoxes.get(element.textBoxInstID);
				transform.size = GetTextBoxContentSize(textBox);
				break;
			}
			case UiElementType::ListBox:
			{
				const UiListBox &listBox = this->listBoxes.get(element.listBoxInstID);
				transform.size = GetListBoxContentSize(listBox);
				break;
			}
			case UiElementType::MessageBox:
			{
				const UiMessageBox &messageBox = this->messageBoxes.get(element.messageBoxInstID);
				transform.size = GetMessageBoxContentSize(messageBox, renderer);
				break;
			}
			case UiElementType::ImageSliced:
			case UiElementType::Button:
				break;
			default:
				DebugNotImplementedMsg(std::to_string(static_cast<int>(element.type)));
				break;
			}
		}
	}

	auto getTransformByName = [this](const std::string &elementName) -> const UiTransform&
	{
		const UiElementInstanceID elementInstID = this->getElementByName(elementName.c_str());
		const UiElement &element = this->elements.get(elementInstID);
		return this->transforms.get(element.transformInstID);
	};

	// Update element sizes with dependency (after independent ones).
	for (UiElement &element : this->elements.values)
	{
		UiTransform &transform = this->transforms.get(element.transformInstID);
		if (transform.sizeType == UiTransformSizeType::Content)
		{
			switch (element.type)
			{
			case UiElementType::Image:
			case UiElementType::TextBox:
			case UiElementType::ListBox:
			case UiElementType::MessageBox:
				break;
			case UiElementType::ImageSliced:
			{
				UiImageSliced &imageSliced = this->imageSliceds.get(element.imageSlicedInstID);
				const UiTransform &contentTransform = getTransformByName(imageSliced.contentElementName);
				const Int2 newTransformSize(
					std::max(contentTransform.size.x + (imageSliced.paddingWidth * 2), imageSliced.minimumWidth),
					std::max(contentTransform.size.y + (imageSliced.paddingHeight * 2), imageSliced.minimumHeight));
				imageSliced.dirty |= transform.size != newTransformSize;
				transform.size = newTransformSize;
				break;
			}
			case UiElementType::Button:
			{
				const UiButton &button = this->buttons.get(element.buttonInstID);
				const UiTransform &contentTransform = getTransformByName(button.contentElementName);
				transform.size = contentTransform.size;
				break;
			}
			default:
				DebugNotImplementedMsg(std::to_string(static_cast<int>(element.type)));
				break;
			}
		}
	}
}

void UiManager::updateTexturesPostLayout(TextureManager &textureManager, Renderer &renderer)
{
	const FontLibrary &fontLibrary = FontLibrary::getInstance();

	for (const UiElement &element : this->elements.values)
	{
		if (element.type != UiElementType::ImageSliced)
		{
			continue;
		}

		UiImageSliced &imageSliced = this->imageSliceds.get(element.imageSlicedInstID);
		if (!imageSliced.dirty)
		{
			continue;
		}

		if (imageSliced.textureID >= 0)
		{
			if (imageSliced.textureID != this->invalidTextureID)
			{
				renderer.freeUiTexture(imageSliced.textureID);
			}

			const UiTransform &transform = this->transforms.get(element.transformInstID);
			const Int2 textureDims = transform.size; // Includes padding.
			imageSliced.textureID = renderer.createUiTexture(textureDims.x, textureDims.y);
		}

		LockedTexture lockedTexture = renderer.lockUiTexture(imageSliced.textureID);
		if (!lockedTexture.isValid())
		{
			DebugLogError("Couldn't lock image sliced UI texture for updating.");
			return;
		}

		Span2D<uint32_t> dstTexels = lockedTexture.getTexels32();
		TextureUtils::populateGeneratedTexture(imageSliced.patternType, dstTexels, textureManager, renderer);
		renderer.unlockUiTexture(imageSliced.textureID);

		imageSliced.dirty = false;
	}
}

void UiManager::updateDrawList(const Window &window)
{
	this->renderElementsCache.clear();

	std::vector<const UiElement*> elementsToDraw;
	for (const UiElement &element : this->elements.values)
	{
		if (!element.active)
		{
			continue;
		}

		if (element.drawOrder < 0)
		{
			continue;
		}

		if (!this->isContextEnabled(element.contextName))
		{
			continue;
		}

		elementsToDraw.emplace_back(&element);
	}

	std::sort(elementsToDraw.begin(), elementsToDraw.end(),
		[this](const UiElement *a, const UiElement *b)
	{
		const UiContextInstanceID aContextInstID = this->getContextByName(a->contextName);
		const UiContextInstanceID bContextInstID = this->getContextByName(b->contextName);
		const UiContext &aContext = this->contexts.get(aContextInstID);
		const UiContext &bContext = this->contexts.get(bContextInstID);
		if (aContext.drawOrder != bContext.drawOrder)
		{
			return aContext.drawOrder < bContext.drawOrder;
		}

		return a->drawOrder < b->drawOrder;
	});

	const Int2 windowDims = window.getPixelDimensions();
	const Rect letterboxRect = window.getLetterboxRect();

	for (const UiElement *element : elementsToDraw)
	{
		const UiTransform &transform = this->transforms.get(element->transformInstID);
		const Int2 position = transform.position;
		const Int2 size = transform.size;
		const Rect clipRect = element->clipRect;
		const UiRenderSpace renderSpace = element->renderSpace;

		UiTextureID textureID = -1;
		switch (element->type)
		{
		case UiElementType::Image:
		{
			const UiImage &image = this->images.get(element->imageInstID);
			textureID = image.textureID;
			break;
		}
		case UiElementType::ImageSliced:
		{
			const UiImageSliced &imageSliced = this->imageSliceds.get(element->imageSlicedInstID);
			textureID = imageSliced.textureID;
			break;
		}
		case UiElementType::TextBox:
		{
			const UiTextBox &textBox = this->textBoxes.get(element->textBoxInstID);
			textureID = textBox.textureID;
			break;
		}
		case UiElementType::ListBox:
		{
			const UiListBox &listBox = this->listBoxes.get(element->listBoxInstID);
			textureID = listBox.textureID;
			break;
		}
		case UiElementType::MessageBox:
		{
			const UiMessageBox &messageBox = this->messageBoxes.get(element->messageBoxInstID);
			textureID = messageBox.textureID;
			break;
		}
		case UiElementType::Button:
			break;
		default:
			DebugNotImplementedMsg(std::to_string(static_cast<int>(element->type)));
			break;
		}

		if (textureID < 0)
		{
			continue;
		}

		RenderElement2D renderElement;
		renderElement.id = textureID;
		renderElement.rect = GuiUtils::makeWindowSpaceRect(position.x, position.y, size.x, size.y, transform.pivotType, renderSpace, windowDims.x, windowDims.y, letterboxRect);
		renderElement.clipRect = GuiUtils::makeWindowSpaceRect(clipRect.x, clipRect.y, clipRect.width, clipRect.height, UiPivotType::TopLeft, renderSpace, windowDims.x, windowDims.y, letterboxRect);
		this->renderElementsCache.emplace_back(std::move(renderElement));
	}
}

void UiManager::populateCommandList(UiDrawCommandList &commandList)
{
	commandList.addElements(this->renderElementsCache);
}
