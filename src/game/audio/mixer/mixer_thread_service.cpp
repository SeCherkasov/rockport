#include "game/input/replay/bench_audio.h"
#include <cerrno>
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/audio/voices/audio_voice_lane_storage.h"
#include "game/audio/device/audio_settings_page_storage.h"
#include "game/audio/device/audio_callback_registry_storage.h"
#include "game/audio/device/audio_library_mutex.h"
#include "game/audio/device/sound_playback_device.h"
#include "game/runtime/exit_registry.h"
#include "game/audio/mixer/mixer_thread_service.h"
#include "game/audio/memory/audio_record_arena.h"
#include "platform/clock.h"
#include "platform/threads.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::replay { [[noreturn]] void BenchFailure(const char* reason); }

namespace nfs::audio {
void ZeroFill_822050(void*, int);
namespace {
bool benchStepStarted = false;
thread_local bool benchStepActive = false;
struct alignas(16) BenchMixerEnvironment { unsigned char state[512]; };
BenchMixerEnvironment benchMixerEnvironment{};
int benchMixerErrno = 0;
__attribute__((noinline, noipa)) void SaveMixerEnvironment(BenchMixerEnvironment& state) {
    asm volatile("fxsave %0" : "=m"(state) : : "memory");
}
__attribute__((noinline, noipa)) void RestoreMixerEnvironment(const BenchMixerEnvironment& state) {
    asm volatile("fxrstor %0" : : "m"(state) : "memory", "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}
using Word = unsigned __attribute__((may_alias));
using Half = short __attribute__((may_alias));
using Float = float __attribute__((may_alias));
volatile MixerThreadFlags& Flags() {
    return *reinterpret_cast<volatile MixerThreadFlags*>(NFS_AT(bss_009C2010));
}
volatile MixerThreadHandle& Thread() {
    return *reinterpret_cast<volatile MixerThreadHandle*>(NFS_AT(bss_009C22E8));
}
using MixerHook = int(*)();
MixerHook BeforeStep() {
    return *reinterpret_cast<MixerHook volatile*>(NFS_AT(bss_009C2248));
}
MixerHook AfterStep() {
    return *reinterpret_cast<MixerHook volatile*>(NFS_AT(bss_009C224C));
}
volatile Word& VoiceRecords() { return *reinterpret_cast<volatile Word*>(NFS_AT(bss_009C2014)); }
int VoiceCount() { return *reinterpret_cast<volatile Half*>(NFS_ADDR(AudioCallbackState().library.voiceCount)); }
volatile Float& DevicePhase() { return *reinterpret_cast<volatile Float*>(NFS_ADDR(AudioVoiceLaneState().playback.leadMilliseconds)); }
float Constant(unsigned address) { return *reinterpret_cast<const Float*>(address); }
using LockHook = int(*)();
LockHook EnterHook() { return *reinterpret_cast<LockHook volatile*>(NFS_ADDR(AudioVoiceLaneState().enterHook)); }
LockHook LeaveHook() { return *reinterpret_cast<LockHook volatile*>(NFS_ADDR(AudioVoiceLaneState().leaveHook)); }
}

bool BenchAudioStepActive() { return benchStepActive; }
bool BenchAudioNestedLibraryIdle() {
    // Inspect retained platform mutex metadata; never acquire either audio lock.
    const unsigned library = *reinterpret_cast<volatile unsigned*>(NFS_AT(bss_009C230C));
    const unsigned registry = *reinterpret_cast<volatile unsigned*>(NFS_AT(bss_009C29CC));
    return replay::BenchAudioMutexAvailableForNested(library) &&
           replay::BenchAudioMutexAvailableForNested(registry);
}

void ServiceBenchAudioStep(unsigned tick) {
    if (benchStepActive) replay::BenchFailure("nested benchmark mixer reentry");
    if (Flags().running == 0 || PlaybackState().device == nullptr) return;
    // This is the environment the ordinary pthread worker inherits at Launch.
    // Preserve it between steps, separately from every owner caller's state.
    struct Step { BenchMixerEnvironment owner; int ownerErrno; unsigned tick;
        bool libraryHeld = false, completed = false; } step;
    step.ownerErrno = errno;
    step.tick = tick;
    SaveMixerEnvironment(step.owner);
    RestoreMixerEnvironment(benchMixerEnvironment);
    errno = benchMixerErrno;
    benchStepActive = true;
    platform::RunWithRuntimeCleanup([](void* raw) {
        auto& step = *static_cast<Step*>(raw);
        if (!benchStepStarted) {
            PlaybackState().currentTick = step.tick;
            benchStepStarted = true;
        }
        const auto before = BeforeStep();
        if (before != nullptr) before();
        PlaybackState().previousTick = PlaybackState().currentTick;
        PlaybackState().currentTick = replay::BenchAudioTicks(2);
        // Literal LockedStep provider order, with an unwind-only ownership bit.
        EnterHook()();
        step.libraryHeld = true;
        SoundPlaybackDevice::Service();
        step.libraryHeld = false;
        LeaveHook()();
        const auto after = AfterStep();
        if (after != nullptr) after();
        step.completed = true;
    }, [](void* raw) {
        auto& step = *static_cast<Step*>(raw);
        benchMixerErrno = errno;
        SaveMixerEnvironment(benchMixerEnvironment);
        platform::RunWithRuntimeCleanup([](void* raw) {
            auto& step = *static_cast<Step*>(raw);
            if (!step.completed) {
                replay::AbortBenchAudioTransport();
                if (step.libraryHeld) {
                    step.libraryHeld = false;
                    LeaveHook()();
                }
            }
        }, [](void* raw) {
            auto& step = *static_cast<Step*>(raw);
            benchStepActive = false;
            RestoreMixerEnvironment(step.owner);
            errno = step.ownerErrno;
        }, &step);
    }, &step);
}

int MixerThreadService::LockedStep() {
    EnterHook()();
    SoundPlaybackDevice::Service();
    return LeaveHook()();
}

unsigned NFS_STDCALL MixerThreadService::Run(void*) {
    platform::BeginTimerPeriod(1u);
    auto* const now = platform::CaptureMultimediaTicks();
    unsigned deadline = now();
    const bool running = Flags().running != 0;
    PlaybackState().currentTick = deadline;
    if (running) {
        do {
            const auto before = BeforeStep();
            if (before != nullptr) before();
            PlaybackState().previousTick = PlaybackState().currentTick;
            PlaybackState().currentTick = now();
            LockedStep();
            deadline += 10u;
            const unsigned difference = deadline - now();
            const int signedWait = __builtin_bit_cast(int, difference);
            const unsigned wait = signedWait < 0 || signedWait > 200 ? 1u : difference;
            const auto after = AfterStep();
            if (after != nullptr) after();
            platform::SleepMilliseconds(wait);
        } while (Flags().running != 0);
    }
    platform::EndTimerPeriod(1u);
    Flags().busy = 0;
    return 0;
}

void MixerThreadService::Launch() {
    if (replay::BenchAudioRequested()) {
        SaveMixerEnvironment(benchMixerEnvironment);
        benchMixerErrno = 0;
        benchStepStarted = false;
        Flags().busy = 0;
        // Logical run state still lets native WaitIdle stop this owner pump.
        Flags().running = 1;
        return;
    }
    Flags().busy = 1;
    Flags().running = 1;
    void* const thread = reinterpret_cast<void*>(platform::CreateThread(nullptr, 0u,
        reinterpret_cast<unsigned>(&Run), nullptr, 0u,
        const_cast<unsigned*>(&Thread().identifier)));
    Thread().handle = thread;
    platform::SetThreadPriority(thread, 15);
}

__attribute__((noipa)) int MixerThreadService::StartDeviceIncoming(const volatile unsigned* input) {
    if (Flags().exitRegistered == 0) {
        ::nfs::runtime::ExitRegistry::RegisterAtExit(CodeAddress<void (*)()>(0x00822356u));
        Flags().exitRegistered = 1;
    }
    // The native owner word is read only after exit-registration callbacks.
    const unsigned owner = input[0];
    const int reply = SoundPlaybackDevice::Open(reinterpret_cast<void*>(owner), 1u);
    if (reply >= 0) Launch();
    return reply;
}

__attribute__((noipa)) int MixerThreadService::ResetDeviceIncoming(const volatile unsigned* input) {
    ::nfs::audio::AudioLibraryMutex::Enter();
    const unsigned bytes = static_cast<unsigned>(VoiceCount()) * 0x88u;
    void* const records = AudioRecordArena::Allocate(bytes);
    const unsigned clearBytes = static_cast<unsigned>(VoiceCount()) * 0x88u;
    VoiceRecords() = reinterpret_cast<unsigned>(records);
    ZeroFill_822050(records, __builtin_bit_cast(int, clearBytes));
    ::nfs::audio::AudioLibraryMutex::Leave();
    const unsigned char mode = *reinterpret_cast<volatile unsigned char*>(NFS_ADDR(AudioSettingsState().page.format.mixerMode));
    if (mode == 0xff) {
        const long double phase = DevicePhase();
        const long double delta = Constant(NFS_AT(earlySharedFloatTen));
        DevicePhase() = static_cast<float>(phase - delta);
    } else if (mode == 1) {
        const long double phase = DevicePhase();
        const long double delta = Constant(NFS_AT(sharedFloat20));
        DevicePhase() = static_cast<float>(phase + delta);
    } else if (mode == 2) {
        const long double phase = DevicePhase();
        const long double delta = Constant(NFS_AT(earlySharedFloatFifty));
        DevicePhase() = static_cast<float>(phase + delta);
    }
    // Reset's tail shares the original caller word with StartDevice.
    return StartDeviceIncoming(input);
}
} // namespace nfs::audio
