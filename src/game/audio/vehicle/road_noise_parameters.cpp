#include "core/original.h"
#include "core/x87.h"
#include "game/audio/curves/sound_curves.h"
#include "game/audio/vehicle/road_noise_sound.h"
#include "game/audio/curves/gain_curve_tables.h"
#include "game/audio/vehicle/wheel_sound_controller.h"
#include "game/math/curves/curvegraph.h"
#include "game/math/scalar/integer_conversion.h"

namespace nfs::math {
long double NFS_THISCALL InterpolateKeyedTable(const void* self, float key);
}  // namespace nfs::math

namespace nfs::audio {
namespace {
// Preserve the exact binary32 operands of the original FMUL32 constants.
long double Operand(float value) { volatile float stored=value; return stored; }

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

long double SampleSpeedGraph(float speed) {
    // The original startup callback 0x00885B40 only stored these two fields.
    static constexpr math::CurveGraphPrefix graph{
        gainCurveStorage.roadNoiseSpeed.points, RoadNoiseSpeedKnots::KnotCount};
    return math::InterpolateKeyedTable(&graph, speed);
}

long double PairLength(float first, float second, long double ceiling) {
    long double length =
        ::nfs::SquareRoot(static_cast<long double>(second) * second +
                          static_cast<long double>(first) * first) *
        Operand(0x1.47ae14p-7f);
    const long double limit=Operand(ceiling);
    if (length > limit) {
        length = limit;
    }
    return length;
}

long double HalfSum(float head, float tail, float scale, long double ceiling) {
    long double value = (static_cast<long double>(head) + tail) * 0.5f * Operand(scale);
    const long double limit=Operand(ceiling);
    if (value > limit) {
        value = limit;
    }
    return value;
}

}  // namespace

void RoadNoiseSound::GenerateParameters() {
    auto* const roadnoise = this;
    void* const body = At<void*>(roadnoise->base.owner, 0x34);
    const float lift = At<float>(body, 0x58);
    const float along = At<float>(body, 0x50);
    const float across = At<float>(body, 0x54);

    // 0x004DAD8D through 0x004DADAB.
    const long double speedWide =
        ::nfs::SquareRoot(static_cast<long double>(along) * along +
                          static_cast<long double>(across) * across +
                          static_cast<long double>(lift) * lift) *
        0x1.1e55bp+1f;
    volatile float speedSlot = static_cast<float>(speedWide);
    const float speed = speedSlot;

    // 0x004DADB3: the curve, the CRT, and the fixed-point step at 0x004DADBE.
    const long double keyed = SampleSpeedGraph(speed);
    const int gain = (::nfs::math::IntegerConversion::ToInt32(keyed) * 0x7fff) >> 15;
    const long double weight = static_cast<long double>(gain);

    auto* pairs = roadnoise->wheels;

    // 0x004DADD2: self+0x70.
    long double first = (PairLength(pairs->middlePairTotals[0], pairs->middlePairTotals[1],
                                    0x1.333334p-3f) +
                         1.0f) *
                        weight * Operand(0x1.19999ap+0f);
    volatile float firstSlot = static_cast<float>(first);
    float firstLevel = firstSlot;

    // 0x004DAE15: self+0x74.
    long double second =
        (PairLength(pairs->endPairTotals[0], pairs->endPairTotals[1], 0x1.333334p-3f) +
         1.0f) *
        weight;
    second *= HalfSum(pairs->magnitudes[3], pairs->magnitudes[0], 0x1.99999ap-4f,
                      0x1.99999ap-4f) +
              1.0f;
    volatile float secondSlot = static_cast<float>(second);
    float secondLevel = secondSlot;

    // 0x004DAE81 reads the register, 0x004DAE9A the word.
    if (second > 32000.0f) {
        secondLevel = 32000.0f;
    }
    if (firstLevel > 32000.0f) {
        firstLevel = 32000.0f;
    }

    // 0x004DAEAF: the same rounded speed, a second time.
    const float settled = sound_curves::RoadNoiseGain().Sample(
        __builtin_bit_cast(unsigned, speed));

    pairs = roadnoise->wheels;

    // 0x004DAEC1: self+0x7C.
    long double third =
        settled *
        (PairLength(pairs->endPairTotals[0], pairs->endPairTotals[1], 0x1.99999ap-3f) + 1.0f);
    third *= HalfSum(pairs->magnitudes[3], pairs->magnitudes[0], 0x1.333334p-3f,
                     0x1.333334p-3f) +
             1.0f;
    volatile float thirdSlot = static_cast<float>(third);
    float thirdLevel = thirdSlot;
    if (third > 6000.0f) {
        thirdLevel = 6000.0f;
    }

    // 0x004DAF42: self+0x78, and this one is never stored.
    long double fourth =
        (PairLength(pairs->middlePairTotals[0], pairs->middlePairTotals[1], 0x1.99999ap-3f) + 1.0f) *
        settled;
    fourth *= HalfSum(pairs->magnitudes[2], pairs->magnitudes[1], 0x1.333334p-3f,
                      0x1.333334p-3f) +
              1.0f;
    if (fourth > 6000.0f) {
        fourth = 6000.0f;
    }

    roadnoise->endLevel = ::nfs::math::IntegerConversion::ToInt32(secondLevel);
    roadnoise->middleLevel = ::nfs::math::IntegerConversion::ToInt32(firstLevel);
    roadnoise->endRate = ::nfs::math::IntegerConversion::ToInt32(thirdLevel);
    roadnoise->middleRate = ::nfs::math::IntegerConversion::ToInt32(fourth);
}

}  // namespace nfs::audio

