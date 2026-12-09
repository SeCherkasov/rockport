#include "game/thread/system_mutex.h"
#include "game/frontend/online/onlineracer.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// GetAxisZ, zWorld.obj.

namespace nfs::world {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x00734CD0, 49 bytes. Under the mutex at +0xF90 (Lock 0x007EC1BD and
// Unlock 0x007EC1C8, thiscall, the mutex re-read for the unlock), copies
// the Z axis of the orientation at +0xF24 into the argument (0x005CA870,
// cdecl, quaternion then result). thiscall, `ret 0x4`.
using Axis734cd0LockFn = void NFS_THISCALL(void* mutex);
using Axis734cd0Fn = float*(const void* quaternion, float* result);

void NFS_THISCALL GetAxisZ_734cd0(void* self, float* out) {
    ::nfs::thread::SystemMutex::Lock(static_cast<::nfs::frontend::OnlineRacer*>(self)->field_f90);
    ::nfs::CodeAt<Axis734cd0Fn>(0x005ca870u)(&At<unsigned char>(self, 0xf24), out);
    ::nfs::thread::SystemMutex::Unlock(static_cast<::nfs::frontend::OnlineRacer*>(self)->field_f90);
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00734cd0, nfs::world::GetAxisZ_734cd0);
NFS_DIAGNOSTIC_CODE(0x00734cd0, nfs::world::GetAxisZ_734cd0);
