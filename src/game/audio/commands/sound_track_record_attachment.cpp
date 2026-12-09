#include "game/audio/registry/audio_group_registry_slots.h"
#include "game/audio/commands/sound_track_commands.h"
#include "game/audio/registry/audio_group_registry.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
// Existing record-creation boundary; ownership and its algorithm stay unchanged.
int CreateSlotRecord_82c880(int claim, const char* path);

namespace {
void PublishAttachedRecord(SoundTrackRecord* command) {
    const unsigned key = command->key;
    auto* const group = *reinterpret_cast<AudioGroup* volatile*>(::nfs::audio::ActiveBankAddress());
    const unsigned slot = key & 0xffu;
    // Native uses the low byte without a new 24-entry bound. Compute its
    // wrapped DWORD address instead of asserting a larger typed array extent.
    const unsigned cell = reinterpret_cast<unsigned>(group) +
        static_cast<unsigned>(offsetof(AudioGroup, entries)) + slot * 4u;
    *reinterpret_cast<SoundTrackRecord* volatile*>(cell) = command;
}
} // namespace

int SoundTrackCommands::AttachRecordIncoming(const volatile unsigned* words) {
    const unsigned key = words[0];
    if (AudioGroupRegistry::SelectForRequest(key) == 0) return -8;

    // The caller's path word is borrowed after selection can invoke callbacks.
    const char* const path = reinterpret_cast<const char*>(words[1]);
    const int created = CreateSlotRecord_82c880(__builtin_bit_cast(int, key), path);
    if (created < 0) return created;

    auto* const command = static_cast<SoundTrackRecord*>(AudioGroupRegistry::FindCommand(key));
    PublishAttachedRecord(command);
    return 0;
}

__attribute__((naked, noipa))
int SoundTrackCommands::AttachRecord(unsigned, const char*) {
    __asm__ volatile(
        "leal 4(%%esp), %%eax\n\tpushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %c[body]\n\t"
        "addl $4, %%esp\n\t.cfi_adjust_cfa_offset -4\n\tret\n\t"
        : : [body] "i" (&SoundTrackCommands::AttachRecordIncoming) : "memory");
}
} // namespace nfs::audio

NFS_BIND_CODE(0x0082d3b0, nfs::audio::SoundTrackCommands::AttachRecord);
NFS_DIAGNOSTIC_CODE(0x0082d3b0, nfs::audio::SoundTrackCommands::AttachRecord);
