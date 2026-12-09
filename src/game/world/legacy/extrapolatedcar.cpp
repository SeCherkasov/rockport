#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::world {
void* NFS_THISCALL Spawn_74d430(void* self, unsigned key);
}  // namespace nfs::world



// A member that spawns the vehicle of an extrapolated car's state.

namespace nfs::world {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x00754A60, 19 bytes. ExtrapolatedCar::State::SpawnVehicle (0x0074D430,
// thiscall, the key, `ret 4`, answers the vehicle) on the state at +0xF7C
// with the key at +0xF68; the answer is handed back. thiscall, no stack
// words, `ret`.
using Spawn754a60Fn = void* NFS_THISCALL(void* state, unsigned key);

void* NFS_THISCALL Spawn_754a60(void* self) {
    return ::nfs::Named<Spawn754a60Fn>(&::nfs::world::Spawn_74d430)(
        At<void*>(self, 0xf7c), At<unsigned>(self, 0xf68));
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00754a60, nfs::world::Spawn_754a60);
NFS_DIAGNOSTIC_CODE(0x00754a60, nfs::world::Spawn_754a60);
