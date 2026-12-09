#include "game/audio/original_data/speech_dispatch_slots.h"
#include "game/runtime/flow/manager.h"
#include "game/sim/cinematic_storage.h"
#include "game/race/status/race_publication.h"
#include "game/attrib/vaults/gameplay_manager.h"

#include "core/original.h"
#include "game/stl/algorithms/sortedmap.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::ai { unsigned Handle_425200(unsigned); }
namespace nfs::audio { unsigned char Speech_Manager_IsCopSpeechPlaying(unsigned); }
namespace nfs::frontend {
unsigned char AskPhotoAllowed_542670(int, unsigned char, unsigned char);
}

namespace nfs::attrib {
namespace {
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
template<class Function> Function* VirtualMethod(void* object, unsigned offset) {
    return reinterpret_cast<Function**>(*static_cast<void***>(object))[offset / 4u];
}
struct __attribute__((may_alias)) RaceActivityView {
    unsigned char unk_00[0x1960];
    void* activity;
};
struct __attribute__((may_alias)) PlayerSourceView {
    void* vtable;
    void* interfaces;
};
static_assert(offsetof(RaceActivityView, activity) == 0x1960);
static_assert(offsetof(PlayerSourceView, interfaces) == 4);
}

unsigned char GameplayManager::CanPlaySMS() {
    if (Global<unsigned char>(NFS_AT(speechDispatchInhibit)) != 0 ||
        NFS_OBJ(publishedGameFlow, .state) != 6 ||
        Global<unsigned>(::nfs::sim::CinematicDirectorAddress()) != 0 ||
        Global<unsigned char>(NFS_AT(bss_0091CF41)) != 0) {
        return 0;
    }
    const auto* const race = Global<RaceActivityView*>(::nfs::race::PublishedRaceStatus::Address());
    if (race == nullptr || race->activity != nullptr ||
        frontend::AskPhotoAllowed_542670(0, 1, 1) == 0 ||
        audio::Speech_Manager_IsCopSpeechPlaying(0xcc) != 0) {
        return 0;
    }
    void* const player = reinterpret_cast<void*>(ai::Handle_425200(1));
    if (player == nullptr) {
        return 0;
    }
    using GetObject = void* NFS_THISCALL(void*);
    using Test = unsigned char NFS_THISCALL(void*);
    auto* const source = static_cast<PlayerSourceView*>(
        VirtualMethod<GetObject>(player, 4)(player));
    if (source == nullptr) {
        return 0;
    }
    void* const state = VirtualMethod<GetObject>(player, 0x20)(player);
    if (state == nullptr || VirtualMethod<Test>(state, 0x18)(state) == 0) {
        return 0;
    }
    // Fetch40e040 is this exact sorted interface lookup and out publication.
    void* const vehicle = stl::SortedFindValue8(source->interfaces,
        CodeAddress(0x004040e0u));
    if (vehicle == nullptr || VirtualMethod<Test>(vehicle, 0xbc)(vehicle) != 0 ||
        VirtualMethod<Test>(vehicle, 0x20)(vehicle) != 0 ||
        VirtualMethod<Test>(vehicle, 0x5c)(vehicle) != 0) {
        return 0;
    }
    void* const part = VirtualMethod<GetObject>(vehicle, 0xac)(vehicle);
    return part != nullptr &&
        VirtualMethod<unsigned NFS_THISCALL(void*)>(part, 0xa0)(part) == 0;
}

}  // namespace nfs::attrib
