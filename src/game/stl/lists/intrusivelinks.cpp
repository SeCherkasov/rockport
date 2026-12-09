#include "core/hook.h"
#include "core/original.h"

// Intrusive list plumbing with no reference left in the image: a node
// unlinked from a doubly linked ring, a node appended to and the first one
// taken off a singly linked ring whose head keeps its last node, and an
// iterator stepped along a link embedded at +0x58. Placed with the list
// plumbing by content (stl/listlink.cpp, stl/slist.cpp).

namespace nfs::stl {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x006CC240, 14 bytes. Unlinks the link (next at +0x00, previous at
// +0x04) from its ring and answers the object it is embedded in, 0x10
// bytes before it. 0x0073ECB0 is the same body. Thiscall, bare `ret`.
void* NFS_THISCALL Unlink_6cc240(void* self) {
    void* const next = At<void*>(self, 0x0);
    void* const previous = At<void*>(self, 0x4);
    At<void*>(previous, 0x0) = next;
    At<void*>(next, 0x4) = previous;
    return static_cast<unsigned char*>(self) - 0x10;
}

// 0x0073EEF0, 17 bytes. Appends `node` to the singly linked ring whose
// head is the object (+0x00 first, +0x04 last): the last node and the head
// both take it, and it points back at the head. eax leaves holding the
// node. Thiscall, `ret 0x4`.
void* NFS_THISCALL Append_73eef0(void* self, void* node) {
    void* const last = At<void*>(self, 0x4);
    At<void*>(self, 0x4) = node;
    At<void*>(last, 0x0) = node;
    At<void*>(node, 0x0) = self;
    return node;
}

// 0x0073F970, 15 bytes. Takes the first node off the same ring; when it
// was also the last, the head points at itself again. Answers the node.
// Thiscall, bare `ret`.
void* NFS_THISCALL PopFront_73f970(void* self) {
    void* const first = At<void*>(self, 0x0);
    At<void*>(self, 0x0) = At<void*>(first, 0x0);
    if (At<void*>(self, 0x4) == first) {
        At<void*>(self, 0x4) = self;
    }
    return first;
}

// 0x006A5120, 22 bytes. Steps the iterator at +0x00 to the object whose
// link at +0x58 the current one's link points at: the link less 0x58, or
// null for a null link. Answers the iterator. Thiscall, bare `ret`.
void* NFS_THISCALL Advance_6a5120(void* self) {
    unsigned char* const link = At<unsigned char*>(At<void*>(self, 0x0), 0x58);
    At<void*>(self, 0x0) = link != nullptr ? link - 0x58 : nullptr;
    return self;
}

}  // namespace nfs::stl

NFS_BIND_CODE(0x006cc240, nfs::stl::Unlink_6cc240);
NFS_DIAGNOSTIC_CODE(0x006cc240, nfs::stl::Unlink_6cc240);
// 0x0073ECB0, 14 bytes: instruction for instruction 0x006CC240.
NFS_BIND_CODE(0x0073ecb0, nfs::stl::Unlink_6cc240);
NFS_DIAGNOSTIC_CODE(0x0073ecb0, nfs::stl::Unlink_6cc240);
NFS_BIND_CODE(0x0073eef0, nfs::stl::Append_73eef0);
NFS_DIAGNOSTIC_CODE(0x0073eef0, nfs::stl::Append_73eef0);
NFS_BIND_CODE(0x0073f970, nfs::stl::PopFront_73f970);
NFS_DIAGNOSTIC_CODE(0x0073f970, nfs::stl::PopFront_73f970);
NFS_BIND_CODE(0x006a5120, nfs::stl::Advance_6a5120);
NFS_DIAGNOSTIC_CODE(0x006a5120, nfs::stl::Advance_6a5120);
