#include "ArenaAnimUtils.h"
#include "EntityAnimationLibrary.h"
#include "EntityAnimationUtils.h"
#include "EntityDefinition.h"
#include "../Items/ArenaItemUtils.h"
#include "../Items/ItemDefinition.h"
#include "../Items/ItemInstance.h"
#include "../Items/ItemInventory.h"
#include "../Items/ItemLibrary.h"
#include "../Stats/CharacterClassLibrary.h"

HumanEnemyEntityAnimationKey EntityAnimationUtils::makeHumanEnemyAnimationKey(const EnemyEntityHumanDefinition &humanEnemyDef, const ItemInventory &inventory)
{
	const CharacterClassLibrary &charClassLibrary = CharacterClassLibrary::getInstance();
	const CharacterClassDefinition &charClassDef = charClassLibrary.getDefinition(humanEnemyDef.charClassDefID);
	const ArenaHumanAnimationType humanAnimType = ArenaAnimUtils::getHumanAnimationType(charClassDef.originalClassIndex, &inventory, charClassLibrary);

	ArenaWeaponTypeID equippedWeaponTypeID = ArenaItemUtils::FistsWeaponID;

	int equippedWeaponSlotIndex = -1;
	auto equippedWeaponPredicate = [](const ItemInstance &itemInst)
	{
		const ItemDefinition &itemDef = ItemLibrary::getInstance().getDefinition(itemInst.defID);
		return itemDef.type == ItemType::Weapon; // Entities don't have their items equipped. Just assume the first one.
	};

	if (inventory.findFirstValidSlotIf(equippedWeaponPredicate, &equippedWeaponSlotIndex))
	{
		const ItemDefinitionID equippedWeaponItemDefID = inventory.getSlot(equippedWeaponSlotIndex).defID;
		const WeaponItemDefinition &equippedWeaponDef = ItemLibrary::getInstance().getDefinition(equippedWeaponItemDefID).weapon;
		equippedWeaponTypeID = equippedWeaponDef.typeID;
	}

	HumanEnemyEntityAnimationKey key;
	key.init(humanAnimType, humanEnemyDef.male, equippedWeaponTypeID);
	return key;
}
