#include <algorithm>

#include "UiImage.h"
#include "../Rendering/Renderer.h"

UiImage::UiImage()
{
	this->textureID = -1;
}

void UiImage::init(UiTextureID textureID)
{
	this->textureID = textureID;
}

UiImageSlicedInitInfo::UiImageSlicedInitInfo()
{
	this->patternType = static_cast<UiTexturePatternType>(-1);
	this->minimumWidth = 0;
	this->minimumHeight = 0;
	this->paddingWidth = 0;
	this->paddingHeight = 0;
}

UiImageSliced::UiImageSliced()
{
	this->textureID = -1;
	this->patternType = static_cast<UiTexturePatternType>(-1);
	this->minimumWidth = 0;
	this->minimumHeight = 0;
	this->paddingWidth = 0;
	this->paddingHeight = 0;
	this->dirty = false;
}

void UiImageSliced::init(UiTextureID textureID, UiTexturePatternType patternType, const std::string &contentElementName,
	int minimumWidth, int minimumHeight, int paddingWidth, int paddingHeight)
{
	this->textureID = textureID;
	this->patternType = patternType;
	this->contentElementName = contentElementName;
	this->minimumWidth = minimumWidth;
	this->minimumHeight = minimumHeight;
	this->paddingWidth = paddingWidth;
	this->paddingHeight = paddingHeight;
	this->dirty = true;
}

void UiImageSliced::free(Renderer &renderer)
{
	if (this->textureID >= 0)
	{
		renderer.freeUiTexture(this->textureID);
		this->textureID = -1;
	}
}
