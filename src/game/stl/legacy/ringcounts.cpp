#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
}  // namespace nfs::stl



// Counts over a ring held at +0x04 against a stored count at +0xC0.

namespace nfs::stl {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// bList::TraversebList 0x0045D3A0 (stl/rings.cpp): thiscall, one stack
// word, `ret 4`; asked with null it answers the ring's size.
using Traverse7a2bd0Fn = int NFS_THISCALL(void* ring, void* node);

}  // namespace

// 0x007A2BD0, 21 bytes. The size of the ring at +0x04 minus the word at
// +0xC0. thiscall, no stack words, `ret`.
int NFS_THISCALL Remaining_7a2bd0(void* self) {
    const int size = ::nfs::CodeAt<Traverse7a2bd0Fn>(0x0045d3a0u)(
        static_cast<unsigned char*>(self) + 0x4, nullptr);
    return size - At<int>(self, 0xc0);
}

// 0x007A2BF0, 26 bytes. 1 when the size of the ring at +0x04 equals the
// word at +0xC0, else 0 (`sub; neg; sbb; inc`), in the whole of eax.
// thiscall, no stack words, `ret`.
int NFS_THISCALL IsFull_7a2bf0(void* self) {
    const int size = ::nfs::CodeAt<Traverse7a2bd0Fn>(0x0045d3a0u)(
        static_cast<unsigned char*>(self) + 0x4, nullptr);
    return size - At<int>(self, 0xc0) == 0 ? 1 : 0;
}

}  // namespace nfs::stl

NFS_BIND_CODE(0x007a2bd0, nfs::stl::Remaining_7a2bd0);
NFS_DIAGNOSTIC_CODE(0x007a2bd0, nfs::stl::Remaining_7a2bd0);
NFS_BIND_CODE(0x007a2bf0, nfs::stl::IsFull_7a2bf0);
NFS_DIAGNOSTIC_CODE(0x007a2bf0, nfs::stl::IsFull_7a2bf0);
