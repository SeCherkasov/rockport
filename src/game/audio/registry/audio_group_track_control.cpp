#include "game/audio/registry/audio_group_registry_slots.h"
#include "game/audio/registry/audio_group_registry.h"
#include "game/audio/commands/sound_track_commands.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
namespace {
volatile SoundTrackRecord* CurrentTrack(unsigned slot) {
    const volatile AudioGroup* const group =
        *reinterpret_cast<AudioGroup* volatile*>(::nfs::audio::ActiveBankAddress());
    return static_cast<volatile SoundTrackRecord*>(group->entries[slot]);
}

unsigned PauseValue(const volatile unsigned* input) {
    // The callback receives the complete byte; only its low bit controls
    // the record flag. Do not normalize nonzero values to one.
    return *reinterpret_cast<const volatile unsigned char*>(input + 1);
}

void PauseDriver(volatile SoundTrackRecord* track, unsigned value) {
    using Pause = void NFS_THISCALL(void* driver, unsigned value);
    void* const driver = track->driver;
    auto* const table = *reinterpret_cast<Pause** volatile*>(driver);
    Pause* const pause = *reinterpret_cast<Pause* volatile*>(
        reinterpret_cast<unsigned>(table) + 0x10u);
    pause(driver, value);
}

void StopDriver(volatile SoundTrackRecord* track) {
    using Stop = void NFS_THISCALL(void* driver);
    void* const driver = track->driver;
    auto* const table = *reinterpret_cast<Stop** volatile*>(driver);
    Stop* const stop = *reinterpret_cast<Stop* volatile*>(
        reinterpret_cast<unsigned>(table) + 0x0cu);
    stop(driver);
}

void PublishStoppedTrack(volatile SoundTrackRecord* track) {
    // Native snapshots both DWORDs before either store. The first includes
    // the unknown upper half of the existing record-tag union.
    const unsigned tag = track->unk_04;
    const unsigned flags = track->flags;
    track->unk_04 = tag | 0xffffu;
    track->flags = flags | 0x01f00000u;
}
} // namespace

int AudioGroupRegistry::SetTracksPausedIncoming(const volatile unsigned* input) {
    if (Acquire() == 0) return -18;

    unsigned mask = input[0];
    int reply = -8;
    if (mask == 0xffffffffu) {
        *reinterpret_cast<volatile unsigned char*>(::nfs::audio::kAudioGroupRegistrySuspended.Address()) =
            static_cast<unsigned char>(PauseValue(input));
    }

    for (int bank = 0; bank != 4; ++bank) {
        if (ActivateBank(bank, mask) == 0) continue;
        for (unsigned slot = 0; slot != 24; ++slot) {
            volatile SoundTrackRecord* const track = CurrentTrack(slot);
            if (track == nullptr || (mask & (1u << slot)) == 0) continue;

            const unsigned value = PauseValue(input);
            reply = 0;
            PauseDriver(track, value);
            const unsigned flags = track->flags;
            const unsigned changed = ((value << 25) ^ flags) & 0x02000000u;
            // The original mask word is refreshed after the callback but
            // before publishing flags, including when those cells alias.
            mask = input[0];
            track->flags = flags ^ changed;
        }
    }

    Release();
    return reply;
}

int AudioGroupRegistry::StopTracksIncoming(const volatile unsigned* input) {
    if (Acquire() == 0) return -18;

    int reply = -8;
    for (int bank = 0; bank != 4; ++bank) {
        const unsigned mask = input[0];
        if (ActivateBank(bank, mask) == 0) continue;
        for (unsigned slot = 0; slot != 24; ++slot) {
            volatile SoundTrackRecord* const track = CurrentTrack(slot);
            if (track == nullptr) continue;
            // A driver can change the caller's mask for the next slot.
            if ((input[0] & (1u << slot)) == 0) continue;
            StopDriver(track);
            PublishStoppedTrack(track);
            reply = 0;
        }
    }

    Release();
    return reply;
}

__attribute__((naked, noipa))
int AudioGroupRegistry::SetTracksPaused(unsigned, unsigned) {
    __asm__ volatile(
        "leal 4(%%esp), %%eax\n\tpushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %c[body]\n\t"
        "addl $4, %%esp\n\t.cfi_adjust_cfa_offset -4\n\tret\n\t"
        : : [body] "i" (&SetTracksPausedIncoming) : "memory");
}

__attribute__((naked, noipa))
int AudioGroupRegistry::StopTracks(unsigned) {
    __asm__ volatile(
        "leal 4(%%esp), %%eax\n\tpushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %c[body]\n\t"
        "addl $4, %%esp\n\t.cfi_adjust_cfa_offset -4\n\tret\n\t"
        : : [body] "i" (&StopTracksIncoming) : "memory");
}
} // namespace nfs::audio

NFS_BIND_CODE(0x00829140, nfs::audio::AudioGroupRegistry::SetTracksPaused);
NFS_DIAGNOSTIC_CODE(0x00829140, nfs::audio::AudioGroupRegistry::SetTracksPaused);
NFS_BIND_CODE(0x00829310, nfs::audio::AudioGroupRegistry::StopTracks);
NFS_DIAGNOSTIC_CODE(0x00829310, nfs::audio::AudioGroupRegistry::StopTracks);
