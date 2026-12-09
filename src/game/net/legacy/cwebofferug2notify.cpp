#include "core/hook.h"
#include "core/original.h"

// CWebOfferUG2, unassigned_00.obj: a slot of the table 0x0089B230 next to
// Finished (0x0078E030, net/cwebofferug2.cpp).

namespace nfs::net {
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

// 0x0078E010, 23 bytes. Slot 15 of 0x0089B230: tells the listener at
// +0x738 through its slot +4 (thiscall, four words, as in Finished)
// the message 0xD09F00D5 with three zero words; the listener's answer
// passes through. Thiscall, `ret`.
using Notify78e010Fn = int NFS_THISCALL(void* self, unsigned message,
                                        int first, int value, int last);

int NFS_THISCALL Notify_78e010(void* self) {
    void* const listener = At<void*>(self, 0x738);
    return Slot<Notify78e010Fn>(listener, 0x4)(listener, 0xd09f00d5u, 0, 0,
                                               0);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0078e010, nfs::net::Notify_78e010);
NFS_DIAGNOSTIC_CODE(0x0078e010, nfs::net::Notify_78e010);
