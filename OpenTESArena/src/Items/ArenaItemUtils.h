#pragma once

#include <iterator>

#include "../Assets/ArenaTypes.h"

class ArenaRandom;
class Random;

struct ExeData;

namespace ArenaItemUtils
{
	// Converts Arena weight units to kilograms.
	constexpr double KilogramsDivisor = 256.0;

	constexpr ArenaWeaponTypeID FistsWeaponID = -1;
	constexpr ArenaWeaponTypeID MeleeWeaponIDs[] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15 };
	constexpr ArenaWeaponTypeID RangedWeaponIDs[] = { 16, 17 };
	constexpr int MeleeWeaponCount = static_cast<int>(std::size(ArenaItemUtils::MeleeWeaponIDs));
	constexpr int RangedWeaponCount = static_cast<int>(std::size(ArenaItemUtils::RangedWeaponIDs));
	constexpr int TotalWeaponCount = MeleeWeaponCount + RangedWeaponCount;

	constexpr ArenaArmorTypeID ChestArmorTypeID = 0;
	constexpr ArenaArmorTypeID HandsArmorTypeID = 1;
	constexpr ArenaArmorTypeID LegsArmorTypeID = 2;
	constexpr ArenaArmorTypeID LeftShoulderArmorTypeID = 3;
	constexpr ArenaArmorTypeID RightShoulderArmorTypeID = 4;
	constexpr ArenaArmorTypeID HeadArmorTypeID = 5;
	constexpr ArenaArmorTypeID FeetArmorTypeID = 6;
	constexpr ArenaArmorTypeID ShieldArmorTypeIDs[] = { 7, 8, 9, 10 };
	constexpr ArenaArmorTypeID FirstShieldArmorTypeID = ShieldArmorTypeIDs[0];

	constexpr ArenaArmorTypeID ShieldCoverages_Buckler[] = { ChestArmorTypeID, HandsArmorTypeID };
	constexpr ArenaArmorTypeID ShieldCoverages_Round[] = { ChestArmorTypeID, HandsArmorTypeID, LeftShoulderArmorTypeID };
	constexpr ArenaArmorTypeID ShieldCoverages_Kite[] = { ChestArmorTypeID, HandsArmorTypeID, LegsArmorTypeID, LeftShoulderArmorTypeID };
	constexpr ArenaArmorTypeID ShieldCoverages_Tower[] = { ChestArmorTypeID, HandsArmorTypeID, LegsArmorTypeID, LeftShoulderArmorTypeID, HeadArmorTypeID };
	const Span<const ArenaArmorTypeID> ShieldCoverageLists[] = { ShieldCoverages_Buckler, ShieldCoverages_Round, ShieldCoverages_Kite, ShieldCoverages_Tower };

	constexpr int PlateMaterialCount = 8;
	constexpr ArenaPlateMaterialID IronPlateMaterialID = 0;

	constexpr int DoorKeyCount = 12;
	constexpr int InvalidDoorKeyID = -1;

	bool isFistsWeapon(ArenaWeaponTypeID weaponTypeID);
	bool isMeleeWeapon(ArenaWeaponTypeID weaponTypeID);
	bool isStaffWeapon(ArenaWeaponTypeID weaponTypeID);
	bool isSwordWeapon(ArenaWeaponTypeID weaponTypeID);
	bool isMaceWeapon(ArenaWeaponTypeID weaponTypeID);
	bool isAxeWeapon(ArenaWeaponTypeID weaponTypeID);
	bool isRangedWeapon(ArenaWeaponTypeID weaponTypeID);

	int getPriceWithMaterial(int basePrice, int priceMultiplier);

	int getArmorClassMagicItemBasePrice(ArenaPlateMaterialID materialID, const ExeData &exeData);
	int getAttributeEnhancementMagicItemBasePrice(int baseItemID, int attributeID, const ExeData &exeData);

	ArenaArmorMaterialType getRandomArmorMaterialType(Random &random);

	ArenaPlateMaterialID rollPlateMaterial(const ExeData &exeData, ArenaRandom &random);
}
