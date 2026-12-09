#include <bit>

#include "game/anim/sequences/cyclic_pose_pair.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/geometry/legacy_geometry.h"
#include "game/math/quaternions/quaternion_math.h"
#include "game/math/vectors/vector_planar_turn.h"

namespace nfs::anim {
namespace {
NativeCyclicTrack& Track(const SpanEntry* entry) {
    return *static_cast<NativeCyclicTrack*>(entry->track);
}
float Quiet(float value) {
    volatile math::Calculation wide = value;
    return wide;
}
void Endpoint(NativeCyclicTrack& track, bool end, float* output) {
    unsigned first = 0, second = 0;
    if (end) {
        const unsigned secondCount = track.keyCount(track.owner, 1);
        const unsigned firstCount = track.keyCount(track.owner, 0);
        volatile float secondPhase = int(secondCount - 1u);
        volatile float firstPhase = int(firstCount - 1u);
        first = std::bit_cast<unsigned>(float(firstPhase));
        second = std::bit_cast<unsigned>(float(secondPhase));
    }
    track.rotation(track.owner, first, second, output);
}
void Facing(CyclicPosePair& self, bool end, float* output) {
    float first[4], second[4], blended[4];
    Endpoint(Track(self.cursor.nearer), end, first);
    Endpoint(Track(self.cursor.further), end, second);
    math::BlendFourAndNormalize(self.cursor.fraction, first, second, blended);
    first[0] = 0;
    first[1] = 1;
    first[2] = 0;
    first[3] = 1;
    math::TurnPointByQuaternion(blended, first, second);
    const float x = Quiet(second[0]);
    const unsigned z = std::bit_cast<unsigned>(second[2]);
    output[0] = x;
    reinterpret_cast<unsigned*>(output)[1] = z;
}
}  // namespace
void CyclicPosePair::StartFacing(float* output) { Facing(*this, false, output); }
void CyclicPosePair::EndFacing(float* output) { Facing(*this, true, output); }
void CyclicPosePair::StepFacing(unsigned span) {
    if (!facingInitialized) {
        facingSpan = 0xffffffffu;
        rootRotation[0] = 0;
        rootRotation[1] = 0;
        rootRotation[2] = 0;
        rootRotation[3] = 1;
        facingInitialized = 1;
        return;
    }
    if (facingSpan == span) return;
    float start[2], end[2], turn[4], product[4];
    StartFacing(start);
    EndFacing(end);
    math::PublishPlanarTurnOwned(start, end, turn);
    if (facingSpan - 1u == span) {
        math::WithPrecision([&]<class Real> { turn[1] = Real(turn[1]) * -1.f; });
    }
    math::MultiplyQuaternions(rootRotation, turn, product);
    rootRotation[0] = product[0];
    rootRotation[1] = product[1];
    rootRotation[2] = product[2];
    const unsigned counter = facingTraceCounter;
    rootRotation[3] = product[3];
    facingSpan = span;
    facingTraceCounter = counter + 1;
}
bool CyclicPosePair::SamplePhases(float first, float second, void* pose) {
    volatile unsigned word = std::bit_cast<unsigned>(second);
    return (SamplePhasePacket(first, word, pose) & 255u) != 0;
}
unsigned CyclicPosePair::SamplePhasePacket(float first, const volatile unsigned& second,
                                           void* pose) {
    SkeletonPoseView* const firstSkeleton = skeleton;
    SkeletonPose::GetStillPoseView(*firstSkeleton, pose, nullptr);
    auto& firstTrack = Track(cursor.nearer);
    const unsigned reply = firstTrack.sample(
        firstTrack.owner, std::bit_cast<unsigned>(first), pose, nullptr);
    if (!(reply & 255)) return reply;
    if (cursor.fraction != 0) {
        void* const scratch = secondScratch;
        SkeletonPose::GetStillPoseView(*skeleton, scratch, nullptr);
        auto& secondTrack = Track(cursor.further);
        const unsigned secondReply =
            secondTrack.sample(secondTrack.owner, second, scratch, nullptr);
        if (!(secondReply & 255)) return secondReply;
        const float weight = cursor.fraction;
        SkeletonPoseView* const currentSkeleton = skeleton;
        BlendTrackQuaternionAndTail(currentSkeleton->count, weight, pose, scratch, pose,
                                    nullptr);
    }
    return 1;
}
void CyclicPosePair::TurnRoot(void* pose) {
    auto* root = reinterpret_cast<float*>(static_cast<unsigned char*>(pose) + 0x10);
    unsigned product[4];
    math::MultiplyQuaternions(root, rootRotation, reinterpret_cast<float*>(product));
    auto* output = reinterpret_cast<volatile unsigned*>(root);
    const unsigned x = product[0], y = product[1], z = product[2];
    output[0] = x;
    const unsigned w = product[3];
    output[1] = y;
    output[2] = z;
    output[3] = w;
}
unsigned CyclicPosePair::Sample(unsigned timeWord, void* pose) {
    return math::WithPrecision([&]<class Real>() -> unsigned {
        cursor.time = std::bit_cast<float>(timeWord);
        if (!cursor.nearer) SeekTableSpan(cursor, 0);
        volatile float local =
            Real(std::bit_cast<float>(timeWord)) + cursor.localTimeOffset;
        volatile float period = Real(2) / cursor.rate;
        const int spans = WrapCountBetween(local, 0, period);
        volatile float firstHigh = Real(cursor.firstReciprocal) + cursor.firstReciprocal;
        volatile float firstPhase = (Real(local) * cursor.rate) * cursor.firstReciprocal;
        const math::Calculation firstWrapped = WideWrapBetween(firstPhase, 0, firstHigh);
        volatile float first =
            math::RoundCalculation<Real>(firstWrapped - std::bit_cast<float>(cursor.firstCount));
        volatile float secondHigh =
            Real(cursor.secondReciprocal) + cursor.secondReciprocal;
        volatile float secondPhase =
            (Real(local) * cursor.rate) * cursor.secondReciprocal;
        const math::Calculation secondWrapped =
            WideWrapBetween(secondPhase, 0, secondHigh);
        volatile float second =
            math::RoundCalculation<Real>(secondWrapped - std::bit_cast<float>(cursor.secondCount));
        const volatile unsigned secondWord = std::bit_cast<unsigned>(float(second));
        const unsigned reply = SamplePhasePacket(first, secondWord, pose);
        if (!(reply & 255u)) return reply;
        StepFacing(unsigned(spans));
        TurnRoot(pose);
        auto* root =
            reinterpret_cast<const unsigned*>(static_cast<unsigned char*>(pose) + 0x10);
        return (root[1] & 0xffffff00u) | 1u;
    });
}
}  // namespace nfs::anim
