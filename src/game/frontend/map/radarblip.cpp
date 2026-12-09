#include "core/original_data/shared/angular_and_sample_constants.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/camera_support_tables.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/frontend/widgets/feobject.h"
#include "game/frontend/types/fe_color_channels.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/legacy/minimap.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void PlaceElementCentre_525050(void* element, float across, float down);
void PublishTurn_514e20(void* self, float angle);
}  // namespace nfs::frontend
namespace nfs::math {
float SineOfRadians(float radians);
int TableAngle(float a, float b);
}  // namespace nfs::math



// 0x005675D0, 605 bytes, thiscall, `ret 0x10` -- `this` in ecx and four words
// on the stack: a world position, a facing vector, the node the blip is drawn
// through, and a byte that forces full brightness. Six callers, all in the map
// and radar code.
//
// It puts one blip on the radar. The world position is turned into the radar's
// own frame, rotated by the radar's heading, clamped onto the rim when it
// falls outside, faded out with distance, and published to the node as a
// position, a turn and a colour.
//
// The constants say what the numbers mean, and they are worth naming:
//
//   0x0089551C  0.017453292   degrees into radians
//   0x00891654  1.5707964     a quarter turn -- the shifted sine is the cosine
//   0x0089F25C  0.06          the rim: everything further sits on it
//   0x0089F264  0.125         where the fade begins
//   0x0089F260  0.23          where the fade ends
//   0x008A04EC  9.5238094     1 / (0.23 - 0.125), the slope between them
//   0x0089F258  1024.0        radar units into the node's units
//   0x00894958  0.005493164   360 / 65536, a packed angle into degrees
//   0x00899DD8  255.0         the weight into a colour byte
//
// The rounding is not decoration. The original stores and reloads at seven
// places -- every `fstp` below is one -- and one of them is an `fst` that does
// not pop: at 0x00567697 the forward offset is written to the stack as a float
// and the *wide* value stays in st(0) for the multiplication straight after
// it. That is the pair docs/RULES.md calls out: the square that goes into the
// distance is wide times rounded, and the value that goes on to the screen is
// the rounded one alone. Written with one variable it is neither.
//
// The x87 comparisons all use mask 0x41, which takes C3 and C0, but they do
// not all use the same jump and so they do not all mean the same thing:
//
//   * 0x005676AF, 0x005676BC, 0x005676DD and 0x00567702 are `jne`, and a `jne`
//     on that mask is taken when either bit is set -- less, equal or
//     unordered. Falling through means strictly greater and ordered, which is
//     exactly what `>` means in C++ and is why every one of them is written as
//     a plain `>`;
//   * 0x0056772C is `jp`, and parity over those two bits puts "greater" and
//     "unordered" on the same branch. That one is `!(distance <= 0.06)`, and
//     the difference is the whole of its purpose: it is the only way to the
//     early exit, because 0.06 is positive and so the two `jne`s above can
//     only send an ordered distance here when it is already at or below 0.06.
//     A NaN distance -- and nothing else -- takes 0x00567817.
//
// The weight slot is set to 1.0 at 0x00567685, above the branch, so the inside
// -the-rim path keeps full brightness and never looks at the byte argument.
// That asymmetry is the original's.
//
// The colour's low three bytes come from the node's own record and the top
// byte is the weight as 0..255. The truncation there is the CRT's `_ftol` at
// 0x007C4B80; it takes its argument on the coprocessor stack and answers in
// edx:eax, which has no C spelling, and it is reproduced by the cast, exactly
// as tableangle.cpp reproduces it. Both truncate toward zero.
//
// Nothing is answered: none of the six callers reads eax before writing it.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

// Keeps a value at the coprocessor's own width where the original never
// rounds it.
inline long double Wide(float value) { return value; }

inline long double SquareRoot(long double value) {
    long double result;
    __asm__("fsqrt" : "=t"(result) : "0"(value));
    return result;
}

// 0x0045DBD0: the sine of an angle in radians. cdecl, one float. Replaced by
// nfs::math::SineOfRadians, hence CodeAt.
using SineFn = float(float radians);

// 0x0045DED0: the table arctangent, sixteen bits of turn in ax. cdecl, two
// floats. Replaced by nfs::math::TableAngle, hence CodeAt.
using AngleFn = int(float first, float second);

// 0x00525050: publish a position on the node. cdecl, three words. Replaced by
// nfs::frontend::PlaceElementCentre_525050, hence CodeAt.
using PlaceFn = void(void* node, float first, float second);

// 0x00514E20: publish a turn. cdecl, two words. Replaced by
// nfs::frontend::PublishTurn_514e20, hence CodeAt.
using TurnFn = void(void* node, float degrees);

// 0x00515830: four words out of the node's record, or a split zero when there
// is no node; the destination comes back. cdecl, two words. Replaced by
// nfs::frontend::FEObject::CopyColorChannels, called directly through FEObject.

// 0x005157E0: a word split back into four and stored. cdecl, two words.
// Replaced by nfs::frontend::FEObject::PublishPackedColor, called directly through FEObject.

}  // namespace

void NFS_THISCALL PlaceRadarBlip_5675d0(void* self, const float* position,
                                        const float* facing, void* node,
                                        char bright) {
    auto* const minimap = static_cast<::nfs::frontend::Minimap*>(self);
    void* const world = minimap->field_98;

    // The world position in the radar's own units, y counted the other way.
    const long double span =
        Wide(Constant(NFS_AT(sharedUnitAndBaseInterface))) / Wide(At<float>(world, 0xb4));
    const long double east =
        (Wide(position[0]) - Wide(At<float>(world, 0xac))) * span;
    const long double north =
        (Wide(At<float>(world, 0xb0)) - Wide(position[1])) * span;

    float shifted;
    {
        volatile float slot =
            static_cast<float>(north + Wide(Constant(NFS_AT(sharedUnitAndBaseInterface))));
        shifted = slot;
    }

    float across;
    {
        volatile float slot = static_cast<float>(
            (east - Wide(minimap->field_b0)) * Wide(minimap->field_a8));
        across = slot;
    }

    float along;
    {
        volatile float slot = static_cast<float>(
            (Wide(shifted) - Wide(minimap->field_b4)) *
            Wide(minimap->field_a8));
        along = slot;
    }

    // The radar's heading, as a sine and -- through the quarter turn -- a
    // cosine out of the same function.
    const float sine = ::nfs::Named<SineFn>(&::nfs::math::SineOfRadians)(static_cast<float>(
        Wide(minimap->field_ac) * Wide(Constant(NFS_AT(degreeConversionAndChannel)))));
    const float cosine = ::nfs::Named<SineFn>(&::nfs::math::SineOfRadians)(static_cast<float>(
        Wide(minimap->field_ac) * Wide(Constant(NFS_AT(degreeConversionAndChannel))) +
        Wide(Constant(NFS_AT(sharedHalfPi)))));

    long double sideways =
        Wide(sine) * Wide(along) + Wide(cosine) * Wide(across);
    const long double forward =
        Wide(cosine) * Wide(along) - Wide(sine) * Wide(across);

    // The weight the slot is given before either branch is taken.
    float weight = 1.0f;

    // The `fst` that does not pop: the store rounds, the register keeps the
    // width, and the square below is one of each.
    float placed;
    {
        volatile float slot = static_cast<float>(forward);
        placed = slot;
    }
    const long double distance =
        SquareRoot(forward * Wide(placed) + sideways * sideways);

    if (distance > Wide(Constant(NFS_AT(sharedFloatZero))) &&
        distance > Wide(Constant(NFS_AT(rdata_0089F25C)))) {
        // Outside the rim: put it on the rim and fade it with the distance.
        const long double scale = Wide(Constant(NFS_AT(rdata_0089F25C))) / distance;
        sideways = sideways * scale;
        {
            volatile float slot = static_cast<float>(scale * Wide(placed));
            placed = slot;
        }

        if (distance > Wide(Constant(NFS_AT(rdata_0089F264)))) {
            volatile float slot = static_cast<float>(
                Wide(Constant(NFS_AT(sharedUnitAndBaseInterface))) -
                (distance - Wide(Constant(NFS_AT(rdata_0089F264)))) *
                    Wide(Constant(NFS_AT(rdata_008A04EC))));
            weight = slot;
        }
        if (distance > Wide(Constant(NFS_AT(rdata_0089F260)))) {
            weight = 0.0f;
        }
        if (bright != 0) {
            weight = 1.0f;
        }
    } else if (!(distance <= Wide(Constant(NFS_AT(rdata_0089F25C))))) {
        // Only a NaN distance reaches here -- see the note above.
        FEObject::HideTree(reinterpret_cast<FEObject*>(node));
        return;
    }

    float screenSideways;
    {
        volatile float slot = static_cast<float>(
            sideways * Wide(Constant(NFS_AT(rdata_0089F258))) +
            Wide(minimap->field_b8));
        screenSideways = slot;
    }
    float screenForward;
    {
        volatile float slot = static_cast<float>(
            Wide(placed) * Wide(Constant(NFS_AT(rdata_0089F258))) +
            Wide(At<float>(self, 0xbc)));
        screenForward = slot;
    }

    ::nfs::Named<PlaceFn>(&::nfs::frontend::PlaceElementCentre_525050)(node, screenSideways,
                                            screenForward);
    FEObject::ShowTree(reinterpret_cast<FEObject*>(node));

    // The heading the blip points, taken from the facing vector and turned
    // back into degrees against the radar's own heading.
    const unsigned short heading = static_cast<unsigned short>(
        ::nfs::Named<AngleFn>(&::nfs::math::TableAngle)(facing[1], facing[0]));
    ::nfs::Named<TurnFn>(&::nfs::frontend::PublishTurn_514e20)(
        node, static_cast<float>(
                  static_cast<long double>(static_cast<int>(heading)) *
                      Wide(Constant(NFS_AT(packedAngleDegreesPerUnit))) -
                  Wide(minimap->field_ac)));

    unsigned record[4];
    void* const block = ::nfs::frontend::FEObject::CopyColorChannels(
        record,
        reinterpret_cast<::nfs::frontend::FEObject*>(node));
    const unsigned colour = static_cast<const ::nfs::frontend::FEColorChannels*>(block)->PackClamped();
    const unsigned alpha = static_cast<unsigned char>(static_cast<long long>(
        Wide(weight) * Wide(Constant(NFS_AT(sharedUnsignedByteMaximum)))));
    ::nfs::frontend::FEObject::PublishPackedColor(
        reinterpret_cast<::nfs::frontend::FEObject*>(node),
        (colour & 0x00ffffffu) | (alpha << 24));

    if (bright != 0) {
        FEObject::ShowTree(reinterpret_cast<FEObject*>(minimap->field_114));
        ::nfs::Named<PlaceFn>(&::nfs::frontend::PlaceElementCentre_525050)(minimap->field_114,
                                                screenSideways, screenForward);
    }
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005675d0, nfs::frontend::PlaceRadarBlip_5675d0);
NFS_DIAGNOSTIC_CODE(0x005675d0, nfs::frontend::PlaceRadarBlip_5675d0);
