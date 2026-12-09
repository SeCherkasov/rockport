#include "game/sim/cinematic_storage.h"
#include "game/race/status/race_publication.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "game/frontend/loading/events.h"
#include <cstring>
#include "core/hook.h"
#include "core/original.h"
#include "game/camera/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::race {
}  // namespace nfs::race



// CanProceed, zSim.obj.

namespace nfs::camera {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

using AskFn = bool NFS_THISCALL(void* self);

// 0x00516E10, FEManager::Get: cdecl, bare `ret`.
using ManagerFn = void*();
// 0x00525B20: cdecl, one stack word, bare `ret`; answers in al.
using ScreenFn = bool(unsigned kind);

}  // namespace

// 0x006EF150, 119 bytes. cdecl, bare `ret`: false while the game is paused
// (0x00911092), the flag at 0x0091CF68 is up, the singleton at 0x009885C8
// refuses (slot +0x38) or is busy (slot +0x40), the race is loading
// (GRaceStatus::IsLoading, 0x005ED880) or the byte +0x2B4 of 0x0091E00C is
// set; then true unless the front end is up and 0x00525B20 accepts 1.
bool CanProceed_6ef150() {
    if (NFS_OBJ(bss_00911092) != 0u ||
        frontend::LoadingTransitionFlag()) {
        return false;
    }
    void* const single = Global<void*>(::nfs::sim::CinematicDirectorAddress());
    if (single != nullptr) {
        if (!Slot<AskFn>(single, 0x38)(single)) {
            return false;
        }
        void* const again = Global<void*>(::nfs::sim::CinematicDirectorAddress());
        if (Slot<AskFn>(again, 0x40)(again)) {
            return false;
        }
    }
    void* const status = Global<void*>(::nfs::race::PublishedRaceStatus::Address());
    if (status != nullptr && ::nfs::CodeAt<AskFn>(0x005ed880u)(status)) {
        return false;
    }
    void* const race = ::nfs::attrib::GameplayManager::Current();
    if (race != nullptr && At<unsigned char>(race, 0x2b4) != 0u) {
        return false;
    }
    if (::nfs::CodeAt<ManagerFn>(0x00516e10u)() == nullptr ||
        !::nfs::CodeAt<ScreenFn>(0x00525b20u)(1u)) {
        return true;
    }
    return false;
}

}  // namespace nfs::camera

NFS_BIND_CODE(0x006ef150, nfs::camera::CanProceed_6ef150);
NFS_DIAGNOSTIC_CODE(0x006ef150, nfs::camera::CanProceed_6ef150);
