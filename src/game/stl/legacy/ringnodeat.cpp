#include "core/hook.h"
#include "core/original.h"

namespace nfs::stl {

namespace leafdetail {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

}  // namespace leafdetail

// 0x0045D380. Walk a circular list from its head: start at the first node
// and take up to `count` more steps, stopping early on coming back around.
// A head that points at itself answers with the head -- the sentinel, not a
// null. Fifty-four callers; the bare jumps at 0x0046F1A0 and 0x0046F240 are
// this same body and become direct registrations once this lands (their
// relays in msvc/relay.cpp go away, or abi flags the OriginalAt loop).
void* NFS_THISCALL RingNodeAt_45d380(void* head, unsigned count) {
    void* node = leafdetail::At<void*>(head, 0);
    if (node == head) {
        return node;
    }
    for (unsigned taken = 0; taken != count;) {
        node = leafdetail::At<void*>(node, 0);
        ++taken;
        if (node == head) {
            break;
        }
    }
    return node;
}

}  // namespace nfs::stl

NFS_BIND_CODE(0x0045d380, nfs::stl::RingNodeAt_45d380);
NFS_DIAGNOSTIC_CODE(0x0045d380, nfs::stl::RingNodeAt_45d380);
NFS_BIND_CODE(0x0046f1a0, nfs::stl::RingNodeAt_45d380);
NFS_DIAGNOSTIC_CODE(0x0046f1a0, nfs::stl::RingNodeAt_45d380);
  // bare-jmp twin
NFS_BIND_CODE(0x0046f240, nfs::stl::RingNodeAt_45d380);
NFS_DIAGNOSTIC_CODE(0x0046f240, nfs::stl::RingNodeAt_45d380);
