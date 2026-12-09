#include "game/audio/registry/audio_group_registry.h"
#include "game/audio/registry/audio_group_registry_slots.h"
#include "game/audio/commands/sound_track_commands.h"
#include "game/thread/semaphore.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {

namespace {
using ReleaseHook = void(void*);
using DeleteDriver = void NFS_THISCALL(void*, int);

bool RegistryEnabled() {
    return *reinterpret_cast<volatile unsigned char*>(::nfs::audio::kAudioGroupRegistryOpen.Address()) != 0;
}
thread::Semaphore* RegistrySemaphore() {
    return *reinterpret_cast<thread::Semaphore* volatile*>(::nfs::audio::kAudioGroupRegistrySemaphore.Address());
}
volatile AudioGroup* SelectedGroup() {
    return *reinterpret_cast<AudioGroup* volatile*>(::nfs::audio::ActiveBankAddress());
}
ReleaseHook* CurrentReleaseHook() {
    return *reinterpret_cast<ReleaseHook* volatile*>(NFS_AT(bss_009C298C));
}
void* volatile* ResidentGroups() {
    auto* groups = static_cast<void* volatile*>(ResidentBankSlots());
    __asm__("" : "+r"(groups));
    return groups;
}

void RetireTrack(SoundTrackRecord* track) {
    void* const driver = track->driver;
    if (driver != nullptr) {
        DeleteDriver** const table = *reinterpret_cast<DeleteDriver***>(driver);
        table[0](driver, 1);
    }
    track->driver = nullptr;
    ReleaseHook* const release = CurrentReleaseHook();
    if (release != nullptr) release(track);
}

unsigned RemoveSelectedTracks(const volatile unsigned* input) {
    unsigned removed = 0;
    volatile AudioGroup* group = SelectedGroup();
    for (unsigned slot = 0; slot < 24; ++slot) {
        auto* const track = static_cast<SoundTrackRecord*>(group->entries[slot]);
        if (track == nullptr) continue;
        // A callback can change the caller's mask for later nonempty entries.
        const unsigned requested = input[0];
        if ((requested & (1u << slot)) == 0) continue;
        group->entries[slot] = nullptr;
        RetireTrack(track);
        ++removed;
        // Skipped slots keep the held group; only removal refreshes it.
        group = SelectedGroup();
    }
    return removed;
}

void ReleaseEmptyGroup(unsigned index) {
    if (AudioGroupRegistry::CountEntries(0x01000000u << index) != 0) return;
    ReleaseHook* const release = CurrentReleaseHook();
    if (release != nullptr) {
        // Borrow selected state only after the hook's presence is known.
        AudioGroup* const group = const_cast<AudioGroup*>(SelectedGroup());
        release(group);
    }
    ResidentGroups()[index] = nullptr;
}
} // namespace

int AudioGroupRegistry::RemoveBanksIncoming(const volatile unsigned* input) {
    if (!RegistryEnabled()) return 0;
    thread::Semaphore* const gate = RegistrySemaphore();
    volatile unsigned deadline = 0;
    if (thread::Semaphore::WaitUntil(gate, &deadline) != 0) return -18;

    unsigned removed = 0;
    for (unsigned index = 0; index < ResidentBankCount; ++index) {
        const unsigned requested = input[0];
        if (ActivateBank(static_cast<int>(index), requested) == 0) continue;
        removed += RemoveSelectedTracks(input);
        ReleaseEmptyGroup(index);
    }
    SortBanks();
    // Native 82961a holds the gate before 829622 clears selected state.
    thread::Semaphore* const releaseGate = RegistrySemaphore();
    *reinterpret_cast<AudioGroup* volatile*>(::nfs::audio::ActiveBankAddress()) = nullptr;
    thread::Semaphore::Release(releaseGate, 1);
    return __builtin_bit_cast(int, removed);
}

// Preserve the actual public mask cell across wait, selection and callbacks.
__attribute__((naked, noipa))
int AudioGroupRegistry::RemoveBanks(int) {
    __asm__ volatile(
        "leal 4(%%esp), %%eax\n\t"
        "pushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\t"
        "addl $4, %%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "ret\n\t"
        : : [body] "i" (&AudioGroupRegistry::RemoveBanksIncoming) : "memory");
}

} // namespace nfs::audio

NFS_BIND_CODE(0x00829500, nfs::audio::AudioGroupRegistry::RemoveBanks);
NFS_DIAGNOSTIC_CODE(0x00829500, nfs::audio::AudioGroupRegistry::RemoveBanks);
