#pragma once

#include <cstdint>

#include "../Assets/ArenaTypes.h"

#include "components/utilities/Span.h"

class ArenaRandom;

struct ExeData;

struct ArenaEntitySpawnPoint
{
	// In Arena units (128 = one voxel).
	int x;
	int z;

	uint16_t tileIndex;

	ArenaEntitySpawnPoint();
	ArenaEntitySpawnPoint(int x, int z, uint16_t tileIndex);
};

struct ArenaEnemyEncounter
{
	uint8_t count;
	uint8_t id;
	uint8_t level;

	ArenaEnemyEncounter();
};

namespace ArenaEncounterUtils
{
	bool isAllowedOnMinuteChanged(ArenaEnvironmentType environmentType, bool areCitizensPresent, bool isPlayerCamping, bool isPlayerOnRaisedPlatform);
	bool isAllowedOnHourChanged(ArenaEnvironmentType environmentType, bool isPlayerCamping, bool isPlayerOnRaisedPlatform);
	void getParameters(ArenaEnvironmentType currentEnvironmentType, ArenaBuildingType currentBuildingType, bool playerTrespassing, bool isResting, int terrainType, int gameHour, int dayOfYear, const ExeData &exeData, int *outEncounterChance, int *outEncounterTableIndex);
	int rollWeightedEncounterLevel(int encounterLevel, ArenaRandom &random);
	ArenaEnemyEncounter rollEnemy(int encounterTableIndex, int encounterLevel, int playerLevel, bool mainQuestEncounter, ArenaRandom &random, const ExeData &exeData);

	ArenaEntitySpawnPoint findRandomSpawnLocationNearPlayer(int16_t playerX, int16_t playerZ, /*const uint16_t *map1, const uint16_t *floorMap, uint16_t invalidFloorThreshold, const std::array<uint16_t, 23> &occupiedTiles, uint16_t playerTileIndex,*/ ArenaRandom &random);
	bool isTileOccupiedByEntity(uint16_t tileIndex, Span<const uint16_t> occupiedTiles);
	bool isSpawnTileValid(uint16_t tileIndex, Span<const uint16_t> map1, Span<const uint16_t> flor, uint16_t invalidFloorThreshold);
}
