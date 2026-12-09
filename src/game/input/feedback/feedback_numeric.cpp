#include "game/input/feedback/feedback_numeric.h"
#include "game/math/native_transcendentals.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/math/scalar/scalar_selection.h"
#include <bit>
#include <cmath>

namespace nfs::math {
float Clamp_401d70(float value, float low, float high);
}

namespace nfs::input {
namespace {
float Constant(unsigned bits) { return std::bit_cast<float>(bits); }
int Difference(int a, int b) { return std::bit_cast<int>(unsigned(a) - unsigned(b)); }
template<class F>
math::Calculation ScaledHeadingSine(math::Calculation angle) {
#if defined(__x86_64__)
    const double sine = nfs::Sine(angle);
    double result = math::RoundCalculation<F>(sine * 1000.0);
    if constexpr (std::is_same_v<F, double>) {
        // FSIN retains a residual below the extremum until FMUL. The exact
        // sine at these nonzero binary64 angles lies strictly inside (-1,1),
        // even when libm rounds it to an endpoint. Restore the directed
        // product rounding without narrowing that residual to binary64.
        const unsigned rounding = (_mm_getcsr() >> 13) & 3u;
        if (std::fabs(sine) == 1.0 &&
            (rounding == 3u || (sine > 0 && rounding == 1u) ||
             (sine < 0 && rounding == 2u)))
            result = std::nextafter(result, 0.0);
    }
    return result;
#else
    return nfs::Sine(angle) * 1000.0L;
#endif
}
}
void FeedbackNumeric::BuildHeadingScale() {
    math::WithPrecision([&]<class F> {
        auto R = [](math::Calculation value) { return math::RoundCalculation<F>(value); };
        constexpr double pi = std::bit_cast<double>(0x400921fb54524550ull);
        constexpr double degrees = std::bit_cast<double>(0x3f76c16c16c16c17ull);
        for (int degree = 0; degree < 360; ++degree) {
            const auto angle = R(R(math::Calculation(degree) * pi) * degrees);
            headingScale[degree] = math::IntegerConversion::ToInt32(ScaledHeadingSine<F>(angle));
        }
    });
}
void FeedbackNumeric::AccumulateConstant(int index, int amount) {
    int seconds, milliseconds;
    environment.output->Clock(seconds, milliseconds);
    auto& history = environment.history;
    int total = amount;
    const int secondDelta = Difference(seconds, history.seconds[index]);
    int elapsed = Difference(milliseconds, history.milliseconds[index]);
    if (secondDelta == 1) elapsed = std::bit_cast<int>(unsigned(elapsed) + 1000u);
    if ((secondDelta == 0 || secondDelta == 1) && elapsed <= 150)
        total = std::bit_cast<int>(unsigned(total) + unsigned(history.constant[index]));
    history.milliseconds[index] = milliseconds;
    history.seconds[index] = seconds;
    history.constant[index] = total;
    environment.output->Constant(index, total);
}
void FeedbackNumeric::AccumulateConstantFromHeading(int index, int amount, int heading) {
    // The original remainder is signed; callers supply a heading in [0, infinity).
    const auto factor = unsigned(headingScale[heading % 360]);
    const int product = std::bit_cast<int>(factor * unsigned(amount));
    AccumulateConstant(index, product / 1000);
}
void FeedbackNumeric::Update(FeedbackSource& source) {
    auto& env = environment;
    const int initial = channel;
    if (!env.output->HasDevice(initial) || !env.output->CanPlay()) return;
    const bool enabled = source.Enabled();
    const bool sessionActive = env.output->SessionActive();
    if (!enabled || !sessionActive) { env.output->Reset(); return; }
    auto* engine = source.Engine();
    if (engine == nullptr) { env.output->Reset(); return; }
    auto* drive = engine->Drive();
    if (drive == nullptr) { env.output->Reset(); return; }
    math::WithPrecision([&]<class F> {
        using W = math::Calculation;
        auto R = [](W value) { return math::RoundCalculation<F>(value); };
        auto S = [](W value) { return math::StoreCalculation32(value); };
        auto I = [](W value) { return math::IntegerConversion::ToInt32(value); };
        const W wideSpeed = engine->Speed();
        const float speed = S(wideSpeed);
        W magnitude = R(wideSpeed * W(0.05f));
        if (magnitude < 0) magnitude = -magnitude;
        const float load = math::Smaller(1.0f, S(magnitude));
        if (env.output->DragRace()) env.output->Condition(channel, 0, 0x1e54, 0x1e54);
        else {
            const int amount = I(R(W(load) * env.forceLoadScale));
            env.output->Condition(channel, 0, amount, 0xdc9);
        }
        float level = S(drive->Level(0));
        const W sum = R(drive->Level(1) + W(level));
        level = std::fabs(W(speed)) > 1 ? math::Clamp_401d70(S(R(sum * 100.0f)), -255.0f, 255.0f) : 0.0f;
        bool send = false;
        W heading = 0;
        if (env.output->PlayerSteering()) {
            if (!env.output->HasKind(channel, 2)) {
                heading = R(W(level) * Constant(0x418d2d2du)); send = true;
            }
        } else {
            const bool drag = env.output->DragRace();
            auto* owner = env.output;
            const int index = channel;
            if (drag) owner->Stop(index, 2, 0);
            else if (!owner->HasKind(index, 2)) {
                heading = R(W(level) * Constant(0x420d2d2du)); send = true;
            }
        }
        if (send) { const int amount = I(heading); env.output->Heading(channel, amount, 270); }
        const int rest = I(R(R(1.0 - W(load)) * env.forceLoadScale));
        env.output->PairedCondition(channel, rest);
        if (!drive->Active(0) && !drive->Active(1)) {
            if (env.output->State(channel, 9) == 0) env.output->Suspend(channel);
        } else if (env.output->State(channel, 9) != 0) env.output->Resume(channel);
        const unsigned offset = unsigned(channel);
        const W drift = R(W(env.history.speed[offset]) - W(speed));
        level = S(drift);
        if (std::fabs(drift) > 4.0f) {
            const W now = math::IntegerFloatProduct<F>(env.clockTicks, 0.00025f);
            const W since = R(now - W(env.history.stamp[offset]));
            if (since < 0) env.history.stamp[offset] = 0;
            else if (since >= W(0.15f)) {
                env.history.stamp[unsigned(channel)] = S(now);
                const float over = S(R(R(W(level) - 4.0f) * W(Constant(0x3d888889u))));
                const int amount = I(R(W(math::Smaller(1.0f, over)) * 9000.0f));
                env.output->Square(channel, amount);
            }
        }
        FeedbackSurface& left = drive->Active(0) ? drive->Surface(0) : env.defaultSurface;
        FeedbackSurface& right = drive->Active(1) ? drive->Surface(1) : env.defaultSurface;
        const int kind = left.kind;
        const unsigned rightWear = right.wear, leftWear = left.wear;
        const unsigned rightPeriod = right.period, leftPeriod = left.period;
        const int wear = int((rightWear + leftWear) / 2u);
        const int period = int((rightPeriod + leftPeriod) / 2u);
        const int mode = kind == 2 ? 2 : kind == 1 ? 1 : 0;
        const int amount = I(R(R(W(wear) * W(load)) * Constant(0x420d2d2du)));
        auto* owner = env.output;
        const int index = channel;
        owner->Periodic(index, mode, amount, period);
        env.history.speed[unsigned(channel)] = S(W(speed));
    });
}
} // namespace nfs::input
