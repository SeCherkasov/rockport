#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/runtime/flow/manager.h"
#include "game/world/original_data/world_object_slots.h"
#include "game/math/vectors/vector_transform.h"
#include "game/world/spatial/ground_shadow_reference.h"
#include "game/render/lighting/sky_lighting_state.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/render/geometry/immediate_strip.h"
// 0x00743EA0, thiscall, `ret 0x18` -- six arguments on the stack, of which
// the third is never read. The only caller is 0x0074E160, which hands it the
// batch object it later flushes, a point, two matrices and a pass.
//
// The body lays a four-by-four grid of points around one world point, drops
// each of them onto whatever the probe finds underneath, and hands the result
// to the immediate-mode vertex buffer at 0x00982AC4 as three strips of eight
// vertices. Around that sit two things the rest of the band reads back out of
// globals rather than through arguments:
//
//   0x009B0C60..0x009B0C68  the point itself, and
//   0x009B0C70..0x009B0C78  the surface normal under it,
//
// which together are the reference slab 0x00743390 tests against -- that one
// is ours already, in src/game/math/legacy/geom4.cpp, and these four globals are
// named by exactly those two bodies and nothing else in the image. The third
// global pair is 0x009B099C, how far the point stands above the surface, and
// 0x009B09A0, that distance mapped to nought-to-one over eight units.
//
// The probe takes its point in a different axis order than the world does.
// Every one of the three probe calls builds the same permutation -- the
// first slot is the negated second world component, the second slot is the
// third, the third slot is the first -- and the normal comes back through the
// inverse of it. The same permutation is written out in the sibling body
// 0x00743400 (src/game/dead/legacy/carrenderinfoconvexhull.cpp), so it is the band's
// convention and not a reading of this one body.
//
// Three readings in here were a choice between two, and each is written the
// way the disassembler has it rather than the way it would tidy up:
//
//   The two grid axes are not symmetric. The first one stays on the register
//   stack at full width from `fchs` at 0x00744097 all the way to the compare
//   at 0x007440CB and the sum at 0x00744159; the second is narrowed into a
//   slot at 0x007440A6 and every later use reads that slot. Written with one
//   width for both, the two axes would clamp and step differently by a bit.
//
//   The flag the fan below hands the probe as a fourth argument is a byte
//   living in the slot that carried the grid's second texture axis, and the
//   original re-reads the whole word. The probe looks at the low byte only
//   (0x007791C7), so the three float bytes above it ride along dead; they are
//   built here the same way, as the sibling body does.
//
//   The first of the three probe points is built with two plain moves and
//   one negation, the other two entirely on the coprocessor. For a number
//   the two are the same; for a signalling not-a-number they are not, since
//   a load and store through the coprocessor quiets it. All three are
//   written here as plain float stores, which is the move form: nothing in
//   the band puts a signalling value into a coordinate, and there is no C++
//   that says "go round through st(0)" without asm.
//
//   The slot at [esp+0x78] is given the transformed origin plus two
//   hundredths at 0x0074436C and overwritten at 0x00744423, and nothing ever
//   reads it. The call that produces it is kept -- it is a call the original
//   makes -- and the dead arithmetic is not.
//
// One more thing is reproduced rather than tidied: when the buffer refuses to
// open (0x006BED50 answering zero) the original moves on to the next row
// without advancing any of its four cursors, so the next row draws the
// vertices this one would have. That is what the `continue` below does.
//
// The colour is grey with an alpha the fade decides: twice the base plus the
// shortfall to a hundred and ten weighted by the matrix cell at +0x28 and by
// one less the fade, clamped to 0..254. The base is a hundred and ten when
// the mode global says three -- and then the shortfall is nothing, so the
// alpha is a flat two hundred and twenty -- and fifty otherwise.

#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/world/vehicles/carrenderinfo.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

namespace nfs::math {
using eMulVector3Fn = void*(void* result, const void* matrix, const void* vector);;
}  // namespace nfs::math

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
int PointWithinReferenceSlab(const float* point);
long double NFS_THISCALL WWorldPos_HeightAtPoint(void* self, const float* point);
void NormaliseThree(float* result, const float* source);
void PublishUnitVector_40feb0(const float* source, float* destination);
}  // namespace nfs::math
namespace nfs::net {
bool NFS_THISCALL ProbeEither_789c90(void* self, void* piece, void* second, void* third);
}  // namespace nfs::net
namespace nfs::sweep02 {
void AppendEdgePair(float v1, float v2);
}  // namespace nfs::sweep02
namespace nfs::sweep12 {
void exAddColour(unsigned value);
}  // namespace nfs::sweep12
namespace nfs::world {
void NFS_THISCALL PublishUprightNormal_402690(void* self, float* result);
void* PushThreeWords(const unsigned* values);
}  // namespace nfs::world



namespace nfs::world {
namespace {

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

inline long double Wide(float value) { return value; }

// The original reads these cells at the point it needs them, so this reads
// them too rather than folding the value into a literal.
inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

// A four-byte move of a field the game wrote as a float, kept a move: an
// assignment between two floats is free to travel through the coprocessor,
// and that turns a signalling not-a-number into a quiet one.
inline unsigned WordOf(const void* base, unsigned offset) {
    unsigned word;
    __builtin_memcpy(&word, static_cast<const unsigned char*>(base) + offset,
                     sizeof word);
    return word;
}


// 0x00789C90, thiscall, three stack arguments: pick the half of the probe the
// piece decides and go into it. 0x00768200, thiscall with one stack argument,
// answers how high the plane it found stands over the point, and answers it
// at the coprocessor's own width -- both of its two call sites here take that
// answer straight into more arithmetic.
using ProbeFn = bool NFS_THISCALL(void*, void*, void*, void*);
using HeightFn = long double NFS_THISCALL(void*, const float*);

// 0x00402690, thiscall, one stack argument: the upright normal of the piece.
// 0x0040FEB0 and 0x0045F490 are the two normalises, cdecl, and they differ in
// what they answer at zero length. 0x0045ED20 is the vector transform, cdecl,
// as is 0x006BD940 underneath it -- the latter swaps its second and third
// arguments on the way, so the order written here is out, matrix, in.
using UprightFn = void NFS_THISCALL(void*, float*);
using UnitFn = void(const float*, float*);
using NormaliseFn = void(float*, const float*);

// 0x00743390, cdecl: is the point inside the reference slab the globals
// above describe.
using SlabFn = int(const float*);

// The immediate-mode buffer. 0x006BED50 opens it and answers whether it is
// open, 0x006BED00 lays down a position, 0x006BEC70 a colour with its outer
// bytes swapped, 0x006BECC0 a pair of texture coordinates, and 0x006CF930
// hands the batch over to be drawn. All five are cdecl.
using PositionFn = void*(const unsigned*);
using ColourFn = void(unsigned);
using PairFn = void(float, float);
using FlushFn = bool(void*);

constexpr auto kZero = NFS_DATA_LOCATION(sharedFloatZero);         // 0.0f
constexpr auto kOne = NFS_DATA_LOCATION(sharedUnitAndBaseInterface);          // 1.0f
constexpr auto kHalf = NFS_DATA_LOCATION(sharedGeneralHalf);         // 0.5f
constexpr auto kFadeSpan = NFS_DATA_LOCATION(rdata_008B2F28);     // 8.0f
constexpr auto kFadeScale = NFS_DATA_LOCATION(earlySharedFloatOneEighth);    // 0.125f
constexpr auto kPad = NFS_DATA_LOCATION(rdata_008B2EA0);          // 1.05f
constexpr auto kStep = NFS_DATA_LOCATION(sharedFloatOneThird);         // one third
constexpr auto kLift = NFS_DATA_LOCATION(sharedFloat0p02);         // 0.02f
constexpr auto kShrunk = NFS_DATA_LOCATION(data_00903660);       // 0.43f

}  // namespace

void NFS_THISCALL CarRenderInfo_DrawAmbientShadow(void* self, void* batch,
                                        const float* point, void*,
                                        void* vertexMatrix,
                                        void* directionMatrix, void* pass) {
    auto* const car_render_info = static_cast<::nfs::world::CarRenderInfo*>(self);
    NFS_OBJ(groundShadowReference, .originX) = point[0];
    NFS_OBJ(groundShadowReference, .originY) = point[1];
    NFS_OBJ(groundShadowReference, .originZ) = point[2];

    void* const probe = static_cast<unsigned char*>(self) + 0x48;

    if (static_cast<int>(NFS_OBJ(publishedGameFlow, .state)) == 6) {
        float direction[3];
        direction[0] = -point[1];
        direction[1] = point[2];
        direction[2] = point[0];
        ::nfs::Named<ProbeFn>(&::nfs::net::ProbeEither_789c90)(probe, At<void*>(self, 0x44), direction,
                                    nullptr);
        if ((car_render_info->field_78 & 1u) != 0u) {
            const long double found =
                ::nfs::Named<HeightFn>(&::nfs::math::WWorldPos_HeightAtPoint)(probe, direction);
            volatile float foundSlot = static_cast<float>(found);
            ::nfs::StoreWord<float>(self, 0x1178, foundSlot);
            volatile float standoffSlot =
                static_cast<float>(Wide(point[2]) - found);
            NFS_OBJ(bss_009B099C) = standoffSlot;
        }
    }

    // The fade. Below the surface and at the surface it stays at nought;
    // within eight units it rises with the distance; past that it is one.
    // `test ah,0x41` with `jne` at 0x00743F44 leaves only the greater case on
    // the rising side, and `test ah,0x5` with `jp` at 0x00743F57 sends the
    // unordered case away with it.
    ::nfs::StoreWordAt<float>(NFS_AT_INT(groundShadowFadeStorage), 0.0f);
    bool graded = false;
    if (NFS_OBJ(bss_009B099C) > Constant(NFS_LOCATION_ADDRESS(kZero))) {
        if (NFS_OBJ(bss_009B099C) < Constant(NFS_LOCATION_ADDRESS(kFadeSpan))) {
            volatile float fadeSlot = static_cast<float>(
                Wide(NFS_OBJ(bss_009B099C)) * Constant(NFS_LOCATION_ADDRESS(kFadeScale)));
            ::nfs::StoreWordAt<float>(NFS_AT_INT(groundShadowFadeStorage), fadeSlot);
            graded = true;
        }
    }
    if (!graded && NFS_OBJ(bss_009B099C) > Constant(NFS_LOCATION_ADDRESS(kFadeSpan))) {
        ::nfs::StoreWordAt<float>(NFS_AT_INT(groundShadowFadeStorage), 1.0f);
    }

    const int narrow = static_cast<int>(NFS_OBJ(publishedGameFlow, .state)) == 3 ? 1 : 0;

    // The four corners of the grid, each padded by a twentieth and each
    // shrunk when the piece is not of the fourth kind.
    const float shrink = At<int>(At<void*>(self, 0x84), 0) != 4
                             ? Constant(NFS_LOCATION_ADDRESS(kShrunk))
                             : Constant(NFS_LOCATION_ADDRESS(kOne));

    volatile float slot = static_cast<float>(
        Wide(car_render_info->field_94) * shrink * Constant(NFS_LOCATION_ADDRESS(kPad)));
    const float secondLow = slot;
    slot = static_cast<float>(Wide(car_render_info->field_a4) * shrink *
                              Constant(NFS_LOCATION_ADDRESS(kPad)));
    const float secondHigh = slot;
    slot = static_cast<float>(Wide(car_render_info->field_90) * shrink *
                              Constant(NFS_LOCATION_ADDRESS(kPad)));
    const float firstLow = slot;
    slot = static_cast<float>(Wide(car_render_info->field_a0) * shrink *
                              Constant(NFS_LOCATION_ADDRESS(kPad)));
    const float firstHigh = slot;

    // The direction the grid leans in comes from the view object the game
    // keeps a pointer to, taken through the second matrix and normalised.
    void* const view = ::nfs::render::CurrentSkyLightingState();
    float source[3];
    source[1] = At<float>(view, 0x174);
    source[0] = At<float>(view, 0x170);
    source[2] = At<float>(view, 0x178);
    volatile float spanSlot = static_cast<float>(
        (Wide(Constant(NFS_LOCATION_ADDRESS(kOne))) - At<float>(view, 0x188)) * Constant(NFS_LOCATION_ADDRESS(kHalf)));
    const float span = spanSlot;

    // The transform answers a four-vector, so the buffer is four wide.
    float aimed[4];
    ::nfs::math::eMulVector3(aimed, directionMatrix, source);
    ::nfs::Named<NormaliseFn>(&::nfs::math::NormaliseThree)(aimed, aimed);

    const long double firstLean = -(Wide(aimed[0]) * span);
    volatile float secondLeanSlot =
        static_cast<float>(-(Wide(aimed[1]) * span));
    const float secondLean = secondLeanSlot;

    volatile float driftSlot =
        static_cast<float>(__builtin_fabsl(Wide(Constant(NFS_LOCATION_ADDRESS(kStep))) * firstLean));
    const float firstDrift = driftSlot;
    driftSlot = static_cast<float>(
        __builtin_fabsl(Wide(secondLean) * Constant(NFS_LOCATION_ADDRESS(kStep))));
    const float secondDrift = driftSlot;

    // Only a lean away from the view counts; a lean towards it is dropped.
    const long double firstHeld =
        firstLean > Constant(NFS_LOCATION_ADDRESS(kZero)) ? Wide(Constant(NFS_LOCATION_ADDRESS(kZero))) : firstLean;
    const float secondHeld =
        secondLean > Constant(NFS_LOCATION_ADDRESS(kZero)) ? Constant(NFS_LOCATION_ADDRESS(kZero)) : secondLean;

    volatile float rangeSlot =
        static_cast<float>((Wide(secondHigh) - secondLow) * Constant(NFS_LOCATION_ADDRESS(kStep)));
    const float secondStep = rangeSlot;
    rangeSlot = static_cast<float>((Wide(firstHigh) - firstLow) *
                                   Constant(NFS_LOCATION_ADDRESS(kStep)));
    const float firstStep = rangeSlot;

    volatile float startSlot =
        static_cast<float>(Wide(secondHeld) + secondLow);
    const float secondStart = startSlot;
    startSlot = static_cast<float>(firstHeld + Wide(firstLow));
    const float firstStart = startSlot;

    int counts[4] = {0, 0, 0, 0};
    float grid[16][4];
    float texture[16][2];

    float secondRun = secondStart;
    float outerAxis = 0.0f;
    int vertex = 0;
    for (int outer = 4; outer != 0; --outer) {
        float firstRun = firstStart;
        float innerAxis = 0.0f;
        for (int inner = 4; inner != 0; --inner) {
            grid[vertex][0] = firstRun;
            grid[vertex][1] = secondRun;
            ::nfs::StoreWord<unsigned>(grid[vertex], 0x8, 0u);
            texture[vertex][0] = innerAxis;
            texture[vertex][1] = outerAxis;
            ::nfs::Named<::nfs::math::eMulVector3Fn>(&::nfs::math::eMulVector3)(grid[vertex], vertexMatrix,
                                            grid[vertex]);
            volatile float runSlot = static_cast<float>(
                Wide(firstRun) + firstDrift + firstStep);
            firstRun = runSlot;
            volatile float axisSlot =
                static_cast<float>(Wide(innerAxis) + Constant(NFS_LOCATION_ADDRESS(kStep)));
            innerAxis = axisSlot;
            ++vertex;
        }
        volatile float rowSlot = static_cast<float>(
            Wide(secondRun) + secondDrift + secondStep);
        secondRun = rowSlot;
        volatile float outerSlot =
            static_cast<float>(Wide(outerAxis) + Constant(NFS_LOCATION_ADDRESS(kStep)));
        outerAxis = outerSlot;
    }

    if (narrow != 0) {
        for (int index = 0; index < 16; ++index) {
            ::nfs::StoreWord<unsigned>(grid[index], 0x8, 0u);
        }
    } else if (At<void*>(self, 0x44) != nullptr) {
        ::nfs::StoreWord<float>(self, 0x7c, 1.25f);

        float direction[3];
        direction[0] = -point[1];
        direction[1] = point[2];
        direction[2] = point[0];
        ::nfs::Named<ProbeFn>(&::nfs::net::ProbeEither_789c90)(probe, At<void*>(self, 0x44), direction,
                                    nullptr);

        if ((car_render_info->field_78 & 1u) != 0u) {
            float normal[4];
            normal[0] = 0.0f;
            normal[1] = 1.0f;
            normal[2] = 0.0f;
            normal[3] = 0.0f;
            if ((At<unsigned char>(probe, 0x30) & 1u) != 0u) {
                ::nfs::Named<UprightFn>(&::nfs::world::PublishUprightNormal_402690)(probe, normal);
            } else {
                normal[2] = 0.0f;
                normal[0] = 0.0f;
                normal[1] = 1.0f;
            }
            ::nfs::Named<UnitFn>(&::nfs::math::PublishUnitVector_40feb0)(normal, normal);
            NFS_OBJ(groundShadowReference, .normalX) = normal[2];
            NFS_OBJ(groundShadowReference, .normalY) = -normal[0];
            NFS_OBJ(groundShadowReference, .normalZ) = normal[1];
        } else {
            NFS_OBJ(groundShadowReference, .normalX) = 0.0f;
            NFS_OBJ(groundShadowReference, .normalY) = 0.0f;
            NFS_OBJ(groundShadowReference, .normalZ) = 1.0f;
        }

        // The origin through the vertex matrix. What comes back is added to
        // two hundredths and put in a slot nothing reads again; the call
        // stays, the sum does not.
        float origin[4];
        origin[0] = 0.0f;
        origin[1] = 0.0f;
        origin[2] = 0.0f;
        ::nfs::Named<::nfs::math::eMulVector3Fn>(&::nfs::math::eMulVector3)(origin, vertexMatrix, origin);

        ::nfs::StoreWord<float>(self, 0x7c, 1.25f);

        unsigned flag;
        __builtin_memcpy(&flag, &outerAxis, sizeof flag);
        flag = (flag & 0xffffff00u) | 1u;

        for (int index = 0; index < 16; ++index) {
            float step[3];
            step[0] = -grid[index][1];
            step[1] = grid[index][2];
            step[2] = grid[index][0];
            ::nfs::Named<ProbeFn>(&::nfs::net::ProbeEither_789c90)(probe, At<void*>(self, 0x44), step,
                                        reinterpret_cast<void*>(flag));
            const bool touched = (car_render_info->field_78 & 1u) != 0u;
            const long double found =
                ::nfs::Named<HeightFn>(&::nfs::math::WWorldPos_HeightAtPoint)(probe, step);
            volatile float foundSlot =
                static_cast<float>(found + Constant(NFS_LOCATION_ADDRESS(kLift)));
            ::nfs::StoreWord<float>(grid[index], 0x8, foundSlot);

            if (touched && ::nfs::Named<SlabFn>(&::nfs::math::PointWithinReferenceSlab)(grid[index]) != 0) {
                flag = (flag & 0xffffff00u) | 1u;
                continue;
            }
            flag &= 0xffffff00u;
            if (At<int>(At<void*>(self, 0x84), 0) == 4) {
                ++counts[index / 4];
                ::nfs::StoreWord<unsigned>(grid[index], 0x8, 0xc2c80000u);
            } else {
                ::nfs::StoreWord<unsigned>(grid[index], 0x8,
                                           WordOf(self, 0x1178));
            }
        }
    }

    const int base = narrow != 0 ? 0x6e : 0x32;
    const long double weight =
        __builtin_fabsl(Wide(At<float>(vertexMatrix, 0x28))) *
        (Wide(Constant(NFS_LOCATION_ADDRESS(kOne))) - NFS_OBJ(groundShadowFadeStorage, .fade));
    const long double raw =
        weight * (60.0L - base) + base; // WidescreenFix car shadow opacity, 0x008A0E50.
    int alpha = ::nfs::math::IntegerConversion::ToInt32(raw + raw);
    if (alpha <= 0) {
        alpha = 0;
    } else if (alpha > 0xfe) {
        alpha = 0xfe;
    }

    void* const material = car_render_info->field_d0;
    const unsigned colour = (static_cast<unsigned>(alpha) << 24) | 0x808080u;
    if (material == nullptr || (colour & 0xff000000u) == 0u) {
        return;
    }

    int cursor = 0;
    for (int row = 0; row < 3; ++row) {
        if (counts[row + 1] + counts[row] >= 4) {
            cursor += 4;
            continue;
        }
        if (!::nfs::render::ImmediateStrip::Begin(material, 8u, pass)) {
            continue;
        }
        for (int step = 4; step != 0; --step) {
            ::nfs::Named<PositionFn>(&::nfs::world::PushThreeWords)(
                reinterpret_cast<const unsigned*>(grid[cursor]));
            ::nfs::Named<ColourFn>(&::nfs::sweep12::exAddColour)(colour);
            ::nfs::Named<PairFn>(&::nfs::sweep02::AppendEdgePair)(texture[cursor][0],
                                       texture[cursor][1]);
            ::nfs::Named<PositionFn>(&::nfs::world::PushThreeWords)(
                reinterpret_cast<const unsigned*>(grid[cursor + 4]));
            ::nfs::Named<ColourFn>(&::nfs::sweep12::exAddColour)(colour);
            ::nfs::Named<PairFn>(&::nfs::sweep02::AppendEdgePair)(texture[cursor + 4][0],
                                       texture[cursor + 4][1]);
            ++cursor;
        }
        ::nfs::CodeAt<FlushFn>(0x006cf930u)(batch);
    }
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00743ea0, nfs::world::CarRenderInfo_DrawAmbientShadow);
NFS_DIAGNOSTIC_CODE(0x00743ea0, nfs::world::CarRenderInfo_DrawAmbientShadow);
