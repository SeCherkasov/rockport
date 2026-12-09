#include "game/sim/interface_list_storage.h"
#include "core/field.h"
#include "game/sim/interface_index.h"
#include "game/sim/bound_interface_registry.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/preserve.h"
#include "core/original_data/shared/objects.h"
#include "game/sim/original_data/objects.h"

namespace nfs::sim {

namespace {

template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x006F1110. True while all six holders stand empty.
bool NothingPending_6f1110() {
    if (Global<const void*>(NFS_AT(bss_009885E0)) != nullptr) {
        return false;
    }
    if (Global<const void*>(NFS_AT(bss_00988EC8)) != nullptr) {
        return false;
    }
    if (Global<const void*>(NFS_AT(carModelIdRegistry, 0xc)) != nullptr) {
        return false;
    }
    if (BoundInterfaceRegistry().count != 0) {
        return false;
    }
    if (InterfaceIndex::EntityInterfaces(0u).count != 0u) {
        return false;
    }
    return Global<const void*>(NFS_AT(activityIdRegistry, __builtin_offsetof(::nfs::copy::InterfaceListLayout, count))) == nullptr;
}

}  // namespace nfs::sim

NFS_BIND_CODE(0x006f1110, nfs::sim::NothingPending_6f1110);
NFS_DIAGNOSTIC_CODE(0x006f1110, nfs::sim::NothingPending_6f1110);
