#include "core/hook.h"
#include "core/original.h"

// Position helpers of the intrusive singly-linked list block
// 0x007EE300..0x007EE700; belongs next to stl/slist.cpp. A position is one
// word, the element it stands on. No caller or table holds these
// addresses (MSVC inlined every use); placed by their neighbourhood.

namespace nfs::stl {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x007EE3D7, 14 bytes, and byte for byte again at 0x007EE3E5 and
// 0x007EFE74 (next to InsertAfter_7eff01, stl/slistinsert.cpp). Stores the
// stack word at +0x00 and answers the object. Thiscall, `ret 0x4`.
void* NFS_THISCALL Construct_7ee3d7(void* self, void* node) {
    At<void*>(self, 0x0) = node;
    return self;
}

// 0x007EE6D0, 14 bytes, and byte for byte again at 0x007EE6DE and
// 0x007EFEF3. Copies the
// word at +0x00 into the word the stack argument points at; eax is left
// holding that pointer. Thiscall, `ret 0x4`.
void* NFS_THISCALL CopyOut_7ee6d0(void* self, void** out) {
    *out = At<void*>(self, 0x0);
    return out;
}

// 0x007EFE88, 13 bytes. Steps the position to the next element when it
// stands on one (the next pointer is the element's first word); eax is the
// new position, or the null the position already held. The stack word is
// not read (the postfix dummy). Thiscall, `ret 0x4`.
void* NFS_THISCALL Advance_7efe88(void* self, int) {
    void* node = At<void*>(self, 0x0);
    if (node != nullptr) {
        node = *static_cast<void**>(node);
        At<void*>(self, 0x0) = node;
    }
    return node;
}

}  // namespace nfs::stl

NFS_BIND_CODE(0x007ee3d7, nfs::stl::Construct_7ee3d7);
NFS_DIAGNOSTIC_CODE(0x007ee3d7, nfs::stl::Construct_7ee3d7);
NFS_BIND_CODE(0x007ee3e5, nfs::stl::Construct_7ee3d7);
NFS_DIAGNOSTIC_CODE(0x007ee3e5, nfs::stl::Construct_7ee3d7);
NFS_BIND_CODE(0x007ee6d0, nfs::stl::CopyOut_7ee6d0);
NFS_DIAGNOSTIC_CODE(0x007ee6d0, nfs::stl::CopyOut_7ee6d0);
NFS_BIND_CODE(0x007ee6de, nfs::stl::CopyOut_7ee6d0);
NFS_DIAGNOSTIC_CODE(0x007ee6de, nfs::stl::CopyOut_7ee6d0);
NFS_BIND_CODE(0x007efe74, nfs::stl::Construct_7ee3d7);
NFS_DIAGNOSTIC_CODE(0x007efe74, nfs::stl::Construct_7ee3d7);
NFS_BIND_CODE(0x007efe88, nfs::stl::Advance_7efe88);
NFS_DIAGNOSTIC_CODE(0x007efe88, nfs::stl::Advance_7efe88);
NFS_BIND_CODE(0x007ee3c7, nfs::stl::Advance_7efe88);
NFS_DIAGNOSTIC_CODE(0x007ee3c7, nfs::stl::Advance_7efe88);
NFS_BIND_CODE(0x007efef3, nfs::stl::CopyOut_7ee6d0);
NFS_DIAGNOSTIC_CODE(0x007efef3, nfs::stl::CopyOut_7ee6d0);
