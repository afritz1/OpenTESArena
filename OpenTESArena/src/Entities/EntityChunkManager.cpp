#include "Jolt/Jolt.h"
#include "Jolt/Physics/Body/BodyCreationSettings.h"
#include "Jolt/Physics/Collision/Shape/CapsuleShape.h"

#include "ArenaAnimUtils.h"
#include "ArenaCitizenUtils.h"
#include "ArenaEntityUtils.h"
#include "EntityChunkManager.h"
#include "EntityObservedResult.h"
#include "../Assets/ArenaSoundName.h"
#include "../Assets/BinaryAssetLibrary.h"
#include "../Assets/MIFUtils.h"
#include "../Assets/TextAssetLibrary.h"
#include "../Assets/TextureManager.h"
#include "../Audio/AudioManager.h"
#include "../Collision/PhysicsLayer.h"
#include "../Combat/CombatLogic.h"
#include "../Game/Game.h"
#include "../Items/ArenaItemUtils.h"
#include "../Items/ItemLibrary.h"
#include "../Items/ItemMaterialLibrary.h"
#include "../Math/Constants.h"
#include "../Math/RandomUtils.h"
#include "../Math/Random.h"
#include "../Player/Player.h"
#include "../Player/PlayerLogic.h"
#include "../Player/WeaponAnimationLibrary.h"
#include "../Rendering/Renderer.h"
#include "../Stats/CharacterClassLibrary.h"
#include "../Voxels/VoxelChunk.h"
#include "../Voxels/VoxelChunkManager.h"
#include "../World/CardinalDirection.h"
#include "../World/ChunkUtils.h"
#include "../World/LevelDefinition.h"
#include "../World/LevelInfoDefinition.h"
#include "../World/MapDefinition.h"
#include "../World/MapType.h"

#include "components/utilities/Enum.h"
#include "components/utilities/String.h"

namespace
{
	constexpr double EnemyToPlayerDetectionMinDistance = 4.0;
	constexpr double EnemyToPlayerDetectionMinDistanceSqr = EnemyToPlayerDetectionMinDistance * EnemyToPlayerDetectionMinDistance;
	constexpr double EnemyToPlayerDetectionMaxDistance = 6.0;
	constexpr double EnemyToPlayerDetectionMaxDistanceSqr = EnemyToPlayerDetectionMaxDistance * EnemyToPlayerDetectionMaxDistance;
	constexpr double EnemyToPlayerMeleeAttackMinDistance = 1.0;
	constexpr double EnemyToPlayerMeleeAttackMinDistanceSqr = EnemyToPlayerMeleeAttackMinDistance * EnemyToPlayerMeleeAttackMinDistance;
	constexpr double EnemyToPlayerMeleeAttackMaxDistance = 1.15;
	constexpr double EnemyToPlayerMeleeAttackMaxDistanceSqr = EnemyToPlayerMeleeAttackMaxDistance * EnemyToPlayerMeleeAttackMaxDistance;

	bool TryCreatePhysicsCollider(const WorldDouble3 &feetPosition, double colliderHeight, bool isTransformStatic, bool hasBehavior, bool isSensor, JPH::PhysicsSystem &physicsSystem, JPH::BodyID *outBodyID)
	{
		JPH::BodyInterface &bodyInterface = physicsSystem.GetBodyInterface();

		const double capsuleHalfTotalHeight = colliderHeight * 0.50;
		const double capsuleRadius = std::min(capsuleHalfTotalHeight, 0.20);
		const double capsuleCylinderHeight = std::max(colliderHeight - (capsuleRadius * 2.0), 0.0);
		const double capsuleCylinderHalfHeight = capsuleCylinderHeight * 0.50;
		DebugAssert(capsuleCylinderHalfHeight >= 0.0);

		JPH::CapsuleShapeSettings capsuleShapeSettings(static_cast<float>(capsuleCylinderHalfHeight), static_cast<float>(capsuleRadius));
		capsuleShapeSettings.SetEmbedded(); // Marked embedded to prevent it from being freed when its ref count reaches 0.
		// @todo: make sure this ^ isn't leaking when we remove/destroy the body

		JPH::ShapeSettings::ShapeResult capsuleShapeResult = capsuleShapeSettings.Create();
		if (capsuleShapeResult.HasError())
		{
			DebugLogErrorFormat("Couldn't create Jolt capsule shape settings: %s", capsuleShapeResult.GetError().c_str());
			return false;
		}

		JPH::ShapeRefC capsuleShape = capsuleShapeResult.Get();
		const JPH::RVec3 capsuleJoltPos(
			static_cast<float>(feetPosition.x),
			static_cast<float>(feetPosition.y + capsuleHalfTotalHeight),
			static_cast<float>(feetPosition.z));
		const JPH::Quat capsuleJoltQuat = JPH::Quat::sRotation(JPH::Vec3Arg::sAxisY(), 0.0f);
		
		JPH::EMotionType motionType = JPH::EMotionType::Kinematic;
		if (isTransformStatic)
		{
			motionType = JPH::EMotionType::Static;
		}
		else if (hasBehavior)
		{
			motionType = JPH::EMotionType::Dynamic;
		}

		const JPH::ObjectLayer capsuleObjectLayer = isSensor ? PhysicsLayers::SENSOR : PhysicsLayers::MOVING;
		JPH::BodyCreationSettings capsuleSettings(capsuleShape, capsuleJoltPos, capsuleJoltQuat, motionType, capsuleObjectLayer);
		capsuleSettings.mIsSensor = isSensor;

		if (hasBehavior) // Enemies/citizens.
		{
			capsuleSettings.mAllowedDOFs = JPH::EAllowedDOFs::TranslationX | JPH::EAllowedDOFs::TranslationZ; // Constant Y position.
			capsuleSettings.mAllowSleeping = false;
			capsuleSettings.mFriction = 1.0f;
			capsuleSettings.mLinearDamping = 10.0f; // Avoid sliding.
			capsuleSettings.mGravityFactor = 0.0f;
		}
		else
		{
			capsuleSettings.mLinearDamping = 0.0f; // Keep projectiles from slowing down due to air resistance.
		}

		const JPH::Body *capsule = bodyInterface.CreateBody(capsuleSettings);
		if (capsule == nullptr)
		{
			const uint32_t totalBodyCount = physicsSystem.GetNumBodies();
			DebugLogErrorFormat("Couldn't create Jolt body for entity (total: %d).", totalBodyCount);
			return false;
		}

		const JPH::BodyID &capsuleBodyID = capsule->GetID();
		bodyInterface.AddBody(capsuleBodyID, JPH::EActivation::Activate); // @todo: inefficient to add one at a time
		*outBodyID = capsuleBodyID;
		return true;
	}

	Buffer<ScopedObjectTextureRef> MakeAnimTextureRefs(const EntityAnimationDefinition &animDef, TextureManager &textureManager, Renderer &renderer)
	{
		const int keyframeCount = animDef.keyframeCount;
		Buffer<ScopedObjectTextureRef> animTextureRefs(keyframeCount);

		for (int i = 0; i < keyframeCount; i++)
		{
			const EntityAnimationDefinitionKeyframe &keyframe = animDef.keyframes[i];
			const TextureAsset &textureAsset = keyframe.textureAsset;
			const TextureBuilderID textureBuilderID = textureManager.getTextureBuilderID(textureAsset);
			if (textureBuilderID < 0)
			{
				DebugLogWarningFormat("Couldn't load entity anim texture \"%s\".", textureAsset.filename.c_str());
				continue;
			}

			const TextureBuilder &textureBuilder = textureManager.getTextureBuilderHandle(textureBuilderID);
			const ObjectTextureID textureID = renderer.createObjectTexture(textureBuilder.width, textureBuilder.height, textureBuilder.bytesPerTexel);
			if (textureID < 0)
			{
				DebugLogWarningFormat("Couldn't create entity anim texture \"%s\".", textureAsset.filename.c_str());
				continue;
			}

			if (!renderer.populateObjectTexture(textureID, textureBuilder.bytes))
			{
				DebugLogWarningFormat("Couldn't populate entity anim texture \"%s\".", textureAsset.filename.c_str());
			}

			ScopedObjectTextureRef textureRef(textureID, renderer);
			animTextureRefs.set(i, std::move(textureRef));
		}

		return animTextureRefs;
	}

	double GetElevatedPlatformHeight(const VoxelShapeDefinition &voxelShapeDef, double ceilingScale)
	{
		if (!voxelShapeDef.isElevatedPlatform)
		{
			return 0.0;
		}

		DebugAssert(voxelShapeDef.type == VoxelShapeType::Box);
		const double shapeYPos = voxelShapeDef.box.yOffset + voxelShapeDef.box.height;
		return MeshUtils::getScaledVertexY(shapeYPos, voxelShapeDef.scaleType, ceilingScale);
	}

	// For NPC name generation.
	bool GetStaticNpcPersonalityIsMale(ArenaNpcPersonalityType personalityType)
	{
		DebugAssert(personalityType != ArenaNpcPersonalityType::Citizen);

		switch (personalityType)
		{
		case ArenaNpcPersonalityType::Prostitute:
		case ArenaNpcPersonalityType::Prostitute2:
			return false;
		case ArenaNpcPersonalityType::Jester:
		case ArenaNpcPersonalityType::Firebreather:
		case ArenaNpcPersonalityType::SnakeCharmer:
		case ArenaNpcPersonalityType::Beggar:
		case ArenaNpcPersonalityType::StreetVendor:
		case ArenaNpcPersonalityType::StreetVendor2:
		case ArenaNpcPersonalityType::Thief:
		case ArenaNpcPersonalityType::Wizard:
		case ArenaNpcPersonalityType::Priest:
		case ArenaNpcPersonalityType::Musician:
		default:
			return true;
		}
	}

	double GetEnemyNextWeaponSwingSeconds(Random &random)
	{
		// Arbitrary timing, tbd difficulty settings
		return random.nextReal() * 0.75;
	}
}

EntityNpcName::EntityNpcName(const char *name)
{
	std::snprintf(this->name, std::size(this->name), "%s", name);
}

EntityNpcName::EntityNpcName()
{
	std::fill(std::begin(this->name), std::end(this->name), '\0');
}

EntityInitInfo::EntityInitInfo()
{
	this->defID = -1;
	this->initialAnimStateIndex = -1;
	this->isSensorCollider = false;
	this->canBeKilled = false;
	this->humanEnemyLevel = -1;
	this->hasInventory = false;
	this->hasCreatureSound = false;
	this->cityType = static_cast<ArenaCityType>(-1);
	this->interiorType = static_cast<ArenaInteriorType>(-1);
	this->interiorLevelIndex = -1;
	this->guardType = -1;
}

EntityEnemyBehaviorState::EntityEnemyBehaviorState()
{
	this->type = static_cast<EntityEnemyBehaviorStateType>(-1);
	this->secondsTillNextCreatureSound = 0.0;
	this->secondsTillNextAttack = 0.0;
	this->hasAttemptedHit = false;
}

EntityCitizenBehaviorState::EntityCitizenBehaviorState()
{
	this->type = static_cast<EntityCitizenBehaviorStateType>(-1);
	this->directionIndex = -1;
}

EntityBehaviorState::EntityBehaviorState()
{
	this->type = static_cast<EntityBehaviorStateType>(-1);
}

void EntityBehaviorState::initEnemy()
{
	this->type = EntityBehaviorStateType::Enemy;
	this->enemy.type = EntityEnemyBehaviorStateType::Idle;
	this->enemy.secondsTillNextCreatureSound = Constants::Infinity;
}

void EntityBehaviorState::initCitizen()
{
	this->type = EntityBehaviorStateType::Citizen;
	this->citizen.type = EntityCitizenBehaviorStateType::Idle;
	this->citizen.directionIndex = 0;
}

bool EntityBehaviorState::isCreature() const
{
	return (this->type == EntityBehaviorStateType::Enemy) && !std::isinf(this->enemy.secondsTillNextCreatureSound);
}

bool EntityBehaviorState::isHumanEnemy() const
{
	return (this->type == EntityBehaviorStateType::Enemy) && std::isinf(this->enemy.secondsTillNextCreatureSound);
}

bool EntityBehaviorState::isCitizen() const
{
	return this->type == EntityBehaviorStateType::Citizen;
}

EntityCombatState::EntityCombatState()
{
	this->level = 0;
	this->isDying = false;
	this->isDead = false;
	this->hasBeenLootedBefore = false;
	this->health = 0.0;
}

bool EntityCombatState::isInDeathState() const
{
	return this->isDying || this->isDead;
}

EntitySpellState::EntitySpellState()
{
	this->spellIndex = -1;
}

EntityDialogueState::EntityDialogueState()
{
	this->isMale = false;
	this->hasBeenIntroduced = false;
}

EntityLockState::EntityLockState()
{
	this->isLocked = false;
}

EntityVehicleState::EntityVehicleState()
{
	this->isOccupied = false;
}

const EntityDefinition &EntityChunkManager::getEntityDef(EntityDefID defID) const
{
	const auto iter = this->entityDefs.find(defID);
	if (iter == this->entityDefs.end())
	{
		return EntityDefinitionLibrary::getInstance().getDefinition(defID);
	}

	return iter->second;
}

EntityDefID EntityChunkManager::findEntityDefIdIf(const EntityDefinitionPredicate &predicate) const
{
	for (const std::pair<EntityDefID, EntityDefinition> &pair : this->entityDefs)
	{
		if (predicate(pair.second))
		{
			return pair.first;
		}
	}

	return EntityDefinitionLibrary::getInstance().findDefinitionIdIf(predicate);
}

EntityDefID EntityChunkManager::addEntityDef(EntityDefinition &&def, const EntityDefinitionLibrary &defLibrary)
{
	const int libraryDefCount = defLibrary.getDefinitionCount();
	const EntityDefID defID = static_cast<EntityDefID>(libraryDefCount + this->entityDefs.size());
	this->entityDefs.emplace(defID, std::move(def));
	return defID;
}

EntityDefID EntityChunkManager::getOrAddEntityDefID(const EntityDefinition &def, const EntityDefinitionLibrary &defLibrary)
{
	for (const auto &pair : this->entityDefs)
	{
		const EntityDefID currentDefID = pair.first;
		const EntityDefinition &currentDef = pair.second;
		if (currentDef == def) // There doesn't seem to be a better way than value comparisons.
		{
			return currentDefID;
		}
	}

	return this->addEntityDef(EntityDefinition(def), defLibrary);
}

int EntityChunkManager::findAvailableTransformHeapIndex() const
{
	int heapIndex = -1;

	for (int i = 0; i < static_cast<int>(this->transformHeaps.size()); i++)
	{
		const RenderTransformHeap &heap = this->transformHeaps[i];
		if (heap.pool.canAlloc())
		{
			heapIndex = i;
			break;
		}
	}

	return heapIndex;
}

void EntityChunkManager::initializeEntity(EntityInstance &entityInst, EntityInstanceID instID, const EntityDefinition &entityDef,
	const EntityAnimationDefinition &animDef, const EntityInitInfo &initInfo, Random &random, JPH::PhysicsSystem &physicsSystem, Renderer &renderer)
{
	ArenaRandom arenaRandom(random.next());

	const EntityPositionID positionID = this->positions.alloc();
	if (positionID < 0)
	{
		DebugLogError("Couldn't allocate EntityPositionID.");
	}

	const EntityBoundingBoxID bboxID = this->boundingBoxes.alloc();
	if (bboxID < 0)
	{
		DebugLogError("Couldn't allocate EntityBoundingBoxID.");
	}

	int transformHeapIndex = this->findAvailableTransformHeapIndex();
	if (transformHeapIndex < 0)
	{
		transformHeapIndex = static_cast<int>(this->transformHeaps.size());

		RenderTransformHeap &newTransformHeap = this->transformHeaps.emplace_back(RenderTransformHeap());
		newTransformHeap.uniformBufferID = renderer.createUniformBufferMatrix4s(RenderTransformHeap::MAX_TRANSFORMS);
		if (newTransformHeap.uniformBufferID < 0)
		{
			DebugLogError("Couldn't create uniform buffer for entity transforms.");
		}
	}

	RenderTransformHeap &transformHeap = this->transformHeaps[transformHeapIndex];
	int transformIndex = transformHeap.alloc();
	DebugAssert(transformIndex >= 0);

	const EntityDefID defID = initInfo.defID;
	entityInst.init(instID, defID, positionID, bboxID, transformHeapIndex, transformIndex);

	WorldDouble3 &entityPosition = this->positions.get(positionID);
	entityPosition = initInfo.feetPosition;

	// Worst case 3D dimensions.
	double animMaxWidth, animMaxHeight;
	EntityUtils::getAnimationMaxDims(animDef, &animMaxWidth, &animMaxHeight);
	const double halfAnimMaxWidth = animMaxWidth * 0.50;

	// Center bbox in model space.
	const WorldDouble3 entityBBoxMin(-halfAnimMaxWidth, 0.0, -halfAnimMaxWidth);
	const WorldDouble3 entityBBoxMax(halfAnimMaxWidth, animMaxHeight, halfAnimMaxWidth);
	BoundingBox3D &entityBBox = this->boundingBoxes.get(bboxID);
	entityBBox.init(entityBBoxMin, entityBBoxMax);

	entityInst.animInstID = this->animInsts.alloc();
	if (entityInst.animInstID < 0)
	{
		DebugLogError("Couldn't allocate EntityAnimationInstanceID.");
	}

	EntityAnimationInstance &animInst = this->animInsts.get(entityInst.animInstID);
	for (int animDefStateIndex = 0; animDefStateIndex < animDef.stateCount; animDefStateIndex++)
	{
		const EntityAnimationDefinitionState &animDefState = animDef.states[animDefStateIndex];
		animInst.addState(animDefState.seconds, animDefState.isLooping);
	}

	animInst.setStateIndex(initInfo.initialAnimStateIndex);

	const bool isTransformStatic = !initInfo.direction.has_value();
	const bool hasBehavior = initInfo.canBeKilled;
	if (!TryCreatePhysicsCollider(entityPosition, animMaxHeight, isTransformStatic, hasBehavior, initInfo.isSensorCollider, physicsSystem, &entityInst.physicsBodyID))
	{
		DebugLogError("Couldn't allocate entity Jolt physics body.");
	}

	if (hasBehavior)
	{
		entityInst.behaviorStateID = this->behaviorStates.alloc();
		if (entityInst.behaviorStateID < 0)
		{
			DebugLogError("Couldn't allocate EntityBehaviorInstanceID.");
		}

		EntityBehaviorState &behaviorState = this->behaviorStates.get(entityInst.behaviorStateID);
		if (initInfo.citizenDirectionIndex.has_value())
		{
			behaviorState.initCitizen();
			behaviorState.citizen.type = EntityCitizenBehaviorStateType::Moving;
			behaviorState.citizen.directionIndex = *initInfo.citizenDirectionIndex;
		}
		else
		{
			behaviorState.initEnemy();

			if (initInfo.hasCreatureSound)
			{
				behaviorState.enemy.secondsTillNextCreatureSound = EntityUtils::nextCreatureSoundWaitSeconds(random);
			}
		}
	}

	int combatLevel = 0;
	int health = 0;
	if (entityDef.type == EntityDefinitionType::Enemy)
	{
		const EnemyEntityDefinition &enemyDef = entityDef.enemy;

		if (initInfo.humanEnemyLevel > 0)
		{
			combatLevel = initInfo.humanEnemyLevel;

			const EnemyEntityHumanDefinition &humanEnemyDef = enemyDef.human;
			const CharacterClassLibrary &charClassLibrary = CharacterClassLibrary::getInstance();
			const CharacterClassDefinition &humanEnemyCharClassDef = charClassLibrary.getDefinition(humanEnemyDef.charClassDefID);
			health = random.next(initInfo.humanEnemyLevel + 1) + (random.next(humanEnemyCharClassDef.healthDie + 1) * initInfo.humanEnemyLevel);
		}
		else if (initInfo.hasCreatureSound)
		{
			DebugAssert(enemyDef.type == EnemyEntityDefinitionType::Creature);
			const CreatureDefinitionLibrary &creatureDefLibrary = CreatureDefinitionLibrary::getInstance();
			const CreatureDefinition &creatureDef = creatureDefLibrary.getDefinition(enemyDef.creatureDefID);
			combatLevel = creatureDef.level;
			health = creatureDef.minHP + random.next(creatureDef.maxHP - creatureDef.minHP + 1);
		}
	}
	else if (entityDef.type == EntityDefinitionType::Citizen)
	{
		health = 1;
	}

	if (initInfo.canBeKilled)
	{
		entityInst.combatStateID = this->combatStates.alloc();
		if (entityInst.combatStateID < 0)
		{
			DebugLogError("Couldn't allocate EntityCombatStateID.");
		}

		EntityCombatState &combatState = this->combatStates.get(entityInst.combatStateID);
		combatState.level = combatLevel;
		combatState.isDying = false;
		combatState.isDead = false;
		combatState.hasBeenLootedBefore = false;
		combatState.health = health;
	}

	if (initInfo.direction.has_value())
	{
		entityInst.directionID = this->directions.alloc();
		if (entityInst.directionID < 0)
		{
			DebugLogError("Couldn't allocate EntityDirectionID.");
		}

		const Double3 &direction = *initInfo.direction;
		this->directions.get(entityInst.directionID) = direction;
	}

	if (initInfo.spellIndex.has_value())
	{
		entityInst.spellStateID = this->spellStates.alloc();
		if (entityInst.spellStateID < 0)
		{
			DebugCrash("Couldn't allocate EntitySpellStateID.");
		}

		EntitySpellState &spellState = this->spellStates.get(entityInst.spellStateID);
		spellState.spellIndex = *initInfo.spellIndex;
	}

	if (entityDef.type == EntityDefinitionType::Vfx)
	{
		JPH::BodyInterface &bodyInterface = physicsSystem.GetBodyInterface();

		double projectileSpeed = 0.0;
		Double3 projectileDirection;
		Double3 projectileVelocity;
		double projectileGravity = 0.0;

		const VfxEntityAnimationType vfxEntityAnimType = entityDef.vfx.type;
		if (vfxEntityAnimType == VfxEntityAnimationType::BowProjectile)
		{
			projectileSpeed = 3.0;
			projectileDirection = *initInfo.direction;
			projectileVelocity = projectileDirection * projectileSpeed;
			projectileGravity = 0.02;
		}
		else if (vfxEntityAnimType == VfxEntityAnimationType::SpellProjectile)
		{
			projectileSpeed = 2.5;
			projectileDirection = *initInfo.direction;
			projectileVelocity = projectileDirection * projectileSpeed;
		}

		if (projectileSpeed > 0.0)
		{
			const JPH::Vec3 projectilePhysicsVelocity(
				static_cast<float>(projectileVelocity.x),
				static_cast<float>(projectileVelocity.y),
				static_cast<float>(projectileVelocity.z));

			bodyInterface.SetLinearVelocity(entityInst.physicsBodyID, projectilePhysicsVelocity);
			bodyInterface.SetMotionType(entityInst.physicsBodyID, JPH::EMotionType::Dynamic, JPH::EActivation::Activate);
			bodyInterface.SetGravityFactor(entityInst.physicsBodyID, static_cast<float>(projectileGravity));
		}
	}

	if (initInfo.npcName.has_value())
	{
		entityInst.npcNameID = this->npcNames.alloc();
		if (entityInst.npcNameID < 0)
		{
			DebugLogError("Couldn't allocate EntityNpcNameID.");
		}

		const EntityNpcName &npcName = *initInfo.npcName;
		this->npcNames.get(entityInst.npcNameID) = npcName;
	}

	if (initInfo.citizenColorSeed.has_value())
	{
		entityInst.paletteIndicesInstID = this->paletteIndices.alloc();
		if (entityInst.paletteIndicesInstID < 0)
		{
			DebugLogError("Couldn't allocate EntityPaletteIndicesInstanceID.");
		}

		const BinaryAssetLibrary &binaryAssetLibrary = BinaryAssetLibrary::getInstance();

		DebugAssert(initInfo.citizenProvinceDefID.has_value());
		const ProvinceDefinition &citizenProvinceDef = ProvinceLibrary::getInstance().getDefinition(*initInfo.citizenProvinceDefID);
		const uint16_t citizenColorSeed = *initInfo.citizenColorSeed;
		PaletteIndices &paletteIndices = this->paletteIndices.get(entityInst.paletteIndicesInstID);
		paletteIndices = ArenaAnimUtils::transformCitizenColors(citizenProvinceDef.originalProvinceIndex, citizenColorSeed, binaryAssetLibrary.getExeData());
	}

	if (initInfo.dialogueGenderIsMale.has_value())
	{
		entityInst.dialogueStateID = this->dialogueStates.alloc();
		if (entityInst.dialogueStateID < 0)
		{
			DebugCrash("Couldn't allocate EntityDialogueStateID.");
		}

		EntityDialogueState &dialogueState = this->dialogueStates.get(entityInst.dialogueStateID);
		dialogueState.isMale = *initInfo.dialogueGenderIsMale;
		dialogueState.hasBeenIntroduced = false;
	}

	if (initInfo.hasInventory)
	{
		entityInst.itemInventoryInstID = this->itemInventories.alloc();
		if (entityInst.itemInventoryInstID < 0)
		{
			DebugCrash("Couldn't allocate EntityItemInventoryInstanceID.");
		}

		ItemInventory &itemInventory = this->itemInventories.get(entityInst.itemInventoryInstID);

		const ItemLibrary &itemLibrary = ItemLibrary::getInstance();
		const ExeData &exeData = BinaryAssetLibrary::getInstance().getExeData();

		bool allowsLootGeneration = true;
		if (entityDef.type == EntityDefinitionType::Container)
		{
			if (entityDef.container.type == ContainerEntityDefinitionType::Pile)
			{
				allowsLootGeneration = entityDef.container.pile.allowsLootGeneration; // Disable loot generation for player item drop container.
			}
		}

		if (entityDef.type == EntityDefinitionType::Enemy)
		{
			const EnemyEntityDefinition &enemyDef = entityDef.enemy;
			const bool isGuard = initInfo.guardType >= 0;

			if (enemyDef.type == EnemyEntityDefinitionType::Creature)
			{
				const CreatureDefinitionLibrary &creatureDefLibrary = CreatureDefinitionLibrary::getInstance();
				const CreatureDefinition &creatureDef = creatureDefLibrary.getDefinition(enemyDef.creatureDefID);

				// Creatures have chances to have items added to their inventory according to their lootChances value.
				if (ArenaEntityUtils::getCreatureHasMagicItem(combatLevel, creatureDef.lootChances, arenaRandom))
				{
					int magicItemID;
					ItemMaterialDefinitionID materialID;
					PrimaryAttributeID attributeID;
					bool isPotion;
					SpellID spellID;
					ArenaEntityUtils::getCreatureMagicItem(combatLevel, exeData, arenaRandom, &magicItemID, &isPotion, &materialID, &attributeID, &spellID);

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
						itemInventory.insert(magicItemDefID);
					}
				}

				if (ArenaEntityUtils::getCreatureHasNonMagicWeaponOrArmor(creatureDef.lootChances, arenaRandom))
				{
					int weaponOrArmorID;
					bool isArmor;
					ArenaArmorMaterialType armorMaterialType;
					ArenaEntityUtils::getCreatureNonMagicWeaponOrArmor(combatLevel, exeData, arenaRandom, &weaponOrArmorID, &isArmor, &armorMaterialType);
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
						itemInventory.insert(nonMagicItemDefID);
					}
				}

				if (ArenaEntityUtils::getCreatureHasMagicWeaponOrArmor(combatLevel, creatureDef.lootChances, arenaRandom))
				{
					const std::vector<ItemDefinitionID> magicItemDefIDs = itemLibrary.getDefinitionIDsIf(
						[](const ItemDefinition &itemDef)
					{
						// @todo get one that's actually magic
						return ItemTypeFlags(itemDef.type).any(ItemType::Weapon | ItemType::Armor | ItemType::Shield);
					});

					const int randomItemIndex = random.next(static_cast<int>(magicItemDefIDs.size()));
					const ItemDefinitionID itemDefID = magicItemDefIDs[randomItemIndex];
					itemInventory.insert(itemDefID);
				}
			}
			else if (enemyDef.type == EnemyEntityDefinitionType::Human)
			{
				const EnemyEntityHumanDefinition &humanEnemyDef = enemyDef.human;
				const CharacterClassLibrary &charClassLibrary = CharacterClassLibrary::getInstance();
				const CharacterClassDefinition &humanEnemyCharClassDef = charClassLibrary.getDefinition(humanEnemyDef.charClassDefID);

				if (isGuard)
				{
					std::array<ArenaArmorTypeID, 4> armorIDs;
					armorIDs.fill(-1);
					ArenaArmorMaterialType armorMaterialType;
					ArenaEntityUtils::getGuardArmor(initInfo.guardType, exeData, arenaRandom, armorIDs, &armorMaterialType);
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
							itemInventory.insert(armorItemDefID);
						}
					}

					const ArenaWeaponTypeID weaponID = ArenaEntityUtils::getGuardWeapon(exeData, arenaRandom);

					const ItemDefinitionID weaponItemDefID = itemLibrary.getFirstDefinitionIndexIf(
						[weaponID, ironPlateMaterialDefID](const ItemDefinition &itemDef)
					{
						return (itemDef.type == ItemType::Weapon) && (itemDef.weapon.typeID == weaponID) && (itemDef.weapon.materialDefID == ironPlateMaterialDefID);
					});

					if (weaponItemDefID != -1)
					{
						itemInventory.insert(weaponItemDefID);
					}

					const ArenaArmorTypeID shieldID = ArenaEntityUtils::getGuardShield(initInfo.guardType, exeData, arenaRandom);

					const ItemDefinitionID shieldItemDefID = itemLibrary.getFirstDefinitionIndexIf(
						[shieldID, ironPlateMaterialDefID](const ItemDefinition &itemDef)
					{
						return (itemDef.type == ItemType::Shield) && (itemDef.shield.armorTypeID == shieldID) && (itemDef.shield.materialDefID == ironPlateMaterialDefID);
					});

					if (shieldItemDefID != -1)
					{
						itemInventory.insert(shieldItemDefID);
					}
				}
				else
				{
					const ItemDefinitionID goldItemDefID = itemLibrary.getGoldDefinitionID();
					const int goldAmount = ArenaEntityUtils::getHumanEnemyGold(humanEnemyDef.charClassDefID, exeData, arenaRandom);
					if (goldAmount > 0)
					{
						itemInventory.insert(goldItemDefID, goldAmount);
					}

					std::array<ArenaArmorTypeID, 7> armorIDs;
					armorIDs.fill(-1);
					ArenaArmorMaterialType armorMaterialType;
					ArenaEntityUtils::getHumanEnemyArmor(humanEnemyCharClassDef.originalClassIndex, combatLevel, exeData, arenaRandom, armorIDs, &armorMaterialType);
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
							itemInventory.insert(armorItemDefID);
						}
					}

					ArenaWeaponTypeID weaponID = -1;
					ArenaEntityUtils::getHumanEnemyWeapon(humanEnemyCharClassDef.originalClassIndex, exeData, arenaRandom, &weaponID);

					const ItemDefinitionID weaponItemDefID = itemLibrary.getFirstDefinitionIndexIf(
						[weaponID, ironPlateMaterialDefID](const ItemDefinition &itemDef)
					{
						return (itemDef.type == ItemType::Weapon) && (itemDef.weapon.typeID == weaponID) && (itemDef.weapon.materialDefID == ironPlateMaterialDefID);
					});

					if (weaponItemDefID != -1)
					{
						itemInventory.insert(weaponItemDefID);
					}

					ArenaArmorTypeID shieldID = -1;
					ArenaEntityUtils::getHumanEnemyShield(humanEnemyCharClassDef.originalClassIndex, exeData, arenaRandom, weaponID, &shieldID);

					const ItemDefinitionID shieldItemDefID = itemLibrary.getFirstDefinitionIndexIf(
						[shieldID, ironPlateMaterialDefID](const ItemDefinition &itemDef)
					{
						return (itemDef.type == ItemType::Shield) && (itemDef.shield.armorTypeID == shieldID) && (itemDef.shield.materialDefID == ironPlateMaterialDefID);
					});

					if (shieldItemDefID != -1)
					{
						itemInventory.insert(shieldItemDefID);
					}
				}
			}
			else
			{
				DebugNotImplementedMsg(std::to_string(static_cast<int>(enemyDef.type)));
			}
		}
		else if (allowsLootGeneration)
		{
			const ArenaInteriorType interiorType = initInfo.interiorType;
			const int lootValuesIndex = ArenaEntityUtils::getLootValuesIndex(interiorType);

			// Decide which loot slots are to be populated.
			const ArenaValidLootSlots validLootSlots = ArenaEntityUtils::getPopulatedLootSlots(lootValuesIndex, exeData, arenaRandom);

			for (int i = 0; i < ArenaValidLootSlots::COUNT; i++)
			{
				if (!validLootSlots.slots[i])
				{
					continue;
				}

				if (i == 0)
				{
					// The first possible item is gold
					const int goldAmount = ArenaEntityUtils::getLootGoldAmount(lootValuesIndex, exeData, arenaRandom, initInfo.cityType, initInfo.interiorLevelIndex);
					const ItemDefinitionID goldItemDefID = itemLibrary.getGoldDefinitionID();
					itemInventory.insert(goldItemDefID, goldAmount);
				}
				else if (i == 1)
				{
					// The second possible item is a magic item
					int magicItemID;
					bool isPotion;
					ItemMaterialDefinitionID materialID;
					PrimaryAttributeID attributeID;
					SpellID spellID;
					ArenaEntityUtils::getLootMagicItem(lootValuesIndex, initInfo.cityType, initInfo.interiorLevelIndex, exeData, arenaRandom, &magicItemID, &isPotion, &materialID, &attributeID, &spellID);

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
						itemInventory.insert(magicItemDefID);
					}
				}
				else if (i == 2)
				{
					// The third possible item is a non-magic weapon or armor
					int weaponOrArmorID;
					bool isArmor;
					ArenaArmorMaterialType armorMaterialType;
					ArenaEntityUtils::getLootNonMagicWeaponOrArmor(exeData, arenaRandom, &weaponOrArmorID, &isArmor, &armorMaterialType);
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
						itemInventory.insert(nonMagicItemDefID);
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

					const int randomItemIndex = random.next(static_cast<int>(magicItemDefIDs.size()));
					const ItemDefinitionID magicItemDefID = magicItemDefIDs[randomItemIndex];
					itemInventory.insert(magicItemDefID);
				}
			}
		}
	}

	if (initInfo.isLocked.has_value())
	{
		entityInst.lockStateID = this->lockStates.alloc();
		if (entityInst.lockStateID < 0)
		{
			DebugCrash("Couldn't allocate EntityLockStateID.");
		}

		EntityLockState &lockState = this->lockStates.get(entityInst.lockStateID);
		lockState.isLocked = *initInfo.isLocked;

		const std::optional<int> lockedAnimDefStateIndex = animDef.findStateIndex(EntityAnimationUtils::STATE_LOCKED.c_str());
		const std::optional<int> unlockedAnimDefStateIndex = animDef.findStateIndex(EntityAnimationUtils::STATE_UNLOCKED.c_str());
		DebugAssert(lockedAnimDefStateIndex.has_value());
		DebugAssert(unlockedAnimDefStateIndex.has_value());
		const int activeAnimDefStateIndex = *initInfo.isLocked ? *lockedAnimDefStateIndex : *unlockedAnimDefStateIndex;
		animInst.setStateIndex(activeAnimDefStateIndex);
	}

	if (entityDef.type == EntityDefinitionType::Vehicle)
	{
		entityInst.vehicleStateID = this->vehicleStates.alloc();
		if (entityInst.vehicleStateID < 0)
		{
			DebugLogError("Couldn't allocate EntityVehicleStateID.");
		}
	}

	// Cache for faster iteration if needed for this entity type.
	if (entityDef.type == EntityDefinitionType::Enemy)
	{
		this->enemyEntityInstIDs.emplace_back(entityInst.instanceID);
	}
	else if (entityDef.type == EntityDefinitionType::Citizen)
	{
		this->citizenEntityInstIDs.emplace_back(entityInst.instanceID);
	}
	else if (entityDef.type == EntityDefinitionType::Vfx)
	{
		this->vfxEntityInstIDs.emplace_back(entityInst.instanceID);
	}
}

void EntityChunkManager::populateChunkEntities(EntityChunk &entityChunk, const VoxelChunk &voxelChunk,
	const LevelDefinition &levelDefinition, const LevelInfoDefinition &levelInfoDefinition, const WorldInt2 &levelOffset,
	const EntityGenInfo &entityGenInfo, const std::optional<CitizenGenInfo> &citizenGenInfo,
	Random &random, const EntityDefinitionLibrary &entityDefLibrary, JPH::PhysicsSystem &physicsSystem,
	TextureManager &textureManager, Renderer &renderer)
{
	const ChunkInt2 chunkPos = voxelChunk.position;
	const double ceilingScale = levelInfoDefinition.getCeilingScale();
	ArenaRandom arenaRandom(random.next()); // Don't need the one from Game, this is only a cosmetic random	

	SNInt startX, endX;
	int startY, endY;
	WEInt startZ, endZ;
	ChunkUtils::GetWritingRanges(levelOffset, levelDefinition.getWidth(), levelDefinition.getHeight(),
		levelDefinition.getDepth(), &startX, &startY, &startZ, &endX, &endY, &endZ);

	for (int i = 0; i < levelDefinition.getEntityPlacementDefCount(); i++)
	{
		const LevelEntityPlacementDefinition &placementDef = levelDefinition.getEntityPlacementDef(i);
		const LevelVoxelEntityDefID levelEntityDefID = placementDef.id;
		const EntityDefinition &entityDef = levelInfoDefinition.getEntityDef(levelEntityDefID);
		const EntityDefinitionType entityDefType = entityDef.type;

		const int entityDefArenaYOffset = EntityUtils::getYOffset(entityDef);
		const double entityDefYOffset = static_cast<double>(-entityDefArenaYOffset) / MIFUtils::ARENA_UNITS;

		const bool isDynamicEntity = EntityUtils::isDynamicEntity(entityDefType);

		const EntityAnimationDefinition &animDef = entityDef.animDef;
		const char *initialAnimStateName = animDef.initialStateName;
		if (EntityUtils::isStreetlight(entityDef) && entityGenInfo.nightLightsAreActive)
		{
			initialAnimStateName = EntityAnimationUtils::STATE_ACTIVATED.c_str();
		}

		const std::optional<int> initialAnimStateIndex = animDef.findStateIndex(initialAnimStateName);
		DebugAssert(initialAnimStateIndex.has_value());

		std::optional<EntityDefID> entityDefID; // Global entity def ID (shared across all active chunks).
		for (const WorldDouble2 &worldPosition : placementDef.positions)
		{
			const WorldInt2 worldVoxelXZ = VoxelUtils::pointToVoxel(worldPosition);
			const WorldInt3 worldVoxel(worldVoxelXZ.x, 1, worldVoxelXZ.y);
			if (!ChunkUtils::IsInWritingRange(worldVoxel, startX, endX, startY, endY, startZ, endZ))
			{
				continue;
			}

			if (!entityDefID.has_value())
			{
				entityDefID = this->getOrAddEntityDefID(entityDef, entityDefLibrary);
			}

			const CoordDouble2 coordXZ(chunkPos, ChunkUtils::MakeChunkPointFromLevel(worldPosition, startX, startZ));
			const WorldDouble2 worldPositionXZ = VoxelUtils::coordToWorldPoint(coordXZ);
			const VoxelInt3 voxel = VoxelUtils::worldVoxelToCoord(worldVoxel).voxel;
			const VoxelShapeDefID voxelShapeDefID = voxelChunk.shapeDefIDs.get(voxel.x, voxel.y, voxel.z);
			const VoxelShapeDefinition &voxelShapeDef = voxelChunk.shapeDefs[voxelShapeDefID];
			const double feetY = ceilingScale + entityDefYOffset + GetElevatedPlatformHeight(voxelShapeDef, ceilingScale);

			EntityInitInfo initInfo;
			initInfo.defID = *entityDefID;
			initInfo.feetPosition = WorldDouble3(worldPositionXZ.x, feetY, worldPositionXZ.y);
			initInfo.initialAnimStateIndex = *initialAnimStateIndex;
			initInfo.isSensorCollider = !EntityUtils::hasCollision(entityDef);

			if (isDynamicEntity)
			{
				initInfo.direction = CardinalDirection::North3D;
				
				if (entityDefType == EntityDefinitionType::Enemy)
				{
					const EnemyEntityDefinition &enemyDef = entityDef.enemy;

					initInfo.canBeKilled = true;

					if (enemyDef.type == EnemyEntityDefinitionType::Human)
					{
						initInfo.humanEnemyLevel = entityGenInfo.playerLevel;
					}

					initInfo.hasCreatureSound = enemyDef.type == EnemyEntityDefinitionType::Creature;
				}
			}

			if (entityDefType == EntityDefinitionType::StaticNPC)
			{
				const StaticNpcEntityDefinition &staticNpcEntityDef = entityDef.staticNpc;
				const StaticNpcEntityDefinitionType staticNpcEntityDefType = staticNpcEntityDef.type;
				const TextAssetLibrary &textAssetLibrary = TextAssetLibrary::getInstance();
				const ProvinceDefinition &provinceDef = ProvinceLibrary::getInstance().getDefinition(entityGenInfo.provinceDefID);
				const int originalRaceIndex = provinceDef.originalProvinceIndex;

				bool isMale = true;
				std::string npcName;
				if (staticNpcEntityDefType == StaticNpcEntityDefinitionType::General)
				{
					const StaticNpcGeneralEntityDefinition &staticNpcGeneralEntityDef = staticNpcEntityDef.general;
					isMale = GetStaticNpcPersonalityIsMale(staticNpcGeneralEntityDef.type);
					npcName = textAssetLibrary.generateNpcName(originalRaceIndex, isMale, arenaRandom);
				}
				else if (staticNpcEntityDefType == StaticNpcEntityDefinitionType::Shopkeeper)
				{
					npcName = textAssetLibrary.generateNpcName(originalRaceIndex, isMale, arenaRandom);
				}

				if (!npcName.empty())
				{
					initInfo.npcName = EntityNpcName(npcName.c_str());
					initInfo.dialogueGenderIsMale = isMale;
				}
			}

			initInfo.hasInventory = (entityDefType == EntityDefinitionType::Enemy) || (entityDefType == EntityDefinitionType::Container);

			if (entityDefType == EntityDefinitionType::Container)
			{
				const ContainerEntityDefinition &containerDef = entityDef.container;
				if (containerDef.type == ContainerEntityDefinitionType::Holder)
				{
					initInfo.isLocked = containerDef.holder.locked;
				}
			}

			initInfo.cityType = entityGenInfo.cityType;
			initInfo.interiorType = entityGenInfo.interiorType;
			initInfo.interiorLevelIndex = entityGenInfo.interiorLevelIndex;

			const EntityInstanceID entityInstID = this->entities.alloc();
			if (entityInstID < 0)
			{
				DebugLogError("Couldn't allocate level EntityInstanceID.");
				continue;
			}

			EntityInstance &entityInst = this->entities.get(entityInstID);
			this->initializeEntity(entityInst, entityInstID, entityDef, animDef, initInfo, random, physicsSystem, renderer);
			entityChunk.entityIDs.emplace_back(entityInstID);
		}
	}

	if (citizenGenInfo.has_value())
	{
		auto tryMakeCitizenSpawnVoxel = [&voxelChunk, &random]() -> std::optional<VoxelInt2>
		{
			constexpr int maxSpawnAttemptsCount = 30;
			for (int spawnAttempt = 0; spawnAttempt < maxSpawnAttemptsCount; spawnAttempt++)
			{
				const VoxelInt2 spawnVoxel(random.next(Chunk::WIDTH), random.next(Chunk::DEPTH));
				const VoxelTraitsDefID voxelTraitsDefID = voxelChunk.traitsDefIDs.get(spawnVoxel.x, 1, spawnVoxel.y);
				const VoxelTraitsDefID groundVoxelTraitsDefID = voxelChunk.traitsDefIDs.get(spawnVoxel.x, 0, spawnVoxel.y);
				const VoxelTraitsDefinition &voxelTraitsDef = voxelChunk.traitsDefs[voxelTraitsDefID];
				const VoxelTraitsDefinition &groundVoxelTraitsDef = voxelChunk.traitsDefs[groundVoxelTraitsDefID];
				const bool isValidSpawnVoxel = (voxelTraitsDef.type == ArenaVoxelType::None) && (groundVoxelTraitsDef.type == ArenaVoxelType::Floor);
				if (isValidSpawnVoxel)
				{
					return spawnVoxel;
				}
			}

			return std::nullopt;
		};

		const TextAssetLibrary &textAssetLibrary = TextAssetLibrary::getInstance();

		const int activeChunkCount = static_cast<int>(this->activeChunks.size());
		const int maxCitizenCountInScene = CitizenUtils::getMaxCitizenCountForScene(activeChunkCount);
		const int currentCitizenCount = static_cast<int>(this->citizenEntityInstIDs.size());
		const int targetCitizensToSpawn = std::min(maxCitizenCountInScene - currentCitizenCount, CitizenUtils::MAX_CITIZENS_PER_CHUNK);
		const int remainingMaleCitizensToSpawn = targetCitizensToSpawn / 2;
		const int remainingFemaleCitizensToSpawn = targetCitizensToSpawn - remainingMaleCitizensToSpawn;
		const ProvinceDefinitionID provinceDefID = citizenGenInfo->provinceDefID;
		const ProvinceDefinition &provinceDef = ProvinceLibrary::getInstance().getDefinition(provinceDefID);

		const int citizenCountsToSpawn[] = { remainingMaleCitizensToSpawn, remainingFemaleCitizensToSpawn };
		const EntityDefID citizenDefIDs[] = { citizenGenInfo->maleEntityDefID, citizenGenInfo->femaleEntityDefID };
		const EntityDefinition *citizenDefs[] = { citizenGenInfo->maleEntityDef, citizenGenInfo->femaleEntityDef };
		for (int citizenGenderIndex = 0; citizenGenderIndex < 2; citizenGenderIndex++)
		{
			const bool isMale = citizenGenderIndex == 0;
			DebugAssertIndex(citizenCountsToSpawn, citizenGenderIndex);
			const int citizensToSpawn = citizenCountsToSpawn[citizenGenderIndex];
			const EntityDefID citizenEntityDefID = citizenDefIDs[citizenGenderIndex];
			const EntityDefinition &citizenDef = *citizenDefs[citizenGenderIndex];
			const EntityAnimationDefinition &citizenAnimDef = citizenDef.animDef;

			const std::optional<int> initialCitizenAnimStateIndex = citizenAnimDef.findStateIndex(citizenAnimDef.initialStateName);
			DebugAssert(initialCitizenAnimStateIndex.has_value());

			for (int i = 0; i < citizensToSpawn; i++)
			{
				const std::optional<VoxelInt2> citizenSpawnVoxel = tryMakeCitizenSpawnVoxel();
				if (!citizenSpawnVoxel.has_value())
				{
					continue;
				}

				const CoordDouble2 coordXZ(chunkPos, VoxelUtils::getVoxelCenter(*citizenSpawnVoxel));
				const WorldDouble2 worldPositionXZ = VoxelUtils::coordToWorldPoint(coordXZ);

				EntityInitInfo citizenInitInfo;
				citizenInitInfo.defID = citizenEntityDefID;
				citizenInitInfo.feetPosition = WorldDouble3(worldPositionXZ.x, ceilingScale, worldPositionXZ.y);
				citizenInitInfo.initialAnimStateIndex = *initialCitizenAnimStateIndex;
				citizenInitInfo.isSensorCollider = true;
				citizenInitInfo.citizenDirectionIndex = CitizenUtils::getRandomCitizenDirectionIndex(random);

				const std::string npcNameStr = textAssetLibrary.generateNpcName(provinceDef.originalProvinceIndex, isMale, arenaRandom);
				citizenInitInfo.npcName = EntityNpcName(npcNameStr.c_str());

				citizenInitInfo.direction = CitizenUtils::getCitizenDirectionByIndex(*citizenInitInfo.citizenDirectionIndex);
				citizenInitInfo.citizenColorSeed = static_cast<uint16_t>(random.next() % std::numeric_limits<uint16_t>::max());
				citizenInitInfo.citizenProvinceDefID = provinceDefID;
				citizenInitInfo.dialogueGenderIsMale = isMale;
				citizenInitInfo.canBeKilled = true;
				citizenInitInfo.hasInventory = false;
				citizenInitInfo.hasCreatureSound = false;
				citizenInitInfo.cityType = entityGenInfo.cityType;
				citizenInitInfo.interiorType = entityGenInfo.interiorType;
				citizenInitInfo.interiorLevelIndex = entityGenInfo.interiorLevelIndex;

				const EntityInstanceID entityInstID = this->entities.alloc();
				if (entityInstID < 0)
				{
					DebugLogError("Couldn't allocate citizen EntityInstanceID.");
					continue;
				}

				EntityInstance &entityInst = this->entities.get(entityInstID);
				this->initializeEntity(entityInst, entityInstID, citizenDef, citizenAnimDef, citizenInitInfo, random, physicsSystem, renderer);
				entityChunk.entityIDs.emplace_back(entityInstID);
			}
		}
	}
}

void EntityChunkManager::populateChunk(EntityChunk &entityChunk, const VoxelChunk &voxelChunk,
	const LevelDefinition &levelDef, const LevelInfoDefinition &levelInfoDef, const MapSubDefinition &mapSubDef,
	const EntityGenInfo &entityGenInfo, const std::optional<CitizenGenInfo> &citizenGenInfo,
	double ceilingScale, Random &random, JPH::PhysicsSystem &physicsSystem, TextureManager &textureManager, Renderer &renderer)
{
	const ChunkInt2 chunkPos = entityChunk.position;
	const SNInt levelWidth = levelDef.getWidth();
	const WEInt levelDepth = levelDef.getDepth();

	const EntityDefinitionLibrary &entityDefLibrary = EntityDefinitionLibrary::getInstance();

	// Populate all or part of the chunk from a level definition depending on the map type.
	const MapType mapType = mapSubDef.type;
	if (mapType == MapType::Interior)
	{
		DebugAssert(!citizenGenInfo.has_value());

		if (ChunkUtils::touchesLevelDimensions(chunkPos, levelWidth, levelDepth))
		{
			// Populate chunk from the part of the level it overlaps.
			const WorldInt2 levelOffset = chunkPos * ChunkUtils::CHUNK_DIM;
			this->populateChunkEntities(entityChunk, voxelChunk, levelDef, levelInfoDef, levelOffset, entityGenInfo,
				citizenGenInfo, random, entityDefLibrary, physicsSystem, textureManager, renderer);
		}
	}
	else if (mapType == MapType::City)
	{
		DebugAssert(citizenGenInfo.has_value());

		if (ChunkUtils::touchesLevelDimensions(chunkPos, levelWidth, levelDepth))
		{
			// Populate chunk from the part of the level it overlaps.
			const WorldInt2 levelOffset = chunkPos * ChunkUtils::CHUNK_DIM;
			this->populateChunkEntities(entityChunk, voxelChunk, levelDef, levelInfoDef, levelOffset, entityGenInfo,
				citizenGenInfo, random, entityDefLibrary, physicsSystem, textureManager, renderer);
		}
	}
	else if (mapType == MapType::Wilderness)
	{
		DebugAssert(levelDef.getWidth() == Chunk::WIDTH);
		DebugAssert(levelDef.getDepth() == Chunk::DEPTH);
		DebugAssert(citizenGenInfo.has_value());

		// Copy level definition directly into chunk.
		const WorldInt2 levelOffset = WorldInt2::Zero;
		this->populateChunkEntities(entityChunk, voxelChunk, levelDef, levelInfoDef, levelOffset, entityGenInfo,
			citizenGenInfo, random, entityDefLibrary, physicsSystem, textureManager, renderer);
	}
}

void EntityChunkManager::updateCitizenBehaviors(double dt, const WorldDouble2 &playerPositionXZ, bool isPlayerMoving, bool isPlayerWeaponSheathed,
	Random &random, JPH::PhysicsSystem &physicsSystem, const VoxelChunkManager &voxelChunkManager)
{
	JPH::BodyInterface &bodyInterface = physicsSystem.GetBodyInterface();

	for (const EntityInstanceID entityInstID : this->citizenEntityInstIDs)
	{
		const EntityInstance &entityInst = this->entities.get(entityInstID);
		WorldDouble3 &entityPosition = this->positions.get(entityInst.positionID);
		const WorldDouble2 entityPositionXZ = entityPosition.getXZ();
		const Double2 dirToPlayerXZ = playerPositionXZ - entityPositionXZ;
		const Double3 dirToPlayer(dirToPlayerXZ.x, 0.0, dirToPlayerXZ.y);
		const double distToPlayerSqr = dirToPlayerXZ.lengthSquared();

		const EntityDefinition &entityDef = this->getEntityDef(entityInst.defID);
		const EntityAnimationDefinition &animDef = entityDef.animDef;

		const std::optional<int> idleStateIndex = animDef.findStateIndex(EntityAnimationUtils::STATE_IDLE.c_str());
		if (!idleStateIndex.has_value())
		{
			DebugCrash("Couldn't get citizen idle state index.");
		}

		const std::optional<int> walkStateIndex = animDef.findStateIndex(EntityAnimationUtils::STATE_WALK.c_str());
		if (!walkStateIndex.has_value())
		{
			DebugCrash("Couldn't get citizen walk state index.");
		}

		Double3 &entityDir = this->directions.get(entityInst.directionID);
		EntityAnimationInstance &animInst = this->animInsts.get(entityInst.animInstID);
		EntityBehaviorState &behaviorState = this->behaviorStates.get(entityInst.behaviorStateID);
		DebugAssert(behaviorState.type == EntityBehaviorStateType::Citizen);
		int8_t &citizenDirIndex = behaviorState.citizen.directionIndex;

		const JPH::BodyID &physicsBodyID = entityInst.physicsBodyID;
		DebugAssert(!physicsBodyID.IsInvalid());

		if (animInst.currentStateIndex == idleStateIndex)
		{
			const bool shouldChangeToWalking = !isPlayerWeaponSheathed || (distToPlayerSqr > ArenaCitizenUtils::IDLE_DISTANCE_REAL_SQR) || isPlayerMoving;

			// @todo: need to preserve their previous direction so they stay aligned with
			// the center of the voxel. Basically need to store cardinal direction as internal state.
			if (shouldChangeToWalking)
			{
				animInst.setStateIndex(*walkStateIndex);
				entityDir = CitizenUtils::getCitizenDirectionByIndex(citizenDirIndex);
			}
			else
			{
				// Face towards player.
				// @todo: cache the previous entity dir here so it can be popped when we return to walking. Could maybe have an EntityCitizenDirectionPool that stores ints.
				entityDir = dirToPlayer;
			}
		}
		else if (animInst.currentStateIndex == walkStateIndex)
		{
			const bool shouldChangeToIdle = isPlayerWeaponSheathed && (distToPlayerSqr <= ArenaCitizenUtils::IDLE_DISTANCE_REAL_SQR) && !isPlayerMoving;
			if (shouldChangeToIdle)
			{
				animInst.setStateIndex(*idleStateIndex);
				bodyInterface.SetLinearVelocity(physicsBodyID, JPH::Vec3::sZero());
			}
		}

		// Update citizen position and change facing if about to hit something.
		const int curAnimStateIndex = animInst.currentStateIndex;
		if (curAnimStateIndex == *walkStateIndex)
		{
			auto getVoxelAtDistance = [&entityPositionXZ](Double2 checkDist) -> WorldInt2
			{
				const WorldDouble2 worldPosition = entityPositionXZ + checkDist;
				return VoxelUtils::pointToVoxel(worldPosition);
			};

			const WorldInt2 curWorldVoxel = VoxelUtils::pointToVoxel(entityPositionXZ);
			const WorldInt2 nextWorldVoxel = getVoxelAtDistance(entityDir.getXZ() * 0.50);

			if (nextWorldVoxel != curWorldVoxel)
			{
				auto isSuitableVoxel = [this, &voxelChunkManager, entityInstID](WorldInt2 worldVoxel)
				{
					const CoordInt2 coord = VoxelUtils::worldVoxelToCoord(worldVoxel);
					const VoxelChunk *voxelChunk = voxelChunkManager.findChunkAtPosition(coord.chunk);

					const bool isValidVoxel = voxelChunk != nullptr;
					if (!isValidVoxel)
					{
						return false;
					}

					const VoxelInt3 mainFloorVoxel(coord.voxel.x, 1, coord.voxel.y);
					const VoxelTraitsDefID mainFloorVoxelTraitsDefID = voxelChunk->traitsDefIDs.get(mainFloorVoxel.x, mainFloorVoxel.y, mainFloorVoxel.z);
					const VoxelTraitsDefinition &mainFloorVoxelTraitsDef = voxelChunk->traitsDefs[mainFloorVoxelTraitsDefID];
					const bool isPassableVoxel = mainFloorVoxelTraitsDef.type == ArenaVoxelType::None;
					if (!isPassableVoxel)
					{
						return false;
					}

					const VoxelInt3 floorVoxel(coord.voxel.x, 0, coord.voxel.y);
					const VoxelTraitsDefID floorVoxelTraitsDefID = voxelChunk->traitsDefIDs.get(floorVoxel.x, floorVoxel.y, floorVoxel.z);
					const VoxelTraitsDefinition &floorVoxelTraitsDef = voxelChunk->traitsDefs[floorVoxelTraitsDefID];
					const bool isWalkableVoxel = floorVoxelTraitsDef.type == ArenaVoxelType::Floor;
					if (!isWalkableVoxel)
					{
						return false;
					}

					const auto occupiedVoxelIter = this->occupiedVoxels.find(worldVoxel);
					const bool isOccupiedVoxel = occupiedVoxelIter != this->occupiedVoxels.end();
					if (isOccupiedVoxel)
					{
						const bool isOccupiedByOtherEntity = occupiedVoxelIter->second != entityInstID;
						if (isOccupiedByOtherEntity)
						{
							return false;
						}
					}

					return true;
				};

				if (!isSuitableVoxel(nextWorldVoxel))
				{
					// Need to change walking direction. Determine another safe route, or if none exist, then stop walking.
					const CardinalDirectionName curDirectionName = CardinalDirection::getDirectionName(entityDir.getXZ());

					// Shuffle citizen direction indices so they don't all switch to the same direction every time.
					constexpr auto &dirIndices = ArenaCitizenUtils::DIRECTION_INDICES;
					int8_t randomDirectionIndices[std::size(dirIndices)];
					std::copy(std::begin(dirIndices), std::end(dirIndices), std::begin(randomDirectionIndices));
					RandomUtils::shuffle<int8_t>(randomDirectionIndices, random);

					const int8_t *indicesBegin = std::begin(randomDirectionIndices);
					const int8_t *indicesEnd = std::end(randomDirectionIndices);
					const auto iter = std::find_if(indicesBegin, indicesEnd,
						[&getVoxelAtDistance, &isSuitableVoxel, curDirectionName](int8_t dirIndex)
					{
						// See if this is a valid direction to go in.
						const CardinalDirectionName cardinalDirectionName = CitizenUtils::getCitizenDirectionNameByIndex(dirIndex);
						if (cardinalDirectionName != curDirectionName)
						{
							const Double3 possibleDirection = CitizenUtils::getCitizenDirectionByIndex(dirIndex);
							const WorldInt2 possibleVoxel = getVoxelAtDistance(possibleDirection.getXZ() * 0.50);
							if (isSuitableVoxel(possibleVoxel))
							{
								return true;
							}
						}

						return false;
					});

					if (iter != indicesEnd)
					{
						citizenDirIndex = *iter;
						entityDir = CitizenUtils::getCitizenDirectionByIndex(citizenDirIndex);
					}
					else
					{
						// Couldn't find any valid direction. The citizen is probably stuck somewhere.
					}
				}
			}

			const Double2 entityVelocity = entityDir.getXZ() * ArenaCitizenUtils::MOVE_SPEED_PER_SECOND;
			const JPH::Vec3 newEntityPhysicsVelocity(static_cast<float>(entityVelocity.x), 0.0f, static_cast<float>(entityVelocity.y));
			bodyInterface.SetLinearVelocity(physicsBodyID, newEntityPhysicsVelocity);
		}
	}
}

void EntityChunkManager::updateEnemyBehaviors(double dt, const WorldDouble3 &playerPosition, Player &player, Game &game)
{
	const VoxelChunkManager &voxelChunkManager = game.sceneManager.voxelChunkManager;
	Random &random = game.random;
	JPH::PhysicsSystem &physicsSystem = game.physicsSystem;
	JPH::BodyInterface &bodyInterface = physicsSystem.GetBodyInterface();

	for (const EntityInstanceID entityInstID : this->enemyEntityInstIDs)
	{
		const EntityInstance &entityInst = this->entities.get(entityInstID);
		const EntityCombatState &combatState = this->combatStates.get(entityInst.combatStateID);
		if (combatState.isInDeathState())
		{
			continue;
		}

		WorldDouble3 &entityPosition = this->positions.get(entityInst.positionID);
		const WorldDouble2 entityPositionXZ = entityPosition.getXZ();
		const Double3 entityToPlayerDiff = playerPosition - entityPosition;
		const Double2 entityToPlayerDiffXZ = entityToPlayerDiff.getXZ();
		const double distToPlayerXZSqr = entityToPlayerDiffXZ.lengthSquared();
		const double distToPlayerYSqr = entityToPlayerDiff.y * entityToPlayerDiff.y;
		
		Double2 dirToPlayerXZ;
		if (distToPlayerXZSqr >= Constants::Epsilon)
		{
			dirToPlayerXZ = entityToPlayerDiff.getXZ().normalized();
		}
		else
		{
			dirToPlayerXZ = CardinalDirection::North2D; // In case player is standing on top of them
		}

		const Double3 dirToPlayer(dirToPlayerXZ.x, 0.0, dirToPlayerXZ.y);

		const EntityDefinition &entityDef = this->getEntityDef(entityInst.defID);
		const EntityAnimationDefinition &animDef = entityDef.animDef;
		EntityAnimationInstance &animInst = this->animInsts.get(entityInst.animInstID);
		const int currentAnimStateIndex = animInst.currentStateIndex;

		const std::optional<int> idleStateIndex = animDef.findStateIndex(EntityAnimationUtils::STATE_IDLE.c_str());
		if (!idleStateIndex.has_value())
		{
			DebugCrash("Couldn't get enemy idle state index.");
		}

		const std::optional<int> walkStateIndex = animDef.findStateIndex(EntityAnimationUtils::STATE_WALK.c_str());
		if (!walkStateIndex.has_value())
		{
			DebugCrash("Couldn't get enemy walk state index.");
		}

		const std::optional<int> attackStateIndex = animDef.findStateIndex(EntityAnimationUtils::STATE_ATTACK.c_str());
		if (!attackStateIndex.has_value())
		{
			DebugCrash("Couldn't get enemy attack state index.");
		}

		Double3 &entityDir = this->directions.get(entityInst.directionID);
		EntityBehaviorState &behaviorState = this->behaviorStates.get(entityInst.behaviorStateID);
		DebugAssert(behaviorState.type == EntityBehaviorStateType::Enemy);
		EntityEnemyBehaviorState &enemyBehaviorState = behaviorState.enemy;
		const EntityEnemyBehaviorStateType prevEnemyBehaviorStateType = enemyBehaviorState.type;

		// Treat XZ and Y distances separately so the enemy doesn't move closer if the player jumps.
		const bool isCloseEnoughToStartDetectPlayer = (distToPlayerXZSqr <= EnemyToPlayerDetectionMinDistanceSqr) && (distToPlayerYSqr <= (EnemyToPlayerDetectionMinDistanceSqr * 2.0));
		const bool isFarEnoughToStopDetectPlayer = (distToPlayerXZSqr > EnemyToPlayerDetectionMaxDistanceSqr) || (distToPlayerYSqr > (EnemyToPlayerDetectionMaxDistanceSqr * 2.0));
		const bool isCloseEnoughToStartAttackPlayer = (distToPlayerXZSqr <= EnemyToPlayerMeleeAttackMinDistanceSqr) && (distToPlayerYSqr <= (EnemyToPlayerMeleeAttackMinDistanceSqr * 2.0));
		const bool isFarEnoughToStopAttackPlayer = (distToPlayerXZSqr > EnemyToPlayerMeleeAttackMaxDistanceSqr) || (distToPlayerYSqr > (EnemyToPlayerMeleeAttackMaxDistanceSqr * 2.0));

		if (prevEnemyBehaviorStateType == EntityEnemyBehaviorStateType::Idle)
		{
			if (!isCloseEnoughToStartDetectPlayer)
			{
				continue;
			}

			enemyBehaviorState.type = EntityEnemyBehaviorStateType::MovingToPlayer;
			animInst.setStateIndex(*walkStateIndex);
		}
		else if (prevEnemyBehaviorStateType == EntityEnemyBehaviorStateType::MovingToPlayer)
		{
			entityDir = dirToPlayer;

			const JPH::BodyID &physicsBodyID = entityInst.physicsBodyID;
			DebugAssert(!physicsBodyID.IsInvalid());

			if (isFarEnoughToStopDetectPlayer)
			{
				enemyBehaviorState.type = EntityEnemyBehaviorStateType::Idle;
				animInst.setStateIndex(*idleStateIndex);
				bodyInterface.SetLinearVelocity(physicsBodyID, JPH::RVec3::sZero());
				continue;
			}

			if (!isCloseEnoughToStartAttackPlayer)
			{
				constexpr double entityMoveSpeed = 1.50;
				const Double2 entityVelocity = entityDir.getXZ() * entityMoveSpeed;

				const WorldDouble2 attemptedNextPosition = entityPositionXZ + (entityVelocity * dt);
				const CoordDouble2 attemptedNextCoord = VoxelUtils::worldPointToCoord(attemptedNextPosition);
				const VoxelChunk *attemptedNextVoxelChunk = voxelChunkManager.findChunkAtPosition(attemptedNextCoord.chunk);

				bool isAttemptedNextPositionValid = false;
				if (attemptedNextVoxelChunk != nullptr)
				{
					const VoxelInt2 attemptedNextVoxelXZ = VoxelUtils::pointToVoxel(attemptedNextCoord.point);
					const VoxelInt3 attemptedNextFloorVoxel(attemptedNextVoxelXZ.x, 0, attemptedNextVoxelXZ.y);

					const VoxelTraitsDefID attemptedNextFloorVoxelTraitsDefID = attemptedNextVoxelChunk->traitsDefIDs.get(attemptedNextFloorVoxel.x, attemptedNextFloorVoxel.y, attemptedNextFloorVoxel.z);
					DebugAssertIndex(attemptedNextVoxelChunk->traitsDefs, attemptedNextFloorVoxelTraitsDefID);
					const VoxelTraitsDefinition &attemptedNextFloorVoxelTraitsDef = attemptedNextVoxelChunk->traitsDefs[attemptedNextFloorVoxelTraitsDefID];
					isAttemptedNextPositionValid = attemptedNextFloorVoxelTraitsDef.type == ArenaVoxelType::Floor;
				}

				if (!isAttemptedNextPositionValid)
				{
					// Okay to stay in walk animation if being kept from going into chasm.
					bodyInterface.SetLinearVelocity(physicsBodyID, JPH::RVec3::sZero());
					continue;
				}

				const JPH::RVec3 physicsVelocity(static_cast<float>(entityVelocity.x), 0.0f, static_cast<float>(entityVelocity.y));
				bodyInterface.SetLinearVelocity(physicsBodyID, physicsVelocity);
				continue;
			}

			enemyBehaviorState.type = EntityEnemyBehaviorStateType::AttackPlayer;
			enemyBehaviorState.secondsTillNextAttack = GetEnemyNextWeaponSwingSeconds(random);
			animInst.setStateIndex(*idleStateIndex);
			bodyInterface.SetLinearVelocity(physicsBodyID, JPH::RVec3::sZero());
		}
		else if (prevEnemyBehaviorStateType == EntityEnemyBehaviorStateType::AttackPlayer)
		{
			entityDir = dirToPlayer;

			if (currentAnimStateIndex != *attackStateIndex)
			{
				if (isFarEnoughToStopAttackPlayer)
				{
					enemyBehaviorState.secondsTillNextAttack = 0.0;
					enemyBehaviorState.type = EntityEnemyBehaviorStateType::MovingToPlayer;
					animInst.setStateIndex(*walkStateIndex);
					continue;
				}

				enemyBehaviorState.secondsTillNextAttack -= dt;
				if (enemyBehaviorState.secondsTillNextAttack > 0.0)
				{
					continue;
				}

				enemyBehaviorState.secondsTillNextAttack = 0.0;
				enemyBehaviorState.hasAttemptedHit = false;
				animInst.setStateIndex(*attackStateIndex);
				continue;
			}

			const bool isHitAllowed = !enemyBehaviorState.hasAttemptedHit && (animInst.progressPercent >= 0.50);
			if (isHitAllowed)
			{
				enemyBehaviorState.hasAttemptedHit = true;

				if (!isFarEnoughToStopAttackPlayer)
				{
					CombatLogic::onPlayerHitByEntity(entityInstID, game);
				}
			}

			const bool isSwingFinished = animInst.isFinished();
			if (!isSwingFinished)
			{
				continue;
			}

			if (isFarEnoughToStopAttackPlayer)
			{
				enemyBehaviorState.type = EntityEnemyBehaviorStateType::MovingToPlayer;
				enemyBehaviorState.hasAttemptedHit = false;
				animInst.setStateIndex(*walkStateIndex);
				continue;
			}

			enemyBehaviorState.secondsTillNextAttack = GetEnemyNextWeaponSwingSeconds(random);
			enemyBehaviorState.hasAttemptedHit = false;
			animInst.setStateIndex(*idleStateIndex);
		}
		else
		{
			DebugNotImplementedMsg(std::to_string(static_cast<int>(prevEnemyBehaviorStateType)));
		}
	}
}

std::string EntityChunkManager::getCreatureSoundFilename(const EntityDefID defID) const
{
	const EntityDefinition &entityDef = this->getEntityDef(defID);
	if (entityDef.type != EntityDefinitionType::Enemy)
	{
		return std::string();
	}

	const EnemyEntityDefinition &enemyDef = entityDef.enemy;
	if (enemyDef.type != EnemyEntityDefinitionType::Creature)
	{
		return std::string();
	}

	const CreatureDefinitionLibrary &creatureDefLibrary = CreatureDefinitionLibrary::getInstance();
	const CreatureDefinition &creatureDef = creatureDefLibrary.getDefinition(enemyDef.creatureDefID);
	const std::string_view creatureSoundName = creatureDef.soundName;
	return String::toUppercase(std::string(creatureSoundName));
}

EntityInstanceID EntityChunkManager::getEntityFromPhysicsBodyID(JPH::BodyID bodyID) const
{
	if (bodyID.IsInvalid())
	{
		return -1;
	}

	// @todo: probably want a smarter lookup than this
	for (const EntityInstance &entityInst : this->entities.values)
	{
		if (entityInst.physicsBodyID == bodyID)
		{
			return entityInst.instanceID;
		}
	}

	return -1;
}

void EntityChunkManager::getEntityObservedResult(EntityInstanceID id, const WorldDouble3 &eyePosition, EntityObservedResult &result) const
{
	const EntityInstance &entityInst = this->entities.get(id);
	const EntityDefinition &entityDef = this->getEntityDef(entityInst.defID);
	const EntityAnimationDefinition &animDef = entityDef.animDef;
	const EntityAnimationInstance &animInst = this->animInsts.get(entityInst.animInstID);

	const WorldDouble2 eyePositionXZ = eyePosition.getXZ();
	const WorldDouble3 entityPosition = this->positions.get(entityInst.positionID);
	const WorldDouble2 entityPositionXZ = entityPosition.getXZ();

	const int stateIndex = animInst.currentStateIndex;
	DebugAssert(stateIndex >= 0);
	DebugAssert(stateIndex < animDef.stateCount);
	const EntityAnimationDefinitionState &animDefState = animDef.states[stateIndex];
	const int angleCount = animDefState.keyframeListCount;

	// Get animation angle based on relative facing to camera. Static entities always face the camera.
	Radians animAngle = 0.0;
	if (!entityInst.isTransformStatic())
	{
		const Double3 &entityDir = this->directions.get(entityInst.directionID);
		const Double2 diffDir = (eyePositionXZ - entityPositionXZ).normalized();
		const Radians entityAngle = MathUtils::fullAtan2(entityDir.getXZ());
		const Radians diffAngle = MathUtils::fullAtan2(diffDir);
		const Radians relativeAngle = Constants::TwoPi + (entityAngle - diffAngle);

		// Keep final direction centered within its angle range.
		const Radians angleBias = (Constants::TwoPi / static_cast<double>(angleCount)) * 0.50;

		animAngle = std::fmod(relativeAngle + angleBias, Constants::TwoPi);
	}

	// Get current keyframe list.
	const double angleCountReal = static_cast<double>(angleCount);
	const double anglePercent = animAngle / Constants::TwoPi;
	const int unclampedAngleIndex = static_cast<int>(angleCountReal * anglePercent);
	const int angleIndex = std::clamp(unclampedAngleIndex, 0, angleCount - 1);
	const int animDefKeyframeListIndex = animDefState.keyframeListsIndex + angleIndex;
	DebugAssert(angleIndex >= 0);
	DebugAssert(angleIndex < animDefState.keyframeListCount);
	DebugAssert(animDefKeyframeListIndex < animDef.keyframeListCount);
	const EntityAnimationDefinitionKeyframeList &animDefKeyframeList = animDef.keyframeLists[animDefKeyframeListIndex];

	// Get current keyframe.
	const int frameCount = animDefKeyframeList.keyframeCount;
	const double frameCountReal = static_cast<double>(frameCount);
	const int unclampedFrameIndex = static_cast<int>(frameCountReal * animInst.progressPercent);
	const int frameIndex = std::clamp(unclampedFrameIndex, 0, frameCount - 1);
	const int animDefKeyframeIndex = animDefKeyframeList.keyframesIndex + frameIndex;
	DebugAssert(frameIndex >= 0);
	DebugAssert(frameIndex < frameCount);
	DebugAssert(animDefKeyframeIndex < animDef.keyframeCount);
	const EntityAnimationDefinitionKeyframe &animDefKeyframe = animDef.keyframes[animDefKeyframeIndex];
	const int linearizedKeyframeIndex = animDefKeyframe.linearizedIndex;
	DebugAssert(linearizedKeyframeIndex >= 0);
	DebugAssert(linearizedKeyframeIndex < animDef.keyframeCount);

	result.init(id, linearizedKeyframeIndex);
}

void EntityChunkManager::updateCreatureSounds(double dt, const WorldDouble3 &playerPosition, Random &random, AudioManager &audioManager)
{
	for (const EntityInstanceID entityInstID : this->enemyEntityInstIDs)
	{
		const EntityInstance &entityInst = this->entities.get(entityInstID);
		EntityBehaviorState &behaviorState = this->behaviorStates.get(entityInst.behaviorStateID);
		if (!behaviorState.isCreature())
		{
			continue;
		}

		const EntityCombatState &combatState = this->combatStates.get(entityInst.combatStateID);
		if (combatState.isInDeathState())
		{
			continue;
		}

		double &secondsTillCreatureSound = behaviorState.enemy.secondsTillNextCreatureSound;
		secondsTillCreatureSound -= dt;
		if (secondsTillCreatureSound <= 0.0)
		{
			const WorldDouble3 entityPosition = this->positions.get(entityInst.positionID);
			const BoundingBox3D &entityBBox = this->boundingBoxes.get(entityInst.bboxID);
			const WorldDouble3 entitySoundPosition(entityPosition.x, entityPosition.y + entityBBox.halfHeight, entityPosition.z);
			if (PlayerLogic::canHearCreatureSound(playerPosition, entitySoundPosition))
			{
				// @todo: store some kind of sound def ID w/ the secondsTillCreatureSound instead of generating the sound filename here.
				const std::string creatureSoundFilename = this->getCreatureSoundFilename(entityInst.defID);
				if (creatureSoundFilename.empty())
				{
					continue;
				}

				// Center the sound inside the creature.
				audioManager.playSoundOneShot(creatureSoundFilename, entitySoundPosition);

				secondsTillCreatureSound = EntityUtils::nextCreatureSoundWaitSeconds(random);
			}
		}
	}
}

void EntityChunkManager::updateFadedElevatedPlatforms(EntityChunk &entityChunk, const VoxelChunk &voxelChunk, double ceilingScale, JPH::PhysicsSystem &physicsSystem)
{
	for (const VoxelFadeAnimationInstance &fadeAnimInst : voxelChunk.fadeAnimInsts)
	{
		if (fadeAnimInst.isDoneFading())
		{
			for (int i = static_cast<int>(entityChunk.entityIDs.size()) - 1; i >= 0; i--)
			{
				const EntityInstanceID entityInstID = entityChunk.entityIDs[i];
				const EntityInstance &entityInst = this->entities.get(entityInstID);
				WorldDouble3 &entityPosition = this->positions.get(entityInst.positionID);
				WorldInt3 entityWorldVoxel = VoxelUtils::pointToVoxel(entityPosition, ceilingScale);
				const CoordInt3 entityVoxelCoord = VoxelUtils::worldVoxelToCoord(entityWorldVoxel);
				const VoxelInt3 entityVoxel = entityVoxelCoord.voxel;
				const bool matchesFadedVoxel = (entityVoxel.x == fadeAnimInst.x) && (entityVoxel.y == fadeAnimInst.y) && (entityVoxel.z == fadeAnimInst.z);

				// @todo: we don't know if this was a raised platform because the voxel shape has already changed this frame, so just assume yes for "can be elevated" entities
				if (matchesFadedVoxel && entityInst.canUseElevatedPlatforms())
				{
					JPH::BodyInterface &bodyInterface = physicsSystem.GetBodyInterface();
					const JPH::BodyID entityPhysicsBodyID = entityInst.physicsBodyID;
					const JPH::RVec3 oldEntityPhysicsPosition = bodyInterface.GetPosition(entityPhysicsBodyID);
					const JPH::ShapeRefC entityPhysicsShape = bodyInterface.GetShape(entityPhysicsBodyID);
					const JPH::AABox entityColliderBBox = entityPhysicsShape->GetLocalBounds();
					const float entityColliderHeight = entityColliderBBox.GetSize().GetY();
					const double newEntityFeetY = ceilingScale;
					entityPosition.y = newEntityFeetY; // Probably don't need entity def Y offset

					const double newEntityPhysicsCenterY = newEntityFeetY + (entityColliderHeight * 0.50);
					const JPH::RVec3 newEntityPhysicsPosition(oldEntityPhysicsPosition.GetX(), static_cast<float>(newEntityPhysicsCenterY), oldEntityPhysicsPosition.GetZ());
					bodyInterface.SetPosition(entityPhysicsBodyID, newEntityPhysicsPosition, JPH::EActivation::Activate);
				}
			}
		}
	}
}

void EntityChunkManager::updateDeathStates(JPH::PhysicsSystem &physicsSystem, AudioManager &audioManager)
{
	JPH::BodyInterface &bodyInterface = physicsSystem.GetBodyInterface();

	// @todo citizens should actually leave a corpse but it's removed a moment afterwards when guards are called
	// @todo maybe split this loop into citizenEntityInstIDs and enemyEntityInstIDs

	for (EntityInstance &entityInst : this->entities.values)
	{
		if (!entityInst.canBeKilledInCombat())
		{
			continue;
		}

		EntityCombatState &combatState = this->combatStates.get(entityInst.combatStateID);
		if (!combatState.isDying)
		{
			continue;
		}

		const EntityInstanceID entityInstID = entityInst.instanceID;
		const EntityDefinition &entityDef = this->getEntityDef(entityInst.defID);
		const EntityAnimationDefinition &animDef = entityDef.animDef;
		const std::optional<int> deathAnimStateIndex = animDef.findStateIndex(EntityAnimationUtils::STATE_DEATH.c_str());
		if (!deathAnimStateIndex.has_value())
		{
			// No death animation.
			this->queueEntityDestroy(entityInstID, true);
			continue;
		}

		const bool entityLeavesCorpse = EntityUtils::leavesCorpse(entityDef);
		EntityAnimationInstance &animInst = this->animInsts.get(entityInst.animInstID);
		const bool inDeathAnim = animInst.currentStateIndex == *deathAnimStateIndex;
		if (!inDeathAnim)
		{
			// Start death animation.
			animInst.setStateIndex(*deathAnimStateIndex);

			if (entityLeavesCorpse)
			{
				const WorldDouble3 entityPosition = this->positions.get(entityInst.positionID);
				audioManager.playSoundOneShot(ArenaSoundName::BodyFall, entityPosition);
			}

			continue;
		}

		if (animInst.isFinished())
		{
			if (!combatState.isDead)
			{
				// Entity is now a corpse.
				combatState.isDying = false;
				combatState.isDead = true;

				if (entityLeavesCorpse)
				{
					JPH::BodyID &physicsBodyID = entityInst.physicsBodyID;
					if (!physicsBodyID.IsInvalid())
					{
						bodyInterface.RemoveBody(physicsBodyID);
						bodyInterface.DestroyBody(physicsBodyID);
						physicsBodyID = Physics::INVALID_BODY_ID;
					}
				}
				else
				{
					this->queueEntityDestroy(entityInstID, true);
				}
			}
		}
	}
}

void EntityChunkManager::updateVfx(WorldDouble3 playerPosition, double ceilingScale, const VoxelChunkManager &voxelChunkManager)
{
	std::vector<EntityInstanceID> vfxEntitiesToDestroy;
	for (const EntityInstanceID entityInstID : this->vfxEntityInstIDs)
	{
		const EntityInstance &entityInst = this->entities.get(entityInstID);
		const EntityAnimationInstance &animInst = this->animInsts.get(entityInst.animInstID);
		if (animInst.isFinished())
		{
			vfxEntitiesToDestroy.emplace_back(entityInstID);
			continue;
		}

		const WorldDouble3 entityPosition = this->positions.get(entityInst.positionID);
		const EntityDefinition &entityDef = this->getEntityDef(entityInst.defID);
		const VfxEntityDefinition &vfxEntityDef = entityDef.vfx;

		bool isProjectileOutsidePlayArea = false;
		if (vfxEntityDef.type == VfxEntityAnimationType::BowProjectile)
		{
			if (entityPosition.y < 0.0)
			{
				isProjectileOutsidePlayArea = true;
			}
		}
		else if (vfxEntityDef.type == VfxEntityAnimationType::SpellProjectile)
		{
			constexpr double maxSpellProjectileDistance = 100.0;
			constexpr double maxSpellProjectileDistanceSqr = maxSpellProjectileDistance * maxSpellProjectileDistance;

			const double spellProjectileDistanceSqr = (entityPosition - playerPosition).lengthSquared();
			if (spellProjectileDistanceSqr > maxSpellProjectileDistanceSqr)
			{
				isProjectileOutsidePlayArea = true;
			}
		}

		if (isProjectileOutsidePlayArea)
		{
			vfxEntitiesToDestroy.emplace_back(entityInstID);
		}
	}

	for (const EntityInstanceID entityInstID : vfxEntitiesToDestroy)
	{
		this->queueEntityDestroy(entityInstID, true); // @todo shouldn't need to notify chunk, it should just be a loose entity in entitychunkmanager
	}
}

EntityInstanceID EntityChunkManager::createEntity(const EntityInitInfo &initInfo, Random &random, JPH::PhysicsSystem &physicsSystem, Renderer &renderer)
{
	const EntityInstanceID entityInstID = this->entities.alloc();
	if (entityInstID < 0)
	{
		DebugLogError("Couldn't allocate EntityInstanceID.");
		return -1;
	}

	EntityInstance &entityInst = this->entities.get(entityInstID);

	// Register with chunk if possible.
	// @todo: not all entities should need registering, like vfx
	const ChunkInt2 chunkPos = VoxelUtils::worldPointToChunk(initInfo.feetPosition);
	EntityChunk *entityChunk = this->findChunkAtPosition(chunkPos);
	if (entityChunk != nullptr)
	{
		entityChunk->entityIDs.emplace_back(entityInstID);
	}

	const EntityDefinition &entityDef = this->getEntityDef(initInfo.defID);
	this->initializeEntity(entityInst, entityInstID, entityDef, entityDef.animDef, initInfo, random, physicsSystem, renderer);

	return entityInstID;
}

void EntityChunkManager::setEnemyBehaviorState(EntityInstanceID id, EntityEnemyBehaviorStateType stateType)
{
	EntityInstance &entityInst = this->entities.get(id);
	DebugAssert(entityInst.behaviorStateID >= 0);

	EntityBehaviorState &behaviorState = this->behaviorStates.get(entityInst.behaviorStateID);
	DebugAssert(behaviorState.type == EntityBehaviorStateType::Enemy);

	DebugNotImplemented();

	switch (stateType)
	{
	case EntityEnemyBehaviorStateType::Idle:
		break;
	case EntityEnemyBehaviorStateType::MovingToPlayer:
		// @todo change animation state to moving, let updateEnemyBehaviorStates() do the animation checks/changes in case of distance etc
		break;
	default:
		DebugNotImplemented();
		break;
	}
}

void EntityChunkManager::setCitizenBehaviorState(EntityInstanceID id, EntityCitizenBehaviorStateType stateType)
{
	EntityInstance &entityInst = this->entities.get(id);
	DebugAssert(entityInst.behaviorStateID >= 0);

	EntityBehaviorState &behaviorState = this->behaviorStates.get(entityInst.behaviorStateID);
	DebugAssert(behaviorState.type == EntityBehaviorStateType::Citizen);

	DebugNotImplemented();

	switch (stateType)
	{
	case EntityCitizenBehaviorStateType::Idle:
		// Idle is the "don't do anything at all" state, they just sit there until returned to a normal state like moving or talking.
		break;
	case EntityCitizenBehaviorStateType::Moving:
		// @todo change animation to moving, let updateCitizenBehaviorStates() do the animation checks/changes in case of distance etc
		break;
	case EntityCitizenBehaviorStateType::TalkingToPlayer:
		break;
	default:
		DebugNotImplemented();
		break;
	}
}

bool EntityChunkManager::anyCitizensNearby(WorldDouble3 position) const
{
	constexpr double distanceLimitSqr = PlayerConstants::SAFE_SLEEP_DISTANCE * PlayerConstants::SAFE_SLEEP_DISTANCE;

	for (const EntityInstanceID entityInstID : this->citizenEntityInstIDs)
	{
		const EntityInstance &entityInst = this->entities.get(entityInstID);
		const WorldDouble3 entityPosition = this->positions.get(entityInst.positionID);
		const double distanceSqr = (entityPosition - position).lengthSquared();
		if (distanceSqr <= distanceLimitSqr)
		{
			return true;
		}
	}

	return false;
}

bool EntityChunkManager::anyEnemiesNearby(WorldDouble3 position) const
{
	constexpr double distanceLimitSqr = PlayerConstants::SAFE_SLEEP_DISTANCE * PlayerConstants::SAFE_SLEEP_DISTANCE;

	for (const EntityInstanceID entityInstID : this->enemyEntityInstIDs)
	{
		const EntityInstance &entityInst = this->entities.get(entityInstID);
		const EntityCombatState &entityCombatState = this->combatStates.get(entityInst.combatStateID);
		if (entityCombatState.isInDeathState())
		{
			continue;
		}

		const WorldDouble3 entityPosition = this->positions.get(entityInst.positionID);
		const double distanceSqr = (entityPosition - position).lengthSquared();
		if (distanceSqr <= distanceLimitSqr)
		{
			return true;
		}
	}

	return false;
}

void EntityChunkManager::setVehicleOccupied(EntityInstanceID id, bool isOccupied)
{
	EntityInstance &entityInst = this->entities.get(id);
	EntityVehicleState &vehicleState = this->vehicleStates.get(entityInst.vehicleStateID);
	DebugAssert(vehicleState.isOccupied != isOccupied);
	vehicleState.isOccupied = isOccupied;
}

void EntityChunkManager::setVehicleSideViewEnabled(bool enabled)
{
	for (const EntityInstance &entityInst : this->entities.values)
	{
		if (!entityInst.isVehicle())
		{
			continue;
		}

		EntityAnimationInstance &animInst = this->animInsts.get(entityInst.animInstID);
		constexpr int idleStateIndex = 0;
		constexpr int idleSideStateIndex = 1;
		const int newStateIndex = enabled ? idleSideStateIndex : idleStateIndex;
		animInst.setStateIndex(newStateIndex);
	}
}

void EntityChunkManager::updatePrePhysicsStep(double dt, Span<const ChunkInt2> activeChunkPositions, Span<const ChunkInt2> newChunkPositions,
	Span<const ChunkInt2> freedChunkPositions, Player &player, const LevelDefinition *activeLevelDef, const LevelInfoDefinition *activeLevelInfoDef,
	const MapSubDefinition &mapSubDef, Span<const LevelDefinition> levelDefs, Span<const int> levelInfoDefIndices,
	Span<const LevelInfoDefinition> levelInfoDefs, const EntityGenInfo &entityGenInfo, const std::optional<CitizenGenInfo> &citizenGenInfo,
	double ceilingScale, Game &game)
{
	const VoxelChunkManager &voxelChunkManager = game.sceneManager.voxelChunkManager;
	JPH::PhysicsSystem &physicsSystem = game.physicsSystem;
	TextureManager &textureManager = game.textureManager;
	Renderer &renderer = game.renderer;
	AudioManager &audioManager = game.audioManager;
	Random &random = game.random;

	for (const ChunkInt2 chunkPos : freedChunkPositions)
	{
		const int chunkIndex = this->getChunkIndex(chunkPos);
		const EntityChunk &entityChunk = this->getChunkAtIndex(chunkIndex);
		for (const EntityInstanceID entityInstID : entityChunk.entityIDs)
		{
			this->queueEntityDestroy(entityInstID, false);
		}

		this->recycleChunk(chunkIndex);
	}

	const MapType mapType = mapSubDef.type;
	for (const ChunkInt2 chunkPos : newChunkPositions)
	{
		const VoxelChunk &voxelChunk = voxelChunkManager.getChunkAtPosition(chunkPos);
		const int spawnIndex = this->spawnChunk();
		EntityChunk &entityChunk = this->getChunkAtIndex(spawnIndex);
		entityChunk.init(chunkPos, voxelChunk.height);

		// Default to the active level def unless it's the wilderness which relies on this chunk coordinate.
		const LevelDefinition *levelDefPtr = activeLevelDef;
		const LevelInfoDefinition *levelInfoDefPtr = activeLevelInfoDef;
		if (mapType == MapType::Wilderness)
		{
			const MapDefinitionWild &mapDefWild = mapSubDef.wild;
			const int levelDefIndex = mapDefWild.getLevelDefIndex(chunkPos);
			levelDefPtr = &levelDefs[levelDefIndex];

			const int levelInfoDefIndex = levelInfoDefIndices[levelDefIndex];
			levelInfoDefPtr = &levelInfoDefs[levelInfoDefIndex];
		}

		this->populateChunk(entityChunk, voxelChunk, *levelDefPtr, *levelInfoDefPtr, mapSubDef, entityGenInfo, citizenGenInfo, ceilingScale, random, physicsSystem, textureManager, renderer);
	}

	// Free any unneeded chunks for memory savings in case the chunk distance was once large
	// and is now small. This is significant even for chunk distance 2->1, or 25->9 chunks.
	this->chunkPool.clear();

	const WorldDouble3 playerPosition = player.getEyePosition();
	const WorldDouble2 playerPositionXZ = playerPosition.getXZ();
	const bool isPlayerMoving = player.isMoving();

	const WeaponAnimationLibrary &weaponAnimLibrary = WeaponAnimationLibrary::getInstance();
	const WeaponAnimationDefinitionID weaponAnimDefID = player.getEquippedWeaponAnimationDefID();
	const WeaponAnimationDefinition &weaponAnimDef = weaponAnimLibrary.getDefinition(weaponAnimDefID);
	const WeaponAnimationInstance &weaponAnimInst = player.weaponAnimInst;
	const WeaponAnimationDefinitionState &weaponAnimDefState = weaponAnimDef.states[weaponAnimInst.currentStateIndex];
	const bool isPlayerWeaponSheathed = WeaponAnimationUtils::isSheathed(weaponAnimDefState);

	// @todo: this could support entities not registered to a chunk if we iterate over categories of entityInstIDs instead (all citizens, then all creatures, etc)
	// - at some point may want to store an EntityInstance bool like "isArbitrarySpawn" or something that says "I don't despawn with a chunk" for vfx and temporaries

	for (const ChunkInt2 chunkPos : activeChunkPositions)
	{
		const int chunkIndex = this->getChunkIndex(chunkPos);
		EntityChunk &entityChunk = this->getChunkAtIndex(chunkIndex);
		const VoxelChunk &voxelChunk = voxelChunkManager.getChunkAtPosition(chunkPos);
		this->updateFadedElevatedPlatforms(entityChunk, voxelChunk, ceilingScale, physicsSystem);
	}

	for (const EntityInstance &entityInst : this->entities.values)
	{
		EntityAnimationInstance &animInst = this->animInsts.get(entityInst.animInstID);
		animInst.update(dt);
	}

	this->occupiedVoxels.clear();
	for (const EntityInstance &entityInst : this->entities.values)
	{
		const EntityDefinition &entityDef = this->getEntityDef(entityInst.defID);
		const bool canOccupyVoxel = entityDef.type != EntityDefinitionType::Vfx;
		if (!canOccupyVoxel)
		{
			continue;
		}

		const WorldDouble3 entityPosition = this->positions.get(entityInst.positionID);
		const WorldDouble2 entityPositionXZ = entityPosition.getXZ();
		const WorldInt2 entityWorldVoxelXZ = VoxelUtils::pointToVoxel(entityPositionXZ);
		this->occupiedVoxels.emplace(entityWorldVoxelXZ, entityInst.instanceID);
	}

	this->updateCitizenBehaviors(dt, playerPositionXZ, isPlayerMoving, isPlayerWeaponSheathed, random, physicsSystem, voxelChunkManager);
	this->updateEnemyBehaviors(dt, playerPosition, player, game);

	if (player.vehicleState.isInVehicle())
	{
		const EntityInstance &vehicleEntityInst = this->entities.get(player.vehicleState.occupiedEntityInstID);
		WorldDouble3 &vehiclePosition = this->positions.get(vehicleEntityInst.positionID);
		vehiclePosition.x = playerPosition.x;
		vehiclePosition.z = playerPosition.z;
	}

	this->updateCreatureSounds(dt, playerPosition, random, audioManager);
	this->updateDeathStates(physicsSystem, audioManager);
	this->updateVfx(playerPosition, ceilingScale, voxelChunkManager);
}

void EntityChunkManager::updatePostPhysicsStep(const VoxelChunkManager &voxelChunkManager, JPH::PhysicsSystem &physicsSystem)
{
	JPH::BodyInterface &bodyInterface = physicsSystem.GetBodyInterface();

	for (const EntityInstanceID entityInstID : this->enemyEntityInstIDs)
	{
		EntityInstance &entityInst = this->entities.get(entityInstID);
		const EntityCombatState &combatState = this->combatStates.get(entityInst.combatStateID);
		if (combatState.isInDeathState())
		{
			continue;
		}

		const JPH::BodyID &physicsBodyID = entityInst.physicsBodyID;
		const JPH::RVec3 physicsPosition = bodyInterface.GetPosition(physicsBodyID);
		const JPH::ShapeRefC physicsShape = bodyInterface.GetShape(physicsBodyID);
		const JPH::AABox physicsColliderBBox = physicsShape->GetLocalBounds();
		const float physicsColliderHeight = physicsColliderBBox.GetSize().GetY();
		const float physicsColliderCenterToFeetDistance = physicsColliderHeight * 0.50f;

		const CoordDouble2 physicsCoord = VoxelUtils::worldPointToCoord(WorldDouble2(physicsPosition.GetX(), physicsPosition.GetZ()));
		const VoxelChunk *physicsVoxelChunk = voxelChunkManager.findChunkAtPosition(physicsCoord.chunk);

		bool isPhysicsPositionOverChasm = false;
		if (physicsVoxelChunk != nullptr)
		{
			const VoxelInt2 physicsVoxelXZ = VoxelUtils::pointToVoxel(physicsCoord.point);
			const VoxelInt3 physicsFloorVoxel(physicsVoxelXZ.x, 0, physicsVoxelXZ.y);

			const VoxelTraitsDefID physicsFloorVoxelTraitsDefID = physicsVoxelChunk->traitsDefIDs.get(physicsFloorVoxel.x, physicsFloorVoxel.y, physicsFloorVoxel.z);
			DebugAssertIndex(physicsVoxelChunk->traitsDefs, physicsFloorVoxelTraitsDefID);
			const VoxelTraitsDefinition &attemptedNextFloorVoxelTraitsDef = physicsVoxelChunk->traitsDefs[physicsFloorVoxelTraitsDefID];
			isPhysicsPositionOverChasm = attemptedNextFloorVoxelTraitsDef.type == ArenaVoxelType::Chasm;
		}

		WorldDouble3 &entityPosition = this->positions.get(entityInst.positionID);
		if (isPhysicsPositionOverChasm)
		{
			const JPH::RVec3 rewindedPhysicsPosition(entityPosition.x, physicsPosition.GetY(), entityPosition.z);
			bodyInterface.SetPosition(physicsBodyID, rewindedPhysicsPosition, JPH::EActivation::Activate);
		}
		else
		{
			const WorldDouble3 oldPosition = entityPosition;
			const WorldDouble3 newPosition(
				static_cast<SNDouble>(physicsPosition.GetX()),
				static_cast<double>(physicsPosition.GetY() - physicsColliderCenterToFeetDistance),
				static_cast<WEDouble>(physicsPosition.GetZ()));
			entityPosition = newPosition;
		}
	}

	auto updateEntityPositionToPhysicsPosition = [this, &bodyInterface](EntityInstanceID entityInstID)
	{
		const EntityInstance &entityInst = this->entities.get(entityInstID);
		const JPH::BodyID &physicsBodyID = entityInst.physicsBodyID;
		const JPH::RVec3 physicsPosition = bodyInterface.GetPosition(physicsBodyID);
		const JPH::ShapeRefC physicsShape = bodyInterface.GetShape(physicsBodyID);
		const JPH::AABox physicsColliderBBox = physicsShape->GetLocalBounds();
		const float physicsColliderHeight = physicsColliderBBox.GetSize().GetY();
		const float physicsColliderCenterToFeetDistance = physicsColliderHeight * 0.50f;

		WorldDouble3 &entityPosition = this->positions.get(entityInst.positionID);
		const WorldDouble3 oldPosition = entityPosition;
		const WorldDouble3 newPosition(
			static_cast<SNDouble>(physicsPosition.GetX()),
			static_cast<double>(physicsPosition.GetY() - physicsColliderCenterToFeetDistance),
			static_cast<WEDouble>(physicsPosition.GetZ()));
		entityPosition = newPosition;
	};

	for (const EntityInstanceID entityInstID : this->citizenEntityInstIDs)
	{
		updateEntityPositionToPhysicsPosition(entityInstID);
	}

	for (const EntityInstanceID entityInstID : this->vfxEntityInstIDs)
	{
		updateEntityPositionToPhysicsPosition(entityInstID);
	}

	// Refresh entity chunk caches. Doing it this way because managing transfer results was annoying.
	for (ChunkPtr &chunkPtr : this->activeChunks)
	{
		chunkPtr->entityIDs.clear();
	}

	EntityChunk *currentEntityChunk = nullptr;
	for (const EntityInstance &entityInst : this->entities.values)
	{
		if (entityInst.isQueuedForDestroy)
		{
			continue;
		}

		const EntityInstanceID entityInstID = entityInst.instanceID;
		const WorldDouble3 &entityPosition = this->positions.get(entityInst.positionID);
		const ChunkInt2 entityChunkPos = VoxelUtils::worldPointToChunk(entityPosition);
		if ((currentEntityChunk == nullptr) || (currentEntityChunk->position != entityChunkPos))
		{
			currentEntityChunk = this->findChunkAtPosition(entityChunkPos);
			if (currentEntityChunk == nullptr)
			{
				continue;
			}
		}

		currentEntityChunk->entityIDs.emplace_back(entityInstID);
	}
}

void EntityChunkManager::queueEntityDestroy(EntityInstanceID entityInstID, const ChunkInt2 *chunkToNotify)
{
	EntityInstance &entityInst = this->entities.get(entityInstID);
	if (entityInst.isQueuedForDestroy)
	{
		return;
	}

	entityInst.isQueuedForDestroy = true;
	this->destroyedEntityIDs.emplace_back(entityInstID);

	if (chunkToNotify != nullptr)
	{
		EntityChunk *entityChunk = this->findChunkAtPosition(*chunkToNotify);
		if (entityChunk != nullptr)
		{
			const auto cacheIter = std::find(entityChunk->entityIDs.begin(), entityChunk->entityIDs.end(), entityInstID);
			if (cacheIter != entityChunk->entityIDs.end())
			{
				entityChunk->entityIDs.erase(cacheIter);
			}
		}
	}

	const EntityDefinition &entityDef = this->getEntityDef(entityInst.defID);
	const EntityDefinitionType entityDefType = entityDef.type;

	std::vector<EntityInstanceID> *entityInstIDsToUpdate = nullptr;
	if (entityDefType == EntityDefinitionType::Enemy)
	{
		entityInstIDsToUpdate = &this->enemyEntityInstIDs;
	}
	else if (entityDefType == EntityDefinitionType::Citizen)
	{
		entityInstIDsToUpdate = &this->citizenEntityInstIDs;
	}
	else if (entityDefType == EntityDefinitionType::Vfx)
	{
		entityInstIDsToUpdate = &this->vfxEntityInstIDs;
	}

	if (entityInstIDsToUpdate != nullptr)
	{
		const auto idIter = std::find(entityInstIDsToUpdate->begin(), entityInstIDsToUpdate->end(), entityInstID);
		DebugAssert(idIter != entityInstIDsToUpdate->end());
		entityInstIDsToUpdate->erase(idIter);
	}
}

void EntityChunkManager::queueEntityDestroy(EntityInstanceID entityInstID, bool notifyChunk)
{
	const ChunkInt2 *chunkToNotify = nullptr;

	ChunkInt2 chunkPos;
	if (notifyChunk)
	{
		const EntityInstance &entityInst = this->entities.get(entityInstID);
		const WorldDouble3 entityPosition = this->positions.get(entityInst.positionID);
		chunkPos = VoxelUtils::worldPointToChunk(entityPosition);
		chunkToNotify = &chunkPos;
	}

	this->queueEntityDestroy(entityInstID, chunkToNotify);
}

void EntityChunkManager::queueEntitiesDestroyIf(const EntityInstancePredicate &predicate)
{
	for (const EntityInstance &entityInst : this->entities.values)
	{
		if (predicate(entityInst))
		{
			this->queueEntityDestroy(entityInst.instanceID, true);
		}
	}
}

void EntityChunkManager::endFrame(JPH::PhysicsSystem &physicsSystem, Renderer &renderer)
{
	JPH::BodyInterface &bodyInterface = physicsSystem.GetBodyInterface();

	for (const EntityInstanceID entityInstID : this->destroyedEntityIDs)
	{
		const EntityInstance &entityInst = this->entities.get(entityInstID);

		if (entityInst.positionID >= 0)
		{
			this->positions.free(entityInst.positionID);
		}

		if (entityInst.bboxID >= 0)
		{
			this->boundingBoxes.free(entityInst.bboxID);
		}

		if (entityInst.directionID >= 0)
		{
			this->directions.free(entityInst.directionID);
		}

		if (entityInst.animInstID >= 0)
		{
			this->animInsts.free(entityInst.animInstID);
		}

		if (entityInst.behaviorStateID >= 0)
		{
			this->behaviorStates.free(entityInst.behaviorStateID);
		}

		if (entityInst.combatStateID >= 0)
		{
			this->combatStates.free(entityInst.combatStateID);
		}

		if (entityInst.spellStateID >= 0)
		{
			this->spellStates.free(entityInst.spellStateID);
		}

		if (entityInst.npcNameID >= 0)
		{
			this->npcNames.free(entityInst.npcNameID);
		}

		if (entityInst.dialogueStateID >= 0)
		{
			this->dialogueStates.free(entityInst.dialogueStateID);
		}

		if (entityInst.paletteIndicesInstID >= 0)
		{
			this->paletteIndices.free(entityInst.paletteIndicesInstID);
		}

		if (entityInst.itemInventoryInstID >= 0)
		{
			this->itemInventories.free(entityInst.itemInventoryInstID);
		}

		if (entityInst.lockStateID >= 0)
		{
			this->lockStates.free(entityInst.lockStateID);
		}

		if (entityInst.vehicleStateID >= 0)
		{
			this->vehicleStates.free(entityInst.vehicleStateID);
		}

		const JPH::BodyID physicsBodyID = entityInst.physicsBodyID;
		if (!physicsBodyID.IsInvalid())
		{
			bodyInterface.RemoveBody(physicsBodyID);
			bodyInterface.DestroyBody(physicsBodyID);
		}

		if (entityInst.transformIndex >= 0)
		{
			RenderTransformHeap &transformHeap = this->transformHeaps[entityInst.transformHeapIndex];
			transformHeap.free(entityInst.transformIndex);
		}

		this->entities.free(entityInstID);
	}

	this->destroyedEntityIDs.clear();
}

void EntityChunkManager::clear(JPH::PhysicsSystem &physicsSystem, Renderer &renderer)
{
	for (ChunkPtr &chunkPtr : this->activeChunks)
	{
		for (const EntityInstanceID entityInstID : chunkPtr->entityIDs)
		{
			this->queueEntityDestroy(entityInstID, false);
		}
	}

	this->endFrame(physicsSystem, renderer);

	for (RenderTransformHeap &transformHeap : this->transformHeaps)
	{
		renderer.freeUniformBuffer(transformHeap.uniformBufferID);
	}

	this->transformHeaps.clear();

	this->recycleAllChunks();
}
