#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// NotifyAll, zBWare.obj.

namespace nfs::net {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x007900F0, 55 bytes. Walks the circular list whose head is the third
// argument (next at +0) and calls each node's callback +0x8 with the
// first two arguments and the node's +0xC.
using Callback7900f0Fn = void(void* first, void* second, void* context);

void NotifyAll_7900f0(void* first, void* second, void* head) {
    for (void* node = At<void*>(head, 0); node != head;
         node = At<void*>(node, 0)) {
        At<Callback7900f0Fn*>(node, 0x8)(first, second,
                                         At<void*>(node, 0xc));
    }
}

}  // namespace nfs::net

NFS_BIND_CODE(0x007900f0, nfs::net::NotifyAll_7900f0);
NFS_DIAGNOSTIC_CODE(0x007900f0, nfs::net::NotifyAll_7900f0);
