#include "game/math/scalar/fixed_point16_scale.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
}  // namespace nfs::math



// BuildMatrix, zCamera.obj.

// zCamera.obj / zWorld.obj: a scaled rotation matrix from three stored
// angles, and the lazy set-up of a tyre effect's emitter group.

namespace nfs::world {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}


// `mov eax,[edi+N]; mov [esi+M],eax`: four bytes moved as a word, never
// through the register stack.
inline void CopyWord46c620(void* to, unsigned toOffset, const void* from,
                           unsigned fromOffset) {
    __builtin_memcpy(static_cast<unsigned char*>(to) + toOffset,
                     static_cast<const unsigned char*>(from) + fromOffset, 4);
}

// 0x006BDD20 eRotateZ, 0x006BDC60 eRotateY, 0x006BDBB0 eRotateX:
// (out, in, angle), cdecl.
using Rotate46c620Fn = void* (float* out, const float* in, int angle);

}  // namespace

// 0x0046C620, 189 bytes. Fills a 4x4 matrix, every copy a plain word move:
// identity with the diagonal x, y, z taken from the scale +0x10C, rotated
// in place about Z by +0xE0, about Y by +0xB4 and about X by +0x88 (each
// angle times 0x00893348, truncated wide by _ftol; 0x006BDD20, 0x006BDC60,
// 0x006BDBB0), and the translation row set from +0x04, +0x30 and +0x5C.
// Thiscall, `ret 0x4`.
void NFS_THISCALL BuildMatrix_46c620(void* self, float* out) {
    static const unsigned char kOne[] = {0x0, 0x14, 0x28, 0x3c};
    static const unsigned char kZero[] = {0x4,  0x8,  0xc,  0x10, 0x18, 0x1c,
                                          0x20, 0x24, 0x2c, 0x30, 0x34, 0x38};
    ::nfs::StoreWord(out, kOne[0], 0x3f800000u);
    ::nfs::StoreWord(out, kOne[1], 0x3f800000u);
    ::nfs::StoreWord(out, kOne[2], 0x3f800000u);
    for (unsigned index = 0; index < sizeof kZero; ++index) {
        ::nfs::StoreWord(out, kZero[index], 0u);
    }
    ::nfs::StoreWord(out, kOne[3], 0x3f800000u);
    CopyWord46c620(out, 0x0, self, 0x10c);
    CopyWord46c620(out, 0x14, self, 0x10c);
    CopyWord46c620(out, 0x28, self, 0x10c);
    ::nfs::CodeAt<Rotate46c620Fn>(0x006bdd20u)(
        out, out,
        ::nfs::math::IntegerConversion::ToInt32(static_cast<long double>(At<float>(self, 0xe0)) *
                       *reinterpret_cast<const float*>(::nfs::math::FixedPoint16ScaleAddress())));
    ::nfs::CodeAt<Rotate46c620Fn>(0x006bdc60u)(
        out, out,
        ::nfs::math::IntegerConversion::ToInt32(static_cast<long double>(At<float>(self, 0xb4)) *
                       *reinterpret_cast<const float*>(::nfs::math::FixedPoint16ScaleAddress())));
    ::nfs::CodeAt<Rotate46c620Fn>(0x006bdbb0u)(
        out, out,
        ::nfs::math::IntegerConversion::ToInt32(static_cast<long double>(At<float>(self, 0x88)) *
                       *reinterpret_cast<const float*>(::nfs::math::FixedPoint16ScaleAddress())));
    CopyWord46c620(out, 0x30, self, 0x4);
    CopyWord46c620(out, 0x34, self, 0x30);
    CopyWord46c620(out, 0x38, self, 0x5c);
}

}  // namespace nfs::world

NFS_BIND_CODE(0x0046c620, nfs::world::BuildMatrix_46c620);
NFS_DIAGNOSTIC_CODE(0x0046c620, nfs::world::BuildMatrix_46c620);
