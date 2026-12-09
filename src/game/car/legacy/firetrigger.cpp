#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::sweep04 {
}  // namespace nfs::sweep04



// FireTrigger, zPhysics.obj.

namespace nfs::car {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x0066B600, 45 bytes. With a trigger holder at -0x14 and both words at
// -0x64 and -0x88 zero, fires the trigger's events through 0x007668A0
// (thiscall, `ret 0x4`) with 0 and then clears bit 0x100 of the trigger's
// flags at +0x10, the trigger re-read from the holder after the call.
// thiscall, bare `ret`.
using Fire66b600Fn = void NFS_THISCALL(void* self, int argument);

void NFS_THISCALL FireTrigger_66b600(void* self) {
    void** const holder = At<void**>(self, -0x14u);
    if (holder == nullptr) {
        return;
    }
    if (At<int>(self, -0x64u) != 0) {
        return;
    }
    if (At<int>(self, -0x88u) != 0) {
        return;
    }
    ::nfs::CodeAt<Fire66b600Fn>(0x007668a0u)(*holder, 0);
    At<unsigned>(*holder, 0x10) &= 0xfffffeffu;
}

}  // namespace nfs::car

NFS_BIND_CODE(0x0066b600, nfs::car::FireTrigger_66b600);
NFS_DIAGNOSTIC_CODE(0x0066b600, nfs::car::FireTrigger_66b600);
