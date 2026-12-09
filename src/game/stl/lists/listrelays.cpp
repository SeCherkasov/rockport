#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::memory {
void HeapFree(void* block);
}  // namespace nfs::memory



// Ring lookup, byte comparison and heap-node removal entries.

namespace nfs::stl {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x00452F20, 11 bytes. The first link (+0x00) of a ring whose sentinel is
// the object, or null when the link at +0x04 comes back to the sentinel.
// Thiscall, `ret`.
void* NFS_THISCALL FrontOrNull_452f20(void* self) {
    if (At<void*>(self, 0x4) == self) {
        return nullptr;
    }
    return At<void*>(self, 0x0);
}

// 0x00453280, 17 bytes. std::max over unsigned bytes: the second reference
// when its byte is above the first (`jae` keeps the first on a tie). Cdecl,
// `ret`.
const unsigned char* Max_453280(const unsigned char* left,
                                const unsigned char* right) {
    return *left < *right ? right : left;
}

// 0x004655F0 -- gives a block back to the general heap. Cdecl, `ret`.
using Free65d550Fn = void(void* block);

// 0x0065D550, 28 bytes. A non-null node (+0x00 next, +0x04 previous) is
// unlinked from its ring and freed through 0x004655F0 (a tail jump with the
// node in the argument slot); null does nothing. Cdecl, `ret`.
void EraseNode_65d550(void* node) {
    if (node == nullptr) {
        return;
    }
    void* const next = At<void*>(node, 0x0);
    void* const previous = At<void*>(node, 0x4);
    At<void*>(previous, 0x0) = next;
    At<void*>(next, 0x4) = previous;
    ::nfs::Named<Free65d550Fn>(&::nfs::memory::HeapFree)(node);
}

}  // namespace nfs::stl

NFS_BIND_CODE(0x00452f20, nfs::stl::FrontOrNull_452f20);
NFS_DIAGNOSTIC_CODE(0x00452f20, nfs::stl::FrontOrNull_452f20);
NFS_BIND_CODE(0x00453280, nfs::stl::Max_453280);
NFS_DIAGNOSTIC_CODE(0x00453280, nfs::stl::Max_453280);
NFS_BIND_CODE(0x0065d550, nfs::stl::EraseNode_65d550);
NFS_DIAGNOSTIC_CODE(0x0065d550, nfs::stl::EraseNode_65d550);
