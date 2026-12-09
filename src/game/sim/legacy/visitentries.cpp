#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// VisitEntries, zSim.obj.

namespace nfs::sim {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace

// 0x006F26B0, 59 bytes. Slot 18 of five tables. thiscall, `ret 0x4`: the
// entries of the list at +0x40 go to slot +0x00 of `visitor` until it
// answers zero; the answer is `visitor`.
void* NFS_THISCALL VisitEntries_6f26b0(void* self, void* visitor) {
    using VisitFn = bool NFS_THISCALL(void* self, void* entry);
    for (void** entry = At<void**>(self, 0x40);
         entry != At<void**>(self, 0x44); ++entry) {
        if (!Slot<VisitFn>(visitor, 0x0)(visitor, *entry)) {
            break;
        }
    }
    return visitor;
}

}  // namespace nfs::sim

NFS_BIND_CODE(0x006f26b0, nfs::sim::VisitEntries_6f26b0);
NFS_DIAGNOSTIC_CODE(0x006f26b0, nfs::sim::VisitEntries_6f26b0);
