#include "core/hook.h"
#include "game/frontend/widgets/feobject.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/widgets/speedbreakermeter.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
bool Matches_514da0(const void* object, const void* expected);
}  // namespace nfs::frontend
namespace nfs::str {
int CompareNoCase(const char* left, const char* right);
}  // namespace nfs::str



// 0x00568460, 348 bytes. thiscall, one stack word, `ret 0x4`; the word is
// never read. Nothing calls it directly -- it is slot 3 of the vtable at
// 0x008A210C, whose four slots are 0x0059E560, 0x005685C0, 0x0059E570 and this
// one, and the class name spelled out in .rdata right behind it is
// "SpeedbreakerMeterGroup". The one string it carries is 'HUD_Drag.fng'.
//
// The object it works on:
//
//   +0x10  the name of the screen this group belongs to, a C string
//   +0x38  the value being shown, a float
//   +0x3c  the byte that says the value has moved; it is cleared here
//   +0x40  a node, taken through when the value's sign is decided
//   +0x44  a node given the bar's remaining fraction
//   +0x48  a node asked whether it carries 0x5B0D9106
//   +0x4c  a node the three geometry calls work on
//   +0x50  a second float, the scale of the value
//
// The body in order:
//
//   nothing happens at all unless +0x3c is set, and setting it back to zero is
//   the first thing done once it is;
//
//   the bar's width is -48 when the screen is 'HUD_Drag.fng' and 175
//   otherwise -- the comparison is bStrICmp -- and the number handed to
//   0x00514FB0 for +0x44 is `-width * value + width`, which is the width left
//   over. It is written in that order because that is the order the original
//   computes it in: `fchs`, `fmul`, `fadd`;
//
//   the rest is skipped unless +0x48 carries 0x5B0D9106;
//
//   0x0051A0F0 measures +0x4c and its answer is put aside as four bytes;
//   0x0051A150 is given `value * +0x50`; 0x00564AF0 is given the four bytes
//   put aside. The original moves those four bytes back with an ordinary `mov`
//   rather than through the coprocessor, and so does the copy below;
//
//   then the value is compared against 0.3 and one of two keys is selected on
//   +0x4c, but only when that key is not already the one it carries;
//
//   and last, when +0x40 is there, one of two further keys is selected on it
//   according to the sign of the value.
//
// Both comparisons of the value are read off the pair "mask and condition",
// and they are not the same pair:
//
//   `test ah,0x41; jp` at 0x0056852A takes "greater" and "unordered" down one
//   branch together, so the question is `!(value <= 0.3)` and not
//   `value > 0.3`;
//
//   `test ah,0x41; jne` at 0x0056858D leaves only "greater" on the other
//   branch -- less, equal and unordered all have a bit set -- so that one is
//   the plain ordered `value > 0`.
//
// Subsystem: not proven, so unknown/. The vtable is no help here: two of the
// three neighbouring slots are the compiler's own adjustor and deleting
// destructor, which live in msvc/ because that is where the runtime lives and
// not because this class does. Of the seven callees one is in frontend/ and
// one is bStrCmp's neighbour in the string concentrator; the other five are in
// unknown/ themselves. Nothing calls it directly at all.

namespace nfs::frontend {
namespace {

const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

const void* Key(unsigned value) {
    return reinterpret_cast<const void*>(value);
}

// All seven are reached with a plain `call` by the original and all seven are
// ours, so they are reached by address -- CodeAt, not OriginalAt.

// 0x00460DD0 -- nfs::str::CompareNoCase, bStrICmp. cdecl, two words.
using CompareNoCaseFn = int(const char* left, const char* right);

// 0x00514FB0 -- nfs::frontend::SetField8c_514fb0. cdecl, two words; the second
// is declared `unsigned` where it is defined, because the callee only stores
// the four bytes. What the original puts there is a float, and it is written
// as one here.
using SetValueFn = void(void* node, float value);

// 0x00514DA0 -- nfs::frontend::Matches_514da0. cdecl, two words, answers a
// byte.
using MatchesFn = bool(const void* node, const void* expected);

// 0x00514D10 -- nfs::frontend::SelectEntryByKey. cdecl, three words.

// 0x0051A0F0 -- nfs::shape5::ComputePairSwapped<0x514fd0>. cdecl, one word,
// the answer in st(0), narrowed to four bytes by the original's `fstp`.
using MeasureFn = float(void* node);

// 0x0051A150 -- nfs::shape21::SplitThenSetPairHigh. cdecl, two words, and the
// same note about the second as for 0x00514FB0.
using SetScaledFn = void(void* node, float value);

// 0x00564AF0 -- nfs::shape7::SplitThenCombineHigh<0x514fd0, 0x524cc0>. cdecl,
// two words; the second is four bytes moved as they stand.
using CombineFn = unsigned(void* node, void* piece);

constexpr auto kScreenName = NFS_DATA_LOCATION(rdata_0089FBDC);  // 'HUD_Drag.fng'
constexpr auto kDragWidth = NFS_DATA_LOCATION(rdata_008A050C);   // -48.0f
constexpr auto kThreshold = NFS_DATA_LOCATION(rdata_0089F254);   // 0.3f
constexpr auto kZero = NFS_DATA_LOCATION(sharedFloatZero);        // 0.0f

constexpr float kDefaultWidth = 175.0f;

constexpr unsigned kGateKey = 0x5b0d9106u;
constexpr unsigned kLowKey = 0x026ded57u;
constexpr unsigned kHighKey = 0x620e4851u;
constexpr unsigned kPositiveKey = 0x77031c70u;
constexpr unsigned kNegativeKey = 0x001744b3u;

}  // namespace

// 0x00568460.
void NFS_THISCALL SpeedBreakerMeter_Update(void* self, void*) {
    auto* const speedbreakermeter = static_cast<::nfs::frontend::SpeedBreakerMeter*>(self);
    if (speedbreakermeter->field_3c == 0) {
        return;
    }

    void* const bar = speedbreakermeter->field_44;
    speedbreakermeter->field_3c = 0;

    if (bar != nullptr && speedbreakermeter->field_4c != nullptr) {
        const float width =
            ::nfs::Named<CompareNoCaseFn>(&::nfs::str::CompareNoCase)(
                speedbreakermeter->field_10, Text(NFS_LOCATION_ADDRESS(kScreenName))) == 0
                ? *::nfs::OpaqueAt<const float>(NFS_LOCATION_ADDRESS(kDragWidth))
                : kDefaultWidth;

        const float value = speedbreakermeter->field_38;
        ::nfs::CodeAt<SetValueFn>(0x00514fb0u)(bar, -width * value + width);

        if (::nfs::Named<MatchesFn>(&::nfs::frontend::Matches_514da0)(speedbreakermeter->field_48,
                                                  Key(kGateKey))) {
            const float measured = ::nfs::CodeAt<MeasureFn>(0x0051a0f0u)(
                speedbreakermeter->field_4c);

            ::nfs::CodeAt<SetScaledFn>(0x0051a150u)(
                speedbreakermeter->field_4c, value * speedbreakermeter->field_50);

            // The original puts the measurement aside as four bytes and moves
            // them back with `mov ecx,[esp+0x10]`, not through the
            // coprocessor; this is that move.
            void* piece = nullptr;
            __builtin_memcpy(&piece, &measured, sizeof(piece));
            ::nfs::CodeAt<CombineFn>(0x00564af0u)(speedbreakermeter->field_4c, piece);

            // `test ah,0x41; jp`: "greater" and "unordered" go one way
            // together, which is `!(value <= 0.3)` and not `value > 0.3`.
            const unsigned key =
                !(value <= *::nfs::OpaqueAt<const float>(NFS_LOCATION_ADDRESS(kThreshold))) ? kHighKey
                                                                     : kLowKey;
            if (!::nfs::Named<MatchesFn>(&::nfs::frontend::Matches_514da0)(speedbreakermeter->field_4c,
                                                       Key(key))) {
                ::nfs::frontend::FEObject::SelectScriptByHash(
                    reinterpret_cast<::nfs::frontend::FEObject*>(speedbreakermeter->field_4c), key, 1);
            }
        }
    }

    void* const sign = speedbreakermeter->field_40;
    if (sign == nullptr) {
        return;
    }

    // `test ah,0x41; jne`: only "greater" stays on the other branch, so this
    // one is the plain ordered comparison and a not-a-number goes the same way
    // as a negative value.
    if (speedbreakermeter->field_38 > *::nfs::OpaqueAt<const float>(NFS_LOCATION_ADDRESS(kZero))) {
        ::nfs::frontend::FEObject::SelectScriptByHash(
            reinterpret_cast<::nfs::frontend::FEObject*>(sign), kPositiveKey, 1);
    } else {
        ::nfs::frontend::FEObject::SelectScriptByHash(
            reinterpret_cast<::nfs::frontend::FEObject*>(sign), kNegativeKey, 1);
    }
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00568460, nfs::frontend::SpeedBreakerMeter_Update);
NFS_DIAGNOSTIC_CODE(0x00568460, nfs::frontend::SpeedBreakerMeter_Update);
