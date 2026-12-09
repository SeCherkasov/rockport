#include "game/audio/banks/message_bank_run_history.h"
#include "game/audio/banks/message_bank_slot_resolution.h"

namespace nfs::audio {
namespace {
int VariationCeiling(unsigned cursor) {
    const auto* const slot = reinterpret_cast<const volatile MessageBankResolvedSlot*>(cursor);
    const unsigned char range = slot->made;
    const unsigned char base = slot->source;
    return static_cast<int>(range) + static_cast<int>(base);
}
} // namespace

int MessageBankRunHistory::Advance(void* header, MessageBankResolvedSlot* entries) {
    // The count is held for this carry operation. A zero count follows the
    // same unchecked preceding-slot path as the existing representation.
    int remaining = static_cast<int>(static_cast<const volatile unsigned char*>(header)[2] >> 2) - 1;
    unsigned cursor = reinterpret_cast<unsigned>(entries) + static_cast<unsigned>(remaining) * 12u;
    int ceiling = VariationCeiling(cursor);
    for (;;) {
        auto* const slot = reinterpret_cast<volatile MessageBankResolvedSlot*>(cursor);
        slot->unk_0a = static_cast<unsigned char>(slot->unk_0a + 1u);
        // Keep the fresh read after publishing the wrapping byte increment.
        const unsigned char pick = slot->unk_0a;
        if (static_cast<int>(pick) < ceiling) return 0;

        const unsigned char base = slot->source;
        --remaining;
        cursor -= 12u;
        slot->unk_0a = base;
        // The previous slot's range/base are read even on final exhaustion.
        ceiling = VariationCeiling(cursor);
        if (remaining < 0) return 1;
    }
}
} // namespace nfs::audio
