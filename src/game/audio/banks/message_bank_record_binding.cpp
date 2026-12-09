#include "game/audio/nodes/audio_node_list.h"
#include "game/audio/banks/message_bank_record_binding.h"
#include "game/audio/original_data/objects.h"
#include <cstddef>

namespace nfs::audio {
// Accepted intrusive-list boundaries; their implementations remain unchanged.
namespace {
typedef unsigned Word __attribute__((may_alias));
struct __attribute__((may_alias)) Record {
    unsigned char unk_00[10];
    unsigned short firstCount;
    unsigned short secondCount;
    unsigned short thirdCount;
    unsigned unk_10;
    unsigned firstRows;
    unsigned secondRows;
    unsigned thirdRows;
    unsigned char listNode[8];
};
struct __attribute__((may_alias)) Binding {
    unsigned short unk_00;
    unsigned short ticket;
};
struct __attribute__((may_alias)) Row12 {
    unsigned unk_00;
    unsigned address;
    Binding binding;
};
struct __attribute__((may_alias)) Row16 {
    unsigned unk_00[2];
    unsigned address;
    Binding binding;
};
static_assert(sizeof(unsigned) == 4 && sizeof(void*) == 4);
static_assert(offsetof(Record, firstCount) == 0x0a);
static_assert(offsetof(Record, secondCount) == 0x0c);
static_assert(offsetof(Record, thirdCount) == 0x0e);
static_assert(offsetof(Record, firstRows) == 0x14);
static_assert(offsetof(Record, secondRows) == 0x18);
static_assert(offsetof(Record, thirdRows) == 0x1c);
static_assert(offsetof(Record, listNode) == 0x20 && sizeof(Record) == 0x28);
static_assert(sizeof(Row12) == 12 && offsetof(Row12, address) == 4);
static_assert(offsetof(Row12, binding) == 8 && offsetof(Binding, ticket) == 2);
static_assert(sizeof(Row16) == 16 && offsetof(Row16, address) == 8);
static_assert(offsetof(Row16, binding) == 12 && sizeof(Binding) == 4);

void* List() { return reinterpret_cast<void*>(NFS_AT_INT(bss_009C29E4)); }

template<class Row>
void RelocateRows(volatile unsigned& base, volatile unsigned short& count,
                  unsigned bound, unsigned recordAddress) {
    unsigned index = 0;
    unsigned offset = 0;
    while (index < bound) {
        auto& before = *reinterpret_cast<volatile Row*>(base + offset);
        before.address = before.address + recordAddress;
        const unsigned short ticket = MessageBankRecordBinding::NextTicket();
        // Native reloads the table after issuing the ticket, even if it aliases.
        auto& after = *reinterpret_cast<volatile Row*>(base + offset);
        after.binding.ticket = ticket;
        bound = count;
        ++index;
        offset += sizeof(Row);
    }
}

template<class Row>
void InvalidateRows(volatile unsigned& base, volatile unsigned short& count) {
    unsigned bound = count;
    unsigned index = 0;
    unsigned offset = 0;
    while (index < bound) {
        auto& row = *reinterpret_cast<volatile Row*>(base + offset);
        auto& state = *reinterpret_cast<volatile Word*>(&row.binding);
        // The native OR of FFFFFFFF still reads the entire previous DWORD.
        const unsigned prior = state;
        (void)prior;
        state = 0xffffffffu;
        bound = count;
        ++index;
        offset += sizeof(Row);
    }
}
} // namespace

__attribute__((noipa)) int MessageBankRecordBinding::Attach(void* pointer) {
    auto& record = *static_cast<volatile Record*>(pointer);
    const unsigned self = reinterpret_cast<unsigned>(pointer);
    const unsigned firstCount = record.firstCount;
    unsigned cursor = self + sizeof(Record);
    record.firstRows = cursor;
    cursor += firstCount * sizeof(Row12);
    const unsigned secondCount = record.secondCount;
    record.secondRows = cursor;
    cursor += secondCount * sizeof(Row12);
    record.thirdRows = cursor;
    RelocateRows<Row12>(record.firstRows, record.firstCount, firstCount, self);
    RelocateRows<Row12>(record.secondRows, record.secondCount, record.secondCount, self);
    RelocateRows<Row16>(record.thirdRows, record.thirdCount, record.thirdCount, self);
    ::nfs::audio::AudioNodeList::PushFront(List(), reinterpret_cast<void*>(self + offsetof(Record, listNode)));
    return 0;
}

__attribute__((noipa)) int MessageBankRecordBinding::Detach(void* pointer) {
    auto& record = *static_cast<volatile Record*>(pointer);
    InvalidateRows<Row12>(record.firstRows, record.firstCount);
    InvalidateRows<Row12>(record.secondRows, record.secondCount);
    InvalidateRows<Row16>(record.thirdRows, record.thirdCount);
    ::nfs::audio::AudioNodeList::Unlink(List(), reinterpret_cast<void*>(reinterpret_cast<unsigned>(pointer)
                                               + offsetof(Record, listNode)));
    return 0;
}
} // namespace nfs::audio
