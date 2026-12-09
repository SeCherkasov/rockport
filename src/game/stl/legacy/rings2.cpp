#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
unsigned NFS_THISCALL RingPositionOf(const void* self, const void* node);
}  // namespace nfs::stl



// zEcstasy.obj: the zero-based position of a node in a ring, next to
// stl/rings.cpp (0x0045D3A0). Nothing in the image refers to it.

namespace nfs::stl {

// 0x0045D3A0 (stl/rings.cpp, RingPositionOf): thiscall, `ret 0x4`;
// one-based position, the size for null, zero when absent.
using Position50d590Fn = unsigned NFS_THISCALL(const void* self,
                                               const void* node);

// 0x0050D590, 14 bytes. 0x0045D3A0 on this (ecx passed through) with the
// node, minus one. Thiscall, `ret 0x4`.
unsigned NFS_THISCALL IndexOf_50d590(const void* self, const void* node) {
    return ::nfs::Named<Position50d590Fn>(&::nfs::stl::RingPositionOf)(self, node) - 1u;
}

}  // namespace nfs::stl

NFS_BIND_CODE(0x0050d590, nfs::stl::IndexOf_50d590);
NFS_DIAGNOSTIC_CODE(0x0050d590, nfs::stl::IndexOf_50d590);
