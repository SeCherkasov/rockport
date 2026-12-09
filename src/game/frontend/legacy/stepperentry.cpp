#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
}  // namespace nfs::frontend



// StepPerEntry, zFe2.obj.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

namespace {

void* EntryOfLink588d20(void* link) {
    return link != nullptr ? static_cast<unsigned char*>(link) - 0x4
                           : nullptr;
}

}  // namespace

// 0x0059B7F0 and 0x0059B830, 55 bytes each. For every entry of the list
// anchored at +0x8 (link at +0x4 of an entry, as in 0x00588D20) the owner
// ITSELF, not the entry, is passed to 0x0059B470 (thiscall, `ret 0x4`)
// with -1 and 1 respectively; the entry only drives the count. thiscall,
// bare `ret`.
using Step59b7f0Fn = void NFS_THISCALL(void* self, int step);

template <int kStep>
void NFS_THISCALL StepPerEntry_59b7f0(void* self) {
    void* const anchor = static_cast<unsigned char*>(self) + 0x8;
    void* entry = EntryOfLink588d20(At<void*>(self, 0x8));
    while (entry != EntryOfLink588d20(anchor)) {
        ::nfs::CodeAt<Step59b7f0Fn>(0x0059b470u)(self, kStep);
        entry = EntryOfLink588d20(At<void*>(entry, 0x4));
    }
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0059b7f0, nfs::frontend::StepPerEntry_59b7f0<-1>);
NFS_DIAGNOSTIC_CODE(0x0059b7f0, nfs::frontend::StepPerEntry_59b7f0<-1>);
NFS_BIND_CODE(0x0059b830, nfs::frontend::StepPerEntry_59b7f0<1>);
NFS_DIAGNOSTIC_CODE(0x0059b830, nfs::frontend::StepPerEntry_59b7f0<1>);
