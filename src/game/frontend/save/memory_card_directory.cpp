#include "game/frontend/save/memory_card.h"
#include "game/frontend/save/memory_card_dialog_screen.h"
#include "game/save/storage.h"
#include "game/string/string.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void SyncNarrowString_660320(char*, unsigned);
void* ResolveThenReport_660270(void*, void*, void*);

namespace {
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
volatile MemoryCard* CurrentCard() {
    return Global<MemoryCard*>(NFS_AT(bss_0091CB20));
}
unsigned ReplayWord(unsigned value, unsigned width) {
    return reinterpret_cast<unsigned>(ResolveThenReport_660270(
        reinterpret_cast<void*>(value), reinterpret_cast<void*>(width),
        reinterpret_cast<void*>(9)));
}

// The stdcall record entry has a void consumer but retains its terminal
// replay call's opaque EAX. This does not change that provider's signature.
__attribute__((noipa)) unsigned SyncRecordTail(char* text) {
    SyncNarrowString_660320(text, 9);
    unsigned reply;
    asm volatile("" : "=a"(reply) :: "memory");
    return reply;
}
}  // namespace

unsigned MemoryCard::ReplayDirectoryRecordReply(save::StorageFileRecord& incoming) {
    volatile save::StorageFileRecord& record = incoming;
    SyncNarrowString_660320(record.name, 9);
    record.unk_04[0] = ReplayWord(record.unk_04[0], 0x10);
    record.unk_04[1] = ReplayWord(record.unk_04[1], 0x20);
    record.unk_04[2] = ReplayWord(record.unk_04[2], 0x20);
    record.unk_04[3] = ReplayWord(record.unk_04[3], 0x20);
    // Native 517EE1/517EF4 processes +18 before +14.
    record.unk_04[5] = ReplayWord(record.unk_04[5], 0x20);
    record.unk_04[4] = ReplayWord(record.unk_04[4], 0x20);
    char* const tail = reinterpret_cast<char*>(incoming.unk_1c);
    SyncNarrowString_660320(tail, 9);
    return SyncRecordTail(tail + 2);
}

void MemoryCard::ReplayDirectoryRecord(save::StorageFileRecord& record) {
    ReplayDirectoryRecordReply(record);
}

void MemoryCard::AppendDirectoryRecord(volatile MemoryCard* card,
                                       save::StorageFileRecord& incoming) {
    volatile save::StorageFileRecord& record = incoming;
    const unsigned kind = record.unk_04[0];
    const unsigned tag = record.unk_04[2];
    const unsigned flags = kind != 0 ? 2u : 0u;
    const char* const name = record.name;
    auto* const dialog = static_cast<MemoryCardDialogScreen*>(card->field_cc);
    dialog->AppendSaveRow({name, reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel)),
                           tag, flags});
}

void MemoryCard::CopyDirectoryName(volatile MemoryCard* card,
                                   save::StorageFileRecord& incoming) {
    volatile save::StorageFileRecord& record = incoming;
    const unsigned offset = card->field_4c << 4;
    const char* const name = record.name;
    const unsigned buffer = reinterpret_cast<unsigned>(card->field_44);
    // Native DWORD addition wraps before the address is used; no bound or
    // termination policy is added to this 16-byte name table.
    str::CopyN(reinterpret_cast<char*>(buffer + offset), name, 0x10);
}

unsigned MemoryCard::CountDirectoryRecord() {
    volatile MemoryCard* const card = CurrentCard();
    const unsigned count = card->field_4c;
    card->field_4c = count + 1;
    return reinterpret_cast<unsigned>(card);
}

unsigned MemoryCard::ReceiveDirectoryRecordBorrowed(
    save::StorageFileRecord* const volatile& incoming) {
    RecordCallback(10);
    // Native 54F62B holds the true input only after the trace callback.
    save::StorageFileRecord* const record = incoming;
    ReplayDirectoryRecordReply(*record);

    volatile MemoryCard* const card = CurrentCard();
    if (card->legacyScanPending != 0) {
        card->ownsUnderground2 = 1;
        return reinterpret_cast<unsigned>(card);
    }
    if (card->field_22 != 0) {
        card->field_21 = 1;
        return reinterpret_cast<unsigned>(card);
    }
    if (card->field_bc == 0) {
        AppendDirectoryRecord(card, *record);
        return CountDirectoryRecord();
    }
    if (static_cast<volatile save::StorageFileRecord&>(*record).unk_04[0] == 0) {
        CopyDirectoryName(card, *record);
        return CountDirectoryRecord();
    }
    return reinterpret_cast<unsigned>(card);
}

void MemoryCard::ReceiveDirectoryRecord(save::StorageFileRecord* record) {
    ReceiveDirectoryRecordBorrowed(record);
}
}  // namespace nfs::frontend
