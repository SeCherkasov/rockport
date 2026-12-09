#include "game/math/vectors/vector_transform.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// EvaluateCubic, zMain.obj.

namespace nfs::init {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x00649590, 96 bytes. Cubic evaluation: the row {1, t, t*t, t*t*t}
// (t*t narrowed by `fst` at 0x006495AD, the cube taken from the wide
// square and narrowed by `fstp` at 0x006495BD) goes through the 0x40-byte
// matrix `index` of the array at +0x28 and then through `matrix`, both by
// 0x0045ED10 (cdecl eMulVector(out, matrix, vector), D3DXVECTOR4 out).
// Thiscall, four stack words, `ret 0x10`.
void NFS_THISCALL EvaluateCubic_649590(void* self, void* out,
                                       unsigned bits, unsigned index,
                                       void* matrix) {
    // t goes into the row as its bits (`mov` at 0x00649599), not through
    // the coprocessor.
    unsigned basis[4];
    float temp[4];
    const float t = __builtin_bit_cast(float, bits);
    const long double square = static_cast<long double>(t) * t;
    volatile float slot2 = square;
    volatile float slot3 = square * t;
    basis[0] = 0x3f800000u;
    basis[1] = bits;
    basis[2] = __builtin_bit_cast(unsigned, static_cast<float>(slot2));
    basis[3] = __builtin_bit_cast(unsigned, static_cast<float>(slot3));
    void* const entry = At<unsigned char*>(self, 0x28) + (index << 6);
    const auto mul = &::nfs::math::eMulVector;
    mul(temp, entry, basis);
    mul(out, matrix, temp);
}

}  // namespace nfs::init

NFS_BIND_CODE(0x00649590, nfs::init::EvaluateCubic_649590);
NFS_DIAGNOSTIC_CODE(0x00649590, nfs::init::EvaluateCubic_649590);
