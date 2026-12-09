#include "game/math/curves/native_curve_paths.h"
#include "game/memory/pools/pooled_list_nodes.h"
#if !defined(__x86_64__)
#include "core/hook.h"
#endif
#include "core/original.h"
#if !defined(__x86_64__)
#include "core/original_data/shared/objects.h"
#endif

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
void NFS_THISCALL BuildArcLengthTable_659ff0(void* self);
}  // namespace nfs::math



// Unreferenced spline leaves (zMisc.obj). One answers the whole length of
// the curve, with the arc-length table rebuilt first when it is marked
// stale (BuildArcLengthTable_659ff0, 0x00659FF0, clears the flag at +0x14
// and writes the length at +0x20). The other takes a spline out of the
// registry ring at 0x00925B08 that the spline loader fills (0x0065C860).
// Placed with the spline math.

namespace nfs::math {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x00659FF0 -- rebuilds the arc-length table. Thiscall, `ret`.
using Rebuild65a350Fn = void NFS_THISCALL(void* self);

// 0x0065A350, 20 bytes. Rebuilds the table when +0x14 is non-zero, then
// answers the float at +0x20 (a plain `fld`). Thiscall, `ret`.
float NFS_THISCALL Length_65a350(void* self) {
#if defined(__x86_64__)
    auto& path = *static_cast<CubicPath*>(self);
    if (path.dirty != 0) BuildArcLengthTable_659ff0(self);
    return path.length;
#else
    if (At<int>(self, 0x14) != 0) {
        ::nfs::Named<Rebuild65a350Fn>(&::nfs::math::BuildArcLengthTable_659ff0)(self);
    }
    return At<float>(self, 0x20);
#endif
}

// 0x00466440 -- gives a ring node back to its pool. Cdecl, `ret`.

// 0x0065E510, 54 bytes. Walks the ring at 0x00925B08 (+0x00 next, +0x04
// previous, the spline at +0x08) for the first node whose spline's first
// word is the key's first word; that node is unlinked and released through
// 0x00466440 (a tail jump with the node in the argument slot). No match
// does nothing. Cdecl, `ret`.
#if !defined(__x86_64__)
void Unregister_65e510(const unsigned* key) {
    const unsigned wanted = *key;
        unsigned char* const ring = reinterpret_cast<unsigned char*>(NFS_AT(bss_00925B08));
    unsigned char* node = At<unsigned char*>(ring, 0x0);
    while (node != ring) {
        if (*At<unsigned*>(node, 0x8) == wanted) {
            void* const next = At<void*>(node, 0x0);
            void* const previous = At<void*>(node, 0x4);
            At<void*>(previous, 0x0) = next;
            At<void*>(next, 0x4) = previous;
            ::nfs::memory::PooledListNodes::Release(node);
            return;
        }
        node = At<unsigned char*>(node, 0x0);
    }
}
#endif

}  // namespace nfs::math

#if !defined(__x86_64__)
NFS_BIND_CODE(0x0065a350, nfs::math::Length_65a350);
#endif
#if !defined(__x86_64__)
NFS_DIAGNOSTIC_CODE(0x0065a350, nfs::math::Length_65a350);
#endif
#if !defined(__x86_64__)
NFS_BIND_CODE(0x0065e510, nfs::math::Unregister_65e510);
#endif
#if !defined(__x86_64__)
NFS_DIAGNOSTIC_CODE(0x0065e510, nfs::math::Unregister_65e510);
#endif
