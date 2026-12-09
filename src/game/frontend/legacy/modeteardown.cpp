#include "game/world/roads/current_track.h"
#include "game/runtime/flow/manager.h"
#include "game/file/cache/bfile_cache.h"
#include "game/world/roads/trackstreamer.h"
#include "game/file/archives/resource_file.h"
#include "game/frontend/manager/resources.h"
#include "game/frontend/resources/hud_resource_manager.h"
#include "game/world/collision/collision_world_state.h"
#include "game/world/streaming/track_streamer_loading_lifetime.h"
#include "game/world/streaming/track_streaming_completion.h"
#include "game/file/archives/stream_pack_entry_residency.h"
#include "game/memory/pools/slotpool_manager.h"
#include "game/render/particles/emittersystem.h"
#include "game/file/async/queued_file_service.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/world/streaming/regionloader.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include "game/memory/pools/objpool.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
void UnloadInGame_4d1a40();
}  // namespace nfs::audio
namespace nfs::leaf18 {
bool TestGlobals_4b8c40();
}  // namespace nfs::leaf18
namespace nfs::world {
void* FindByCode_722840(int code);
}  // namespace nfs::world



// 0x00664250, 468 bytes, thiscall, bare `ret` -- `this` in ecx (`mov edi,ecx`
// at 0x00664253) and no stack words. Three callers: 0x00667250, 0x006672D0 and
// 0x00667340.
//
// The body tears a mode down. It stamps the mode word at 0x00925E90 with an
// eight, spins the loader until it says it has nothing left, gives five
// globals back, unhooks and frees the three streamed objects the caller holds,
// clears the four fields and starts the next mode.
//
// Two of the calls are made with an object address in ecx that the target
// never reads: 0x0078A160 is a bare `jmp 0x0078A060`, whose first instruction
// is `mov ecx,ds:0x9B3890`, and 0x004B8C40 opens on `mov eax,ds:0x91236C`.
// MSVC loaded ecx for them all the same. Those two loads are dead and are not
// reproduced; the address they carried, 0x00911FA8, is still read for
// 0x004D0610 in the loop below.
//
// The step handed to 0x004D0610 is `push 0x3dcccccd` -- the bits of 0.1f. It
// is passed as those bits rather than as a float so that nothing may round it
// on the way.
//
// The unhook-and-free block appears three times over, at 0x00664310,
// 0x00664352 and 0x00664398, once for each of +0x14, +0xC and +0x8. Every copy
// waits on +0x30 of the object first -- `while (!ready) Pump();`, and the
// original asks once before the loop, which is what the shape below says --
// then takes the object out of its ring (+0x0 is the next link and +0x4 the
// previous), runs 0x00658EE0 on it and gives it back to the pool at
// 0x00925878. The fourth field, +0x10, goes to 0x00663F00 instead, which does
// its own null check and its own waiting.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

inline void* Object(unsigned address) {
    return reinterpret_cast<void*>(address);
}

// The mode word, the same one 0x00542670 reads.
constexpr auto kMode = NFS_DATA_LOCATION(publishedGameFlow, 0x20);
// The object every one of the first two calls is made on.
// The pool the three unhooked objects go back to.
constexpr auto kNodePool = NFS_DATA_LOCATION(bss_00925878);
// The counter the body steps on its way out.
constexpr auto kTeardowns = NFS_DATA_LOCATION(data_008F8688);

// 0x00728730: thiscall, no stack words. Ours: ShutdownTrackStreaming.
// 0x0050AF20: thiscall, no stack words, bare `ret`. Still the original's.
// 0x0078A160, 0x00660D90, 0x004D1A40 and 0x006626B0: cdecl, no arguments.
// 0x00661AA0 is ours: nfs::file::StartQueuedLoads_661aa0.
using VoidFn = void();
// 0x006626B0 answers in eax; the named seats drop it.

// 0x004B8C40: cdecl, no arguments. Ours: nfs::leaf18::TestGlobals_4b8c40.
using BusyFn = bool();
// 0x004D0610: thiscall, one stack word, `ret 0x4`. Still the original's; the
// word is a float, and it is handed over as its bits.
using StepFn = void NFS_THISCALL(void* self, unsigned step);
// 0x00663F00: ResourceFile::Unload owns the null guard and waiting.

// 0x00730BF0: thiscall, two stack words, `ret 0x8`. Still the original's.
// 0x00722840: cdecl, one stack word. Ours: nfs::world::FindByCode_722840.
using FindFn = void*(int code);

// 0x00664310, 0x00664352 and 0x00664398: the same block, three times over.
__attribute__((always_inline)) inline void UnhookAndFree(void* object) {
    if (object == nullptr) {
        return;
    }

    while (At<unsigned>(object, 0x30) == 0u) {
        ::nfs::file::ResourceLoading::Service();
    }

    void* const previous = At<void*>(object, 0x4);
    void* const next = At<void*>(object, 0x0);
    At<void*>(previous, 0x0) = next;
    At<void*>(next, 0x4) = previous;

    static_cast<::nfs::file::ResourceFile*>(object)->Destroy();
    ::nfs::memory::ObjPool::ReleaseObjectTo(
        static_cast<::nfs::memory::ObjPool*>(Global<void*>(NFS_LOCATION_ADDRESS(kNodePool))), object);
}

}  // namespace

void NFS_THISCALL RegionLoader_Unload(void* self) {
    auto* const regionloader = static_cast<::nfs::world::RegionLoader*>(self);
    Global<unsigned>(NFS_LOCATION_ADDRESS(kMode)) = 8u;

    ::nfs::world::ShutdownTrackStreaming(
        &::nfs::world::TrackStreamer::Current());
    render::EmitterSystem::Current().ClearTransientEffects();
    ::nfs::world::CollisionWorldState::Shutdown();

    // 0x0066428E: the loader is asked, and pumped until it stops answering.
    while (::nfs::Named<BusyFn>(&::nfs::leaf18::TestGlobals_4b8c40)()) {
        ::nfs::CodeAt<StepFn>(0x004d0610u)(NFS_OBJ(bss_00911FA8, .field_00),
                                               0x3dcccccdu);  // 0.1f
        ::nfs::file::QueuedFileService::CheckCallbacks();
        ::nfs::file::QueuedFileService::StartLoads();
    }

    ::nfs::Named<VoidFn>(&::nfs::audio::UnloadInGame_4d1a40)();

    HudTexturePackages::Shared().ReleaseEntries();
    ::nfs::file::StreamPackEntryResidency::ReleaseTexturePackEntries(
        static_cast<const char*>(Global<void*>(NFS_AT(data_008F7ED4))));

    UnhookAndFree(regionloader->field_14);
    UnhookAndFree(regionloader->field_c);

    void* const dropped = regionloader->field_10;
    if (dropped != nullptr) {
        ::nfs::file::ResourceFile::Unload(
            static_cast<::nfs::file::ResourceFile*>(dropped));
    }

    UnhookAndFree(regionloader->field_8);

    regionloader->field_14 = nullptr;
    regionloader->field_c = nullptr;
    regionloader->field_10 = nullptr;
    regionloader->field_8 = nullptr;
    ::nfs::world::MakeTrackStreamingSpace(
        &::nfs::world::TrackStreamer::Current(), 1, 1u);

    ::nfs::frontend::FrontendResources::SynchronizeLanguageChunks(1, 0, 0, 0);
    ::nfs::world::CurrentTrackRecord() = static_cast<::nfs::world::TrackRecord*>(
        ::nfs::Named<FindFn>(&::nfs::world::FindByCode_722840)(0));

    memory::SlotPoolManager::Current().ReclaimExpandedBlocks();
    ::nfs::file::BFileCache::EvictUnused();

    Global<unsigned>(NFS_LOCATION_ADDRESS(kTeardowns)) += 1u;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00664250, nfs::frontend::RegionLoader_Unload);
NFS_DIAGNOSTIC_CODE(0x00664250, nfs::frontend::RegionLoader_Unload);
