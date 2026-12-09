#include "core/field.h"
#include "game/car/original_data/vehicle_registry_storage.h"
#include "game/containers/linked_list.h"
#include "game/runtime/exit_registry.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
void NFS_THISCALL ListClear_60c540(void* self);
}  // namespace nfs::stl



// CollectOverlaps, zPhysics.obj.

namespace nfs::car {
namespace {

constexpr unsigned kOverlapNodeBytes = 0x34u;
containers::NodeList* OverlapRegistry() {
    return reinterpret_cast<containers::NodeList*>(NFS_AT(vehicleOverlapRegistry));
}
__attribute__((force_align_arg_pointer, no_icf, optimize("no-optimize-sibling-calls")))
void NFS_THISCALL DestroyOverlapNodeStorage(void* storage) {
    static_cast<containers::NodeList*>(storage)->DestroyDetachedStorage(kOverlapNodeBytes);
}
void ReleaseOverlapRegistry() { DestroyOverlapNodeStorage(OverlapRegistry()); }
int InitializeOverlapRegistry() {
    OverlapRegistry()->Initialize(kOverlapNodeBytes);
    return runtime::ExitRegistry::RegisterAtExit(&ReleaseOverlapRegistry);
}

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x00684610, 139 bytes. Collects the boxes that overlap a query box: the
// collector is reset (0x0060C540, thiscall, bare `ret`) and every node of
// the ring whose head is held at 0x0092C4E8 (re-read after each add) is
// added by its payload at +0x2C (0x0061C7C0, `ret 0x4`) unless its minimum
// (+0x14, +0x18, +0x1C) lies strictly above the query maximum or its maximum
// (+0x20, +0x24, +0x28) strictly below the query minimum. Masks: 0x41 with
// `je` skips only on "greater", 0x5 with `jnp` only on "less", so unordered
// never skips. The axes go x, z, y as the original tests them. Cdecl, bare
// `ret`.
using Reset684610Fn = void NFS_THISCALL(void* collector);
using Add684610Fn = void NFS_THISCALL(void* collector, void* payload);

void CollectOverlaps_684610(const float* low, const float* high,
                            void* collector) {
    ::nfs::Named<Reset684610Fn>(&::nfs::stl::ListClear_60c540)(collector);
    unsigned char* head = Global<unsigned char*>(NFS_AT(vehicleOverlapRegistry, offsetof(::nfs::containers::NodeList, head)));
    for (unsigned char* node = At<unsigned char*>(head, 0); node != head;
         node = At<unsigned char*>(node, 0)) {
        if (At<float>(node, 0x14) > high[0] ||
            At<float>(node, 0x1c) > high[2] ||
            At<float>(node, 0x18) > high[1] ||
            At<float>(node, 0x20) < low[0] ||
            At<float>(node, 0x28) < low[2] ||
            At<float>(node, 0x24) < low[1]) {
            continue;
        }
        ::nfs::CodeAt<Add684610Fn>(0x0061c7c0u)(collector, node + 0x2c);
        head = Global<unsigned char*>(NFS_AT(vehicleOverlapRegistry, offsetof(::nfs::containers::NodeList, head)));
    }
}

}  // namespace nfs::car

NFS_BIND_CODE(0x00684610, nfs::car::CollectOverlaps_684610);
NFS_DIAGNOSTIC_CODE(0x00684610, nfs::car::CollectOverlaps_684610);

NFS_BIND_CODE(0x006816e0, nfs::car::DestroyOverlapNodeStorage);
NFS_DIAGNOSTIC_CODE(0x006816e0, nfs::car::DestroyOverlapNodeStorage);
NFS_BIND_CODE(0x00887c60, nfs::car::InitializeOverlapRegistry);
NFS_DIAGNOSTIC_CODE(0x00887c60, nfs::car::InitializeOverlapRegistry);
