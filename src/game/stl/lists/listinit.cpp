#include "core/hook.h"
#include "core/original.h"

// Two unreferenced constructors of an empty list head of zPhysicsBehaviors
// (the lists stl/clearrelays.cpp and stl/listclear.cpp clear): the sentinel
// links to itself both ways and the two words after it are cleared.
// Placement by content.

namespace nfs::stl {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x006B1880 and 0x006B18A0, 16 bytes each, the same body twice: +0x00
// and +0x04 get `this`, +0x08 and +0x0C get 0; answers `this`. Thiscall,
// no stack words, `ret`.
void* NFS_THISCALL InitHead_6b1880(void* self) {
    At<void*>(self, 0x0u) = self;
    At<void*>(self, 0x4u) = self;
    At<unsigned>(self, 0x8u) = 0u;
    At<unsigned>(self, 0xcu) = 0u;
    return self;
}

}  // namespace nfs::stl

NFS_BIND_CODE(0x006b1880, nfs::stl::InitHead_6b1880);
NFS_DIAGNOSTIC_CODE(0x006b1880, nfs::stl::InitHead_6b1880);
NFS_BIND_CODE(0x006b18a0, nfs::stl::InitHead_6b1880);
NFS_DIAGNOSTIC_CODE(0x006b18a0, nfs::stl::InitHead_6b1880);
