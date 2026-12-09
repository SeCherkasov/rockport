#include <cstring>
#include "game/net/sessions/online_manager_storage.h"
#include "game/sim/cinematic_storage.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::world {
}  // namespace nfs::world



// IsBlocked, zSim.obj.

namespace nfs::sim {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

using AskFn = bool NFS_THISCALL(void* self);
// 0x00516E10, FEManager::Get: cdecl, bare `ret`.
using ManagerFn = void*();
// 0x00525B20: cdecl, one stack word, bare `ret`; answers in al.
using ScreenFn = bool(unsigned kind);

}  // namespace

// 0x006EF1D0, 66 bytes. Slot 113 of the table at 0x008B08B8. thiscall,
// bare `ret`, `self` unused: true unless the system at 0x009885E0 is in
// state 3 with no singleton at 0x009885C8, the front end does not take 1,
// and 0x00734FE0 on 0x009B0FA4 says zero.
bool NFS_THISCALL IsBlocked_6ef1d0(void*) {
    void* const system = NFS_OBJ(bss_009885E0);
    if (system == nullptr || At<unsigned>(system, 0x2c) != 3u ||
        Global<void*>(::nfs::sim::CinematicDirectorAddress()) != nullptr) {
        return true;
    }
    if (::nfs::CodeAt<ManagerFn>(0x00516e10u)() != nullptr &&
        ::nfs::CodeAt<ScreenFn>(0x00525b20u)(1u)) {
        return true;
    }
    return ::nfs::CodeAt<AskFn>(0x00734fe0u)(NFS_OBJ(onlineManagerStorage, .field_04));
}

}  // namespace nfs::sim

NFS_BIND_CODE(0x006ef1d0, nfs::sim::IsBlocked_6ef1d0);
NFS_DIAGNOSTIC_CODE(0x006ef1d0, nfs::sim::IsBlocked_6ef1d0);
