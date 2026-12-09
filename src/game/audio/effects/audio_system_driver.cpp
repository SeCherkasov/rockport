#include "game/audio/state/proximity_sound_state_manager.h"
#include "game/audio/state/audio_feature_gates.h"
#include "game/audio/voices/stitch_playback.h"
#include "game/audio/effects/audio_system.h"
#include "game/audio/effects/eaxsnd8wrapper.h"
#include "game/audio/nis/nis_rev_manager.h"
#include "game/audio/state/sound_state_managers_e0_700.h"
#include "game/audio/state/marker_sound_state_manager.h"
#include "game/audio/state/sound_state_manager_8986a0.h"
#include "game/audio/state/collision_sound_state_manager.h"
#include "game/audio/state/player_car_sound_state_manager.h"

#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/location.h"
#include "game/memory/allocation/heap.h"
#include "platform/runtime_cleanup.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include <new>

// These constructors have ordinary external linkage. Their existing
// specializations, not their registered addresses, supply the module bodies.
namespace nfs::audio {
void* Allocate_4b8700(int, const char*);
void Free_4b8760(void*);
void* NFS_THISCALL Construct_4e3eb0(void*);
void* NFS_THISCALL MakeSourceOfTwo(void*);
template <auto Vtable, unsigned Kind, unsigned Limit>
void* NFS_THISCALL ClearThenLimit(void*);
void StoreFive_4e4000(unsigned, unsigned, unsigned, unsigned, unsigned);

namespace {
template <class T>
T& Global(unsigned address) { return *::nfs::OpaqueAt<T>(address); }

struct DriverWrapperStorage {
    unsigned vtable;
    void* heapBlock;
    void* runtimeBlock;
    unsigned unk_0c[4];
};
static_assert(sizeof(DriverWrapperStorage) == 0x1c);

using Constructor = void* NFS_THISCALL(void*);
using ModuleSetup = void NFS_THISCALL(void*, unsigned);

void* AllocateModule(unsigned size) {
    if (static_cast<int>(memory::HeapLargestFreeBlock(
            Global<unsigned>(NFS_AT(data_008EE558)))) < static_cast<int>(size)) {
        memory::HeapDumpPool(Global<int>(NFS_AT(data_008EE558)), 0, 0x7fffffff);
        return memory::HeapAlloc(size, 0x1000u);
    }
    return memory::HeapAlloc(size,
        (Global<unsigned>(NFS_AT(data_008EE558)) & 0xfu) + 0x1000u);
}

// Original FuncInfo 0x008CE1F4 has thirteen independent states, all of
// which free the current raw block through 0x004B8760. The debug labels
// passed by the funclets are unused by that provider.
struct Construction {
    void* block;
    Constructor* construct;
    void* result;
    void** publishedModule;
    unsigned index;
    bool armed;
};
void CleanupConstruction(void* raw) {
    auto& state = *static_cast<Construction*>(raw);
    if (state.armed) Free_4b8760(state.block);
}
void CompleteConstruction(void* raw) {
    auto& state = *static_cast<Construction*>(raw);
    state.result = state.block != nullptr
        ? state.construct(state.block) : ::nfs::Opaque<void*>(nullptr);
    if (state.publishedModule != nullptr) {
        *state.publishedModule = state.result;
        // The original remains armed through publication and the vtable
        // fetch, and disarms before calling the module's setup slot.
        void** table = *static_cast<void***>(state.result);
        __asm__ volatile("" : "+r"(table) : : "memory");
        state.armed = false;
        reinterpret_cast<ModuleSetup*>(table[1])(state.result, state.index);
    } else {
        // Mixer and stitch are published only after constructor completion.
        state.armed = false;
    }
}
void* ConstructOwned(void* block, Constructor* construct) {
    Construction state{block, construct, nullptr, nullptr, 0, true};
    platform::RunWithRuntimeCleanup(CompleteConstruction, CleanupConstruction, &state);
    return state.result;
}
void CreateModule(unsigned size, Constructor* construct, void** destination,
                  unsigned index) {
    Construction state{AllocateModule(size), construct, nullptr, destination, index, true};
    platform::RunWithRuntimeCleanup(CompleteConstruction, CleanupConstruction, &state);
}
}  // namespace

void AudioSystem::InitializeDriver(EAXSound* sound) {
    if (Global<unsigned>(NFS_ADDR(::nfs::audio::AudioGates().masterMask)) == 0) return;

    void* const rawWrapper = Allocate_4b8700(
        0x1c, reinterpret_cast<const char*>(NFS_AT(rdata_00897928)));
    auto* const wrapper = rawWrapper != nullptr
        ? ::new (rawWrapper) DriverWrapperStorage : nullptr;
    if (wrapper != nullptr) {
        EAXSND8Wrapper::Construct(wrapper);
    }
    sound->driverWrapper = wrapper;
    if (EAXSND8Wrapper::Initialize(wrapper) == 0) {
        Global<unsigned>(NFS_ADDR(::nfs::audio::AudioGates().masterMask)) = 0;
        return;
    }

    NFS_OBJ(bss_00912270, .field_B4) = 0xfffffffeu;
    void* const mixer = Allocate_4b8700(
        0x74, reinterpret_cast<const char*>(NFS_AT(rdata_00897918)));
    sound->mainMap = ConstructOwned(mixer, Construct_4e3eb0);
    void* const stitch = Allocate_4b8700(
        0x1c, reinterpret_cast<const char*>(NFS_AT(rdata_00897908)));
    sound->stitchPlayback = ConstructOwned(stitch, cSTICH_PlayBack_cSTICH_PlayBack);
    void* const revs = Allocate_4b8700(
        0x98, reinterpret_cast<const char*>(NFS_AT(rdata_008978FC)));
    // This construction has no raw-block unwind state in the original.
    if (revs != nullptr) ConstructNISRevs_4b43f0(revs);

    void** const modules = ::nfs::OpaqueAt<void*>(NFS_AT(bss_00911F60));
    for (unsigned i = 0; i < 13; ++i) modules[i] = nullptr;

    CreateModule(0x1c, ConstructStateManager_4d9b80, modules, 0);
    CreateModule(0x1c, ConstructStateManager_4d9d10, modules + 1, 1);
    CreateModule(0x1c, ConstructPlayerCarStateManager_4d9740, modules + 2, 2);
    CreateModule(0x24, ClearThenLimit<NFS_COPY_LOCATION(rdata_00898BBC, 0x168), 1, 0x43070000u>,
                 modules + 3, 3);
    CreateModule(0x28, MakeSourceOfTwo, modules + 4, 4);
    CreateModule(0x24, ClearThenLimit<NFS_COPY_LOCATION(rdata_00898BBC, 0x148), 3, 0x42820000u>,
                 modules + 5, 5);
    CreateModule(sizeof(ProximitySoundStateManager),
        ProximitySoundStateManager::ConstructEntry, modules + 6, 6);
    CreateModule(0x1c, ConstructCollisionStateManager_4d9920, modules + 7, 7);
    CreateModule(sizeof(MarkerSoundStateManager), ConstructMarkerStateManager_4d9c10, modules + 8, 8);
    CreateModule(0x1c, ConstructStateManager_4d9d40, modules + 11, 11);
    CreateModule(0x24, ClearThenLimit<NFS_COPY_LOCATION(rdata_00898BBC, 0x1b4), 5, 0x43070000u>,
                 modules + 12, 12);

    StoreFive_4e4000(CodeAddress(0x004b8ed0), CodeAddress(0x004b8ef0),
                    CodeAddress(0x004b8f40), CodeAddress(0x004aea70), CodeAddress(0x004c75e0));
}

void NFS_THISCALL InitializeDriver_4cbcd0(void* self) {
    AudioSystem::InitializeDriver(static_cast<EAXSound*>(self));
}
}  // namespace nfs::audio

NFS_BIND_CODE(0x004cbcd0, nfs::audio::InitializeDriver_4cbcd0);
NFS_DIAGNOSTIC_CODE(0x004cbcd0, nfs::audio::InitializeDriver_4cbcd0);
