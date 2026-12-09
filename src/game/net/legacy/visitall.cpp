#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// VisitAll, EA library unit 00.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x00790130, 65 bytes. Walks the ring whose head sits at +0x20 of the
// third argument and calls each node's callback at +8 with the first two
// arguments and the node's +0xC; the next node is read after the call.
using Visit790130Fn = void(void* first, void* second, void* context);

void VisitAll_790130(void* first, void* second, void* owner) {
    void* const head = static_cast<unsigned char*>(owner) + 0x20;
    for (void* node = At<void*>(owner, 0x20); node != head;
         node = At<void*>(node, 0x0)) {
        At<Visit790130Fn*>(node, 0x8)(first, second, At<void*>(node, 0xc));
    }
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00790130, nfs::net::VisitAll_790130);
NFS_DIAGNOSTIC_CODE(0x00790130, nfs::net::VisitAll_790130);
