#include "game/input/replay/bench_audio.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/audio/device/sound_playback_device_detail.h"
#include "platform/audio.h"
#include "platform/clock.h"

namespace nfs::audio {
namespace {
using namespace playback_detail;
void UpdateLatency(unsigned target) {
    const unsigned now = replay::BenchAudioReady() ? replay::BenchAudioTicks(3) : platform::MultimediaTicks();
    const unsigned spent = now - State().previousTick;
    unsigned worst = Timing().worstService;
    unsigned measured = spent > 300u ? worst : spent;
    if (measured > worst) {
        worst = measured;
        Timing().worstService = worst;
    }
    unsigned short latency = Timing().latencyPeak;
    if (measured > static_cast<unsigned>(latency)) {
        latency = static_cast<unsigned short>(measured);
        long double widened = static_cast<long double>(Signed(measured));
        Timing().latencyPeak = latency;
        if (Signed(measured) < 0) widened += Constant(NFS_AT(sharedUnsigned32WrapFloat));
        Timing().latencyMilliseconds = static_cast<float>(widened);
    }
    const unsigned short countdown = static_cast<unsigned short>(
        static_cast<unsigned short>(Timing().estimateCountdown) - 1u);
    Timing().estimateCountdown = __builtin_bit_cast(short, countdown);
    if (Timing().estimateCountdown <= 0) {
        if (worst < static_cast<unsigned>(latency)) {
            latency = static_cast<unsigned short>(worst);
            Timing().latencyPeak = latency;
        }
        Timing().estimateCountdown = 3000;
        Timing().worstService = 10;
        Timing().latencyMilliseconds = static_cast<float>(static_cast<int>(latency));
        const float floor = Constant(NFS_AT(earlySharedFloatTen));
        if (Timing().latencyMilliseconds < floor) Timing().latencyMilliseconds = floor;
    }
    const float ceiling = Timing().maximumLatency;
    if (Timing().latencyMilliseconds > ceiling) Timing().latencyMilliseconds = ceiling;
    State().writtenFrame = target;
}
} // namespace

void SoundPlaybackDevice::Service() {
    if (State().device == nullptr) return;
    unsigned status;
    platform::audio::BufferStatus(State().secondary, &status);
    if ((status & 2u) != 0 || Signed(WordAt(NFS_AT(bss_009C22F0))) > 100) {
        platform::audio::RestoreBuffer(State().secondary);
        WordAt(NFS_AT(bss_009C22F0)) = 0;
        return;
    }
    if ((status & 1u) == 0) {
        platform::audio::PlayBuffer(State().secondary, 0u, 0u, 1u);
        WordAt(NFS_AT(bss_009C22F0)) = 0;
        return;
    }
    bool retry = false;
    unsigned write;
    for (;;) {
        if (platform::audio::BufferPosition(State().secondary, nullptr, &write) < 0) return;
        if (State().lastWriteByte != write) {
            State().lastWriteByte = write;
            State().stalledPolls = 0;
            break;
        }
        State().stalledPolls = State().stalledPolls + 1u;
        if (Signed(State().stalledPolls) >= 100) {
            Release(1u, 0);
            Open(reinterpret_cast<void*>(1u), 0u);
            retry = true;
        }
        if (!retry) break;
    }

    const unsigned frameBytes = State().frameBytes;
    long double lead = Timing().leadMilliseconds;
    lead += static_cast<long double>(Timing().latencyMilliseconds);
    const unsigned writeFrame = write / frameBytes;
    lead *= static_cast<long double>(Constant(NFS_AT(earlySharedFloat0p001)));
    const int rate = Layout().rate;
    lead *= static_cast<long double>(rate);
    // Native __ftol truncates to a 64-bit integer; only its low word is used.
    const unsigned leadFrames = static_cast<unsigned>(static_cast<long long>(lead));
    unsigned target = (leadFrames + writeFrame) & 0x0ffffff0u;
    const unsigned frames = State().bufferFrames;
    if (Signed(target) >= Signed(frames)) target -= frames;
    const unsigned written = State().writtenFrame;
    const unsigned cap = State().gapLimit;
    const unsigned gap = target - written;
    if (Signed(gap) < 0 && Signed(gap) > Signed(0u - cap)) return;
    if (Signed(gap) > Signed(cap)) return;
    unsigned spans[2];
    if (Signed(gap) >= 0) { spans[0] = gap; spans[1] = 0; }
    else { spans[0] = frames - written; spans[1] = target; }
    unsigned offset = written;
    for (unsigned half = 0; half < 2u; ++half) {
        const unsigned count = spans[half];
        if (count == 0) continue;
        // One held channel count sizes both Lock arguments; Unlock reads it afresh.
        const unsigned firstChannels = Layout().firstChannels;
        const unsigned secondChannels = Layout().secondChannels;
        const unsigned channels = firstChannels + secondChannels;
        using CursorWord = int __attribute__((may_alias));
        CursorWord first;
        unsigned firstBytes;
        platform::audio::LockBuffer(State().secondary, channels * offset * 2u,
            channels * count * 2u, reinterpret_cast<void**>(&first), &firstBytes, nullptr, nullptr, 0u);
        // Pump advances the pointer cell; Unlock consumes its updated value.
        PumpMix(&first, Signed(count));
        const unsigned freshSecond = Layout().secondChannels;
        const unsigned freshFirst = Layout().firstChannels;
        void* const buffer = State().secondary;
        platform::audio::UnlockBuffer(buffer, reinterpret_cast<void*>(static_cast<unsigned>(first)),
            (freshSecond + freshFirst) * count * 2u, nullptr, 0u);
        offset = 0;
    }
    UpdateLatency(target);
}
} // namespace nfs::audio
