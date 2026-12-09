#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::sweep52 {
void NFS_THISCALL PickRandom_521c40(void* self);
}  // namespace nfs::sweep52



// An unreferenced notification handler between frontend/clearchoices.cpp and
// frontend/uionlinegamesessionsearch.cpp: on notification 2 it asks the
// session picker 0x00521C40 (reservoir pick over the network list) of the
// same object. Placed by those neighbours.

namespace nfs::frontend {

// 0x00521C40 -- picks a random entry of the network list. Thiscall, `ret`.
using Pick535860Fn = void NFS_THISCALL(void* self);

// 0x00535860, 15 bytes. Calls 0x00521C40 on `this` when the first stack
// word is 2; the second is not read. Thiscall, two words, `ret 0x8`.
void NFS_THISCALL Notify_535860(void* self, int code, unsigned /*unused*/) {
    if (code == 2) {
        ::nfs::Named<Pick535860Fn>(&::nfs::sweep52::PickRandom_521c40)(self);
    }
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00535860, nfs::frontend::Notify_535860);
NFS_DIAGNOSTIC_CODE(0x00535860, nfs::frontend::Notify_535860);
