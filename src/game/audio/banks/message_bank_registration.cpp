#include "game/audio/banks/message_bank_queue_storage.h"
#include "game/audio/banks/message_bank_registration.h"
#include "game/audio/banks/message_bank_cache.h"
#include "core/original.h"

namespace nfs::audio {
namespace {
// Accepted module binder: cdecl one word, reply unused by registration.
using BindModule = void(void*);
}

int MessageBankRegistration::ClaimIncoming(volatile Word* input) {
    if (input[1] >= message_bank_queue::kChannelCount) return 0;
    const unsigned heldOwner = input[1];
    void* const heldRecord = reinterpret_cast<void*>(input[0]);
    const int claimed = MessageBankCache::Admit(heldRecord, heldOwner);
    ::nfs::CodeAt<BindModule>(0x0083493fu)(heldRecord);
    return claimed;
}

int MessageBankRegistration::ReleaseIncoming(volatile Word* input) {
    const unsigned heldRecord = input[0];
    if (heldRecord == 0u) return 0;
    for (unsigned index = 0; index < message_bank_queue::kChannelCount; ++index) {
        auto* const pair = message_bank_queue::CachedPairs() + index;
        if (reinterpret_cast<unsigned>(pair->payload) != heldRecord) continue;
        unsigned heldOwner = pair->route;
        asm volatile("" : "+r"(heldOwner) : : "memory");
        if (heldOwner != input[1]) continue;
        // Native AND DWORD [pair],0 reads and clears only the record word.
        const unsigned priorRecord = reinterpret_cast<unsigned>(pair->payload);
        pair->payload = reinterpret_cast<void*>(priorRecord & 0u);
        return 1;
    }
    return 0;
}

int MessageBankRegistration::ClaimDefault(void* record) {
    return Claim(record, 0u);
}
} // namespace nfs::audio
