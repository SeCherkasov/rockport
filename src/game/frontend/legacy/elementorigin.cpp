#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/frontend/text/fengfont.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Where a screen element starts drawing.
//
// 0x00514FD0 takes an element and two float slots and fills them with the
// point the element is anchored at. Which point that is depends on the kind
// stored in the element's +0x18, and the original reads that kind through a
// byte index table into a jump table of four targets -- twelve kinds, four
// answers:
//
//   kind 1, 7, 9, 12   the placement's centre, pulled back by half its extent
//   kind 2             a run of text, measured and then aligned
//   kind 5             nothing is written at all
//   everything else    the placement's own position, copied word for word
//
// A null element writes nothing either, and so does a kind of 2 whose font is
// not in the table.
//
// cdecl, plain `ret`, three arguments: the element and the two slots.

namespace nfs::frontend {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

float Constant(unsigned address) { return Global<float>(address); }

// 0x00585B50: `void* FindKeyed(unsigned key)`, cdecl, plain `ret`. The font
// record whose key is the element's +0x24, or null.
using FindKeyedFn = void*(unsigned key);
constexpr unsigned kFindKeyed = 0x00585b50u;

// 0x0057E920: `bool Lookup(short* destination, int room, unsigned key)`,
// cdecl, plain `ret`. Widens the string behind a hash into the destination;
// false when the hash is not in the table, and then nothing was written.
using LookupFn = bool(short* destination, int room, unsigned key);
constexpr unsigned kLookup = 0x0057e920u;

// 0x00586210: `float WidestSuffix(Font* self, const unsigned short* text,
// unsigned flags)`, thiscall, `ret 0x8`.
using WidestSuffixFn = float NFS_THISCALL(void* self,
                                          const unsigned short* text,
                                          unsigned flags);
constexpr unsigned kWidestSuffix = 0x00586210u;

// 0x00591FD0: `float MeasureBlock(Font* self, const unsigned short* text,
// int lineAdvance, unsigned style, unsigned width, unsigned wrapping)`,
// thiscall, `ret 0x14`.

// 0x00572300 and 0x00572330: `float SignedByFlags(unsigned char flags,
// float value)`, stdcall, `ret 0x8`. The alignment selector -- one flag bit
// scales the measurement, another negates it, and neither leaves zero. The
// two addresses differ only in which pair of bits they read, so the horizontal
// alignment and the vertical one each get their own.
using AlignFn = float NFS_STDCALL(unsigned char flags, float value);
constexpr unsigned kAlignAcross = 0x00572300u;
constexpr unsigned kAlignDown = 0x00572330u;

// Half, read from the same word of read-only data the original reads it from.
constexpr auto kHalf = NFS_DATA_LOCATION(sharedGeneralHalf);

// The kind at +0x18 is turned into one of four answers by a byte table of
// twelve entries at 0x00515128, indexed by kind - 1. Transcribed rather than
// read back out of the image: it is the switch the source had.
enum class Answer { kCentred, kText, kNothing, kPlacement };

Answer AnswerFor(unsigned kind) {
    switch (kind) {
        case 1: case 7: case 9: case 12: return Answer::kCentred;
        case 2:                          return Answer::kText;
        case 5:                          return Answer::kNothing;
        default:                         return Answer::kPlacement;
    }
}

}  // namespace

// 0x00514FD0.
void ElementOrigin_514fd0(void* element, float* across, float* down) {
    if (element == nullptr) {
        return;
    }

    void* const placement = At<void*>(element, 0x2c);
    const Answer answer = AnswerFor(At<unsigned>(element, 0x18));

    if (answer == Answer::kNothing) {
        return;
    }

    if (answer == Answer::kPlacement) {
        // Two words moved as words. The original copies them with `mov`, not
        // through the register stack, and a signalling value has to come out
        // the other side unchanged.
        ::nfs::StoreWord(across, 0, At<unsigned>(placement, 0x1c));
        ::nfs::StoreWord(down, 0, At<unsigned>(placement, 0x20));
        return;
    }

    if (answer == Answer::kCentred) {
        At<float>(across, 0) =
            At<float>(placement, 0x1c) -
            At<float>(placement, 0x38) * Constant(NFS_LOCATION_ADDRESS(kHalf));
        At<float>(down, 0) =
            At<float>(placement, 0x20) -
            At<float>(placement, 0x3c) * Constant(NFS_LOCATION_ADDRESS(kHalf));
        return;
    }

    void* const font = CodeAt<FindKeyedFn>(kFindKeyed)(At<unsigned>(element, 0x24));
    if (font == nullptr) {
        return;
    }

    // Room for the widened string is taken on the stack whether or not it is
    // used: the original reserves 0x808 bytes in its prologue and hands 0x800
    // of them to the lookup.
    short widened[0x400];
    const unsigned style = At<unsigned>(element, 0x1c);
    const unsigned short* text = nullptr;
    if ((style & 0x2u) == 0u &&
        CodeAt<LookupFn>(kLookup)(widened, 0x800, At<unsigned>(element, 0x60))) {
        text = reinterpret_cast<const unsigned short*>(widened);
    } else {
        text = At<const unsigned short*>(element, 0x64);
    }

    const unsigned alignment = At<unsigned>(element, 0x6c);

    // Both measurements are scaled by the placement's extent and put down in a
    // four-byte slot before being handed on, exactly as the original does with
    // its `fstp DWORD PTR [esp+0x14]`. The slot is what rounds them.
    volatile float widestSlot =
        CodeAt<WidestSuffixFn>(kWidestSuffix)(font, text, style) *
        At<float>(placement, 0x38);
    const float widest = widestSlot;

    volatile float tallestSlot =
        FEngFont::MeasureBlock(
                        static_cast<FEngFont*>(font), text, static_cast<int>(At<unsigned>(element, 0x70)), style,
            At<unsigned>(element, 0x74),
            (alignment >> 4) & 0xffffff01u) *
        At<float>(placement, 0x3c);
    const float tallest = tallestSlot;

    At<float>(across, 0) =
        CodeAt<AlignFn>(kAlignAcross)(static_cast<unsigned char>(alignment),
                                      widest) +
        At<float>(placement, 0x1c);
    At<float>(down, 0) =
        CodeAt<AlignFn>(kAlignDown)(static_cast<unsigned char>(alignment),
                                    tallest) +
        At<float>(placement, 0x20);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00514fd0, nfs::frontend::ElementOrigin_514fd0);
NFS_DIAGNOSTIC_CODE(0x00514fd0, nfs::frontend::ElementOrigin_514fd0);
