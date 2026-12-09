#include "game/lua/bindings/native_racer_progress.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/f32_nan_selection.h"
#include "game/sim/clock.h"
#include <bit>
namespace nfs::lua {
namespace {
float Narrow(math::Calculation value) { return math::StoreCalculation32(value); }
float Countdown(const RacerProgressSource& source) {
    ProgressRace* const race = source.current(source.context);
    const void* const parameters = static_cast<volatile ProgressRace*>(race)->parameters;
    if (!parameters) return 0;
    const float limit = source.timeLimit(source.context, parameters);
    return math::WithPrecision([&]<class Real> {
        volatile math::Calculation loaded = limit;
        const float bonus = race->bonusTime;
        auto wide = math::RoundCalculation<Real>(loaded + bonus);
        const unsigned left = std::bit_cast<unsigned>(limit), right = std::bit_cast<unsigned>(bonus);
        if ((left & 0x7fffffffu)>0x7f800000u && (right & 0x7fffffffu)>0x7f800000u)
            wide = std::bit_cast<float>(math::SelectLoadedFloatNaN(left, right, 0));
        volatile float stored = Narrow(wide);
        if (!(wide > 0)) return 0.0f;
        const auto answer = math::RoundCalculation<Real>(math::Calculation(stored) -
                                                         race->masterTimer.Elapsed());
        return Narrow(answer < 0 ? math::Calculation(0) : answer);
    });
}
void Restart(time::Timer& timer) {
    volatile math::Calculation first = sim::SimulationClock::ElapsedSeconds();
    timer.startedAt = Narrow(first);
    if (timer.running) timer.accumulated = Narrow(timer.Elapsed());
    volatile math::Calculation last = sim::SimulationClock::ElapsedSeconds();
    timer.startedAt = Narrow(last);
    timer.running = 1;
}
unsigned Reached(ProgressRace* race, volatile unsigned& lap, const RacerProgressSource& source) {
    unsigned count = 0;
    for (unsigned i=0; std::bit_cast<int>(i) < static_cast<volatile ProgressRace*>(race)->racerCount; ++i) {
        const auto* record = static_cast<volatile race::RacerInfo*>(source.record(source.context, race, i));
        const unsigned actual = lap;
        if (record->lapIndex >= std::bit_cast<int>(actual)) ++count;
    }
    return count;
}
}
// 600660: all clock samples remain independent, including a running restart.
void StartScriptCheckpoint(race::RacerInfo& racer, int phase, const RacerProgressSource& source) {
    auto& fields = static_cast<volatile race::RacerInfo&>(racer);
    const unsigned advanced = static_cast<unsigned>(fields.checkpointIndex) + 1u;
    if (static_cast<unsigned>(phase) == advanced) fields.checkpointIndex = std::bit_cast<int>(advanced);
    float seed = 0;
    if (source.pending(source.context) && fields.lapIndex == 0 && phase == 0)
        seed = Countdown(source);
    fields.checkpointTimer.accumulated = seed;
    Restart(racer.checkpointTimer);
    fields.raceTimeSample = Narrow(racer.raceTimer.Elapsed());
    fields.unk_f8 = 0;
}
// 602200 -> 600660.
void StartScriptLap(race::RacerInfo& racer, int lap, const RacerProgressSource& source) {
    auto& fields = static_cast<volatile race::RacerInfo&>(racer);
    fields.lapIndex = std::bit_cast<int>(static_cast<unsigned>(lap) - 1u);
    fields.checkpointIndex = 0;
    float seed = 0;
    if (source.pending(source.context) && fields.lapIndex == 0) seed = Countdown(source);
    fields.lapTimer.accumulated = seed;
    Restart(racer.lapTimer);
    StartScriptCheckpoint(racer, 0, source);
}
void ReachScriptCheckpoint(RacerProgressArguments& arguments, const RacerProgressSource& source) {
    void* const ctx = source.context;
    const unsigned index = static_cast<unsigned>(source.racerIndex(ctx, arguments.racer)) - 1u;
    race::RacerInfo* const racer = source.record(ctx, source.current(ctx), index);
    const auto elapsed = racer->checkpointTimer.Elapsed();
    const unsigned lap = static_cast<volatile race::RacerInfo*>(racer)->lapIndex;
    volatile float sample = Narrow(elapsed);
    ProgressRace* const status = source.current(ctx);
    const unsigned checkpoint = arguments.phase;
    status->checkpointGrid[((lap * 16u + checkpoint) * 16u) + index] =
        std::bit_cast<unsigned>(static_cast<float>(sample));
    StartScriptCheckpoint(*racer, std::bit_cast<int>(checkpoint), source);
}
void CompleteScriptLap(RacerProgressArguments& arguments, const RacerProgressSource& source) {
    void* const ctx = source.context;
    const unsigned index = static_cast<unsigned>(source.racerIndex(ctx, arguments.racer)) - 1u;
    ProgressRace* const status = source.current(ctx);
    race::RacerInfo* const racer = source.record(ctx, status, index);
    const auto elapsed = racer->lapTimer.Elapsed();
    const unsigned row = static_cast<volatile race::RacerInfo*>(racer)->lapIndex;
    volatile float sample = Narrow(elapsed);
    status->lapGrid[row * 16u + index] = std::bit_cast<unsigned>(static_cast<float>(sample));
    const unsigned completed = arguments.phase;
    StartScriptLap(*racer, std::bit_cast<int>(completed + 1u), source);
    source.sortStandings(ctx, source.current(ctx));
    ProgressRace* const current = source.current(ctx);
    if (!current) return;
    const void* const parameters = current->parameters;
    if (!parameters || source.raceType(ctx, parameters) != 3) return;
    const unsigned perLap = source.knockoutsPerLap(ctx, status->parameters);
    const unsigned starters = source.starters(ctx, status->parameters);
    const unsigned expected = starters + 1u - perLap * completed;
    if (Reached(status, arguments.phase, source) != expected) return;
    for (unsigned i=0; std::bit_cast<int>(i) < static_cast<volatile ProgressRace*>(status)->racerCount; ++i) {
        race::RacerInfo* const other = source.record(ctx, status, i);
        auto& fields = static_cast<volatile race::RacerInfo&>(*other);
        if (!fields.stopFlags[0]) {
            const unsigned lap = arguments.phase;
            if (fields.lapIndex < std::bit_cast<int>(lap)) {
                source.knockout(ctx, other);
                source.eliminationEvent(ctx, other);
            }
        }
    }
}
}
