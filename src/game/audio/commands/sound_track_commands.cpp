#include "game/audio/registry/audio_group_registry_slots.h"
#include "game/audio/registry/audio_group_registry.h"
#include "game/audio/commands/sound_track_commands.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {

namespace {
constexpr int RegistryUnavailable = -18;
constexpr int CommandMissing = -8;

// Borrowed active-slot prefix; no allocation size or ownership is inferred.
struct ActiveSlotsPrefix {
    unsigned char unk_00[0xc0];
    volatile unsigned slots[16];
};
static_assert(__builtin_offsetof(ActiveSlotsPrefix, slots) == 0xc0);

const char* ReadPath(const volatile unsigned* words) {
    return reinterpret_cast<const char*>(words[1]);
}
}  // namespace

int SoundTrackCommands::CreateIncoming(const volatile unsigned* words) {
    if (AudioGroupRegistry::Acquire() == 0) return RegistryUnavailable;
    // Native reads path before key, only after the registry callback returns.
    const char* const path = ReadPath(words);
    const unsigned key = words[0];
    const int result = SoundTrackCommands::AttachRecord(key, path);
    if (result >= 0) {
        SoundTrackRecord* const command =
            static_cast<SoundTrackRecord*>(AudioGroupRegistry::FindCommand(key));
        if (command != nullptr) {
            const unsigned held = command->flags;
            const unsigned options = words[2];
            command->flags = held ^ ((options ^ held) & 0x7fffu);
        }
    }
    AudioGroupRegistry::Release();
    return result;
}

int SoundTrackCommands::SetWordIncoming(const volatile unsigned* words) {
    if (AudioGroupRegistry::Acquire() == 0) return RegistryUnavailable;
    const char* const path = ReadPath(words);
    const unsigned key = words[0];
    const int result = SoundTrackCommands::AttachRecord(key, path);
    if (result >= 0) {
        // This native entry deliberately has no null check after lookup.
        SoundTrackRecord* const command =
            static_cast<SoundTrackRecord*>(AudioGroupRegistry::FindCommand(key));
        const unsigned held = command->flags;
        command->flags = held | 0x08000000u;
        // The incoming low WORD is read after the flag publication, including
        // when the borrowed incoming cell aliases the record being changed.
        const unsigned short word =
            *reinterpret_cast<const volatile unsigned short*>(words + 2);
        command->auxiliaryWord = word;
    }
    AudioGroupRegistry::Release();
    return result;
}

int SoundTrackCommands::RetireIncoming(const volatile unsigned* words) {
    if (AudioGroupRegistry::Acquire() == 0) return RegistryUnavailable;
    int result = CommandMissing;
    const unsigned key = words[0];
    auto* const command = static_cast<SoundTrackRecord*>(AudioGroupRegistry::FindCommand(key));
    if (command != nullptr) {
        const int index = static_cast<int>(words[1]);
        result = RetireLoadedTrack(command, index);
    }
    AudioGroupRegistry::Release();
    return result;
}

void SoundTrackCommands::ClearActivatedSlots() {
    int slot = 0;
    do {
        // Removal may compact or replace the table. Read the base again on
        // every turn and revisit the same index after a successful removal.
        auto* const active = *reinterpret_cast<ActiveSlotsPrefix* volatile*>(
            ::nfs::audio::ActiveBankAddress());
        if (active->slots[slot] != 0) {
            AudioGroupRegistry::RemoveRecordAt(slot, 2);
            --slot;
        }
        ++slot;
    } while (slot < 16);
}

int SoundTrackCommands::ClearEventsIncoming(const volatile unsigned* words) {
    if (AudioGroupRegistry::Acquire() == 0) return RegistryUnavailable;
    int result = CommandMissing;
    for (int table = 0; table < 4; ++table) {
        // The original key slot is reread after each previous table callback.
        const unsigned key = words[0];
        if (AudioGroupRegistry::ActivateBank(table & 0xff, key) == 0) continue;
        result = 0;
        ClearActivatedSlots();
    }
    AudioGroupRegistry::Release();
    return result;
}

// Native cdecl packets remain the actual caller's words. These small bridges
// expose them to the C++ stages without moving any read ahead of a callback.
__attribute__((naked, noipa))
int SoundTrackCommands::Create(unsigned, const char*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %P[run]\n\t"
        "add $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [run] "i"(&SoundTrackCommands::CreateIncoming) : "memory");
}
__attribute__((naked, noipa))
int SoundTrackCommands::SetWord(unsigned, const char*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %P[run]\n\t"
        "add $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [run] "i"(&SoundTrackCommands::SetWordIncoming) : "memory");
}
__attribute__((naked, noipa))
int SoundTrackCommands::Retire(unsigned, int) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %P[run]\n\t"
        "add $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [run] "i"(&SoundTrackCommands::RetireIncoming) : "memory");
}
__attribute__((naked, noipa))
int SoundTrackCommands::ClearEvents(unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %P[run]\n\t"
        "add $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [run] "i"(&SoundTrackCommands::ClearEventsIncoming) : "memory");
}
}  // namespace nfs::audio

NFS_BIND_CODE(0x0082d460, nfs::audio::SoundTrackCommands::Create);
NFS_DIAGNOSTIC_CODE(0x0082d460, nfs::audio::SoundTrackCommands::Create);
NFS_BIND_CODE(0x0082d4c0, nfs::audio::SoundTrackCommands::SetWord);
NFS_DIAGNOSTIC_CODE(0x0082d4c0, nfs::audio::SoundTrackCommands::SetWord);
NFS_BIND_CODE(0x00830c40, nfs::audio::SoundTrackCommands::Retire);
NFS_DIAGNOSTIC_CODE(0x00830c40, nfs::audio::SoundTrackCommands::Retire);
NFS_BIND_CODE(0x0082c730, nfs::audio::SoundTrackCommands::ClearEvents);
NFS_DIAGNOSTIC_CODE(0x0082c730, nfs::audio::SoundTrackCommands::ClearEvents);
