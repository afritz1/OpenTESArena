#include <algorithm>
#include <iterator>

#include "ArenaItemUtils.h"
#include "ItemDefinition.h"
#include "../Assets/ExeData.h"
#include "../Math/Random.h"

#include "components/debug/Debug.h"

bool ArenaItemUtils::isFistsWeapon(ArenaWeaponTypeID weaponID)
{
	return weaponID == ArenaItemUtils::FistsWeaponID;
}

bool ArenaItemUtils::isMeleeWeapon(ArenaWeaponTypeID weaponTypeID)
{
	const auto meleeWeaponsBegin = std::begin(ArenaItemUtils::MeleeWeaponIDs);
	const auto meleeWeaponsEnd = std::end(ArenaItemUtils::MeleeWeaponIDs);
	return std::find(meleeWeaponsBegin, meleeWeaponsEnd, weaponTypeID) != meleeWeaponsEnd;
}

bool ArenaItemUtils::isStaffWeapon(ArenaWeaponTypeID weaponTypeID)
{
	return weaponTypeID == 0;
}

bool ArenaItemUtils::isSwordWeapon(ArenaWeaponTypeID weaponTypeID)
{
	return (weaponTypeID >= 1) && (weaponTypeID <= 10);
}

bool ArenaItemUtils::isMaceWeapon(ArenaWeaponTypeID weaponTypeID)
{
	return (weaponTypeID >= 11) && (weaponTypeID <= 13);
}

bool ArenaItemUtils::isAxeWeapon(ArenaWeaponTypeID weaponTypeID)
{
	return (weaponTypeID >= 14) && (weaponTypeID <= 15);
}

bool ArenaItemUtils::isRangedWeapon(ArenaWeaponTypeID weaponTypeID)
{
	const auto rangedWeaponsBegin = std::begin(ArenaItemUtils::RangedWeaponIDs);
	const auto rangedWeaponsEnd = std::end(ArenaItemUtils::RangedWeaponIDs);
	return std::find(rangedWeaponsBegin, rangedWeaponsEnd, weaponTypeID) != rangedWeaponsEnd;
}

int ArenaItemUtils::getPriceWithMaterial(int basePrice, int priceMultiplier)
{
	return std::max((basePrice * priceMultiplier) / 4, 1);
}

int ArenaItemUtils::getArmorClassMagicItemBasePrice(ArenaPlateMaterialID materialID, const ExeData &exeData)
{
	const Span<const uint16_t> materialPriceMultipliers = exeData.equipment.armorClassItemMaterialPriceMultipliers;
	return materialPriceMultipliers[materialID] * 50;
}

int ArenaItemUtils::getAttributeEnhancementMagicItemBasePrice(int baseItemID, int attributeID, const ExeData &exeData)
{
	const Span<const uint16_t> attributeItemBasePrices = exeData.equipment.enhancementItemBasePrices;
	const Span<const uint16_t> attributeEnhancementPrices = exeData.equipment.enhancementItemAttributePrices;
	return attributeItemBasePrices[baseItemID] + attributeEnhancementPrices[attributeID];
}

ArenaArmorMaterialType ArenaItemUtils::getRandomArmorMaterialType(Random &random)
{
	return static_cast<ArenaArmorMaterialType>(random.next(ARMOR_MATERIAL_TYPE_COUNT));
}

ArenaPlateMaterialID ArenaItemUtils::rollPlateMaterial(const ExeData &exeData, ArenaRandom &random)
{
	const Span<const uint8_t> materialChances = exeData.equipment.materialChances;
	DebugAssert(materialChances.getCount() == ArenaItemUtils::PlateMaterialCount);

	// Draw 1..100 and walk the cumulative material chances, at most 7 steps.
	const int roll = 1 + random.next(100);
	ArenaPlateMaterialID materialID = ArenaItemUtils::IronPlateMaterialID;
	while ((materialID < (ArenaItemUtils::PlateMaterialCount - 1)) && (roll >= materialChances[materialID]))
	{
		materialID++;
	}

	return materialID;
}
