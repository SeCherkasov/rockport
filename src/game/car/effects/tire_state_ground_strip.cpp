#include "game/world/effects/skid_maker.h"
#include "game/car/legacy/tirestate.h"
#include "core/hook.h"

namespace nfs::math {
void bRotateVector(float*, const float*, const float*);
using bRotateVectorFn = void(float*, const float*, const float*);
long double NFS_THISCALL WWorldPos_HeightAtPoint(void*, const float*);
void NormaliseThree(float*, const float*);
void NormaliseThreeScaled(float*, const float*, float);
}
namespace nfs::sweep06 { void Shuffle_45ecf0(void*, void*, void*); }

namespace nfs::car {
namespace {
using MultiplyFn = void(void*, void*, void*);
using NormaliseFn = void(float*, const float*);
using NormaliseScaledFn = void(float*, const float*, float);
// The second height stays in ST0 until the two height expressions finish.
using HeightFn = long double NFS_THISCALL(void*, const float*);
}  // namespace

// Existing F32 scratch stages only: matrix composition and across/axis setup.
void TireState::BuildStripPlacement(float* placement, float* across, float* axis,
                                  const float* heading, void* first, void* second) {
    ::nfs::Named<MultiplyFn>(&::nfs::sweep06::Shuffle_45ecf0)(placement, second, first);

    across[0] = -heading[1];
    across[1] = heading[0];
    across[2] = 0.0f;
    ::nfs::Named<NormaliseFn>(&::nfs::math::NormaliseThree)(across, across);

    float upright[3];
    upright[0] = 0.0f;
    upright[1] = 1.0f;
    upright[2] = 0.0f;
    ::nfs::Named<::nfs::math::bRotateVectorFn>(&::nfs::math::bRotateVector)(axis, placement, upright);
}

// Original745580: ECX=TireState, five stack words, void, RET14. Refusal
// includes unordered strength/width and releases the strip emitter. Keep the
// complete wide slope/intensity chain here: rawStored chooses the floor and
// later intensity; raw stays wide for scalar. Product is stored before its
// wide threshold comparison, as in the original source.
__attribute__((force_align_arg_pointer))
void NFS_THISCALL TireState::EmitGroundStrip(TireState* self, float strength,
                                         const float* heading, void* first,
                                         void* second, float width) {
    auto* const tireState = self;
    if ((tireState->field_50 & 1u) == 0 || !(strength > 0.3f) ||
        !(width > 0.0f)) {
        ::nfs::world::SkidMaker::StopSkid(&tireState->field_5c);
        return;
    }

    float placement[16];
    float across[3];
    float axis[3];
    BuildStripPlacement(placement, across, axis, heading, first, second);
    const long double dot =
        (static_cast<long double>(axis[2]) * across[2] +
         static_cast<long double>(axis[1]) * across[1]) +
        static_cast<long double>(axis[0]) * across[0];
    const long double raw = __builtin_fabsl(dot);
    const float rawStored = static_cast<float>(raw);
    const long double floored = (rawStored < 0.5f) ? 0.5L : raw;
    const float scalar = static_cast<float>(floored * width * 0.5f);

    ::nfs::Named<NormaliseScaledFn>(&::nfs::math::NormaliseThreeScaled)(across, across, scalar);

    // The translation row of the placement matrix.
    const float originX = placement[12];
    const float originY = placement[13];
    const float originZ = placement[14];

    const long double sumX = static_cast<long double>(originX) + across[0];
    const long double sumY = static_cast<long double>(originY) + across[1];
    const long double sumZ = static_cast<long double>(originZ) + across[2];
    const float diffX = static_cast<float>(static_cast<long double>(originX) -
                                           across[0]);
    const float diffY = static_cast<float>(static_cast<long double>(originY) -
                                           across[1]);
    const float diffZ = static_cast<float>(static_cast<long double>(originZ) -
                                           across[2]);

    float nearEnd[3];
    nearEnd[0] = static_cast<float>(-sumY);
    nearEnd[1] = static_cast<float>(sumZ);
    nearEnd[2] = static_cast<float>(sumX);

    float farEnd[3];
    farEnd[0] = -diffY;
    farEnd[1] = diffZ;
    farEnd[2] = diffX;

    void* const ground = &tireState->field_20;
    const float nearHeight =
        static_cast<float>(::nfs::Named<HeightFn>(&::nfs::math::WWorldPos_HeightAtPoint)(ground,
                                                                nearEnd));
    const long double farHeight =
        ::nfs::Named<HeightFn>(&::nfs::math::WWorldPos_HeightAtPoint)(ground, farEnd);

    float centre[3];
    centre[0] = originX;
    centre[1] = originY;
    centre[2] = static_cast<float>(
        (static_cast<long double>(nearHeight) + farHeight) * 0.5f);

    across[2] = static_cast<float>(static_cast<long double>(nearHeight) * 0.5f -
                                   farHeight * 0.5f);
    ::nfs::Named<NormaliseScaledFn>(&::nfs::math::NormaliseThreeScaled)(across, across, scalar);

    // Built from the raw |dot|, not the floored one -- see the comment above.
    const long double product = static_cast<long double>(rawStored) * strength;
    float ratio = static_cast<float>(product);
    if (product < 0.3f) {
        ratio = 0.3f;
    }

    ::nfs::world::SkidMaker::MakeSkid(
        reinterpret_cast<::nfs::world::SkidMaker*>(&tireState->field_5c),
        0, centre, across, 1, ratio);
}

}  // namespace nfs::car

NFS_BIND_CODE(0x00745580, nfs::car::TireState::EmitGroundStrip);
NFS_DIAGNOSTIC_CODE(0x00745580, nfs::car::TireState::EmitGroundStrip);
