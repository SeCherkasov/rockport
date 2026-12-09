#include "game/car/physics/vehicle_registries.h"
#include "game/car/original_data/objects.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/car/legacy/class_008a970c.h"
#include "core/original_data/shared/objects.h"

namespace nfs::car {
bool AnyActive_684db0();;
using AnyActive_684db0Fn = bool();;
}  // namespace nfs::car

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::car {
}  // namespace nfs::car



// SortIfCurrent, zPhysics.obj.

namespace nfs::car {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x00685000, 71 bytes. When the first word is the one at +0x40, sorts
// the pointer array at [0x009357BC] ([0x009357C4] entries; 0x00681170,
// cdecl, four words, predicate 0x006709E0) and, past 20 at [0x0092616C],
// trims it (0x00684DB0, cdecl); answers whether it matched. thiscall,
// `ret 0x8` (the second word unread).
using Sort685000Fn = void(void** first, void** last, int count,
                          unsigned predicate);
using Sort685000TrimFn = bool();

bool NFS_THISCALL SortIfCurrent_685000(void* self, unsigned key,
                                       unsigned unused) {
    auto* const part = static_cast<::nfs::car::Class_008A970C*>(self);
    static_cast<void>(unused);
    if (key != part->field_40) {
        return false;
    }
    void** const first = Global<void**>(NFS_AT(vehicleBroadphaseRegistry, offsetof(::nfs::array::Array, data)));
    void** const last = first + static_cast<unsigned>(NFS_OBJ(vehicleBroadphaseRegistry, .owners.descriptor.count));
    CodeAt<Sort685000Fn>(0x00681170u)(first, last,
                                      static_cast<int>(last - first),
                                      CodeAddress(0x006709e0u));
    if (Global<uint32_t>(::nfs::car::kSmackableInstanceCount.Address()) > 0x14) {
        ::nfs::Named<::nfs::car::AnyActive_684db0Fn>(&::nfs::car::AnyActive_684db0)();
    }
    return true;
}

}  // namespace nfs::car

NFS_BIND_CODE(0x00685000, nfs::car::SortIfCurrent_685000);
NFS_DIAGNOSTIC_CODE(0x00685000, nfs::car::SortIfCurrent_685000);
