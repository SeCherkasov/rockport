#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::car {
}  // namespace nfs::car



// RefreshSlots, zPhysics.obj.

namespace nfs::car {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x0067C2C0, 67 bytes. With bit 0x1 of the object's +0x10 set, runs
// 0x00678530 (cdecl, two words) on slots 0..6 and then, when the flag is
// set and the bit still is, 0x0067C220 (cdecl, two words) on slots 0..6.
// Cdecl, `ret`.
using Slots67c2c0Fn = void(void* object, int slot);

void RefreshSlots_67c2c0(void* object, bool again) {
    if ((At<unsigned char>(object, 0x10) & 1) == 0) {
        return;
    }
    for (int slot = 0; slot < 7; ++slot) {
        ::nfs::CodeAt<Slots67c2c0Fn>(0x00678530u)(object, slot);
    }
    if (!again || (At<unsigned char>(object, 0x10) & 1) == 0) {
        return;
    }
    for (int slot = 0; slot < 7; ++slot) {
        ::nfs::CodeAt<Slots67c2c0Fn>(0x0067c220u)(object, slot);
    }
}

}  // namespace nfs::car

NFS_BIND_CODE(0x0067c2c0, nfs::car::RefreshSlots_67c2c0);
NFS_DIAGNOSTIC_CODE(0x0067c2c0, nfs::car::RefreshSlots_67c2c0);
