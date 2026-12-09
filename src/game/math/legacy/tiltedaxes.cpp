#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/mid_rdata_numeric_operands.h"
#include "core/original_data/shared/early_shared_numeric_operands.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/car/vehicles/helicopter_acceleration_tuning.h"
#include "core/field.h"
#include "game/math/vectors/vector_constants.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/math/legacy/rawmath.h"
#include "core/x87.h"
#include "game/math/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
}  // namespace nfs::math



// 0x006A2030, 1013 bytes, thiscall, `ret 0x8` -- `this` in ecx and two stack
// words, a motion triple that the body both fills and reads and a triple it
// answers into. One caller, 0x006A2430.
//
// Two things hang off the object and neither is ever null-checked here: a
// driver at +0xC8, reached through its own table on every use, and a tuning
// block at +0xA4 that supplies four scalars (+0x1C, +0x38, +0x40, +0x60).
//
// The shape is the same thing done twice. A scalar is built from the motion
// and a tuning scalar, clamped to a tenth either way, turned into an angle by
// a whole turn and taken through `fsin`; an axis is asked of the driver, its
// middle component replaced by that sine, the result normalised, and the
// cross product of the normalised axis with the axis as it came handed back
// to the driver. A second scalar falls out of the cross product, clamped to
// one either way, and the three of those are what the answer carries.
//
// -- what the frame reuses ------------------------------------------------
//
// [esp+0x54] of the settled frame is the incoming motion pointer's own slot,
// used as a local for both angles; `ret 0x8` snaps it off, so that is legal
// for the callee and invisible to the caller. [esp+0x38] holds the first
// cross product and then the second. [esp+0x8] holds three words that go out
// as the answer: the first two clamped scalars in its first and third places
// and nought in the middle, put there at 0x006A222C after the driver has
// already been handed the vector that was there before it.
//
// -- where the rounding is ------------------------------------------------
//
// Four of the stores are `fst` rather than `fstp`, which puts a rounded float
// in memory and leaves the value on the stack at full width: 0x006A2098,
// 0x006A2254, 0x006A2299 and 0x006A23A3. In each of the four the comparison
// that follows reads the *wide* value and the work that follows reads the
// *rounded* one, so the two cannot be one variable here.
//
//   0x006A2098  the lifted third component, rounded into the motion and
//               carried wide into the first angle (`fmul st,st(1)`)
//   0x006A2254  the first clamped scalar, tested wide against 1.0
//   0x006A2299  the second angle, tested wide against 0.1
//   0x006A23A3  the second clamped scalar, tested wide against 1.0
//
// -- the clamps -----------------------------------------------------------
//
// Every clamp is a pair of tests and each is plain. The upper one is mask 0x5
// with `jp` (0x006A211A, 0x006A2260, 0x006A22A5, 0x006A23AF), which sends
// "greater", "equal" and "unordered" alike to the ceiling, and that is what
// `!(x < ceiling)` says in C++. The lower one is mask 0x41 with `jne`
// (0x006A212F, 0x006A2275, 0x006A22BA, 0x006A23C4) over `floor` against the
// value, which keeps the value on "less", "equal" and "unordered", and that
// is what `floor > x` says. Neither needs the doubled form.
//
// The two head guards are mask 0x41 with `jne` as well (0x006A20C5,
// 0x006A20DD, 0x006A20F8): plain `> 0.0`, `> 15.0` and `> 0.0`, an unordered
// answer failing each of them exactly as it fails `>` in C++.
//
// -- the calls ------------------------------------------------------------
//
// Every indirect call here takes the driver in ecx and clears its own stack
// words; that is not read off any one target but off the frame, which only
// balances at 0x006A2197, 0x006A232A and the epilogue if each of them does.
// The `push 0x0` at 0x006A2331 belongs to the call at 0x006A238E, eight
// instructions and three floating-point stores later.
//
// 0x0040FE20 is one of ours -- nfs::math::NormaliseIntoGated -- and it is
// called through its checked declaration. The original hands it the same address
// twice, which that body says in as many words is safe in place.
//
// The last call is handed the address 0x008A2FB4, a word of nought in the
// image, as a pointer and not as a value.

namespace nfs::math {
namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
inline const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(
        reinterpret_cast<const char*>(self) + offset);
}

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

inline long double Wide(float value) { return value; }

inline void** VtableOf(void* object) {
    return *reinterpret_cast<void***>(object);
}

// A word moved as a word. The original copies these triples with `mov`, never
// through the coprocessor, and a signalling value carried by `fld`/`fstp`
// would not come out the same.
inline unsigned WordAt(const void* base, unsigned offset) {
    unsigned value;
    __builtin_memcpy(&value, reinterpret_cast<const char*>(base) + offset,
                     sizeof value);
    return value;
}

// The driver's table. Slot 0xA4 and slot 0xA0 take a triple by address and a
// nought; 0x94 takes one address; 0x34 and 0x38 fill a triple by address;
// 0x24 and 0x28 answer an address; 0x2C answers a number, and it is compared
// where it lies, so the width of that answer belongs to whatever stands
// behind the slot rather than to this call.
using TakeTripleFn = void NFS_THISCALL(void* driver, const void* triple,
                                       int flag);
using TakeOneFn = void NFS_THISCALL(void* driver, const void* triple);
using FillTripleFn = void NFS_THISCALL(void* driver, float* triple);
using AskTripleFn = const float* NFS_THISCALL(void* driver);
using AskNumberFn = long double NFS_THISCALL(void* driver);

// 0x0040FE20 -- normalise a triple into a triple, with a gate on the length.
// Ours: nfs::math::NormaliseIntoGated, checked Named call. cdecl, bare `ret`.
using NormaliseFn = float*(const float* source, float* destination);

}  // namespace

void NFS_THISCALL TiltTwoAxesFromSines_6a2030(void* self, float* motion,
                                              void* answer) {
    void* const tune = At<void*>(self, 0xa4);

    // 0x006A2046.
    void* const opening = At<void*>(self, 0xc8);
    reinterpret_cast<TakeTripleFn*>(VtableOf(opening)[0xa4 / 4])(opening,
                                                                 motion, 0);

    // 0x006A204C..0x006A206D.
    At<float>(self, 0x6c) = Wide(At<float>(self, 0x6c)) * Constant(NFS_AT_INT(earlySharedFloatFour));
    At<float>(self, 0x70) = Wide(At<float>(self, 0x70)) * Constant(NFS_AT_INT(earlySharedFloatFour));
    At<float>(self, 0x74) = Wide(At<float>(self, 0x74)) * Constant(NFS_AT_INT(earlySharedFloatFour));

    // 0x006A2070..0x006A2098. The third one is `fst`: the motion keeps the
    // rounded value and the angle below is built from the wide one.
    motion[0] = (Wide(At<float>(self, 0x6c)) + motion[0]) * Constant(NFS_AT_INT(sharedFloat0p2));
    motion[1] = (Wide(At<float>(self, 0x70)) + motion[1]) * Constant(NFS_AT_INT(sharedFloat0p2));
    const long double lifted =
        (Wide(At<float>(self, 0x74)) + motion[2]) * Constant(NFS_AT_INT(sharedFloat0p2));
    motion[2] = lifted;

    // 0x006A20A1..0x006A20B4.
    volatile float firstSlot =
        -((Wide(Constant(NFS_AT_INT(earlySharedFloatNine))) / Constant(::nfs::car::HelicopterAccelerationMaximumAddress())) * lifted *
          At<float>(tune, 0x38));
    float firstAngle = firstSlot;

    // 0x006A20BA..0x006A210A: three guards in a row, and the addition only
    // when all three hold.
    if (motion[1] > Constant(NFS_AT_INT(sharedFloatZero))) {
        void* const driver = At<void*>(self, 0xc8);
        const long double speed =
            reinterpret_cast<AskNumberFn*>(VtableOf(driver)[0x2c / 4])(driver);
        if (speed > Constant(NFS_AT_INT(earlySharedFloatFifteen))) {
            void* const again = At<void*>(self, 0xc8);
            const float* const place =
                reinterpret_cast<AskTripleFn*>(VtableOf(again)[0x24 / 4])(
                    again);
            if (place[1] > Constant(NFS_AT_INT(sharedFloatZero))) {
                volatile float raised =
                    Wide(motion[1]) * Constant(NFS_AT_INT(rdata_008AAE60)) + firstAngle;
                firstAngle = raised;
            }
        }
    }

    // 0x006A210E..0x006A2146: both tests read the slot, which already holds
    // the rounded value.
    if (!(firstAngle < Constant(NFS_AT_INT(earlySharedFloat0p1)))) {
        firstAngle = Constant(NFS_AT_INT(earlySharedFloat0p1));
    } else if (Constant(NFS_AT_INT(rdata_008AAE40)) > firstAngle) {
        firstAngle = -0.1f;  // 0xBDCCCCCD, the immediate at 0x006A2136
    }

    // 0x006A214A..0x006A21EE: the first axis, tilted and crossed.
    float axis[3];
    void* const first = At<void*>(self, 0xc8);
    reinterpret_cast<FillTripleFn*>(VtableOf(first)[0x34 / 4])(first, axis);

    const long double firstTurn =
        ::nfs::Sine(Wide(firstAngle) * Constant(NFS_AT_INT(sharedFullTurnRadians)));
    float asGiven[3];
    ::nfs::StoreWord(asGiven, 0x0, WordAt(axis, 0x0));
    ::nfs::StoreWord(asGiven, 0x4, WordAt(axis, 0x4));
    ::nfs::StoreWord(asGiven, 0x8, WordAt(axis, 0x8));
    axis[1] = firstTurn;
    ::nfs::Named<NormaliseFn>(&::nfs::math::NormaliseIntoGated)(axis, axis);

    float turned[3];
    turned[0] = Wide(asGiven[2]) * axis[1] - Wide(asGiven[1]) * axis[2];
    turned[1] = Wide(axis[2]) * asGiven[0] - Wide(axis[0]) * asGiven[2];
    turned[2] = Wide(asGiven[1]) * axis[0] - Wide(asGiven[0]) * axis[1];

    // 0x006A21F4..0x006A223F. The driver's own triple goes back to it once,
    // and only then are the second and third words of that slot cleared: what
    // the answer carries out of them is written later.
    alignas(4) unsigned char carried[0x0c];
    void* const holder = At<void*>(self, 0xc8);
    const float* const held =
        reinterpret_cast<AskTripleFn*>(VtableOf(holder)[0x28 / 4])(holder);
    ::nfs::StoreWord(carried, 0x0, WordAt(held, 0x0));
    ::nfs::StoreWord(carried, 0x4, WordAt(held, 0x4));
    ::nfs::StoreWord(carried, 0x8, WordAt(held, 0x8));
    void* const takerOne = At<void*>(self, 0xc8);
    reinterpret_cast<TakeTripleFn*>(VtableOf(takerOne)[0xa4 / 4])(takerOne,
                                                                  carried, 0);
    ::nfs::StoreWord(carried, 0x4, 0u);
    ::nfs::StoreWord(carried, 0x8, 0u);
    void* const takerTwo = At<void*>(self, 0xc8);
    reinterpret_cast<TakeTripleFn*>(VtableOf(takerTwo)[0xa4 / 4])(takerTwo,
                                                                  turned, 0);

    // 0x006A2245..0x006A2282: `fst`, so the ceiling is tested wide and the
    // floor against the rounded value.
    const long double sideways = -(Wide(turned[0]) * At<float>(tune, 0x1c));
    volatile float sidewaysSlot = sideways;
    float sidewaysHeld = sidewaysSlot;
    if (!(sideways < Constant(NFS_AT_INT(sharedUnitAndBaseInterface)))) {
        sidewaysHeld = Constant(NFS_AT_INT(sharedUnitAndBaseInterface));
    } else if (Constant(NFS_AT_INT(sharedVehicleAndMathNegativeOne)) > sidewaysHeld) {
        sidewaysHeld = Constant(NFS_AT_INT(sharedVehicleAndMathNegativeOne));
    }
    ::nfs::StoreWord(carried, 0x0, sidewaysHeld);

    // 0x006A2286..0x006A22D9.
    const long double secondRaw =
        -((Wide(Constant(NFS_AT_INT(sharedFloat12))) / Constant(::nfs::car::HelicopterAccelerationMaximumAddress())) * motion[0] *
          At<float>(tune, 0x40));
    volatile float secondSlot = secondRaw;
    float secondAngle = secondSlot;
    if (!(secondRaw < Constant(NFS_AT_INT(earlySharedFloat0p1)))) {
        secondAngle = Constant(NFS_AT_INT(earlySharedFloat0p1));
    } else if (Constant(NFS_AT_INT(rdata_008AAE40)) > secondAngle) {
        secondAngle = -0.1f;  // 0xBDCCCCCD, the immediate at 0x006A22C1
    }

    // 0x006A22DD..0x006A238E: the second axis, and this time it is the copy
    // that is tilted and normalised while the axis as it came stays put.
    float second[3];
    void* const asker = At<void*>(self, 0xc8);
    reinterpret_cast<FillTripleFn*>(VtableOf(asker)[0x38 / 4])(asker, second);

    const long double secondTurn =
        ::nfs::Sine(Wide(secondAngle) * Constant(NFS_AT_INT(sharedFullTurnRadians)));
    float work[3];
    ::nfs::StoreWord(work, 0x0, WordAt(second, 0x0));
    ::nfs::StoreWord(work, 0x4, WordAt(second, 0x4));
    ::nfs::StoreWord(work, 0x8, WordAt(second, 0x8));
    work[1] = secondTurn;
    ::nfs::Named<NormaliseFn>(&::nfs::math::NormaliseIntoGated)(work, work);

    turned[0] = Wide(second[2]) * work[1] - Wide(second[1]) * work[2];
    turned[1] = Wide(work[2]) * second[0] - Wide(second[2]) * work[0];
    turned[2] = Wide(second[1]) * work[0] - Wide(second[0]) * work[1];

    void* const takerThree = At<void*>(self, 0xc8);
    reinterpret_cast<TakeTripleFn*>(VtableOf(takerThree)[0xa4 / 4])(
        takerThree, turned, 0);

    // 0x006A2394..0x006A23D7.
    const long double upright = -(Wide(turned[2]) * At<float>(tune, 0x60));
    volatile float uprightSlot = upright;
    float uprightHeld = uprightSlot;
    if (!(upright < Constant(NFS_AT_INT(sharedUnitAndBaseInterface)))) {
        uprightHeld = Constant(NFS_AT_INT(sharedUnitAndBaseInterface));
    } else if (Constant(NFS_AT_INT(sharedVehicleAndMathNegativeOne)) > uprightHeld) {
        uprightHeld = Constant(NFS_AT_INT(sharedVehicleAndMathNegativeOne));
    }
    ::nfs::StoreWord(carried, 0x8, uprightHeld);

    // 0x006A23DD..0x006A23FF: the driver is handed the slot and the answer is
    // then read back out of it, word by word.
    void* const last = At<void*>(self, 0xc8);
    reinterpret_cast<TakeTripleFn*>(VtableOf(last)[0xa0 / 4])(last, carried, 0);
    ::nfs::StoreWord(answer, 0x0, WordAt(carried, 0x0));
    ::nfs::StoreWord(answer, 0x4, WordAt(carried, 0x4));
    ::nfs::StoreWord(answer, 0x8, WordAt(carried, 0x8));

    // 0x006A240A: the address of the word at 0x008A2FB4, not the word.
    void* const closing = At<void*>(self, 0xc8);
    reinterpret_cast<TakeOneFn*>(VtableOf(closing)[0x94 / 4])(
        closing, ::nfs::math::vectorConstants.zeroVector);
}

}  // namespace nfs::math

NFS_BIND_CODE(0x006a2030, nfs::math::TiltTwoAxesFromSines_6a2030);
NFS_DIAGNOSTIC_CODE(0x006a2030, nfs::math::TiltTwoAxesFromSines_6a2030);
