#include "game/input/replay/bench_audio.h"
#include "platform/clock.h"
#include <atomic>
#include "game/runtime/flow/manager.h"
#include "game/lua/bindings/player_ai_control.h"
#include "game/race/status/race_publication.h"
#include "game/race/status/race_status.h"
#include "game/race/parameters/race_parameters.h"
#include "game/sim/interface_index_storage.h"
#include <time.h>
#include "game/math/scalar/random_state.h"
#include "game/string/string.h"
#include "game/input/replay/session.h"
#include "game/message/queues/registry.h"
#include "platform/debug_break.h"
#include "game/input/replay/print_stream.h"
#include "game/input/replay/replay_runtime_slots.h"
#include "game/runtime/process_shutdown.h"
#include "platform/render_gpu.h"
#include "platform/win32/render_fp_environment.h"
#include "core/log.h"
#include "core/config.h"
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <utility>
#include <vector>

#include "game/input/replay/joylog_buffer.h"
#include "game/file/legacy/file.h"
#include "game/time/clock.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/input/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::file {
int Exists(const char* path);
int GetSize(const char* path);
void* Open_65f680(void* path, unsigned mode, unsigned flags);
void* ReadWhole(const char* path, int* length, unsigned flags);
}
namespace nfs::input {
bool JoylogPutString_6606e0(void*, const char* text);
}
namespace nfs::world {
unsigned* bSetRandomSeed(unsigned key, unsigned* state);
}
namespace nfs::message {
float Fetch_626d30(unsigned key);
}

namespace nfs::replay {
bool benchEnabled = false;
bool benchFrontendV2 = false;
bool benchQueueIdentityV3 = false;
namespace {
unsigned benchFrames = 0, benchLimit = 0, benchVersion = 1;
bool audioReady = false, audioFirst = true;
unsigned audioDeadline = 0, audioSteps = 0;
unsigned audioFetchSerial = 0, audioNestedSteps = 0;
struct AudioFailureContext { unsigned kind = 0, stage = 0; void* caller = nullptr; };
thread_local AudioFailureContext audioFailureContext;
std::atomic<unsigned long long> audioBlockedNs{0}, audioProduced{0}, audioConsumed{0}, audioSilence{0};
void BenchAudioFrame();
thread_local bool benchAudioOwner = false;
constexpr unsigned kBenchManualV2Magic = 0x32564a42u; // BJV2, channel 1 DWORD.
constexpr unsigned kBenchManualV3Magic = 0x33564a42u; // BJV3, channel 1 DWORD.
constexpr unsigned kBenchManualV6Magic = 0x36564a42u;
constexpr unsigned kBenchAiV6Magic = 0x36494142u;
constexpr unsigned kBenchManualV5Magic = 0x35564a42u;
constexpr unsigned kBenchAiV5Magic = 0x35494142u;
constexpr unsigned kBenchAiV3Magic = 0x33494142u; // BAI3, channel 1 DWORD.

// External technical AI streams reserve a distinct identity contract. Old AIv2
// and manual stream selection remains separate and byte compatible.
unsigned SelectBenchAiVersion(const char* ai, const char* streamName) {
    const bool v2Name = std::strncmp(streamName, "bench-ai-v2-", 12) == 0;
    const bool v3Name = std::strncmp(streamName, "bench-ai-v3-", 12) == 0;
    const bool v6Name = std::strncmp(streamName, "bench-ai-v6-", 12) == 0;
    const bool v5Name = std::strncmp(streamName, "bench-ai-v5-", 12) == 0;
    if (!ai) return v2Name || v3Name || v5Name || v6Name || std::strncmp(streamName, "bench-ai-v4-", 12) == 0 ? ~0u : 0u;
    if (std::strcmp(ai, "career-sprint-v6") == 0 && v6Name) return 6u;
    if (std::strcmp(ai, "career-sprint-v5") == 0 && v5Name) return 5u;
    if (std::strcmp(ai, "career-sprint-v2") == 0 && v2Name) return 2u;
    if (std::strcmp(ai, "career-sprint-v3") == 0 && v3Name) return 3u;
    return ~0u;
}
char benchFinal[0x104]{}, benchPartial[0x104]{}, benchStop[0x104]{};
// Published only after validation; ordinary Joylog never reads this snapshot.
std::vector<unsigned char> benchReplayBytes;
char benchReplayName[201]{};
JoylogBuffer* benchReplayBuffer = nullptr;

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// Explicit opt-in for isolated AI benchmark deliveries.
bool benchAi = false, benchAiStarted = false, benchAiComplete = false;
const char* BenchAiVersionName() {
    return benchVersion == 6 ? "career-sprint-v6" :
           benchVersion == 5 ? "career-sprint-v5" :
           benchVersion == 3 ? "career-sprint-v3" :
           (benchFrontendV2 ? "career-sprint-v2" : "career-sprint-v1");
}
unsigned BenchStreamMagic() {
    if (benchAi) return benchVersion == 6 ? kBenchAiV6Magic : benchVersion == 5 ? kBenchAiV5Magic :
        (benchVersion == 3 ? kBenchAiV3Magic : 0x32494142u);
    if (benchVersion == 6) return kBenchManualV6Magic;
    if (benchVersion == 5) return kBenchManualV5Magic;
    return benchVersion == 3 ? kBenchManualV3Magic : kBenchManualV2Magic;
}
void* benchAiPlayer = nullptr;
void* benchAiOwner = nullptr;
void* benchAiControl = nullptr;
race::RaceStatus* benchAiRace = nullptr;
void* benchAiParameters = nullptr;
unsigned benchAiHandle = 0;
race::RacerInfo* benchAiRacer = nullptr;

template<class Fn> Fn* AiSlot(void* object, unsigned offset) {
    return *reinterpret_cast<Fn**>(static_cast<unsigned char*>(*static_cast<void**>(object)) + offset);
}
using AiObject = void* NFS_THISCALL(void*);
using AiFlag = unsigned char NFS_THISCALL(void*);
struct AiPlayer { void* player = nullptr; void* owner = nullptr; void* control = nullptr; };
AiPlayer CurrentAiPlayer() {
    using sim::RegisteredInterfaceIndices;
    const unsigned count = *reinterpret_cast<unsigned*>(RegisteredInterfaceIndices::Address(sim::kWorldPlayerCountOffset));
    if (count != 1) return {};
    auto** players = *reinterpret_cast<void***>(RegisteredInterfaceIndices::Address(sim::kWorldPlayerWordsOffset));
    if (!players || !players[0] || !AiSlot<AiFlag>(players[0], 8)(players[0])) return {};
    void* owner = AiSlot<AiObject>(players[0], 4)(players[0]);
    if (!owner) return {};
    auto* interfaces = *reinterpret_cast<sim::InterfaceRegistry**>(static_cast<unsigned char*>(owner) + 4);
    return {players[0], owner, interfaces ? interfaces->Find(CodeAddress(0x00403770u)) : nullptr};
}
bool SameAiOwner(const AiPlayer& current) {
    return current.player == benchAiPlayer && current.owner == benchAiOwner &&
           current.control && current.control == benchAiControl;
}
void ReleaseBenchAi() {
    if (!benchAiStarted || benchAiComplete) return;
    const auto current = CurrentAiPlayer();
    if (!SameAiOwner(current)) {
        LogInfo("BENCH_AI version=%s event=ownership-lost clear=skipped", BenchAiVersionName());
        return; // The former interface may already be destroyed.
    }
    lua::PlayerAIControl::Clear(0);
    LogInfo("BENCH_AI version=%s event=release forced=%u", BenchAiVersionName(), static_cast<unsigned>(AiSlot<AiFlag>(current.control, 0x0c)(current.control)));
}
unsigned long long BenchSteadyNs();
void CompleteBenchAi(race::RacerInfo* racer) {
    const auto current = CurrentAiPlayer();
    if (!SameAiOwner(current)) BenchFailure("AI finish ownership lost");
    ReleaseBenchAi();
    if (AiSlot<AiFlag>(current.control, 0x0c)(current.control)) BenchFailure("AI clear failed");
    benchAiComplete = true;
    if (benchFrontendV2)
        LogInfo("BENCH_AI version=%s event=natural-finish frame=%u handle=%08x checkpoint=%d steady_ns=%llu", BenchAiVersionName(), benchFrames, benchAiHandle, racer->checkpointIndex, BenchSteadyNs());
    else
        LogInfo("BENCH_AI version=career-sprint-v1 event=natural-finish frame=%u handle=%08x checkpoint=%d", benchFrames, benchAiHandle, racer->checkpointIndex);
}
unsigned long long BenchSteadyNs() {
#ifdef NFS_NATIVE_LINUX
    timespec now{};
    if (clock_gettime(CLOCK_MONOTONIC, &now) != 0) BenchFailure("cannot read benchmark monotonic clock");
    return static_cast<unsigned long long>(now.tv_sec) * 1000000000ull +
           static_cast<unsigned long long>(now.tv_nsec);
#else
    return 0; // Isolated benchmark sessions are rejected on other platforms.
#endif
}
void StepBenchAi() {
    if (!benchAi || benchAiComplete) return;
    auto* race = *reinterpret_cast<race::RaceStatus**>(race::PublishedRaceStatus::Address());
    const auto current = CurrentAiPlayer();
    if (benchAiStarted) {
        if (!SameAiOwner(current)) BenchFailure("AI player ownership lost");
        if (race != benchAiRace || !race || race->parameters != benchAiParameters)
            BenchFailure("AI race ownership lost");
        race::RacerInfo* racer = nullptr;
        if (race->racerCount > 0 && race->racerCount <= 16)
            for (int i = 0; i < race->racerCount; ++i)
                if (race->racers[i].racerHandle == benchAiHandle) racer = &race->racers[i];
        if (!racer || racer->ResolveVehicle() != current.owner) BenchFailure("AI racer ownership lost");
        if (racer->finished) {
            BenchFailure("AI racer finalized without route finish notification");
        } else if (race->racePhase != 1 || race->loadingFlag ||
                   static_cast<int>(NFS_OBJ(publishedGameFlow, .state)) != 6 ||
                   !AiSlot<AiFlag>(current.control, 0x0c)(current.control)) {
            BenchFailure("AI race ended or control cleared without natural finish");
        }
        return;
    }
    if (!race || static_cast<int>(NFS_OBJ(publishedGameFlow, .state)) != 6 ||
        race->loadingFlag || race->mode != 2 || race->racePhase != 1 ||
        !race->activelyRacing || !race->masterTimer.running || !current.control ||
        race->racerCount < 1 || race->racerCount > 16) return;
    const auto* parameters = static_cast<race::RaceParameters*>(race->parameters);
    if (!parameters || (!parameters->record && (!parameters->attributes || !parameters->attributes->collection)) || parameters->RaceType() != 0) return;
    race::RacerInfo* racer = nullptr;
    for (int i = 0; i < race->racerCount; ++i)
        if (race->racers[i].ResolveVehicle() == current.owner) {
            if (racer) BenchFailure("ambiguous local AI racer");
            racer = &race->racers[i];
        }
    if (!racer || !racer->racerHandle || racer->finished || !racer->raceTimer.running) return;
    if (AiSlot<AiFlag>(current.control, 0x0c)(current.control)) BenchFailure("AI already owned before activation");
    benchAiPlayer = current.player;
    benchAiOwner = current.owner;
    benchAiControl = current.control;
    benchAiRace = race;
    benchAiParameters = race->parameters;
    benchAiHandle = racer->racerHandle;
    benchAiRacer = racer;
    benchAiStarted = true;
    lua::PlayerAIControl::Force(0); // Native first-player selector, not an array index.
    if (!AiSlot<AiFlag>(current.control, 0x0c)(current.control)) BenchFailure("AI force failed");
    if (benchFrontendV2)
        LogInfo("BENCH_AI version=%s event=force frame=%u handle=%08x collection=%08x event_valid=%u event=%08x steady_ns=%llu", BenchAiVersionName(), benchFrames, benchAiHandle, parameters->CollectionKey(), parameters->record ? 1u : 0u, parameters->record ? parameters->record->eventHash : 0u, BenchSteadyNs());
    else
        LogInfo("BENCH_AI version=career-sprint-v1 event=force frame=%u handle=%08x collection=%08x event_valid=%u event=%08x", benchFrames, benchAiHandle, parameters->CollectionKey(), parameters->record ? 1u : 0u, parameters->record ? parameters->record->eventHash : 0u);
}

[[noreturn]] void BenchExit(unsigned code, const char* reason) {
    if (BenchAudioRequested()) AbortBenchAudioTransport();
    ReleaseBenchAi();
    if (!code && benchAi && !benchAiComplete) { code = 86; reason = "AI scenario lacks a natural finish"; }
    if (ConfiguredRenderBackend() == RenderBackend::Vulkan)
        ::nfs::platform::render::gpu::FlushVulkanPipelineCaches();
    if (audioReady && benchVersion == 6) LogInfo("BENCH_AUDIO_NESTED version=1 fetches=%u steps=%u policy=strict-native-polls", audioFetchSerial, audioNestedSteps);
    if (audioReady) LogInfo("BENCH_AUDIO version=2 steps=%u blocked_ns=%llu produced_bytes=%llu consumed_bytes=%llu silence_bytes=%llu performance_pacing=explicit", audioSteps, audioBlockedNs.load(), audioProduced.load(), audioConsumed.load(), audioSilence.load());
    LogInfo("BENCH_JOYLOG status=%s frames=%u reason=%s", code ? "failed" : "complete", benchFrames, reason);
    // Skip game exit callbacks, which can save state. The host exit hook still
    // retires renderer work and closes the diagnostic delivery's log.
    ::nfs::runtime::ProcessShutdown::ExitHost(code);
    std::_Exit(static_cast<int>(code));
}
bool BenchName(const char* value) {
    if (!value || std::strncmp(value, "bench-", 6) != 0 || std::strlen(value) > 200) return false;
    for (const char* p = value; *p; ++p) {
        if (!((*p >= 'a' && *p <= 'z') || (*p >= 'A' && *p <= 'Z') ||
              (*p >= '0' && *p <= '9') || *p == '-' || *p == '_' || *p == '.')) return false;
    }
    return std::strstr(value, "..") == nullptr;
}
void ValidateBenchInput(const char* name) {
    ::nfs::platform::render::detail::ScopedNativeFpEnvironment saved;
    auto* input = std::fopen(name, "rb");
    if (!input) BenchFailure("cannot open replay");
    unsigned char prefix[5]{};
    const auto prefixSize = std::fread(prefix, 1, sizeof prefix, input);
    const unsigned magic = static_cast<unsigned>(prefix[1]) |
        (static_cast<unsigned>(prefix[2]) << 8) |
        (static_cast<unsigned>(prefix[3]) << 16) |
        (static_cast<unsigned>(prefix[4]) << 24);
    const bool tagged = prefixSize == sizeof prefix && prefix[0] == 0x41;
    const unsigned expectedMagic = BenchStreamMagic();
    if (benchFrontendV2 && (!tagged || magic != expectedMagic))
        BenchFailure("manual benchmark version magic missing or wrong stream family");
    if (!benchFrontendV2 && tagged &&
        (magic == kBenchManualV2Magic || magic == kBenchManualV3Magic ||
         magic == 0x31494142u || magic == 0x32494142u || magic == kBenchAiV3Magic ||
         magic == kBenchAiV5Magic || magic == kBenchManualV5Magic ||
         magic == kBenchAiV6Magic || magic == kBenchManualV6Magic ||
         magic == 0x34494142u || magic == 0x34564a42u))
        BenchFailure("versioned manual/AI stream cannot be replayed as legacy v1");
    if (std::fseek(input, 0, SEEK_SET)) BenchFailure("cannot rewind replay header");
    std::vector<unsigned char> validated;
    unsigned bytes = 0;
    int header;
    while ((header = std::fgetc(input)) != EOF) {
        const unsigned width = static_cast<unsigned>(header) >> 4;
        if ((header & 15) >= (benchVersion == 6 ? 15u : 14u) ||
            ((header & 15) == 14u && width != 4u) || width > 4 || ((header & 15) == 11 && width != 1) ||
            bytes > 64u * 1024u * 1024u - (1u + width))
            BenchFailure("invalid record or replay exceeds 64 MiB");
        bytes += 1u + width;
        validated.push_back(static_cast<unsigned char>(header));
        for (unsigned i = 0; i < width; ++i) {
            const int value = std::fgetc(input);
            if (value == EOF) BenchFailure("truncated record");
            validated.push_back(static_cast<unsigned char>(value));
        }
    }
    const bool failed = std::ferror(input) != 0;
    std::fclose(input);
    if (failed || !bytes) BenchFailure("empty replay or read failure");
    benchReplayBytes = std::move(validated);
    std::strcpy(benchReplayName, name);
}
const char* PrepareBench(bool& playback) {
    const char* record = std::getenv("NFS_BENCH_RECORD");
    const char* replay = std::getenv("NFS_BENCH_REPLAY");
    if (!record && !replay) return nullptr;
    ::nfs::platform::render::detail::ScopedNativeFpEnvironment saved;
    benchEnabled = true;
#ifndef NFS_NATIVE_LINUX
    BenchFailure("bench runner currently supports isolated native Linux deliveries only");
#endif
    if ((record && replay) || !BenchName(record ? record : replay))
        BenchFailure("select exactly one safe bench- filename");
    const char* version = std::getenv("NFS_BENCH_VERSION");
    if (version && std::strcmp(version, "1") != 0 && std::strcmp(version, "2") != 0 &&
        std::strcmp(version, "3") != 0 && std::strcmp(version, "5") != 0 && std::strcmp(version, "6") != 0)
        BenchFailure("NFS_BENCH_VERSION must be 1, 2, 3 or 5");
    benchVersion = version ? static_cast<unsigned>(version[0] - '0') : 1u;
    benchFrontendV2 = benchVersion >= 2;
    const char* ai = std::getenv("NFS_BENCH_AI");
    benchAi = ai != nullptr;
    const char* streamName = record ? record : replay;
    const unsigned aiVersion = SelectBenchAiVersion(ai, streamName);
    if (aiVersion == ~0u)
        BenchFailure("AI opt-in and versioned stream name must match");
    if (benchAi) { benchVersion = aiVersion; benchFrontendV2 = true; }
    if ((benchVersion >= 5) != BenchAudioRequested())
        BenchFailure("audio stream version must be explicitly selected before startup");

    auto* marker = std::fopen(".nfsmw-bench-isolated", "rb");
    if (!marker || !std::getenv("XDG_DATA_HOME") || !std::getenv("XDG_CONFIG_HOME"))
        BenchFailure("use an isolated diagnostic delivery and XDG directories");
    std::fclose(marker);
    const char* limit = std::getenv("NFS_BENCH_FRAMES");
    char* end = nullptr;
    errno = 0;
    const auto frames = limit ? std::strtoul(limit, &end, 10) : 0;
    if ((limit && (*limit < '0' || *limit > '9' || *end || !frames ||
                   errno == ERANGE || frames > 0xfffffffeul)) ||
        (!limit && replay))
        BenchFailure("replay needs NFS_BENCH_FRAMES=1..4294967294; record may use a stop file");
    benchLimit = static_cast<unsigned>(frames);
    playback = replay != nullptr;
    if (replay) {
        ValidateBenchInput(replay);
        return replay;
    }
    std::strcpy(benchFinal, record);
    std::snprintf(benchPartial, sizeof benchPartial, "%s.partial", record);
    std::snprintf(benchStop, sizeof benchStop, "%s.stop", record);
    if (auto* existing = std::fopen(benchFinal, "rb")) {
        std::fclose(existing);
        BenchFailure("recording destination already exists");
    }
    auto* output = std::fopen(benchPartial, "wbx");
    if (!output) BenchFailure("cannot exclusively create partial recording");
    if (std::fclose(output)) BenchFailure("cannot close partial recording");
    return benchPartial;
}
}  // namespace

bool BenchAudioRequested() {
#ifndef NFS_NATIVE_LINUX
    return false;
#else
    static const bool enabled = [] {
        const char* version = std::getenv("NFS_BENCH_VERSION");
        const bool record = std::getenv("NFS_BENCH_RECORD") != nullptr;
        const bool play = std::getenv("NFS_BENCH_REPLAY") != nullptr;
        return version && (std::strcmp(version, "5") == 0 || std::strcmp(version, "6") == 0) && record != play;
    }();
    return enabled;
#endif
}
bool BenchAudioReady() { return audioReady; }
__attribute__((noinline, noipa)) unsigned BenchAudioExchange(unsigned kind, unsigned value) {
    if (!audioReady || !benchAudioOwner) BenchFailure("audio ingress outside initialized owner phase");
    if (benchVersion == 6 && CurrentSession().IsRecording() &&
        CurrentSession().RecordingPosition() > 64u * 1024u * 1024u - 10u)
        BenchFailure("B6 audio ingress exceeds 64 MiB stream");
    const int savedErrno = errno;
    ::nfs::platform::render::detail::ScopedNativeFpEnvironment saved;
    auto& session = CurrentSession();
    audioFailureContext = {kind, 1u, __builtin_return_address(0)};
    session.RecordOrCheck(kind, 32, 12);
    audioFailureContext.stage = 2u;
    const unsigned answer = session.Exchange(value, 32, 12);
    audioFailureContext = {};
    errno = savedErrno;
    return answer;
}
void BenchAudioBlocked(unsigned long long ns) { audioBlockedNs.fetch_add(ns, std::memory_order_relaxed); }
void BenchAudioTransport(unsigned produced, unsigned consumed, unsigned silence) {
    audioProduced.fetch_add(produced, std::memory_order_relaxed);
    audioConsumed.fetch_add(consumed, std::memory_order_relaxed);
    audioSilence.fetch_add(silence, std::memory_order_relaxed);
}
unsigned BenchAudioTicks(unsigned kind) {
    const int savedErrno = errno;
    ::nfs::platform::render::detail::ScopedNativeFpEnvironment saved;
    const unsigned value = CurrentSession().IsRecording() ? platform::MultimediaTicks() : 0;
    const unsigned answer = BenchAudioExchange(kind, value);
    errno = savedErrno;
    return answer;
}
namespace {
void BenchAudioFrame() {
    if (!audioReady) return;
    if (benchVersion == 6 && audio::BenchAudioStepActive())
        BenchFailure("B6 frame audio progress reentered mixer");
    CaptureBenchAudioDeviceInputs();
    const unsigned tick = BenchAudioTicks(1);
    if (audioFirst || static_cast<int>(tick - audioDeadline) >= 0) {
        audioFirst = false;
        audioDeadline = tick + 10u;
        ++audioSteps;
        audio::ServiceBenchAudioStep(tick);
    }
}
}

namespace {
constexpr unsigned kFetchProgress = 0xb6000001u, kFetchComplete = 0xb6000002u;
bool PeekFetchControl(unsigned& tag, unsigned& serial) {
    auto* buffer = PlaybackBuffer();
    if (!buffer || buffer->position < 0) BenchFailure("B6 fetch cursor missing");
    const auto at = static_cast<unsigned>(buffer->position);
    if (at >= benchReplayBytes.size() || benchReplayBytes[at] != 0x4eu) return false;
    if (benchReplayBytes.size() - at < 10u || benchReplayBytes[at + 5u] != 0x4eu)
        BenchFailure("B6 fetch truncated control");
    std::memcpy(&tag, benchReplayBytes.data() + at + 1u, 4);
    std::memcpy(&serial, benchReplayBytes.data() + at + 6u, 4);
    if (tag != kFetchProgress && tag != kFetchComplete)
        BenchFailure("B6 fetch invalid control tag");
    return true;
}
void FetchControl(unsigned tag, unsigned serial) {
    auto& session = CurrentSession();
    auto* output = CaptureBuffer();
    if (session.IsRecording() && (!output || output->position < 0 ||
        static_cast<unsigned>(output->position) > 64u * 1024u * 1024u - 10u))
        BenchFailure("B6 fetch exceeds 64 MiB stream");
    session.RecordOrCheck(tag, 32, 14);
    session.RecordOrCheck(serial, 32, 14);
}
void FetchStep(BenchAudioFetchScope& scope, unsigned tick, bool recording) {
    if (audio::BenchAudioStepActive() || !BenchAudioTransportIdle() || !audio::BenchAudioNestedLibraryIdle())
        BenchFailure("B6 nested fetch progress inside held mixer/transport");
    FetchControl(kFetchProgress, scope.serial);
    CaptureBenchAudioDeviceInputs();
    tick = BenchAudioExchange(4u, recording ? tick : 0u);
    if (!audioFirst && static_cast<int>(tick - audioDeadline) < 0)
        BenchFailure("B6 nested fetch sampled tick precedes owner deadline");
    audioFirst = false;
    audioDeadline = tick + 10u;
    ++audioSteps;
    ++audioNestedSteps;
    scope.progressed = true;
    audio::ServiceBenchAudioStep(tick);
}
}
void BeginBenchAudioFetch(BenchAudioFetchScope& scope) {
    if (!audioReady || benchVersion != 6) return;
    if (!benchAudioOwner) BenchFailure("B6 movie fetch outside audio owner");
    if (++audioFetchSerial == 0) BenchFailure("B6 fetch serial overflow");
    scope.serial = audioFetchSerial;
}
void ServiceBenchAudioFetch(BenchAudioFetchScope& scope) {
    if (!scope.serial) return;
    const bool recording = CurrentSession().IsRecording();
    // The first genuine null/dry-false poll is sampled, then one in 64.
    // This local mask emits no tokens and cannot change a native return.
    if (recording && (scope.polls++ & 63u) != 0u) return;
    if (!recording) {
        unsigned tag, serial;
        if (!PeekFetchControl(tag, serial) || serial > scope.serial || tag == kFetchComplete) return;
        if (serial < scope.serial) BenchFailure("B6 fetch missed prior progress site");
    }
    const int savedErrno = errno;
    ::nfs::platform::render::detail::ScopedNativeFpEnvironment saved;
    if (recording) {
        const unsigned tick = platform::MultimediaTicks();
        if (audioFirst || static_cast<int>(tick - audioDeadline) >= 0)
            FetchStep(scope, tick, true);
    } else {
        unsigned tag, serial;
        if (PeekFetchControl(tag, serial)) {
            if (serial < scope.serial) BenchFailure("B6 fetch missed prior progress site");
            if (serial == scope.serial && tag == kFetchProgress) FetchStep(scope, 0u, false);
        }
    }
    errno = savedErrno;
}
void EndBenchAudioFetch(BenchAudioFetchScope& scope) {
    if (!scope.serial) return;
    const int savedErrno = errno;
    ::nfs::platform::render::detail::ScopedNativeFpEnvironment saved;
    if (CurrentSession().IsRecording()) {
        if (scope.progressed) FetchControl(kFetchComplete, scope.serial);
    } else {
        // Never pump while holding a returned block, or replay skipped native polls.
        // Earlier readiness is supported only when its original callback work has
        // already consumed every recorded progress token at a real starvation site.
        unsigned tag, serial;
        const bool control = PeekFetchControl(tag, serial);
        if (control && serial < scope.serial)
            BenchFailure("B6 fetch missed prior completion site");
        if (control && serial == scope.serial) {
            if (tag == kFetchProgress)
                BenchFailure("B6 fetch ready before recorded starvation progress");
            if (!scope.progressed)
                BenchFailure("B6 fetch completion without progress");
            FetchControl(tag, serial);
        } else if (scope.progressed) {
            BenchFailure("B6 fetch completion blocked by native callback schedule");
        }
    }
    scope.serial = 0;
    errno = savedErrno;
}

// Producer notification runs after the native route finish, awards and music
// publication, before a later frame can destroy its racer record.
void BenchAiNaturalFinish(race::RacerInfo* racer) {
    if (!benchEnabled || !benchAi || !benchAiStarted || benchAiComplete || racer != benchAiRacer) return;
    auto* status = *reinterpret_cast<race::RaceStatus**>(race::PublishedRaceStatus::Address());
    if (status != benchAiRace || !status || status->parameters != benchAiParameters ||
        racer->racerHandle != benchAiHandle || !racer->finished)
        BenchFailure("AI natural finish identity mismatch");
    if (!racer->finished || racer->stopFlags[1] || racer->stopFlags[2])
        BenchFailure("AI route finish notification has invalid terminal flags");
    CompleteBenchAi(racer);
}

[[noreturn]] void BenchFailure(const char* reason) {
    if (audioFailureContext.stage != 0u)
        LogError("BENCH_AUDIO_FAILURE kind=%u stage=%u caller=%p frame=%u steps=%u deadline=%u reason=%s", audioFailureContext.kind, audioFailureContext.stage, audioFailureContext.caller, benchFrames, audioSteps, audioDeadline, reason);
    BenchExit(86, reason);
}
bool CopyValidatedBenchWindow(JoylogBuffer& buffer, int from, int length) {
    if (!benchEnabled || &buffer != benchReplayBuffer) return false;
    if (std::strcmp(buffer.path, benchReplayName) != 0 || buffer.streamEnd < 0 ||
        static_cast<unsigned>(buffer.streamEnd) != benchReplayBytes.size() ||
        from < 0 || length <= 0 || static_cast<unsigned>(length) > sizeof(buffer.data) ||
        static_cast<unsigned>(from) > benchReplayBytes.size() ||
        static_cast<unsigned>(length) > benchReplayBytes.size() - static_cast<unsigned>(from))
        BenchFailure("validated replay window mismatch");
    std::memcpy(buffer.data, benchReplayBytes.data() + from, static_cast<unsigned>(length));
    return true;
}
void ReleaseValidatedBenchInput(const JoylogBuffer* buffer) {
    if (buffer != benchReplayBuffer) return;
    benchReplayBuffer = nullptr;
    benchReplayName[0] = '\0';
    std::vector<unsigned char>{}.swap(benchReplayBytes);
}
void BenchFrameBoundary() {
    if (!benchEnabled) return;
    auto& session = CurrentSession();
    if (benchFrames == 0xfffffffeu) BenchFailure("frame counter limit reached");
    ++benchFrames;
    StepBenchAi();
    BenchAudioFrame();
    if (session.IsRecording()) {
        // Keep the bounded legacy recording window instead of flushing each
        // frame. Position includes held bytes, so the stream cap still applies.
        if (session.RecordingPosition() > 64u * 1024u * 1024u)
            BenchFailure("recording exceeds 64 MiB");
        bool stop = false;
        // Poll first at frame 1, then every 16 completed frames. Owner stop is
        // delayed by at most 16 completed frames; no clock or filesystem query
        // is needed on the other recording frames or in frame-limit mode.
        if (!benchLimit && ((benchFrames - 1u) & 15u) == 0) {
            ::nfs::platform::render::detail::ScopedNativeFpEnvironment saved;
            if (auto* marker = std::fopen(benchStop, "rb")) {
                std::fclose(marker);
                stop = true;
            }
        }
        if ((benchLimit && benchFrames == benchLimit) || stop) {
            session.Flush();
            ::nfs::platform::render::detail::ScopedNativeFpEnvironment saved;
            // The legacy writer closes each segment and has no success return.
            // Check the aggregate host length after the final flush: any lost
            // or short segment prevents publication of the partial recording.
            auto* output = std::fopen(benchPartial, "rb");
            if (!output || std::fseek(output, 0, SEEK_END)) BenchFailure("recording flush failed");
            const long size = std::ftell(output);
            const bool closeFailed = std::fclose(output) != 0;
            if (closeFailed || size < 0 || size > 64 * 1024 * 1024 ||
                static_cast<unsigned long>(size) != session.RecordingPosition())
                BenchFailure("recording length differs from flushed stream");
            std::error_code error;
            std::filesystem::create_hard_link(benchPartial, benchFinal, error);
            if (error) BenchFailure("cannot publish recording without overwrite");
            std::filesystem::remove(benchPartial, error);
            BenchExit(0, "recorded");
        }
    } else if (session.IsPlaying()) {
        const auto* input = PlaybackBuffer();
        const bool eof = input && input->position == input->streamEnd;
        if (benchFrames == benchLimit) {
            if (!eof) BenchFailure("frame limit reached before replay EOF");
            BenchExit(0, "replayed");
        }
        if (eof) BenchFailure("replay EOF before expected frame count");
    } else BenchFailure("replay stopped before frame boundary");
}

// 0x0064C9A0 and 0x0064C9B0 return the entire DWORD.
unsigned CaptureStateWord() { return CaptureState(); }
unsigned PlaybackStateWord() { return PlaybackState(); }

ReplaySession& CurrentSession() {
    static ReplaySession session(
        Global<unsigned>(NFS_AT(bss_009258C8)),
        PlaybackState(), CaptureState(), PlaybackBuffer(), CaptureBuffer());
    return session;
}

void ReplaySession::Initialize() {
    bool benchPlayback = false;
    if (const char* name = PrepareBench(benchPlayback)) {
        benchAudioOwner = true;
        // Never mix pre-existing native identities into a version 3 stream.
        // Startup initializes replay before JoyInput and the gameplay queues.
        if (benchVersion >= 3) {
            if (message::ActionQueueRegistry::Current().Count() != 0)
                BenchFailure(benchAi ? "AI v3 must start before any action queue" : "manual v3 must start before any action queue");
            benchQueueIdentityV3 = true;
        }
        if (benchPlayback) {
            input_ = JoylogBuffer::Create(name, file::GetSize(name));
            if (!input_ || input_->streamEnd <= 0) BenchFailure("cannot initialize replay buffer");
            if (static_cast<unsigned>(input_->streamEnd) != benchReplayBytes.size())
                BenchFailure("replay size changed after validation");
            benchReplayBuffer = input_;
            playback_ = 1;
        } else {
            output_ = JoylogBuffer::Create(name, 0);
            if (!output_) BenchFailure("cannot initialize recording buffer");
            capture_ = 1;
        }
        if (benchAi) LogInfo("BENCH_AI version=%s scenario=technical-ai-driven manual-acceptance=no cursor_stream=1", BenchAiVersionName());
        if (benchFrontendV2) {
            RecordOrCheck(BenchStreamMagic(), 32, 1);
            if (benchVersion == 6)
                LogInfo("BENCH_JOYLOG_FORMAT version=6 family=%s cursor_stream=1 queue_identity=exclude-self-v1 audio_ingress=owner-snapshot-v3 nested_progress=avfetch-v1", benchAi ? "technical-ai" : "manual");
            else if (benchVersion == 5)
                LogInfo("BENCH_JOYLOG_FORMAT version=5 family=%s cursor_stream=1 queue_identity=exclude-self-v1 audio_ingress=owner-snapshot-v2", benchAi ? "technical-ai" : "manual");
            else if (benchVersion == 3)
                LogInfo("BENCH_JOYLOG_FORMAT version=3 family=%s cursor_stream=1 queue_identity=exclude-self-v1", benchAi ? "technical-ai" : "manual");
            else if (benchAi)
                LogInfo("BENCH_JOYLOG_FORMAT version=2 family=technical-ai cursor_stream=1");
            else
                LogInfo("BENCH_JOYLOG_FORMAT version=2 family=manual cursor_stream=1");
        }
        if (benchVersion >= 5) audioReady = true;
        return;
    }
    if (requested_ == 0) return;
    char path[0x104];
    CopyText(path, reinterpret_cast<const char*>(NFS_AT(rdata_008A8E34)));
    if (path[0] != '\0' && file::Exists(path) != 0) {
        file::Open_65f680(path, 1u, 1u);
        const int size = file::GetSize(path);
        input_ = JoylogBuffer::Create(path, size);
        playback_ = 1;
        return;
    }
    const char* const capture = reinterpret_cast<const char*>(NFS_AT(rdata_008A8E20));
    output_ = JoylogBuffer::Create(capture, 0);
    capture_ = 1;
    auto* const handle = static_cast<file::FileHandle*>(file::Open_65f680(
        const_cast<char*>(capture), 6u, 1u));
    if (handle != nullptr) {
        file::Close(handle);
        return;
    }
    capture_ = 0;
}

unsigned ReplaySession::Read(unsigned bits, unsigned channel) {
    if (!IsPlaying()) return 0;
    if (benchEnabled && (!input_ || input_->position >= input_->streamEnd))
        BenchFailure("unexpected replay EOF");
    const unsigned value = input_->GetData(bits, channel);
    // GetData can alter global state: use the current buffer after it returns.
    if (!benchEnabled && input_->position >= input_->streamEnd && IsPlaying()) {
        input_ = nullptr;
        playback_ = 0;
    }
    return value;
}

int ReplaySession::Record(unsigned value, int bits, unsigned channel) {
    return IsRecording() ? JoylogBuffer::AddData(output_, value, bits, channel) : 0;
}

int ReplaySession::ReadSigned(unsigned bits, unsigned channel) {
    const unsigned shift = (32u - bits) & 31u;
    return static_cast<int>(Read(bits, channel) << shift) >> shift;
}

void ReplaySession::ReadBytes(unsigned char* bytes, int count, unsigned channel) {
    for (int index = 0; index < count; ++index) {
        bytes[index] = static_cast<unsigned char>(Read(8u, channel));
    }
}

unsigned ReplaySession::RecordOrCheck(unsigned value, unsigned bits, unsigned channel) {
    if (IsRecording()) {
        return static_cast<unsigned>(JoylogBuffer::AddData(output_, value, static_cast<int>(bits), channel));
    }
    if (!IsPlaying()) return 0;
    const unsigned recorded = Read(0x20u, channel);
    if (recorded != value) {
        if (benchEnabled) BenchFailure("replay value mismatch");
        ::nfs::platform::BreakIntoDebugger();
    }
    return recorded;
}

void ReplaySession::StopPlayback() {
    if (benchEnabled) BenchFailure("replay stopped");
    if (IsPlaying()) {
        input_ = nullptr;
        playback_ = 0;
    }
}

void ReplaySession::Flush() {
    if (output_ != nullptr) output_->Flush();
}

void ReplaySession::ScanNearby() const {
    if (input_ != nullptr) Keep(input_->ScanNearby());
    if (output_ != nullptr) Keep(output_->ScanNearby());
}

unsigned ReplaySession::RecordingPosition() const {
    return IsRecording() ? static_cast<unsigned>(output_->position) : 0;
}

void* ReplaySession::LoadInputFile(int* length) const {
    return file::ReadWhole(input_->path, length, 0x40);
}

void ReplaySession::VerifyCounters(unsigned total, unsigned counted,
                                    unsigned randomState, unsigned saved) {
    const unsigned values[] = {total, counted, randomState, saved};
    if (!IsPlaying()) {
        for (unsigned value : values) {
            if (!IsRecording()) return;
            Record(static_cast<unsigned short>(value), 0x10, 4);
        }
        return;
    }
    int differences = static_cast<unsigned short>(total) !=
                      static_cast<unsigned short>(Read(0x10, 4));
    for (unsigned index = 1; index < 4; ++index) {
        if (static_cast<unsigned>(static_cast<unsigned short>(values[index])) != Read(0x10, 4)) {
            ++differences;
        }
    }
    if (differences != 0) {
        if (benchEnabled) BenchFailure("frame checksum mismatch");
        ::nfs::platform::BreakIntoDebugger();
        StopPlayback();
    }
}

void ReplaySession::RecordFrame(unsigned ticks, unsigned frame) {
    if (!IsRecording()) return;
    JoylogBuffer::AddData(output_, ticks, 0x10, 3u);
    if (IsRecording()) JoylogBuffer::AddData(output_, frame, 4, 5u);
}

void ReplaySession::RecordBytes(const signed char* bytes, int count, unsigned channel) {
    for (int index = 0; index < count; ++index) {
        // A write may change the capture flag or replace the output buffer.
        if (IsRecording()) {
            JoylogBuffer::AddData(output_, static_cast<unsigned>(bytes[index]), 8, channel);
        }
    }
}

unsigned ReplaySession::Exchange(unsigned value, unsigned bits, unsigned channel) {
    if (IsPlaying()) value = Read(bits, channel);
    Record(value, static_cast<int>(bits), channel);
    return value;
}

float ReplaySession::ExchangeFloatBits(unsigned valueBits, unsigned channel) {
    // Playback replaces the input before any floating-point operation on it.
    float value;
    if (IsPlaying()) {
        value = message::Fetch_626d30(channel);
    } else {
        __builtin_memcpy(&value, &valueBits, sizeof(value));
    }
    if (IsRecording()) {
        unsigned bits;
        __builtin_memcpy(&bits, &value, sizeof(bits));
        Record(bits, 0x20, channel);
    }
    return value;
}

void ReplaySession::SeedRandom() {
    auto* const state = &::nfs::math::RandomSeed();
    if (IsPlaying()) {
        world::bSetRandomSeed(Read(0x20u, 0xau), state);
        return;
    }
    const unsigned seed = time::ReadTicker() + 0x12345678u;
    Record(seed, 0x20, 0xau);
    world::bSetRandomSeed(seed, state);
}

void InitializeReplay() {
    ReplaySession& session = CurrentSession();
    session.Initialize();
    if (session.IsRecording()) {
        string::SetDebugTextHandlerAddress(
            reinterpret_cast<unsigned>(&input::JoylogPutString_6606e0));
    } else if (session.IsPlaying()) {
        ReplayPrintStream::DrainFile();
    }
    WriteReplayHeader();
}
}  // namespace nfs::replay

// Binary entry points for callers that still use the original signatures.
namespace nfs::input {
unsigned GetData_660100(unsigned bits, unsigned channel) {
    return replay::CurrentSession().Read(bits, channel);
}
void AddData_660230(const signed char* bytes, int count, int channel) {
    replay::CurrentSession().RecordBytes(bytes, count, static_cast<unsigned>(channel));
}
void Init_660530() { replay::CurrentSession().Initialize(); }
int ReadSigned_660160(unsigned bits, unsigned channel) {
    return replay::CurrentSession().ReadSigned(bits, channel);
}
unsigned RecordOrCheck_6604e0(unsigned value, unsigned bits, unsigned channel) {
    return replay::CurrentSession().RecordOrCheck(value, bits, channel);
}
}  // namespace nfs::input

namespace nfs::sweep23 {
void ReadBytes_660190(unsigned char* bytes, int count, void* channel) {
    replay::CurrentSession().ReadBytes(bytes, count, reinterpret_cast<unsigned>(channel));
}
}

namespace nfs::frontend {
void ReportChange_660200(void* value, void* bits, void* channel) {
    replay::CurrentSession().Record(reinterpret_cast<unsigned>(value),
        static_cast<int>(reinterpret_cast<unsigned>(bits)), reinterpret_cast<unsigned>(channel));
}
void* ResolveThenReport_660270(void* value, void* bits, void* channel) {
    return reinterpret_cast<void*>(replay::CurrentSession().Exchange(
        reinterpret_cast<unsigned>(value), reinterpret_cast<unsigned>(bits),
        reinterpret_cast<unsigned>(channel)));
}
}  // namespace nfs::frontend

namespace nfs::dead {
void InitJoylog_660910() { replay::InitializeReplay(); }
void SeedRandomNumber() { replay::CurrentSession().SeedRandom(); }
}  // namespace nfs::dead

NFS_BIND_CODE(0x00660100, nfs::input::GetData_660100);
NFS_DIAGNOSTIC_CODE(0x00660100, nfs::input::GetData_660100);
NFS_BIND_CODE(0x00660200, nfs::frontend::ReportChange_660200);
NFS_DIAGNOSTIC_CODE(0x00660200, nfs::frontend::ReportChange_660200);
NFS_BIND_CODE(0x00660230, nfs::input::AddData_660230);
NFS_DIAGNOSTIC_CODE(0x00660230, nfs::input::AddData_660230);
NFS_BIND_CODE(0x00660270, nfs::frontend::ResolveThenReport_660270);
NFS_DIAGNOSTIC_CODE(0x00660270, nfs::frontend::ResolveThenReport_660270);
NFS_BIND_CODE(0x00660530, nfs::input::Init_660530);
NFS_DIAGNOSTIC_CODE(0x00660530, nfs::input::Init_660530);
NFS_BIND_CODE(0x00660910, nfs::dead::InitJoylog_660910);
NFS_DIAGNOSTIC_CODE(0x00660910, nfs::dead::InitJoylog_660910);
NFS_BIND_CODE(0x00661430, nfs::dead::SeedRandomNumber);
NFS_DIAGNOSTIC_CODE(0x00661430, nfs::dead::SeedRandomNumber);
NFS_BIND_CODE(0x00660160, nfs::input::ReadSigned_660160);
NFS_DIAGNOSTIC_CODE(0x00660160, nfs::input::ReadSigned_660160);
NFS_BIND_CODE(0x00660190, nfs::sweep23::ReadBytes_660190);
NFS_DIAGNOSTIC_CODE(0x00660190, nfs::sweep23::ReadBytes_660190);
NFS_BIND_CODE(0x006604e0, nfs::input::RecordOrCheck_6604e0);
NFS_DIAGNOSTIC_CODE(0x006604e0, nfs::input::RecordOrCheck_6604e0);

NFS_BIND_CODE(0x0064c9a0, nfs::replay::CaptureStateWord);
NFS_DIAGNOSTIC_CODE(0x0064c9a0, nfs::replay::CaptureStateWord);
NFS_BIND_CODE(0x0064c9b0, nfs::replay::PlaybackStateWord);
NFS_DIAGNOSTIC_CODE(0x0064c9b0, nfs::replay::PlaybackStateWord);
