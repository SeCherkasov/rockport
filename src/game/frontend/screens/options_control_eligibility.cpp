#include "game/race/status/race_publication.h"
#include "game/frontend/save/storage_feature_gates.h"
#include "game/frontend/screens/uioptionsscreen.h"

#include "core/hook.h"
#include "game/race/parameters/race_parameters.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
namespace {

template<class T>
const volatile T& Global(unsigned address) {
    return *reinterpret_cast<const volatile T*>(address);
}

template<class T>
T Read(const void* object, unsigned offset) {
    return *reinterpret_cast<const volatile T*>(
        static_cast<const unsigned char*>(object) + offset);
}

}  // namespace

unsigned UIOptionsScreen::PrimaryControlEligibilityReply() {
    // The race pointer is captured only on this branch; later globals remain
    // fresh after ReadFlag, whose attribute path may invoke loader callbacks.
    void* const game = Global<void*>(::nfs::race::PublishedRaceStatus::Address());
    if (game != nullptr && Read<unsigned>(game, 0x1964) != 2u) {
        const auto* const race = Read<const ::nfs::race::RaceParameters*>(
            game, 0x1968);
        if (race == nullptr || race->ReadFlag(0x1c650104u, 15u) == 0u) {
            return 0u;
        }
    }
    if (Global<unsigned>(NFS_ADDR(::nfs::frontend::StorageGates().storageEnabled)) == 0u) {
        return 0u;
    }
    if (Global<unsigned>(NFS_ADDR(::nfs::frontend::StorageGates().savingEnabled)) == 0u) {
        return 0u;
    }
    void* const profile = Global<void*>(NFS_AT(bss_0091CF90));
    if (Read<unsigned char>(profile, 3u) == 0u) {
        return 0u;
    }
    if ((Read<unsigned>(profile, 0x12cu) & 8u) != 0u) {
        return 0u;
    }
    return 1u;
}

bool UIOptionsScreen::CanChangePrimaryControlSetting() {
    return PrimaryControlEligibilityReply() != 0u;
}

unsigned NFS_THISCALL UIOptionsScreen::PrimaryControlEligibilityEntry(
    UIOptionsScreen* /*unused*/) {
    // The native entry does not consume ECX and returns a complete DWORD 0/1.
    return PrimaryControlEligibilityReply();
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00510530, nfs::frontend::UIOptionsScreen::PrimaryControlEligibilityEntry);
NFS_DIAGNOSTIC_CODE(0x00510530, nfs::frontend::UIOptionsScreen::PrimaryControlEligibilityEntry);
