#include "game/audio/registry/audio_group_registry.h"
#include "game/audio/registry/audio_group_registry_slots.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
namespace {
constexpr unsigned PlaybackEntryCount = 24;
using PlaybackAction = void NFS_THISCALL(void*);

// Only the driver field is established for this heterogeneous entry prefix.
// It does not assert that every group entry is a SoundTrackRecord.
struct __attribute__((may_alias)) PlaybackEntryDriver {
    unsigned char unk_00[0x12c];
    void* volatile driver;
};
static_assert(offsetof(PlaybackEntryDriver, driver) == 0x12c);

void* volatile* ResidentGroups() {
    auto* groups = static_cast<void* volatile*>(ResidentBankSlots());
    __asm__("" : "+r"(groups));
    return groups;
}

void SetEntryPaused(const PlaybackEntryDriver* entry, int pause) {
    if (entry == nullptr) return;
    void* const driver = entry->driver;
    if (driver == nullptr) return;
    auto* const table = *reinterpret_cast<const unsigned char* volatile*>(driver);
    const unsigned offset = pause != 0 ? 0x8 : 0x14;
    auto* const action = *reinterpret_cast<PlaybackAction* const volatile*>(table + offset);
    action(driver);
}

void SetActiveBankPaused(int pause) {
    for (unsigned index = 0; index < PlaybackEntryCount; ++index) {
        // A driver callback may publish a different active bank. Reload both
        // the public bank pointer and its current entry on every iteration.
        auto* const group = *reinterpret_cast<AudioGroup* volatile*>(::nfs::audio::ActiveBankAddress());
        auto* const entries = reinterpret_cast<void* const volatile*>(group->entries);
        auto* const entry = static_cast<const PlaybackEntryDriver*>(entries[index]);
        SetEntryPaused(entry, pause);
    }
}
} // namespace

void AudioGroupRegistry::SetPlaybackPaused(int pause) {
    for (unsigned slot = 0; slot < ResidentBankCount; ++slot) {
        if (ResidentGroups()[slot] == nullptr) continue;
        if (ActivateBank(static_cast<int>(slot), 0xffffffffu) == 0) continue;
        SetActiveBankPaused(pause);
    }
}
} // namespace nfs::audio

NFS_BIND_CODE(0x0082ced0, nfs::audio::AudioGroupRegistry::SetPlaybackPaused);
NFS_DIAGNOSTIC_CODE(0x0082ced0, nfs::audio::AudioGroupRegistry::SetPlaybackPaused);
