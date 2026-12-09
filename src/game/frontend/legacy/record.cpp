#include "core/original_data/shared/text_tokens.h"
#include "game/frontend/widgets/festring.h"
#include "game/frontend/widgets/feobject.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/legacy/class_008a171c.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
}  // namespace nfs::frontend

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void NFS_THISCALL cFrontendDatabase_SetMilestoneDescriptionString(void* system, char* out, unsigned name, float amount, float limit, unsigned open);
}  // namespace nfs::frontend
namespace nfs::str {
int Format(char* destination, const char* format, ...);
}  // namespace nfs::str
namespace nfs::sweep31 {
}  // namespace nfs::sweep31



namespace nfs::frontend {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

// The five text slots of the panel.
constexpr unsigned kTitleAt = 0x14u;
constexpr unsigned kFigureAt = 0x1cu;
constexpr unsigned kMarkAt = 0x20u;
constexpr unsigned kSpareMarkAt = 0x24u;

// The record being shown.
constexpr unsigned kKindAt = 0x18u;
constexpr unsigned kSourceAt = 0x1cu;
constexpr unsigned kAmountAt = 0x20u;
constexpr unsigned kLimitAt = 0x24u;
constexpr unsigned kStateAt = 0x28u;

// The four styles a slot is put into. Which is which is only visible from the
// use: 0x1CA7C0 goes with a finished record, 0x163C76 with one under way,
// 0x16A259 is the plain one, and 0x1744B3 is the one every slot that carries a
// number is set to before the number is written.
constexpr unsigned kStylePlain = 0x0016a259u;
constexpr unsigned kStyleNumber = 0x001744b3u;
constexpr unsigned kStyleUnderWay = 0x00163c76u;
constexpr unsigned kStyleDone = 0x001ca7c0u;

constexpr unsigned kStateDone = 1u;
constexpr unsigned kStateUnderWay = 2u;

constexpr float kPerMille = 4000.0f;  // 0x00893718
constexpr float kHalf = 0.5f;         // 0x008933D4

// The system the two named records ask for their own wording.
constexpr auto kWordingAt = NFS_DATA_LOCATION(bss_0091CF90);

// The three format strings, by address in the image.
const char* const kPercentPair =
    reinterpret_cast<const char*>(NFS_AT(rdata_008A1DC8));  // "%$0.0f/%$0.0f"
const char* const kPercentOne =
    reinterpret_cast<const char*>(NFS_AT(rdata_0089D89C));  // "%$0.0f"
const char* const kAsText = reinterpret_cast<const char*>(NFS_AT(singleStringFormat));  // "%s"
const char* const kAsCount = reinterpret_cast<const char*>(NFS_AT(rdata_0089C2BC, 0x14)); // "%$d"

}  // namespace

// 0x005739D0 -- the panel's own preparation, run before anything is written.
// This in ecx, two arguments, `ret 8`.
using PrepareFn = void NFS_THISCALL(void* self, void* record, unsigned mode);

// 0x00514D10 -- put a text slot into one of the styles. Cdecl, bare `ret`.

// 0x00515C00 -- point the meter slot at the record it draws. Cdecl, bare
// `ret`.
using BindFn = void(void* slot, void* source);

// 0x00515D70 -- write a slot's text through a format string. Cdecl and
// variadic, bare `ret`; every call here passes exactly one value.
using WriteFn = int (void* slot, const char* format, ...);

// 0x004647C0 -- bSPrintf. Cdecl and variadic, bare `ret`.
using SPrintfFn = int(char* out, const char* format, ...);

// 0x006547A0 -- spell a whole number into a buffer. The number is in ecx --
// by address, not by value -- and the buffer and a flag are on the stack;
// `ret 8`.
using SpellFn = void NFS_THISCALL(int* value, char* out, unsigned flags);

// 0x00599740 -- ask the wording system for the sentence a named record wants,
// given its two numbers and whether it is still open. This in ecx, five
// arguments, `ret 0x14`.
using AskFn = void NFS_THISCALL(void* system, char* out, unsigned name,
                                float amount, float limit, unsigned open);

namespace {


void SetStyle(void* slot, unsigned style) {
    ::nfs::frontend::FEObject::SelectScriptByHash(reinterpret_cast<::nfs::frontend::FEObject*>(slot), style, 1);
}

// The mark the first two kinds leave behind.
void MarkByState(void* self, unsigned state) {
    if (state == kStateDone) {
        SetStyle(At<void*>(self, kMarkAt), kStyleDone);
    } else if (state == kStateUnderWay) {
        SetStyle(At<void*>(self, kMarkAt), kStyleUnderWay);
    } else {
        SetStyle(At<void*>(self, kMarkAt), kStylePlain);
    }
}

// The mark the rest leave behind. The last leg is the one that differs: the
// spare slot in the finished style, where the two kinds above take the mark
// slot in the plain one.
void MarkByStateOrSpare(void* self, unsigned state) {
    if (state == kStateDone) {
        SetStyle(At<void*>(self, kMarkAt), kStyleDone);
    } else if (state == kStateUnderWay) {
        SetStyle(At<void*>(self, kMarkAt), kStyleUnderWay);
    } else {
        SetStyle(At<void*>(self, kSpareMarkAt), kStyleDone);
    }
}

// What every kind that writes into the figure slot does afterwards: put the
// slot into the number style and, for a record still under way, the title with
// it.
void CloseFigure(void* self, void* record, char* text) {
    ::nfs::frontend::FEString::Format(At<void*>(self, kFigureAt), kAsText,
                                        text);
    SetStyle(At<void*>(self, kFigureAt), kStyleNumber);
    if (At<unsigned>(record, kStateAt) == kStateUnderWay) {
        SetStyle(At<void*>(self, kTitleAt), kStyleUnderWay);
    }
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x005A1C90 -- fill one panel from one record. Slot 20 of the vtable at
// 0x008A16D0; this in ecx, the record and a mode on the stack, `ret 8`.
//
// A null record leaves after the panel's own preparation, which runs either
// way. Otherwise the three plain slots are styled first, the meter is pointed
// at the record if the panel has one, and then the record's kind decides what
// the figure slot says:
//
//  * kind 0 -- the amount, rounded to a whole number, as a count;
//  * kind 1 -- the amount as a share of four thousand, rounded by adding a
//    half before it is truncated, spelled out by 0x006547A0;
//  * kind 2 -- the amount against the limit, as one percentage or two. Two
//    when the record is neither done nor under way, and then the first of the
//    pair is the smaller of amount and limit -- the original compares them and
//    keeps the lesser, which is what stops a finished amount from reading past
//    its own limit;
//  * kinds 3 and 4 -- a sentence from the wording system, under two different
//    names;
//  * kind 5 -- no figure at all, the slot goes plain;
//  * anything else -- nothing, the body leaves.
//
// One thing here is the original's and is written the way it wrote it. Kinds 3
// and 4 build the flag they pass to the wording system by storing a single
// byte over the low byte of their own second argument's slot and then reading
// the whole word back out. The three bytes above it are the caller's mode, and
// they go to 0x00599740 along with the flag. The scratch below is that slot.
//
// Nothing reads eax: the paths end on four different calls and the early one
// leaves the preparation's answer behind, so this is void.
// ---------------------------------------------------------------------------

void NFS_THISCALL ShowRecord_5a1c90(void* self, void* record, unsigned mode) {
    auto* const obj = static_cast<Class_008A171C*>(self);
    ::nfs::CodeAt<PrepareFn>(0x005739d0u)(self, record, mode);
    if (record == nullptr) {
        return;
    }

    // The original's own second argument slot, used below as scratch.
    unsigned scratch = mode;

    SetStyle(obj->field_20, kStylePlain);
    SetStyle(obj->field_24, kStylePlain);
    SetStyle(obj->field_14, kStyleNumber);

    if (obj->field_18 != nullptr) {
        SetStyle(obj->field_18, kStyleNumber);
        ::nfs::CodeAt<BindFn>(0x00515c00u)(obj->field_18,
                                           At<void*>(record, kSourceAt));
    }

    char text[32];
    const unsigned kind = At<unsigned>(record, kKindAt);

    if (kind == 0u) {
        const int whole =
            ::nfs::math::IntegerConversion::ToInt32(At<float>(record, kAmountAt));
        ::nfs::frontend::FEString::Format(obj->field_1c,
                                            kAsCount, whole);
        SetStyle(obj->field_1c, kStyleNumber);
        MarkByState(self, At<unsigned>(record, kStateAt));
        return;
    }

    if (kind == 1u) {
        const long double share =
            static_cast<long double>(At<float>(record, kAmountAt)) * kPerMille +
            kHalf;
        int whole = ::nfs::math::IntegerConversion::ToInt32(share);
        ::nfs::CodeAt<SpellFn>(0x006547a0u)(&whole, text, 0u);
        // 5A1D97..5A1DBA styles only the figure on the elapsed-time path.
        ::nfs::frontend::FEString::Format(obj->field_1c, kAsText, text);
        SetStyle(obj->field_1c, kStyleNumber);
        MarkByState(self, At<unsigned>(record, kStateAt));
        return;
    }

    if (kind == 2u) {
        const unsigned state = At<unsigned>(record, kStateAt);
        const bool pair = (state != kStateDone && state != kStateUnderWay);
        const float limit = At<float>(record, kLimitAt);
        if (pair) {
            long double shown = At<float>(record, kAmountAt);
            if (shown > limit) {
                shown = limit;
            }
            ::nfs::Named<SPrintfFn>(&::nfs::str::Format)(text, kPercentPair,
                                                  static_cast<double>(shown),
                                                  static_cast<double>(limit));
        } else {
            ::nfs::Named<SPrintfFn>(&::nfs::str::Format)(text, kPercentOne,
                                                  static_cast<double>(limit));
        }
        CloseFigure(self, record, text);
        MarkByStateOrSpare(self, At<unsigned>(record, kStateAt));
        return;
    }

    if (kind == 3u || kind == 4u) {
        // A byte into the low end of the argument slot, then the whole word
        // back out -- the three bytes above it belong to the caller's mode.
        unsigned char* const low = reinterpret_cast<unsigned char*>(&scratch);
        low[0] = 1u;
        const unsigned status = At<unsigned>(record, kStateAt);
        if (status == kStateDone || status == kStateUnderWay) {
            low[0] = 0u;
        }
        const unsigned name = (kind == 4u) ? 0x5392e4fdu : 0x033fa23au;
        ::nfs::Named<AskFn>(&::nfs::frontend::cFrontendDatabase_SetMilestoneDescriptionString)(
            *reinterpret_cast<void**>(NFS_LOCATION_ADDRESS(kWordingAt)), text, name,
            At<float>(record, kAmountAt), At<float>(record, kLimitAt), scratch);
        CloseFigure(self, record, text);
        MarkByStateOrSpare(self, At<unsigned>(record, kStateAt));
        return;
    }

    if (kind == 5u) {
        SetStyle(obj->field_1c, kStylePlain);
        MarkByStateOrSpare(self, At<unsigned>(record, kStateAt));
        return;
    }
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005a1c90, nfs::frontend::ShowRecord_5a1c90);
NFS_DIAGNOSTIC_CODE(0x005a1c90, nfs::frontend::ShowRecord_5a1c90);
