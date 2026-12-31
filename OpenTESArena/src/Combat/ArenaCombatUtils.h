#pragma once

struct ArenaRandom;
struct ExeData;

namespace ArenaCombatUtils
{
	bool isMeleeHitSuccessful(int attackerLevel, int attackerRaceID, int attackerHitBonus, int attackerLuckBonus,
		int defenderLevel, int defenderClassID, int defenderDefenseBonus, int defenderLuckBonus, ArenaRandom &random);

	void paralysisOrDiseaseOnHit(int creatureIndex, int playerRace, int playerClass, bool isPlayerPoisonResistEffectActive, int playerPoisonSavingThrow, ArenaRandom &random, const ExeData &exeData, int *outAppliedDiseaseID, double *outAppliedDiseaseSeconds, double *outAppliedParalysisSeconds);
	void causeDisease(int diseaseID, ArenaRandom &random, const ExeData &exeData, double *outAppliedDiseaseSeconds);
}
