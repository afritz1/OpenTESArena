#include <algorithm>

#include "ArenaAnimUtils.h"
#include "CitizenUtils.h"
#include "EntityChunkManager.h"
#include "EntityDefinitionLibrary.h"
#include "../Assets/ArenaPaletteName.h"
#include "../Assets/BinaryAssetLibrary.h"
#include "../Assets/TextureManager.h"
#include "../Math/Random.h"
#include "../Rendering/Renderer.h"
#include "../Voxels/VoxelChunk.h"
#include "../World/CardinalDirection.h"
#include "../World/CardinalDirectionName.h"
#include "../World/MapType.h"
#include "../WorldMap/ProvinceDefinition.h"

#include "components/utilities/Buffer.h"

namespace
{
	// Allowed directions for citizens to walk.
	constexpr std::pair<CardinalDirectionName, Double3> CitizenDirections[] =
	{
		{ CardinalDirectionName::North, CardinalDirection::North3D },
		{ CardinalDirectionName::East, CardinalDirection::East3D },
		{ CardinalDirectionName::South, CardinalDirection::South3D },
		{ CardinalDirectionName::West, CardinalDirection::West3D }
	};
}

CitizenGenInfo::CitizenGenInfo()
{
	this->maleEntityDefID = -1;
	this->femaleEntityDefID = -1;
	this->maleEntityDef = nullptr;
	this->femaleEntityDef = nullptr;
	this->isNight = false;
	this->provinceDefID = -1;
}

void CitizenGenInfo::init(EntityDefID maleEntityDefID, EntityDefID femaleEntityDefID, bool isNight, ProvinceDefinitionID provinceDefID)
{
	this->maleEntityDefID = maleEntityDefID;
	this->femaleEntityDefID = femaleEntityDefID;
	
	const EntityDefinitionLibrary &entityDefLibrary = EntityDefinitionLibrary::getInstance();
	this->maleEntityDef = &entityDefLibrary.getDefinition(maleEntityDefID);
	this->femaleEntityDef = &entityDefLibrary.getDefinition(femaleEntityDefID);

	this->isNight = isNight;
	this->provinceDefID = provinceDefID;
}

bool CitizenGenInfo::isValid() const
{
	return (this->maleEntityDefID >= 0) && (this->femaleEntityDefID >= 0);
}

bool CitizenGenInfo::isSpawningAllowed() const
{
	return this->isValid() && !this->isNight;
}

int CitizenUtils::getMaxCitizenCountForScene(int chunkCount)
{
	DebugAssert(chunkCount >= 0);
	const int baseMaxCitizensPerScene = CitizenUtils::MAX_CITIZENS_PER_CHUNK * chunkCount;
	return (5 * baseMaxCitizensPerScene) / 4;
}

CitizenGenInfo CitizenUtils::makeCitizenGenInfo(MapType mapType, bool isNight, ProvinceDefinitionID provinceDefID, const LocationDefinition &locationDef)
{
	CitizenGenInfo citizenGenInfo;

	const bool canMapTypeSpawnCitizens = (mapType == MapType::City) || (mapType == MapType::Wilderness);
	if (canMapTypeSpawnCitizens)
	{
		const LocationDefinitionType locationDefType = locationDef.type;
		if (locationDefType == LocationDefinitionType::City)
		{
			const LocationCityDefinition &cityDef = locationDef.city;
			const ArenaClimateType climateType = cityDef.climateType;

			// Citizen entity definitions are level-independent and stored in a library beforehand.
			static_assert(EntityDefinitionLibrary::supportsDefType(EntityDefinitionType::Citizen));
			const EntityDefinitionLibrary &entityDefLibrary = EntityDefinitionLibrary::getInstance();

			EntityDefinitionKey maleEntityDefKey, femaleEntityDefKey;
			maleEntityDefKey.initCitizen(true, climateType);
			femaleEntityDefKey.initCitizen(false, climateType);

			EntityDefID maleEntityDefID = -1;
			EntityDefID femaleEntityDefID = -1;
			if (!entityDefLibrary.tryGetDefinitionID(maleEntityDefKey, &maleEntityDefID) ||
				!entityDefLibrary.tryGetDefinitionID(femaleEntityDefKey, &femaleEntityDefID))
			{
				DebugLogError("Couldn't get citizen entity def ID from library.");
			}

			citizenGenInfo.init(maleEntityDefID, femaleEntityDefID, isNight, provinceDefID);
		}
	}
	
	return citizenGenInfo;
}

CardinalDirectionName CitizenUtils::getCitizenDirectionNameByIndex(int index)
{
	DebugAssertIndex(CitizenDirections, index);
	return CitizenDirections[index].first;
}

Double3 CitizenUtils::getCitizenDirectionByIndex(int index)
{
	DebugAssertIndex(CitizenDirections, index);
	return CitizenDirections[index].second;
}

int CitizenUtils::getRandomCitizenDirectionIndex(Random &random)
{
	return random.next(static_cast<int>(std::size(CitizenDirections)));
}

int CitizenUtils::getCitizenCountInChunk(ChunkInt2 chunkPos, const EntityChunkManager &entityChunkManager)
{
	int count = 0;
	for (const EntityInstanceID entityInstID : entityChunkManager.citizenEntityInstIDs)
	{
		const EntityInstance &entityInst = entityChunkManager.entities.get(entityInstID);
		const WorldDouble3 &entityPosition = entityChunkManager.positions.get(entityInst.positionID);
		const ChunkInt2 entityChunkPos = VoxelUtils::worldPointToChunk(entityPosition);
		if (entityChunkPos == chunkPos)
		{
			count++;
		}
	}

	return count;
}
