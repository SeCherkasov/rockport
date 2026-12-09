#if defined(__x86_64__)
#include "game/car/powertrain/powertrain_rating_services.h"
#include "game/car/powertrain/native_drivetrain.h"
#include "game/attrib/instances/default_value.h"
#include "game/math/precision_arithmetic.h"
#include "platform/runtime_cleanup.h"
#include <bit>
namespace nfs::car {
namespace {
struct __attribute__((may_alias)) Word { unsigned bits; };
struct __attribute__((may_alias)) Curve {
    attrib::Array samples;
    unsigned char unknown_08[0x4c];
    float high, maximum, low;
};
const Curve* Data(const PowertrainCollection* source) { return static_cast<const Curve*>(source->base); }
unsigned Count(const PowertrainCollection* source) { return Data(source)->samples.count; }
float Sample(const PowertrainCollection* source, unsigned index) {
    const void* at = index < Count(source)
        ? static_cast<const unsigned char*>(source->base) + 8 + index * 4
        : attrib::DefaultValuePtr(4);
    return *static_cast<const float*>(at);
}
template<class Real> float Narrow(Real value) { volatile float cell = value; return cell; }
template<class Real, bool Horsepower>
float Peak(const PowertrainCollection* engine, const PowertrainCollection* induction,
           float* ceiling, const PowertrainNudge* tuning) {
    const unsigned length = Count(engine);
    if constexpr (!Horsepower) reinterpret_cast<Word*>(ceiling)->bits = std::bit_cast<unsigned>(Data(engine)->low);
    if (length <= 1) return 0.0f;
    const auto* held = Data(engine);
    float cursor = held->low;
    const int spans = int(held->samples.count) - 1;
    math::Calculation divisor = spans;
    if (spans < 0) divisor = math::RoundCalculation<Real>(divisor + 4294967296.0f);
    const auto difference = math::RoundCalculation<Real>(math::Calculation(held->high) - held->low);
    const float step = Narrow(math::RoundCalculation<Real>(difference / divisor));
    float best = 0.0f;
    for (unsigned index = 0; index < Count(engine); ++index) {
        const float sample = Sample(engine, index);
        auto value = EngineTuning::Boost({engine, induction, std::bit_cast<unsigned>(cursor),
                                          0x3f800000u, tuning, nullptr});
        value = math::RoundCalculation<Real>(value + 1);
        value = math::RoundCalculation<Real>(value * sample);
        if constexpr (Horsepower) {
            value = math::RoundCalculation<Real>(value * cursor);
            value = math::RoundCalculation<Real>(value * std::bit_cast<float>(0x3947a718u));
        }
        if (value > best) {
            best = Narrow(value);
            if constexpr (!Horsepower) reinterpret_cast<Word*>(ceiling)->bits = std::bit_cast<unsigned>(cursor);
        }
        cursor = Narrow(math::RoundCalculation<Real>(math::Calculation(step) + cursor));
    }
    if constexpr (!Horsepower) {
        const float maximum = Data(engine)->maximum;
        const float low = Data(engine)->low;
        const float result = *ceiling;
        const float clipped = result < maximum ? result : maximum;
        *ceiling = low > clipped ? low : clipped;
    }
    return best;
}
struct RatingSample {
    const PowertrainRatingServices& services;
    const PowertrainCollection* vehicle;
    volatile float* ceiling;
    volatile float* torque;
    volatile float* horsepower;
    PowertrainCollection engine{}, induction{};
    unsigned credited = 0;
    void Close() {
        if (credited == 2) { credited = 1; services.release(services.context, &induction); }
        if (credited == 1) { credited = 0; services.release(services.context, &engine); }
    }
    void Open() {
        services.openCurve(services.context, vehicle, 0xf1f5fbc7u, &engine); credited = 1;
        services.openCurve(services.context, vehicle, 0xc92a0142u, &induction); credited = 2;
    }
    static void Run(void* context) {
        auto& self = *static_cast<RatingSample*>(context);
        self.Open();
        const float peak = PeakInductedTorque(&self.engine, &self.induction, const_cast<float*>(self.ceiling));
        self.Close();
        *self.torque = math::WithPrecision([&]<class Real>() {
            return Narrow(Real(peak) * std::bit_cast<float>(0x3fad8adbu));
        });
        self.Open();
        const float power = PeakInductedHorsepower(&self.engine, &self.induction);
        self.Close();
        *self.horsepower = power;
    }
    static void Release(void* context) { static_cast<RatingSample*>(context)->Close(); }
};
}
float PeakInductedTorque(const PowertrainCollection* engine, const PowertrainCollection* induction,
                        float* ceiling, const PowertrainNudge* tuning) {
    return math::WithPrecision([&]<class Real>() { return Peak<Real, false>(engine, induction, ceiling, tuning); });
}
float PeakInductedHorsepower(const PowertrainCollection* engine, const PowertrainCollection* induction,
                            const PowertrainNudge* tuning) {
    return math::WithPrecision([&]<class Real>() { return Peak<Real, true>(engine, induction, nullptr, tuning); });
}
void SamplePowertrainRatings(const PowertrainRatingServices& services, const PowertrainCollection* vehicle,
                            volatile float* ceiling, volatile float* torque, volatile float* horsepower) {
    RatingSample sample{services, vehicle, ceiling, torque, horsepower};
    platform::RunWithRuntimeCleanup(RatingSample::Run, RatingSample::Release, &sample);
}
}
#endif
