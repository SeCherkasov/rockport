#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
void NFS_THISCALL EmitBillboardQuad_6c1160(void* /*self*/, void* record, const float* right, const float* up, int flags, const float* first, const float* second);
}  // namespace nfs::math



// EmitQuad, zEcstasy.obj.

namespace nfs::render {
// 0x006C1160: emits a billboard quad, stdcall with six words, `ret 0x18`;
// it writes ecx (at 0x006C1185) before any read, so the 0x009877CC the
// original loads there reaches nothing.
using Quad4fef00Fn = void NFS_THISCALL (void* /*self*/, void* record, const float* right, const float* up, int flags, const float* first, const float* second);

// 0x004FEF00, 41 bytes. Forwards its six words, in order, to 0x006C1160.
// Cdecl, bare `ret`.
void EmitQuad_4fef00(void* record, const float* right, const float* up,
                     int flags, const float* first, const float* second) {
    ::nfs::Named<Quad4fef00Fn>(&::nfs::math::EmitBillboardQuad_6c1160)(nullptr, record, right, up, flags,
                                             first, second);
}

}  // namespace nfs::render

NFS_BIND_CODE(0x004fef00, nfs::render::EmitQuad_4fef00);
NFS_DIAGNOSTIC_CODE(0x004fef00, nfs::render::EmitQuad_4fef00);
