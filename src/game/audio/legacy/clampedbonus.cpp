#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::sweep38 {

namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(self) + offset);
}

// A float the original loads with `fld DWORD PTR ds:<address>`.
float Constant(unsigned address) { return *::nfs::OpaqueAt<const float>(address); }

}  // namespace

// ---------------------------------------------------------------------------
// 0x0046EC90, 270 bytes, bare `ret`, cdecl, returns a float in st0.
//
// A staircase of clamps over one field. Read carefully: each `fucompp` asks
// whether the field survived its own clamp unchanged, and answers zero (or
// the running value) when it did not. The polarity of all six branches was
// taken from `test ah,<mask>` and the jump that follows it, never from the
// shape of the source it suggests -- `test ah,0x41` with `jne` is "less or
// equal or unordered", `test ah,5` with `jp` is "greater or equal".
// ---------------------------------------------------------------------------
float ClampedBonus_46ec90(const void* record) {
    const float field = At<float>(record, 0x70u);

    float wide = field;
    if (!(field > Constant(NFS_AT(sharedFloatNegative10)))) {
        wide = Constant(NFS_AT(sharedFloatNegative10));          // -10.0f
    } else if (!(Constant(NFS_AT(sharedFloat20)) >= field)) {
        wide = Constant(NFS_AT(sharedFloat20));          // 20.0f
    }
    if (!(field == wide)) {
        return Constant(NFS_AT(sharedFloatZero));          // 0.0f
    }

    // `fst DWORD PTR [esp]` at 0x0046ECF9 stores four bytes and keeps the wide
    // value on the register stack, so the guard against zero at 0x0046ECFC
    // asks about the unrounded number while the second comparison
    // (`fcomp [esp]` at 0x0046ED16) and the answer both take the rounded one.
    // One float local cannot hold both, and naming a type does not round at
    // -O3; the slot does.
    const long double rampWide =
        static_cast<long double>(At<float>(record, 0x80u)) *
            Constant(NFS_AT(earlySharedFloat0p1)) -
        Constant(NFS_AT(sharedUnitAndBaseInterface));
    volatile float rampSlot = static_cast<float>(rampWide);
    float ramp = rampSlot;
    if (!(rampWide > Constant(NFS_AT(sharedFloatZero)))) {
        ramp = Constant(NFS_AT(sharedFloatZero));
    } else if (!(Constant(NFS_AT(sharedUnitAndBaseInterface)) >= ramp)) {
        ramp = Constant(NFS_AT(sharedUnitAndBaseInterface));          // 1.0f
    }

    float narrow = field;
    if (!(field > Constant(NFS_AT(earlySharedFloatNegativeOne)))) {
        narrow = Constant(NFS_AT(earlySharedFloatNegativeOne));        // -1.0f
    } else if (!(Constant(NFS_AT(sharedUnitAndBaseInterface)) >= field)) {
        narrow = Constant(NFS_AT(sharedUnitAndBaseInterface));
    }
    if (!(field == narrow)) {
        return ramp;
    }

    if (!(At<float>(record, 0x78u) > Constant(NFS_AT(rdata_00894B60)))) {
        return ramp;                           // 3000.0f
    }
    return ramp + Constant(NFS_AT(rdata_00894B5C));       // 10.99998950958252f
}

}  // namespace nfs::sweep38

NFS_BIND_CODE(0x0046ec90, nfs::sweep38::ClampedBonus_46ec90);
NFS_DIAGNOSTIC_CODE(0x0046ec90, nfs::sweep38::ClampedBonus_46ec90);
