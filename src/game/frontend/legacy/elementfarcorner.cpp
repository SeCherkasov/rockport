#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/frontend/text/fengfont.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// The corner opposite the one 0x00514FD0 gives.
//
// Three bodies read the same twelve-entry byte table off the element's kind at
// +0x18 and answer with a different point of the same box:
//
//   0x00514FD0  the placement's position pulled back by half its extent
//   0x00515140  the placement's position pushed on by half its extent
//   0x00524EE0  the placement's position itself
//
// and for a run of text the same three become the alignment offset, that
// offset plus the whole measurement, and that offset plus half of it. So the
// three are the low corner, the high corner and the middle of one box.
//
// This one differs from 0x00514FD0 in one more way, and the difference is in
// the bytes rather than in the reading: where that body hands the element's
// own style, width and wrapping to the measurement, this one hands zeroes.
//
// The subsystem is not settled: five of the ten callers are replaced, four of
// them in `unknown/` and one in `frontend/`, which is one witness short.
//
// cdecl, plain `ret`, three arguments: the element and two float slots.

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

// 0x00585B50: `void* FindKeyed(unsigned key)`, cdecl, plain `ret`.
using FindKeyedFn = void*(unsigned key);
constexpr unsigned kFindKeyed = 0x00585b50u;

// 0x0057E920: `bool Lookup(short* destination, int room, unsigned key)`,
// cdecl, plain `ret`.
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
// float value)`, stdcall, `ret 0x8`.
using AlignFn = float NFS_STDCALL(unsigned char flags, float value);
constexpr unsigned kAlignAcross = 0x00572300u;
constexpr unsigned kAlignDown = 0x00572330u;

constexpr auto kHalf = NFS_DATA_LOCATION(sharedGeneralHalf);

enum class Answer { kOffset, kText, kPlacement };

Answer AnswerFor(unsigned kind) {
    switch (kind) {
        case 1: case 7: case 9: case 12: return Answer::kOffset;
        case 2:                          return Answer::kText;
        default:                         return Answer::kPlacement;
    }
}

}  // namespace

// 0x00515140.
void ElementFarCorner_515140(void* element, float* across, float* down) {
    if (element == nullptr) {
        return;
    }

    void* const placement = At<void*>(element, 0x2c);
    const Answer answer = AnswerFor(At<unsigned>(element, 0x18));

    if (answer == Answer::kPlacement) {
        ::nfs::StoreWord(across, 0, At<unsigned>(placement, 0x1c));
        ::nfs::StoreWord(down, 0, At<unsigned>(placement, 0x20));
        return;
    }

    if (answer == Answer::kOffset) {
        At<float>(across, 0) =
            At<float>(placement, 0x38) * Constant(NFS_LOCATION_ADDRESS(kHalf)) +
            At<float>(placement, 0x1c);
        At<float>(down, 0) =
            At<float>(placement, 0x3c) * Constant(NFS_LOCATION_ADDRESS(kHalf)) +
            At<float>(placement, 0x20);
        return;
    }

    void* const font =
        CodeAt<FindKeyedFn>(kFindKeyed)(At<unsigned>(element, 0x24));
    if (font == nullptr) {
        return;
    }

    short widened[0x400];
    const unsigned style = At<unsigned>(element, 0x1c);
    const unsigned short* text = nullptr;
    if ((style & 0x2u) == 0u &&
        CodeAt<LookupFn>(kLookup)(widened, 0x800, At<unsigned>(element, 0x60))) {
        text = reinterpret_cast<const unsigned short*>(widened);
    } else {
        text = At<const unsigned short*>(element, 0x64);
    }

    // Each measurement goes down into a four-byte slot and is read back out of
    // it twice: once as the alignment's argument and once as the term added
    // after it. The slot is the rounding, and it is the original's own
    // `fstp DWORD PTR [...]`.
    volatile float widestSlot =
        CodeAt<WidestSuffixFn>(kWidestSuffix)(font, text, 0u) *
        At<float>(placement, 0x38);
    const float widest = widestSlot;

    volatile float tallestSlot =
        FEngFont::MeasureBlock(
                        static_cast<FEngFont*>(font), text, static_cast<int>(At<unsigned>(element, 0x70)), 0u, 0u,
            0u) *
        At<float>(placement, 0x3c);
    const float tallest = tallestSlot;

    const unsigned alignment = At<unsigned>(element, 0x6c);

    At<float>(across, 0) =
        CodeAt<AlignFn>(kAlignAcross)(static_cast<unsigned char>(alignment),
                                      widest) +
        At<float>(placement, 0x1c) + widest;
    At<float>(down, 0) =
        CodeAt<AlignFn>(kAlignDown)(static_cast<unsigned char>(alignment),
                                    tallest) +
        At<float>(placement, 0x20) + tallest;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00515140, nfs::frontend::ElementFarCorner_515140);
NFS_DIAGNOSTIC_CODE(0x00515140, nfs::frontend::ElementFarCorner_515140);
