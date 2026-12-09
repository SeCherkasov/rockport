#include "core/original_data/shared/text_tokens.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/frontend/widgets/festring.h"
#include "game/frontend/widgets/feobject.h"
#include "game/frontend/packages/fepackage.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/legacy/pursuitboard.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
bool Matches_514da0(const void* object, const void* expected);
void SelectEntryByKey(void* self, const void* key, char alsoClear);
void ElementExtent_515520(void* element, float* across, float* down);
void SetPair38_5155e0(void* self, unsigned first, unsigned second);
void* NFS_THISCALL Dispatch_4ae8f0(void* self, int code);
void* NFS_THISCALL FormatElapsedTime_6547a0(void* self, void* sink, unsigned flags);
}  // namespace nfs::frontend



// 0x0057AEE0 -- slot 29 of vtable_008A23F8: one refresh of a screen that keeps
// five bars, two elapsed-time captions and three counters.
//
// thiscall with one stack word and `ret 0x4`. The word is never read; it is in
// the signature because the operand of `ret` says it is there.
//
// The frame is `sub esp,0x24` and it holds exactly six things: the integer at
// E-0x24 that both elapsed-time captions are made from, four float slots at
// E-0x20..E-0x14 that the corner and extent calls write into, and the 16-byte
// caption buffer at E-0x10. The integer is zeroed at the top and the buffer is
// not zeroed at all.
//
// Every widget of the screen is driven through the same two calls: 0x00514DA0
// asks whether the element is wearing a state, 0x00514D10 puts one on. Three
// shapes of that question appear, and they are not the same shape --
// `if (!wearing(k)) put(k)`, `if (wearing(k)) put(other)`, and
// `if (wearing(a) || wearing(b)) put(c)` -- so they are written out where they
// stand rather than folded into one helper.
//
// The five bars are one shape repeated with five sets of numbers: read the
// element's corner, work out how long the bar should be, hand the length and
// the element's own height to 0x005155E0, read the corner AGAIN and put the
// element back at its original across with its NEW down. That last part is
// worth naming: MSVC gave the second read its own pair of slots, and the
// across that goes to 0x00524CC0 / 0x00524E20 is the one from the FIRST read
// (E-0x20 or E-0x18 depending on the block), never the one just read. Two of
// the bars measure from the origin (0x00514FD0 with 0x00524CC0) and two from
// the far corner (0x00515140 with 0x00524E20); the fifth, at +0xB4, is an
// origin bar like the first pair.
//
// The whole body hangs off two numbers of `this`: the byte at +0x38, which
// sends it to a short path that only puts every widget away, and the float at
// +0x40, which is read eleven times over and compared against -1, -0.5, -0.1,
// 0, 0.1 and 0.5. Those comparisons are not all spelled the same way and the
// difference is in what they do with a value that cannot be compared at all:
// `test ah,0x41` with `jp` leaves on `<=`, the same mask with `jne` leaves on
// a strict `>`, and `test ah,0x5` with `jp` leaves on a strict `<`. Each is
// written here the way its own pair spells it.
//
// One asymmetry is real and not a misreading: both halves of the +0x40 > -1
// question ask 0x00514DA0 about the element at +0x80, but the half that falls
// through puts the new state on the element at +0x74 and the half that jumps
// puts it on +0x80 itself.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

inline long double Wide(float value) { return value; }

float Constant(unsigned address) { return Global<const float>(address); }

// The original hands 0x005155E0 the four bytes of a float as they stand; the
// callee stores them as a word.
inline unsigned Bits(float value) {
    unsigned word;
    __builtin_memcpy(&word, &value, sizeof word);
    return word;
}

const void* Key(unsigned value) { return reinterpret_cast<const void*>(value); }

constexpr auto kZero = NFS_DATA_LOCATION(sharedFloatZero);          // 0.0f
constexpr auto kOne = NFS_DATA_LOCATION(sharedUnitAndBaseInterface);           // 1.0f
constexpr auto kHalf = NFS_DATA_LOCATION(sharedGeneralHalf);          // 0.5f
constexpr auto kMinusOne = NFS_DATA_LOCATION(earlySharedFloatNegativeOne);      // -1.0f
constexpr auto kTen = NFS_DATA_LOCATION(earlySharedFloatTen);           // 10.0f
constexpr auto kNineTenths = NFS_DATA_LOCATION(sharedFloat0p9);    // 0.9f
constexpr auto kTenth = NFS_DATA_LOCATION(rdata_0089F24C);         // 0.1f
constexpr auto kMinusTenth = NFS_DATA_LOCATION(sharedFloatNegative0p1);    // -0.1f
constexpr auto kMinusHalf = NFS_DATA_LOCATION(sharedFloatNegativeHalf);     // -0.5f
constexpr auto kMinusTwo = NFS_DATA_LOCATION(earlySharedFloatNegativeTwo);      // -2.0f
constexpr auto kThousands = NFS_DATA_LOCATION(sharedFloat4000);     // 4000.0f

// "%s" and "%$d": the two formats every caption of this screen is made with.
constexpr auto kText = NFS_DATA_LOCATION(singleStringFormat);
constexpr auto kNumber = NFS_DATA_LOCATION(rdata_0089C2BC, 0x14);

// 0x00514DA0, ours -- frontend/recordat.cpp. cdecl, plain `ret`.
using MatchesFn = bool(const void* element, const void* expected);
// 0x00514D10, ours -- the same file's neighbour. cdecl, plain `ret`.
// 0x00515D70, ours -- widgets/fe_string_publication.cpp. cdecl, variadic, plain `ret`.
using FormatFn = int(void* record, const char* format, ...);
// 0x006547A0, ours -- frontend/band634370.cpp. thiscall, `ret 0x8`; the object
// is the four bytes of the tick count itself.
using ElapsedFn = void* NFS_THISCALL(void* ticks, void* sink, unsigned flags);
// 0x00514FD0 and 0x00515140, ours -- frontend/elementorigin.cpp and
// frontend/elementfarcorner.cpp. cdecl, plain `ret`.
using CornerFn = void(void* element, float* across, float* down);
// 0x00515520, ours -- frontend/elementextent.cpp. cdecl, plain `ret`.
using ExtentFn = void(void* element, float* across, float* down);
// 0x005155E0, ours -- frontend/advance.cpp. cdecl, plain `ret`; both values go
// across as words.
using SetPairFn = void(void* element, unsigned first, unsigned second);
// 0x00524CC0 and 0x00524E20, ours -- frontend/elementplace.cpp and
// frontend/postrecordat.cpp. cdecl, plain `ret`.
using PlaceFn = void(void* element, float across, float down);
// 0x004AE8F0, ours -- frontend/recordat.cpp. thiscall, `ret 0x4`.
using DispatchFn = void* NFS_THISCALL(void* self, int code);

constexpr unsigned kOriginCorner = 0x00514fd0u;
constexpr unsigned kFarCorner = 0x00515140u;
constexpr unsigned kPlaceOrigin = 0x00524cc0u;
constexpr unsigned kPostRecord = 0x00524e20u;


bool Matches(void* element, unsigned key) {
    return ::nfs::Named<MatchesFn>(&::nfs::frontend::Matches_514da0)(element, Key(key));
}

void Select(void* element, unsigned key) {
    ::nfs::frontend::FEObject::SelectScriptByHash(
        reinterpret_cast<::nfs::frontend::FEObject*>(element), key, 1);
}

void SelectUnlessMatching(void* element, unsigned key) {
    if (!Matches(element, key)) {
        Select(element, key);
    }
}

// The tail of a bar: the length goes out through a float slot, because the
// original writes it with `fstp DWORD` and hands over the word it wrote. The
// across is the one the caller read BEFORE the resize; the down is read again
// after it.
void ResizeAndPlace(void* element, float acrossBefore, long double amount,
                    unsigned cornerAddress, unsigned placeAddress) {
    volatile float slot = amount;
    const float scaled = slot;

    float extentAcross = 0.0f;
    float extentDown = 0.0f;
    ::nfs::Named<ExtentFn>(&::nfs::frontend::ElementExtent_515520)(element, &extentAcross, &extentDown);
    ::nfs::Named<SetPairFn>(&::nfs::frontend::SetPair38_5155e0)(element, Bits(scaled),
                                          Bits(extentDown));

    float againAcross = 0.0f;
    float againDown = 0.0f;
    ::nfs::CodeAt<CornerFn>(cornerAddress)(element, &againAcross, &againDown);
    ::nfs::CodeAt<PlaceFn>(placeAddress)(element, acrossBefore, againDown);
}

// The caption made out of a tick count: the float is scaled by 4000, rounded
// by adding a half and truncating, and handed to 0x006547A0 as the object it
// formats.
void PutElapsed(void* record, long double seconds, char* caption) {
    int ticks = ::nfs::math::IntegerConversion::ToInt32(seconds * Constant(NFS_LOCATION_ADDRESS(kThousands)) +
                                   Constant(NFS_LOCATION_ADDRESS(kHalf)));
    ::nfs::Named<ElapsedFn>(&::nfs::frontend::FormatElapsedTime_6547a0)(&ticks, caption, 4u);
    ::nfs::frontend::FEString::Format(
        record, reinterpret_cast<const char*>(NFS_LOCATION_ADDRESS(kText)), caption);
}

// The short path: +0x38 is clear, and every widget the long path drives is put
// away instead.
void PutAway(void* self) {
    auto* const pursuit_board = static_cast<::nfs::frontend::PursuitBoard*>(self);
    if (Matches(pursuit_board->field_70, 0x5079c8f8u)) {
        Select(pursuit_board->field_70, 0x033113acu);
    }
    if (!Matches(pursuit_board->field_74, 0x033113acu) &&
        !Matches(pursuit_board->field_74, 0x0016a259u)) {
        Select(pursuit_board->field_74, 0x033113acu);
    }
    if (Matches(pursuit_board->field_80, 0x5079c8f8u) ||
        Matches(pursuit_board->field_80, 0x13f51124u)) {
        Select(pursuit_board->field_80, 0x033113acu);
    }
    if (Matches(pursuit_board->field_78, 0x5079c8f8u)) {
        Select(pursuit_board->field_78, 0x033113acu);
    }
}

}  // namespace

namespace {
void NFS_THISCALL __attribute__((noipa, force_align_arg_pointer,
    optimize("no-optimize-sibling-calls")))
SetPursuitCountFromObserver(void* observer, const volatile int& count) {
    auto* const board = reinterpret_cast<PursuitBoard*>(
        reinterpret_cast<unsigned>(observer) - 0x30u);
    board->SetNumCopsInPursuit(count);
}
void NFS_THISCALL __attribute__((noipa, force_align_arg_pointer,
    optimize("no-optimize-sibling-calls")))
SetDamagedCountFromObserver(void* observer, const volatile int& count) {
    auto* const board = reinterpret_cast<PursuitBoard*>(
        reinterpret_cast<unsigned>(observer) - 0x30u);
    board->SetNumCopsDamaged(count);
}
}  // namespace

void PursuitBoard::SetNumCopsInPursuit(const volatile int& count) {
    using Test = char(void*, unsigned, unsigned);
    auto* const fields = static_cast<volatile PursuitBoard*>(this);
    const int current = fields->numCopsInPursuit;
    const int next = count;
    if (next == current) return;
    void* const package = fields->field_10;
    if (next > current) {
        if (CodeAt<Test>(0x00524aa0u)(package, 0x3787231cu, 0x4f90cf9bu) == 0) {
            ::nfs::frontend::FEPackage::SelectCurrentObjectScript(
                static_cast<const char*>(fields->field_10), 0x3787231cu, 0x4f90cf9bu, 1);
        }
        fields->numCopsInPursuit = next;
        return;
    }
    if (CodeAt<Test>(0x00524a10u)(package, 0x3787231cu, 0xfb12d252u) == 0) {
        ::nfs::frontend::FEPackage::SelectCurrentObjectScript(
            static_cast<const char*>(fields->field_10), 0x3787231cu, 0xfb12d252u, 1);
    }
    // The first downward animation can change the count as well as the package.
    if (next < fields->numCopsInPursuit) {
        if (CodeAt<Test>(0x00524a10u)(fields->field_10,
                0x3b9919a8u, 0x579dbc92u) == 0) {
            ::nfs::frontend::FEPackage::SelectCurrentObjectScript(
                static_cast<const char*>(fields->field_10), 0x3b9919a8u, 0x579dbc92u, 1);
        }
    }
    fields->numCopsInPursuit = next;
}

void NFS_THISCALL PursuitBoard::SetNumCopsInPursuitEntry(void*, int) {
    asm volatile(
        "leal 4(%%esp), %%eax\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c0\n\t.cfi_adjust_cfa_offset -4\n\t"
        "ret $4\n\t"
        : : "i"(&SetPursuitCountFromObserver) : "memory");
}

void PursuitBoard::SetNumCopsDamaged(const volatile int& count) {
    auto* const fields = static_cast<volatile PursuitBoard*>(this);
    const int current = fields->numCopsDamaged;
    // Native reads original S4 after the current count, then holds it in EDI.
    const int next = count;
    if (next == current) return;
    if (next > current) {
        const void* const state = reinterpret_cast<const void*>(0x4f90cf9bu);
        void* const indicator = fields->copsDamagedIndicator;
        if (!Matches_514da0(indicator, state)) {
            // Matches can replace the widget; native 568E56 reloads +68.
            SelectEntryByKey(fields->copsDamagedIndicator, state, 1);
        }
    }
    fields->numCopsDamaged = next;
}

void NFS_THISCALL PursuitBoard::SetNumCopsDamagedEntry(void*, int) {
    // Borrow actual S4; the observer receiver is the board's +30 subobject.
    asm volatile(
        "leal 4(%%esp), %%eax\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c0\n\t.cfi_adjust_cfa_offset -4\n\t"
        "ret $4\n\t"
        : : "i"(&SetDamagedCountFromObserver) : "memory");
}

void NFS_THISCALL PursuitBoard_Update(void* self, void* argument) {
    auto* const pursuit_board = static_cast<::nfs::frontend::PursuitBoard*>(self);
    static_cast<void>(argument);

    if (pursuit_board->field_38 == 0) {
        PutAway(self);
        return;
    }

    char caption[0x10];

    SelectUnlessMatching(pursuit_board->field_70, 0x5079c8f8u);
    PutElapsed(pursuit_board->field_88, Wide(pursuit_board->field_4c), caption);
    ::nfs::frontend::FEString::Format(
        pursuit_board->field_9c, reinterpret_cast<const char*>(NFS_LOCATION_ADDRESS(kNumber)),
        pursuit_board->field_6c);
    SelectUnlessMatching(pursuit_board->field_7c, 0x5079c8f8u);

    if (Wide(pursuit_board->field_40) <= Constant(NFS_LOCATION_ADDRESS(kMinusOne))) {
        if (!Matches(pursuit_board->field_80, 0x13f51124u)) {
            Select(pursuit_board->field_74, 0x92975065u);
            ::nfs::Named<DispatchFn>(&::nfs::frontend::Dispatch_4ae8f0)(NFS_OBJ(bss_00911FA8, .field_00),
                                                   0xc);
        }

        void* const element = pursuit_board->field_b4;
        float across = 0.0f;
        float down = 0.0f;
        ::nfs::CodeAt<CornerFn>(kOriginCorner)(element, &across, &down);
        ResizeAndPlace(element, across,
                       (Constant(NFS_LOCATION_ADDRESS(kOne)) - Wide(pursuit_board->field_50) /
                                             Wide(At<float>(self, 0x54))) *
                           Wide(pursuit_board->field_d4),
                       kOriginCorner, kPlaceOrigin);

        if (Wide(pursuit_board->field_3c) > Constant(NFS_LOCATION_ADDRESS(kZero))) {
            SelectUnlessMatching(pursuit_board->field_bc, 0x5079c8f8u);
            return;
        }
        if (Matches(pursuit_board->field_bc, 0x5079c8f8u)) {
            Select(pursuit_board->field_bc, 0x033113acu);
        }
        return;
    }

    if (Matches(pursuit_board->field_80, 0x13f51124u)) {
        Select(pursuit_board->field_80, 0x92975065u);
        ::nfs::Named<DispatchFn>(&::nfs::frontend::Dispatch_4ae8f0)(NFS_OBJ(bss_00911FA8, .field_00), 0xc);
    } else if (Matches(pursuit_board->field_74, 0x0016a259u) ||
               Matches(pursuit_board->field_74, 0x033113acu)) {
        Select(pursuit_board->field_74, 0x5079c8f8u);
    }

    if (Matches(pursuit_board->field_bc, 0x5079c8f8u)) {
        Select(pursuit_board->field_bc, 0x033113acu);
    }

    // The first of the three counters loses one when the byte at +0x68 is set;
    // the original spells that as `dec eax` on the far side of a `je` over it.
    int first = pursuit_board->field_58;
    if (pursuit_board->field_68 != 0) {
        --first;
    }
    ::nfs::frontend::FEString::Format(
        pursuit_board->field_90, reinterpret_cast<const char*>(NFS_LOCATION_ADDRESS(kNumber)), first);
    ::nfs::frontend::FEString::Format(pursuit_board->field_94,
                                         reinterpret_cast<const char*>(NFS_LOCATION_ADDRESS(kNumber)),
                                         pursuit_board->field_5c);
    ::nfs::frontend::FEString::Format(pursuit_board->field_98,
                                         reinterpret_cast<const char*>(NFS_LOCATION_ADDRESS(kNumber)),
                                         pursuit_board->field_60);

    if (Wide(pursuit_board->field_44) > Constant(NFS_LOCATION_ADDRESS(kZero))) {
        if (Wide(pursuit_board->field_44) > Constant(NFS_LOCATION_ADDRESS(kTen))) {
            SelectUnlessMatching(pursuit_board->field_b8, 0x5079c8f8u);
        } else {
            SelectUnlessMatching(pursuit_board->field_b8, 0x026ded57u);
        }
        PutElapsed(pursuit_board->field_8c, Wide(pursuit_board->field_44), caption);
    } else {
        SelectUnlessMatching(pursuit_board->field_b8, 0x033113acu);
    }

    // The second bar, measured from the far corner: nothing until +0x40 passes
    // a half, then twice the excess.
    {
        void* const element = pursuit_board->field_a0;
        float across = 0.0f;
        float down = 0.0f;
        ::nfs::CodeAt<CornerFn>(kFarCorner)(element, &across, &down);

        long double length = Constant(NFS_LOCATION_ADDRESS(kZero));
        if (Wide(pursuit_board->field_40) > Constant(NFS_LOCATION_ADDRESS(kHalf))) {
            const long double excess =
                Wide(pursuit_board->field_40) - Constant(NFS_LOCATION_ADDRESS(kHalf));
            length = excess + excess;
        }
        ResizeAndPlace(element, across, length * Wide(pursuit_board->field_c0),
                       kFarCorner, kPostRecord);

        if (Wide(pursuit_board->field_40) > Constant(NFS_LOCATION_ADDRESS(kHalf))) {
            SelectUnlessMatching(element, 0x026ded57u);
        } else {
            SelectUnlessMatching(element, 0x001744b3u);
        }
    }

    // The third: nine tenths above a half, twice the value less a tenth above
    // a tenth, nothing below that.
    {
        void* const element = pursuit_board->field_a4;
        float across = 0.0f;
        float down = 0.0f;
        ::nfs::CodeAt<CornerFn>(kFarCorner)(element, &across, &down);

        long double length;
        if (Wide(pursuit_board->field_40) > Constant(NFS_LOCATION_ADDRESS(kHalf))) {
            length = Constant(NFS_LOCATION_ADDRESS(kNineTenths));
        } else if (Wide(pursuit_board->field_40) > Constant(NFS_LOCATION_ADDRESS(kTenth))) {
            length = (Wide(pursuit_board->field_40) +
                      Wide(pursuit_board->field_40)) -
                     Constant(NFS_LOCATION_ADDRESS(kTenth));
        } else {
            length = Constant(NFS_LOCATION_ADDRESS(kZero));
        }
        ResizeAndPlace(element, across, length * Wide(pursuit_board->field_c4),
                       kFarCorner, kPostRecord);
    }

    if (Wide(pursuit_board->field_40) < Constant(NFS_LOCATION_ADDRESS(kTenth)) &&
        Wide(pursuit_board->field_40) > Constant(NFS_LOCATION_ADDRESS(kMinusTenth))) {
        SelectUnlessMatching(pursuit_board->field_a8, 0x03826a28u);
    } else {
        SelectUnlessMatching(pursuit_board->field_a8, 0x001ca7c0u);
    }

    // The fourth, measured from the origin and running the other way: full
    // below minus a half, minus twice the value less a tenth below minus a
    // tenth, nothing above that.
    {
        void* const element = pursuit_board->field_ac;
        float across = 0.0f;
        float down = 0.0f;
        ::nfs::CodeAt<CornerFn>(kOriginCorner)(element, &across, &down);

        long double length;
        if (Wide(pursuit_board->field_40) < Constant(NFS_LOCATION_ADDRESS(kMinusHalf))) {
            length = Constant(NFS_LOCATION_ADDRESS(kOne));
        } else if (Wide(pursuit_board->field_40) < Constant(NFS_LOCATION_ADDRESS(kMinusTenth))) {
            length = Wide(pursuit_board->field_40) * Constant(NFS_LOCATION_ADDRESS(kMinusTwo)) -
                     Constant(NFS_LOCATION_ADDRESS(kTenth));
        } else {
            length = Constant(NFS_LOCATION_ADDRESS(kZero));
        }
        ResizeAndPlace(element, across, length * Wide(pursuit_board->field_cc),
                       kOriginCorner, kPlaceOrigin);
    }

    // The fifth: twice the depth below minus a half, nothing above it.
    {
        void* const element = pursuit_board->field_b0;
        float across = 0.0f;
        float down = 0.0f;
        ::nfs::CodeAt<CornerFn>(kOriginCorner)(element, &across, &down);

        long double length = Constant(NFS_LOCATION_ADDRESS(kZero));
        if (Wide(pursuit_board->field_40) < Constant(NFS_LOCATION_ADDRESS(kMinusHalf))) {
            length = (Wide(pursuit_board->field_40) + Constant(NFS_LOCATION_ADDRESS(kHalf))) *
                     Constant(NFS_LOCATION_ADDRESS(kMinusTwo));
        }
        ResizeAndPlace(element, across, length * Wide(pursuit_board->field_d0),
                       kOriginCorner, kPlaceOrigin);

        if (Wide(pursuit_board->field_40) < Constant(NFS_LOCATION_ADDRESS(kMinusHalf))) {
            SelectUnlessMatching(element, 0x026ded57u);
        } else {
            SelectUnlessMatching(element, 0x001744b3u);
        }
    }
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0057aee0, nfs::frontend::PursuitBoard_Update);
NFS_DIAGNOSTIC_CODE(0x0057aee0, nfs::frontend::PursuitBoard_Update);
