#include "game/audio/banks/message_bank_entry_walk.h"
#include "game/audio/banks/message_bank_cache.h"
#include "game/audio/banks/message_bank_channel_state.h"
#include "game/audio/banks/message_bank_records.h"
#include "game/audio/banks/message_bank_record_table.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"

namespace nfs::audio {
void* EntryAt_8349d8(void* record, int index);
unsigned ByteAt_834ad8(void* record, int index);
namespace {
typedef unsigned Word __attribute__((may_alias));
typedef int SignedWord __attribute__((may_alias));
typedef unsigned char Byte __attribute__((may_alias));
using NotifyFn = void(void*, unsigned, unsigned, unsigned);
struct __attribute__((may_alias)) BankRow {
    Word unk_00;
    void* record;
};
static_assert(sizeof(BankRow) == 8 && offsetof(BankRow, record) == 4);

template<class T> volatile T& At(void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(reinterpret_cast<unsigned>(base) + offset);
}
template<class T> volatile T* Offset(void* base, unsigned offset) {
    return reinterpret_cast<volatile T*>(reinterpret_cast<unsigned>(base) + offset);
}
void* Pointer(Word address) { return reinterpret_cast<void*>(address); }
unsigned GroupCount(void* pattern) { return At<Byte>(pattern, 2) >> 2; }
volatile MessageBankWalkGroup* Group(void* pattern, unsigned index) {
    const unsigned offset = At<Byte>(pattern, 8 + index);
    return Offset<MessageBankWalkGroup>(pattern, offset * 4u);
}
volatile MessageBankWalkEntry* Entries(volatile MessageBankWalkGroup* group) {
    return reinterpret_cast<volatile MessageBankWalkEntry*>(
        reinterpret_cast<unsigned>(group) + 12u);
}
void* BankTable() {
    const volatile auto& state = record_table_detail::TableState();
    return Pointer(state.slotAddress);
}
void* BankRecord(void* table, int bank) {
    return Offset<BankRow>(table, static_cast<unsigned>(bank) * 8u)->record;
}
NotifyFn* Notification() {
    return reinterpret_cast<NotifyFn*>(
        *reinterpret_cast<volatile Word*>(NFS_AT(bss_009C2BE8)));
}
}

__attribute__((noipa)) void MessageBankEntryWalk::ScatterIncoming(void* pattern, volatile Word* incoming) {
    // The provider writes the native output home; its contents remain observable
    // to subsequent callbacks. A success-without-write gets no new default.
    void* volatile destination;
    if (MessageBankRecords::ReadTableEnd(Pointer(incoming[0]),
                                         const_cast<void**>(&destination)) == 0)
        return;
    const unsigned groups = GroupCount(pattern);
    if (groups == 0)
        return;

    auto* stateGroup = Offset<MessageBankWalkStateGroup>(Pointer(incoming[1]), 4);
    unsigned comparison = groups;
    for (unsigned groupIndex = 0; groupIndex < comparison; ++groupIndex, ++stateGroup) {
        auto* const group = Group(pattern, groupIndex);
        if (group->entryCount <= 0)
            continue;
        auto* entry = Entries(group);
        int index = 0;
        do {
            if (entry->marker == 0xfe && (entry->destination & 0x80u) == 0) {
                const int bank = stateGroup->bank;
                void* const table = BankTable();
                void* const record = BankRecord(table, bank);
                const unsigned pick = stateGroup->pickIndex;
                void* const freshState = Pointer(incoming[1]);
                const int slot = At<Byte>(freshState, 0x92u + pick);
                auto* const found = static_cast<unsigned char*>(EntryAt_8349d8(record, slot));
                if (found != nullptr) {
                    const unsigned target = entry->destination;
                    const unsigned char value = *Offset<Byte>(found, static_cast<unsigned>(index));
                    void* const freshDestination = destination;
                    At<Byte>(freshDestination, target) = value;
                    comparison = groups;
                } else {
                    // Native EAX stays zero through the outer comparison when
                    // the last attempted lookup failed (833C07..833C38).
                    comparison = 0;
                }
            }
            ++index;
            ++entry;
        } while (index < group->entryCount);
    }
}

__attribute__((noipa)) void MessageBankEntryWalk::NotifyIncoming(void* pattern, volatile Word* incoming) {
    if (Notification() == nullptr)
        return;
    void* cached;
    if (MessageBankCache::Find(Pointer(incoming[0]), &cached) == 0)
        return;
    const int record = At<SignedWord>(cached, 4);
    void* const payload = Pointer(At<Word>(cached, 0));
    const unsigned kind = At<Byte>(payload, 9);
    const unsigned groups = GroupCount(pattern);
    for (unsigned groupIndex = 0; groupIndex < groups; ++groupIndex) {
        auto* const group = Group(pattern, groupIndex);
        const int count = group->entryCount;
        if (count <= 0)
            continue;
        auto* entry = Entries(group);
        const auto* const row = channel_state::PublishedRow(static_cast<unsigned>(record), groupIndex);
        for (int index = 0; index < count; ++index, ++entry) {
            const unsigned tagIndex = entry->tagIndex;
            if (tagIndex == 0xff)
                continue;
            void* const state = Pointer(incoming[1]);
            const unsigned tag = ByteAt_834ad8(state, static_cast<int>(tagIndex));
            void* const table = BankTable();
            const unsigned channel = row->pick;
            const int bank = static_cast<short>(row->tableIndex);
            void* const bankRecord = BankRecord(table, bank);
            auto* const found = static_cast<unsigned char*>(EntryAt_8349d8(bankRecord, static_cast<int>(channel)));
            if (found == nullptr)
                continue;
            const unsigned value = *Offset<Byte>(found, static_cast<unsigned>(index));
            const unsigned mask = 1u << (value & 31u);
            void* const probe = Pointer(incoming[0]);
            NotifyFn* const notify = Notification();
            notify(probe, tag, mask, kind);
        }
    }
}
} // namespace nfs::audio
