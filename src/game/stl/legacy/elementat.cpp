#include "core/hook.h"
#include "core/original.h"

// Element address in a vector of 0x1C-byte elements whose first element
// pointer is at +0x04. No reference to the body is left in the image;
// placed with the containers by content.

namespace nfs::stl {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x0042CD80, 15 bytes. Answers (+0x04) + index * 0x1C. Thiscall,
// `ret 0x4`.
void* NFS_THISCALL ElementAt_42cd80(void* self, int index) {
    return At<unsigned char*>(self, 0x4) + index * 0x1c;
}

}  // namespace nfs::stl

NFS_BIND_CODE(0x0042cd80, nfs::stl::ElementAt_42cd80);
NFS_DIAGNOSTIC_CODE(0x0042cd80, nfs::stl::ElementAt_42cd80);
