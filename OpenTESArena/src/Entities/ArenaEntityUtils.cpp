#include <algorithm>

#include "ArenaEntityUtils.h"
#include "../Assets/ArenaTypes.h"
#include "../Assets/ExeData.h"
#include "../Items/ItemDefinition.h"
#include "../Math/Random.h"
#include "../Stats/CharacterClassLibrary.h"
#include "../Time/ArenaClockUtils.h"

namespace
{
	int GetCreatureGoldChance(uint32_t lootChance)
	{
		return lootChance & 0xFF;
	}

	int GetCreatureMagicItemChance(uint32_t lootChance)
	{
		return (lootChance >> 8) & 0xFF;
	}

	int GetCreatureNonMagicWeaponOrArmorChance(uint32_t lootChance)
	{
		return (lootChance >> 16) & 0xFF;
	}

	int GetCreatureMagicWeaponOrArmorChance(uint32_t lootChance)
	{
		return (lootChance >> 24) & 0xFF;
	}
}

ArenaValidLootSlots::ArenaValidLootSlots()
{
	std::fill(std::begin(this->slots), std::end(this->slots), false);
}

int ArenaEntityUtils::getBaseSpeed(int speedAttribute)
{
	return ((((speedAttribute * 20) / 256) * 256) / 256) + 20;
}

int ArenaEntityUtils::getCreatureGold(int creatureLevel, uint32_t creatureLootChance, ArenaRandom &random)
{
	const int goldChance = GetCreatureGoldChance(creatureLootChance);

	const int firstRoll = 1 + random.next(100);
	if (firstRoll > goldChance)
	{
		return 0;
	}

	// The original game rolls a second time against the chance for gold (which would otherwise simply
	// function as a % chance of gold) and reverses the comparison the second time. This makes gold
	// unlikely on high-level creatures, who were probably supposed to have high chances of gold.
	const int secondRoll = random.next(101);
	if (secondRoll < goldChance)
	{
		return 0;
	}

	const int goldAmount = (1 + random.next(10)) * (creatureLevel + 1);
	return goldAmount;
}

bool ArenaEntityUtils::getCreatureHasMagicItem(int creatureLevel, uint32_t creatureLootChance, ArenaRandom &random)
{
	const bool isHighEnoughLevel = creatureLevel > 2;
	if (!isHighEnoughLevel)
	{
		return false;
	}

	const int itemChance = GetCreatureMagicItemChance(creatureLootChance);
	const int roll = 1 + random.next(100);
	return roll <= itemChance;
}

bool ArenaEntityUtils::getCreatureHasNonMagicWeaponOrArmor(uint32_t creatureLootChance, ArenaRandom &random)
{
	const int itemChance = GetCreatureNonMagicWeaponOrArmorChance(creatureLootChance);
	const int roll = 1 + random.next(100);
	return roll <= itemChance;
}

bool ArenaEntityUtils::getCreatureHasMagicWeaponOrArmor(int creatureLevel, uint32_t creatureLootChance, ArenaRandom &random)
{
	const bool isHighEnoughLevel = creatureLevel > 6;
	if (!isHighEnoughLevel)
	{
		return false;
	}

	const int itemChance = GetCreatureMagicWeaponOrArmorChance(creatureLootChance);
	const int roll = 1 + random.next(100);
	return roll <= itemChance;
}

void ArenaEntityUtils::getHumanEnemyArmor(int classNumber, int level, const ExeData &exeData, ArenaRandom &random, Span<ArenaArmorTypeID> outArmorIDs, ArenaArmorMaterialType *outArmorMaterialType)
{
	DebugAssert(level >= 1);
	DebugAssert(outArmorIDs.getCount() == 7);

	constexpr int armorForbiddenID = 3;

	Span<const uint8_t> allowedArmors = exeData.charClasses.allowedArmors;
	if (allowedArmors[classNumber] == armorForbiddenID)
	{
		return;
	}

	ArenaArmorMaterialType armorMaterial = ArenaArmorMaterialType::Leather;
	int upgradeChance = 0;
	int classID = exeData.charClasses.classNumbersToIDs[classNumber];

	constexpr int warriorClassID = 16;
	constexpr int knightClassID = 17;

	// Warriors and Knights start at chain and can upgrade to plate.
	if ((classID == warriorClassID) || (classID == knightClassID))
	{
		armorMaterial = ArenaArmorMaterialType::Chain;
		upgradeChance = level * 10;
	}
	else
	{
		// These classes start at leather and can upgrade to chain.
		Span<const uint8_t> chainCapableClasses = exeData.entities.humanEnemyChainCapableClasses;

		const bool canUpgradeToChain = std::ranges::find(chainCapableClasses, classID) != chainCapableClasses.end();

		if (canUpgradeToChain)
		{
			upgradeChance = level * 10;
		}
	}

	// Off-by-one bonus chance as per original game. Roll returns 0-99. If the roll is <= upgradeChance then success,
	// so the chance is (level * 10) + 1 percent.
	const int roll = random.next(100);
	if (roll <= upgradeChance)
	{
		armorMaterial = static_cast<ArenaArmorMaterialType>(static_cast<int>(armorMaterial) - 1);
	}

	constexpr int dummyQualityThreshold = 1;
	for (int i = 0; i < 4; i++)
	{
		// The original executable has unreachable code to instead pick a magical or named plate material armor piece
		// if random.next(100) < 2. This also applies for the secondary slots below.
		outArmorIDs[i] = ArenaEntityUtils::pickNonMagicArmor(dummyQualityThreshold, armorMaterial, exeData.entities.humanEnemyPrimaryArmorSlots[i], exeData, random);
	}

	constexpr int minRequiredLevelForSecondaryArmor = 5;
	constexpr int secondaryArmorRequiredLevelStep = 5;
	int requiredLevel = minRequiredLevelForSecondaryArmor;
	for (int i = 0; i < 3; i++)
	{
		if (level < requiredLevel)
		{
			break;
		}

		outArmorIDs[i + 4] = ArenaEntityUtils::pickNonMagicArmor(dummyQualityThreshold, armorMaterial, exeData.entities.humanEnemySecondaryArmorSlots[i], exeData, random);
		requiredLevel += secondaryArmorRequiredLevelStep;
	}

	if (armorMaterial == ArenaArmorMaterialType::Leather)
	{
		*outArmorMaterialType = ArenaArmorMaterialType::Leather;
	}
	else if (armorMaterial == ArenaArmorMaterialType::Chain)
	{
		*outArmorMaterialType = ArenaArmorMaterialType::Chain;
	}
	else
	{
		*outArmorMaterialType = ArenaArmorMaterialType::Plate;
	}
}

void ArenaEntityUtils::getHumanEnemyWeapon(int classNumber, const ExeData &exeData, ArenaRandom &random, ArenaWeaponTypeID *outWeaponID)
{
	constexpr int archerID = 13;
	constexpr ArenaWeaponTypeID staffWeaponID = 0;
	constexpr ArenaWeaponTypeID longBowWeaponID = 17;
	constexpr int mageClassNumber = 0;

	ArenaWeaponTypeID weaponID = longBowWeaponID;
	Span<const int> allowedWeaponIndices = exeData.charClasses.allowedWeaponsIndices;
	Span<const std::vector<uint8_t>> allowedWeaponLists = exeData.charClasses.allowedWeaponsLists;

	while (true)
	{
		if (classNumber != archerID)
		{
			int allowedWeaponIndex = allowedWeaponIndices[classNumber];

			if (allowedWeaponIndex == -1)
			{
				weaponID = random.next(15) + 2;
			}
			else
			{
				const int allowedWeaponListSize = static_cast<int>(allowedWeaponLists[allowedWeaponIndex].size());
				const int allowedWeaponListRandomIndex = random.next(allowedWeaponListSize);
				weaponID = allowedWeaponLists[allowedWeaponIndex][allowedWeaponListRandomIndex];
			}
		}

		if (random.next(100) < 3)
		{
			// TODO: Pick magic/material weapon
		}
		else
		{
			constexpr int dummyQualityThreshold = 1;
			weaponID = ArenaEntityUtils::pickNonMagicWeapon(dummyQualityThreshold, weaponID, exeData, random);
		}

		// Non-mages reroll staffs.
		if (weaponID != staffWeaponID || classNumber == mageClassNumber)
		{
			break;
		}
	}

	*outWeaponID = weaponID;
}

void ArenaEntityUtils::getHumanEnemyShield(int classNumber, const ExeData &exeData, ArenaRandom &random, ArenaWeaponTypeID weaponID, ArenaArmorTypeID *outShieldID)
{
	ArenaArmorTypeID shieldID = -1;

	if (exeData.equipment.weaponHandednesses[weaponID] != 2)
	{
		Span<const int> allowedShieldsIndices = exeData.charClasses.allowedShieldsIndices;
		Span<const std::vector<uint8_t>> allowedShieldsLists = exeData.charClasses.allowedShieldsLists;

		const int allowedShieldsIndex = allowedShieldsIndices[classNumber];
		const int allowedShieldsListSize = static_cast<int>(allowedShieldsLists[allowedShieldsIndex].size());
		const bool classHasAllowedShields = allowedShieldsListSize > 0;
		if (classHasAllowedShields)
		{
			const int allowedShieldsListRandomIndex = random.next(allowedShieldsListSize);
			shieldID = allowedShieldsLists[allowedShieldsIndex][allowedShieldsListRandomIndex];

			// The original executable has unreachable code to instead pick a magical or named plate material armor piece
			// if random.next(100) < 2.
			constexpr int dummyQualityThreshold = 1;
			shieldID = ArenaEntityUtils::pickNonMagicArmor(dummyQualityThreshold, ArenaArmorMaterialType::Plate, shieldID, exeData, random);
		}
	}

	*outShieldID = shieldID;
}

ArenaArmorTypeID ArenaEntityUtils::pickNonMagicArmor(int itemQualityThreshold, ArenaArmorMaterialType baseMaterial, ArenaArmorTypeID specifiedItemID, const ExeData &exeData, ArenaRandom &random)
{
	constexpr ArenaArmorTypeID invalidArmorTypeID = -1;

	Span<const uint8_t> qualities;

	// Matches an original game bug where random armor generation always picks plate armor if no material is specified.
	if ((baseMaterial == ArenaArmorMaterialType::None) || (baseMaterial == ArenaArmorMaterialType::Plate))
	{
		qualities = exeData.equipment.plateArmorQualities;
	}
	else if (baseMaterial == ArenaArmorMaterialType::Chain)
	{
		qualities = exeData.equipment.chainArmorQualities;
	}
	else
	{
		qualities = exeData.equipment.leatherArmorQualities;
	}

	// If an armor ID is specified, the game forces the quality threshold to 20 and only does the quality check for the specified ID.
	if (specifiedItemID != invalidArmorTypeID)
	{
		itemQualityThreshold = 20;

		DebugAssertIndex(qualities, specifiedItemID);

		if (qualities[specifiedItemID] <= itemQualityThreshold)
		{
			return specifiedItemID;
		}

		return invalidArmorTypeID;
	}

	// Random generation starts from a random armor ID and scans upward until a valid item is found.
	const ArenaArmorTypeID initialItemID = random.next(11);

	for (ArenaArmorTypeID itemID = initialItemID; itemID < qualities.getCount(); itemID++)
	{
		if (qualities[itemID] <= itemQualityThreshold)
		{
			return itemID;
		}
	}

	return invalidArmorTypeID;
}

ArenaWeaponTypeID ArenaEntityUtils::pickNonMagicWeapon(int weaponQualityThreshold, ArenaWeaponTypeID specifiedItemID, const ExeData &exeData, ArenaRandom &random)
{
	DebugAssert(weaponQualityThreshold >= 1);
	constexpr int maximumWeaponQuality = 20;
	const Span<const uint8_t> weaponQualities = exeData.equipment.weaponQualities;
	const int weaponQualityCount = weaponQualities.getCount();

	for (int i = 0; i < weaponQualityCount; i++)
	{
		DebugAssert(weaponQualities[i] <= maximumWeaponQuality);
	}

	ArenaWeaponTypeID itemID = -1;
	do
	{
		if (specifiedItemID != -1)
		{
			itemID = specifiedItemID;
			weaponQualityThreshold = maximumWeaponQuality; // Breaks out of the loop
		}
		else
		{
			itemID = random.next(weaponQualityCount);
		}
	} while (weaponQualityThreshold < weaponQualities[itemID]);

	return itemID;
}

void ArenaEntityUtils::getCreatureNonMagicWeaponOrArmor(int creatureLevel, const ExeData &exeData, ArenaRandom &random, int *outWeaponOrArmorID,
	bool *outIsArmor, ArenaArmorMaterialType *outArmorMaterialType)
{
	int itemID = -1;
	bool isArmor = false;

	constexpr int itemCreationAttemptCount = 20;

	for (int i = 0; i < itemCreationAttemptCount; i++)
	{
		const int itemQualityThreshold = ArenaEntityUtils::getCreatureItemQualityThreshold(creatureLevel);
		const bool shouldPickArmor = random.nextBool();

		if (shouldPickArmor)
		{
			constexpr ArenaArmorMaterialType baseMaterial = ArenaArmorMaterialType::None;
			constexpr ArenaArmorTypeID specifiedArmorID = -1;
			itemID = ArenaEntityUtils::pickNonMagicArmor(itemQualityThreshold, baseMaterial, specifiedArmorID, exeData, random);
		}
		else
		{
			constexpr ArenaWeaponTypeID specifiedWeaponID = -1;
			itemID = ArenaEntityUtils::pickNonMagicWeapon(itemQualityThreshold, specifiedWeaponID, exeData, random);
		}

		// After picking an armor or weapon the original game calls a function for checking whether a class
		// can equip an item, using the byte value at +5 in the character data, which is the class ID for
		// human characters but seems to be an unused spell-related value for creatures. If the function
		// says the item can't be equipped, it is rejected. Non-spellcasting creatures have 0 for this value,
		// which is interpreted as the Mage, and so they only get Mage equipment (dagger, staff or buckler),
		// and some high-level creatures have values outside the range of class IDs, resulting in out-of-range
		// accesses.

		if (itemID >= 0)
		{
			isArmor = shouldPickArmor;
			break;
		}
	}

	*outWeaponOrArmorID = itemID;
	*outIsArmor = isArmor;
	*outArmorMaterialType = ArenaArmorMaterialType::Plate;
}

int ArenaEntityUtils::getCreatureNonMagicWeaponOrArmorCondition(int maxCondition, const ExeData &exeData, ArenaRandom &random)
{
	const Span<const uint8_t> itemConditionChances = exeData.equipment.creatureItemConditionChances;
	const Span<const uint8_t> itemConditionPercentages = exeData.equipment.creatureItemConditionPercentages;

	int roll = random.next(7);
	int condition = maxCondition;
	for (int i = 0; i < static_cast<int>(std::size(itemConditionChances)); i++)
	{
		if (itemConditionChances[i] >= roll)
		{
			DebugAssertIndex(itemConditionPercentages, i);
			const uint8_t conditionPercent = itemConditionPercentages[i];
			condition = std::max((maxCondition / 100) * conditionPercent, 1);
			break;
		}
	}

	return condition;
}

void ArenaEntityUtils::getCreatureMagicItem(int creatureLevel, const ExeData &exeData, ArenaRandom &random, int *outItemID, bool *outIsPotion,
	ItemMaterialDefinitionID *outMaterialID, PrimaryAttributeID *outAttributeID, SpellID *outSpellID)
{
	int itemID = -1;
	ItemMaterialDefinitionID materialID = -1;
	PrimaryAttributeID attributeID = -1;
	SpellID spellID = -1;
	bool isPotion;

	if (random.nextBool())
	{
		isPotion = true;
		itemID = ArenaEntityUtils::pickPotion(random);
	}
	else
	{
		isPotion = false;
		const int qualityThreshold = ArenaEntityUtils::getCreatureItemQualityThreshold(creatureLevel);
		ArenaEntityUtils::pickMagicAccessoryOrTrinket(-1, qualityThreshold, exeData, random, &itemID, &materialID, &attributeID, &spellID);
	}

	*outMaterialID = materialID;
	*outItemID = itemID;
	*outAttributeID = attributeID;
	*outIsPotion = isPotion;
	*outSpellID = spellID;
}

int ArenaEntityUtils::pickPotion(ArenaRandom &random)
{
	const int numberOfPotionTypes = 15;
	return random.next(numberOfPotionTypes);
}

void ArenaEntityUtils::pickMagicAccessoryOrTrinket(int specifiedItemID, int qualityThreshold, const ExeData &exeData, ArenaRandom &random, int *outItemID,
	ItemMaterialDefinitionID *outMaterialID, PrimaryAttributeID *outAttributeID, SpellID *outSpellID)
{
	int itemID = -1;
	ItemMaterialDefinitionID materialID = -1;
	PrimaryAttributeID attributeID = -1;
	SpellID spellID = -1;

	const int type = random.next(3);
	if (type == 0)
	{
		ArenaEntityUtils::pickSpellCastingItem(-1, qualityThreshold, exeData, random, &itemID, &spellID);
	}
	else if (type == 1)
	{
		ArenaEntityUtils::pickAttributeEnhancementItem(specifiedItemID, qualityThreshold, exeData, random, &itemID, &attributeID);
	}
	else
	{
		ArenaEntityUtils::pickArmorClassItem(specifiedItemID, exeData, random, &itemID, &materialID);
	}

	*outItemID = itemID;
	*outMaterialID = materialID;
	*outAttributeID = attributeID;
	*outSpellID = spellID;
}

void ArenaEntityUtils::pickSpellCastingItem(int specifiedItemID, int qualityThreshold, const ExeData &exeData, ArenaRandom &random, int *outItemID, SpellID *outSpellID)
{
	const Span<const uint8_t> spellcastingBaseItemChances = exeData.equipment.spellcastingItemCumulativeChances;
	const Span<const uint8_t> spellcastingItemAttackSpellQualities = exeData.equipment.spellcastingItemAttackSpellQualities;
	const Span<const uint8_t> spellcastingItemAttackSpellSpells = exeData.equipment.spellcastingItemAttackSpellSpells;
	const Span<const uint8_t> spellcastingItemDefensiveSpellQualities = exeData.equipment.spellcastingItemDefensiveSpellQualities;
	const Span<const uint8_t> spellcastingItemDefensiveSpellSpells = exeData.equipment.spellcastingItemDefensiveSpellSpells;
	const Span<const uint8_t> spellcastingItemMiscSpellQualities = exeData.equipment.spellcastingItemMiscSpellQualities;
	const Span<const uint8_t> spellcastingItemMiscSpellSpells = exeData.equipment.spellcastingItemMiscSpellSpells;

	int itemID = -1;
	SpellID spellID = -1;

	if (specifiedItemID != -1)
	{
		itemID = specifiedItemID;
	}
	else
	{
		int roll = random.next(100);
		for (itemID = 0; spellcastingBaseItemChances[itemID] <= roll; itemID++)
		{
			DebugAssertIndex(spellcastingBaseItemChances, itemID);
		}
	}

	const int spellType = random.next(3);
	if (spellType == 0)
	{
		const int spellcastingItemAttackSpellQualitiesCount = static_cast<int>(std::size(spellcastingItemAttackSpellQualities));
		bool validSpellExists = false;
		for (int i = 0; i < spellcastingItemAttackSpellQualitiesCount; i++)
		{
			if (spellcastingItemAttackSpellQualities[i] <= qualityThreshold)
			{
				validSpellExists = true;
				break;
			}
		}
		DebugAssert(validSpellExists);

		int spellIDIndex;
		do
		{
			spellIDIndex = random.next(spellcastingItemAttackSpellQualitiesCount);
		} while (qualityThreshold < (spellcastingItemAttackSpellQualities[spellIDIndex]));

		spellID = spellcastingItemAttackSpellSpells[spellIDIndex];
	}
	else if (spellType == 1)
	{
		const int spellcastingItemDefensiveSpellQualitiesCount = static_cast<int>(std::size(spellcastingItemDefensiveSpellQualities));
		bool validSpellExists = false;
		for (int i = 0; i < spellcastingItemDefensiveSpellQualitiesCount; i++)
		{
			if (spellcastingItemDefensiveSpellQualities[i] <= qualityThreshold)
			{
				validSpellExists = true;
				break;
			}
		}
		DebugAssert(validSpellExists);

		int spellIDIndex;
		do
		{
			spellIDIndex = random.next(spellcastingItemDefensiveSpellQualitiesCount);
		} while (qualityThreshold < (spellcastingItemDefensiveSpellQualities[spellIDIndex]));

		spellID = spellcastingItemDefensiveSpellSpells[spellIDIndex];
	}
	else
	{
		const int spellcastingItemMiscSpellQualitiesCount = static_cast<int>(std::size(spellcastingItemMiscSpellQualities));
		bool validSpellExists = false;
		for (int i = 0; i < spellcastingItemMiscSpellQualitiesCount; i++)
		{
			if (spellcastingItemMiscSpellQualities[i] <= qualityThreshold)
			{
				validSpellExists = true;
				break;
			}
		}
		DebugAssert(validSpellExists);

		int spellIDIndex;
		do
		{
			spellIDIndex = random.next(spellcastingItemMiscSpellQualitiesCount);
		} while (qualityThreshold < (spellcastingItemMiscSpellQualities[spellIDIndex]));

		spellID = spellcastingItemMiscSpellSpells[spellIDIndex];
	}

	*outItemID = itemID;
	*outSpellID = spellID;
}

void ArenaEntityUtils::pickAttributeEnhancementItem(int specifiedItemID, int quality, const ExeData &exeData, ArenaRandom &random, int *outItemID, PrimaryAttributeID *outAttributeID)
{
	const Span<const uint8_t> enhancementBaseItemChances = exeData.equipment.enhancementItemCumulativeChances;
	int itemID = -1;
	PrimaryAttributeID attributeID = -1;
	const int attributeCount = 8;

	if (quality > 6)
	{
		if (specifiedItemID != -1)
		{
			itemID = specifiedItemID;
		}
		else
		{
			const int roll = random.next(100);
			for (itemID = 0; enhancementBaseItemChances[itemID] <= roll; itemID++)
			{
				DebugAssertIndex(enhancementBaseItemChances, itemID);
			}
		}

		attributeID = random.next(attributeCount);
	}

	*outAttributeID = attributeID;
	*outItemID = itemID;
}

void ArenaEntityUtils::pickArmorClassItem(int specifiedItemID, const ExeData &exeData, ArenaRandom &random, int *outItemID, ItemMaterialDefinitionID *outMaterialID)
{
	const Span<const uint8_t> armorClassItemMaterialChances = exeData.equipment.armorClassItemMaterialChances;
	const int numberOfItemIDs = 4;

	int itemID = -1;
	if (specifiedItemID != -1)
	{
		itemID = specifiedItemID;
	}
	else
	{
		itemID = random.next(numberOfItemIDs);
	}

	int roll = random.next(24) + 76;
	ItemMaterialDefinitionID material = 0;
	for (material = 0; armorClassItemMaterialChances[material] <= roll; material++)
	{
		DebugAssertIndex(armorClassItemMaterialChances, material);
	}

	*outMaterialID = material + 3; // The first 3 materials aren't used
	*outItemID = itemID;
}

int ArenaEntityUtils::getCreatureItemQualityThreshold(int creatureLevel)
{
	return creatureLevel + 1;
}

int ArenaEntityUtils::getHumanEnemyGold(CharacterClassDefinitionID charClassDefID, const ExeData &exeData, ArenaRandom &random)
{
	const CharacterClassLibrary &charClassLibrary = CharacterClassLibrary::getInstance();
	const CharacterClassDefinition &charClassDef = charClassLibrary.getDefinition(charClassDefID);

	int goldChanceIndex = 2;
	if (charClassDef.categoryID == CharacterClassDefinition::CATEGORY_ID_THIEF)
	{
		goldChanceIndex = 0;
	}
	else if (charClassDef.categoryID == CharacterClassDefinition::CATEGORY_ID_MAGE)
	{
		goldChanceIndex = 1;
	}

	const Span<const uint8_t> goldChances = exeData.entities.humanEnemyGoldChances;
	DebugAssertIndex(goldChances, goldChanceIndex);
	const int goldChance = goldChances[goldChanceIndex];
	const int roll = 1 + random.next(100);
	if (roll >= goldChance)
	{
		return 0;
	}

	const int goldAmount = 1 + random.next(50);
	return goldAmount;
}

int ArenaEntityUtils::getHumanEnemyExperience(int level, CharacterClassDefinitionID charClassDefID, const ExeData &exeData)
{
	DebugAssert(level >= 0);
	const CharacterClassDefinition &charClassDef = CharacterClassLibrary::getInstance().getDefinition(charClassDefID);
	const int index = charClassDef.categoryID;
	const Span<const uint8_t> humanoidExpMultipliers = exeData.entities.humanEnemyExpMultipliers;
	const int experience = (level * level) * humanoidExpMultipliers[index];
	return experience;
}

int ArenaEntityUtils::getLootValuesIndex(ArenaInteriorType interiorType)
{
	switch (interiorType)
	{
	case ArenaInteriorType::House:
		return ArenaEntityUtils::LOOT_VALUES_INDEX_HOUSE;
	case ArenaInteriorType::Palace:
		return ArenaEntityUtils::LOOT_VALUES_INDEX_PALACE;
	case ArenaInteriorType::Noble:
		return ArenaEntityUtils::LOOT_VALUES_INDEX_NOBLE;
	case ArenaInteriorType::Dungeon:
		return ArenaEntityUtils::LOOT_VALUES_INDEX_DUNGEON;
	case ArenaInteriorType::Crypt:
	case ArenaInteriorType::Tower:
		return ArenaEntityUtils::LOOT_VALUES_INDEX_CRYPT;
	default:
		return 0;
	}
}

ArenaValidLootSlots ArenaEntityUtils::getPopulatedLootSlots(int lootValuesIndex, const ExeData &exeData, ArenaRandom &random)
{
	ArenaValidLootSlots lootSlots;

	for (int i = 0; i < ArenaValidLootSlots::COUNT; i++)
	{
		const int lootChanceIndex = (lootValuesIndex * 4) + i;
		DebugAssertIndex(exeData.items.lootChances, lootChanceIndex);
		const uint8_t lootChance = exeData.items.lootChances[lootChanceIndex];

		const int roll = random.next(100) + 1;
		lootSlots.slots[i] = roll <= lootChance;
	}

	return lootSlots;
}

int ArenaEntityUtils::getLootGoldAmount(int lootValuesIndex, const ExeData &exeData, ArenaRandom &random, ArenaCityType cityType, int levelIndex)
{
	int goldAmount = 0;

	switch (lootValuesIndex)
	{
	case ArenaEntityUtils::LOOT_VALUES_INDEX_HOUSE:
	{
		goldAmount = random.next(9) + 2;
		if (cityType == ArenaCityType::Village)
		{
			goldAmount /= 2;
		}
		else
		{
			goldAmount *= 2;
		}

		break;
	}
	case ArenaEntityUtils::LOOT_VALUES_INDEX_PALACE:
	{
		const int cityTypeIndex = static_cast<int>(cityType);
		DebugAssertIndex(exeData.items.palaceGoldValues, cityTypeIndex);
		goldAmount = exeData.items.palaceGoldValues[cityTypeIndex];
		break;
	}
	case ArenaEntityUtils::LOOT_VALUES_INDEX_NOBLE:
	{
		goldAmount = random.next(9) + 2;
		if (cityType == ArenaCityType::Village)
		{
			goldAmount /= 2;
		}
		else
		{
			goldAmount *= 2;
		}

		goldAmount *= 10;
		break;
	}
	case ArenaEntityUtils::LOOT_VALUES_INDEX_DUNGEON:
	case ArenaEntityUtils::LOOT_VALUES_INDEX_CRYPT: // and TOWER
		goldAmount = (levelIndex * levelIndex) + (random.next(100) + 1);
		break;
	default:
		break;
	}

	return goldAmount;
}

void ArenaEntityUtils::getLootMagicItem(int lootValuesIndex, ArenaCityType cityType, int levelIndex, const ExeData &exeData, ArenaRandom &random,
	int *outItemID, bool *outIsPotion, ItemMaterialDefinitionID *outMaterialID, PrimaryAttributeID *outAttributeID, SpellID *outSpellID)
{
	int itemID = -1;
	ItemMaterialDefinitionID materialID = -1;
	PrimaryAttributeID attributeID = -1;
	bool isPotion;
	SpellID spellID = -1;

	if (random.nextBool())
	{
		isPotion = true;
		itemID = ArenaEntityUtils::pickPotion(random);
	}
	else
	{
		isPotion = false;

		const int qualityThreshold = ArenaEntityUtils::getLootItemQualityThreshold(lootValuesIndex, random, cityType, levelIndex);
		if (qualityThreshold >= 3)
		{
			ArenaEntityUtils::pickMagicAccessoryOrTrinket(-1, qualityThreshold, exeData, random, &itemID, &materialID, &attributeID, &spellID);
		}
	}

	*outItemID = itemID;
	*outMaterialID = materialID;
	*outAttributeID = attributeID;
	*outIsPotion = isPotion;
	*outSpellID = spellID;
}

int ArenaEntityUtils::getLootItemQualityThreshold(int lootValuesIndex, ArenaRandom &random, ArenaCityType cityType, int levelIndex)
{
	int itemQualityThreshold = 0;
	switch (lootValuesIndex)
	{
	case ArenaEntityUtils::LOOT_VALUES_INDEX_HOUSE:
		itemQualityThreshold = random.next(5) + 1;
		break;
	case ArenaEntityUtils::LOOT_VALUES_INDEX_PALACE:
		if (cityType == ArenaCityType::CityState)
		{
			itemQualityThreshold = 16;
		}
		else if (cityType == ArenaCityType::Town)
		{
			itemQualityThreshold = 14;
		}
		else
		{
			itemQualityThreshold = 12;
		}
		break;
	case ArenaEntityUtils::LOOT_VALUES_INDEX_NOBLE:
		itemQualityThreshold = random.next(9) + 2;
		break;
	case ArenaEntityUtils::LOOT_VALUES_INDEX_DUNGEON:
		itemQualityThreshold = 5 * (levelIndex + 1);
		break;
	case ArenaEntityUtils::LOOT_VALUES_INDEX_CRYPT: // and TOWER
		itemQualityThreshold = 3 * levelIndex;
		break;
	default:
		break;
	}

	return itemQualityThreshold;
}

void ArenaEntityUtils::getLootNonMagicWeaponOrArmor(const ExeData &exeData, ArenaRandom &random, int *outWeaponOrArmorID, bool *outIsArmor,
	ArenaArmorMaterialType *outArmorMaterialType)
{
	int itemID = -1;
	bool isArmor = false;

	// The original game gets itemQualityThreshold with GetLootItemQualityThreshold but then overwrites it with 16
	const int itemQualityThreshold = 16;
	const bool shouldPickArmor = random.nextBool();

	if (shouldPickArmor)
	{
		constexpr ArenaArmorMaterialType baseMaterial = ArenaArmorMaterialType::None;
		constexpr ArenaArmorTypeID specifiedArmorID = -1;
		itemID = ArenaEntityUtils::pickNonMagicArmor(itemQualityThreshold, baseMaterial, specifiedArmorID, exeData, random);
	}
	else
	{
		constexpr ArenaWeaponTypeID specifiedWeaponID = -1;
		itemID = ArenaEntityUtils::pickNonMagicWeapon(itemQualityThreshold, specifiedWeaponID, exeData, random);
	}

	if (itemID >= 0)
	{
		isArmor = shouldPickArmor;
	}

	*outWeaponOrArmorID = itemID;
	*outIsArmor = isArmor;
	*outArmorMaterialType = ArenaArmorMaterialType::Plate;
}

int ArenaEntityUtils::getLootNonMagicWeaponOrArmorCondition(int lootValuesIndex, const ExeData &exeData, ArenaRandom &random, int itemMaxHealth)
{
	const Span<const uint8_t> itemConditionPercentages = exeData.equipment.lootItemConditionPercentages;
	const Span<const uint8_t> itemConditionUsesFavorablePercentages = exeData.equipment.lootItemConditionUsesFavorablePercentages;

	DebugAssertIndex(itemConditionUsesFavorablePercentages, lootValuesIndex);
	const uint8_t itemConditionUsesFavorablePercentage = itemConditionUsesFavorablePercentages[lootValuesIndex];

	int lootConditionsIndex;
	if (itemConditionUsesFavorablePercentage != 0)
	{
		lootConditionsIndex = random.next(3) + 1;
		if (lootConditionsIndex == 3)
		{
			lootConditionsIndex = 2;
		}
	}
	else
	{
		lootConditionsIndex = random.next(3);
	}

	DebugAssertIndex(itemConditionPercentages, lootConditionsIndex);
	int condition = itemConditionPercentages[lootConditionsIndex] * itemMaxHealth / 100;
	if (condition == 0)
	{
		condition = 1;
	}

	return condition;
}

std::string ArenaEntityUtils::getArmorNameFromItemID(int itemID, const ExeData &exeData)
{
	// Currently this is just for armor in loot or on creatures, which is always plate.
	DebugAssertIndex(exeData.equipment.plateArmorNames, itemID);
	const std::string name = exeData.equipment.plateArmorNames[itemID];
	return name;
}

std::string ArenaEntityUtils::getWeaponNameFromItemID(int itemID, const ExeData &exeData)
{
	DebugAssertIndex(exeData.equipment.weaponNames, itemID);
	return exeData.equipment.weaponNames[itemID];
}

bool ArenaEntityUtils::doGuardsAppearForViolence(int playerLevel, ArenaRandom &random)
{
	const int chance = std::max((playerLevel * -10) + 100, 50);
	return random.next(100) < chance;
}

bool ArenaEntityUtils::doGuardsAppearForTheft(int chance, ArenaRandom &random)
{
	return random.next(100) < (100 - chance);
}

int ArenaEntityUtils::getGuardType(const ExeData &exeData, ArenaRandom &random)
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

int ArenaEntityUtils::getGuardLevel(ArenaCityType cityType, int tierBonus, const ExeData &exeData, ArenaRandom &random)
{
	const int cityTypeIndex = static_cast<int>(cityType);
	DebugAssertIndex(exeData.entities.guardLevelMinimums, cityTypeIndex);
	const int minimumLevel = exeData.entities.guardLevelMinimums[cityTypeIndex] + tierBonus;
	return random.next(3) + minimumLevel;
}

int ArenaEntityUtils::getNumberOfGuardsToSpawn(ArenaRandom &random)
{
	return random.next(3) + 1;
}

void ArenaEntityUtils::getGuardArmor(int guardType, const ExeData &exeData, ArenaRandom &random, Span<ArenaArmorTypeID> outArmorIDs, ArenaArmorMaterialType *outArmorMaterialType)
{
	DebugAssert(outArmorIDs.getCount() == 4);

	const ArenaArmorMaterialType guardMaterialType = static_cast<ArenaArmorMaterialType>(guardType);
	const Span<const uint8_t> guardArmorIDs = exeData.entities.guardArmorIDs;
	for (int i = 0; i < outArmorIDs.getCount(); i++)
	{
		constexpr int dummyQualityThreshold = 1;
		outArmorIDs[i] = ArenaEntityUtils::pickNonMagicArmor(dummyQualityThreshold, guardMaterialType, guardArmorIDs[i], exeData, random);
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

ArenaWeaponTypeID ArenaEntityUtils::getGuardWeapon(const ExeData &exeData, ArenaRandom &random)
{
	constexpr int dummyQualityThreshold = 1;
	constexpr ArenaWeaponTypeID longSwordID = 5;
	return ArenaEntityUtils::pickNonMagicWeapon(dummyQualityThreshold, longSwordID, exeData, random);
}

ArenaArmorTypeID ArenaEntityUtils::getGuardShield(int guardType, const ExeData &exeData, ArenaRandom &random)
{
	constexpr int dummyQualityThreshold = 1;
	const Span<const uint8_t> guardShieldIDs = exeData.entities.guardShieldIDs;
	return ArenaEntityUtils::pickNonMagicArmor(dummyQualityThreshold, ArenaArmorMaterialType::Plate, guardShieldIDs[guardType], exeData, random);
}

void ArenaEntityUtils::paralysisOrDiseaseOnHit(int creatureIndex, int playerRace, int playerClass, bool isPlayerPoisonResistEffectActive,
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
					ArenaEntityUtils::causeDisease(diseaseID, random, exeData, outAppliedDiseaseSeconds);
					return;
				}
			}
		}
	}
}

void ArenaEntityUtils::causeDisease(int diseaseID, ArenaRandom &random, const ExeData &exeData, double *outAppliedDiseaseSeconds)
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

	//@todo: Set up disease damage, etc.
}
