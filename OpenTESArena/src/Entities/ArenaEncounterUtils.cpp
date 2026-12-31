#include <algorithm>

#include "ArenaEncounterUtils.h"
#include "ArenaEntityUtils.h"
#include "../Assets/ExeData.h"
#include "../Math/ArenaMathUtils.h"
#include "../Math/Random.h"
#include "../Voxels/ArenaVoxelUtils.h"

ArenaEntitySpawnPoint::ArenaEntitySpawnPoint()
{
	this->x = 0;
	this->z = 0;
	this->tileIndex = 0;
}

ArenaEntitySpawnPoint::ArenaEntitySpawnPoint(int x, int z, uint16_t tileIndex)
{
	this->x = x;
	this->z = z;
	this->tileIndex = tileIndex;
}

ArenaEnemyEncounter::ArenaEnemyEncounter()
{
	this->count = 0;
	this->id = 0;
	this->level = 0;
}

bool ArenaEncounterUtils::isAllowedOnMinuteChanged(ArenaEnvironmentType environmentType, bool areCitizensPresent,
	bool isPlayerCamping, bool isPlayerOnRaisedPlatform)
{
	if (isPlayerOnRaisedPlatform)
	{
		return false;
	}

	if (environmentType == ArenaEnvironmentType::City)
	{
		return !areCitizensPresent; // During night
	}

	if (environmentType != ArenaEnvironmentType::Wilderness)
	{
		return (!isPlayerCamping || environmentType == ArenaEnvironmentType::BuildingInterior);
	}

	return false;
}

bool ArenaEncounterUtils::isAllowedOnHourChanged(ArenaEnvironmentType environmentType, bool isPlayerCamping, bool isPlayerOnRaisedPlatform)
{
	if (isPlayerOnRaisedPlatform)
	{
		return false;
	}

	if (environmentType == ArenaEnvironmentType::Wilderness)
	{
		return true;
	}

	if (isPlayerCamping)
	{
		return true;
	}

	return false;
}

void ArenaEncounterUtils::getParameters(ArenaEnvironmentType currentEnvironmentType, ArenaBuildingType currentBuildingType,
	bool playerTrespassing, bool playerResting, int terrainType, int hour, int dayOfYear, const ExeData &exeData,
	int *outEncounterChance, int *outEncounterTableIndex)
{
	constexpr ArenaEnvironmentType cityEnvironmentType = ArenaEnvironmentType::City;
	constexpr ArenaEnvironmentType wildernessEnvironmentType = ArenaEnvironmentType::Wilderness;
	constexpr ArenaEnvironmentType buildingEnvironmentType = ArenaEnvironmentType::BuildingInterior;

	constexpr ArenaBuildingType magesGuildBuildingType = ArenaBuildingType::MagesGuild;
	constexpr ArenaBuildingType cryptBuildingType = ArenaBuildingType::Crypt;

	Span<const uint8_t> enemyEncounterChances = exeData.entities.enemyEncounterChances;

	int encounterChance = 0;
	int encounterTableIndex = 7;
	int encounterChancesIndex;
	const bool isNightTime = (hour <= 5) || (hour >= 18);
	bool allowNightEncounters = isNightTime;

	if (currentEnvironmentType == buildingEnvironmentType)
	{
		if (currentBuildingType < cryptBuildingType)
		{
			if (playerTrespassing)
			{
				if (currentBuildingType != magesGuildBuildingType)
				{
					encounterTableIndex = 6;
				}

				allowNightEncounters = false;
				encounterChance = 20;
			}
		}
		else if (currentBuildingType == cryptBuildingType)
		{
			if (playerResting)
			{
				encounterChancesIndex = 7;
				encounterChance = enemyEncounterChances[encounterChancesIndex];
				allowNightEncounters = false;
			}
		}
		else // Tower
		{
			encounterChancesIndex = 3;
			if (!playerResting)
			{
				encounterChance = enemyEncounterChances[encounterChancesIndex];
			}
			else
			{
				encounterChancesIndex += 5;
				encounterChance = enemyEncounterChances[encounterChancesIndex];
			}

			allowNightEncounters = false;
		}
	}
	else if (currentEnvironmentType == cityEnvironmentType || currentEnvironmentType == wildernessEnvironmentType)
	{
		if (currentEnvironmentType == wildernessEnvironmentType)
		{
			encounterTableIndex = terrainType;
		}
		else
		{
			encounterTableIndex = 6;
		}

		encounterChancesIndex = static_cast<int>(currentEnvironmentType);
		if (allowNightEncounters)
		{
			encounterChancesIndex += 5;
		}

		encounterChance = enemyEncounterChances[encounterChancesIndex];

		if (currentEnvironmentType == cityEnvironmentType)
		{
			// City environment adds 5 to the chances index at night but then turns off this bool.
			// If it didn't, encounterTableIndex would become 13 below and no encounter would happen.
			allowNightEncounters = false;
		}
	}
	else // Main quest dungeon or random dungeon
	{
		encounterChancesIndex = static_cast<int>(currentEnvironmentType);
		if (playerResting)
		{
			encounterChancesIndex += 5;
		}

		encounterChance = enemyEncounterChances[encounterChancesIndex];
		allowNightEncounters = false;
	}

	if (allowNightEncounters)
	{
		encounterTableIndex += 7;
	}

	if (encounterTableIndex >= 13)
	{
		encounterChance = 0;
	}

	// Override encounterChance for night time for specific holidays.
	// One day later than the dates in holidayDates are used.
	constexpr int dayAfterTalesAndTallow = 243;
	constexpr int dayAfterWitchesFestival = 283;

	if (encounterChance != 0 && isNightTime && (dayOfYear == dayAfterTalesAndTallow || dayOfYear == dayAfterWitchesFestival))
	{
		encounterChance = 25;
	}

	*outEncounterChance = encounterChance;
	*outEncounterTableIndex = encounterTableIndex;
}

int ArenaEncounterUtils::rollWeightedEncounterLevel(int encounterLevel, ArenaRandom &random)
{
	int rolledValue = ArenaMathUtils::rollBoundedDice(encounterLevel * 2, random);
	if (rolledValue > encounterLevel)
	{
		rolledValue = (encounterLevel * 2) - rolledValue;
	}

	return rolledValue;
}

ArenaEnemyEncounter ArenaEncounterUtils::rollEnemy(int encounterTableIndex, int encounterLevel, int playerLevel, bool mainQuestEncounter,
	ArenaRandom &random, const ExeData &exeData)
{
	constexpr int maxEncounterScalingLevel = 20;
	encounterLevel = std::min(encounterLevel + 1, maxEncounterScalingLevel);
	encounterLevel = encounterLevel + random.next(4);

	while (true)
	{
		const int r = ArenaEncounterUtils::rollWeightedEncounterLevel(encounterLevel, random);
		if (r >= (encounterLevel / 2))
		{
			encounterLevel = std::max(r, 1);
			break;
		}

		encounterLevel = (encounterLevel >> 1) * 2;
	}

	if (playerLevel == 0 && encounterLevel >= 2)
	{
		encounterLevel = random.next(3);
	}

	if (mainQuestEncounter && encounterLevel < playerLevel)
	{
		encounterLevel = playerLevel - random.next(3);
	}

	DebugAssertIndex(exeData.entities.enemyEncounterTableIndices, encounterTableIndex);
	const Span<const uint8_t> chosenEncounterTableIndices = exeData.entities.enemyEncounterTableIndices[encounterTableIndex];
	int matches[] = { -1, -1 };
	int count = 0;
	for (int i = 0; (i < chosenEncounterTableIndices.getCount()) && (count < 2); i++)
	{
		if (chosenEncounterTableIndices[i] == encounterLevel)
		{
			matches[count] = i;
			count++;
		}
	}

	DebugAssert(count == 2);
	const int chosen = random.nextElement(matches);
	DebugAssert(chosen != -1);

	DebugAssertIndex(exeData.entities.enemyEncounterTable, chosen);
	const Span<const uint8_t> chosenEncounterTable = exeData.entities.enemyEncounterTable[chosen];

	ArenaEnemyEncounter chosenEnemyEncounter;
	chosenEnemyEncounter.count = chosenEncounterTable[0];
	chosenEnemyEncounter.id = chosenEncounterTable[1];
	chosenEnemyEncounter.level = chosenEncounterTable[2];
	return chosenEnemyEncounter;
}

bool ArenaEncounterUtils::rollGuardsAppearForViolence(int playerLevel, ArenaRandom &random)
{
	const int chance = std::max((playerLevel * -10) + 100, 50);
	return random.next(100) < chance;
}

bool ArenaEncounterUtils::rollGuardsAppearForTheft(int chance, ArenaRandom &random)
{
	return random.next(100) < (100 - chance);
}

int ArenaEncounterUtils::rollGuardType(const ExeData &exeData, ArenaRandom &random)
{
	Span<const uint8_t> guardTypeChances = exeData.entities.guardTypeChances;

	const int roll = random.next(100);

	int guardType = 0;
	while (guardTypeChances[guardType] < roll)
	{
		guardType++;
		DebugAssertIndex(exeData.entities.guardTypeChances, guardType);
	}

	return guardType;
}

int ArenaEncounterUtils::rollGuardLevel(ArenaCityType cityType, int tierBonus, const ExeData &exeData, ArenaRandom &random)
{
	const int cityTypeIndex = static_cast<int>(cityType);
	DebugAssertIndex(exeData.entities.guardLevelMinimums, cityTypeIndex);
	const int minimumLevel = exeData.entities.guardLevelMinimums[cityTypeIndex] + tierBonus;
	return random.next(3) + minimumLevel;
}

int ArenaEncounterUtils::rollGuardSpawnCount(ArenaRandom &random)
{
	return random.next(3) + 1;
}

void ArenaEncounterUtils::rollGuardArmor(int guardType, const ExeData &exeData, ArenaRandom &random, Span<ArenaArmorTypeID> outArmorIDs, ArenaArmorMaterialType *outArmorMaterialType)
{
	DebugAssert(outArmorIDs.getCount() == 4);

	const ArenaArmorMaterialType guardMaterialType = static_cast<ArenaArmorMaterialType>(guardType);
	const Span<const uint8_t> guardArmorIDs = exeData.entities.guardArmorIDs;
	for (int i = 0; i < outArmorIDs.getCount(); i++)
	{
		constexpr int dummyQualityThreshold = 1;
		outArmorIDs[i] = ArenaEntityUtils::rollNonMagicArmor(dummyQualityThreshold, guardMaterialType, guardArmorIDs[i], exeData, random);
	}

	if (guardMaterialType == ArenaArmorMaterialType::Leather)
	{
		*outArmorMaterialType = ArenaArmorMaterialType::Leather;
	}
	else if (guardMaterialType == ArenaArmorMaterialType::Chain)
	{
		*outArmorMaterialType = ArenaArmorMaterialType::Chain;
	}
	else
	{
		*outArmorMaterialType = ArenaArmorMaterialType::Plate;
	}
}

ArenaWeaponTypeID ArenaEncounterUtils::rollGuardWeapon(const ExeData &exeData, ArenaRandom &random)
{
	constexpr int dummyQualityThreshold = 1;
	constexpr ArenaWeaponTypeID longSwordID = 5;
	return ArenaEntityUtils::rollNonMagicWeapon(dummyQualityThreshold, longSwordID, exeData, random);
}

ArenaArmorTypeID ArenaEncounterUtils::rollGuardShield(int guardType, const ExeData &exeData, ArenaRandom &random)
{
	constexpr int dummyQualityThreshold = 1;
	const Span<const uint8_t> guardShieldIDs = exeData.entities.guardShieldIDs;
	return ArenaEntityUtils::rollNonMagicArmor(dummyQualityThreshold, ArenaArmorMaterialType::Plate, guardShieldIDs[guardType], exeData, random);
}

ArenaEntitySpawnPoint ArenaEncounterUtils::findRandomSpawnLocationNearPlayer(int16_t playerX, int16_t playerZ, /*const uint16_t *map1, const uint16_t *floorMap, uint16_t invalidFloorThreshold, const std::array<uint16_t, 23> &occupiedTiles,*/ ArenaRandom &random)
{
	int shift = 6;

	while (true)
	{
		int attempts = 0;

		while (attempts < 40)
		{
			const int16_t randomXDelta = static_cast<int16_t>(static_cast<int16_t>(random.next()) >> shift);
			int16_t x = playerX + randomXDelta;
			const int16_t randomZDelta = static_cast<int16_t>(static_cast<int16_t>(random.next()) >> shift);
			int16_t z = playerZ + randomZDelta;

			x = ArenaVoxelUtils::snapToTileCenter(x);
			z = ArenaVoxelUtils::snapToTileCenter(z);

			const uint16_t tileIndex = ArenaVoxelUtils::makeTileIndex(x, z);
			const uint16_t playerTileIndex = ArenaVoxelUtils::makeTileIndex(playerX, playerZ);

			bool failed = false;

			if (tileIndex == playerTileIndex)
			{
				failed = true;
			}
			// @todo these are disabled because it's hard to query these values the way the original game wants
			/*
			else if (ArenaEntityUtils::isTileOccupied(tileIndex, occupiedTiles))
			{
				failed = true;
			}
			else if (!ArenaEntityUtils::isSpawnTileValid(tileIndex, map1, floorMap, invalidFloorThreshold))
			{
				failed = true;
			}*/

			if (!failed)
			{
				return ArenaEntitySpawnPoint(x, z, tileIndex);
			}

			attempts++;
		}

		// Expand search radius
		shift >>= 1;
		DebugAssert(shift > 0);
	}

	DebugUnhandledReturn(ArenaEntitySpawnPoint);
}

bool ArenaEncounterUtils::isTileOccupiedByEntity(uint16_t tileIndex, Span<const uint16_t> occupiedTiles)
{
	DebugAssert(occupiedTiles.getCount() == 23);

	for (const uint16_t occupied : occupiedTiles)
	{
		if (occupied == tileIndex)
		{
			return true;
		}
	}

	return false;
}

bool ArenaEncounterUtils::isSpawnTileValid(uint16_t tileIndex, Span<const uint16_t> map1, Span<const uint16_t> flor, uint16_t invalidFloorThreshold)
{
	const bool isWallOrObjectPresent = map1[tileIndex >> 1] != 0;
	if (isWallOrObjectPresent)
	{
		return false;
	}

	const bool isFloorValid = flor[tileIndex >> 1] < invalidFloorThreshold;
	if (!isFloorValid)
	{
		return false;
	}

	return true;
}