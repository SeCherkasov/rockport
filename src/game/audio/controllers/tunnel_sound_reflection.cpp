#include "core/original_data/shared/shared_float_operands.h"
#include "game/audio/controllers/tunnel_sound_detail.h"
#include "core/original_data/shared/objects.h"
#include "game/audio/original_data/objects.h"
#include "game/math/scalar/integer_conversion.h"
namespace nfs::audio { long double GainFromHundredthsDb_4e4270(int); }

namespace nfs::audio {
using namespace tunneldetail;
namespace {
constexpr auto kStep = NFS_DATA_LOCATION(sharedFloatQuarter);
constexpr auto kScale = NFS_DATA_LOCATION(rdata_008969BC);
constexpr int kFloor = -10000;

inline int ClampFloor(int value) {
    if (value <= kFloor) {
        return kFloor;
    }
    if (value > 0) {
        return 0;
    }
    return value;
}

inline int ClampWord(int value) {
    if (value <= 0) {
        return 0;
    }
    if (value > 0x7fff) {
        return 0x7fff;
    }
    return value;
}

inline long double Approach(float standing, float wanted, float step) {
    const long double above =
        static_cast<long double>(standing) + static_cast<long double>(step);
    if (static_cast<long double>(wanted) > above) {
        return above;
    }
    const long double below =
        static_cast<long double>(standing) - static_cast<long double>(step);
    if (static_cast<long double>(wanted) < below) {
        return below;
    }
    return static_cast<long double>(wanted);
}

}
// 0x004beb40: stored floats and wide truncation operands stay separate.
void TunnelSoundController::UpdateReflection(unsigned stepWord) {

    transitionEvent = 0;
    transition.Advance(stepWord);

    if (transitionRequested != 0) {
        if (transition.complete != 0 &&
            wasInterpolating == 0) {
            if (announceTransition != 0) {
                transitionEvent = 1;
            }

            const int index = requestedReverbType;
            transitionPending = 1;
            transitionRequested = 0;
            reverbType = index;
            transition.Initialize(0, 0x3f800000u, ReverbPreset(static_cast<unsigned>(index)).reflectionDuration, 0);

            const float pending = reverbShift;
            StoreBits(currentLevels[0], LoadBits(targetLevels[0]));
            StoreBits(currentLevels[3], LoadBits(targetLevels[3]));
            StoreBits(currentLevels[1], LoadBits(targetLevels[2]));
            StoreBits(currentLevels[2], LoadBits(targetLevels[1]));

            const int shift = ::nfs::math::IntegerConversion::ToInt32FromFloat(static_cast<float>(pending));
            const int held = reverbType;

            const int first = ClampFloor(ReverbPreset(static_cast<unsigned>(held)).firstLevel + shift);
            const int third = ClampFloor(ReverbPreset(static_cast<unsigned>(held)).secondLevel + shift);

            targetLevels[0] = static_cast<float>(
                GainFromHundredthsDb_4e4270(first));
            targetLevels[1] = static_cast<float>(
                GainFromHundredthsDb_4e4270(third));
            targetLevels[2] =
                static_cast<float>(GainFromHundredthsDb_4e4270(
                    ReverbPreset(static_cast<unsigned>(reverbType)).firstUnshiftedLevel));
            targetLevels[3] =
                static_cast<float>(GainFromHundredthsDb_4e4270(
                    ReverbPreset(static_cast<unsigned>(reverbType)).secondUnshiftedLevel));
        }
    } else if (transitionPending != 0 &&
               transition.complete != 0) {
        StoreBits(currentLevels[0], LoadBits(targetLevels[0]));
        transitionPending = 0;
        StoreBits(currentLevels[1], LoadBits(targetLevels[2]));
        StoreBits(currentLevels[2], LoadBits(targetLevels[1]));
        StoreBits(currentLevels[3], LoadBits(targetLevels[3]));
    }

    int firstOut;
    int secondOut;
    int thirdOut;
    int fourthOut;

    if (transitionRequested == 0 &&
        transitionPending == 0) {
        const float step = Global<float>(NFS_LOCATION_ADDRESS(kStep));
        const long double one =
            Approach(currentLevels[0], targetLevels[0], step);
        currentLevels[0] = static_cast<float>(one);
        const long double two =
            Approach(currentLevels[1], targetLevels[2], step);
        currentLevels[1] = static_cast<float>(two);
        const long double three =
            Approach(currentLevels[2], targetLevels[1], step);
        currentLevels[2] = static_cast<float>(three);
        const long double four =
            Approach(currentLevels[3], targetLevels[3], step);
        currentLevels[3] = static_cast<float>(four);

        const long double scale = Global<float>(NFS_LOCATION_ADDRESS(kScale));
        firstOut = ::nfs::math::IntegerConversion::ToInt32(one * scale);
        secondOut = ::nfs::math::IntegerConversion::ToInt32(two * scale);
        thirdOut = ::nfs::math::IntegerConversion::ToInt32(three * scale);
        fourthOut = ::nfs::math::IntegerConversion::ToInt32(four * scale);
    } else {
        const long double share = transition.value;
        const long double scale = Global<float>(NFS_LOCATION_ADDRESS(kScale));

        const long double one =
            (static_cast<long double>(targetLevels[0]) -
             static_cast<long double>(currentLevels[0])) *
                share +
            static_cast<long double>(currentLevels[0]);
        firstOut = ::nfs::math::IntegerConversion::ToInt32(one * scale);

        const long double two =
            (static_cast<long double>(targetLevels[2]) -
             static_cast<long double>(currentLevels[1])) *
                share +
            static_cast<long double>(currentLevels[1]);
        secondOut = ::nfs::math::IntegerConversion::ToInt32(two * scale);

        const long double three =
            (static_cast<long double>(targetLevels[1]) -
             static_cast<long double>(currentLevels[2])) *
                share +
            static_cast<long double>(currentLevels[2]);
        thirdOut = ::nfs::math::IntegerConversion::ToInt32(three * scale);

        const long double four =
            (static_cast<long double>(targetLevels[3]) -
             static_cast<long double>(currentLevels[3])) *
                share +
            static_cast<long double>(currentLevels[3]);
        fourthOut = ::nfs::math::IntegerConversion::ToInt32(four * scale);
    }

    scaledLevels[0] = firstOut;
    scaledLevels[1] = secondOut;
    scaledLevels[2] = thirdOut;
    scaledLevels[3] = fourthOut;

    if (ditherPhase != 0) {
        const int bumped = scaledLevels[2] + 1;
        scaledLevels[2] = bumped;
        scaledLevels[2] = ClampWord(bumped);

        const int raised = scaledLevels[0] + 1;
        scaledLevels[0] = raised;
        scaledLevels[0] = ClampWord(raised);
        ditherPhase = 0;
    } else {
        ditherPhase = 1;
    }

    wasInterpolating =
        (transition.complete == 0) ? 1u : 0u;
}

}  // namespace nfs::audio
