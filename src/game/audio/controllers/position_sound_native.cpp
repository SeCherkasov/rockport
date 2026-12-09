#if defined(__x86_64__)
#include "game/audio/controllers/position_sound_native.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/native_transcendentals.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/math/scalar/fixedangle.h"
#include "game/math/geometry/legacy_geometry.h"
#include "game/math/vectors/vector_arithmetic.h"
#include "game/math/vectors/vector_small.h"
#include <bit>
namespace nfs::audio {
namespace {
const float* Planar(const ListenerPlanarPosition& value) { return &value.x; }
void Unavailable(ObjectPositionSoundController& self) {
    self.output[3] = 0; self.output[1] = ~0u;
    self.output[2] = 0; self.output[0] = ~0u;
}
void Finish(ObjectPositionSoundController& self) {
    if (!self.controlSource) { self.output[5] = 0; self.output[6] = 0; self.output[10] = 0; }
}
void Select(ObjectPositionSoundController& self, PositionSoundEnvironment& env,
            const ListenerPlanarPosition* reference, const ListenerPlanarPosition* axis) {
    env.scratch.reference = Planar(reference[self.segment]);
    env.scratch.axis = Planar(axis[self.segment]);
}
void Heading(PositionSoundScratch& scratch) {
    math::WithPrecision([&]<class Real> {
        auto R = [](math::Calculation x) { return math::RoundCalculation<Real>(x); };
        auto* reference = scratch.reference;
        float delta[2] = {math::StoreCalculation32(R(math::Calculation(scratch.point[0]) - reference[0])),
                          math::StoreCalculation32(R(math::Calculation(scratch.point[1]) - reference[1]))};
        float direction[2] = {};
        math::NormalisePlanar(direction, delta);
        auto* axis = scratch.axis;
        const float along = math::StoreCalculation32(R(R(math::Calculation(direction[0]) * axis[0]) + R(math::Calculation(direction[1]) * axis[1])));
        const unsigned low = (0x4000 - math::ArcSine_45dd10(along)) & 0xffff;
        scratch.heading = (scratch.heading & 0xffff0000u) | low;
        axis = scratch.axis;
        const auto across = R(R(math::Calculation(direction[0]) * axis[1]) - R(math::Calculation(direction[1]) * axis[0]));
        if (across < 0) scratch.heading = (scratch.heading & 0xffff0000u) | ((0xffff - scratch.heading) & 0xffff);
    });
}
}
void ObjectPositionSoundController::UpdateDistances(PositionSoundEnvironment& env) {
    if (!env.services.HasLiveEntry(segment) || !position) { Unavailable(*this); return; }
    env.scratch.point[0] = position[0];
    const float y = position[1];
    const unsigned mode = env.mode;
    env.scratch.point[1] = y;
    if (mode > 3) { Finish(*this); return; }
    if (mode <= 1) {
        Select(*this, env, mode == 0 ? env.projections.points : env.references.pointCopies,
               mode == 0 ? env.references.directionCopies : env.projections.flatDirections);
        Heading(env.scratch);
        output[3] = env.scratch.heading & 0xffff;
        math::WithPrecision([&]<class Real> { output[1] = math::IntegerConversion::ToInt32(math::RoundCalculation<Real>(math::Distance2(env.scratch.point, env.scratch.reference) * 100.0f)); });
        Select(*this, env, env.carPositions, env.references.flatCarPlaces);
    } else Select(*this, env, env.references.carDeltas, env.projections.flatDirections);
    Heading(env.scratch);
    output[2] = env.scratch.heading & 0xffff;
    math::WithPrecision([&]<class Real> { output[0] = math::IntegerConversion::ToInt32(math::RoundCalculation<Real>(math::Distance2(env.scratch.point, env.scratch.reference) * 100.0f)); });
    Finish(*this);
}
void ObjectPositionSoundController::UpdateDoppler(PositionSoundEnvironment& env) {
    const unsigned mask = env.requestedMask;
    if ((mask & 0x3b) || (mask & 0x34800) || !referencePosition) return;
    math::WithPrecision([&]<class Real> {
        auto R = [](math::Calculation x) { return math::RoundCalculation<Real>(x); };
        auto* reference = referencePosition;
        const unsigned row = segment;
        auto* heldPosition = position;
        float first[3], second[3];
        for (unsigned i = 0; i != 3; ++i) first[i] = math::StoreCalculation32(R(math::Calculation(reference[i]) - env.firstAuxiliary[row][i]));
        for (unsigned i = 0; i != 3; ++i) second[i] = math::StoreCalculation32(R(math::Calculation(reference[i]) - env.secondAuxiliary[row][i]));
        previousFirstDistance = firstDistance;
        firstDistance = math::StoreCalculation32(math::Distance3(env.firstMarkers[row], heldPosition));
        const unsigned secondRow = segment;
        auto* freshPosition = position;
        previousSecondDistance = secondDistance;
        const auto& marker = env.vectors.points[secondRow];
        const float secondMarker[3] = {std::bit_cast<float>(marker.xBits), marker.y, marker.z};
        const auto secondDistanceWide = math::Distance3(secondMarker, freshPosition);
        secondDistance = math::StoreCalculation32(secondDistanceWide);
        previousFirstLength = firstLength;
        previousSecondLength = secondLength;
        const auto firstWide = R(nfs::SquareRoot(R(R(R(math::Calculation(first[1])*first[1]) + R(math::Calculation(first[2])*first[2])) + R(math::Calculation(first[0])*first[0]))));
        firstLength = math::StoreCalculation32(firstWide);
        const float secondRounded = math::StoreCalculation32(R(nfs::SquareRoot(R(R(R(math::Calculation(second[2])*second[2]) + R(math::Calculation(second[1])*second[1])) + R(math::Calculation(second[0])*second[0])))));
        secondLength = secondRounded;
        if (previousFirstDistance > firstDistance) firstLength = math::StoreCalculation32(-firstWide);
        if (secondDistanceWide < previousSecondDistance) secondLength = -secondRounded;
        if ((previousFirstLength < 0 && firstLength > 0) || (previousFirstLength > 0 && firstLength < 0)) output[15] |= 0x80000000u;
        if ((previousSecondLength < 0 && secondLength > 0) || (previousSecondLength > 0 && secondLength < 0)) output[15] |= 0x40000000u;
        output[13] = math::IntegerConversion::ToInt32(R(math::Calculation(firstLength) * 100.0f));
        output[14] = math::IntegerConversion::ToInt32(R(math::Calculation(secondLength) * 100.0f));
    });
}
void ObjectPositionSoundController::Update(PositionSoundEnvironment& env, const volatile unsigned& elapsedWord) {
    if (!position) { Unavailable(*this); output[15] &= ~1u; return; }
    output[15] |= 1u;
    output[11] = segment;
    unsigned listenerTag = 0;
    SelectNearer(env, listenerTag);
    const unsigned heldElapsed = elapsedWord;
    (void)heldElapsed;
    (void)segment;
    UpdateDoppler(env);
}
void ObjectPositionSoundController::SelectNearer(PositionSoundEnvironment& env, volatile unsigned& tagWord) {
    if (!position) return;
    segment = tagWord;
    if (env.secondaryListener == 0) { env.mode = 0; segment = 0; }
    else {
        env.mode = 1;
        math::WithPrecision([&]<class Real> {
            auto R = [](math::Calculation x) { return math::RoundCalculation<Real>(x); };
            auto* place = position;
            const float x = place[0], y = place[1];
            const float nearX = math::StoreCalculation32(R(math::Calculation(x) - env.carPositions[0].x));
            const float nearY = math::StoreCalculation32(R(math::Calculation(y) - env.carPositions[0].y));
            tagWord = std::bit_cast<unsigned>(nearY);
            const float farX = math::StoreCalculation32(R(math::Calculation(x) - env.carPositions[1].x));
            const auto farY = R(math::Calculation(y) - env.carPositions[1].y);
            const auto near = R(nfs::SquareRoot(R(R(math::Calculation(nearY)*nearY) + R(math::Calculation(nearX)*nearX))));
            const auto far = R(nfs::SquareRoot(R(R(farY*farY) + R(math::Calculation(farX)*farX))));
            segment = far > near ? 0 : 1;
        });
    }
    UpdateDistances(env);
}
} // namespace nfs::audio

#endif
