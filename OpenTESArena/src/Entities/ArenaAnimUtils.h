#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

#include "../Assets/ArenaTypes.h"
#include "../Assets/INFFile.h"
#include "../Entities/EntityAnimationDefinition.h"
#include "../Utilities/Palette.h"

class ArenaRandom;
class BinaryAssetLibrary;
class CFAFile;
class CharacterClassLibrary;
class TextureManager;

enum class ArenaNpcPersonalityType;
enum class MapType;

struct ExeData;
struct ItemInventory;

// Helper values for working with the original animations. These may or may not be directly
// referencing original values and may only exist for convenience in the new engine.
namespace ArenaAnimUtils
{
	// Number of directions a .CFA entity can face.
	constexpr int Directions = 8;

	// First mirrored animation ID that requires a mapping to a non-mirrored ID for use
	// with a creature .CFA file.
	constexpr int FirstMirroredAnimID = 6;

	// Animation values for static .DFA files.
	constexpr double StaticIdleSecondsPerFrame = 1.0 / 12.0;
	constexpr double StaticActivatedSecondsPerFrame = StaticIdleSecondsPerFrame;
	constexpr bool StaticIdleLoop = true;
	constexpr bool StaticActivatedLoop = StaticIdleLoop;

	// Animation values for creatures with .CFA files.
	constexpr double CreatureIdleSecondsPerFrame = 1.0 / 12.0;
	constexpr double CreatureLookSecondsPerFrame = 1.0 / 8.0;
	constexpr double CreatureWalkSecondsPerFrame = 1.0 / 12.0;
	constexpr double CreatureAttackSecondsPerFrame = 1.0 / 14.0;
	constexpr double CreatureAttackSpellSecondsPerFrame = CreatureAttackSecondsPerFrame * 3.0;
	constexpr double CreatureDeathSecondsPerFrame = 1.0 / 12.0;
	constexpr int CreatureAttackFrameIndex = 10;
	constexpr bool CreatureIdleLoop = true;
	constexpr bool CreatureLookLoop = false;
	constexpr bool CreatureWalkLoop = true;
	constexpr bool CreatureAttackLoop = false;
	constexpr bool CreatureAttackSpellLoop = false;
	constexpr bool CreatureDeathLoop = false;
	constexpr int CreatureIdleIndices[] = { 0 };
	constexpr int CreatureLookIndices[] = { 6, 0, 7, 0 };
	constexpr int CreatureWalkIndices[] = { 0, 1, 2, 3, 4, 5 };
	constexpr int CreatureAttackIndices[] = { 8, 9, 10, 11 };
	constexpr int CreatureAttackSpellIndices[] = { 0 };

	// Animation values for human enemies with .CFA files.
	constexpr double HumanIdleSecondsPerFrame = CreatureIdleSecondsPerFrame;
	constexpr double HumanWalkSecondsPerFrame = CreatureWalkSecondsPerFrame;
	constexpr double HumanAttackSecondsPerFrame = CreatureAttackSecondsPerFrame;
	constexpr double HumanDeathSecondsPerFrame = CreatureDeathSecondsPerFrame;
	constexpr bool HumanIdleLoop = CreatureIdleLoop;
	constexpr bool HumanWalkLoop = CreatureWalkLoop;
	constexpr bool HumanAttackLoop = CreatureAttackLoop;
	constexpr bool HumanDeathLoop = CreatureDeathLoop;
	constexpr int HumanIdleIndices[] = { 0 };
	constexpr int HumanWalkIndices[] = { 0, 1, 2, 3, 4, 5 };
	const std::string HumanDeathFilename = "DEADBODY.IMG";

	// Animation values for citizens with .CFA files.
	constexpr double CitizenIdleSecondsPerFrame = 1.0 / 3.0;
	constexpr double CitizenWalkSecondsPerFrame = 1.0 / 12.0;
	const bool CitizenIdleLoop = HumanIdleLoop;
	const bool CitizenWalkLoop = HumanWalkLoop;
	constexpr int CitizenIdleIndices[] = { 6, 7, 8 };
	constexpr int CitizenWalkIndices[] = { 0, 1, 2, 3, 4, 5 };

	// Animation values for containers.
	const std::string PlayerItemDropContainerFilename = "EQUIPMEN.IMG";

	// Animation values for VFX like spells and melee strikes.
	constexpr double VfxIdleSecondsPerFrame = 1.0 / 12.0;

	// The final boss is sort of a special case. Their *ITEM index is at the very end of 
	// human enemies, but they are treated like a creature.
	bool isFinalBossIndex(ArenaItemIndex itemIndex);

	// *ITEM 32 to 54 are creatures (rat, goblin, etc.). The final boss is a special case.
	bool isCreatureIndex(ArenaItemIndex itemIndex, bool *outIsFinalBoss);

	// *ITEM 55 to 72 are human enemies (guard, wizard, etc.).
	bool isHumanEnemyIndex(ArenaItemIndex itemIndex);

	// Blacksmith/bartender/wizard/priest in their respective interior. Shares item index with wilderness den.
	bool isNpcShopkeeper(ArenaItemIndex itemIndex, MapType mapType);

	bool isNpcBeggar(ArenaItemIndex itemIndex);
	bool isNpcFirebreather(ArenaItemIndex itemIndex);
	bool isNpcProstitute(ArenaItemIndex itemIndex);
	bool isNpcProstitute2(ArenaItemIndex itemIndex);
	bool isNpcJester(ArenaItemIndex itemIndex);
	bool isNpcStreetVendor(ArenaItemIndex itemIndex);
	bool isNpcMusician(ArenaItemIndex itemIndex);
	bool isNpcPriest(ArenaItemIndex itemIndex);
	bool isNpcThief(ArenaItemIndex itemIndex);
	bool isNpcSnakeCharmer(ArenaItemIndex itemIndex);
	bool isNpcStreetVendorAlchemist(ArenaItemIndex itemIndex);
	bool isNpcWizard(ArenaItemIndex itemIndex);

	bool isNpcTavernPatron(ArenaItemIndex itemIndex);

	bool isWildernessDen(ArenaItemIndex itemIndex, MapType mapType);
	
	constexpr ArenaItemIndex BoatItemIndex = 14;
	bool isBoat(ArenaItemIndex itemIndex);

	// For NPCs that can talk about themselves/directions/rumors.
	std::optional<ArenaNpcPersonalityType> tryGetStaticNpcPersonalityType(ArenaItemIndex itemIndex);

	// For NPCs that provide services.
	std::optional<ArenaShopkeeperType> tryGetShopkeeperType(ArenaItemIndex itemIndex, ArenaInteriorType interiorType);

	constexpr ArenaItemIndex LockedChestItemIndex = 7;
	constexpr ArenaItemIndex UnlockedChestItemIndex = 8;
	bool isLockedHolderContainerIndex(ArenaItemIndex itemIndex);
	bool isUnlockedHolderContainerIndex(ArenaItemIndex itemIndex);
	bool isLockableContainerFlatIndex(ArenaFlatIndex flatIndex, const INFFile &inf);
	bool isTreasurePileContainerIndex(ArenaItemIndex itemIndex);
	bool isContainerIndex(ArenaItemIndex itemIndex);

	// Returns whether the given flat index is for a static or dynamic entity.
	bool isDynamicEntity(ArenaFlatIndex flatIndex, const INFFile &inf);

	bool isGhost(int creatureIndex);

	// The first creature's *ITEM index (rat).
	constexpr ArenaItemIndex FirstCreatureItemIndex = 32;

	constexpr ArenaItemIndex KeyItemIndex = 1;
	constexpr ArenaItemIndex QuestItemIndex = 13;

	// Creature IDs are 1-based (rat=1, goblin=2, etc.).
	int getCreatureIDFromItemIndex(ArenaItemIndex itemIndex);

	// Converts the 1-based creature ID to an index usable with .exe data arrays.
	int getCreatureIndexFromID(int creatureID);

	// Character classes (mage, warrior, etc.) used by human enemies.
	int getCharacterClassIndexFromItemIndex(ArenaItemIndex itemIndex);

	// Streetlights are hardcoded in the original game to flat index 29. This lets the
	// game give them a light source and toggle them between on and off states.
	constexpr ArenaFlatIndex StreetLightActiveIndex = 29;
	constexpr ArenaFlatIndex StreetLightInactiveIndex = 30;
	bool isStreetLightFlatIndex(ArenaFlatIndex flatIndex, MapType mapType);

	// Ruler flats are either a king or queen.
	constexpr ArenaFlatIndex RulerKingIndex = 0;
	constexpr ArenaFlatIndex RulerQueenIndex = 1;
	bool isRulerFlatIndex(ArenaFlatIndex flatIndex, ArenaInteriorType interiorType);

	// Original sprite scaling function. Takes sprite texture dimensions and scaling
	// value and outputs dimensions for the final displayed entity.
	void getBaseFlatDimensions(int width, int height, uint16_t scale, int *baseWidth, int *baseHeight);

	// Scaler for world-space dimensions depending on special .INF-related modifiers.
	double getDimensionModifier(const INFFlat &flatData);

	// Returns whether the given original animation state ID would be for a mirrored animation.
	// Animation state IDs are 1-based, 1 being the entity looking at the player.
	bool isAnimDirectionMirrored(int animDirectionID);

	// Given a creature direction anim ID like 7, will return the index of the non-mirrored anim.
	int getDynamicEntityCorrectedAnimDirID(int animDirectionID, bool *outIsMirrored);

	// Works for both creature and human enemy filenames.
	bool trySetDynamicEntityFilenameDirection(std::string &filename, int animDirectionID);

	// Writes the value of the animation direction to the filename if possible.
	bool trySetCitizenFilenameDirection(std::string &filename, int animDirectionID);

	// Gets the sprite type for a human depending on their class and equipped armor. If no inventory is provided
	// then this acts as the fallback/default animation type.
	ArenaHumanAnimationType getHumanAnimationType(int originalClassIndex, const ItemInventory *inventory, const CharacterClassLibrary &charClassLibrary);

	// Writes the gender data into the given filename if possible.
	bool trySetHumanFilenameGender(std::string &filename, bool isMale);

	// Writes the human type data into the given filename if possible.
	bool trySetHumanFilenameType(std::string &filename, const std::string_view type);

	// Writes out static entity animation data to animation states.
	bool tryMakeStaticEntityAnims(ArenaFlatIndex flatIndex, MapType mapType,
		const std::optional<ArenaInteriorType> &interiorType, const std::optional<bool> &rulerIsMale,
		const INFFile &inf, TextureManager &textureManager, EntityAnimationDefinition *outAnimDef);

	// Writes out creature animation data to animation states.
	bool tryMakeDynamicEntityCreatureAnims(int creatureID, const ExeData &exeData,
		TextureManager &textureManager, EntityAnimationDefinition *outAnimDef);

	// Writes out human enemy animation data to animation states.
	bool tryMakeDynamicEntityHumanAnims(ArenaHumanAnimationType humanAnimType, bool isMale, ArenaWeaponTypeID weaponTypeID,
		const CharacterClassLibrary &charClassLibrary, const BinaryAssetLibrary &binaryAssetLibrary, TextureManager &textureManager,
		EntityAnimationDefinition *outAnimDef);

	// Writes out dynamic entity animation data to animation states. Use this when the dynamic
	// entity type (creature, human, etc.) is unknown.
	bool tryMakeDynamicEntityAnims(ArenaFlatIndex flatIndex, const std::optional<bool> &isMale,
		const INFFile &inf, const CharacterClassLibrary &charClassLibrary,
		const BinaryAssetLibrary &binaryAssetLibrary, TextureManager &textureManager,
		EntityAnimationDefinition *outAnimDef);

	// Writes out citizen animation data to animation states.
	bool tryMakeCitizenAnims(ArenaClimateType climateType, bool isMale, const ExeData &exeData,
		TextureManager &textureManager, EntityAnimationDefinition *outAnimDef);

	// Writes out animation for player item drop pile.
	bool tryMakePlayerItemDropContainerAnim(const std::string &animFilename, TextureManager &textureManager, EntityAnimationDefinition *outAnimDef);

	// Writes out animation for spell projectile, explosion, or melee VFX.
	bool tryMakeVfxAnim(const std::string &animFilename, bool isLooping, bool isAspectCorrected, TextureManager &textureManager, EntityAnimationDefinition *outAnimDef);

	// Transforms the palette indices used for a citizen's clothes and skin. The given seed value is
	// "pure random" and can essentially be anything.
	PaletteIndices transformCitizenColors(int originalRaceIndex, uint16_t seed, const ExeData &exeData);
}
