#include "ArenaAnimUtils.h"
#include "ArenaEntityUtils.h"
#include "EntityAnimationLibrary.h"
#include "EntityDefinitionLibrary.h"
#include "../Assets/ArenaTypes.h"
#include "../Assets/ExeData.h"
#include "../Items/ArenaItemUtils.h"
#include "../Stats/CharacterClassLibrary.h"
#include "../World/ArenaClimateUtils.h"

#include "components/debug/Debug.h"

bool CreatureEntityDefinitionKey::operator==(const CreatureEntityDefinitionKey &other) const
{
	return this->creatureDefID == other.creatureDefID;
}

void CreatureEntityDefinitionKey::init(CreatureDefinitionID creatureDefID)
{
	this->creatureDefID = creatureDefID;
}

bool HumanEnemyEntityDefinitionKey::operator==(const HumanEnemyEntityDefinitionKey &other) const
{
	return (this->male == other.male) && (this->charClassDefID == other.charClassDefID);
}

void HumanEnemyEntityDefinitionKey::init(bool male, CharacterClassDefinitionID charClassDefID)
{
	this->male = male;
	this->charClassDefID = charClassDefID;
}

bool CitizenEntityDefinitionKey::operator==(const CitizenEntityDefinitionKey &other) const
{
	return (this->male == other.male) && (this->climateType == other.climateType);
}

void CitizenEntityDefinitionKey::init(bool male, ArenaClimateType climateType)
{
	this->male = male;
	this->climateType = climateType;
}

bool ContainerEntityDefinitionKey::operator==(const ContainerEntityDefinitionKey &other) const
{
	return this->isPlayerItemDropPile == other.isPlayerItemDropPile;
}

void ContainerEntityDefinitionKey::init(bool isPlayerItemDropPile)
{
	this->isPlayerItemDropPile = isPlayerItemDropPile;
}

bool VfxEntityDefinitionKey::operator==(const VfxEntityDefinitionKey &other) const
{
	return (this->type == other.type) && (this->index == other.index);
}

void VfxEntityDefinitionKey::init(VfxEntityAnimationType type, int index)
{
	this->type = type;
	this->index = index;
}

EntityDefinitionKey::EntityDefinitionKey()
{
	this->type = static_cast<EntityDefinitionKeyType>(-1);
}

bool EntityDefinitionKey::operator==(const EntityDefinitionKey &other) const
{
	if (this->type != other.type)
	{
		return false;
	}

	if (this->type == EntityDefinitionKeyType::Creature)
	{
		return this->creature == other.creature;
	}
	else if (this->type == EntityDefinitionKeyType::HumanEnemy)
	{
		return this->humanEnemy == other.humanEnemy;
	}
	else if (this->type == EntityDefinitionKeyType::Citizen)
	{
		return this->citizen == other.citizen;
	}
	else if (this->type == EntityDefinitionKeyType::Container)
	{
		return this->container == other.container;
	}
	else if (this->type == EntityDefinitionKeyType::Vfx)
	{
		return this->vfx == other.vfx;
	}
	else
	{
		DebugUnhandledReturnMsg(bool, std::to_string(static_cast<int>(this->type)));
	}
}

void EntityDefinitionKey::init(EntityDefinitionKeyType type)
{
	this->type = type;
}

void EntityDefinitionKey::initCreature(CreatureDefinitionID creatureDefID)
{
	this->init(EntityDefinitionKeyType::Creature);
	this->creature.init(creatureDefID);
}

void EntityDefinitionKey::initHumanEnemy(bool male, CharacterClassDefinitionID charClassDefID)
{
	this->init(EntityDefinitionKeyType::HumanEnemy);
	this->humanEnemy.init(male, charClassDefID);
}

void EntityDefinitionKey::initCitizen(bool male, ArenaClimateType climateType)
{
	this->init(EntityDefinitionKeyType::Citizen);
	this->citizen.init(male, climateType);
}

void EntityDefinitionKey::initContainer(bool isPlayerItemDropPile)
{
	this->init(EntityDefinitionKeyType::Container);
	this->container.init(isPlayerItemDropPile);
}

void EntityDefinitionKey::initVfx(VfxEntityAnimationType type, int index)
{
	this->init(EntityDefinitionKeyType::Vfx);
	this->vfx.init(type, index);
}

EntityDefinitionLibrary::Entry::Entry(EntityDefinitionKey &&key, EntityDefinition &&def)
	: key(std::move(key)), def(std::move(def)) { }

int EntityDefinitionLibrary::findDefIndex(const EntityDefinitionKey &key) const
{
	for (int i = 0; i < static_cast<int>(this->entries.size()); i++)
	{
		const Entry &entry = this->entries[i];
		if (entry.key == key)
		{
			return i;
		}
	}

	return NO_INDEX;
}

void EntityDefinitionLibrary::init(const ExeData &exeData, const CharacterClassLibrary &charClassLibrary, const EntityAnimationLibrary &entityAnimLibrary)
{
	// This init method assumes that all creatures, human enemies, and citizens are known
	// in advance of loading any levels, and any code that relies on those definitions can
	// assume that no others are added by a level.

	auto addCreatureDef = [this, &entityAnimLibrary](CreatureDefinitionID creatureDefID)
	{
		CreatureEntityAnimationKey animKey;
		animKey.init(creatureDefID);

		const EntityAnimationDefinitionID animDefID = entityAnimLibrary.getCreatureAnimDefID(animKey);
		EntityAnimationDefinition animDef = entityAnimLibrary.getDefinition(animDefID); // @todo: make const ref and give anim def ID to EntityDefinition instead

		EntityDefinitionKey key;
		key.initCreature(creatureDefID);

		EntityDefinition entityDef;
		entityDef.initEnemyCreature(creatureDefID, std::move(animDef));

		this->addDefinition(std::move(key), std::move(entityDef));
	};

	auto addHumanEnemyDef = [this, &entityAnimLibrary](bool male, CharacterClassDefinitionID charClassDefID)
	{
		const CharacterClassLibrary &charClassLibrary = CharacterClassLibrary::getInstance();
		const CharacterClassDefinition &charClassDef = charClassLibrary.getDefinition(charClassDefID);

		// Default is unarmed. Override animation uses their equipped inventory items.
		const ArenaHumanAnimationType humanAnimType = ArenaAnimUtils::getHumanAnimationType(charClassDef.originalClassIndex, nullptr, charClassLibrary);
		constexpr ArenaWeaponTypeID weaponTypeID = -1;

		HumanEnemyEntityAnimationKey animKey;
		animKey.init(humanAnimType, male, weaponTypeID);

		const EntityAnimationDefinitionID animDefID = entityAnimLibrary.getHumanEnemyAnimDefID(animKey);
		EntityAnimationDefinition animDef = entityAnimLibrary.getDefinition(animDefID); // @todo: make const ref and give anim def ID to EntityDefinition instead

		EntityDefinitionKey key;
		key.initHumanEnemy(male, charClassDefID);

		EntityDefinition entityDef;
		entityDef.initEnemyHuman(male, charClassDefID, std::move(animDef));

		this->addDefinition(std::move(key), std::move(entityDef));
	};

	auto addCitizenDef = [this, &entityAnimLibrary](ArenaClimateType climateType, bool male)
	{
		CitizenEntityAnimationKey animKey;
		animKey.init(male, climateType);

		const EntityAnimationDefinitionID animDefID = entityAnimLibrary.getCitizenAnimDefID(animKey);
		EntityAnimationDefinition animDef = entityAnimLibrary.getDefinition(animDefID); // @todo: make const ref and give anim def ID to EntityDefinition instead

		EntityDefinitionKey key;
		key.initCitizen(male, climateType);

		EntityDefinition entityDef;
		entityDef.initCitizen(male, climateType, std::move(animDef));

		this->addDefinition(std::move(key), std::move(entityDef));
	};

	auto addContainerDef = [this, &entityAnimLibrary](bool isPlayerItemDropPile)
	{
		ContainerEntityAnimationKey animKey;
		animKey.init(isPlayerItemDropPile);

		const EntityAnimationDefinitionID animDefID = entityAnimLibrary.getContainerAnimDefID(animKey);
		EntityAnimationDefinition animDef = entityAnimLibrary.getDefinition(animDefID); // @todo: make const ref and give anim def ID to EntityDefinition instead

		EntityDefinitionKey key;
		key.initContainer(isPlayerItemDropPile);

		EntityDefinition entityDef;
		const bool allowsLootGeneration = !isPlayerItemDropPile;
		entityDef.initContainerPile(allowsLootGeneration, std::move(animDef));

		this->addDefinition(std::move(key), std::move(entityDef));
	};

	auto addVfxDef = [this, &entityAnimLibrary](VfxEntityAnimationType type, int index)
	{
		VfxEntityAnimationKey animKey;
		switch (type)
		{
		case VfxEntityAnimationType::SpellProjectile:
			animKey.initSpellProjectile(index);
			break;
		case VfxEntityAnimationType::SpellExplosion:
			animKey.initSpellExplosion(index);
			break;
		case VfxEntityAnimationType::PhysicalHit:
			animKey.initPhysicalHit(index);
			break;
		case VfxEntityAnimationType::BowProjectile:
			animKey.initBowProjectile();
			break;
		default:
			DebugNotImplemented();
			break;
		}

		const EntityAnimationDefinitionID animDefID = entityAnimLibrary.getVfxAnimDefID(animKey);
		EntityAnimationDefinition animDef = entityAnimLibrary.getDefinition(animDefID); // @todo: make const ref and give anim def ID to EntityDefinition instead

		EntityDefinitionKey key;
		key.initVfx(type, index);

		EntityDefinition entityDef;
		entityDef.initVfx(type, index, std::move(animDef));

		this->addDefinition(std::move(key), std::move(entityDef));
	};

	// Iterate all creatures + final boss.
	for (int i = 0; i < ArenaEntityUtils::CreatureCount; i++)
	{
		addCreatureDef(i);
	}

	// Iterate all human enemies.
	const int charClassCount = charClassLibrary.getDefinitionCount();
	for (int i = 0; i < charClassCount; i++)
	{
		const CharacterClassDefinitionID charClassDefID = static_cast<CharacterClassDefinitionID>(i);
		addHumanEnemyDef(true, charClassDefID);
		addHumanEnemyDef(false, charClassDefID);
	}

	// Iterate all climate type + gender combinations for citizens.
	for (int i = 0; i < ArenaClimateUtils::getClimateTypeCount(); i++)
	{
		const ArenaClimateType climateType = ArenaClimateUtils::getClimateType(i);
		addCitizenDef(climateType, true);
		addCitizenDef(climateType, false);
	}

	// Add player item drop container.
	addContainerDef(true);

	// Iterate all projectiles and hit effects.
	const int spellTypeCount = EntityAnimationUtils::SPELL_TYPE_COUNT;
	const int physicalHitVfxCount = EntityAnimationUtils::PHYSICAL_HIT_VFX_COUNT;
	for (int i = 0; i < spellTypeCount; i++)
	{
		addVfxDef(VfxEntityAnimationType::SpellProjectile, i);
	}

	for (int i = 0; i < spellTypeCount; i++)
	{
		addVfxDef(VfxEntityAnimationType::SpellExplosion, i);
	}

	for (int i = 0; i < physicalHitVfxCount; i++)
	{
		addVfxDef(VfxEntityAnimationType::PhysicalHit, i);
	}

	addVfxDef(VfxEntityAnimationType::BowProjectile, 0);
}

int EntityDefinitionLibrary::getDefinitionCount() const
{
	return static_cast<int>(this->entries.size());
}

const EntityDefinition &EntityDefinitionLibrary::getDefinition(EntityDefID defID) const
{
	DebugAssertIndex(this->entries, defID);
	return this->entries[defID].def;
}

EntityDefID EntityDefinitionLibrary::findDefinitionIdIf(const EntityDefinitionPredicate &predicate) const
{
	for (int i = 0; i < this->getDefinitionCount(); i++)
	{
		const EntityDefinition &entry = this->getDefinition(i);
		if (predicate(entry))
		{
			return static_cast<EntityDefID>(i);
		}
	}

	return -1;
}

std::vector<EntityDefID> EntityDefinitionLibrary::findDefinitionIDsIf(const EntityDefinitionPredicate &predicate) const
{
	std::vector<EntityDefID> defIDs;

	for (int i = 0; i < this->getDefinitionCount(); i++)
	{
		const EntityDefinition &entry = this->getDefinition(i);
		if (predicate(entry))
		{
			defIDs.emplace_back(static_cast<EntityDefID>(i));
		}
	}

	return defIDs;
}

bool EntityDefinitionLibrary::tryGetDefinitionID(const EntityDefinitionKey &key, EntityDefID *outDefID) const
{
	const int index = this->findDefIndex(key);
	if (index != NO_INDEX)
	{
		*outDefID = static_cast<EntityDefID>(index);
		return true;
	}
	else
	{
		return false;
	}
}

EntityDefID EntityDefinitionLibrary::addDefinition(EntityDefinitionKey &&key, EntityDefinition &&def)
{
	EntityDefID existingDefID;
	if (this->tryGetDefinitionID(key, &existingDefID))
	{
		DebugLogWarning("Already added entity definition (" + std::to_string(existingDefID) + ").");
		return existingDefID;
	}

	this->entries.emplace_back(Entry(std::move(key), std::move(def)));
	return static_cast<EntityDefID>(this->entries.size()) - 1;
}

void EntityDefinitionLibrary::clear()
{
	this->entries.clear();
}
