#pragma once

#include <cstdint>

#include "../Assets/ArenaTypes.h"
#include "../Player/WeaponAnimation.h"
#include "../Spells/SpellDefinition.h"
#include "../Stats/PrimaryAttribute.h"
#include "../WorldMap/ProvinceLibrary.h"

#include "components/utilities/Enum.h"
#include "components/utilities/Span.h"

using ItemConditionDefinitionID = int;

struct ItemConditionDefinition
{
	char name[64]; // New, lightly used, etc.
	int current, max, degradeRate;

	ItemConditionDefinition();

	void init(const char *name, int current, int max, int degradeRate);
};

using ItemMaterialDefinitionID = int;

struct ItemMaterialDefinition
{
	char name[64]; // Iron, steel, etc.
	ArenaPlateMaterialID materialID;
	int bonus; // Used with plate armor class, shield armor class, and weapon damage.
	int chance;
	int priceMultiplier; // Used with original price logic.
	uint8_t paletteBaseIndex;

	ItemMaterialDefinition();

	void init(const char *name, ArenaPlateMaterialID materialID, int bonus, int chance, int priceMultiplier, uint8_t paletteBaseIndex);
};

struct AccessoryItemDefinition
{
	char name[64]; // "<Material> amulet, belt, etc." or "Amulet, belt, etc. of <attribute>"
	ArenaAccessoryTypeID typeID;
	char unidentifiedName[64]; // Amulet, belt, etc..
	ItemMaterialDefinitionID materialDefID;
	int basePrice;
	PrimaryAttributeID attributeID;
	int armorClass;

	void initAttribute(const char *name, ArenaAccessoryTypeID typeID, const char *unidentifiedName, ItemMaterialDefinitionID materialDefID, int basePrice, PrimaryAttributeID attributeID);
	void initArmor(const char *name, ArenaAccessoryTypeID typeID, const char *unidentifiedName, ItemMaterialDefinitionID materialDefID, int basePrice, int armorClass);

	bool isAttributeEnhancing() const;
};

static constexpr int ARMOR_MATERIAL_TYPE_COUNT = static_cast<int>(ArenaArmorMaterialType::Leather) + 1;

struct ArmorItemDefinition
{
	char name[64]; // Helmet, left pauldron, etc..
	ArenaArmorTypeID typeID;
	double weight;
	ArenaArmorMaterialType materialType;
	int armorClass;
	int basePrice;
	ItemMaterialDefinitionID materialDefID;

	void initLeather(const char *name, ArenaArmorTypeID typeID, double weight, int armorClass, int basePrice);
	void initChain(const char *name, ArenaArmorTypeID typeID, double weight, int armorClass, int basePrice);
	void initPlate(const char *name, ArenaArmorTypeID typeID, double weight, int armorClass, int basePrice, ItemMaterialDefinitionID materialDefID);
};

struct ConsumableItemDefinition
{
	char name[64]; // "Potion of <effect>", etc.
	ArenaConsumableTypeID typeID;
	int basePrice;
	char unidentifiedName[64];
	// @todo: effect def ID?

	void init(const char *name, ArenaConsumableTypeID typeID, int basePrice, const char *unidentifiedName);
};

struct GoldItemDefinition
{
	char nameSingular[64]; // ... gold piece (used with loot containers).
	char namePlural[64]; // Bag of ... gold (used with loot containers).

	void init(const char *nameSingular, const char *namePlural);
};

struct MiscItemDefinition
{
	char name[64]; // Book, key, staff piece, etc.
	ArenaMiscTypeID typeID;

	void init(const char *name, ArenaMiscTypeID typeID);
};

struct ShieldItemDefinition
{
	char name[64]; // Buckler, kite, etc.
	ArenaArmorTypeID armorTypeID; // Shield type ID + 7. The original game treats shields as armor.
	double weight;
	int armorClass;
	int basePrice;
	ItemMaterialDefinitionID materialDefID;

	void init(const char *name, ArenaArmorTypeID armorTypeID, double weight, int armorClass, int basePrice, ItemMaterialDefinitionID materialDefID);
};

struct TrinketItemDefinition
{
	char name[64]; // "Crystal, mark, etc. of <spell>"
	ArenaTrinketTypeID typeID;
	int basePrice;
	char unidentifiedName[64]; // Crystal, mark, etc.
	SpellID spellID;

	void init(const char *name, ArenaTrinketTypeID typeID, int basePrice, const char *unidentifiedName, SpellID spellID);
};

struct WeaponItemDefinition
{
	char name[64]; // Dagger, longsword, etc.
	ArenaWeaponTypeID typeID;
	double weight;
	int basePrice;
	int damageMin;
	int damageMax;
	int handCount;
	bool isRanged;
	ItemMaterialDefinitionID materialDefID;
	WeaponAnimationDefinitionID weaponAnimDefID;

	void initMelee(const char *name, ArenaWeaponTypeID typeID, double weight, int basePrice, int damageMin, int damageMax, int handCount, ItemMaterialDefinitionID materialDefID, WeaponAnimationDefinitionID weaponAnimDefID);
	void initRanged(const char *name, ArenaWeaponTypeID typeID, double weight, int basePrice, int damageMin, int damageMax, ItemMaterialDefinitionID materialDefID, WeaponAnimationDefinitionID weaponAnimDefID);
};

struct ArtifactItemDefinition
{
	char flavorText[1024];
	ProvinceDefinitionID provinceDefIDs[8];
	int provinceCount;

	ArtifactItemDefinition();

	void init(const char *flavorText, Span<const ProvinceDefinitionID> provinceDefIDs);
};

enum class ItemType
{
	Accessory = 1 << 0,
	Armor = 1 << 1,
	Consumable = 1 << 2,
	Gold = 1 << 3,
	Misc = 1 << 4,
	Shield = 1 << 5,
	Trinket = 1 << 6,
	Weapon = 1 << 7
};

AllowEnumFlags(ItemType);
using ItemTypeFlags = EnumFlags<ItemType>; // For random item picking from library.

using ItemDefinitionID = int;

struct ItemDefinition
{
	ItemType type;

	union
	{
		AccessoryItemDefinition accessory;
		ArmorItemDefinition armor;
		ConsumableItemDefinition consumable;
		GoldItemDefinition gold;
		MiscItemDefinition misc;
		ShieldItemDefinition shield;
		TrinketItemDefinition trinket;
		WeaponItemDefinition weapon;
	};

	bool isStackable;
	bool isEquippable;
	bool isArtifact;
	ArtifactItemDefinition artifact;

	ItemDefinition();

	void init(ItemType type);

	std::string getDisplayNameWithQty(int stackAmount) const;
	std::string getDisplayNameWithoutQty() const;
	double getWeight() const;
	int getGoldValue() const;
};
