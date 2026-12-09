#include "game/world/streaming/track_streaming_zone.h"
#include "game/math/calculation.h"
#include "game/math/native_transcendentals.h"
#include "game/math/vectors/vector_arithmetic.h"
#include "game/math/vectors/vector_middle.h"
#include <cmath>
#include <cstring>
namespace nfs::world {
namespace {
template <class T> T Read(const void* data, unsigned offset) {
    T value;
    std::memcpy(&value, static_cast<const char*>(data) + offset, sizeof value);
    return value;
}
template <class Real> float Narrow(Real value) {
    volatile float stored = value;
    return stored;
}
// 722980 keeps the second run and all rises wide, but parks first run,
// across and reciprocal in binary32 before the two closed-interval tests.
template <class Real>
bool Crossing(const float* first, const float* end, const float* second, const float* finish) {
    const float run = Narrow(Real(end[0]) - Real(first[0]));
    const Real secondRun = Real(finish[0]) - Real(second[0]);
    const Real rise = Real(end[1]) - Real(first[1]), secondRise = Real(finish[1]) - Real(second[1]);
    const Real startRise = Real(first[1]) - Real(second[1]);
    const Real determinant = secondRise * Real(run) - rise * secondRun;
    if (determinant == 0)
        return false;
    const float across = Narrow(Real(first[0]) - Real(second[0]));
    const float inverse = Narrow(Real(1) / determinant);
    const Real along = (secondRun * startRise - secondRise * Real(across)) * Real(inverse);
    if (along < 0 || along > 1)
        return false;
    const Real other = (startRise * Real(run) - rise * Real(across)) * Real(inverse);
    return !(other < 0 || other > 1);
}
template <class Real> short Predict(const StreamingZoneSource& source, TrackStreamingMotion& motion) {
    const Real x = motion.velocity[0], y = motion.velocity[1];
    const float length = Narrow(static_cast<Real>(::nfs::SquareRoot(y * y + x * x)));
    bool accepted = false;
    int answer = 0;
    float probe[2];
    const void* previous = nullptr;
    for (;;) {
        const void* entry = source.nextCandidate(source.context, motion.position, previous);
        if (!entry)
            break;
        previous = entry;
        const float height = Read<float>(entry, 0x14);
        if (height > 0 && motion.position[2] < height)
            continue;
        if (height < 0 && std::abs(Real(height)) < Real(motion.position[2]))
            continue;
        if (length > source.motionSpeedLimit(source.context)) {
            std::memcpy(probe, motion.position, sizeof probe);
        } else {
            float scale = 1.5f;
            if (Real(length) * Real(1.5f) > Real(100))
                scale = Narrow(Real(100) / Real(length));
            math::MultiplyAdd2IntoFirst(probe, motion.position, motion.velocity, scale);
        }
        short label;
        if (!source.findLabel(source.context, probe, &label))
            continue;
        for (unsigned slot = 0; slot < 4; ++slot) {
            const int wanted = Read<int>(entry, 0x30 + slot * 4);
            if (!wanted)
                break;
            if (label == wanted) {
                answer = label;
                accepted = true;
                break;
            }
        }
    }
    if (accepted && !math::ComponentsWithinTolerance2(probe, motion.position, 0.0010000000474974513f)) {
        const int count = source.barrierCount(source.context);
        if (count > 0) {
            const float* row = source.barriers(source.context);
            for (int left = count; left; --left, row += 4) {
                if (Crossing<Real>(row, row + 2, motion.position, probe)) {
                    accepted = false;
                    answer = 0;
                }
            }
        }
    }
    if (!accepted) {
        short fallback;
        if (source.findLabel(source.context, motion.position, &fallback))
            return fallback;
    }
    return static_cast<short>(answer);
}
} // namespace
short PredictStreamingZone(const StreamingZoneSource& source, TrackStreamingMotion& motion) {
    return math::WithPrecision([&]<class Real>() { return Predict<Real>(source, motion); });
}
} // namespace nfs::world
