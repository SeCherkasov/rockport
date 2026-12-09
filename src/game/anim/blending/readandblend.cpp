#if defined(__x86_64__)
#include "game/anim/blending/blend_orchestration.h"
#include "game/math/calculation.h"
#include "game/math/precision_arithmetic.h"
#include <bit>
namespace nfs::anim {
void* ReadAndBlend(float ratio, unsigned** anchor, unsigned** source, void* destination, float* scratch) {
    auto* dest = reinterpret_cast<float*>(static_cast<unsigned char*>(destination) + 16);
    for (unsigned i = 0; i < 3; ++i) {
        scratch[i] = std::bit_cast<float>(**anchor);
        ++*anchor;
    }
    for (unsigned i = 0; i < 3; ++i) {
        dest[i] = std::bit_cast<float>(**source);
        ++*source;
    }
    math::WithPrecision([&]<class Real>() {
        for (unsigned i = 0; i < 3; ++i)
            dest[i] = math::RoundCalculation<Real>(
                math::RoundCalculation<Real>(
                    math::RoundCalculation<Real>(math::Calculation(dest[i]) - scratch[i]) * ratio) +
                scratch[i]);
    });
    return destination;
}
} // namespace nfs::anim

#else
#include "core/hook.h"
#include "core/original.h"
#include "game/anim/original_data/objects.h"

// ReadAndBlend, zEagl4Anim.obj.

namespace nfs::leaf18 {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// --------------------------------------------------------------- 0x004997A0

// The same two readers again, over two cursors, and then one blend.
//
// Three words come off the first cursor into three globals that lie next to
// each other, three come off the second into the destination at +0x10, +0x14
// and +0x18, and each of those three is then moved toward its global by the
// ratio: `(x - anchor) * ratio + anchor`, spelled in that order because that
// is the order of the fsub, fmul and fadd.
//
// The words are bits, not numbers, until the blend reads them back: the
// original moves them with `mov` and only then touches them with `fld`. They
// are written here through a bit cast into the same float the blend reads, so
// that one type covers each address and nothing is read through a second one.
void* ReadAndBlend_4997a0(float ratio, unsigned** anchor, unsigned** source,
                          void* dest) {
    NFS_OBJ(bss_0091134C) = __builtin_bit_cast(float, **anchor);
    *anchor += 1;
    NFS_OBJ(bss_00911350) = __builtin_bit_cast(float, **anchor);
    *anchor += 1;
    NFS_OBJ(bss_00911354) = __builtin_bit_cast(float, **anchor);
    *anchor += 1;

    At<float>(dest, 0x10) = __builtin_bit_cast(float, **source);
    *source += 1;
    At<float>(dest, 0x14) = __builtin_bit_cast(float, **source);
    *source += 1;
    At<float>(dest, 0x18) = __builtin_bit_cast(float, **source);
    *source += 1;

    At<float>(dest, 0x10) =
        (At<float>(dest, 0x10) - NFS_OBJ(bss_0091134C)) * ratio +
        NFS_OBJ(bss_0091134C);
    At<float>(dest, 0x14) =
        (At<float>(dest, 0x14) - NFS_OBJ(bss_00911350)) * ratio +
        NFS_OBJ(bss_00911350);
    At<float>(dest, 0x18) =
        (At<float>(dest, 0x18) - NFS_OBJ(bss_00911354)) * ratio +
        NFS_OBJ(bss_00911354);
    return dest;
}

}  // namespace nfs::leaf18

NFS_BIND_CODE(0x004997a0, nfs::leaf18::ReadAndBlend_4997a0);
NFS_DIAGNOSTIC_CODE(0x004997a0, nfs::leaf18::ReadAndBlend_4997a0);

#endif
