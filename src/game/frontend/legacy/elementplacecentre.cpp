#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/frontend/text/fengfont.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Moving a screen element so that its centre lands where it is asked to.
//
// 0x00525050 is the other half of 0x00524EE0, the way 0x00524CC0 is the other
// half of 0x00514FD0. The getter reads a point out of the element; this one
// takes a point and puts the element where that point would be read back.
//
// The twelve-entry byte table at 0x00525190 -- [0, 1, 2, 2, 2, 2, 0, 2, 0, 2,
// 2, 0] over kinds 1..12, everything else going to the default -- picks one of
// three targets from 0x00525184. Two of the three, 0x00525095 and 0x0052515D,
// are the same code written twice: the two coordinates are stored as words and
// published. That is the same shape the getter has, and it says the same
// thing: for kinds 1, 7, 9 and 12 the centre and the position are one point,
// so setting one sets the other. Only kind 2, a run of text, does any work.
//
// A kind 2 whose font is missing publishes the placement's own vector back
// unchanged (`je 0x52516D`), and the two coordinates it was handed are
// dropped. That is not a slip in the transcription; it is what the branch
// does.
//
// The third word of the vector, the placement's +0x24, is read before the
// switch and carried through untouched on every path.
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
// unsigned flags)`, thiscall, `ret 0x8`. Flags are nailed to zero here.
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
// unsigned char additive)`, thiscall, `ret 0x8`.
using PublishFn = void NFS_THISCALL(void* self, const float* value,
                                    unsigned char additive);
constexpr unsigned kPublish = 0x005b8190u;

constexpr auto kHalf = NFS_DATA_LOCATION(sharedGeneralHalf);

}  // namespace

// 0x00525050.
void PlaceElementCentre_525050(void* element, float across, float down) {
    if (element == nullptr) {
        return;
    }

    void* const placement = At<void*>(element, 0x2c);

    // The three words are staged in the frame before the switch is taken, and
    // they are moved with `mov`: they must not go through the coprocessor.
    float point[3];
    __builtin_memcpy(&point[0],
                     static_cast<unsigned char*>(placement) + 0x1c, 4);
    __builtin_memcpy(&point[1],
                     static_cast<unsigned char*>(placement) + 0x20, 4);
    __builtin_memcpy(&point[2],
                     static_cast<unsigned char*>(placement) + 0x24, 4);

    if (At<unsigned>(element, 0x18) == 2u) {
        void* const font =
            ::nfs::CodeAt<FindKeyedFn>(kFindKeyed)(At<unsigned>(element, 0x24));
        if (font != nullptr) {
            const unsigned short* const text =
                At<const unsigned short*>(element, 0x64);

            // `fstp DWORD PTR [esp+0x24]` at 0x005250E8 and `fstp DWORD PTR
            // [esp+0x10]` at 0x00525104: both measurements really do pass
            // through four bytes before they are used again. Naming the type
            // does not round them at -O3, so the slots do.
            volatile float widestSlot =
                ::nfs::CodeAt<WidestSuffixFn>(kWidestSuffix)(font, text, 0u) *
                At<float>(placement, 0x38);
            const float widest = widestSlot;

            volatile float tallestSlot =
                FEngFont::MeasureBlock(
                        static_cast<FEngFont*>(font), text,
                    static_cast<int>(At<unsigned>(element, 0x70)), 0u, 0u, 0u) *
                At<float>(placement, 0x3c);
            const float tallest = tallestSlot;

            // The alignment word is read afresh for each of the two calls, as
            // the original reads it: into eax at 0x00525100 and into edx at
            // 0x0052511E.
            point[0] =
                across - (::nfs::CodeAt<AlignFn>(kAlignAcross)(
                              static_cast<unsigned char>(
                                  At<unsigned>(element, 0x6c)),
                              widest) +
                          widest * Constant(NFS_LOCATION_ADDRESS(kHalf)));
            point[1] =
                down - (::nfs::CodeAt<AlignFn>(kAlignDown)(
                            static_cast<unsigned char>(
                                At<unsigned>(element, 0x6c)),
                            tallest) +
                        tallest * Constant(NFS_LOCATION_ADDRESS(kHalf)));
        }
    } else {
        // Both of the other two targets store the coordinates as words.
        __builtin_memcpy(&point[0], &across, 4);
        __builtin_memcpy(&point[1], &down, 4);
    }

    ::nfs::CodeAt<PublishFn>(kPublish)(element, point, 0u);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00525050, nfs::frontend::PlaceElementCentre_525050);
NFS_DIAGNOSTIC_CODE(0x00525050, nfs::frontend::PlaceElementCentre_525050);
