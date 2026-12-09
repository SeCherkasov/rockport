#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::render {
void* NFS_STDCALL MatrixMultiply_7e7d5e(void* out, const void* first, const void* second);
}  // namespace nfs::render



// An object holding three 4x4 matrices back to back (+0x00, +0x40, +0x80)
// whose third is the product of the first two (zPlatform, no callers in
// the image).

namespace nfs::render {

// 0x006BEA40, 18 bytes. D3DXMatrixMultiply through its thunk 0x007E7D5E
// (stdcall, three words): +0x80 = +0x00 times +0x40. The answer (the
// destination) is left in eax as the original leaves it. thiscall, no
// stack words, `ret`.
using Multiply6bea40Fn = void* NFS_STDCALL(void* out, const void* first,
                                           const void* second);

void* NFS_THISCALL MultiplyMatrices_6bea40(void* self) {
    unsigned char* const base = static_cast<unsigned char*>(self);
    return ::nfs::Named<Multiply6bea40Fn>(&::nfs::render::MatrixMultiply_7e7d5e)(base + 0x80, base,
                                                        base + 0x40);
}

}  // namespace nfs::render

NFS_BIND_CODE(0x006bea40, nfs::render::MultiplyMatrices_6bea40);
NFS_DIAGNOSTIC_CODE(0x006bea40, nfs::render::MultiplyMatrices_6bea40);
