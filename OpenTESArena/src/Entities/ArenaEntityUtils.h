#pragma once

#include <cstdint>
#include <string>

#include "../Assets/ArenaTypes.h"
#include "../Spells/SpellDefinition.h"
#include "../Stats/CharacterClassLibrary.h"
#include "../Stats/PrimaryAttribute.h"

#include "components/utilities/Span.h"

class ArenaRandom;
class Random;

enum class ArenaBuildingType;
enum class ArenaCityType;
enum class ArenaEnvironmentType;
enum class ArenaInteriorType;

struct ExeData;

using ItemMaterialDefinitionID = int;

// The loot generation labels these as able to house an item or not.
struct ArenaValidLootSlots
{
	static constexpr int COUNT = 4;

	bool slots[4];

	ArenaValidLootSlots();
};

namespace ArenaEntityUtils
{
	// Note that creature ID == creature index + 1.
	// The final boss is a special case, essentially hardcoded at the end of the creatures.
	constexpr ArenaCreatureID FinalBossCreatureID = 24;
	constexpr int CreatureCount = FinalBossCreatureID;

	// For monsters
	int getBaseSpeed(int speedAttribute);

	int rollCreatureGold(int creatureLevel, uint32_t creatureLootChance, ArenaRandom &random);
	bool rollCreatureHasMagicItem(int creatureLevel, uint32_t creatureLootChance, ArenaRandom &random);
	bool rollCreatureHasNonMagicWeaponOrArmor(uint32_t creatureLootChance, ArenaRandom &random);
	bool rollCreatureHasMagicWeaponOrArmor(int creatureLevel, uint32_t creatureLootChance, ArenaRandom &random);

	void rollCreatureMagicItem(int creatureLevel, const ExeData &exeData, ArenaRandom &random, int *outItemID, bool *outIsPotion,
		ItemMaterialDefinitionID *outMaterialID, PrimaryAttributeID *outAttributeID, SpellID *outSpellID);
	int rollPotion(ArenaRandom &random);
	void rollMagicAccessoryOrTrinket(int specifiedItemID, int qualityThreshold, const ExeData &exeData, ArenaRandom &random, int *outItemID,
		ItemMaterialDefinitionID *outMaterialID, PrimaryAttributeID *outAttributeID, SpellID *outSpellID);
	void rollSpellCastingItem(int specifiedItemID, int qualityThreshold, const ExeData &exeData, ArenaRandom &random, int *outItemID, SpellID *outSpellID);
	void rollAttributeEnhancementItem(int specifiedItemID, int qualityThreshold, const ExeData &exeData, ArenaRandom &random, int *outItemID, PrimaryAttributeID *outAttributeID);
	void rollArmorClassItem(int specifiedItemID, const ExeData &exeData, ArenaRandom &random, int *outItemID, ItemMaterialDefinitionID *outMaterialID);

	// Weapon/armor ID is 0 = staff/cuirass, 1 = dagger/gauntlets, etc.
	ArenaArmorTypeID rollNonMagicArmor(int itemQualityThreshold, ArenaArmorMaterialType baseMaterial, ArenaArmorTypeID specifiedItemID, const ExeData &exeData, ArenaRandom &random);
	ArenaWeaponTypeID rollNonMagicWeapon(int weaponQualityThreshold, ArenaWeaponTypeID specifiedItemID, const ExeData &exeData, ArenaRandom &random);

	void rollHumanEnemyArmor(int classNumber, int level, const ExeData &exeData, ArenaRandom &random, Span<ArenaArmorTypeID> outArmorIDs, ArenaArmorMaterialType *outArmorMaterialType);
	void rollHumanEnemyWeapon(int classNumber, const ExeData &exeData, ArenaRandom &random, ArenaWeaponTypeID *outWeaponID);
	void rollHumanEnemyShield(int classNumber, const ExeData &exeData, ArenaRandom &random, ArenaWeaponTypeID weaponID, ArenaArmorTypeID *outShieldID);
	
	void rollCreatureNonMagicWeaponOrArmor(int creatureLevel, const ExeData &exeData, ArenaRandom &random, int *outWeaponOrArmorID,
		bool *outIsArmor, ArenaArmorMaterialType *outArmorMaterialType);
	int rollCreatureNonMagicWeaponOrArmorCondition(int maxCondition, const ExeData &exeData, ArenaRandom &random);
	int rollCreatureItemQualityThreshold(int creatureLevel);

	int getHumanEnemyGold(CharacterClassDefinitionID charClassDefID, const ExeData &exeData, ArenaRandom &random);
	int getHumanEnemyExperience(int level, CharacterClassDefinitionID charClassDefID, const ExeData &exeData);

	constexpr int LOOT_VALUES_INDEX_HOUSE = 0;
	constexpr int LOOT_VALUES_INDEX_PALACE = 1;
	constexpr int LOOT_VALUES_INDEX_NOBLE = 2;
	constexpr int LOOT_VALUES_INDEX_DUNGEON = 3;
	constexpr int LOOT_VALUES_INDEX_CRYPT = 4;
	constexpr int LOOT_VALUES_INDEX_TOWER = 4;

	int getLootValuesIndex(ArenaInteriorType interiorType);
	ArenaValidLootSlots rollPopulatedLootSlots(int lootValuesIndex, const ExeData &exeData, ArenaRandom &random);
	int rollLootGoldAmount(int lootValuesIndex, const ExeData &exeData, ArenaRandom &random, ArenaCityType cityType, int levelIndex);
	void rollLootMagicItem(int lootValuesIndex, ArenaCityType cityType, int levelIndex, const ExeData &exeData, ArenaRandom &random, int *outItemID, bool *outIsPotion,
		ItemMaterialDefinitionID *outMaterialID, PrimaryAttributeID *outAttributeID, SpellID *outSpellID);
	int rollLootItemQualityThreshold(int lootValuesIndex, ArenaRandom &random, ArenaCityType cityType, int levelIndex);
	void rollLootNonMagicWeaponOrArmor(const ExeData &exeData, ArenaRandom &random, int *outWeaponOrArmorID, bool *outIsArmor, ArenaArmorMaterialType *outArmorMaterialType);
	int rollLootNonMagicWeaponOrArmorCondition(int lootValuesIndex, const ExeData &exeData, ArenaRandom &random, int itemMaxHealth);

	std::string getArmorNameFromItemID(int itemID, const ExeData &exeData);
	std::string getWeaponNameFromItemID(int itemID, const ExeData &exeData);
}
