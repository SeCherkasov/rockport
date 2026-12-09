#if defined(__x86_64__)
#include "game/audio/vehicle/hybrid_motor_controller.h"
namespace nfs::audio {
void HybridMotorController::UpdateSingleMix() { UpdateHybridSoundSingleMix(*this); }
void HybridMotorController::UpdateDualMix() { UpdateHybridSoundDualMix(*this); }
}
#else
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/field.h"
#include "core/original.h"
#include "game/audio/vehicle/hybrid_motor_controller.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
void* NFS_THISCALL GetValuePtr(void* owner, unsigned key, int index);
}  // namespace nfs::attrib
namespace nfs::math {
long double NFS_THISCALL InterpolateKeyedTable(const void* self, float key);
void NFS_THISCALL PublishClampedInterpolation(void* self);
}  // namespace nfs::math



// SFXCTL_HybridMotor, zEAXSound.obj.

// 0x004BD160 -- thiscall, `ret 0x4` at 0x004BD643, and the one stack argument
// is never read: nothing in the body touches [esp+0x6c], which is where it
// sits once `sub esp,0x58` and the four saved registers are accounted for.
//
// The head builds the six-word control block the interpolator at 0x004B0720
// (nfs::math::PublishClampedInterpolation) takes as its object -- 0.0f and
// 1.0f as the pair it maps between, 0.0f and 35.0f as the span, the answer of
// slot 0x4C of what +0x28 points at as the value, and a cleared output word --
// and the fraction it leaves at +0x14 of that block is what everything below
// interpolates with.
//
// The two `fld QWORD PTR ds:0x008970E0` / `fcomp DWORD PTR ds:0x00896ABC`
// instructions above it are not reproduced: 35.0 against 1e-6 chooses between
// two `mov DWORD PTR [esp+0x58],0x420C0000`, the same word into the same slot,
// so the branch has no effect the caller could see.
//
// Then two fractions, +0xD0 and +0xD4, each `1 - (span - reach)/span` over a
// different span of the record at +0xD8 of what +0x18 points at, where reach
// is |+0x90 + 10.0f|. Both are the shape docs/RULES.md names after 0x004B0720:
// `fst` publishes the narrowed value and keeps the wide one, the test against
// nought at 0x004BD206 and 0x004BD25A reads the wide one, and the test against
// one at 0x004BD221 and 0x004BD271 reads the slot, so the two clamps do not
// see the same number and are written apart here.
//
// The byte at [esp+0x13] decides whether the three published floats and the
// three published counts are snapped to the previous frame or simply written.
// It starts set and is cleared in two places: with +0x1EC of +0x34 of +0x14
// clear, by +0x38 of +0x2C being nought and +0x84 of +0x30 being one; and
// otherwise by +0x38 of +0x2C being 2, or being 7 while +0x68 of +0x18 is set.
//
// The middle interpolates five values with the fraction -- three from the
// record, one from the attribute 0xE3836473 laid over a difference that is
// written as `[edi+0x6c] - [edi+0x6c]` and is therefore nought unless that
// field is not a number, and one integer pair through the CRT's `_ftol` -- and
// the tail turns +0xC0, +0xC4 and +0xC8 into counts by way of +0xD0 of +0x28
// scaled by 3.0518509e-05, three fields of the record read as unsigned (the
// `fild` plus 4294967296.0f pair), and three more `_ftol`.
//
// The snapping guards are all of one shape: a value is replaced by itself plus
// 0.2f when it compares greater than that sum and by itself minus 0.2f when it
// compares less than that difference, which only ever fires on infinities and
// not-a-numbers. The integer ones are the same with 0x1770 and 0x1B58, and are
// written through unsigned arithmetic here because the sum they guard against
// is exactly the one that overflows.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

inline void* Offset(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

// `fabs` -- one instruction, where GCC would otherwise reach for the library.
inline long double Magnitude(long double value) {
    long double answer;
    __asm__("fabs" : "=t"(answer) : "0"(value));
    return answer;
}


// Slot 0x4C of the table at +0x28, answering a float: the `fstp DWORD PTR
// [esp+0x5c]` right behind the call at 0x004BD1B3 is the narrowing, so the
// answer is narrow by the original's own hand.
using ReadingFn = float NFS_THISCALL(void* source);
// 0x004B0720 -- thiscall, no stack arguments, bare `ret`.
using InterpolateFn = void NFS_THISCALL(void* block);
// 0x00454810 -- thiscall, two stack arguments, `ret 0x8`.
using GetValueFn = void* NFS_THISCALL(void* collection, unsigned key,
                                      int index);
// 0x006269B0 -- cdecl, one stack argument, bare `ret`.
using DefaultValueFn = void*(int kind);
// 0x004E42A0 -- cdecl, three stack arguments, bare `ret`; the third is read as
// a byte at 0x004E42AE.
using ConvertFn = int(int kind, int value, int flag);

constexpr auto kZero = NFS_DATA_LOCATION(sharedFloatZero);   // 0.0f
constexpr auto kOne = NFS_DATA_LOCATION(sharedUnitAndBaseInterface);    // 1.0f
constexpr auto kTen = NFS_DATA_LOCATION(earlySharedFloatTen);    // 10.0f
constexpr auto kSnap = NFS_DATA_LOCATION(sharedFloat0p2);   // 0.2f
constexpr auto kScale = NFS_DATA_LOCATION(rdata_008970D8);  // 3.9999999e-05f
constexpr auto kFull = NFS_DATA_LOCATION(rdata_008969BC);   // 32767.0f
constexpr auto kUnit = NFS_DATA_LOCATION(sharedSigned16NormalizationScale);   // 3.0518509e-05f
constexpr auto kWrap = NFS_DATA_LOCATION(sharedUnsigned32WrapFloat);   // 4294967296.0f

// `fild` of a word the original knows to be unsigned: the sign test and the
// 4294967296.0f it adds are how MSVC 7.1 spelled that conversion.
inline long double Unsigned(int raw) {
    long double value = static_cast<long double>(raw);
    if (raw < 0) {
        value = value + static_cast<long double>(Global<float>(NFS_LOCATION_ADDRESS(kWrap)));
    }
    return value;
}

// The guard the original writes three times over floats: only a value that is
// not ordered against its own neighbourhood is replaced.
inline float Settle(float value) {
    if (value > static_cast<float>(static_cast<long double>(value) +
                                   static_cast<long double>(
                                       Global<float>(NFS_LOCATION_ADDRESS(kSnap))))) {
        return static_cast<float>(static_cast<long double>(value) +
                                  static_cast<long double>(
                                      Global<float>(NFS_LOCATION_ADDRESS(kSnap))));
    }
    if (value < static_cast<float>(static_cast<long double>(value) -
                                   static_cast<long double>(
                                       Global<float>(NFS_LOCATION_ADDRESS(kSnap))))) {
        return static_cast<float>(static_cast<long double>(value) -
                                  static_cast<long double>(
                                      Global<float>(NFS_LOCATION_ADDRESS(kSnap))));
    }
    return value;
}

// The same over a count, where the sum is the thing that overflows.
inline int SettleCount(int value, unsigned reach) {
    const int high = static_cast<int>(static_cast<unsigned>(value) + reach);
    if (value > high) {
        return high;
    }
    const int low = static_cast<int>(static_cast<unsigned>(value) - reach);
    if (value < low) {
        return low;
    }
    return value;
}

// And the ordinary clamp the tail writes three times, around a centre.
inline int Around(int value, int centre, unsigned reach) {
    const int high = static_cast<int>(static_cast<unsigned>(centre) + reach);
    if (value > high) {
        return high;
    }
    const int low = static_cast<int>(static_cast<unsigned>(centre) - reach);
    if (value < low) {
        return low;
    }
    return value;
}

}  // namespace

void HybridMotorController::UpdateSingleMix() {
    void* const self = this;
    alignas(4) unsigned char control[0x1c];
    ::nfs::StoreWord(control, 0x00, 0u);
    ::nfs::StoreWord(control, 0x04, 0x3f800000u);
    ::nfs::StoreWord(control, 0x08, 0u);
    ::nfs::StoreWord(control, 0x0c, 0x420c0000u);
    ::nfs::StoreWord(control, 0x14, 0u);

    void* const limits = this->engine;
    void** const table = *reinterpret_cast<void***>(limits);
    At<float>(control, 0x10) =
        reinterpret_cast<ReadingFn*>(table[0x4c / 4])(limits);
    ::nfs::Named<InterpolateFn>(&::nfs::math::PublishClampedInterpolation)(control);

    void* const owner = base.car;

    volatile float reachSlot = static_cast<float>(
        Magnitude(static_cast<long double>(this->samples.mean) +
                  static_cast<long double>(Global<float>(NFS_LOCATION_ADDRESS(kTen)))));
    const float reach = reachSlot;

    const float span = At<float>(At<void*>(owner, 0xd8), 0x78);
    const long double firstWide =
        static_cast<long double>(Global<float>(NFS_LOCATION_ADDRESS(kOne))) -
        (static_cast<long double>(span) - static_cast<long double>(reach)) /
            static_cast<long double>(span);
    this->field_d0 = static_cast<float>(firstWide);
    volatile float firstSlot = static_cast<float>(firstWide);
    float first = firstSlot;
    if (!(firstWide > static_cast<long double>(Global<float>(NFS_LOCATION_ADDRESS(kZero))))) {
        first = Global<float>(NFS_LOCATION_ADDRESS(kZero));
    } else if (Global<float>(NFS_LOCATION_ADDRESS(kOne)) < first) {
        first = Global<float>(NFS_LOCATION_ADDRESS(kOne));
    }
    this->field_d0 = first;

    const float otherSpan = At<float>(At<void*>(owner, 0xd8), 0x64);
    const long double secondWide =
        static_cast<long double>(Global<float>(NFS_LOCATION_ADDRESS(kOne))) -
        (static_cast<long double>(otherSpan) -
         static_cast<long double>(reach)) /
            static_cast<long double>(otherSpan);
    this->field_d4 = static_cast<float>(secondWide);
    volatile float secondSlot = static_cast<float>(secondWide);
    float second = secondSlot;
    if (!(secondWide > static_cast<long double>(Global<float>(NFS_LOCATION_ADDRESS(kZero))))) {
        second = Global<float>(NFS_LOCATION_ADDRESS(kZero));
    } else if (Global<float>(NFS_LOCATION_ADDRESS(kOne)) < second) {
        second = Global<float>(NFS_LOCATION_ADDRESS(kOne));
    }
    this->field_d4 = second;

    bool snapping = true;
    // The `cmp eax,3` at 0x004BD2A0 and the `test eax,eax` behind it lead to
    // the same place, so the question the pair asks is only whether +0x38 is
    // nought.
    bool late = At<int>(At<void*>(base.owner, 0x34), 0x1ec) != 0;
    if (!late) {
        if (At<int>(this->shape, 0x38) != 0) {
            late = true;
        } else if (At<int>(this->mode, 0x84) == 1) {
            snapping = false;
        }
    }
    if (late) {
        const int mode = At<int>(this->shape, 0x38);
        if (mode == 2) {
            snapping = false;
        } else if (mode == 7 && At<unsigned char>(owner, 0x68) != 0) {
            snapping = false;
        }
    }

    void* const shape = At<void*>(owner, 0xd8);
    const int ceiling = At<int>(this->engine, 0x134);

    volatile float leadingSlot = static_cast<float>(
        (static_cast<long double>(At<float>(shape, 0x70)) -
         static_cast<long double>(At<float>(shape, 0x68))) *
            static_cast<long double>(first) +
        static_cast<long double>(At<float>(shape, 0x68)));
    volatile float middleSlot = static_cast<float>(
        (static_cast<long double>(At<float>(shape, 0x90)) -
         static_cast<long double>(At<float>(shape, 0x7c))) *
            static_cast<long double>(first) +
        static_cast<long double>(At<float>(shape, 0x7c)));
    volatile float trailingSlot = static_cast<float>(
        (static_cast<long double>(At<float>(shape, 0x88)) -
         static_cast<long double>(At<float>(shape, 0x8c))) *
            static_cast<long double>(second) +
        static_cast<long double>(At<float>(shape, 0x8c)));

    void* found = ::nfs::Named<GetValueFn>(&::nfs::attrib::GetValuePtr)(Offset(owner, 0xd0),
                                                         0x38afe02eu, 0);
    if (found == nullptr) {
        found = ::nfs::CodeAt<DefaultValueFn>(0x006269b0u)(4);
    }
    volatile float restSlot = static_cast<float>(
        (static_cast<long double>(At<float>(shape, 0x6c)) -
         static_cast<long double>(At<float>(shape, 0x6c))) *
            static_cast<long double>(this->field_d4) +
        static_cast<long double>(*static_cast<const float*>(found)));

    found = ::nfs::Named<GetValueFn>(&::nfs::attrib::GetValuePtr)(Offset(owner, 0xd0),
                                                   0xe3836473u, 0);
    if (found == nullptr) {
        found = ::nfs::CodeAt<DefaultValueFn>(0x006269b0u)(4);
    }
    const int asked = *static_cast<const int*>(found);
    const int limit = At<int>(this->engine, 0x134);
    const int floor = asked < limit ? asked : limit;

    const long double fraction =
        static_cast<long double>(At<float>(control, 0x14));

    volatile float alongSlot = static_cast<float>(
        (static_cast<long double>(leadingSlot) -
         static_cast<long double>(trailingSlot)) *
            fraction +
        static_cast<long double>(trailingSlot));
    volatile float acrossSlot = static_cast<float>(
        fraction * static_cast<long double>(Global<float>(NFS_LOCATION_ADDRESS(kZero))));
    volatile float aboutSlot = static_cast<float>(
        (static_cast<long double>(middleSlot) -
         static_cast<long double>(restSlot)) *
            fraction +
        static_cast<long double>(restSlot));

    int count = ::nfs::math::IntegerConversion::ToInt32(
        (static_cast<long double>(ceiling) - static_cast<long double>(floor)) *
            fraction +
        static_cast<long double>(floor));

    if (snapping) {
        this->field_c0 = Settle(alongSlot);
        this->field_c4 = Settle(aboutSlot);
        this->field_c8 = Settle(acrossSlot);
        count = SettleCount(count, 0x1770u);
        this->field_cc = count;
    } else {
        ::nfs::StoreWord(self, 0xc0, alongSlot);
        ::nfs::StoreWord(self, 0xc4, aboutSlot);
        ::nfs::StoreWord(self, 0xc8, acrossSlot);
        ::nfs::StoreWord(self, 0xcc, count);
    }

    const int answered = ::nfs::CodeAt<ConvertFn>(0x004e42a0u)(
        7,
        ::nfs::math::IntegerConversion::ToInt32(static_cast<long double>(this->field_cc) *
                               static_cast<long double>(Global<float>(NFS_LOCATION_ADDRESS(kScale))) *
                               static_cast<long double>(Global<float>(NFS_LOCATION_ADDRESS(kFull)))),
        1);
    this->field_7c = static_cast<float>(
        static_cast<int>(0x61a8u - static_cast<unsigned>(answered)));

    void* const body = At<void*>(base.car, 0xd8);
    const long double unit =
        static_cast<long double>(At<int>(this->engine, 0xd0)) *
        static_cast<long double>(Global<float>(NFS_LOCATION_ADDRESS(kUnit)));

    int leading = ::nfs::math::IntegerConversion::ToInt32(
        Unsigned(At<int>(body, 0x84)) * unit *
        static_cast<long double>(this->field_c0));
    int middle = ::nfs::math::IntegerConversion::ToInt32(
        Unsigned(At<int>(body, 0x74)) *
        static_cast<long double>(this->field_c4) * unit);
    int trailing = ::nfs::math::IntegerConversion::ToInt32(
        Unsigned(At<int>(body, 0x5c)) *
        static_cast<long double>(this->field_c8) * unit);

    if (snapping) {
        leading = Around(leading, this->field_38, 0x1b58u);
        this->field_38 = leading;
        this->field_3c = Around(middle, this->field_3c, 0x1b58u);
        trailing = Around(trailing, this->field_40, 0x1b58u);
    } else {
        this->field_38 = leading;
        this->field_3c = middle;
    }
    this->field_40 = trailing;

    void* const again = At<void*>(base.car, 0xd8);
    this->field_74 =
        ::nfs::math::IntegerConversion::ToInt32(Unsigned(At<int>(again, 0x84)) * unit);
}

}  // namespace nfs::audio

// 0x004BD650 -- thiscall, `ret 0x4` at 0x004BDC19, and the one stack argument
// is never read. It is the near twin of src/game/audio/legacy/sfxctlhybridmotor.cpp:
// the same control block for 0x004B0720, the same two clamped fractions into
// +0xD0 and +0xD4, the same trio of counts at the tail. What differs is worth
// stating, because the two bodies look the same for two hundred bytes:
//
//  - the flag at [esp+0x13] is answered first by +0xB4 of +0x5C of +0x18, and
//    its late half is a jump table (the byte table at 0x004BDC24 over the
//    seven values 1..7 selects between 0x004BD7D1 and 0x004BD7CC), which comes
//    to the same thing as clearing the flag only for 2;
//  - there are four interpolations of the record rather than three, and three
//    calls into 0x00653790 (nfs::math::InterpolateKeyedTable) over the object
//    embedded at +0x44 with the key at +0xB8 read afresh each time;
//  - the snapping guards are real rate limits here. 0x004BD954 copies the
//    value already published at +0xC0 into a slot and compares the new one
//    against that neighbourhood, where 0x004BD160 compared the new value
//    against itself. The count at +0xCC is limited the same way, by 0x1770
//    around what is already there;
//  - +0x7C is published twice, once from the answer of 0x004E42A0 and then
//    over the top from +0xCC held against +0x134 of +0x28;
//  - the first of the three counts is not a field of the record but an
//    interpolation between +0x44 and +0x84 of it, truncated, turned back into
//    a float and only then scaled.
//
// The `fld QWORD PTR ds:0x008970E0` / `fcomp DWORD PTR ds:0x00896ABC` pair at
// the head is not reproduced for the same reason as in the twin: both arms of
// the branch write 0x420C0000 into the same slot.

namespace nfs::audio {
namespace {// 0x00653790 -- thiscall, one stack argument, `ret 0x4`; answers at full
// width, and all three call sites take that answer straight into arithmetic.
using TableFn = long double NFS_THISCALL(const void* curve, float key);
constexpr auto kCeiling = NFS_DATA_LOCATION(rdata_008970E8);  // 25000.0f

// The rate limit: the neighbourhood is built from what is already published
// and stays wide, and only the comparison operand is the narrowed new value.
inline long double Approach(float published, float wanted) {
    const long double high = static_cast<long double>(published) +
                             static_cast<long double>(Global<float>(NFS_LOCATION_ADDRESS(kSnap)));
    if (wanted > high) {
        return high;
    }
    const long double low = static_cast<long double>(published) -
                            static_cast<long double>(Global<float>(NFS_LOCATION_ADDRESS(kSnap)));
    if (wanted < low) {
        return low;
    }
    return static_cast<long double>(wanted);
}

}  // namespace

void HybridMotorController::UpdateDualMix() {
    void* const self = this;
    alignas(4) unsigned char control[0x1c];
    ::nfs::StoreWord(control, 0x00, 0u);
    ::nfs::StoreWord(control, 0x04, 0x3f800000u);
    ::nfs::StoreWord(control, 0x08, 0u);
    ::nfs::StoreWord(control, 0x0c, 0x420c0000u);
    ::nfs::StoreWord(control, 0x14, 0u);

    void* const source = this->engine;
    void** const table = *reinterpret_cast<void***>(source);
    At<float>(control, 0x10) =
        reinterpret_cast<ReadingFn*>(table[0x4c / 4])(source);
    ::nfs::Named<InterpolateFn>(&::nfs::math::PublishClampedInterpolation)(control);

    void* const owner = base.car;

    volatile float reachSlot = static_cast<float>(
        Magnitude(static_cast<long double>(this->samples.mean) +
                  static_cast<long double>(Global<float>(NFS_LOCATION_ADDRESS(kTen)))));
    const float reach = reachSlot;

    const float span = At<float>(At<void*>(owner, 0xd8), 0x78);
    const long double firstWide =
        static_cast<long double>(Global<float>(NFS_LOCATION_ADDRESS(kOne))) -
        (static_cast<long double>(span) - static_cast<long double>(reach)) /
            static_cast<long double>(span);
    this->field_d0 = static_cast<float>(firstWide);
    volatile float firstSlot = static_cast<float>(firstWide);
    float first = firstSlot;
    if (!(firstWide > static_cast<long double>(Global<float>(NFS_LOCATION_ADDRESS(kZero))))) {
        first = Global<float>(NFS_LOCATION_ADDRESS(kZero));
    } else if (Global<float>(NFS_LOCATION_ADDRESS(kOne)) < first) {
        first = Global<float>(NFS_LOCATION_ADDRESS(kOne));
    }
    this->field_d0 = first;

    const float otherSpan = At<float>(At<void*>(owner, 0xd8), 0x64);
    const long double secondWide =
        static_cast<long double>(Global<float>(NFS_LOCATION_ADDRESS(kOne))) -
        (static_cast<long double>(otherSpan) -
         static_cast<long double>(reach)) /
            static_cast<long double>(otherSpan);
    this->field_d4 = static_cast<float>(secondWide);
    volatile float secondSlot = static_cast<float>(secondWide);
    float second = secondSlot;
    if (!(secondWide > static_cast<long double>(Global<float>(NFS_LOCATION_ADDRESS(kZero))))) {
        second = Global<float>(NFS_LOCATION_ADDRESS(kZero));
    } else if (Global<float>(NFS_LOCATION_ADDRESS(kOne)) < second) {
        second = Global<float>(NFS_LOCATION_ADDRESS(kOne));
    }
    this->field_d4 = second;

    bool snapping = true;
    if (At<unsigned char>(At<void*>(owner, 0x5c), 0xb4) == 0) {
        // The `cmp eax,3` at 0x004BD7A5 and the `test eax,eax` behind it lead
        // to the same place, so the pair only asks whether +0x38 is nought.
        bool late =
            At<int>(At<void*>(base.owner, 0x34), 0x1ec) != 0;
        if (!late && At<int>(this->shape, 0x38) != 0) {
            late = true;
        }
        if (late) {
            // The byte table selects the clearing arm for 2 alone; 1 and 3..7
            // and everything outside the range keep the flag.
            if (At<int>(this->shape, 0x38) == 2) {
                snapping = false;
            }
        } else if (At<int>(this->mode, 0x84) == 1) {
            snapping = false;
        }
    }

    void* const shape = At<void*>(owner, 0xd8);
    void* const curve = Offset(self, 0x44);

    volatile float leadingSlot = static_cast<float>(
        (static_cast<long double>(At<float>(shape, 0x70)) -
         static_cast<long double>(At<float>(shape, 0x68))) *
            static_cast<long double>(first) +
        static_cast<long double>(At<float>(shape, 0x68)));
    volatile float middleSlot = static_cast<float>(
        (static_cast<long double>(At<float>(shape, 0x90)) -
         static_cast<long double>(At<float>(shape, 0x7c))) *
            static_cast<long double>(first) +
        static_cast<long double>(At<float>(shape, 0x7c)));
    volatile float trailingSlot = static_cast<float>(
        (static_cast<long double>(At<float>(shape, 0x88)) -
         static_cast<long double>(At<float>(shape, 0x8c))) *
            static_cast<long double>(second) +
        static_cast<long double>(At<float>(shape, 0x8c)));
    volatile float restSlot = static_cast<float>(
        (static_cast<long double>(At<float>(shape, 0x80)) -
         static_cast<long double>(At<float>(shape, 0x48))) *
            static_cast<long double>(second) +
        static_cast<long double>(At<float>(shape, 0x48)));

    volatile float openingSlot = static_cast<float>(
        static_cast<long double>(Global<float>(NFS_LOCATION_ADDRESS(kOne))) -
        ::nfs::Named<TableFn>(&::nfs::math::InterpolateKeyedTable)(curve, this->field_b8));
    volatile float carriedSlot = static_cast<float>(
        ::nfs::Named<TableFn>(&::nfs::math::InterpolateKeyedTable)(curve, this->field_b8) *
            static_cast<long double>(trailingSlot) +
        static_cast<long double>(openingSlot));
    volatile float scaledSlot = static_cast<float>(
        ::nfs::Named<TableFn>(&::nfs::math::InterpolateKeyedTable)(curve, this->field_b8) *
        static_cast<long double>(restSlot));

    void* const shaft = At<void*>(base.car, 0xd8);
    void* found = ::nfs::Named<GetValueFn>(&::nfs::attrib::GetValuePtr)(Offset(owner, 0xd0),
                                                         0x38afe02eu, 0);
    if (found == nullptr) {
        found = ::nfs::CodeAt<DefaultValueFn>(0x006269b0u)(4);
    }
    volatile float restingSlot = static_cast<float>(
        (static_cast<long double>(At<float>(shaft, 0x6c)) -
         static_cast<long double>(At<float>(shaft, 0x6c))) *
            static_cast<long double>(this->field_d4) +
        static_cast<long double>(*static_cast<const float*>(found)));

    found = ::nfs::Named<GetValueFn>(&::nfs::attrib::GetValuePtr)(Offset(owner, 0xd0),
                                                   0xe3836473u, 0);
    if (found == nullptr) {
        found = ::nfs::CodeAt<DefaultValueFn>(0x006269b0u)(4);
    }
    const int asked = *static_cast<const int*>(found);
    const int limit = At<int>(this->engine, 0x134);
    const int floor = asked < limit ? asked : limit;

    const long double fraction =
        static_cast<long double>(At<float>(control, 0x14));

    volatile float alongSlot = static_cast<float>(
        (static_cast<long double>(leadingSlot) -
         static_cast<long double>(carriedSlot)) *
            fraction +
        static_cast<long double>(carriedSlot));
    volatile float acrossSlot = static_cast<float>(
        -static_cast<long double>(scaledSlot) * fraction +
        static_cast<long double>(scaledSlot));
    volatile float aboutSlot = static_cast<float>(
        (static_cast<long double>(middleSlot) -
         static_cast<long double>(restingSlot)) *
            fraction +
        static_cast<long double>(restingSlot));

    int count = ::nfs::math::IntegerConversion::ToInt32(
        (static_cast<long double>(Global<float>(NFS_LOCATION_ADDRESS(kCeiling))) -
         static_cast<long double>(floor)) *
            fraction +
        static_cast<long double>(floor));

    this->field_80 = 0;

    if (snapping) {
        this->field_c0 =
            static_cast<float>(Approach(this->field_c0, alongSlot));
        this->field_c4 =
            static_cast<float>(Approach(this->field_c4, aboutSlot));
        this->field_c8 =
            static_cast<float>(Approach(this->field_c8, acrossSlot));
        this->field_cc = Around(count, this->field_cc, 0x1770u);
    } else {
        ::nfs::StoreWord(self, 0xc0, alongSlot);
        ::nfs::StoreWord(self, 0xc4, aboutSlot);
        ::nfs::StoreWord(self, 0xc8, acrossSlot);
        ::nfs::StoreWord(self, 0xcc, count);
    }

    const int answered =
        ::nfs::CodeAt<ConvertFn>(0x004e42a0u)(7, this->field_cc, 1);
    const int published = this->field_cc;
    this->field_7c = static_cast<float>(answered);

    void* const bounds = this->engine;
    const int hold = At<int>(bounds, 0x134);
    this->field_7c =
        static_cast<float>(published < hold ? published : hold);

    const long double unit = static_cast<long double>(At<int>(bounds, 0xd0)) *
                             static_cast<long double>(Global<float>(NFS_LOCATION_ADDRESS(kUnit)));

    void* const body = At<void*>(base.car, 0xd8);
    const long double opening = Unsigned(At<int>(body, 0x44));
    const int stepped = ::nfs::math::IntegerConversion::ToInt32(
        (Unsigned(At<int>(body, 0x84)) - opening) * fraction + opening);

    int leading = ::nfs::math::IntegerConversion::ToInt32(static_cast<long double>(stepped) *
                                         unit *
                                         static_cast<long double>(
                                             this->field_c0));
    int middle = ::nfs::math::IntegerConversion::ToInt32(
        Unsigned(At<int>(body, 0x74)) *
        static_cast<long double>(this->field_c4) * unit);
    int trailing = ::nfs::math::IntegerConversion::ToInt32(
        Unsigned(At<int>(body, 0x5c)) *
        static_cast<long double>(this->field_c8) * unit);

    if (snapping) {
        leading = Around(leading, this->field_38, 0x1b58u);
        this->field_38 = leading;
        this->field_3c = Around(middle, this->field_3c, 0x1b58u);
        trailing = Around(trailing, this->field_40, 0x1b58u);
    } else {
        this->field_38 = leading;
        this->field_3c = middle;
    }
    this->field_40 = trailing;

    void* const again = At<void*>(base.car, 0xd8);
    this->field_74 =
        ::nfs::math::IntegerConversion::ToInt32(Unsigned(At<int>(again, 0x84)) * unit);
}

}  // namespace nfs::audio


#endif
