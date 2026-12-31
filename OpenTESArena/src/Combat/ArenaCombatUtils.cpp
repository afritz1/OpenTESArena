#include <algorithm>

#include "ArenaCombatUtils.h"
#include "../Assets/ExeData.h"
#include "../Math/Random.h"
#include "../Stats/ArenaStatUtils.h"
#include "../Stats/CharacterRaceLibrary.h"
#include "../Time/ArenaClockUtils.h"

bool ArenaCombatUtils::isMeleeHitSuccessful(int attackerLevel, int attackerRaceID, int attackerHitBonus, int attackerLuckBonus,
	int defenderLevel, int defenderClassID, int defenderDefenseBonus, int defenderLuckBonus, ArenaRandom &random)
{
	int racialChanceBonus = 0;
	
	const bool attackerHasRacialBonus = (attackerRaceID == 1) || (attackerRaceID == 3) || (attackerRaceID == 5);
	if (attackerHasRacialBonus)
	{
		racialChanceBonus = ArenaStatUtils::scale100To256(attackerLevel);
	}

	const int defenderArmorSlotIndex = 0; // @todo armor slots
	const int defenderArmorClassValue = 0; // @todo look up in defender's armor	
	int chance1 = 128 + ArenaStatUtils::scale100To256((attackerLevel - defenderLevel) * 5) + (attackerLuckBonus - defenderLuckBonus) + racialChanceBonus + (attackerHitBonus - defenderDefenseBonus) - defenderArmorClassValue;

	const bool defenderHasClassBonus = (defenderClassID == 9) || (defenderClassID == 12);
	if (defenderHasClassBonus)
	{
		chance1 = (chance1 * 8 / 256) * (defenderLevel + 1);
	}

	const int chance2 = ArenaStatUtils::scale100To256(attackerLevel) + 51;
	return random.next(256) < std::max(chance1, chance2);
}

void ArenaCombatUtils::paralysisOrDiseaseOnHit(int creatureIndex, int playerRace, int playerClass, bool isPlayerPoisonResistEffectActive,
	int playerPoisonSavingThrow, ArenaRandom &random, const ExeData &exeData, int *outAppliedDiseaseID, double *outAppliedDiseaseSeconds,
	double *outAppliedParalysisSeconds)
{
	*outAppliedDiseaseID = -1;
	*outAppliedDiseaseSeconds = 0.0;
	*outAppliedParalysisSeconds = 0.0;

	constexpr ArenaCreatureID lizardmanID = 3;
	constexpr ArenaCreatureID spiderID = 9;
	constexpr ArenaCreatureID vampireID = 22;
	constexpr int highElfRaceID = 4;
	constexpr int barbarianClassID = 15;
	constexpr int knightClassID = 17;

	Span<const int8_t> chances = exeData.entities.creatureDiseaseChances;
	Span<const uint8_t> diseaseGivingCreatureIDs = exeData.entities.diseaseGivingCreatureIDs;
	Span<const std::vector<uint8_t>> creatureDiseaseLists = exeData.entities.creatureDiseaseLists;

	const ArenaCreatureID creatureID = creatureIndex + 1;

	int chance;
	if (creatureID == vampireID)
	{
		chance = 5;
	}
	else
	{
		chance = chances[creatureIndex];

		if (chance <= 0)
		{
			return;
		}
	}

	if (random.next(100) <= chance)
	{
		const int roll = random.next(100);

		const bool isPlayerImmuneToParalysis = isPlayerPoisonResistEffectActive || (playerRace == highElfRaceID) || (playerClass == knightClassID);
		const bool isCreatureCapableOfParalysis = creatureID == lizardmanID || creatureID == spiderID;
		if (!isPlayerImmuneToParalysis && isCreatureCapableOfParalysis && (roll < playerPoisonSavingThrow))
		{
			const int paralysisRounds = random.next(6) + 1;
			const double paralysisSeconds = static_cast<double>(paralysisRounds) * ArenaClockUtils::RealTimeSecondsPerRound;
			DebugLogFormat("Player paralyzed %.1f seconds.", paralysisSeconds);
			*outAppliedParalysisSeconds = paralysisSeconds;
			return;
		}

		const bool isPlayerImmuneToDisease = isPlayerPoisonResistEffectActive || (playerClass == barbarianClassID);
		if (!isPlayerImmuneToDisease && (roll < playerPoisonSavingThrow))
		{
			for (int i = 0; i < diseaseGivingCreatureIDs.getCount(); i++)
			{
				if (creatureID == diseaseGivingCreatureIDs[i])
				{
					Span<const uint8_t> diseaseList = creatureDiseaseLists[i];
					const int randomDiseaseIndex = random.next(diseaseList.getCount());
					const int diseaseID = diseaseList[randomDiseaseIndex];
					*outAppliedDiseaseID = diseaseID;
					ArenaCombatUtils::causeDisease(diseaseID, random, exeData, outAppliedDiseaseSeconds);
					return;
				}
			}
		}
	}
}

void ArenaCombatUtils::causeDisease(int diseaseID, ArenaRandom &random, const ExeData &exeData, double *outAppliedDiseaseSeconds)
{
	Span<const uint8_t> randomHealingTimeDiseaseIDs = exeData.entities.randomHealingTimeDiseaseIDs;

	int lengthInMinutes = 1440;
	for (const uint8_t currentDiseaseID : randomHealingTimeDiseaseIDs)
	{
		if (currentDiseaseID == diseaseID)
		{
			lengthInMinutes *= random.next(15) + 3;
			break;
		}
	}

	const double lengthInSeconds = static_cast<double>(lengthInMinutes) * 60.0;
	DebugLogFormat("Player diseased %.1f seconds. (not implemented)", lengthInSeconds);
	*outAppliedDiseaseSeconds = lengthInSeconds;

	// @todo: Set up disease damage, etc.
}
