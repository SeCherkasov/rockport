#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::car {
}  // namespace nfs::car



// VisitAll, zPhysics.obj.

namespace nfs::car {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x0067B390, 40 bytes. Walks the circular list whose head is at +0x4 and
// hands the argument to 0x0066FBA0 (thiscall, `ret 0x4`) for the object at
// +0x8 of every node. The head is compared once as loaded, then re-read
// from +0x4 after each call (0x0067B3AD). thiscall, `ret 0x4`.
using Walk67b390VisitFn = void NFS_THISCALL(void* self, void* argument);

void NFS_THISCALL VisitAll_67b390(void* self, void* argument) {
    void* const head = At<void*>(self, 0x4);
    void* node = *static_cast<void**>(head);
    if (node == head) {
        return;
    }
    do {
        ::nfs::CodeAt<Walk67b390VisitFn>(0x0066fba0u)(At<void*>(node, 0x8),
                                               argument);
        node = *static_cast<void**>(node);
    } while (node != At<void*>(self, 0x4));
}

}  // namespace nfs::car

NFS_BIND_CODE(0x0067b390, nfs::car::VisitAll_67b390);
NFS_DIAGNOSTIC_CODE(0x0067b390, nfs::car::VisitAll_67b390);
