#include "core/original_data/shared/audio_frontend_mixed_scalars.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/mid_rdata_numeric_operands.h"
#include "game/array/element_lifetime.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"

#include "game/attrib/instances/attrib.h"
#include "core/original_data/shared/objects.h"

#include "game/attrib/instances/attrib.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
long double AverageWeightedSamples_673120(void* source, void* subject, void* context, unsigned char gate, void* extra);
void NFS_THISCALL HandleRelease(CollectionHandle* self);
void* DefaultValuePtr(unsigned);
}  // namespace nfs::attrib
namespace nfs::math {
long double NFS_THISCALL InterpolateKeyedTable(const void* self, float key);
}  // namespace nfs::math
namespace nfs::stl {
unsigned* NFS_THISCALL StoreTwo(unsigned* self, unsigned first, unsigned second);
}  // namespace nfs::stl
namespace nfs::sweep06 {
}  // namespace nfs::sweep06



// 0x00673810, 1341 bytes, cdecl, bare `ret`. Four stack words are read --
// entry+4, entry+8, entry+0xC and entry+0x10 -- and nothing beyond, so the
// arity is four; the one caller, 0x0043A9A0, agrees: `push ebp; push edi;
// push eax; push 0xa` at 0x0043AB7A..0x0043AB88 and `add esp,0x18` at
// 0x0043AB9E, which retires those four words together with the two of the
// 0x00452880 call that follows. The caller does not read eax, but the body
// answers `al` on both of its exits (0x00673BDB and 0x00673D3C zero it,
// 0x00673CD6 sets it), so the answer is a bool.
//
// The body opens with the MSVC exception frame -- `mov eax,fs:0`, `push -1`,
// `push 0x87AA04`, `push eax`, `mov fs:0,esp`. It is not reproduced: the
// module is built -fno-exceptions, and the frame's one job is to release the
// five handles below on a throw this build cannot produce. The `mov [esp+…],N`
// stores that follow every bind are that frame's trylevel at entry-4 and are
// inert on the path that returns.
//
// What it does: it turns five attribute collections of one owner into a table
// of ten (speed, response) pairs and resamples that table into the caller's
// float array at even steps.
//
//   * five handles are bound, each from an attribute of the owner and each
//     falling back to the default block when the attribute is missing:
//       0x07A7A3E5 "transmission" -> 0x004AB5D0, handle at entry-0xDC
//       0xBD38D1CA "tires"        -> 0x00407510, handle at entry-0x78
//       0xAFA210F0 "chassis"      -> 0x00407490, handle at entry-0x8C
//       0xF1F5FBC7 "engine"       -> 0x004AB2C0, handle at entry-0xC0
//       0xC92A0142 "induction"    -> 0x0066B970, handle at entry-0xA0
//     All five ask for the default at size 0xC, not 4 (0x00673845 and its
//     four twins), and all five are released in the reverse order --
//     induction, engine, chassis, tires, transmission -- at each of the three
//     exits (0x00673B80, 0x00673C7B, 0x00673CDD).
//   * 0x00673120 averages a weighted product over the engine, induction and
//     transmission handles (arguments pushed in reverse at
//     0x0067392B..0x00673946), and the answer times 1.3558 is the torque the
//     rest of the body scales by.
//   * a ten-entry array of eight-byte pairs is built at entry-0x5C by
//     0x00404DB0 over 0x004020F0, which is the identity: the loop constructs
//     nothing and exists only because MSVC emitted it.
//   * the loop walks the transmission's two arrays -- the one at the handle's
//     base and the one at base+0x40 -- from index 2 upward, one pair per
//     gear, and stops after count-2 of them.
//   * the peak of every pair's first component is left in the caller's
//     `peak`, and 0x00653790 reads the finished table back at
//     `peak * index / (count-1)`.
//
// Three fields are read as raw words and used as floats -- base+0x80 of the
// transmission's array object at 0x006739C1, and +0x38 of the owner's +0x08
// at 0x006739CE -- so they are copied here the same way, through the word and
// not through the coprocessor. The zero the body writes into `*peak` at
// 0x00673A28 is `mov DWORD PTR [eax],0`, an integer store into a field the
// loop reads as a float, and it goes through StoreWord for the same reason.
//
// Every `fst`/`fstp` of the original into a frame slot that is read back is a
// rounding, and there are nine of them; each is a `volatile float` slot here,
// because a float-typed name does not round a value GCC holds in the register
// stack. Two of them round on one side only:
//   0x00673954  parks the torque narrow and keeps it wide for the `fcomp` two
//               instructions later, so the gate is decided on the wide value
//               and every later multiply uses the narrow one.
//   0x00673A05  the same for the tyre rate: wide into the 1e-6 gate at
//               0x00673A09, narrow into the reciprocal and into the speed.
//
// The four flag tests are read per mask, as docs/RULES.md requires:
//   0x00673960  `test ah,0x41` + `jnp` -- the fall-through keeps "greater"
//               and "unordered" together, so the gate is `!(x <= 0)`. Same
//               shape at 0x00673A11, 0x00673AC8 and 0x00673B12.
//   0x00673B01  `test ah,0x41` + `jp` -- the mirror: the interpolating block
//               runs only on "less" and "equal", so it is `x <= 0` and a NaN
//               skips it.
//   0x00673B4A  `test ah,0x41` + `je` -- ZF is set only when both bits are
//               clear, that is only on "greater"; the peak keeps its old
//               value there and takes the new one on less, equal and
//               unordered alike.
//   0x00673C25  the same mask with `jne`, which is that gate inverted: the
//               resampling happens only when the peak is genuinely above
//               zero.
//
// Every one of the fourteen addresses this body calls is already ours, so all
// fourteen are CodeAt: 0x00454810, 0x006269B0, 0x004AB5D0, 0x00407510,
// 0x00407490, 0x004AB2C0, 0x0066B970, 0x00673120, 0x00404DB0, 0x004020F0,
// 0x00452940, 0x0045A430, 0x00653770, 0x00653790.

namespace nfs::attrib {
namespace {

// One wide operand is what makes an operation wide; a `long double` name over
// an expression of floats does not.
inline long double Wide(float value) { return value; }

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
inline const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(base) + offset);
}

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

// A field the original moves with `mov` rather than with `fld`/`fstp`. The
// bits are a float's, and a trip through the coprocessor would quiet a
// signalling one, so the copy stays a word.
inline float AsFloat(unsigned bits) {
    float value;
    __builtin_memcpy(&value, &bits, sizeof value);
    return value;
}

using BindFn = CollectionHandle* NFS_THISCALL(CollectionHandle* self,
                                              void* source, unsigned unknown_0c,
                                              void* unknown_00);
using ReleaseFn = void NFS_THISCALL(CollectionHandle* self);
using AverageFn = long double(void* source, void* subject, void* context,
                              unsigned char gate, void* extra);
using StrideCallbackFn = void NFS_THISCALL(void* element);
using StoreTwoFn = unsigned* NFS_THISCALL(unsigned* self, unsigned first,
                                          unsigned second);
using SampleTableFn = long double NFS_THISCALL(const void* self, float key);

// The lookup MSVC wrote out in front of each of the five binds: ask for the
// attribute, and where it is not there read the default of that size instead.
void* AttributeOrDefault(void* owner, unsigned key, unsigned size) {
    void* value = static_cast<const CollectionHandle*>(owner)->ValuePointer(key, 0);
    if (value == nullptr) {
        value = DefaultValuePtr(size);
    }
    return value;
}

// `lea eax,[ebx+ebp*1-0x40]` at 0x00673A6B and `lea eax,[ebx+ebp*1]` at
// 0x00673A97: ebx starts at 0x50 and rises by four with the index, which
// starts at two, so both land on base + 8 + index*4. Past the array's own
// count the element is the default of a single word.
const float* SampleOrDefault(void* array, unsigned index) {
    if (index < static_cast<const Array*>(array)->Count()) {
        return reinterpret_cast<const float*>(
            static_cast<unsigned char*>(array) + 0x08u + index * 4u);
    }
    return static_cast<const float*>(DefaultValuePtr(4u));
}

void ReleaseAll(CollectionHandle* transmission, CollectionHandle* tires,
                CollectionHandle* chassis, CollectionHandle* engine,
                CollectionHandle* induction) {
    ::nfs::Named<ReleaseFn>(&::nfs::attrib::HandleRelease)(induction);
    ::nfs::Named<ReleaseFn>(&::nfs::attrib::HandleRelease)(engine);
    ::nfs::Named<ReleaseFn>(&::nfs::attrib::HandleRelease)(chassis);
    ::nfs::Named<ReleaseFn>(&::nfs::attrib::HandleRelease)(tires);
    ::nfs::Named<ReleaseFn>(&::nfs::attrib::HandleRelease)(transmission);
}

}  // namespace

bool Physics_Info_ComputeAccelerationTable(void* owner, float* peak, float* output,
                                       int outputCount) {
    CollectionHandle transmission;
    CollectionHandle tires;
    CollectionHandle chassis;
    CollectionHandle engine;
    CollectionHandle induction;

    ::nfs::CodeAt<BindFn>(0x004ab5d0u)(
        &transmission, AttributeOrDefault(owner, 0x07a7a3e5u, 0xcu), 0u,
        nullptr);
    ::nfs::CodeAt<BindFn>(0x00407510u)(
        &tires, AttributeOrDefault(owner, 0xbd38d1cau, 0xcu), 0u, nullptr);
    ::nfs::CodeAt<BindFn>(0x00407490u)(
        &chassis, AttributeOrDefault(owner, 0xafa210f0u, 0xcu), 0u, nullptr);
    ::nfs::CodeAt<BindFn>(0x004ab2c0u)(
        &engine, AttributeOrDefault(owner, 0xf1f5fbc7u, 0xcu), 0u, nullptr);
    ::nfs::CodeAt<BindFn>(0x0066b970u)(
        &induction, AttributeOrDefault(owner, 0xc92a0142u, 0xcu), 0u, nullptr);

    // 0x0067392B pushes the five arguments in reverse: engine, induction,
    // transmission, 1, 0.
    const long double torqueWide =
        ::nfs::Named<AverageFn>(&::nfs::attrib::AverageWeightedSamples_673120)(&engine, &induction,
                                              &transmission, 1u, nullptr) *
        Constant(NFS_AT_INT(rdata_008A938C));

    // 0x00673954 is `fst`, not `fstp`: the slot is narrow and the value the
    // `fcomp` at 0x00673958 sees is still wide.
    volatile float torqueSlot = torqueWide;
    const float torque = torqueSlot;
    if (torqueWide <= Constant(NFS_AT_INT(sharedFloatZero))) {
        ReleaseAll(&transmission, &tires, &chassis, &engine, &induction);
        return false;
    }
    if (outputCount <= 1) {
        ReleaseAll(&transmission, &tires, &chassis, &engine, &induction);
        return false;
    }
    if (output == nullptr) {
        ReleaseAll(&transmission, &tires, &chassis, &engine, &induction);
        return false;
    }

    // Ten pairs at entry-0x5C, walked by 0x00404DB0 over an identity.
    float table[10][2];
    ::nfs::array::ForEachStridedElement(table, 0x08u, 0xa,
        ::nfs::array::LeaveElementUninitialized);

    void* const ratios = reinterpret_cast<void*>(transmission.base);
    const unsigned ratioCount = static_cast<const Array*>(ratios)->Count();
    if (ratioCount <= 2u) {
        ReleaseAll(&transmission, &tires, &chassis, &engine, &induction);
        return false;
    }
    const unsigned spanCount = ratioCount - 2u;
    if (spanCount == 0u) {
        ReleaseAll(&transmission, &tires, &chassis, &engine, &induction);
        return false;
    }

    const float finalDrive = AsFloat(At<unsigned>(ratios, 0x80u));
    void* const body = At<void*>(owner, 0x08u);
    const float bodyScale = AsFloat(At<unsigned>(body, 0x38u));

    const void* const tireBase = reinterpret_cast<const void*>(tires.base);
    const long double rateWide =
        (((Wide(At<float>(tireBase, 0x2cu)) * Constant(NFS_AT_INT(earlySharedFloat0p01))) *
              At<float>(tireBase, 0x44u) * Constant(NFS_AT_INT(sharedNumeric0p002)) +
          Wide(At<float>(tireBase, 0x34u)) * Constant(NFS_AT_INT(rdata_008A9388)))) *
        Constant(NFS_AT_INT(sharedGeneralHalf));

    // 0x00673A05, the second one-sided parking: narrow into the slot, wide
    // into the 1e-6 gate below.
    volatile float rateSlot = rateWide;
    const float rate = rateSlot;
    if (rateWide <= Constant(NFS_AT_INT(sharedAttributeAndVehicleEpsilon))) {
        ReleaseAll(&transmission, &tires, &chassis, &engine, &induction);
        return false;
    }

    // 0x00673A28: an integer store into a field the loop reads as a float.
    ::nfs::StoreWord(peak, 0u, 0u);

    volatile float carriedResponseSlot = Constant(NFS_AT_INT(sharedFloatZero));
    volatile float carriedSpeedSlot = Constant(NFS_AT_INT(sharedFloatZero));

    volatile float inverseSlot = Wide(Constant(NFS_AT_INT(sharedUnitAndBaseInterface))) / rate;
    const float inverseRate = inverseSlot;

    void* const boostRatios =
        static_cast<unsigned char*>(ratios) + 0x40u;
    const void* const engineBase = reinterpret_cast<const void*>(engine.base);
    const void* const chassisBase = reinterpret_cast<const void*>(chassis.base);

    unsigned pairs = 0u;
    unsigned index = 2u;
    bool exhausted = false;
    for (;;) {
        const float* const ratio = SampleOrDefault(ratios, index);
        volatile float geared = Wide(finalDrive) * *ratio;
        const float gearedRatio = geared;

        const float* const boost = SampleOrDefault(boostRatios, index);
        volatile float scaledSlot =
            Wide(inverseRate) *
            ((Wide(gearedRatio) * *boost) * torque);
        const float scaled = scaledSlot;

        // 0x00673AC0: the walk gives up where the geared ratio is not above
        // zero, and the failure is the same one the three gates above take.
        if (gearedRatio <= Constant(NFS_AT_INT(sharedFloatZero))) {
            exhausted = true;
            break;
        }

        const long double speed =
            ((Wide(At<float>(engineBase, 0x58u)) / gearedRatio) * rate) *
            Constant(NFS_AT_INT(rdata_008A9398));
        const long double response =
            (Wide(scaled) - (speed * At<float>(chassisBase, 0x70u)) * speed) /
            bodyScale;

        long double current;
        long double value;
        if (response <= Constant(NFS_AT_INT(sharedFloatZero))) {
            // 0x00673B0A: without a carried response above zero there is
            // nothing to cross, and the walk ends with the pairs it has.
            if (carriedResponseSlot <= Constant(NFS_AT_INT(sharedFloatZero))) {
                break;
            }
            const float carriedResponse = carriedResponseSlot;
            const float carriedSpeed = carriedSpeedSlot;
            const long double fraction =
                Wide(Constant(NFS_AT_INT(sharedUnitAndBaseInterface))) -
                Wide(carriedResponse) / (Wide(carriedResponse) - response);
            value = (speed - carriedSpeed) * fraction + carriedSpeed;
            current = Constant(NFS_AT_INT(sharedFloatZero));
        } else {
            current = response;
            value = speed;
        }

        // 0x00673B46: `fcom st(2)` against the value, and ZF answers only on
        // "greater", so equal and unordered both take the new one.
        const long double held = Wide(*peak);
        *peak = static_cast<float>((held > value) ? held : value);

        table[pairs][0] = static_cast<float>(value);
        table[pairs][1] = static_cast<float>(current);
        carriedResponseSlot = current;
        carriedSpeedSlot = value;

        ++pairs;
        ++index;
        if (pairs >= spanCount) {
            break;
        }
    }

    if (exhausted || pairs < 1u) {
        ReleaseAll(&transmission, &tires, &chassis, &engine, &induction);
        return false;
    }

    unsigned header[2];
    ::nfs::Named<StoreTwoFn>(&::nfs::stl::StoreTwo)(
        header, reinterpret_cast<unsigned>(&table[0][0]), pairs);

    if (!(*peak > Constant(NFS_AT_INT(sharedFloatZero)))) {
        ReleaseAll(&transmission, &tires, &chassis, &engine, &induction);
        return false;
    }

    // `fild` of the integer count-1, then `fdivr` by the peak read straight
    // out of the caller's word, and the quotient parked narrow at 0x00673C4A.
    volatile float stepSlot =
        Wide(*peak) / static_cast<long double>(outputCount - 1);
    const float step = stepSlot;

    for (int sample = 0; sample < outputCount; ++sample) {
        const float key = static_cast<float>(
            static_cast<long double>(sample) * step);
        output[sample] = static_cast<float>(
            ::nfs::Named<SampleTableFn>(&::nfs::math::InterpolateKeyedTable)(header, key));
    }

    ReleaseAll(&transmission, &tires, &chassis, &engine, &induction);
    return true;
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x00673810, nfs::attrib::Physics_Info_ComputeAccelerationTable);
NFS_DIAGNOSTIC_CODE(0x00673810, nfs::attrib::Physics_Info_ComputeAccelerationTable);
