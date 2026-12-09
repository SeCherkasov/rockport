#include "game/file/archives/chunk_loader.h"
#include "game/anim/directory/world_animation_chunks.h"
#include "game/world/legacy/visiblesectionmanager.h"

#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

namespace nfs::file {

namespace default_chunk_entries {
using Handler = ChunkLoaderRegistration::Handler;

// The fixed callbacks use one cdecl chunk argument and report acceptance
// through EAX. Keep the existing physical entries for the raw callbacks.
#define NFS_CHUNK_HANDLER(name, address) extern Handler name __asm__(NFS_ASM_CODE(address))
NFS_CHUNK_HANDLER(RegisterFrontendChunk, 5840560);
NFS_CHUNK_HANDLER(LoadAnimations, 4493616);
NFS_CHUNK_HANDLER(LoadSkeleton, 4502208);
NFS_CHUNK_HANDLER(LoadAnimationScene, 4515120);
NFS_CHUNK_HANDLER(LoadAnimationDirectory, 4495280);
NFS_CHUNK_HANDLER(LoadWorldAnimationDirectory, 4520400);
NFS_CHUNK_HANDLER(LoadWorldAnimationInstance, 4518016);
NFS_CHUNK_HANDLER(LoadRenderBlock, 5231408);
NFS_CHUNK_HANDLER(LoadChunk_756a90, 7694992);
NFS_CHUNK_HANDLER(LoadFrontendHashTable, 5761376);
NFS_CHUNK_HANDLER(LoadStreamedMembers, 7522992);
NFS_CHUNK_HANDLER(LoadFrontendMessage, 5790368);
NFS_CHUNK_HANDLER(LoadSplineChunk, 6673568);
NFS_CHUNK_HANDLER(LoadCameraChunk, 4688096);
NFS_CHUNK_HANDLER(LoadSoundStitches, 4997872);
NFS_CHUNK_HANDLER(LoadFrontendPresetCars, 7635088);
NFS_CHUNK_HANDLER(LoadParameterMaps, 7727376);
NFS_CHUNK_HANDLER(LoadCollisionAssets, 6598016);
NFS_CHUNK_HANDLER(LoadCarPhysics, 6844992);
NFS_CHUNK_HANDLER(LoadTaggedChunk, 6598112);
NFS_CHUNK_HANDLER(MatchKnownChunkKind, 6654320);
NFS_CHUNK_HANDLER(UnloadFrontendFont, 5876752);
NFS_CHUNK_HANDLER(UnloadEventManagerChunk, 7516704);
NFS_CHUNK_HANDLER(UnloadAnimations, 4506800);
NFS_CHUNK_HANDLER(UnloadSkeleton, 4510000);
NFS_CHUNK_HANDLER(UnloadAnimationScene, 4500720);
NFS_CHUNK_HANDLER(UnloadAnimationDirectory, 4495376);
NFS_CHUNK_HANDLER(UnloadWorldAnimationEntities, 4520272);
NFS_CHUNK_HANDLER(UnloadWorldAnimationDirectory, 4520560);
NFS_CHUNK_HANDLER(UnloadWorldAnimationInstance, 4518128);
NFS_CHUNK_HANDLER(ClearRenderBlock, 5231728);
NFS_CHUNK_HANDLER(UnloadCarInfo, 7633296);
NFS_CHUNK_HANDLER(UnloadFrontendHashTable, 5684496);
NFS_CHUNK_HANDLER(UnloadStreamedMembers, 7523136);
NFS_CHUNK_HANDLER(CloseFrontendScreen, 5790432);
NFS_CHUNK_HANDLER(UnloadSplineChunk, 6677840);
NFS_CHUNK_HANDLER(UnloadCameraChunk, 4717376);
NFS_CHUNK_HANDLER(UnloadSoundStitches, 5012720);
NFS_CHUNK_HANDLER(UnloadFrontendPresetCars, 7635168);
NFS_CHUNK_HANDLER(UnloadParameterMaps, 7728048);
NFS_CHUNK_HANDLER(UnloadCollisionAssets, 6598064);
NFS_CHUNK_HANDLER(UnloadBounds, 6829424);
NFS_CHUNK_HANDLER(UnloadTaggedChunk, 6598144);
#undef NFS_CHUNK_HANDLER
}  // namespace default_chunk_entries

namespace {

using Handler = ChunkLoaderRegistration::Handler;

// The trigger handlers decline both dispatch passes; each has its own table entry.
__attribute__((naked, noipa)) int SkipLegacyTriggerLoad(void*) {
    asm volatile("xorl %%eax, %%eax\n\tret" ::: "eax", "cc");
}

__attribute__((naked, noipa)) int SkipLegacyTriggerUnload(void*) {
    asm volatile("xorl %%eax, %%eax\n\tret" ::: "eax", "cc");
}

constexpr unsigned kHandlerCount = 26;

constexpr Handler* kDefaultLoadHandlers[] = {
    &default_chunk_entries::RegisterFrontendChunk,
    &world::VisibleSectionManager::LoadEventManagerChunk,
    &world::VisibleSectionManager::LoadRegisteredChunk,
    &default_chunk_entries::LoadAnimations,
    &default_chunk_entries::LoadSkeleton,
    &default_chunk_entries::LoadAnimationScene,
    &default_chunk_entries::LoadAnimationDirectory,
    &anim::WorldAnimationChunks::LoadEntities,
    &default_chunk_entries::LoadWorldAnimationDirectory,
    &anim::WorldAnimationChunks::LoadTreeEntry,
    &default_chunk_entries::LoadWorldAnimationInstance,
    &default_chunk_entries::LoadRenderBlock,
    &default_chunk_entries::LoadChunk_756a90,
    &default_chunk_entries::LoadFrontendHashTable,
    &default_chunk_entries::LoadStreamedMembers,
    &default_chunk_entries::LoadFrontendMessage,
    &default_chunk_entries::LoadSplineChunk,
    &default_chunk_entries::LoadCameraChunk,
    &default_chunk_entries::LoadSoundStitches,
    &default_chunk_entries::LoadFrontendPresetCars,
    &default_chunk_entries::LoadParameterMaps,
    &default_chunk_entries::LoadCollisionAssets,
    &default_chunk_entries::LoadCarPhysics,
    &SkipLegacyTriggerLoad,
    &default_chunk_entries::LoadTaggedChunk,
    &default_chunk_entries::MatchKnownChunkKind,
};
static_assert(sizeof(kDefaultLoadHandlers) == kHandlerCount * sizeof(Handler*));

constexpr Handler* kDefaultUnloadHandlers[] = {
    &default_chunk_entries::UnloadFrontendFont,
    &default_chunk_entries::UnloadEventManagerChunk,
    &world::VisibleSectionManager::UnloadRegisteredChunk,
    &default_chunk_entries::UnloadAnimations,
    &default_chunk_entries::UnloadSkeleton,
    &default_chunk_entries::UnloadAnimationScene,
    &default_chunk_entries::UnloadAnimationDirectory,
    &default_chunk_entries::UnloadWorldAnimationEntities,
    &default_chunk_entries::UnloadWorldAnimationDirectory,
    &anim::WorldAnimationChunks::UnloadTree,
    &default_chunk_entries::UnloadWorldAnimationInstance,
    &default_chunk_entries::ClearRenderBlock,
    &default_chunk_entries::UnloadCarInfo,
    &default_chunk_entries::UnloadFrontendHashTable,
    &default_chunk_entries::UnloadStreamedMembers,
    &default_chunk_entries::CloseFrontendScreen,
    &default_chunk_entries::UnloadSplineChunk,
    &default_chunk_entries::UnloadCameraChunk,
    &default_chunk_entries::UnloadSoundStitches,
    &default_chunk_entries::UnloadFrontendPresetCars,
    &default_chunk_entries::UnloadParameterMaps,
    &default_chunk_entries::UnloadCollisionAssets,
    &default_chunk_entries::UnloadBounds,
    &SkipLegacyTriggerUnload,
    &default_chunk_entries::UnloadTaggedChunk,
    &default_chunk_entries::MatchKnownChunkKind,
};
static_assert(sizeof(kDefaultUnloadHandlers) == kHandlerCount * sizeof(Handler*));

Handler* const volatile* DefaultHandlers(bool loading) {
    return loading ? kDefaultLoadHandlers : kDefaultUnloadHandlers;
}

int Dispatch(ChunkHeader* chunk, bool loading) {
    const unsigned id = chunk->id;
    if (id == 0) {
        return 1;
    }
    if (auto* registration = ChunkLoaderRegistry::Find(id)) {
        return (loading ? registration->load : registration->unload)(chunk);
    }
    Handler* const volatile* const handlers = DefaultHandlers(loading);
    for (unsigned index = 0; index != kHandlerCount; ++index) {
        if (handlers[index](chunk) != 0) {
            return 1;
        }
    }
    return 0;
}

}  // namespace

ChunkLoaderRegistration* ChunkLoaderRegistry::Find(unsigned id) {
    const unsigned bucket = BucketIndex(id);
    auto** const buckets = Opaque(&Heads()[0]);
    for (auto* entry = buckets[bucket]; entry != nullptr; entry = entry->next) {
        if (entry->id == id) {
            return entry;
        }
    }
    return nullptr;
}

int ChunkLoaderRegistry::Load(ChunkHeader* chunk) { return Dispatch(chunk, true); }
int ChunkLoaderRegistry::Unload(ChunkHeader* chunk) { return Dispatch(chunk, false); }

}  // namespace nfs::file

namespace nfs::leaf18 {
void* FindHashed_45d650(unsigned id) { return file::ChunkLoaderRegistry::Find(id); }
}
namespace nfs::file {
int LoadChunkEntry(void* chunk) {
    return ChunkLoaderRegistry::Load(static_cast<ChunkHeader*>(chunk));
}
int UnloadChunkEntry(void* chunk) {
    return ChunkLoaderRegistry::Unload(static_cast<ChunkHeader*>(chunk));
}
}
NFS_BIND_CODE(0x0045d650, nfs::leaf18::FindHashed_45d650);
NFS_DIAGNOSTIC_CODE(0x0045d650, nfs::leaf18::FindHashed_45d650);
NFS_BIND_CODE(0x0064a8b0, nfs::file::LoadChunkEntry);
NFS_DIAGNOSTIC_CODE(0x0064a8b0, nfs::file::LoadChunkEntry);
NFS_BIND_CODE(0x0064a910, nfs::file::UnloadChunkEntry);
NFS_DIAGNOSTIC_CODE(0x0064a910, nfs::file::UnloadChunkEntry);

NFS_BIND_CODE(0x007670d0, nfs::file::SkipLegacyTriggerLoad);
NFS_DIAGNOSTIC_CODE(0x007670d0, nfs::file::SkipLegacyTriggerLoad);

NFS_BIND_CODE(0x007670e0, nfs::file::SkipLegacyTriggerUnload);
NFS_DIAGNOSTIC_CODE(0x007670e0, nfs::file::SkipLegacyTriggerUnload);
