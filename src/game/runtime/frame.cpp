#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/net/sessions/online_manager_storage.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/attrib/database/current_database.h"
#include "game/attrib/collections/collection_handle.h"
#include "game/render/scene/render_frame_stamp.h"
#include "game/file/archives/resource_file.h"
#include "game/world/roads/trackstreamer.h"
#include "game/net/sessions/session_ring_owner.h"
#include "game/world/events/world_event_queue.h"
#include "game/world/streaming/track_streamer_game_state.h"
#include "game/world/streaming/track_streamer_loading.h"
#include "game/init/game_frame_pump.h"
#include "game/render/scene/frame_renderer.h"
#include "game/render/lighting/xbox360_environment.h"
#include "game/render/scene/frame_counters.h"
#include "game/audio/effects/audio_system.h"
#include "game/audio/connections/sound_connection_services.h"
#include "game/camera/controllers/cameraai_director.h"
#include "game/camera/controllers/camera_frame_update.h"
#include "game/world/collision/world_connections.h"
#include "game/sim/clock.h"
#include "game/sim/world.h"
#include "game/sim/system_publication.h"
#include "game/sim/system.h"
#include "game/input/replay/session.h"
#include "game/thread/cooperative_timers.h"
#include "game/runtime/frame.h"
#include "game/race/parameters/race_parameters.h"
#include "game/race/status/race_publication.h"
#include "game/race/status/race_status.h"
#include "game/runtime/flow/manager.h"
#include "game/frontend/manager/manager.h"
#include "game/render/resources/retirement.h"
#include "game/message/io_module.h"
#include "game/message/events/arena.h"
#include "game/sim/scheduler.h"
#include "game/runtime/frame_time.h"
#include "game/render/geometry/upload_budget.h"
#include "game/time/clock.h"

#include "core/hook.h"
#include "platform/clock.h"
#include "platform/perf_capture.h"
#include "platform/win32/render_fp_environment.h"
#include "platform/resolutions.h"
#include "core/log.h"
#include "core/config.h"
#include "core/original.h"
#include "core/original_data/dead/objects.h"
#include "game/frontend/original_data/objects.h"
#include "game/init/original_data/objects.h"
#include "game/nis/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

#include <array>
#include <bit>
#include <chrono>

namespace nfs::race {
unsigned NFS_THISCALL Pending_735620(void* self);
}  // namespace nfs::race

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
void NFS_THISCALL DatabaseFlush(void* self);
}  // namespace nfs::attrib
namespace nfs::file {
unsigned THREAD_yield(unsigned milliseconds);
}
namespace nfs::dead {
void NFS_THISCALL UpdateLatency_7358b0(void* self);
}  // namespace nfs::dead
namespace nfs::frontend {
long double SecondsSinceReading(unsigned reading);
void* SingletonAt9b4c08();
}  // namespace nfs::frontend
namespace nfs::math {
void AdvanceRealTime();
}  // namespace nfs::math
namespace nfs::net {
void NFS_THISCALL ReleaseLocked_78c640(void* self);
unsigned DrainAndPump_6df8e0();
}  // namespace nfs::net
namespace nfs::race {
}  // namespace nfs::race
namespace nfs::world {
void WorldService_75aad0();
void Attach_7605b0();
void RenderConn_UpdateServices(unsigned stepBits);
}  // namespace nfs::world

namespace nfs::game {
namespace perf = ::nfs::platform::perf;
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

enum class FramePhase : unsigned {
    Input, SimulationGate, Yield, Animation, Services, Render, Finish, Count
};

// Sample at the game-side presentation boundary. Emit only transitions so
// perf_frames can delimit a race without detailed CPU/GPU capture.
void RecordPresentRoute(bool loading) {
    struct Route {
        unsigned flow, profile, activeProfile;
        bool loading, hasRace;
        unsigned phase;
        int mode;
        unsigned active, timer;
        bool hasCollection = false, hasEvent = false;
        unsigned collection = 0, event = 0;
        bool operator==(const Route&) const = default;
    };
    const unsigned flow = GameFlowManager::Current().State();
    Route route{flow, static_cast<unsigned>(ConfiguredGraphicsProfile()),
                static_cast<unsigned>(render::xbox360_environment::ActiveGraphicsProfile()), loading,
                false, 0, 0, 0, 0};
    if (!loading && flow == 6) {
        const auto* status = static_cast<const race::RaceStatus*>(
            *reinterpret_cast<void* const*>(race::PublishedRaceStatus::Address()));
        if (status) {
            route.hasRace = true;
            route.phase = status->racePhase;
            route.mode = status->mode;
            route.active = status->activelyRacing;
            route.timer = status->masterTimer.running;
            // Read only published identities. CollectionKey() on an unpacked
            // race may load a vault, which would change the measured frame.
            const auto* parameters = static_cast<const race::RaceParameters*>(status->parameters);
            if (parameters && parameters->record) {
                route.hasCollection = route.hasEvent = true;
                route.collection = parameters->record->collectionKey;
                route.event = parameters->record->eventHash;
            } else if (parameters && parameters->attributes && parameters->attributes->collection) {
                route.hasCollection = true;
                route.collection = parameters->attributes->Key();
            }
        }
    }
    static Route previous{};
    static unsigned long long sequence = 0;
    if (sequence && previous == route) return;
    previous = route;
    ++sequence;
    platform::render::detail::ScopedNativeFpEnvironment fp;
    const auto now = std::chrono::steady_clock::now().time_since_epoch();
    const auto ns = std::chrono::duration_cast<std::chrono::nanoseconds>(now).count();
    LogInfo("PERF_ROUTE v=2 steady_ns=%llu stamp=%u requested_profile=%u active_profile=%u flow=%u loading=%u race_valid=%u phase=%u mode=%d active=%u timer=%u seq=%llu collection_valid=%u collection=%08x event_valid=%u event=%08x",
        static_cast<unsigned long long>(ns), render::RenderFrameStamp(), route.profile,
        route.activeProfile, route.flow, unsigned(loading), unsigned(route.hasRace), route.phase, route.mode,
        route.active, route.timer, sequence, unsigned(route.hasCollection), route.collection,
        unsigned(route.hasEvent), route.event);
}

// Coarse frame boundaries identify CPU work without stopping the game or
// adding a timestamp to every draw. All accumulation uses integer ticks.
class FrameTimings {
    struct Totals {
        long long frequency = 0, started = 0;
        unsigned frames = 0;
        std::array<long long, static_cast<unsigned>(FramePhase::Count)> ticks{};
    };
    static Totals& Counters() {
        static Totals counters;
        return counters;
    }
    long long previous_ = 0;
public:
    FrameTimings() {
        auto& counters = Counters();
        if (!counters.frequency)
            ::nfs::platform::QueryPerformanceFrequency(&counters.frequency);
        ::nfs::platform::QueryPerformanceCounter(&previous_);
        if (!counters.started) counters.started = previous_;
    }
    void Mark(FramePhase phase) {
        long long now = 0;
        if (!::nfs::platform::QueryPerformanceCounter(&now)) return;
        if (now >= previous_)
            Counters().ticks[static_cast<unsigned>(phase)] += now - previous_;
        previous_ = now;
    }
    void Report() {
        auto& counters = Counters();
        ++counters.frames;
        if (counters.frequency <= 0 || previous_ - counters.started < counters.frequency * 5) return;
        const double scale = 1000.0 / (static_cast<double>(counters.frequency) * counters.frames);
        const auto& t = counters.ticks;
        ::nfs::LogInfo("CPU frame phases: frames=%u input=%.3f ms sim_gate=%.3f ms yield=%.3f ms animation=%.3f ms services=%.3f ms render=%.3f ms finish=%.3f ms",
            counters.frames, t[0]*scale, t[1]*scale, t[2]*scale, t[3]*scale,
            t[4]*scale, t[5]*scale, t[6]*scale);
        counters.ticks.fill(0);
        counters.frames = 0;
        counters.started = previous_;
    }
};

void UpdateAudio() {
    audio::EAXSound* const sound = audio::AudioSystem::Current();
    if (sound != nullptr) {
        audio::AudioSystem::UpdateEncoded(sound,
            Global<unsigned>(NFS_AT(bss_009259BC)));
    }
}

void UpdateFrontend() {
    frontend::FEManager::Current()->Update();
}

class GameFrame {
public:
    void Run(int ticks);

private:
    void PrepareInput(int ticks);
    void ServiceSimulationGate();
    void YieldWhenAhead();
    void Animate();
    void ServiceWorld();
    void Present();
    void Finish();

    void* const simulation_ = reinterpret_cast<void*>(NFS_AT(onlineManagerStorage));
    FrameTimings timings_;
};

struct FrameAnimationState {
    unsigned lastWorldFrame;
    unsigned lastSimulationTick;
    volatile float cameraSeconds;
};
static_assert(sizeof(FrameAnimationState) == 12);

FrameAnimationState& AnimationState() {
    static constinit FrameAnimationState state{};
    return state;
}

unsigned AnimationStepBits(const volatile float& seconds) {
    // These calls forward the stored float word without an x87 load/store.
    typedef unsigned Word __attribute__((may_alias));
    return *reinterpret_cast<const volatile Word*>(&seconds);
}

}  // namespace

namespace {
struct SimulationRate {
    unsigned monitor = ::nfs::platform::resolutions::MonitorRefresh();
    unsigned active = ConfiguredFpsLimit() > 0
        ? static_cast<unsigned>(ConfiguredFpsLimit()) : monitor;
    long long lastMonitorCheck = 0;
};

SimulationRate& RateState() {
    static SimulationRate state;
    return state;
}

void RefreshSimulationRate() {
    auto& state = RateState();
    const int setting = ConfiguredFpsLimit();
    if (setting <= 0) {
        long long now = 0, frequency = 0;
        if (::nfs::platform::QueryPerformanceCounter(&now) &&
            ::nfs::platform::QueryPerformanceFrequency(&frequency) &&
            (!state.lastMonitorCheck || now - state.lastMonitorCheck >= frequency)) {
            state.monitor = ::nfs::platform::resolutions::MonitorRefresh();
            state.lastMonitorCheck = now;
        }
    }
    const unsigned selected = setting > 0 ? static_cast<unsigned>(setting) : state.monitor;
    if (PerfCaptureEnabled()) {
        static bool captureRateReported = false;
        if (!captureRateReported) {
            ::nfs::LogInfo("Perf capture simulation: active_hz=%u selected_hz=%u fps_limit=%d monitor_hz=%u",
                state.active, selected, setting, state.monitor);
            captureRateReported = true;
        }
    }
    if (selected == state.active) return;
    const float step = 1.0f / static_cast<float>(selected);
    if (auto* scheduler = sim::CurrentScheduler()) {
        // carry is measured in steps, not seconds. Preserve its wall time;
        // tick/stamp and the phase of queued workers must remain continuous.
        scheduler->SetStep(step);
    }
    if (auto* system = sim::ReadPublishedSimSystem()) {
        system->baseStepBits = std::bit_cast<unsigned>(step);
    }
    state.active = selected;
    ::nfs::LogInfo("Simulation frequency: %u Hz (%s)", selected,
                   setting > 0 ? "FPS limit" : "monitor");
}
}  // namespace

unsigned SimulationRefreshRate() { return RateState().active; }

float SimulationFrameTime(float original) {
    (void)original;
    return 1.0f / static_cast<float>(SimulationRefreshRate());
}

// Original 0x00663D30. Keep the wide tick products and the float frame-time
// store: these are the original x87 rounding boundaries.
void GameFrame::PrepareInput(int ticks) {
    perf::ScopeStage capture(perf::Stage::Input);
    time::ReadTicker();
    PrepareFrameTime(static_cast<float>(
        static_cast<long double>(ticks) * NFS_OBJ(sharedFixed16Unit) *
        NFS_OBJ(earlySharedFloat0p001)));
    ::nfs::thread::CooperativeTimers::Service();
    ::nfs::message::InputModule::Acquire()->Update();
    timings_.Mark(FramePhase::Input);
}

void GameFrame::ServiceSimulationGate() {
    perf::ScopeStage capture(perf::Stage::SimulationGate);
    // 0x0078B2F0 reads the byte at +4 of the network session record.
    bool runSimulation = Global<unsigned char>(::nfs::net::SessionRingOwner::GlobalAddress() + 4) != 0;
    if (!runSimulation) {
        const unsigned flags = At<unsigned>(NFS_OBJ(bss_0091CF90, .field_00), 0x12c);
        runSimulation = ((flags >> 3) & 1u) != 0 || ((flags >> 6) & 1u) != 0;
    }
    if (runSimulation) {
        ::nfs::net::ReleaseLocked_78c640(
            ::nfs::frontend::SingletonAt9b4c08());
    }
    timings_.Mark(FramePhase::SimulationGate);
}

void GameFrame::YieldWhenAhead() {
    perf::ScopeStage capture(perf::Stage::Yield);
    // ZPatchMW's 0x00663DCD wrapper yields only for sub-millisecond frames.
    // Initialize the timestamp on the first call, rather than measuring from zero.
    {
        static long long frequency = 0, previous = 0;
        long long now = 0;
        if (!frequency) ::nfs::platform::QueryPerformanceFrequency(&frequency);
        if (frequency > 0 && ::nfs::platform::QueryPerformanceCounter(&now)) {
            if (previous && now >= previous && now - previous < frequency / 1000)
                ::nfs::platform::SleepMilliseconds(1);
            previous = now;
        }
    }
    timings_.Mark(FramePhase::Yield);
}

// Original 0x0064A680. Keep the float store before world services and the
// unordered comparisons that let NaN continue through the original step.
__attribute__((noipa)) float AdvanceFrameAnimation(float frameSeconds) {
    const float zero = NFS_OBJ(sharedFloatZero);
    constexpr unsigned idleCameraStep = std::bit_cast<unsigned>(0.01f);
    if (frameSeconds <= zero) {
        if (NFS_OBJ(publishedGameFlow, .state) == 3) {
            perf::ScopeStage capture(perf::Stage::Cameras);
            camera::UpdateCameraDirectors(idleCameraStep);
            camera::CameraFrameUpdater::UpdateAll(idleCameraStep);
        }
        return zero;
    }

    auto& animation = AnimationState();
    volatile float elapsed = 0.0f;
    if (NFS_OBJ(bss_0092584C) == 0) {
        animation.cameraSeconds = animation.cameraSeconds + frameSeconds;
    }
    if (sim::SimulationWorld::Exists() &&
        sim::SimulationWorld::CurrentState() == 3 &&
        animation.lastSimulationTick != sim::SimulationClock::Tick() &&
        animation.lastWorldFrame != ::nfs::render::RenderFrameStamp()) {
        const float frameTime = sim::SimulationClock::FrameSeconds();
        elapsed = frameTime;
        if (frameTime <= zero) {
            return zero;
        }
        const unsigned tick = sim::SimulationClock::Tick();
        const unsigned stepBits = AnimationStepBits(elapsed);
        animation.lastSimulationTick = tick;
        animation.lastWorldFrame = ::nfs::render::RenderFrameStamp();
        perf::ScopeStage capture(perf::Stage::Connections);
        world::WorldConnections::FetchData(stepBits);
        audio::UpdateSoundConnectionServices(stepBits);
        world::RenderConn_UpdateServices(stepBits);
    }

    perf::ScopeStage cameraCapture(perf::Stage::Cameras);
    camera::UpdateCameraDirectors(AnimationStepBits(animation.cameraSeconds));
    camera::CameraFrameUpdater::UpdateAll(AnimationStepBits(animation.cameraSeconds));
    animation.cameraSeconds = 0.0f;
    return elapsed;
}

void GameFrame::Animate() {
    perf::ScopeStage schedulerCapture(perf::Stage::Scheduler);
    volatile float frameSeconds = sim::CurrentScheduler()->Advance(
        NFS_OBJ(bss_00925854) != 0);
    schedulerCapture.Finish();
    perf::ScopeStage policyCapture(perf::Stage::AnimationPolicy);
    if (static_cast<int>(GameFlowManager::Current().State()) <= 3) {
        frameSeconds = static_cast<float>(
            static_cast<double>(ElapsedFrameSeconds()) * 1.5);
    }
    if (::nfs::race::Pending_735620(simulation_) &&
        static_cast<int>(NFS_OBJ(onlineManagerStorage, .field_00)) == 5) {
        ::nfs::dead::UpdateLatency_7358b0(simulation_);
    }
    ::nfs::attrib::DatabaseFlush(::nfs::attrib::CurrentDatabase());
    policyCapture.Finish();
    const float animatedSeconds = AdvanceFrameAnimation(frameSeconds);
    perf::ScopeStage publishCapture(perf::Stage::AnimationPublish);
    sim::WorldClock::PublishAnimation(animatedSeconds);
    timings_.Mark(FramePhase::Animation);
}

void GameFrame::ServiceWorld() {
    ::nfs::render::FrameCounters::ResetForFrame();
    Global<unsigned>(NFS_AT(bss_009257F0)) = NFS_OBJ(bss_00925954);
    perf::ScopeStage flowCapture(perf::Stage::GameFlow);
    replay::ServiceReplayFlush();
    GameFlowManager::Current().Service();
    ::nfs::world::WorldEventQueue::DispatchPending();
    if (sim::SimSystemPublication() != nullptr) {
        ::nfs::world::WorldService_75aad0();
    }
    flowCapture.Finish();
    perf::ScopeStage frontendCapture(perf::Stage::FrontendEvents);
    UpdateFrontend();
    message::EventArena::Drain();
    frontendCapture.Finish();
    perf::ScopeStage audioCapture(perf::Stage::Audio);
    UpdateAudio();
    audioCapture.Finish();
    perf::ScopeStage resourceCapture(perf::Stage::Resources);
    file::ResourceLoading::Service();
    render::ResourceRetirement::Current().DrainPendingFrame();
    render::ResetMeshUploadBudget();
    resourceCapture.Finish();
    perf::ScopeStage trackCapture(perf::Stage::Track);
    world::Attach_7605b0();
    ::nfs::world::AdvanceTrackLoadingTimed(static_cast<::nfs::world::TrackStreamer*>(
        &::nfs::world::TrackStreamer::Current()));
    world::ServiceTrackLoadingBar();
    timings_.Mark(FramePhase::Services);
}

void GameFrame::Present() {
    perf::ScopeStage capture(perf::Stage::Present);
    if (NFS_OBJ(bss_00925854) == 0) {
        if (PerfFramesEnabled()) RecordPresentRoute(false);
        ::nfs::init::GameFramePump::Present();
    }
    timings_.Mark(FramePhase::Render);
}

void GameFrame::Finish() {
    perf::ScopeStage capture(perf::Stage::Finish);
    sim::SimulationClock::ResetFrameProfile();
    replay::VerifyFrameState();
    sim::WorldClock::Advance();
    ::nfs::math::AdvanceRealTime();
    net::DrainAndPump_6df8e0();
    timings_.Mark(FramePhase::Finish);
    timings_.Report();
}

void GameFrame::Run(int ticks) {
    PrepareInput(ticks);
    ServiceSimulationGate();
    YieldWhenAhead();
    Animate();
    ServiceWorld();
    Present();
    Finish();
    perf::EndFrame();
}

void UpdateFrame(int ticks) {
    perf::BeginFrame(::nfs::render::RenderFrameStamp(), static_cast<unsigned>(ConfiguredGraphicsProfile()),
        static_cast<unsigned>(GameFlowManager::Current().State()));
    RefreshSimulationRate();
    GameFrame frame;
    frame.Run(ticks);
}

// Original 0x00663C90. Round elapsed time to float before its wide scaling.
void UpdateLoadingFrame() {
    perf::BeginFrame(::nfs::render::RenderFrameStamp(), static_cast<unsigned>(ConfiguredGraphicsProfile()),
        static_cast<unsigned>(GameFlowManager::Current().State()));
    RefreshSimulationRate();
    // Yield and prepare elapsed time while simulation is suspended.
    perf::ScopeStage loadingYield(perf::Stage::Yield);
    file::THREAD_yield(8u);
    loadingYield.Finish();
    sim::SimulationWorld::Suspend();
    volatile float elapsedSeconds =
        ::nfs::frontend::SecondsSinceReading(
            Global<unsigned>(NFS_AT(bss_0092601C)));
    const unsigned currentTick = time::ReadTicker();
    const long double scaledSeconds =
        static_cast<long double>(elapsedSeconds) * NFS_OBJ(earlySharedFloat0p001);
    Global<unsigned>(NFS_AT(bss_0092601C)) = currentTick;
    PrepareFrameTime(static_cast<float>(scaledSeconds));

    // Keep resources, input, front-end and the track streamer moving.
    perf::ScopeStage resources(perf::Stage::Resources);
    file::ResourceLoading::Service();
    resources.Finish();
    perf::ScopeStage input(perf::Stage::Input);
    ::nfs::message::InputModule::Acquire()->Update();
    input.Finish();
    perf::ScopeStage frontend(perf::Stage::FrontendEvents);
    UpdateFrontend();
    frontend.Finish();
    perf::ScopeStage track(perf::Stage::Track);
    void* const streamer = &::nfs::world::TrackStreamer::Current();
    ::nfs::world::ServiceTrackStreamingGameState(static_cast<::nfs::world::TrackStreamer*>(streamer));
    ::nfs::world::AdvanceTrackLoadingTimed(static_cast<::nfs::world::TrackStreamer*>(streamer));

    // Update audio and presentation, then count the loading frame.
    track.Finish();
    perf::ScopeStage audio(perf::Stage::Audio);
    UpdateAudio();
    audio.Finish();
    perf::ScopeStage present(perf::Stage::Present);
    if (PerfFramesEnabled()) RecordPresentRoute(true);
    ::nfs::render::FrameRenderer::RenderFrame();
    present.Finish();
    perf::ScopeStage finish(perf::Stage::Finish);
    ::nfs::math::AdvanceRealTime();
    Global<unsigned>(NFS_AT(bss_00926018)) -= 1u;
    finish.Finish();
    perf::EndFrame(true);
}

}  // namespace nfs::game

NFS_BIND_CODE(0x00663d30, nfs::game::UpdateFrame);
NFS_DIAGNOSTIC_CODE(0x00663d30, nfs::game::UpdateFrame);
NFS_BIND_CODE(0x00663c90, nfs::game::UpdateLoadingFrame);
NFS_DIAGNOSTIC_CODE(0x00663c90, nfs::game::UpdateLoadingFrame);

NFS_BIND_CODE(0x0064a680, nfs::game::AdvanceFrameAnimation);
NFS_DIAGNOSTIC_CODE(0x0064a680, nfs::game::AdvanceFrameAnimation);
