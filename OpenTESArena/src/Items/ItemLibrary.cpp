#include <algorithm>

#include "ArenaItemUtils.h"
#include "ItemLibrary.h"
#include "ItemMaterialLibrary.h"
#include "../Assets/ExeData.h"

#include "components/debug/Debug.h"
#include "components/utilities/String.h"

void ItemLibrary::init(const ExeData &exeData)
{
	const Span<const std::string> accessoryNames = exeData.equipment.enhancementItemNames;
	const Span<const std::string> materialNames = exeData.equipment.materialNames;
	const Span<const std::string> attributeNames = exeData.equipment.enhancementItemAttributeNames;

	for (int i = 0; i < accessoryNames.getCount(); i++)
	{
		const ArenaAccessoryTypeID accessoryTypeID = static_cast<ArenaAccessoryTypeID>(i);

		for (ItemMaterialDefinitionID materialID = 3; materialID < materialNames.getCount(); materialID++) // The first 3 materials aren't used
		{
			ItemDefinition itemDef;
			itemDef.init(ItemType::Accessory);

			const std::string fullName = materialNames[materialID] + " " + accessoryNames[i];
			const int basePrice = ArenaItemUtils::getArmorClassMagicItemBasePrice(materialID, exeData);
			const int armorClass = 0; // @todo
			itemDef.accessory.initArmor(fullName.c_str(), accessoryTypeID, accessoryNames[i].c_str(), materialID, basePrice, armorClass);

			this->itemDefs.emplace_back(std::move(itemDef));
		}

		for (PrimaryAttributeID attributeID = 0; attributeID < attributeNames.getCount(); attributeID++)
		{
			ItemDefinition itemDef;
			itemDef.init(ItemType::Accessory);

			const std::string fullName = accessoryNames[i] + " " + attributeNames[attributeID];
			const int basePrice = ArenaItemUtils::getAttributeEnhancementMagicItemBasePrice(i, attributeID, exeData);
			itemDef.accessory.initAttribute(fullName.c_str(), accessoryTypeID, accessoryNames[i].c_str(), -1, basePrice, attributeID);

			this->itemDefs.emplace_back(std::move(itemDef));
		}
	}

	constexpr double kgDivisor = ArenaItemUtils::KilogramsDivisor;
	constexpr int armorWithShieldsCount = 11;
	constexpr int armorWithoutShieldsCount = 7;
	const Span<const std::string> leatherArmorNames(exeData.equipment.leatherArmorNames, armorWithoutShieldsCount);
	const Span<const std::string> chainArmorNames(exeData.equipment.chainArmorNames, armorWithoutShieldsCount);
	const Span<const std::string> plateArmorNames(exeData.equipment.plateArmorNames, armorWithoutShieldsCount);
	const Span<const std::string> armorNames(exeData.equipment.armorNames, armorWithoutShieldsCount); // Requires an associated material.
	const Span<const uint16_t> leatherArmorWeights(exeData.equipment.leatherArmorWeights, armorWithoutShieldsCount);
	const Span<const uint16_t> chainArmorWeights(exeData.equipment.chainArmorWeights, armorWithoutShieldsCount);
	const Span<const uint16_t> plateArmorWeights(exeData.equipment.plateArmorWeights, armorWithoutShieldsCount);
	const Span<const uint8_t> leatherArmorBasePrices(exeData.equipment.leatherArmorBasePrices, armorWithoutShieldsCount);
	const Span<const uint8_t> chainArmorBasePrices(exeData.equipment.chainArmorBasePrices, armorWithoutShieldsCount);
	const Span<const uint8_t> plateArmorBasePrices(exeData.equipment.plateArmorBasePrices, armorWithoutShieldsCount);
	const Span<const uint8_t> leatherArmorClasses(exeData.equipment.leatherArmorQualities, armorWithoutShieldsCount);
	const Span<const uint8_t> chainArmorClasses(exeData.equipment.chainArmorQualities, armorWithoutShieldsCount);
	constexpr int plateMaterialCount = ArenaItemUtils::PlateMaterialCount;
	const ItemMaterialLibrary &itemMaterialLibrary = ItemMaterialLibrary::getInstance();

	for (int i = 0; i < leatherArmorNames.getCount(); i++)
	{
		ItemDefinition itemDef;
		itemDef.init(ItemType::Armor);

		const std::string &leatherArmorName = leatherArmorNames[i];
		const ArenaArmorTypeID armorTypeID = static_cast<ArenaArmorTypeID>(i);
		const int weightOriginal = leatherArmorWeights[i];
		const double weightKg = static_cast<double>(weightOriginal) / kgDivisor;
		const int armorClass = leatherArmorClasses[i];
		const int basePrice = leatherArmorBasePrices[i];
		itemDef.armor.initLeather(leatherArmorName.c_str(), armorTypeID, weightKg, armorClass, basePrice);

		this->itemDefs.emplace_back(std::move(itemDef));
	}

	for (int i = 0; i < chainArmorNames.getCount(); i++)
	{
		ItemDefinition itemDef;
		itemDef.init(ItemType::Armor);

		const std::string &chainArmorName = chainArmorNames[i];
		const ArenaArmorTypeID armorTypeID = static_cast<ArenaArmorTypeID>(i);
		const int weightOriginal = chainArmorWeights[i];
		const double weightKg = static_cast<double>(weightOriginal) / kgDivisor;
		const int armorClass = chainArmorClasses[i];
		const int basePrice = chainArmorBasePrices[i];
		itemDef.armor.initChain(chainArmorName.c_str(), armorTypeID, weightKg, armorClass, basePrice);
		this->itemDefs.emplace_back(std::move(itemDef));
	}

	for (int i = 0; i < armorNames.getCount(); i++)
	{
		const ArenaArmorTypeID armorTypeID = static_cast<ArenaArmorTypeID>(i);
		const int weightOriginal = plateArmorWeights[i];
		const double weightKg = static_cast<double>(weightOriginal) / kgDivisor;
		const int pieceBasePrice = plateArmorBasePrices[i];

		for (ArenaPlateMaterialID materialID = 0; materialID < plateMaterialCount; materialID++)
		{
			const ItemMaterialDefinitionID materialDefID = itemMaterialLibrary.findDefinitionByOriginalID(materialID);
			const ItemMaterialDefinition &materialDef = itemMaterialLibrary.getDefinition(materialDefID);

			ItemDefinition itemDef;
			itemDef.init(ItemType::Armor);

			const std::string armorNameWithMaterial = String::format("%s %s", materialDef.name, armorNames[i].c_str());
			constexpr int plateArmorClassBase = 45;
			const int armorClass = (plateArmorClassBase + materialDef.bonus) / 5;
			const int basePriceWithMaterial = ArenaItemUtils::getPriceWithMaterial(pieceBasePrice, materialDef.priceMultiplier);
			itemDef.armor.initPlate(armorNameWithMaterial.c_str(), armorTypeID, weightKg, armorClass, basePriceWithMaterial, materialDefID);
			this->itemDefs.emplace_back(std::move(itemDef));
		}
	}

	const Span<const std::string> potionNames = exeData.equipment.potionNames;
	const Span<const uint16_t> potionGoldPrices = exeData.equipment.potionGoldPrices;
	const std::string &unidentifiedPotionName = exeData.equipment.unidentifiedPotionName;
	for (int i = 0; i < potionNames.getCount(); i++)
	{
		ItemDefinition itemDef;
		itemDef.init(ItemType::Consumable);

		const std::string &potionName = potionNames[i];
		const ArenaConsumableTypeID consumableTypeID = static_cast<ArenaConsumableTypeID>(i);
		const int potionGoldPrice = potionGoldPrices[i];
		itemDef.consumable.init(potionName.c_str(), consumableTypeID, potionGoldPrice, unidentifiedPotionName.c_str());
		this->itemDefs.emplace_back(std::move(itemDef));
	}

	const Span<const std::string> mainQuestItemNames = exeData.quests.mainQuestItemNames;
	for (int i = 0; i < mainQuestItemNames.getCount(); i++)
	{
		ItemDefinition itemDef;
		itemDef.init(ItemType::Misc);

		const std::string &mainQuestItemName = mainQuestItemNames[i];
		const ArenaMiscTypeID miscTypeID = static_cast<ArenaMiscTypeID>(i);
		itemDef.misc.init(mainQuestItemName.c_str(), miscTypeID);
		this->itemDefs.emplace_back(std::move(itemDef));
	}

	constexpr int shieldCount = armorWithShieldsCount - armorWithoutShieldsCount;
	const Span<const std::string> shieldNames(exeData.equipment.armorNames + armorWithoutShieldsCount, shieldCount);
	const Span<const uint16_t> shieldWeights(exeData.equipment.plateArmorWeights + armorWithoutShieldsCount, shieldCount);
	const Span<const uint8_t> shieldBasePrices(exeData.equipment.plateArmorBasePrices + armorWithoutShieldsCount, shieldCount);
	const Span<const uint8_t> shieldArmorClasses = exeData.equipment.shieldArmorClasses;
	for (int i = 0; i < shieldNames.getCount(); i++)
	{
		const ArenaArmorTypeID armorTypeID = static_cast<ArenaArmorTypeID>(armorWithoutShieldsCount + i);
		const int weightOriginal = shieldWeights[i];
		const double weightKg = static_cast<double>(weightOriginal) / kgDivisor;
		const int pieceBasePrice = shieldBasePrices[i];

		for (ArenaPlateMaterialID materialID = 0; materialID < plateMaterialCount; materialID++)
		{
			const ItemMaterialDefinitionID materialDefID = itemMaterialLibrary.findDefinitionByOriginalID(materialID);
			const ItemMaterialDefinition &materialDef = itemMaterialLibrary.getDefinition(materialDefID);

			ItemDefinition itemDef;
			itemDef.init(ItemType::Shield);

			const std::string shieldNameWithMaterial = String::format("%s %s", materialDef.name, shieldNames[i].c_str());
			const int armorClass = (shieldArmorClasses[i] + materialDef.bonus) / 5;
			const int basePriceWithMaterial = ArenaItemUtils::getPriceWithMaterial(pieceBasePrice, materialDef.priceMultiplier);
			itemDef.shield.init(shieldNameWithMaterial.c_str(), armorTypeID, weightKg, armorClass, basePriceWithMaterial, materialDefID);
			this->itemDefs.emplace_back(std::move(itemDef));
		}
	}

	const Span<const std::string> trinketNames = exeData.equipment.spellcastingItemNames;
	const Span<const std::string> attackSpellNames = exeData.equipment.spellcastingItemAttackSpellNames;
	const Span<const std::string> defensiveSpellNames = exeData.equipment.spellcastingItemDefensiveSpellNames;
	const Span<const std::string> miscSpellNames = exeData.equipment.spellcastingItemMiscSpellNames;
	const Span<const uint16_t> spellcastingItemBasePrices = exeData.equipment.spellcastingItemBasePrices;
	const Span<const uint8_t> spellcastingItemAttackSpellSpells = exeData.equipment.spellcastingItemAttackSpellSpells;
	const Span<const uint8_t> spellcastingItemDefensiveSpellSpells = exeData.equipment.spellcastingItemDefensiveSpellSpells;
	const Span<const uint8_t> spellcastingItemMiscSpellSpells = exeData.equipment.spellcastingItemMiscSpellSpells;

	for (int i = 0; i < trinketNames.getCount(); i++)
	{
		const ArenaTrinketTypeID trinketTypeID = static_cast<ArenaTrinketTypeID>(i);
		const std::string &trinketUnidentifiedName = trinketNames[i];
		const int trinketBasePrice = spellcastingItemBasePrices[i]; // @todo verify

		for (int spellIndex = 0; spellIndex < attackSpellNames.getCount(); spellIndex++)
		{
			ItemDefinition itemDef;
			itemDef.init(ItemType::Trinket);

			const std::string fullName = trinketNames[i] + " " + attackSpellNames[spellIndex];
			itemDef.trinket.init(fullName.c_str(), trinketTypeID, trinketBasePrice, trinketUnidentifiedName.c_str(), spellcastingItemAttackSpellSpells[spellIndex]);
			this->itemDefs.emplace_back(std::move(itemDef));
		}

		for (int spellIndex = 0; spellIndex < defensiveSpellNames.getCount(); spellIndex++)
		{
			ItemDefinition itemDef;
			itemDef.init(ItemType::Trinket);

			const std::string fullName = trinketNames[i] + " " + defensiveSpellNames[spellIndex];
			itemDef.trinket.init(fullName.c_str(), trinketTypeID, trinketBasePrice, trinketUnidentifiedName.c_str(), spellcastingItemDefensiveSpellSpells[spellIndex]);
			this->itemDefs.emplace_back(std::move(itemDef));
		}

		for (int spellIndex = 0; spellIndex < miscSpellNames.getCount(); spellIndex++)
		{
			ItemDefinition itemDef;
			itemDef.init(ItemType::Trinket);

			const std::string fullName = trinketNames[i] + " " + miscSpellNames[spellIndex];
			itemDef.trinket.init(fullName.c_str(), trinketTypeID, trinketBasePrice, trinketUnidentifiedName.c_str(), spellcastingItemMiscSpellSpells[spellIndex]);
			this->itemDefs.emplace_back(std::move(itemDef));
		}
	}

	const Span<const std::string> weaponNames = exeData.equipment.weaponNames;
	const Span<const uint16_t> weaponWeights = exeData.equipment.weaponWeights;
	const Span<const uint8_t> weaponBasePrices = exeData.equipment.weaponBasePrices;
	const Span<const std::pair<uint8_t, uint8_t>> weaponDamages = exeData.equipment.weaponDamages;
	const Span<const uint8_t> weaponHandednesses = exeData.equipment.weaponHandednesses;

	for (const int meleeWeaponID : ArenaItemUtils::MeleeWeaponIDs)
	{
		const ArenaWeaponTypeID weaponTypeID = static_cast<ArenaWeaponTypeID>(meleeWeaponID);
		const int weightOriginal = weaponWeights[meleeWeaponID];
		const double weightKg = static_cast<double>(weightOriginal) / kgDivisor;
		const int pieceBasePrice = weaponBasePrices[meleeWeaponID];
		const int pieceDamageMin = weaponDamages[meleeWeaponID].first;
		const int pieceDamageMax = weaponDamages[meleeWeaponID].second;
		const int handCount = weaponHandednesses[meleeWeaponID];
		const WeaponAnimationDefinitionID weaponAnimDefID = meleeWeaponID;

		for (ArenaPlateMaterialID materialID = 0; materialID < plateMaterialCount; materialID++)
		{
			const ItemMaterialDefinitionID materialDefID = itemMaterialLibrary.findDefinitionByOriginalID(materialID);
			const ItemMaterialDefinition &materialDef = itemMaterialLibrary.getDefinition(materialDefID);

			ItemDefinition itemDef;
			itemDef.init(ItemType::Weapon);

			const std::string weaponNameWithMaterial = String::format("%s %s", materialDef.name, weaponNames[meleeWeaponID].c_str());
			const int damageBonus = materialDef.bonus / 5;
			const int damageMin = pieceDamageMin + damageBonus;
			const int damageMax = pieceDamageMax + damageBonus;
			const int basePriceWithMaterial = ArenaItemUtils::getPriceWithMaterial(pieceBasePrice, materialDef.priceMultiplier);
			itemDef.weapon.initMelee(weaponNameWithMaterial.c_str(), weaponTypeID, weightKg, basePriceWithMaterial, damageMin, damageMax, handCount, materialDefID, weaponAnimDefID);
			this->itemDefs.emplace_back(std::move(itemDef));
		}
	}

	for (const int rangedWeaponID : ArenaItemUtils::RangedWeaponIDs)
	{
		const ArenaWeaponTypeID weaponTypeID = static_cast<ArenaWeaponTypeID>(rangedWeaponID);
		const int weightOriginal = weaponWeights[rangedWeaponID];
		const double weightKg = static_cast<double>(weightOriginal) / kgDivisor;
		const int pieceBasePrice = weaponBasePrices[rangedWeaponID];
		const int pieceDamageMin = weaponDamages[rangedWeaponID].first;
		const int pieceDamageMax = weaponDamages[rangedWeaponID].second;
		const WeaponAnimationDefinitionID weaponAnimDefID = rangedWeaponID;

		for (ArenaPlateMaterialID materialID = 0; materialID < plateMaterialCount; materialID++)
		{
			const ItemMaterialDefinitionID materialDefID = itemMaterialLibrary.findDefinitionByOriginalID(materialID);
			const ItemMaterialDefinition &materialDef = itemMaterialLibrary.getDefinition(materialDefID);

			ItemDefinition itemDef;
			itemDef.init(ItemType::Weapon);

			const std::string weaponNameWithMaterial = String::format("%s %s", materialDef.name, weaponNames[rangedWeaponID].c_str());
			const int damageBonus = materialDef.bonus / 5;
			const int damageMin = pieceDamageMin + damageBonus;
			const int damageMax = pieceDamageMax + damageBonus;
			const int basePriceWithMaterial = ArenaItemUtils::getPriceWithMaterial(pieceBasePrice, materialDef.priceMultiplier);
			itemDef.weapon.initRanged(weaponNameWithMaterial.c_str(), weaponTypeID, weightKg, basePriceWithMaterial, damageMin, damageMax, materialDefID, weaponAnimDefID);
			this->itemDefs.emplace_back(std::move(itemDef));
		}
	}

	// Used with loot containers. Player's gold is just a character sheet value.
	ItemDefinition goldItemDef;
	goldItemDef.init(ItemType::Gold);
	goldItemDef.gold.init(exeData.items.goldPiece.c_str(), exeData.items.bagOfGoldPieces.c_str());
	this->itemDefs.emplace_back(std::move(goldItemDef));
}

int ItemLibrary::getCount() const
{
	return static_cast<int>(this->itemDefs.size());
}

const ItemDefinition &ItemLibrary::getDefinition(ItemDefinitionID id) const
{
	DebugAssertIndex(this->itemDefs, id);
	return this->itemDefs[id];
}

int ItemLibrary::getFirstDefinitionIndexIf(const ItemLibraryPredicate &predicate) const
{
	int index = -1;
	for (int i = 0; i < this->getCount(); i++)
	{
		if (predicate(this->getDefinition(i)))
		{
			index = i;
			break;
		}
	}

	return index;
}

std::vector<ItemDefinitionID> ItemLibrary::getDefinitionIDsIf(const ItemLibraryPredicate &predicate) const
{
	std::vector<ItemDefinitionID> ids;
	for (int i = 0; i < this->getCount(); i++)
	{
		if (predicate(this->getDefinition(i)))
		{
			ids.emplace_back(i);
		}
	}

	return ids;
}

const ItemDefinition &ItemLibrary::getGoldDefinition() const
{
	const ItemDefinition *itemDef = nullptr;
	for (int i = 0; i < this->getCount(); i++)
	{
		const ItemDefinition &curItemDef = this->itemDefs[i];
		if (curItemDef.type == ItemType::Gold)
		{
			itemDef = &curItemDef;
			break;
		}
	}

	DebugAssertMsg(itemDef != nullptr, "Couldn't find gold item definition.");
	return *itemDef;
}

ItemDefinitionID ItemLibrary::getGoldDefinitionID() const
{
	ItemDefinitionID itemDefID = -1;
	for (int i = 0; i < this->getCount(); i++)
	{
		const ItemDefinition &curItemDef = this->itemDefs[i];
		if (curItemDef.type == ItemType::Gold)
		{
			itemDefID = i;
			break;
		}
	}

	DebugAssertMsg(itemDefID != -1, "Couldn't find gold item definition ID.");
	return itemDefID;
}
