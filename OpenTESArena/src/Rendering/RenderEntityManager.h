#pragma once

#include <vector>

#include "RenderDrawCall.h"
#include "RenderMaterialUtils.h"
#include "RenderMeshInstance.h"
#include "RenderShaderUtils.h"
#include "../Entities/EntityAnimationLibrary.h"
#include "../Entities/EntityInstance.h"

#include "components/utilities/Buffer.h"
#include "components/utilities/Span.h"

class EntityChunkManager;
class EntityVisibilityChunkManager;
class Renderer;
class TextureManager;

struct EntityChunk;
struct RenderDrawCommandList;
struct RenderTransformHeap;

struct RenderEntityLoadedAnimation
{
	EntityDefID defID;
	Buffer<ScopedObjectTextureRef> textureRefs; // Linearized based on the anim def's keyframes.

	RenderEntityLoadedAnimation();

	void init(EntityDefID defID, Buffer<ScopedObjectTextureRef> &&textureRefs);
};

// For human enemies with an equipped weapon and armor. RenderEntityLoadedAnimation only supports unarmed/unarmored
// due to EntityDefID not having access to their inventory.
// @todo ideally this could be used for all entity animations, but we can't as long as EntityChunkManager has level-defined
// entity definitions. If EntityDefinitionLibrary could load all defs at init (including trees, tables, etc.) then this
// might work a lot easier.
struct RenderHumanEnemyLoadedAnimation
{
	EntityAnimationDefinitionID animDefID;
	Buffer<ScopedObjectTextureRef> textureRefs; // Linearized based on the anim def's keyframes.

	RenderHumanEnemyLoadedAnimation();

	void init(EntityAnimationDefinitionID animDefID, Buffer<ScopedObjectTextureRef> &&textureRefs);
};

struct RenderEntityPaletteIndicesEntry
{
	EntityPaletteIndicesInstanceID paletteIndicesInstanceID;
	ObjectTextureID textureID; // Palette indices as renderer texture.
	Buffer<RenderMaterialID> materialIDs; // Linearized animation material IDs.

	RenderEntityPaletteIndicesEntry();
};

class RenderEntityManager
{
private:
	std::vector<RenderEntityLoadedAnimation> anims;
	std::vector<RenderHumanEnemyLoadedAnimation> humanEnemyAnims;

	RenderMeshInstance meshInst; // Shared by all entities.
	std::vector<RenderEntityPaletteIndicesEntry> paletteIndicesEntries; // Unique to each citizen, contains allocated palette texture and material IDs.

	std::vector<RenderMaterial> materials; // Loaded for every non-citizen animation.

	// All accumulated draw calls from entities each frame. This is sent to the renderer.
	std::vector<RenderDrawCall> drawCallsCache;
	std::vector<RenderDrawCall> ghostDrawCallsCache;
	std::vector<RenderDrawCall> puddleSecondPassDrawCallsCache;

	int findLoadedAnimIndex(EntityDefID defID) const;
	int findLoadedHumanEnemyAnimIndex(EntityAnimationDefinitionID animDefID) const;

	int findMaterialIndex(RenderMaterialKey materialKey) const;
	void addMaterialIfUnique(RenderMaterialKey materialKey, Renderer &renderer);

	void loadMaterialsForChunkEntities(const EntityChunk &entityChunk, const EntityChunkManager &entityChunkManager, TextureManager &textureManager, Renderer &renderer);
public:
	RenderEntityManager();

	void init(const EntityAnimationLibrary &entityAnimLibrary, TextureManager &textureManager, Renderer &renderer);
	void shutdown(Renderer &renderer);

	// For entities not from the level itself (i.e. VFX). Note that this can't handle human enemies with weapons + armor because
	// the EntityDefID isn't aware of the inventory.
	void loadMaterialsForEntity(EntityDefID entityDefID, TextureManager &textureManager, Renderer &renderer);

	// For human enemies not from the level that are spawned by an encounter. Due to the number of equipment combinations,
	// these are loaded on demand per scene.
	int loadMaterialsForHumanEnemy(HumanEnemyEntityAnimationKey animKey, TextureManager &textureManager, Renderer &renderer);

	void populateCommandList(RenderDrawCommandList &commandList) const;

	void loadScene(TextureManager &textureManager, Renderer &renderer);

	void update(Span<const ChunkInt2> activeChunkPositions, Span<const ChunkInt2> newChunkPositions, const RenderCamera &camera,
		const VoxelDouble2 &cameraDirXZ, double ceilingScale, const EntityChunkManager &entityChunkManager,
		const EntityVisibilityChunkManager &entityVisChunkManager, Span<RenderTransformHeap> transformHeaps, TextureManager &textureManager,
		Renderer &renderer);

	// End of frame clean-up.
	void endFrame();

	// Clears all allocated rendering resources.
	void unloadScene(Renderer &renderer);
};
