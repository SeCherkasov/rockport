#include "game/audio/banks/message_bank_run_history.h"
#include "game/audio/banks/message_bank_slot_resolution.h"
#include "game/audio/banks/message_bank_slot_consistency.h"
#include "game/audio/channels/channel_entry_selection.h"
#include "game/audio/device/device_draw_history.h"

namespace nfs::audio {
namespace {
// BudgetLoad retains its accepted EAX/EDI packet and signed integer reply.
__attribute__((naked, noipa)) int Cost_833ae7Call(void*, unsigned char*) {
    asm volatile("push %%edi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 7,-8\n\t"
        "mov 8(%%esp),%%eax\n\tmov 12(%%esp),%%edi\n\tcall %P[load]\n\t"
        "pop %%edi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 7\n\tret"
        :: [load] "i"(&ChannelEntrySelection::BudgetLoad) : "memory");
}

void StartAtBasePicks(void* header, MessageBankResolvedSlot* entries) {
    const unsigned count = static_cast<const volatile unsigned char*>(header)[2] >> 2;
    unsigned cursor = reinterpret_cast<unsigned>(entries);
    for (unsigned index = 0; index < count; ++index, cursor += 12u) {
        auto* const current = reinterpret_cast<volatile MessageBankResolvedSlot*>(cursor);
        current->unk_0a = current->source;
    }
}

bool AcceptsCombination(void* header, MessageBankResolvedSlot* entries, int limit) {
    if (limit != 0 && Cost_833ae7Call(header,
            reinterpret_cast<unsigned char*>(entries)) > limit)
        return false;
    // Read the constraint flag after the budget callback, on each attempt.
    if (static_cast<const volatile unsigned char*>(header)[3] == 0)
        return true;
    return MessageBankSlotConsistency::Check(entries, header) != 0;
}
} // namespace

int MessageBankRunHistory::Settle(void* header, MessageBankResolvedSlot* entries, int limit) {
    StartAtBasePicks(header, entries);
    for (;;) {
        if (AcceptsCombination(header, entries, limit)) return 1;
        if (Advance(header, entries) != 0) return 0;
    }
}

int MessageBankRunHistory::PickOne(MessageBankResolvedSlot* entry) {
    auto* const current = static_cast<volatile MessageBankResolvedSlot*>(entry);
    // Unlike the independent loop, this entry reads the tag before the range
    // and does not bypass the draw when the range is zero.
    const short tag = static_cast<short>(current->tableIndex);
    const unsigned char range = current->made;
    const short draw = DeviceDrawHistory::DrawUnrepeated(range, tag);
    const unsigned char base = current->source;
    current->unk_0a = static_cast<unsigned char>(base + static_cast<unsigned char>(draw));
    return 1;
}
} // namespace nfs::audio
