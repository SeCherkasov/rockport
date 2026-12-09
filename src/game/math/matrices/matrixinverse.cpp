#include "core/hook.h"
#include "core/original.h"

namespace nfs::math {
void* NFS_STDCALL MatrixInverse_7e7d70(void* out, void* determinant, const void* matrix);;
using MatrixInverse_7e7d70Fn = void* NFS_STDCALL(void* out, void* determinant, const void* matrix);;
}  // namespace nfs::math

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
}  // namespace nfs::math



// A front for D3DXMatrixInverse without the determinant. The import relay
// 0x007E7D70 is math/d3dximports2.cpp.

namespace nfs::math {

// 0x007E7D70 -- D3DXMatrixInverse (out, determinant, matrix): stdcall,
// three words, answers out (or 0 for a singular matrix).
using Inverse6bde40Fn = void* NFS_STDCALL(void* out, float* determinant,
                                          const void* matrix);

// 0x006BDE40, 18 bytes. The inverse of `matrix` into `out`, no
// determinant asked for; the answer stays in eax. Cdecl, two words, `ret`.
void* Invert_6bde40(void* out, const void* matrix) {
    return ::nfs::Named<::nfs::math::MatrixInverse_7e7d70Fn>(&::nfs::math::MatrixInverse_7e7d70)(out, nullptr, matrix);
}

}  // namespace nfs::math

NFS_BIND_CODE(0x006bde40, nfs::math::Invert_6bde40);
NFS_DIAGNOSTIC_CODE(0x006bde40, nfs::math::Invert_6bde40);
