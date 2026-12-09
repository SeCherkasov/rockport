#include "game/world/original_data/world_object_slots.h"
#include "game/anim/legacy/canimplayer.h"
#include "game/anim/resources/scene_resource_state.h"
#include "game/world/roads/trackstreamer.h"
#include "game/anim/resources/scene_sources.h"
#include "game/anim/resources/scene_loader.h"
#include "game/memory/allocation/heap.h"
#include "game/world/streaming/track_streaming_completion.h"
#include "game/world/streaming/carloader.h"
#include "game/world/streaming/track_streamer_user_memory.h"
#include "game/world/streaming/track_streamer_loading.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include "game/file/original_data/objects.h"
#include "game/anim/original_data/objects.h"

namespace nfs::anim {
void* NFS_THISCALL CarLoader_AllocateUserMemory(void*, unsigned, unsigned);
namespace {
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
using HeapAllocFn = void*(unsigned, unsigned);
}
bool CAnimPlayer::Load(unsigned key, unsigned track, unsigned mode) {
    if (SceneLoading().active != 0) return false;
    volatile unsigned words[]{key, track, mode};
    return (LoadArguments(words) & 0xffu) != 0;
}
unsigned CAnimPlayer::LoadArguments(volatile unsigned* words) {
    const unsigned key = words[0];
    void* const movie = reinterpret_cast<void*>(key);
    auto* const source = AnimationSceneSources::Find(key);
    if (source != nullptr) return reinterpret_cast<unsigned>(source) & 0xffffff00u;

    unsigned* const table = static_cast<unsigned*>(SceneChunk37060());
    if (table == nullptr) {
        return 0;
    }

    bool named = false;
    const unsigned count = table[0];
    const volatile unsigned* entry = table + 1;
    for (unsigned index = 0; index < count; ++index) {
        const unsigned entryKey = entry[0];
        const unsigned entryValue = entry[1];
        if (reinterpret_cast<void*>(entryKey) == movie) {
            named = true;
            SelectedSceneKey() = entryKey;
            SelectedSceneBands() = entryValue;
            break;
        }
        entry += 2;
    }

    auto& opened = *reinterpret_cast<volatile unsigned char*>(words);
    opened = 0;
    if (!named) {
        const unsigned scan = reinterpret_cast<unsigned>(table) + (count == 0 ? 0 : 4 + count * 8);
        return scan & 0xffffff00u;
    }

    const int size = AnimationSceneLoader::SizeNeeded();
    if (size > 0x2dc6c0) {
        SceneArena().memory = nullptr;
        return static_cast<unsigned>(size) & 0xffffff00u;
    }

    void* block;
    if (size > Global<int>(NFS_AT(data_008EC310))) {
        ::nfs::world::BlockUntilTrackLoaded(&::nfs::world::TrackStreamer::Current());
        ::nfs::world::MakeTrackStreamingSpace(&::nfs::world::TrackStreamer::Current(),
                                        size, 1);
        block = ::nfs::world::AllocateTrackUserMemory(
            &::nfs::world::TrackStreamer::Current(), size,
            reinterpret_cast<const char*>(NFS_AT(rdata_008938A0)), 0);
        static_cast<void* volatile&>(SceneArena().memory) = block;
        static_cast<volatile unsigned&>(SceneArena().allocationMode) = 2u;
        if (block == nullptr) {
            auto* const carLoader = reinterpret_cast<world::CarLoader*>(NFS_AT(carLoaderStorage));
            const unsigned wanted = static_cast<unsigned>(size);
            carLoader->MakeSpaceInPool(wanted);
            block = anim::CarLoader_AllocateUserMemory(
                carLoader, wanted, NFS_AT(rdata_008938A0));
            // The fallback publishes the kind first (44CD81 before 44CDA3).
            static_cast<volatile unsigned&>(SceneArena().allocationMode) = 1u;
            static_cast<void* volatile&>(SceneArena().memory) = block;
            if (block == nullptr) {
                return 0;
            }
        }
    } else {
        SceneArena().allocationMode = 0u;
        block = ::nfs::Named<HeapAllocFn>(&::nfs::memory::HeapAlloc)(size, 0x2000);
        SceneArena().memory = block;
        if (block == nullptr) {
            return 0;
        }
    }

    SceneLoading().active = 1u;
    SceneLoading().registeredFirstBand = 0u;
    SceneLoading().registeredSecondBand = 0u;
    SceneArena().cursor = reinterpret_cast<unsigned>(block);
    const unsigned reply = AnimationSceneLoader::NextStepWithSeed(
        reinterpret_cast<unsigned>(block));
    opened = 1;
    return (reply & 0xffffff00u) | opened;
}

bool CAnimPlayer::IsSceneLoaded(unsigned key) {
    if (SceneLoading().active != 0) return false;
    return (FindLoadedScene(key) & 0xffu) != 0;
}
unsigned CAnimPlayer::FindLoadedScene(unsigned key) {
    auto* const source = AnimationSceneSources::Find(key);
    if (source == nullptr) return 0;
    Global<unsigned char>(NFS_AT(data_0090DA08, 2)) = 0;
    return (reinterpret_cast<unsigned>(source) & 0xffffff00u) | 1u;
}
// The early busy arms change AL only. LoadArguments receives the actual first
// argument cell, which native 44CCF8/44CDC7 use for the result byte.
__attribute__((naked,noipa)) unsigned NFS_STDCALL Player_Load(unsigned, unsigned, unsigned) {
    asm volatile("movb " NFS_ASM_AT(data_0090DA10, +0x0, 0x0090da10) ",%%al\n\ttest %%al,%%al\n\tjnz 1f\n\t"
        "lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret $12\n\t"
        "1: xor %%al,%%al\n\tret $12" : : "i"(&CAnimPlayer::LoadArguments) : "memory");
}
__attribute__((naked,noipa)) unsigned NFS_STDCALL Player_IsSceneLoaded(unsigned) {
    asm volatile("movb " NFS_ASM_AT(data_0090DA10, +0x0, 0x0090da10) ",%%al\n\ttest %%al,%%al\n\tjnz 1f\n\t"
        "pushl 4(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
        "add $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret $4\n\t"
        "1: xor %%al,%%al\n\tret $4" : : "i"(&CAnimPlayer::FindLoadedScene) : "memory");
}
}  // namespace nfs::anim
NFS_BIND_CODE(0x0044cc90, nfs::anim::Player_Load);
NFS_DIAGNOSTIC_CODE(0x0044cc90, nfs::anim::Player_Load);
NFS_BIND_CODE(0x0044cea0, nfs::anim::Player_IsSceneLoaded);
NFS_DIAGNOSTIC_CODE(0x0044cea0, nfs::anim::Player_IsSceneLoaded);
