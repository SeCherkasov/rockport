#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/frontend/text/fengfont.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// The middle of a screen element.
//
// 0x00524EE0 reads the kind at +0x18 through the same twelve-entry byte table
// that 0x00514FD0 and 0x00524CC0 read, and the kinds group the same way. Here,
// though, only two of the three answers differ: for everything but a run of
// text the middle is the placement's own position, copied word for word, and
// the table simply has two entries pointing at two copies of that code. A run
// of text is measured, aligned, and then moved on by half of what it measured.
//
// The subsystem is not settled. Twenty-one callers, eight of them replaced,
// and every one of the eight is itself in `unknown/`; the two sides of this
// body -- 0x00514FD0 and 0x00524CC0 -- are in `frontend/` on the strength of
// their own callers, but that is their evidence and not this one's.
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

bool IsText(unsigned kind) { return kind == 2u; }

}  // namespace

// 0x00524EE0.
void ElementCentre_524ee0(void* element, float* across, float* down) {
    if (element == nullptr) {
        return;
    }

    void* const placement = At<void*>(element, 0x2c);

    // Both extents are lifted into the frame before the kind is looked at.
    const float extentAcross = At<float>(placement, 0x38);
    const float extentDown = At<float>(placement, 0x3c);

    if (!IsText(At<unsigned>(element, 0x18))) {
        // Two words moved as words, as the original moves them.
        ::nfs::StoreWord(across, 0, At<unsigned>(placement, 0x1c));
        ::nfs::StoreWord(down, 0, At<unsigned>(placement, 0x20));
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

    // Each measurement is scaled and then put down in a four-byte slot, and
    // read back out of that slot twice: once as the alignment's argument and
    // once for the half that follows it. The slot is what rounds it, and the
    // original spells it `fstp DWORD PTR [...]` followed by two reads.
    volatile float widestSlot =
        CodeAt<WidestSuffixFn>(kWidestSuffix)(font, text, 0u) * extentAcross;
    const float widest = widestSlot;

    volatile float tallestSlot =
        FEngFont::MeasureBlock(
                        static_cast<FEngFont*>(font), text, static_cast<int>(At<unsigned>(element, 0x70)), 0u, 0u,
            0u) *
        extentDown;
    const float tallest = tallestSlot;

    const unsigned alignment = At<unsigned>(element, 0x6c);

    At<float>(across, 0) =
        CodeAt<AlignFn>(kAlignAcross)(static_cast<unsigned char>(alignment),
                                      widest) +
        widest * Constant(NFS_LOCATION_ADDRESS(kHalf)) + At<float>(placement, 0x1c);
    At<float>(down, 0) =
        CodeAt<AlignFn>(kAlignDown)(static_cast<unsigned char>(alignment),
                                    tallest) +
        tallest * Constant(NFS_LOCATION_ADDRESS(kHalf)) + At<float>(placement, 0x20);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00524ee0, nfs::frontend::ElementCentre_524ee0);
NFS_DIAGNOSTIC_CODE(0x00524ee0, nfs::frontend::ElementCentre_524ee0);
