#pragma once

#include <string>

struct EnemyEntityHumanDefinition;
struct HumanEnemyEntityAnimationKey;
struct ItemInventory;

namespace EntityAnimationUtils
{
	const std::string STATE_IDLE = "Idle";
	const std::string STATE_IDLE_SIDE = "Idle Side";
	const std::string STATE_LOOK = "Look";
	const std::string STATE_WALK = "Walk";
	const std::string STATE_ATTACK = "Attack";
	const std::string STATE_ATTACK_SPELL = "Attack Spell";
	const std::string STATE_DEATH = "Death";
	const std::string STATE_ACTIVATED = "Activated";
	const std::string STATE_LOCKED = "Locked";
	const std::string STATE_UNLOCKED = "Unlocked";

	// Max length of animation state name.
	constexpr int NAME_LENGTH = 32;

	constexpr int SPELL_TYPE_COUNT = 12;
	constexpr int PHYSICAL_HIT_VFX_COUNT = 3;

	// For the currently equipped weapon + armor of a human enemy.
	HumanEnemyEntityAnimationKey makeHumanEnemyAnimationKey(const EnemyEntityHumanDefinition &humanEnemyDef, const ItemInventory &inventory);
}
