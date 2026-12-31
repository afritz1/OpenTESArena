#include <algorithm>

#include "ArenaEncounterUtils.h"
#include "ArenaEntityUtils.h"
#include "EntityChunkManager.h"
#include "EntityDefinition.h"
#include "EntityDefinitionLibrary.h"
#include "EntityUtils.h"
#include "../Assets/BinaryAssetLibrary.h"
#include "../Items/ArenaItemUtils.h"
#include "../Items/ItemLibrary.h"
#include "../Items/ItemMaterialLibrary.h"
#include "../Math/Random.h"
#include "../Rendering/ArenaRenderUtils.h"
#include "../Stats/CharacterClassDefinition.h"
#include "../Stats/CharacterClassLibrary.h"
#include "../World/ChunkUtils.h"

#include "components/debug/Debug.h"

bool EntityUtils::isDynamicEntity(EntityDefinitionType defType)
{
	switch (defType)
	{
	case EntityDefinitionType::StaticNPC:
	case EntityDefinitionType::Item:
	case EntityDefinitionType::Container:
	case EntityDefinitionType::Transition:
	case EntityDefinitionType::Decoration:
		return false;
	case EntityDefinitionType::Enemy:
	case EntityDefinitionType::Citizen:
	case EntityDefinitionType::Vfx:
	case EntityDefinitionType::Vehicle:
		return true;
	default:
		DebugUnhandledReturnMsg(bool, std::to_string(static_cast<int>(defType)));
	}
}

std::string EntityUtils::defTypeToString(const EntityDefinition &entityDef)
{
	const EntityDefinitionType type = entityDef.type;

	switch (type)
	{
	case EntityDefinitionType::Citizen:
		return "Citizen";
	case EntityDefinitionType::Container:		
	{
		const ContainerEntityDefinitionType containerType = entityDef.container.type;
		switch (containerType)
		{
		case ContainerEntityDefinitionType::Holder:
			return std::string("Holder") + (entityDef.container.holder.locked ? " Locked" : " Unlocked");
		case ContainerEntityDefinitionType::Pile:
			return "Pile";
		default:
			DebugUnhandledReturnMsg(std::string, std::to_string(static_cast<int>(containerType)));
		}
	}
	case EntityDefinitionType::Decoration:
		return "Decoration";
	case EntityDefinitionType::Enemy:
		return "Enemy";
	case EntityDefinitionType::Item:
	{
		const ItemEntityDefinitionType itemType = entityDef.item.type;
		switch (itemType)
		{
		case ItemEntityDefinitionType::Key:
			return "Key";
		case ItemEntityDefinitionType::QuestItem:
			return "Quest Item";
		default:
			DebugUnhandledReturnMsg(std::string, std::to_string(static_cast<int>(itemType)));
		}
	}
	case EntityDefinitionType::StaticNPC:
		return "StaticNPC";
	case EntityDefinitionType::Transition:
		return "Transition";
	case EntityDefinitionType::Vehicle:
		return "Vehicle";
	default:
		DebugUnhandledReturnMsg(std::string, std::to_string(static_cast<int>(type)));
	}
}

bool EntityUtils::isLevelDependentDef(EntityDefID defID,
	const EntityDefinitionLibrary &entityDefLibrary)
{
	return (defID >= 0) && (defID < entityDefLibrary.getDefinitionCount());
}

bool EntityUtils::isHumanEnemy(const EntityDefinition &entityDef)
{
	return (entityDef.type == EntityDefinitionType::Enemy) && (entityDef.enemy.type == EnemyEntityDefinitionType::Human);
}

bool EntityUtils::isStreetlight(const EntityDefinition &entityDef)
{
	return (entityDef.type == EntityDefinitionType::Decoration) && entityDef.decoration.hasStreetlightLogic;
}

bool EntityUtils::isGhost(const EntityDefinition &entityDef)
{
	if (entityDef.type != EntityDefinitionType::Enemy)
	{
		return false;
	}

	const EnemyEntityDefinition &enemyDef = entityDef.enemy;
	if (enemyDef.type != EnemyEntityDefinitionType::Creature)
	{
		return false;
	}

	const CreatureDefinitionLibrary &creatureDefLibrary = CreatureDefinitionLibrary::getInstance();
	const CreatureDefinition &creatureDef = creatureDefLibrary.getDefinition(enemyDef.creatureDefID);
	return creatureDef.ghost;
}

bool EntityUtils::isPuddle(const EntityDefinition &entityDef)
{
	if (entityDef.type != EntityDefinitionType::Decoration)
	{
		return false;
	}

	const DecorationEntityDefinition &decoration = entityDef.decoration;
	return decoration.hasPuddleShader;
}

bool EntityUtils::isSceneManagedResource(EntityDefinitionType entityDefType)
{
	switch (entityDefType)
	{
	case EntityDefinitionType::Enemy:
	case EntityDefinitionType::Citizen:
	case EntityDefinitionType::StaticNPC:
	case EntityDefinitionType::Item:
	case EntityDefinitionType::Container:
	case EntityDefinitionType::Transition:
	case EntityDefinitionType::Vehicle:
	case EntityDefinitionType::Decoration:
		return true;
	case EntityDefinitionType::Vfx:
		return false;
	default:
		DebugUnhandledReturnMsg(bool, std::to_string(static_cast<int>(entityDefType)));
	}
}

int EntityUtils::getYOffset(const EntityDefinition &entityDef)
{
	const EntityDefinitionType type = entityDef.type;
	const bool isEnemy = type == EntityDefinitionType::Enemy;
	const bool isItem = type == EntityDefinitionType::Item;
	const bool isVehicle = type == EntityDefinitionType::Vehicle;
	const bool isDecoration = type == EntityDefinitionType::Decoration;
	if (!isEnemy && !isItem && !isVehicle && !isDecoration)
	{
		return 0;
	}

	if (isEnemy)
	{
		const EnemyEntityDefinition &enemyDef = entityDef.enemy;
		if (enemyDef.type != EnemyEntityDefinitionType::Creature)
		{
			return 0;
		}

		const CreatureDefinitionLibrary &creatureDefLibrary = CreatureDefinitionLibrary::getInstance();
		const CreatureDefinition &creatureDef = creatureDefLibrary.getDefinition(enemyDef.creatureDefID);
		return creatureDef.yOffset;
	}
	else if (isItem)
	{
		const ItemEntityDefinition &itemDef = entityDef.item;
		if (itemDef.type == ItemEntityDefinitionType::Key)
		{
			return 0;
		}

		const ItemEntityDefinition::QuestItemDefinition &questItemDef = itemDef.questItem;
		return questItemDef.yOffset;
	}
	else if (isVehicle)
	{
		const VehicleEntityDefinition &vehicleDef = entityDef.vehicle;
		return vehicleDef.yOffset;
	}
	else
	{
		const DecorationEntityDefinition &decorationDef = entityDef.decoration;
		return decorationDef.yOffset;
	}
}

bool EntityUtils::hasCollision(const EntityDefinition &entityDef)
{
	const EntityDefinitionType entityType = entityDef.type;
	switch (entityType)
	{
	case EntityDefinitionType::Enemy:
	case EntityDefinitionType::StaticNPC:
		return true;
	case EntityDefinitionType::Citizen:
	case EntityDefinitionType::Container:
	case EntityDefinitionType::Item:
	case EntityDefinitionType::Transition:
	case EntityDefinitionType::Vehicle:
		return false;
	case EntityDefinitionType::Decoration:
		return entityDef.decoration.collider;
	default:
		DebugUnhandledReturnMsg(bool, std::to_string(static_cast<int>(entityType)));
	}
}

bool EntityUtils::canDie(const EntityDefinition &entityDef)
{
	const EntityDefinitionType entityType = entityDef.type;
	switch (entityType)
	{
	case EntityDefinitionType::Enemy:
	case EntityDefinitionType::Citizen:
		return true;
	case EntityDefinitionType::StaticNPC:
	case EntityDefinitionType::Item:
	case EntityDefinitionType::Container:
	case EntityDefinitionType::Vfx:
	case EntityDefinitionType::Transition:
	case EntityDefinitionType::Vehicle:
	case EntityDefinitionType::Decoration:
		return false;
	default:
		DebugUnhandledReturnMsg(bool, std::to_string(static_cast<int>(entityType)));
	}
}

bool EntityUtils::leavesCorpse(const EntityDefinition &entityDef)
{
	const EntityDefinitionType entityType = entityDef.type;
	switch (entityType)
	{
	case EntityDefinitionType::Enemy:
	{
		const EnemyEntityDefinition &enemyDef = entityDef.enemy;
		const EnemyEntityDefinitionType enemyDefType = enemyDef.type;
		if (enemyDefType == EnemyEntityDefinitionType::Human)
		{
			return true;
		}
		else if (enemyDefType == EnemyEntityDefinitionType::Creature)
		{
			const CreatureDefinitionLibrary &creatureDefLibrary = CreatureDefinitionLibrary::getInstance();
			const CreatureDefinition &creatureDef = creatureDefLibrary.getDefinition(enemyDef.creatureDefID);
			return creatureDef.hasCorpse;
		}
		else
		{
			DebugUnhandledReturnMsg(bool, std::to_string(static_cast<int>(enemyDefType)));
		}
	}		
	case EntityDefinitionType::Citizen:
	case EntityDefinitionType::StaticNPC:
	case EntityDefinitionType::Item:
	case EntityDefinitionType::Container:
	case EntityDefinitionType::Transition:
	case EntityDefinitionType::Vehicle:
	case EntityDefinitionType::Decoration:
		return false;
	default:
		DebugUnhandledReturnMsg(bool, std::to_string(static_cast<int>(entityType)));
	}
}

std::optional<double> EntityUtils::tryGetLightRadius(const EntityDefinition &entityDef)
{
	constexpr double lightUnitsRatio = MIFUtils::ARENA_UNITS / 100.0;

	const EntityDefinitionType entityDefType = entityDef.type;
	switch (entityDefType)
	{
	case EntityDefinitionType::Item:
	{
		const ItemEntityDefinition &itemDef = entityDef.item;
		if (itemDef.type == ItemEntityDefinitionType::QuestItem)
		{
			const ItemEntityDefinition::QuestItemDefinition &questItemDef = itemDef.questItem;
			const bool isStaffPiece = questItemDef.yOffset != 0; // @todo: maybe ask "is main quest item"?
			if (isStaffPiece)
			{
				return 2.0 * lightUnitsRatio; // @todo this should take the .INF value properly
			}			
		}

		break;
	}
	case EntityDefinitionType::Vfx:
	{
		const VfxEntityDefinition &vfxDef = entityDef.vfx;
		const bool vfxHasLight = (vfxDef.type == VfxEntityAnimationType::SpellProjectile) || (vfxDef.type == VfxEntityAnimationType::SpellExplosion);
		if (vfxHasLight)
		{
			return ArenaRenderUtils::SPELL_LIGHT_RADIUS;
		}

		break;
	}
	case EntityDefinitionType::Decoration:
	{
		const DecorationEntityDefinition &decorationDef = entityDef.decoration;
		if (decorationDef.hasStreetlightLogic)
		{
			return ArenaRenderUtils::STREETLIGHT_LIGHT_RADIUS;
		}
		else if (decorationDef.lightIntensity > 0)
		{
			return static_cast<double>(decorationDef.lightIntensity) * lightUnitsRatio;
		}

		break;
	}
	default:
		return std::nullopt;
	}

	return std::nullopt;
}

void EntityUtils::getAnimationMaxDims(const EntityAnimationDefinition &animDef, double *outMaxWidth, double *outMaxHeight)
{
	double maxAnimWidth = 0.0;
	double maxAnimHeight = 0.0;

	for (int i = 0; i < animDef.keyframeCount; i++)
	{
		const EntityAnimationDefinitionKeyframe &keyframe = animDef.keyframes[i];
		maxAnimWidth = std::max(maxAnimWidth, keyframe.width);
		maxAnimHeight = std::max(maxAnimHeight, keyframe.height);
	}

	*outMaxWidth = maxAnimWidth;
	*outMaxHeight = maxAnimHeight;
}

bool EntityUtils::tryGetDisplayName(const EntityDefinition &entityDef, const CharacterClassLibrary &charClassLibrary, std::string *outName)
{
	const EntityDefinitionType type = entityDef.type;
	const bool isEnemy = type == EntityDefinitionType::Enemy;
	if (!isEnemy)
	{
		return false;
	}

	const EnemyEntityDefinition &enemyDef = entityDef.enemy;
	const EnemyEntityDefinitionType enemyType = enemyDef.type;
	if (enemyType == EnemyEntityDefinitionType::Creature)
	{
		const CreatureDefinitionLibrary &creatureDefLibrary = CreatureDefinitionLibrary::getInstance();
		const CreatureDefinition &creatureDef = creatureDefLibrary.getDefinition(enemyDef.creatureDefID);
		*outName = creatureDef.name;
	}
	else if (enemyType == EnemyEntityDefinitionType::Human)
	{
		const EnemyEntityHumanDefinition &humanDef = enemyDef.human;
		const CharacterClassDefinition &charClassDef = charClassLibrary.getDefinition(humanDef.charClassDefID);
		*outName = charClassDef.name;
	}
	else
	{
		DebugNotImplementedMsg(std::to_string(static_cast<int>(enemyType)));
	}

	return true;
}

double EntityUtils::nextCreatureSoundWaitSeconds(Random &random)
{
	// Arbitrary amount of time.
	return 2.75 + (random.nextReal() * 4.50);
}

void EntityUtils::populateCreatureInventory(CreatureDefinitionID creatureDefID, ArenaRandom &arenaRandom, ItemInventory &inventory)
{
	const ItemLibrary &itemLibrary = ItemLibrary::getInstance();
	const ExeData &exeData = BinaryAssetLibrary::getInstance().getExeData();

	const CreatureDefinitionLibrary &creatureDefLibrary = CreatureDefinitionLibrary::getInstance();
	const CreatureDefinition &creatureDef = creatureDefLibrary.getDefinition(creatureDefID);
	const int combatLevel = creatureDef.level;

	// Creatures have chances to have items added to their inventory according to their lootChances value.
	if (ArenaEntityUtils::rollCreatureHasMagicItem(combatLevel, creatureDef.lootChances, arenaRandom))
	{
		int magicItemID;
		ItemMaterialDefinitionID materialID;
		PrimaryAttributeID attributeID;
		bool isPotion;
		SpellID spellID;
		ArenaEntityUtils::rollCreatureMagicItem(combatLevel, exeData, arenaRandom, &magicItemID, &isPotion, &materialID, &attributeID, &spellID);

		ItemDefinitionID magicItemDefID = -1;
		if (isPotion)
		{
			magicItemDefID = itemLibrary.getFirstDefinitionIndexIf(
				[magicItemID](const ItemDefinition &itemDef)
			{
				return (itemDef.type == ItemType::Consumable) && (itemDef.consumable.typeID == magicItemID);
			});
		}
		else if (spellID != -1)
		{
			// @todo: Get number of spell charges from helper function.
			magicItemDefID = itemLibrary.getFirstDefinitionIndexIf(
				[magicItemID, spellID](const ItemDefinition &itemDef)
			{
				return (itemDef.type == ItemType::Trinket) && (itemDef.trinket.typeID == magicItemID) && (itemDef.trinket.spellID == spellID);
			});
		}
		else if (attributeID != -1)
		{
			magicItemDefID = itemLibrary.getFirstDefinitionIndexIf(
				[magicItemID, attributeID](const ItemDefinition &itemDef)
			{
				return (itemDef.type == ItemType::Accessory) && (itemDef.accessory.typeID == magicItemID) && (itemDef.accessory.attributeID == attributeID);
			});
		}
		else if (materialID != -1)
		{
			magicItemDefID = itemLibrary.getFirstDefinitionIndexIf(
				[magicItemID, materialID](const ItemDefinition &itemDef)
			{
				return (itemDef.type == ItemType::Accessory) && (itemDef.accessory.typeID == magicItemID) && (itemDef.accessory.materialDefID == materialID);
			});
		}

		if (magicItemDefID != -1)
		{
			inventory.insert(magicItemDefID);
		}
	}

	if (ArenaEntityUtils::rollCreatureHasNonMagicWeaponOrArmor(creatureDef.lootChances, arenaRandom))
	{
		int weaponOrArmorID;
		bool isArmor;
		ArenaArmorMaterialType armorMaterialType;
		ArenaEntityUtils::rollCreatureNonMagicWeaponOrArmor(combatLevel, exeData, arenaRandom, &weaponOrArmorID, &isArmor, &armorMaterialType);
		// @todo: Get condition percentage from helper function
		const ItemMaterialDefinitionID plateMaterialDefID = ItemMaterialLibrary::getInstance().findDefinitionByOriginalID(ArenaItemUtils::rollPlateMaterial(exeData, arenaRandom));

		ItemDefinitionID nonMagicItemDefID = -1;
		if (isArmor)
		{
			nonMagicItemDefID = itemLibrary.getFirstDefinitionIndexIf(
				[weaponOrArmorID, armorMaterialType, plateMaterialDefID](const ItemDefinition &itemDef)
			{
				if (itemDef.type == ItemType::Armor)
				{
					const ArmorItemDefinition &armorItemDef = itemDef.armor;
					if ((armorItemDef.typeID != weaponOrArmorID) || (armorItemDef.materialType != armorMaterialType))
					{
						return false;
					}

					if (armorMaterialType == ArenaArmorMaterialType::Plate)
					{
						return armorItemDef.materialDefID == plateMaterialDefID;
					}

					return true;
				}
				else if (itemDef.type == ItemType::Shield)
				{
					const ShieldItemDefinition &shieldItemDef = itemDef.shield;
					return (shieldItemDef.armorTypeID == weaponOrArmorID) && (shieldItemDef.materialDefID == plateMaterialDefID);
				}
				else
				{
					return false;
				}
			});
		}
		else
		{
			nonMagicItemDefID = itemLibrary.getFirstDefinitionIndexIf(
				[weaponOrArmorID, plateMaterialDefID](const ItemDefinition &itemDef)
			{
				return (itemDef.type == ItemType::Weapon) && (itemDef.weapon.typeID == weaponOrArmorID) && (itemDef.weapon.materialDefID == plateMaterialDefID);
			});
		}

		if (nonMagicItemDefID != -1)
		{
			inventory.insert(nonMagicItemDefID);
		}
	}

	if (ArenaEntityUtils::rollCreatureHasMagicWeaponOrArmor(combatLevel, creatureDef.lootChances, arenaRandom))
	{
		const std::vector<ItemDefinitionID> magicItemDefIDs = itemLibrary.getDefinitionIDsIf(
			[](const ItemDefinition &itemDef)
		{
			// @todo get one that's actually magic
			return ItemTypeFlags(itemDef.type).any(ItemType::Weapon | ItemType::Armor | ItemType::Shield);
		});

		const ItemDefinitionID itemDefID = arenaRandom.nextElement(magicItemDefIDs);
		inventory.insert(itemDefID);
	}
}

void EntityUtils::populateHumanEnemyInventory(CharacterClassDefinitionID charClassDefID, int combatLevel, ArenaRandom &arenaRandom, ItemInventory &inventory)
{
	const ItemLibrary &itemLibrary = ItemLibrary::getInstance();
	const ExeData &exeData = BinaryAssetLibrary::getInstance().getExeData();
	const CharacterClassLibrary &charClassLibrary = CharacterClassLibrary::getInstance();
	const CharacterClassDefinition &humanEnemyCharClassDef = charClassLibrary.getDefinition(charClassDefID);

	const ItemDefinitionID goldItemDefID = itemLibrary.getGoldDefinitionID();
	const int goldAmount = ArenaEntityUtils::getHumanEnemyGold(charClassDefID, exeData, arenaRandom);
	if (goldAmount > 0)
	{
		inventory.insert(goldItemDefID, goldAmount);
	}

	std::array<ArenaArmorTypeID, 7> armorIDs;
	armorIDs.fill(-1);
	ArenaArmorMaterialType armorMaterialType;
	ArenaEntityUtils::rollHumanEnemyArmor(humanEnemyCharClassDef.originalClassIndex, combatLevel, exeData, arenaRandom, armorIDs, &armorMaterialType);
	const ItemMaterialDefinitionID ironPlateMaterialDefID = ItemMaterialLibrary::getInstance().findDefinitionByOriginalID(ArenaItemUtils::IronPlateMaterialID);

	for (const ArenaArmorTypeID armorID : armorIDs)
	{
		const ItemDefinitionID armorItemDefID = itemLibrary.getFirstDefinitionIndexIf(
			[armorID, armorMaterialType, ironPlateMaterialDefID](const ItemDefinition &itemDef)
		{
			if (itemDef.type != ItemType::Armor)
			{
				return false;
			}

			const ArmorItemDefinition &armorItemDef = itemDef.armor;
			if ((armorItemDef.typeID != armorID) || (armorItemDef.materialType != armorMaterialType))
			{
				return false;
			}

			if (armorMaterialType == ArenaArmorMaterialType::Plate)
			{
				return armorItemDef.materialDefID == ironPlateMaterialDefID;
			}

			return true;
		});

		if (armorItemDefID != -1)
		{
			inventory.insert(armorItemDefID);
		}
	}

	ArenaWeaponTypeID weaponID = -1;
	ArenaEntityUtils::rollHumanEnemyWeapon(humanEnemyCharClassDef.originalClassIndex, exeData, arenaRandom, &weaponID);

	const ItemDefinitionID weaponItemDefID = itemLibrary.getFirstDefinitionIndexIf(
		[weaponID, ironPlateMaterialDefID](const ItemDefinition &itemDef)
	{
		return (itemDef.type == ItemType::Weapon) && (itemDef.weapon.typeID == weaponID) && (itemDef.weapon.materialDefID == ironPlateMaterialDefID);
	});

	if (weaponItemDefID != -1)
	{
		inventory.insert(weaponItemDefID);
	}

	ArenaArmorTypeID shieldID = -1;
	ArenaEntityUtils::rollHumanEnemyShield(humanEnemyCharClassDef.originalClassIndex, exeData, arenaRandom, weaponID, &shieldID);

	const ItemDefinitionID shieldItemDefID = itemLibrary.getFirstDefinitionIndexIf(
		[shieldID, ironPlateMaterialDefID](const ItemDefinition &itemDef)
	{
		return (itemDef.type == ItemType::Shield) && (itemDef.shield.armorTypeID == shieldID) && (itemDef.shield.materialDefID == ironPlateMaterialDefID);
	});

	if (shieldItemDefID != -1)
	{
		inventory.insert(shieldItemDefID);
	}
}

void EntityUtils::populateGuardInventory(int guardType, ArenaRandom &arenaRandom, ItemInventory &inventory)
{
	const ItemLibrary &itemLibrary = ItemLibrary::getInstance();
	const ExeData &exeData = BinaryAssetLibrary::getInstance().getExeData();

	std::array<ArenaArmorTypeID, 4> armorIDs;
	armorIDs.fill(-1);
	ArenaArmorMaterialType armorMaterialType;
	ArenaEncounterUtils::rollGuardArmor(guardType, exeData, arenaRandom, armorIDs, &armorMaterialType);
	const ItemMaterialDefinitionID ironPlateMaterialDefID = ItemMaterialLibrary::getInstance().findDefinitionByOriginalID(ArenaItemUtils::IronPlateMaterialID);

	for (const ArenaArmorTypeID armorID : armorIDs)
	{
		const ItemDefinitionID armorItemDefID = itemLibrary.getFirstDefinitionIndexIf(
			[armorID, armorMaterialType, ironPlateMaterialDefID](const ItemDefinition &itemDef)
		{
			if (itemDef.type != ItemType::Armor)
			{
				return false;
			}

			const ArmorItemDefinition &armorItemDef = itemDef.armor;
			if ((armorItemDef.typeID != armorID) || (armorItemDef.materialType != armorMaterialType))
			{
				return false;
			}

			if (armorMaterialType == ArenaArmorMaterialType::Plate)
			{
				return armorItemDef.materialDefID == ironPlateMaterialDefID;
			}

			return true;
		});

		if (armorItemDefID != -1)
		{
			inventory.insert(armorItemDefID);
		}
	}

	const ArenaWeaponTypeID weaponID = ArenaEncounterUtils::rollGuardWeapon(exeData, arenaRandom);

	const ItemDefinitionID weaponItemDefID = itemLibrary.getFirstDefinitionIndexIf(
		[weaponID, ironPlateMaterialDefID](const ItemDefinition &itemDef)
	{
		return (itemDef.type == ItemType::Weapon) && (itemDef.weapon.typeID == weaponID) && (itemDef.weapon.materialDefID == ironPlateMaterialDefID);
	});

	if (weaponItemDefID != -1)
	{
		inventory.insert(weaponItemDefID);
	}

	const ArenaArmorTypeID shieldID = ArenaEncounterUtils::rollGuardShield(guardType, exeData, arenaRandom);

	const ItemDefinitionID shieldItemDefID = itemLibrary.getFirstDefinitionIndexIf(
		[shieldID, ironPlateMaterialDefID](const ItemDefinition &itemDef)
	{
		return (itemDef.type == ItemType::Shield) && (itemDef.shield.armorTypeID == shieldID) && (itemDef.shield.materialDefID == ironPlateMaterialDefID);
	});

	if (shieldItemDefID != -1)
	{
		inventory.insert(shieldItemDefID);
	}
}

void EntityUtils::populateLootInventory(const EntityDefinition &entityDef, ArenaInteriorType interiorType, ArenaCityType cityType, int interiorLevelIndex,
	ArenaRandom &arenaRandom, ItemInventory &inventory)
{
	if ((entityDef.type == EntityDefinitionType::Container) && (entityDef.container.type == ContainerEntityDefinitionType::Pile))
	{
		// Disable loot generation for player dropped item container.
		if (!entityDef.container.pile.allowsLootGeneration)
		{
			return;
		}
	}

	const ItemLibrary &itemLibrary = ItemLibrary::getInstance();
	const ExeData &exeData = BinaryAssetLibrary::getInstance().getExeData();

	// Decide which loot slots get populated.
	const int lootValuesIndex = ArenaEntityUtils::getLootValuesIndex(interiorType);
	const ArenaValidLootSlots validLootSlots = ArenaEntityUtils::rollPopulatedLootSlots(lootValuesIndex, exeData, arenaRandom);

	for (int i = 0; i < ArenaValidLootSlots::COUNT; i++)
	{
		if (!validLootSlots.slots[i])
		{
			continue;
		}

		if (i == 0)
		{
			// The first possible item is gold
			const int goldAmount = ArenaEntityUtils::rollLootGoldAmount(lootValuesIndex, exeData, arenaRandom, cityType, interiorLevelIndex);
			const ItemDefinitionID goldItemDefID = itemLibrary.getGoldDefinitionID();
			inventory.insert(goldItemDefID, goldAmount);
		}
		else if (i == 1)
		{
			// The second possible item is a magic item
			int magicItemID;
			bool isPotion;
			ItemMaterialDefinitionID materialID;
			PrimaryAttributeID attributeID;
			SpellID spellID;
			ArenaEntityUtils::rollLootMagicItem(lootValuesIndex, cityType, interiorLevelIndex, exeData, arenaRandom, &magicItemID, &isPotion, &materialID, &attributeID, &spellID);

			ItemDefinitionID magicItemDefID = -1;
			if (isPotion)
			{
				magicItemDefID = itemLibrary.getFirstDefinitionIndexIf(
					[magicItemID](const ItemDefinition &itemDef)
				{
					return (itemDef.type == ItemType::Consumable) && (itemDef.consumable.typeID == magicItemID);
				});
			}
			else if (spellID != -1)
			{
				// @todo: Get number of spell charges from helper function.
				magicItemDefID = itemLibrary.getFirstDefinitionIndexIf(
					[magicItemID, spellID](const ItemDefinition &itemDef)
				{
					return (itemDef.type == ItemType::Trinket) && (itemDef.trinket.typeID == magicItemID) && (itemDef.trinket.spellID == spellID);
				});
			}
			else if (attributeID != -1)
			{
				magicItemDefID = itemLibrary.getFirstDefinitionIndexIf(
					[magicItemID, attributeID](const ItemDefinition &itemDef)
				{
					return (itemDef.type == ItemType::Accessory) && (itemDef.accessory.typeID == magicItemID) && (itemDef.accessory.attributeID == attributeID);
				});
			}
			else if (materialID != -1)
			{
				magicItemDefID = itemLibrary.getFirstDefinitionIndexIf(
					[magicItemID, materialID](const ItemDefinition &itemDef)
				{
					return (itemDef.type == ItemType::Accessory) && (itemDef.accessory.typeID == magicItemID) && (itemDef.accessory.materialDefID == materialID);
				});
			}

			if (magicItemDefID != -1)
			{
				inventory.insert(magicItemDefID);
			}
		}
		else if (i == 2)
		{
			// The third possible item is a non-magic weapon or armor
			int weaponOrArmorID;
			bool isArmor;
			ArenaArmorMaterialType armorMaterialType;
			ArenaEntityUtils::rollLootNonMagicWeaponOrArmor(exeData, arenaRandom, &weaponOrArmorID, &isArmor, &armorMaterialType);
			// @todo: Get condition percentage from helper function
			const ItemMaterialDefinitionID plateMaterialDefID = ItemMaterialLibrary::getInstance().findDefinitionByOriginalID(ArenaItemUtils::rollPlateMaterial(exeData, arenaRandom));

			ItemDefinitionID nonMagicItemDefID = -1;
			if (isArmor)
			{
				nonMagicItemDefID = itemLibrary.getFirstDefinitionIndexIf(
					[weaponOrArmorID, armorMaterialType, plateMaterialDefID](const ItemDefinition &itemDef)
				{
					if (itemDef.type == ItemType::Armor)
					{
						const ArmorItemDefinition &armorItemDef = itemDef.armor;
						if ((armorItemDef.typeID != weaponOrArmorID) || (armorItemDef.materialType != armorMaterialType))
						{
							return false;
						}

						if (armorMaterialType == ArenaArmorMaterialType::Plate)
						{
							return armorItemDef.materialDefID == plateMaterialDefID;
						}

						return true;
					}
					else if (itemDef.type == ItemType::Shield)
					{
						const ShieldItemDefinition &shieldItemDef = itemDef.shield;
						return (shieldItemDef.armorTypeID == weaponOrArmorID) && (shieldItemDef.materialDefID == plateMaterialDefID);
					}
					else
					{
						return false;
					}
				});
			}
			else
			{
				nonMagicItemDefID = itemLibrary.getFirstDefinitionIndexIf(
					[weaponOrArmorID, plateMaterialDefID](const ItemDefinition &itemDef)
				{
					return (itemDef.type == ItemType::Weapon) && (itemDef.weapon.typeID == weaponOrArmorID) && (itemDef.weapon.materialDefID == plateMaterialDefID);
				});
			}

			if (nonMagicItemDefID != -1)
			{
				inventory.insert(nonMagicItemDefID);
			}
		}
		else if (i == 3)
		{
			// The fourth possible item is a magic weapon or armor
			// @todo: Get item and condition percentage from helper functions
			const std::vector<ItemDefinitionID> magicItemDefIDs = itemLibrary.getDefinitionIDsIf(
				[](const ItemDefinition &itemDef)
			{
				return ItemTypeFlags(itemDef.type).any(ItemType::Weapon | ItemType::Armor | ItemType::Shield);
			});

			const ItemDefinitionID magicItemDefID = arenaRandom.nextElement(magicItemDefIDs);
			inventory.insert(magicItemDefID);
		}
	}
}
