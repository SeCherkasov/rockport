#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/mid_rdata_numeric_operands.h"
#include "game/car/suspension/suspension_spline_steering.h"
#include <bit>
#include "game/math/calculation.h"
#include "game/math/native_transcendentals.h"
#if defined(__i386__)
#include "core/x87.h"
#include "core/original_data/shared/objects.h"
#endif

namespace nfs::math {
math::Calculation TableAngleScrubbed(float first, float second);
void TransformVector_401670(const void*, const void*, void*);
}

namespace nfs::car {
namespace {
// The steering operation observes this prefix; the remaining suspension state
// and the lifetimes of its wheel/body interfaces are unchanged.
#if defined(__i386__)
struct __attribute__((may_alias)) SteeringStorage {
    unsigned char unk_00[0xe8];
    ChassisStateScalar bound;
    ChassisStateScalar currentTurn;
    ChassisStateScalar previousTurn;
    ChassisStateScalar previousWeight;
};
#else
struct SteeringStorage{ChassisStateScalar& bound;ChassisStateScalar& currentTurn;ChassisStateScalar& previousTurn;ChassisStateScalar& previousWeight;};
#endif
struct __attribute__((may_alias)) VectorWords { volatile unsigned word[3]; };
#if defined(__i386__)
static_assert(offsetof(SteeringStorage, bound) == 0xe8);
static_assert(offsetof(SteeringStorage, currentTurn) == 0xec);
static_assert(offsetof(SteeringStorage, previousTurn) == 0xf0);
static_assert(offsetof(SteeringStorage, previousWeight) == 0xf4);
static_assert(sizeof(SteeringStorage) == 0xf8);

#endif
#if defined(__i386__)
float ImageFloat(unsigned address) {
    return *reinterpret_cast<volatile float*>(address);
}
 #endif
float Zero(){return 0;}
float One(){return 1;}
float Narrow(math::Calculation value) {
    volatile float rounded = static_cast<float>(value);
    return rounded;
}

template<class Real> Real MeasureTurn(ChassisState& source,
                        SuspensionSteeringArguments& arguments) {
    Real turn = Zero();
    if (source.speed.value > One()) {
        Real magnitude = source.dampingAxisX.value[2];
        if (magnitude < Zero()) magnitude = -magnitude;
        const unsigned first = source.dampingAxisX.bits[0];
        arguments.first.value = Narrow(magnitude);
        const unsigned second = arguments.first.bits;
        turn = ::nfs::math::TableAngleScrubbed(std::bit_cast<float>(first),
                                               std::bit_cast<float>(second));
        if (source.dampingAxisX.value[2] < Zero()) turn = -turn;
    }
    return turn;
}

template<class Real> Real BlendAndClamp(SteeringStorage& steering, ChassisState& source,
                          SuspensionSteeringArguments& arguments,
                          Real turn) {
    const auto Wide=[](float value)->Real{return value;};
    Real damping = Wide(source.dampingAxisX.value[2]) *
        std::bit_cast<float>(0x3ca3d70au);
    if (damping < Zero()) damping = -damping;
    damping *= std::bit_cast<float>(0x3f4ccccdu);
    // The upper snapshot precedes the first current-turn publication; the
    // lower bound is a new read after it. The original formal may alias either.
    const unsigned upper = steering.bound.bits;
    arguments.first.bits = upper;
    damping = Wide(One()) - damping;
    Real value = turn * damping;
    const Real currentWeight = Wide(One()) - steering.previousWeight.value;
    value *= currentWeight;
    Real previous = steering.previousTurn.value;
    previous *= steering.previousWeight.value;
    value += previous;
    steering.currentTurn.value = Narrow(value);
    const float lower = Narrow(-Wide(steering.bound.value));
    const float compareUpper = arguments.first.value;
    if (!(value < compareUpper)) value = arguments.first.value;
    if (Wide(lower) > value) value = lower;
    steering.currentTurn.value = Narrow(value);
    return value;
}
} // namespace

void SuspensionSpline::BuildSteeringDirections(
    SuspensionSteeringArguments& arguments) {
    math::WithPrecision([&]<class Real>(){
    const auto Wide=[](float value)->Real{return value;};
    ChassisState* const source = arguments.first.source;
#if defined(__i386__)
    auto& steering = reinterpret_cast<SteeringStorage&>(*this);
#else
    SteeringStorage steering{steeringBound,currentTurn,previousTurn,previousWeight};
#endif
    const Real turn = MeasureTurn<Real>(*source, arguments);
    const Real value = BlendAndClamp<Real>(steering, *source, arguments, turn);
    float* const scratch = arguments.scratch;
    auto& words = *reinterpret_cast<VectorWords*>(scratch);
    // Native69195A..69196E publishes Y, cosine Z, then sine X; the two
    // products read the image constant separately and keep the clamped width.
    const Real cosineAngle =
        Wide(std::bit_cast<float>(0x40c90fdbu)) * value;
    auto* const samples = reinterpret_cast<ChassisStateScalar*>(scratch);
    samples[1].bits = 0u;
    samples[2].value = Narrow(::nfs::Cosine(cosineAngle));
    samples[0].value = Narrow(::nfs::Sine(
        value * std::bit_cast<float>(0x40c90fdbu)));
    ::nfs::math::TransformVector_401670(scratch, source, scratch);
    const unsigned x = words.word[0];
    float* const output = arguments.output;
    auto& destination = *reinterpret_cast<VectorWords*>(output);
    destination.word[0] = x;
    const unsigned y = words.word[1];
    destination.word[1] = y;
    const unsigned z = words.word[2];
    destination.word[2] = z;
    });
}
} // namespace nfs::car
