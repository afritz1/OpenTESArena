#pragma once

#include <unordered_map>
#include <vector>

#include "EntityAnimationDefinition.h"
#include "EntityDefinition.h"
#include "../Assets/ArenaTypes.h"

#include "components/utilities/Singleton.h"

class BinaryAssetLibrary;
class CharacterClassLibrary;
class TextureManager;

struct ExeData;

struct CreatureEntityAnimationKey
{
	CreatureDefinitionID creatureDefID;

	CreatureEntityAnimationKey();

	void init(CreatureDefinitionID creatureDefID);
};

struct HumanEnemyEntityAnimationKey
{
	ArenaHumanAnimationType humanAnimType;
	bool male;
	ArenaWeaponTypeID weaponTypeID; // -1 if unarmed.

	HumanEnemyEntityAnimationKey();

	void init(ArenaHumanAnimationType humanAnimType, bool male, ArenaWeaponTypeID weaponTypeID);
};

struct CitizenEntityAnimationKey
{
	bool male;
	ArenaClimateType climateType;

	CitizenEntityAnimationKey();

	void init(bool male, ArenaClimateType climateType);
};

struct ContainerEntityAnimationKey
{
	bool isPlayerItemDropPile;

	ContainerEntityAnimationKey();

	void init(bool isPlayerItemDropPile);
};

struct VfxEntityAnimationKey
{
	VfxEntityAnimationType type;
	int index; // 0-11 for spells, 0-2 for melee effects.

	VfxEntityAnimationKey();

	void initSpellProjectile(int spellIndex);
	void initSpellExplosion(int spellIndex);
	void initPhysicalHit(int bloodIndex);
	void initBowProjectile();
};

using EntityAnimationDefinitionID = int;

class EntityAnimationLibrary : public Singleton<EntityAnimationLibrary>
{
private:
	std::vector<EntityAnimationDefinition> defs;
	std::vector<std::pair<CreatureEntityAnimationKey, EntityAnimationDefinitionID>> creatureDefIDs;
	std::vector<std::pair<HumanEnemyEntityAnimationKey, EntityAnimationDefinitionID>> humanEnemyDefIDs;
	std::vector<std::pair<CitizenEntityAnimationKey, EntityAnimationDefinitionID>> citizenDefIDs;
	std::vector<std::pair<ContainerEntityAnimationKey, EntityAnimationDefinitionID>> containerDefIDs;
	std::vector<std::pair<VfxEntityAnimationKey, EntityAnimationDefinitionID>> vfxDefIDs;
public:
	void init(const BinaryAssetLibrary &binaryAssetLibrary, const CharacterClassLibrary &charClassLibrary, TextureManager &textureManager);

	int getDefinitionCount() const;
	EntityAnimationDefinitionID getCreatureAnimDefID(const CreatureEntityAnimationKey &key) const;
	
	int getHumanEnemyAnimDefCount() const;
	EntityAnimationDefinitionID getHumanEnemyAnimDefAtIndex(int index) const;
	EntityAnimationDefinitionID getHumanEnemyAnimDefID(const HumanEnemyEntityAnimationKey &key) const;

	EntityAnimationDefinitionID getCitizenAnimDefID(const CitizenEntityAnimationKey &key) const;
	EntityAnimationDefinitionID getContainerAnimDefID(const ContainerEntityAnimationKey &key) const;
	EntityAnimationDefinitionID getVfxAnimDefID(const VfxEntityAnimationKey &key) const;
	const EntityAnimationDefinition &getDefinition(EntityAnimationDefinitionID id) const;
};
