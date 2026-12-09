#include "game/audio/registry/audio_group_registry.h"
#include "game/audio/registry/audio_group_registry_slots.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"
namespace nfs::audio {
int AudioGroupRegistry::SelectForRequest(unsigned request) {
    const bool named = (request & 0x0f000000u) != 0;
    for (unsigned index = 0; index < ResidentBankCount; ++index) {
        const unsigned key = request | (named ? 0 : (0x01000000u << index));
        void* volatile* groups = static_cast<void* volatile*>(ResidentBankSlots());
        asm volatile("" : "+r"(groups) : : "memory");
        auto* const owner = static_cast<volatile AudioGroup*>(groups[index]);
        if (owner == nullptr || owner->header == nullptr) continue;
        const unsigned high = key & 0xf0000000u;
        if (high != 0 && (owner->selector & high) == 0) continue;
        if ((owner->selector & key & 0x0f000000u) == 0) continue;
        *reinterpret_cast<AudioGroup* volatile*>(::nfs::audio::ActiveBankAddress()) = const_cast<AudioGroup*>(owner);
        if (owner->selector != 0) return 1;
    }
    return 0;
}
}
NFS_BIND_CODE(0x0082e3e0, nfs::audio::AudioGroupRegistry::SelectForRequest);
NFS_DIAGNOSTIC_CODE(0x0082e3e0, nfs::audio::AudioGroupRegistry::SelectForRequest);
