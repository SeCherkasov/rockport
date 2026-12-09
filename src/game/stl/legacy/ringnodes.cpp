#include "core/hook.h"
#include "core/original.h"

// Leaves of a circular doubly linked list whose head is its own first node
// (+0 next, +4 previous). None of them has a caller or reference left in
// the image; they sit in unassigned_14.obj among the movie codecs, and are
// placed here by content: they are list plumbing and nothing else.

namespace nfs::stl {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x007F9C7A and 0x007FA24A, 8 bytes each, byte for byte the same: the
// empty ring, both links pointing at the head, which is answered.
// Thiscall, no stack words, `ret`.
void* NFS_THISCALL Init_7f9c7a(void* self) {
    At<void*>(self, 0x0) = self;
    At<void*>(self, 0x4) = self;
    return self;
}

// 0x007F9C88, 8 bytes. Answers 1 when the head's next link is the head
// itself (`xor eax,eax; sete al`: the whole of eax), otherwise 0.
// Thiscall, no stack words, `ret`.
unsigned NFS_THISCALL Empty_7f9c88(void* self) {
    return At<void*>(self, 0x0) == self ? 1u : 0u;
}

// 0x007FAA21, 24 bytes. Unlinks the first node after the head (its
// previous node's next link first, then its next node's previous link),
// poisons both of its links with 0xB and answers the node less 8, the
// object that carries it. Thiscall, no stack words, `ret`.
void* NFS_THISCALL PopFront_7faa21(void* self) {
    unsigned char* const node = At<unsigned char*>(self, 0x0);
    unsigned char* const next = At<unsigned char*>(node, 0x0);
    unsigned char* const prev = At<unsigned char*>(node, 0x4);
    At<unsigned char*>(prev, 0x0) = next;
    At<unsigned char*>(next, 0x4) = prev;
    At<unsigned>(node, 0x0) = 0xbu;
    At<unsigned>(node, 0x4) = 0xbu;
    return node - 8;
}

}  // namespace nfs::stl

NFS_BIND_CODE(0x007f9c7a, nfs::stl::Init_7f9c7a);
NFS_DIAGNOSTIC_CODE(0x007f9c7a, nfs::stl::Init_7f9c7a);
NFS_BIND_CODE(0x007fa24a, nfs::stl::Init_7f9c7a);
NFS_DIAGNOSTIC_CODE(0x007fa24a, nfs::stl::Init_7f9c7a);
NFS_BIND_CODE(0x007f9c88, nfs::stl::Empty_7f9c88);
NFS_DIAGNOSTIC_CODE(0x007f9c88, nfs::stl::Empty_7f9c88);
NFS_BIND_CODE(0x007faa21, nfs::stl::PopFront_7faa21);
NFS_DIAGNOSTIC_CODE(0x007faa21, nfs::stl::PopFront_7faa21);
NFS_BIND_CODE(0x007fa285, nfs::stl::PopFront_7faa21);
NFS_DIAGNOSTIC_CODE(0x007fa285, nfs::stl::PopFront_7faa21);
