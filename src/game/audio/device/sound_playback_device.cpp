#include "game/audio/voices/voice_description_table.h"
#include "game/audio/device/sound_playback_device_detail.h"
#include "game/audio/mixer/mixer_lifecycle.h"
#include "platform/audio.h"
#include "platform/clock.h"
#include "platform/threads.h"
#include "platform/window.h"

namespace nfs::audio {
constinit SoundPlaybackState soundPlaybackState{};

void ZeroFill_822050(void*, int);
namespace {
using namespace playback_detail;
struct WaveFormat {
    unsigned short tag;
    unsigned short channels;
    unsigned rate;
    unsigned average;
    unsigned short block;
    unsigned short bits;
    unsigned short extra;
    unsigned short valid;
    unsigned mask;
    unsigned guid[4];
};
static_assert(offsetof(WaveFormat, guid) == 0x18);
static_assert(sizeof(WaveFormat) == 0x28);
struct BufferDescription {
    unsigned size;
    unsigned flags;
    unsigned bytes;
    unsigned reserved;
    void* format;
    unsigned guid[4];
};
static_assert(sizeof(BufferDescription) == 0x24);
struct Announcement {
    unsigned rate;
    void* callback;
    unsigned char format;
    unsigned char channels;
    unsigned char multichannel;
};
static_assert(offsetof(Announcement, format) == 8);
int OpenError(int status) {
    if (static_cast<unsigned>(status) == 0x8878000au) return -18;
    return static_cast<unsigned>(status) == 0x88780078u ? -10 : -1;
}
void SetCooperativeWindow() {
    // Window callbacks may replace the device. Native holds its old table,
    // but fetches the receiver again only after Window returns.
    const unsigned table = Table(State().device);
    void* const window = SoundPlaybackDevice::Window();
    void* const device = State().device;
    using SetCooperative = int NFS_STDCALL(void*, void*, unsigned);
    Method<SetCooperative>(table, 0x18)(device, window, 2u);
}
void ReleaseInterfaces(bool clearMissingDevice) {
    void* const secondary = State().secondary;
    if (secondary != nullptr) {
        platform::audio::ReleaseBuffer(secondary);
        State().secondary = nullptr;
    }
    void* const primary = State().primary;
    if (primary != nullptr) {
        platform::audio::ReleaseBuffer(primary);
        State().primary = nullptr;
    }
    void* const device = State().device;
    if (device != nullptr) {
        platform::audio::ReleaseDevice(device);
        State().device = nullptr;
    } else if (clearMissingDevice) {
        State().device = nullptr;
    }
}
void AcceptLayout(unsigned char* widest, unsigned char* accepted,
                  int reply, unsigned index, unsigned char code) {
    if (reply >= 0) {
        if (accepted != nullptr) accepted[index] = 1;
        *widest = code;
    }
}
} // namespace

void SoundPlaybackDevice::WaitIdle() {
    Worker().running = 0;
    while (Worker().busy != 0) platform::SleepMilliseconds(0u);
}

void* SoundPlaybackDevice::Window() {
    void* const window = platform::window::Foreground();
    return window != nullptr ? window : platform::window::Desktop();
}

__attribute__((noipa)) int SoundPlaybackDevice::CreateBufferIncoming(const volatile unsigned* input) {
    const unsigned channels = input[0];
    const unsigned rate = input[1];
    WaveFormat format;
    format.block = static_cast<unsigned short>(channels * 2u);
    State().frameBytes = static_cast<unsigned char>(format.block);
    format.tag = 0xfffe;
    format.channels = static_cast<unsigned short>(channels);
    format.extra = 0x16;
    format.rate = rate;
    format.average = static_cast<unsigned>(format.block) * rate;
    format.bits = 16;
    format.valid = 16;
    const unsigned guid = NFS_AT(rdata_008C5C94, 4);
    format.guid[0] = WordAt(guid);
    format.guid[1] = WordAt(guid + 4u);
    format.guid[2] = WordAt(guid + 8u);
    format.guid[3] = WordAt(guid + 12u);
    if (format.channels == 6) format.mask = 0x3f;
    else if (format.channels == 4) format.mask = 0x33;
    else if (format.channels <= 2) { format.tag = 1; format.extra = 0; }

    void* const primary = State().primary;
    using SetFormat = int NFS_STDCALL(void*, void*);
    const int reply = Method<SetFormat>(Table(primary), 0x38)(primary, &format);
    if (reply < 0) return reply;
    void* const old = State().secondary;
    if (old != nullptr) {
        platform::audio::ReleaseBuffer(old);
        State().secondary = nullptr;
    }
    BufferDescription description;
    ZeroFill_822050(&description, 0x24);
    description.format = &format;
    const unsigned frames = (format.rate * 500u) / 1000u;
    description.size = 0x24;
    description.flags = 0x18000;
    State().mixTicks = 0;
    State().mixPosition = 0;
    State().pendingFrames = 0;
    const unsigned window = frames & 0xfffffff0u;
    State().gapLimit = static_cast<unsigned>(Signed(window) / 2);
    description.bytes = static_cast<unsigned>(format.block) * window;
    State().bufferBytes = description.bytes;
    void* const device = State().device;
    State().bufferFrames = window;
    return platform::audio::CreateBuffer(device, &description, Output(State().secondary), nullptr);
}

__attribute__((noipa)) int SoundPlaybackDevice::ReleaseIncoming(const volatile unsigned* input) {
    ReleaseInterfaces(false);
    // Original releaseMixer is borrowed and is tested after release callbacks.
    if (*reinterpret_cast<const volatile unsigned char*>(input + 1) != 0) MixerLifecycle::Release();
    return 0;
}

__attribute__((noipa)) int SoundPlaybackDevice::ShutdownIncoming(const volatile unsigned* input) {
    WaitIdle();
    const unsigned owner = input[0];
    Release(owner, 1);
    return 0;
}

__attribute__((noipa)) int SoundPlaybackDevice::ProbeLayoutsIncoming(const volatile unsigned* input) {
    State().primary = nullptr;
    State().secondary = nullptr;
    int answer;
    const int opened = platform::audio::OpenOutputDevice(nullptr, Output(State().device), nullptr);
    if (opened != 0) {
        answer = OpenError(opened);
        State().device = nullptr;
    } else {
        SetCooperativeWindow();
        unsigned caps[0x18];
        caps[0] = 0x60;
        if (platform::audio::DeviceCaps(State().device, caps) != 0) answer = -1;
        else {
            BufferDescription shape;
            ZeroFill_822050(&shape, 0x24);
            shape.size = 0x24;
            shape.flags = 1;
            answer = platform::audio::CreateBuffer(State().device, &shape, Output(State().primary), nullptr);
            if (answer >= 0) {
                unsigned rate = caps[3];
                if (rate > 44100u) rate = 44100u;
                else if (rate == 0) rate = 11025u;
                auto* const widest = reinterpret_cast<unsigned char*>(input[0]);
                *widest = 0;
                const int mono = CreateBuffer(1u, rate);
                // Native captures accepted only after the first format callback.
                auto* const accepted = reinterpret_cast<unsigned char*>(input[1]);
                AcceptLayout(widest, accepted, mono, 0u, 1);
                AcceptLayout(widest, accepted, CreateBuffer(2u, rate), 1u, 2);
                AcceptLayout(widest, accepted, CreateBuffer(4u, rate), 2u, 4);
                AcceptLayout(widest, accepted, CreateBuffer(6u, rate), 3u, 5);
            }
        }
    }
    ReleaseInterfaces(true);
    return answer;
}

__attribute__((noipa)) int SoundPlaybackDevice::OpenIncoming(volatile unsigned* input) {
    // Native tests the original byte before any singleton settings store.
    const bool announce = static_cast<unsigned char>(input[1]) != 0;
    Timing().leadMilliseconds = 30.0f;
    State().previousTick = 0;
    State().currentTick = 0;
    Timing().latencyMilliseconds = 15.0f;
    State().writtenFrame = 0;
    Timing().latencyPeak = 15;
    Timing().estimateCountdown = 1000;
    if (announce) {
        Announcement said;
        said.format = Layout().voiceChannels;
        said.rate = Layout().rate;
        const unsigned char second = Layout().secondChannels;
        const unsigned char first = Layout().firstChannels;
        said.channels = static_cast<unsigned char>(second + first);
        said.multichannel = said.channels > 1 ? 1 : 0;
        said.callback = reinterpret_cast<void*>(&VoiceDescriptionTable::SettleGroupClaim);
        MixerLifecycle::Prepare(&said);
    }
    State().primary = nullptr;
    State().secondary = nullptr;
    int answer = -1;
    const int opened = platform::audio::OpenOutputDevice(nullptr, Output(State().device), nullptr);
    if (opened != 0) {
        answer = OpenError(opened);
        State().device = nullptr;
    } else {
        SetCooperativeWindow();
        BufferDescription shape;
        ZeroFill_822050(&shape, 0x24);
        shape.size = 0x24;
        shape.flags = 1;
        if (platform::audio::CreateBuffer(State().device, &shape, Output(State().primary), nullptr) >= 0) {
            const unsigned rate = Layout().rate;
            const unsigned first = Layout().firstChannels;
            const unsigned second = Layout().secondChannels;
            if (CreateBuffer(first + second, rate) >= 0) {
                unsigned room;
                auto** const heldCell = reinterpret_cast<void**>(const_cast<unsigned*>(input + 1));
                if (platform::audio::LockBuffer(State().secondary, 0u, State().bufferBytes,
                        heldCell, &room, nullptr, nullptr, 0u) >= 0) {
                    const unsigned bytes = State().bufferBytes;
                    void* const held = reinterpret_cast<void*>(input[1]);
                    ZeroFill_822050(held, Signed(bytes));
                    const unsigned unlockBytes = State().bufferBytes;
                    void* const again = reinterpret_cast<void*>(input[1]);
                    platform::audio::UnlockBuffer(State().secondary, again, unlockBytes, nullptr, 0u);
                }
                if (platform::audio::PlayBuffer(State().secondary, 0u, 0u, 1u) >= 0) return 0;
            }
        }
    }
    const unsigned owner = input[0];
    Release(owner, 1);
    return answer;
}
} // namespace nfs::audio
