#include <algorithm>

#include "ArenaAnimUtils.h"
#include "EntityAnimationLibrary.h"
#include "../Assets/BinaryAssetLibrary.h"
#include "../Assets/ExeData.h"
#include "../Items/ArenaItemUtils.h"
#include "../Stats/CharacterClassLibrary.h"
#include "../World/ArenaClimateUtils.h"

#include "components/debug/Debug.h"
#include "components/utilities/String.h"

CreatureEntityAnimationKey::CreatureEntityAnimationKey()
{
	this->creatureDefID = -1;
}

void CreatureEntityAnimationKey::init(CreatureDefinitionID creatureDefID)
{
	this->creatureDefID = creatureDefID;
}

HumanEnemyEntityAnimationKey::HumanEnemyEntityAnimationKey()
{
	this->humanAnimType = static_cast<ArenaHumanAnimationType>(-1);
	this->male = false;
	this->weaponTypeID = -1;
}

void HumanEnemyEntityAnimationKey::init(ArenaHumanAnimationType humanAnimType, bool male, ArenaWeaponTypeID weaponTypeID)
{
	this->humanAnimType = humanAnimType;
	this->male = male;
	this->weaponTypeID = weaponTypeID;
}

CitizenEntityAnimationKey::CitizenEntityAnimationKey()
{
	this->male = false;
	this->climateType = static_cast<ArenaClimateType>(-1);
}

void CitizenEntityAnimationKey::init(bool male, ArenaClimateType climateType)
{
	this->male = male;
	this->climateType = climateType;
}

ContainerEntityAnimationKey::ContainerEntityAnimationKey()
{
	this->isPlayerItemDropPile = false;
}

void ContainerEntityAnimationKey::init(bool isPlayerItemDropPile)
{
	this->isPlayerItemDropPile = isPlayerItemDropPile;
}

VfxEntityAnimationKey::VfxEntityAnimationKey()
{
	this->type = static_cast<VfxEntityAnimationType>(-1);
	this->index = -1;
}

void VfxEntityAnimationKey::initSpellProjectile(int spellIndex)
{
	this->type = VfxEntityAnimationType::SpellProjectile;
	this->index = spellIndex;
}

void VfxEntityAnimationKey::initSpellExplosion(int spellIndex)
{
	this->type = VfxEntityAnimationType::SpellExplosion;
	this->index = spellIndex;
}

void VfxEntityAnimationKey::initPhysicalHit(int bloodIndex)
{
	this->type = VfxEntityAnimationType::PhysicalHit;
	this->index = bloodIndex;
}

void VfxEntityAnimationKey::initBowProjectile()
{
	this->type = VfxEntityAnimationType::BowProjectile;
	this->index = 0;
}

void EntityAnimationLibrary::init(const BinaryAssetLibrary &binaryAssetLibrary, const CharacterClassLibrary &charClassLibrary, TextureManager &textureManager)
{
	const ExeData &exeData = binaryAssetLibrary.getExeData();

	// Creatures
	const int creatureAnimCount = static_cast<int>(std::size(exeData.entities.creatureAnimationFilenames));
	for (int i = 0; i < creatureAnimCount; i++)
	{
		const int creatureID = i + 1;
		EntityAnimationDefinition animDef;
		if (!ArenaAnimUtils::tryMakeDynamicEntityCreatureAnims(creatureID, exeData, textureManager, &animDef))
		{
			DebugLogErrorFormat("Couldn't create animation definition for creature %d.", creatureID);
			continue;
		}

		const EntityAnimationDefinitionID animDefID = static_cast<EntityAnimationDefinitionID>(this->defs.size());
		this->defs.emplace_back(std::move(animDef));

		const CreatureDefinitionID creatureDefID = i;
		
		CreatureEntityAnimationKey animKey;
		animKey.init(creatureDefID);
		this->creatureDefIDs.emplace_back(std::move(animKey), animDefID);
	}

	// Human enemies (knights, mages, etc.)
	const int firstAnimTypeIndex = static_cast<int>(ArenaHumanAnimationType::Plate);
	const int lastAnimTypeIndex = static_cast<int>(ArenaHumanAnimationType::Barbarian);
	for (int humanAnimTypeIndex = firstAnimTypeIndex; humanAnimTypeIndex <= lastAnimTypeIndex; humanAnimTypeIndex++)
	{
		const ArenaHumanAnimationType humanAnimType = static_cast<ArenaHumanAnimationType>(humanAnimTypeIndex);

		for (ArenaWeaponTypeID weaponTypeID = -1; weaponTypeID < ArenaItemUtils::TotalWeaponCount; weaponTypeID++)
		{
			EntityAnimationDefinition maleAnimDef, femaleAnimDef;
			if (!ArenaAnimUtils::tryMakeDynamicEntityHumanAnims(humanAnimType, true, weaponTypeID, charClassLibrary, binaryAssetLibrary, textureManager, &maleAnimDef))
			{
				DebugLogErrorFormat("Couldn't create animation definition for male human enemy %d weapon %d.", humanAnimTypeIndex, weaponTypeID);
				continue;
			}

			if (!ArenaAnimUtils::tryMakeDynamicEntityHumanAnims(humanAnimType, false, weaponTypeID, charClassLibrary, binaryAssetLibrary, textureManager, &femaleAnimDef))
			{
				DebugLogErrorFormat("Couldn't create animation definition for female human enemy %d weapon %d.", humanAnimTypeIndex, weaponTypeID);
				continue;
			}

			const EntityAnimationDefinitionID maleAnimDefID = static_cast<EntityAnimationDefinitionID>(this->defs.size());
			const EntityAnimationDefinitionID femaleAnimDefID = maleAnimDefID + 1;
			this->defs.emplace_back(std::move(maleAnimDef));
			this->defs.emplace_back(std::move(femaleAnimDef));

			HumanEnemyEntityAnimationKey maleAnimKey, femaleAnimKey;
			maleAnimKey.init(humanAnimType, true, weaponTypeID);
			femaleAnimKey.init(humanAnimType, false, weaponTypeID);
			this->humanEnemyDefIDs.emplace_back(std::move(maleAnimKey), maleAnimDefID);
			this->humanEnemyDefIDs.emplace_back(std::move(femaleAnimKey), femaleAnimDefID);
		}
	}

	// Citizens
	const int climateCount = ArenaClimateUtils::getClimateTypeCount();
	for (int i = 0; i < climateCount; i++)
	{
		const ArenaClimateType climateType = ArenaClimateUtils::getClimateType(i);
		EntityAnimationDefinition maleAnimDef, femaleAnimDef;
		if (!ArenaAnimUtils::tryMakeCitizenAnims(climateType, true, exeData, textureManager, &maleAnimDef))
		{
			DebugLogError("Couldn't create animation definition for male citizen " + std::to_string(static_cast<int>(climateType)) + ".");
			continue;
		}

		if (!ArenaAnimUtils::tryMakeCitizenAnims(climateType, false, exeData, textureManager, &femaleAnimDef))
		{
			DebugLogError("Couldn't create animation definition for female citizen " + std::to_string(static_cast<int>(climateType)) + ".");
			continue;
		}

		const EntityAnimationDefinitionID maleAnimDefID = static_cast<EntityAnimationDefinitionID>(this->defs.size());
		const EntityAnimationDefinitionID femaleAnimDefID = maleAnimDefID + 1;
		this->defs.emplace_back(std::move(maleAnimDef));
		this->defs.emplace_back(std::move(femaleAnimDef));

		CitizenEntityAnimationKey maleAnimKey, femaleAnimKey;
		maleAnimKey.init(true, climateType);
		femaleAnimKey.init(false, climateType);
		this->citizenDefIDs.emplace_back(std::move(maleAnimKey), maleAnimDefID);
		this->citizenDefIDs.emplace_back(std::move(femaleAnimKey), femaleAnimDefID);
	}

	// Player item drop container
	const std::string &playerItemDropContainerAnimFilename = ArenaAnimUtils::PlayerItemDropContainerFilename;
	EntityAnimationDefinition playerItemDropContainerAnimDef;
	if (!ArenaAnimUtils::tryMakePlayerItemDropContainerAnim(playerItemDropContainerAnimFilename, textureManager, &playerItemDropContainerAnimDef))
	{
		DebugLogErrorFormat("Couldn't create animation definition for player item drop container \"%s\".", playerItemDropContainerAnimFilename.c_str());
	}

	const EntityAnimationDefinitionID playerItemDropContainerAnimDefID = static_cast<EntityAnimationDefinitionID>(this->defs.size());
	this->defs.emplace_back(std::move(playerItemDropContainerAnimDef));

	ContainerEntityAnimationKey playerItemDropContainerAnimKey;
	playerItemDropContainerAnimKey.init(true);
	this->containerDefIDs.emplace_back(std::move(playerItemDropContainerAnimKey), playerItemDropContainerAnimDefID);

	// VFX
	const int spellTypeCount = EntityAnimationUtils::SPELL_TYPE_COUNT;
	const int physicalHitVfxCount = EntityAnimationUtils::PHYSICAL_HIT_VFX_COUNT;
	const int spellProjectileStartIndex = spellTypeCount;
	const int spellExplosionStartIndex = 0;
	const int physicalHitVfxStartIndex = spellProjectileStartIndex + spellTypeCount;
	const Span<const std::string> spellProjectileAnimFilenames(exeData.entities.effectAnimations + spellProjectileStartIndex, spellTypeCount);
	const Span<const std::string> spellExplosionAnimFilenames(exeData.entities.effectAnimations + spellExplosionStartIndex, spellTypeCount);
	const Span<const std::string> physicalHitVfxAnimFilenames(exeData.entities.effectAnimations + physicalHitVfxStartIndex, physicalHitVfxCount); // Blood, demon, undead
	const std::string bowProjectileAnimFilenames[] = { "ARROW02.CFA" };
	for (int i = 0; i < spellProjectileAnimFilenames.getCount(); i++)
	{
		const std::string animFilename = String::toUppercase(spellProjectileAnimFilenames[i]);
		EntityAnimationDefinition animDef;
		if (!ArenaAnimUtils::tryMakeVfxAnim(animFilename, true, true, textureManager, &animDef))
		{
			DebugLogError("Couldn't create VFX animation definition for spell projectile \"" + animFilename + "\".");
			continue;
		}

		const EntityAnimationDefinitionID animDefID = static_cast<EntityAnimationDefinitionID>(this->defs.size());
		this->defs.emplace_back(std::move(animDef));

		VfxEntityAnimationKey animKey;
		animKey.initSpellProjectile(i);
		this->vfxDefIDs.emplace_back(std::move(animKey), animDefID);
	}

	for (int i = 0; i < spellExplosionAnimFilenames.getCount(); i++)
	{
		const std::string animFilename = String::toUppercase(spellExplosionAnimFilenames[i]);
		EntityAnimationDefinition animDef;
		if (!ArenaAnimUtils::tryMakeVfxAnim(animFilename, false, true, textureManager, &animDef))
		{
			DebugLogError("Couldn't create VFX animation definition for spell explosion \"" + animFilename + "\".");
			continue;
		}

		const EntityAnimationDefinitionID animDefID = static_cast<EntityAnimationDefinitionID>(this->defs.size());
		this->defs.emplace_back(std::move(animDef));

		VfxEntityAnimationKey animKey;
		animKey.initSpellExplosion(i);
		this->vfxDefIDs.emplace_back(std::move(animKey), animDefID);
	}
	
	for (int i = 0; i < physicalHitVfxAnimFilenames.getCount(); i++)
	{
		const std::string animFilename = String::toUppercase(physicalHitVfxAnimFilenames[i]);
		EntityAnimationDefinition animDef;
		if (!ArenaAnimUtils::tryMakeVfxAnim(animFilename, false, false, textureManager, &animDef))
		{
			DebugLogError("Couldn't create VFX animation definition for melee strike \"" + animFilename + "\".");
			continue;
		}

		const EntityAnimationDefinitionID animDefID = static_cast<EntityAnimationDefinitionID>(this->defs.size());
		this->defs.emplace_back(std::move(animDef));

		VfxEntityAnimationKey animKey;
		animKey.initPhysicalHit(i);
		this->vfxDefIDs.emplace_back(std::move(animKey), animDefID);
	}

	for (int i = 0; i < static_cast<int>(std::size(bowProjectileAnimFilenames)); i++)
	{
		const std::string animFilename = String::toUppercase(bowProjectileAnimFilenames[i]);
		EntityAnimationDefinition animDef;
		if (!ArenaAnimUtils::tryMakeVfxAnim(animFilename, true, true, textureManager, &animDef))
		{
			DebugLogError("Couldn't create VFX animation definition for bow projectile \"" + animFilename + "\".");
			continue;
		}

		const EntityAnimationDefinitionID animDefID = static_cast<EntityAnimationDefinitionID>(this->defs.size());
		this->defs.emplace_back(std::move(animDef));

		VfxEntityAnimationKey animKey;
		animKey.initBowProjectile();
		this->vfxDefIDs.emplace_back(std::move(animKey), animDefID);
	}
}

int EntityAnimationLibrary::getDefinitionCount() const
{
	return static_cast<int>(this->defs.size());
}

EntityAnimationDefinitionID EntityAnimationLibrary::getCreatureAnimDefID(const CreatureEntityAnimationKey &key) const
{
	const auto iter = std::find_if(this->creatureDefIDs.begin(), this->creatureDefIDs.end(),
		[&key](const auto &pair)
	{
		const CreatureEntityAnimationKey &animKey = pair.first;
		return animKey.creatureDefID == key.creatureDefID;
	});

	DebugAssert(iter != this->creatureDefIDs.end());
	return iter->second;
}

int EntityAnimationLibrary::getHumanEnemyAnimDefCount() const
{
	return static_cast<int>(this->humanEnemyDefIDs.size());
}

EntityAnimationDefinitionID EntityAnimationLibrary::getHumanEnemyAnimDefAtIndex(int index) const
{
	DebugAssertIndex(this->humanEnemyDefIDs, index);
	return this->humanEnemyDefIDs[index].second;
}

EntityAnimationDefinitionID EntityAnimationLibrary::getHumanEnemyAnimDefID(const HumanEnemyEntityAnimationKey &key) const
{
	const auto iter = std::find_if(this->humanEnemyDefIDs.begin(), this->humanEnemyDefIDs.end(),
		[&key](const std::pair<HumanEnemyEntityAnimationKey, EntityAnimationDefinitionID> &pair)
	{
		const HumanEnemyEntityAnimationKey &animKey = pair.first;
		return (animKey.humanAnimType == key.humanAnimType) && (animKey.male == key.male) && (animKey.weaponTypeID == key.weaponTypeID);
	});

	DebugAssert(iter != this->humanEnemyDefIDs.end());
	return iter->second;
}

EntityAnimationDefinitionID EntityAnimationLibrary::getCitizenAnimDefID(const CitizenEntityAnimationKey &key) const
{
	const auto iter = std::find_if(this->citizenDefIDs.begin(), this->citizenDefIDs.end(),
		[&key](const auto &pair)
	{
		const CitizenEntityAnimationKey &animKey = pair.first;
		return (animKey.male == key.male) && (animKey.climateType == key.climateType);
	});

	DebugAssert(iter != this->citizenDefIDs.end());
	return iter->second;
}

EntityAnimationDefinitionID EntityAnimationLibrary::getContainerAnimDefID(const ContainerEntityAnimationKey &key) const
{
	const auto iter = std::find_if(this->containerDefIDs.begin(), this->containerDefIDs.end(),
		[&key](const auto &pair)
	{
		const ContainerEntityAnimationKey &animKey = pair.first;
		return animKey.isPlayerItemDropPile == key.isPlayerItemDropPile;
	});

	DebugAssert(iter != this->containerDefIDs.end());
	return iter->second;
}

EntityAnimationDefinitionID EntityAnimationLibrary::getVfxAnimDefID(const VfxEntityAnimationKey &key) const
{
	const auto iter = std::find_if(this->vfxDefIDs.begin(), this->vfxDefIDs.end(),
		[&key](const auto &pair)
	{
		const VfxEntityAnimationKey &animKey = pair.first;
		return (animKey.type == key.type) && (animKey.index == key.index);
	});

	DebugAssert(iter != this->vfxDefIDs.end());
	return iter->second;
}

const EntityAnimationDefinition &EntityAnimationLibrary::getDefinition(EntityAnimationDefinitionID id) const
{
	DebugAssertIndex(this->defs, id);
	return this->defs[id];
}
