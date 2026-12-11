#pragma once

#include "../Assets/TextureUtils.h"
#include "../Rendering/RenderTextureUtils.h"

struct UiImage
{
	UiTextureID textureID; // Owned by UI manager.

	UiImage();

	void init(UiTextureID textureID);
};

struct UiImageSlicedInitInfo
{
	UiTexturePatternType patternType;
	std::string contentElementName;
	int minimumWidth;
	int minimumHeight;
	int paddingWidth; // Extra pixels added to left and right sides.
	int paddingHeight; // Extra pixels added to top and bottom sides.

	UiImageSlicedInitInfo();
};

struct UiImageSliced
{
	static constexpr int TEXTURE_COUNT = 9;

	UiTextureID textureID; // Owned by this image, must be freed.
	UiTexturePatternType patternType; // Re-populates texture when dirty.
	std::string contentElementName;
	int minimumWidth;
	int minimumHeight;
	int paddingWidth;
	int paddingHeight;
	bool dirty;

	UiImageSliced();

	void init(UiTextureID textureID, UiTexturePatternType patternType, const std::string &contentElementName,
		int minimumWidth, int minimumHeight, int paddingWidth, int paddingHeight);

	void free(Renderer &renderer);
};
