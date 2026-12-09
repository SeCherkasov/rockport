#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/frontend/text/fengfont.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Moving a screen element so that its origin lands where it is asked to.
//
// 0x00524CC0 is the other half of 0x00514FD0: that one reads the anchor out,
// this one takes a point and puts the element where its anchor would be that
// point. Both read the kind at +0x18 through the same twelve-entry byte table,
// and the kinds group the same way -- 1, 7, 9 and 12 measure from the centre,
// 2 measures a run of text -- except that this one has no "leave it alone"
// answer: kind 5 falls in with the rest and takes the point as it stands.
//
// The three words that go out are the placement's own vector at +0x1C, +0x20
// and +0x24. Only the first two are ever recomputed; the third is carried
// through untouched, which is why it is copied a word at a time here as well.
//
// cdecl, plain `ret`, three arguments: the element and the two coordinates.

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

// 0x00586210: `float WidestSuffix(Font* self, const unsigned short* text,
// unsigned flags)`, thiscall, `ret 0x8`. The flags argument is nailed to zero
// at this call site, unlike the one in 0x00514FD0.
using WidestSuffixFn = float NFS_THISCALL(void* self,
                                          const unsigned short* text,
                                          unsigned flags);
constexpr unsigned kWidestSuffix = 0x00586210u;

// 0x00591FD0: `float MeasureBlock(Font* self, const unsigned short* text,
// int lineAdvance, unsigned style, unsigned width, unsigned wrapping)`,
// thiscall, `ret 0x14`. Style, width and wrapping are nailed to zero here.

// 0x00572300 and 0x00572330: `float SignedByFlags(unsigned char flags,
// float value)`, stdcall, `ret 0x8`.
using AlignFn = float NFS_STDCALL(unsigned char flags, float value);
constexpr unsigned kAlignAcross = 0x00572300u;
constexpr unsigned kAlignDown = 0x00572330u;

// 0x005B8190: `void PublishVector3(Element* self, const float* value,
// unsigned char additive)`, thiscall, `ret 0x8`. The kind-2 store, the vector
// at +0x1C of the placement.
using PublishFn = void NFS_THISCALL(void* self, const float* value,
                                    unsigned char additive);
constexpr unsigned kPublish = 0x005b8190u;

constexpr auto kHalf = NFS_DATA_LOCATION(sharedGeneralHalf);

enum class Answer { kCentred, kText, kPlain };

Answer AnswerFor(unsigned kind) {
    switch (kind) {
        case 1: case 7: case 9: case 12: return Answer::kCentred;
        case 2:                          return Answer::kText;
        default:                         return Answer::kPlain;
    }
}

}  // namespace

// 0x00524CC0.
void PlaceElementOrigin_524cc0(void* element, float across, float down) {
    if (element == nullptr) {
        return;
    }

    void* const placement = At<void*>(element, 0x2c);

    // The original lifts the whole vector and both extents into its frame
    // before it looks at the kind, and the text branch makes calls that could
    // reach the placement again; the reads stay where the original put them.
    float point[3];
    __builtin_memcpy(&point[0], static_cast<unsigned char*>(placement) + 0x1c, 4);
    __builtin_memcpy(&point[1], static_cast<unsigned char*>(placement) + 0x20, 4);
    __builtin_memcpy(&point[2], static_cast<unsigned char*>(placement) + 0x24, 4);
    const float extentAcross = At<float>(placement, 0x38);
    const float extentDown = At<float>(placement, 0x3c);

    const Answer answer = AnswerFor(At<unsigned>(element, 0x18));

    if (answer == Answer::kCentred) {
        point[0] = extentAcross * Constant(NFS_LOCATION_ADDRESS(kHalf)) + across;
        point[1] = extentDown * Constant(NFS_LOCATION_ADDRESS(kHalf)) + down;
    } else if (answer == Answer::kText) {
        void* const font =
            CodeAt<FindKeyedFn>(kFindKeyed)(At<unsigned>(element, 0x24));
        if (font != nullptr) {
            const unsigned short* const text =
                At<const unsigned short*>(element, 0x64);

            // Both measurements are scaled by the extent and put down in a
            // four-byte slot before being handed on; the slot is what rounds
            // them, and the original spells it `fstp DWORD PTR [...]`.
            volatile float widestSlot =
                CodeAt<WidestSuffixFn>(kWidestSuffix)(font, text, 0u) *
                extentAcross;
            const float widest = widestSlot;

            volatile float tallestSlot =
                FEngFont::MeasureBlock(
                        static_cast<FEngFont*>(font), text,
                    static_cast<int>(At<unsigned>(element, 0x70)), 0u, 0u, 0u) *
                extentDown;
            const float tallest = tallestSlot;

            const unsigned alignment = At<unsigned>(element, 0x6c);
            point[0] = across - CodeAt<AlignFn>(kAlignAcross)(
                                    static_cast<unsigned char>(alignment),
                                    widest);
            point[1] = down - CodeAt<AlignFn>(kAlignDown)(
                                  static_cast<unsigned char>(alignment),
                                  tallest);
        }
        // A kind of 2 whose font is not in the table publishes the placement
        // as it already stands, not the point it was given.
    } else {
        // Two words moved as words: the original copies them with `mov`.
        __builtin_memcpy(&point[0], &across, 4);
        __builtin_memcpy(&point[1], &down, 4);
    }

    CodeAt<PublishFn>(kPublish)(element, point, 0u);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00524cc0, nfs::frontend::PlaceElementOrigin_524cc0);
NFS_DIAGNOSTIC_CODE(0x00524cc0, nfs::frontend::PlaceElementOrigin_524cc0);
