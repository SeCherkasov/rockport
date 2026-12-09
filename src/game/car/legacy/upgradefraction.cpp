#include "game/attrib/vehicle/junkman_slot_operations.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// UpgradeFraction, zPhysics.obj.

namespace nfs::car {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x00677F80, 93 bytes. How far an upgrade has gone: 0.0 when the kind has
// no levels (0x00672E80), 1.0 at the top level (0x00672D30 equal to the
// maximum), else the level over the maximum left wide on the coprocessor
// (`fidiv` at 0x00677FD5). Cdecl, bare `ret`.

long double UpgradeFraction_677f80(void* instance, int kind) {
    const int top =
        ::nfs::attrib::JunkmanSlotOperations::ReadMaxLevel(instance, kind);
    if (top == 0) {
        return NFS_OBJ(sharedFloatZero);
    }
    const int level = static_cast<int>(
        ::nfs::attrib::JunkmanSlotOperations::ReadLevel(instance, static_cast<unsigned>(kind)));
    if (level == top) {
        return NFS_OBJ(sharedUnitAndBaseInterface, .unity);
    }
    return static_cast<long double>(level) / top;
}

}  // namespace nfs::car

NFS_BIND_CODE(0x00677f80, nfs::car::UpgradeFraction_677f80);
NFS_DIAGNOSTIC_CODE(0x00677f80, nfs::car::UpgradeFraction_677f80);
