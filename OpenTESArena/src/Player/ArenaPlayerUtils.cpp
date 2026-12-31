#include <algorithm>
#include <cmath>

#include "ArenaPlayerUtils.h"
#include "../Assets/ExeData.h"
#include "../Entities/ArenaEncounterUtils.h"
#include "../Math/Random.h"
#include "../Player/Player.h"
#include "../Stats/ArenaStatUtils.h"
#include "../Stats/CharacterClassLibrary.h"
#include "../Stats/PrimaryAttribute.h"

int ArenaPlayerUtils::getBaseSpeed(int speedAttribute, int encumbranceMod)
{
	return ((((speedAttribute * 20) / 256) * (256 - encumbranceMod)) / 256) + 20;
}

int ArenaPlayerUtils::getMoveSpeed(int baseSpeed)
{
	return baseSpeed;
}

int ArenaPlayerUtils::getTurnSpeed(int baseSpeed)
{
	return (baseSpeed / 2) + 13;
}

int ArenaPlayerUtils::getChasmFallSpeed(int frame)
{
	return static_cast<int>(std::pow(2, 2 + (frame / 2)));
}

int ArenaPlayerUtils::getJumpUnitsPerFrame(int frame)
{
	return 10 - (2 * frame);
}

int ArenaPlayerUtils::rollHealthDice(int healthDie, Random &random)
{
	return 1 + random.next(healthDie);
}

int ArenaPlayerUtils::calculateMaxHealthPoints(CharacterClassDefinitionID charClassDefID, Random &random)
{
	const CharacterClassLibrary &charClassLibrary = CharacterClassLibrary::getInstance();
	const CharacterClassDefinition &charClassDef = charClassLibrary.getDefinition(charClassDefID);
	constexpr int baseHealthPoints = 25;
	const int classHitDieRoll = ArenaPlayerUtils::rollHealthDice(charClassDef.healthDie, random);
	const int totalHealthPoints = baseHealthPoints + classHitDieRoll;
	return totalHealthPoints;
}

int ArenaPlayerUtils::calculateMaxStamina(int strength, int endurance)
{
	return strength + endurance;
}

int ArenaPlayerUtils::calculateMaxSpellPoints(CharacterClassDefinitionID charClassDefID, int intelligence)
{
	const CharacterClassLibrary &charClassLibrary = CharacterClassLibrary::getInstance();
	const CharacterClassDefinition &charClassDef = charClassLibrary.getDefinition(charClassDefID);
	const int maxSpellPoints = static_cast<int>(static_cast<double>(intelligence) * charClassDef.spellPointsMultiplier);
	return maxSpellPoints;
}

int ArenaPlayerUtils::calculateDamageBonus(int strength)
{
	if (strength <= 43)
	{
		return 0;
	}

	return (strength - 48) / 5;
}

int ArenaPlayerUtils::calculateMaxWeight(int strength)
{
	return strength * 2;
}

int ArenaPlayerUtils::calculateMagicDefenseBonus(int willpower)
{
	if (willpower <= 38)
	{
		return -2;
	}
	else if (willpower <= 41)
	{
		return -1;
	}
	else if (willpower <= 46)
	{
		return 0;
	}

	return (willpower - 46) / 9;
}

int ArenaPlayerUtils::calculateBonusToHit(int agility)
{
	if (agility <= 45)
	{
		return -1;
	}
	else if (agility <= 46)
	{
		return 0;
	}

	return (agility - 50) / 5;
}

int ArenaPlayerUtils::calculateBonusToHealth(int endurance)
{
	const int endurance256Base = ArenaStatUtils::scale100To256(endurance);
	const int result256Base = (endurance256Base - 128 + 12) / 25;
	return ArenaStatUtils::scale256To100(result256Base);
}

int ArenaPlayerUtils::calculateStartingGold(Random &random)
{
	return 50 + random.next(150);
}

DerivedAttributes ArenaPlayerUtils::calculateStrengthDerivedBonuses(int strength)
{
	DerivedAttributes values;
	values.bonusDamage = ArenaPlayerUtils::calculateDamageBonus(strength);
	values.maxKilos = ArenaPlayerUtils::calculateMaxWeight(strength);
	return values;
}

DerivedAttributes ArenaPlayerUtils::calculateWillpowerDerivedBonuses(int willpower)
{
	DerivedAttributes values;
	values.magicDef = ArenaPlayerUtils::calculateMagicDefenseBonus(willpower);
	return values;
}

DerivedAttributes ArenaPlayerUtils::calculateAgilityDerivedBonuses(int agility)
{
	DerivedAttributes values;
	values.bonusToHit = ArenaPlayerUtils::calculateBonusToHit(agility);
	values.bonusToDefend = values.bonusToHit;
	return values;
}

DerivedAttributes ArenaPlayerUtils::calculateEnduranceDerivedBonuses(int endurance)
{
	DerivedAttributes values;
	values.bonusToHealth = ArenaPlayerUtils::calculateBonusToHealth(endurance);
	values.healMod = values.bonusToHealth;
	return values;
}

DerivedAttributes ArenaPlayerUtils::calculatePersonalityDerivedBonuses(int personality)
{
	// Personality and agility have the same bonus progression.
	DerivedAttributes values;
	values.bonusToCharisma = ArenaPlayerUtils::calculateBonusToHit(personality);
	return values;
}

DerivedAttributes ArenaPlayerUtils::calculateTotalDerivedBonuses(const PrimaryAttributes &attributes)
{
	DerivedAttributes totalDerivedAttributes;

	auto addToTotalDerivedAttributes = [&totalDerivedAttributes](const DerivedAttributes &derived)
	{
		totalDerivedAttributes.bonusToHit += derived.bonusToHit;
		totalDerivedAttributes.bonusToDefend += derived.bonusToDefend;
		totalDerivedAttributes.bonusToCharisma += derived.bonusToCharisma;
		totalDerivedAttributes.bonusToHealth += derived.bonusToHealth;
		totalDerivedAttributes.healMod += derived.healMod;
		totalDerivedAttributes.bonusDamage += derived.bonusDamage;
		totalDerivedAttributes.maxKilos += derived.maxKilos;
		totalDerivedAttributes.magicDef += derived.magicDef;
	};

	addToTotalDerivedAttributes(ArenaPlayerUtils::calculateStrengthDerivedBonuses(attributes.strength.maxValue));
	addToTotalDerivedAttributes(ArenaPlayerUtils::calculateAgilityDerivedBonuses(attributes.agility.maxValue));
	addToTotalDerivedAttributes(ArenaPlayerUtils::calculateWillpowerDerivedBonuses(attributes.willpower.maxValue));
	addToTotalDerivedAttributes(ArenaPlayerUtils::calculateEnduranceDerivedBonuses(attributes.endurance.maxValue));
	addToTotalDerivedAttributes(ArenaPlayerUtils::calculatePersonalityDerivedBonuses(attributes.personality.maxValue));

	return totalDerivedAttributes;
}

bool ArenaPlayerUtils::attemptThieving(int difficultyLevel, int thievingDivisor, int playerLevel, const PrimaryAttributes &attributes, ArenaRandom &random, int *outThievingChance)
{
	DebugAssert(thievingDivisor > 0);
	DebugAssert(difficultyLevel > 0);

	const int attributesModifier = attributes.intelligence.maxValue + attributes.agility.maxValue;
	const int ability = (((attributesModifier / thievingDivisor) * (playerLevel + 1)) / difficultyLevel);
	const int thievingChance = std::clamp(ability, 0, 100);

	if (outThievingChance != nullptr)
	{
		*outThievingChance = thievingChance;
	}

	const int roll = random.next(100);
	return thievingChance >= roll;
}

bool ArenaPlayerUtils::attemptPickpocket(ArenaCityType cityType, int thievingDivisor, int playerLevel, const PrimaryAttributes &attributes, ArenaRandom &random, const ExeData &exeData, int *outTemplateIndex, int *outGoldAmount, bool *outGuardsAppear)
{
	*outGoldAmount = 0;
	*outGuardsAppear = false;

	const int difficultyLevel = 4 - static_cast<int>(cityType);
	int thievingChance;
	const bool success = ArenaPlayerUtils::attemptThieving(difficultyLevel, thievingDivisor, playerLevel, attributes, random, &thievingChance);
	if (success)
	{
		constexpr int goldTemplateIndexStart = 1379;
		constexpr int junkTemplateIndex = 1384;

		const int randomValue = random.next();
		if (randomValue < exeData.thieving.thievingPickpocketJunkThreshold)
		{
			const int roll = random.next(exeData.thieving.thievingPickpocketMaxGold);
			*outGoldAmount = roll + 1;
			*outTemplateIndex = roll + goldTemplateIndexStart;
		}
		else
		{
			*outTemplateIndex = junkTemplateIndex;
		}
	}
	else
	{
		*outGuardsAppear = ArenaEncounterUtils::rollGuardsAppearForTheft(thievingChance, random);
	}

	return success;
}

int ArenaPlayerUtils::getLockDifficultyMessageIndex(int difficultyLevel, int thievingDivisor, int playerLevel, const PrimaryAttributes &attributes, const ExeData &exeData, ArenaRandom &random)
{
	int index;
	if (difficultyLevel >= exeData.thieving.thievingMagicallyHeldLockDifficultyThreshold)
	{
		// Magically-held lock. Use the last message.
		index = static_cast<int>(std::size(exeData.status.lockDifficultyMessages)) - 1;
	}
	else
	{
		int thievingChance;
		ArenaPlayerUtils::attemptThieving(difficultyLevel, thievingDivisor, playerLevel, attributes, random, &thievingChance);
		index = (thievingChance / 5) - 6;
		index = std::clamp(index, 0, static_cast<int>(std::size(exeData.status.lockDifficultyMessages) - 2));
	}

	return index;
}

int ArenaPlayerUtils::getSelfDamageFromDoorBashWithFists(Random &random)
{
	const int roll = random.next(100);
	const bool shouldDamagePlayer = roll >= 20;
	if (!shouldDamagePlayer)
	{
		return 0;
	}

	return 1;
}

bool ArenaPlayerUtils::isDoorBashSuccessful(int damage, int lockLevel, const PrimaryAttributes &attributes, Random &random)
{
	constexpr int minDamageRequired = ArenaPlayerUtils::DoorBashMinDamageRequired;
	if (damage < minDamageRequired)
	{
		return false;
	}

	const int difficultyLevel = lockLevel * 5;
	const int threshold = (ArenaStatUtils::scale100To256(attributes.strength.maxValue) * 100 >> 8) - difficultyLevel;
	const int roll = random.next(100);
	return threshold >= roll;
}
