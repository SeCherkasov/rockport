#if defined(__x86_64__)
#include "game/sim/clock.h"
#include "game/sim/clock_storage.h"
#include "game/sim/cinematic_storage.h"
#include "game/sim/system.h"
#include "game/sim/system_publication.h"
#include "game/time/published_clock_ticks.h"
#include "game/math/calculation.h"
#include "game/math/scalar/integer_conversion.h"
#include <bit>

namespace nfs::copy {
std::int32_t publishedWorldClockTicks = 0;
std::int32_t publishedWallClockTicks = 0;
}
namespace nfs::sim {
CinematicDirectorStorage cinematicDirectorStorage{};
float cinematicClockSeconds = 0.0f;
WorldClockState worldClockState{1.0f, 1, 1, 100000u, 1u};
WorldStep worldStep{};
SimulationFrameState simulationFrameState{};
SimSystem* publishedSimSystem = nullptr;

float SimulationClock::StepSeconds() {
    const SimSystem* const system = ReadPublishedSimSystem();
    return system != nullptr ? std::bit_cast<float>(system->stepBits) : 0.0f;
}
float SimulationClock::FrameSeconds() {
    return ReadPublishedSimSystem() != nullptr ? simulationFrameState.frameSeconds : 0.0f;
}
float SimulationClock::TimeScale() {
    const SimSystem* const system = ReadPublishedSimSystem();
    return system != nullptr ? system->timeScale : 0.0f;
}
float SimulationClock::ElapsedSeconds() { return cinematicClockSeconds; }
unsigned SimulationClock::CallCount() { return simulationFrameState.callCount; }
unsigned SimulationClock::Tick() { return simulationFrameState.tick; }
void SimulationClock::AdvanceStep(unsigned secondsBits) {
    math::WithPrecision([&]<class Real> {
        volatile float clock = Real(cinematicClockSeconds) + std::bit_cast<float>(secondsBits);
        cinematicClockSeconds = clock;
    });
    ++simulationFrameState.tick;
}
void SimulationClock::ResetFrameProfile() {
    simulationFrameState.profileSeconds = 0.0f;
    simulationFrameState.callCount = 0;
}
void WorldClock::PrepareEncoded(unsigned bits) {
    if (worldClockState.consumed == 0u) return;
    worldClockState.consumed = 0;
    worldStep.seconds = std::bit_cast<float>(bits);
}
void WorldClock::PublishAnimation(float seconds) {
    if (worldClockState.consumed == 0u) return;
    worldStep.seconds = seconds;
    worldClockState.consumed = 0;
}
void WorldClock::Advance() {
    if (worldClockState.consumed != 0u) return;
    worldClockState.consumed = 1;
    if (worldStep.seconds == 0.0f) return;
    math::WithPrecision([&]<class Real> {
        const Real due = Real(worldStep.carry) + worldStep.seconds;
        const int whole = math::IntegerConversion::ToInt32(Real(60.0f) * due);
        const int running = std::bit_cast<int>(std::bit_cast<unsigned>(worldClockState.ticks) +
                                              std::bit_cast<unsigned>(whole));
        worldClockState.ticks = running;
        worldStep.ticks = whole;
        worldClockState.publishedTicks = running;
        worldStep.carry = static_cast<float>(due - Real(whole) * std::bit_cast<float>(0x3c888889u));
        const Real scaled = Real(SimulationClock::ElapsedSeconds()) * 4000.0f + 0.5f;
        const int stamp = math::IntegerConversion::ToInt32(scaled);
        copy::publishedWorldClockTicks = stamp;
        const unsigned turns = worldClockState.turns + 1u;
        const Real seconds = Real(copy::publishedWorldClockTicks) * 0.00025f;
        worldStep.seconds = 0.0f;
        worldClockState.turns = turns;
        worldClockState.seconds = static_cast<float>(seconds);
    });
}
}  // namespace nfs::sim
#else
#include "game/math/scalar/integer_conversion.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/sim/cinematic_storage.h"
#include "game/time/published_clock_ticks.h"
#include "game/sim/system.h"
#include "game/sim/clock.h"
#include "game/sim/clock_storage.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/dead/objects.h"
#include "game/math/original_data/objects.h"
#include "core/original_data/shared/numeric_primitives.h"
#include "core/original_data/shared/objects.h"
#include "game/sim/original_data/objects.h"
#include <bit>

namespace nfs::sim {
namespace {
template<class T> T& Global(unsigned address) { return *OpaqueAt<T>(address); }
WorldClockState& State() {
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
    return *OpaqueAt<WorldClockState>(NFS_AT(data_008F8308));
#else
    return *Opaque(&worldClockState);
#endif
}
WorldStep& Step() {
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
    return *OpaqueAt<WorldStep>(NFS_AT(bss_0092596C));
#else
    return *Opaque(&worldStep);
#endif
}
float Constant(unsigned address) {
    return *OpaqueAt<const float>(address);
}
}

float SimulationClock::StepSeconds() {
    auto* const system = static_cast<SimSystem*>(NFS_OBJ(bss_009885E0));
    float seconds;
    if (system == nullptr) {
        // The physical getter retains the loaded owner (null here) in EAX.
        asm volatile("flds %1" : "=t"(seconds)
                     : "m"(NFS_OBJ(sharedFloatZero)), "a"(system));
    } else {
        // Load the encoded word as x87 single precision without replacing EAX
        // with its bits. Both native branches leave the owner in that register.
        asm volatile("flds %1" : "=t"(seconds)
                     : "m"(static_cast<const volatile SimSystem*>(system)->stepBits),
                       "a"(system));
    }
    return seconds;
}

float SimulationClock::FrameSeconds() {
    auto* const system = *reinterpret_cast<SimSystem**>(NFS_AT(bss_009885E0));
    float seconds;
    if (system == nullptr) {
        asm volatile("flds %1" : "=t"(seconds)
                     : "m"(NFS_OBJ(sharedFloatZero)), "a"(system));
    } else {
        asm volatile("flds %1" : "=t"(seconds)
                     : "m"(NFS_OBJ(bss_00988DEC)), "a"(system));
    }
    return seconds;
}

float SimulationClock::TimeScale() {
    auto* const system = *reinterpret_cast<SimSystem**>(NFS_AT(bss_009885E0));
    float scale;
    if (system == nullptr) {
        asm volatile("flds %1" : "=t"(scale)
                     : "m"(NFS_OBJ(sharedFloatZero)), "a"(system));
    } else {
        asm volatile("flds %1" : "=t"(scale)
                     : "m"(system->timeScale), "a"(system));
    }
    return scale;
}

float SimulationClock::ElapsedSeconds() {
    return Global<float>(::nfs::sim::CinematicClockAddress());
}

unsigned SimulationClock::CallCount() {
    return *reinterpret_cast<unsigned*>(NFS_AT(bss_009885DC));
}

unsigned SimulationClock::Tick() {
    return *reinterpret_cast<unsigned*>(NFS_AT(bss_009885D4));
}

void SimulationClock::AdvanceStep(unsigned secondsBits) {
    volatile float clock = static_cast<long double>(Global<float>(::nfs::sim::CinematicClockAddress())) +
                           std::bit_cast<float>(secondsBits);
    Global<float>(::nfs::sim::CinematicClockAddress()) = clock;
    ++*OpaqueAt<unsigned>(NFS_AT(bss_009885D4));
}

void SimulationClock::ResetFrameProfile() {
    *OpaqueAt<unsigned>(NFS_AT(bss_009885E4)) = 0u;
    NFS_OBJ(bss_009885DC) = 0u;
}

// 0x00654090 accepts a raw word, including non-finite float encodings.
void WorldClock::PrepareEncoded(unsigned secondsBits) {
    auto& state = State();
    if (state.consumed == 0u) return;
    state.consumed = 0u;
    StoreWord(&Step().seconds, 0, secondsBits);
}

void WorldClock::PublishAnimation(float seconds) {
    auto& state = State();
    if (state.consumed != 0u) {
        Step().seconds = seconds;
        state.consumed = 0u;
    }
}

// 0x006540B0. Preserve the flag-first early return and each float store;
// moving publication ahead of the stamp read changes observable frame state.
void WorldClock::Advance() {
    auto& state = State();
    if (state.consumed != 0u) return;
    state.consumed = 1u;
    auto& step = Step();
    if (step.seconds == Constant(NFS_AT_INT(sharedFloatZero))) return;
    const long double due = static_cast<long double>(step.carry) + step.seconds;
    const int whole = math::IntegerConversion::ToInt32(Constant(NFS_AT_INT(sharedFloat60)) * due);
    const int running = std::bit_cast<int>(std::bit_cast<unsigned>(state.ticks) +
                                          std::bit_cast<unsigned>(whole));
    state.ticks = running;
    step.ticks = whole;
    state.publishedTicks = running;
    step.carry = static_cast<float>(due - static_cast<long double>(whole) *
                                  Constant(NFS_AT_INT(sharedFloatOneSixtieth)));
    const long double stampValue = static_cast<long double>(SimulationClock::ElapsedSeconds()) *
                                       Constant(NFS_AT_INT(sharedFloat4000)) +
                                   Constant(NFS_AT_INT(sharedGeneralHalf));
    const int stamp = math::IntegerConversion::ToInt32(stampValue);
    *OpaqueAt<int>(NFS_AT(publishedWorldClockTicks)) = stamp;
    const unsigned turns = state.turns + 1u;
    const long double scaled = static_cast<long double>(
        *OpaqueAt<int>(NFS_AT(publishedWorldClockTicks))) * Constant(NFS_AT_INT(sharedQuarterMillisecond));
    StoreWord(&step.seconds, 0, 0u);
    state.turns = turns;
    state.seconds = static_cast<float>(scaled);
}
}  // namespace nfs::sim

NFS_BIND_CODE(0x006e8e20, nfs::sim::SimulationClock::CallCount);
NFS_DIAGNOSTIC_CODE(0x006e8e20, nfs::sim::SimulationClock::CallCount);
NFS_BIND_CODE(0x006e8ea0, nfs::sim::SimulationClock::Tick);
NFS_DIAGNOSTIC_CODE(0x006e8ea0, nfs::sim::SimulationClock::Tick);

NFS_BIND_CODE(0x006e8d80, nfs::sim::SimulationClock::FrameSeconds);
NFS_DIAGNOSTIC_CODE(0x006e8d80, nfs::sim::SimulationClock::FrameSeconds);
NFS_BIND_CODE(0x006e8dc0, nfs::sim::SimulationClock::TimeScale);
NFS_DIAGNOSTIC_CODE(0x006e8dc0, nfs::sim::SimulationClock::TimeScale);
#endif
