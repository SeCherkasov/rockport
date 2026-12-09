#include "game/audio/registry/audio_group_registry.h"
#include "game/audio/registry/audio_group_registry_slots.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {

void* AudioGroupRegistry::FindCommand(unsigned key) {
    const unsigned category = key & 0xf0000000u;
    const unsigned family = key & 0x0f000000u;
    const unsigned requestedSlots = key & 0x00ffffffu;
    for (unsigned table = 0; table < ResidentBankCount; ++table) {
        auto* groups = static_cast<void* volatile*>(ResidentBankSlots());
        __asm__("" : "+r"(groups));
        const volatile AudioGroup* const group = static_cast<AudioGroup*>(groups[table]);
        if (group == nullptr) continue;
        const unsigned selector = group->selector;
        if ((selector & category) == 0 || (selector & family) == 0) continue;
        for (unsigned slot = 0; slot < 24; ++slot) {
            if ((requestedSlots & (1u << slot)) != 0) {
                // The native entry refreshes the group before its final load.
                const volatile AudioGroup* const selected = static_cast<AudioGroup*>(groups[table]);
                return selected->entries[slot];
            }
        }
    }
    return nullptr;
}

} // namespace nfs::audio

NFS_BIND_CODE(0x0082caa0, nfs::audio::AudioGroupRegistry::FindCommand);
NFS_DIAGNOSTIC_CODE(0x0082caa0, nfs::audio::AudioGroupRegistry::FindCommand);
