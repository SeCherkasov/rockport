#include "core/hook.h"
#include "core/original.h"

// The constructor of the three-word singly linked list that ClearList_7ee350
// (stl/slist.cpp, right after this body) empties: it zeroes the same three
// words. Nothing in the image calls this copy; the users inline it. With
// it the empty iterator of a second copy of the same list code (0x007EFE74
// sets the node, 0x007EFE88 steps it, 0x007EFE9A appends), and that copy's
// clear, which is ClearList_7ee350 byte for byte.

namespace nfs::stl {

// stl/slist.cpp: empties the list; thiscall, no stack words.
void NFS_THISCALL ClearList_7ee350(void* self);

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x007EE343, 13 bytes. Zeroes +0x04, +0x00 and +0x08 and answers self.
// Thiscall, no stack words, bare `ret`.
void* NFS_THISCALL Construct_7ee343(void* self) {
    At<unsigned>(self, 0x4) = 0;
    At<unsigned>(self, 0x0) = 0;
    At<unsigned>(self, 0x8) = 0;
    return self;
}

// 0x007EFE82, 6 bytes. The iterator with no node: the word +0x00 is
// cleared and self answered. Thiscall, no stack words, bare `ret`.
void* NFS_THISCALL Construct_7efe82(void* self) {
    At<unsigned>(self, 0x0) = 0;
    return self;
}

}  // namespace nfs::stl

NFS_BIND_CODE(0x007ee343, nfs::stl::Construct_7ee343);
NFS_DIAGNOSTIC_CODE(0x007ee343, nfs::stl::Construct_7ee343);
NFS_BIND_CODE(0x007efe82, nfs::stl::Construct_7efe82);
NFS_DIAGNOSTIC_CODE(0x007efe82, nfs::stl::Construct_7efe82);
// 0x007EFE53, 33 bytes: the same thirty-three bytes as 0x007EE350 (its only
// reference is the unwind funclet at 0x0088F14A), so the one body serves.
NFS_BIND_CODE(0x007efe53, nfs::stl::ClearList_7ee350);
NFS_DIAGNOSTIC_CODE(0x007efe53, nfs::stl::ClearList_7ee350);
