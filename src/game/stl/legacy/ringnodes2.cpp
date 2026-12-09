#include "core/hook.h"
#include "core/original.h"

// One more leaf of the circular doubly linked list of stl/ringnodes.cpp
// (+0 next, +4 previous; belongs next to it). No caller or reference in
// the image; it sits in unassigned_14.obj among the movie codecs, and is
// placed here by content: it is list plumbing and nothing else.

namespace nfs::stl {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x007F9CC0, 21 bytes. Unlinks the first node after the head (its
// previous node's next link first, then its next node's previous link),
// poisons both of its links with 0xB (`push 0xb; pop ecx`) and answers the
// node itself -- PopFront_7faa21 without its `- 8`. Thiscall, no stack
// words, `ret`.
void* NFS_THISCALL PopFrontNode_7f9cc0(void* self) {
    unsigned char* const node = At<unsigned char*>(self, 0x0);
    unsigned char* const next = At<unsigned char*>(node, 0x0);
    unsigned char* const prev = At<unsigned char*>(node, 0x4);
    At<unsigned char*>(prev, 0x0) = next;
    At<unsigned char*>(next, 0x4) = prev;
    At<unsigned>(node, 0x0) = 0xbu;
    At<unsigned>(node, 0x4) = 0xbu;
    return node;
}

}  // namespace nfs::stl

NFS_BIND_CODE(0x007f9cc0, nfs::stl::PopFrontNode_7f9cc0);
NFS_DIAGNOSTIC_CODE(0x007f9cc0, nfs::stl::PopFrontNode_7f9cc0);
