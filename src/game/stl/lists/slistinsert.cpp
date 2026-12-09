#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
void NFS_THISCALL PushFront_7ee548(void* self, void* node);
}  // namespace nfs::stl



// The hook-at-+0x00 layout of the intrusive list in stl/slist.cpp (head
// +0x0, tail +0x4, count +0x8): insertion after a given element, the
// counterpart of InsertAfter_7ee477.

namespace nfs::stl {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x007EFED8, the byte twin of PushFront_7ee548 (stl/slist.cpp): thiscall,
// one stack word, `ret 0x4`.
using PushFront7eff01Fn = void NFS_THISCALL(void* self, void* node);

// 0x007EFF01, 46 bytes. With no element to insert after, the node goes to
// the front (0x007EFED8). Otherwise the tail moves to the node when the
// element was last (tested on its old link), the node takes the element's
// link, the element links to the node and the count grows. Nothing
// deliberate is left in eax, and the one caller (0x007EF88E) does not read
// it. Thiscall, two stack words, `ret 0x8`.
void NFS_THISCALL InsertAfter_7eff01(void* self, void* where, void* node) {
    if (where == nullptr) {
        ::nfs::Named<PushFront7eff01Fn>(&::nfs::stl::PushFront_7ee548)(self, node);
        return;
    }
    if (At<void*>(where, 0x0) == nullptr) {
        At<void*>(self, 0x4) = node;
    }
    At<void*>(node, 0x0) = At<void*>(where, 0x0);
    At<void*>(where, 0x0) = node;
    ++At<unsigned>(self, 0x8);
}

}  // namespace nfs::stl

NFS_BIND_CODE(0x007eff01, nfs::stl::InsertAfter_7eff01);
NFS_DIAGNOSTIC_CODE(0x007eff01, nfs::stl::InsertAfter_7eff01);
