#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "../Assets/TextureUtils.h"
#include "../Math/Rect.h"
#include "../Math/Vector2.h"
#include "../Rendering/ArenaRenderUtils.h"
#include "../UI/ArenaFontName.h"
#include "../UI/TextAlignment.h"
#include "../UI/UiListBox.h"
#include "../Utilities/Color.h"
#include "../WorldMap/ProvinceLibrary.h"

class BinaryAssetLibrary;
class Game;
class LocationDefinition;
class ProvinceDefinition;

struct TextureAsset;

// Shared between world map and province map for remembering the selected destination.
struct ProvinceMapUiTravelData
{
	int locationID;
	ProvinceDefinitionID provinceDefID;
	int travelDays;

	ProvinceMapUiTravelData(int locationID, ProvinceDefinitionID provinceDefID, int travelDays);
};

namespace ProvinceMapUiModel
{
	const std::string SearchButtonTooltip = "Search";
	const std::string TravelButtonTooltip = "Travel";
	const std::string BackToWorldMapButtonTooltip = "Back to World Map";

	std::string makeTravelText(Game &game, ProvinceDefinitionID srcProvinceDefID, const LocationDefinition &srcLocationDef,
		ProvinceDefinitionID dstProvinceDefID, int dstLocationIndex);
	std::string makeAlreadyAtLocationText(Game &game, const std::string &locationName);

	std::string getLocationName(Game &game, ProvinceDefinitionID provinceDefID, int locationID);
}

namespace ProvinceSearchUiModel
{
	enum class Mode { TextEntry, List };

	constexpr int MaxNameLength = 20;

	bool isCharAllowed(char c);

	std::string getTitleText(Game &game);

	// Returns a list of all visible location indices in the given province that have a match with
	// the given location name. Technically, this should only return up to one index, but returning
	// a list allows functionality for approximate matches. The exact location index points into
	// the vector if there is an exact match, or null otherwise.
	std::vector<int> getMatchingLocations(Game &game, const std::string &locationName, ProvinceDefinitionID provinceDefID, const int **exactLocationIndex);
}

enum class ProvinceMapUiHighlightType
{
	None,
	PlayerLocation,
	TravelDestination
};

namespace ProvinceMapUiView
{
	constexpr Rect SearchButtonRect(34, ArenaRenderUtils::SCREEN_HEIGHT - 32, 18, 27);
	constexpr Rect TravelButtonRect(53, ArenaRenderUtils::SCREEN_HEIGHT - 32, 18, 27);
	constexpr Rect BackToWorldMapRect(72, ArenaRenderUtils::SCREEN_HEIGHT - 32, 18, 27);

	Int2 getLocationCenterPoint(Game &game, ProvinceDefinitionID provinceDefID, int locationID);
	const std::string LocationFontName = ArenaFontName::Arena;
	const Color LocationTextColor(158, 0, 0);
	constexpr TextAlignment LocationTextAlignment = TextAlignment::MiddleCenter;
	const Color LocationTextShadowColor(48, 48, 48);
	constexpr int LocationTextShadowOffsetX = 1;
	constexpr int LocationTextShadowOffsetY = 0;
	Int2 getLocationTextClampedCenter(const Rect &unclampedRect);

	const Int2 DiseaseWarningPopUpCenterPoint(ArenaRenderUtils::SCREEN_CENTER.x, 80);

	constexpr UiTexturePatternType TextPopUpTexturePatternType = UiTexturePatternType::Parchment;

	constexpr double BlinkPeriodSeconds = 1.0 / 5.0; // Duration of entire blink period in seconds.
	constexpr double BlinkPeriodPercentOn = 0.75; // Percentage of each period spent "on".

	// .CIF palette indices for staff dungeon outlines.
	constexpr uint8_t BackgroundPaletteIndex = 220;
	constexpr uint8_t YellowPaletteIndex = 194;
	constexpr uint8_t RedPaletteIndex = 223;

	constexpr int CityStateIconHighlightIndex = 0;
	constexpr int TownIconHighlightIndex = 1;
	constexpr int VillageIconHighlightIndex = 2;
	constexpr int DungeonIconHighlightIndex = 3;

	bool provinceHasStaffDungeonIcon(ProvinceDefinitionID provinceDefID);

	TextureAsset getBackgroundTextureAsset(ProvinceDefinitionID provinceDefID, const BinaryAssetLibrary &binaryAssetLibrary);
	TextureAsset getBackgroundPaletteTextureAsset(ProvinceDefinitionID provinceDefID, const BinaryAssetLibrary &binaryAssetLibrary);

	TextureAsset getCityStateIconTextureAsset(ProvinceMapUiHighlightType highlightType);
	TextureAsset getTownIconTextureAsset(ProvinceMapUiHighlightType highlightType);
	TextureAsset getVillageIconTextureAsset(ProvinceMapUiHighlightType highlightType);
	TextureAsset getDungeonIconTextureAsset(ProvinceMapUiHighlightType highlightType);
	TextureAsset getStaffDungeonIconTextureAsset(ProvinceDefinitionID provinceDefID);

	UiTextureID allocBackgroundTexture(ProvinceDefinitionID provinceDefID, const BinaryAssetLibrary &binaryAssetLibrary,
		TextureManager &textureManager, Renderer &renderer);
	UiTextureID allocCityStateIconTexture(ProvinceMapUiHighlightType highlightType, const TextureAsset &paletteTextureAsset,
		TextureManager &textureManager, Renderer &renderer);
	UiTextureID allocTownIconTexture(ProvinceMapUiHighlightType highlightType, const TextureAsset &paletteTextureAsset,
		TextureManager &textureManager, Renderer &renderer);
	UiTextureID allocVillageIconTexture(ProvinceMapUiHighlightType highlightType, const TextureAsset &paletteTextureAsset,
		TextureManager &textureManager, Renderer &renderer);
	UiTextureID allocDungeonIconTexture(ProvinceMapUiHighlightType highlightType, const TextureAsset &paletteTextureAsset,
		TextureManager &textureManager, Renderer &renderer);
	UiTextureID allocStaffDungeonIconTexture(ProvinceDefinitionID provinceDefID, ProvinceMapUiHighlightType highlightType, const TextureAsset &paletteTextureAsset,
		TextureManager &textureManager, Renderer &renderer);
}

namespace ProvinceSearchUiView
{
	TextureAsset getListPaletteTextureAsset(const BinaryAssetLibrary &binaryAssetLibrary, ProvinceDefinitionID provinceDefID);
}
