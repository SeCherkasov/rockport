#include "game/audio/registry/audio_group_registry_slots.h"
#include "game/audio/commands/sound_track_commands.h"
#include "game/audio/registry/audio_group_registry.h"

#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {

unsigned AudioGroupRegistry::LookupRecordValue(int index) {
    if (index < 0) {
        return 0;
    }

    // The selected group belongs to the surrounding registry request.
    const volatile AudioGroup* const group =
        *reinterpret_cast<AudioGroup* volatile*>(::nfs::audio::ActiveBankAddress());
    const volatile AudioGroupHeader* const header = group->header;
    if (index >= header->maximumRecord) {
        return 0;
    }

    const volatile unsigned short* const offsets = group->recordOffsets;
    const unsigned offset = offsets[index];
    using SignedRecord = short __attribute__((may_alias));
    const int record = *reinterpret_cast<volatile SignedRecord*>(
        reinterpret_cast<unsigned>(header) + offset * 4u);
    if (record <= 0) {
        return 0;
    }

    // Read the value table only after the header identifies a live record.
    const volatile AudioGroupValueEntry* const values = group->recordValues;
    return values[static_cast<unsigned>(record) - 1u].value;
}

int AudioGroupRegistry::LoadByKeyIncoming(volatile unsigned* input) {
    if (Acquire() == 0) {
        return -18;
    }

    // Acquire can change the public request words. Keep its key for both
    // selection and lookup, and borrow the sub-bank number only after lookup.
    const unsigned key = input[0];
    int result = -8;
    if (SelectForRequest(key) != 0) {
        void* const command = AudioGroupRegistry::FindCommand(key);
        if (command != nullptr) {
            const unsigned whichWord = input[1];
            const int which = __builtin_bit_cast(int, whichWord);
            result = SoundTrackCommands::LoadSubBank(command, which);
        }
    }

    // This is a normal-path credit, not exception cleanup or rollback.
    Release();
    return result;
}

// Borrow the two actual caller words without taking an early value copy.
__attribute__((naked, noipa))
int AudioGroupRegistry::LoadByKey(unsigned, int) {
    __asm__ volatile(
        "leal 4(%%esp), %%eax\n\t"
        "pushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\t"
        "addl $4, %%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "ret\n\t"
        :
        : [body] "i" (&AudioGroupRegistry::LoadByKeyIncoming)
        : "memory");
}

} // namespace nfs::audio

NFS_BIND_CODE(0x0082f9f0, nfs::audio::AudioGroupRegistry::LookupRecordValue);
NFS_DIAGNOSTIC_CODE(0x0082f9f0, nfs::audio::AudioGroupRegistry::LookupRecordValue);
NFS_BIND_CODE(0x00830c90, nfs::audio::AudioGroupRegistry::LoadByKey);
NFS_DIAGNOSTIC_CODE(0x00830c90, nfs::audio::AudioGroupRegistry::LoadByKey);
