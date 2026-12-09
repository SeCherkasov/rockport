#include "game/audio/banks/message_bank_queue_storage.h"
#include "game/audio/banks/message_bank_storage.h"
#include "game/audio/banks/message_bank_resident_rows.h"
#include "game/audio/banks/message_bank_channel_state.h"
#include "game/audio/banks/message_bank_record_table.h"
#include "game/audio/banks/message_bank_row_state.h"
#include "game/audio/banks/message_bank_layout.h"
#include "game/audio/banks/message_bank_cache.h"
#include "game/audio/banks/message_bank_slot_resolution.h"
#include "game/audio/channels/channel_entry_selection.h"
#include "game/audio/banks/message_bank_runtime.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include <cstddef>

namespace nfs::audio::channel_state {
constinit ChannelTable messageBankChannels{};
}

namespace nfs::audio::message_bank_rows {
constinit ResidentTable residentRows{};
}

namespace nfs::audio {
namespace {
typedef unsigned Word __attribute__((may_alias));
typedef unsigned short Half __attribute__((may_alias));
using channel_state::ChannelRow;
using channel_state::ChannelStorage;
using channel_state::ChannelAt;
using channel_state::PublishedRow;
static_assert(sizeof(unsigned) == 4 && sizeof(void*) == 4);

volatile Word* Counters() { return ::nfs::Opaque(&message_bank_queue::Storage().liveCounts[0]); }
volatile Word* Owners() { return ::nfs::Opaque(reinterpret_cast<volatile Word*>(message_bank_queue::Storage().assignedRows)); }
void ResetChannelFields(ChannelStorage* storage) {
    storage->descriptor = 0;
    storage->shape = 0;
    storage->selected = 0;
    storage->active = 0;
    storage->rowCount = 0;
    storage->unk_0b = 0;
    storage->indices = nullptr;
    for (auto& row : storage->rows) {
        row.value |= ~0u;
        row.tableIndex |= 0xffffu;
        row.bound |= 0xffffu;
        row.pick = 0;
    }
}
}


// Startup discards channel contents without releasing indices. ClearChannel
// performs its existing release stage before using the same reset policy.
void MessageBankStorage::InitializeChannels() {
    for (auto& channel : channel_state::Channels()) {
        ResetChannelFields(&channel);
    }
}

unsigned MessageBankStorage::ChannelActive(unsigned channel) {
    return ChannelAt(channel)->active;
}

void MessageBankStorage::ResetGroups(bool clearUnconditionally) {
    auto* const counters = Counters();
    auto* const owners = Owners();
    for (unsigned group = 0; group != message_bank_queue::kChannelCount; ++group) {
        if (clearUnconditionally) {
            counters[group] = 0;
            owners[group] |= ~0u;
        } else {
            owners[group] |= ~0u;
            if (counters[group] != 0) counters[group] = 0;
        }
    }
}

// 831E63: clear directory fields before releasing each held allocation.
void MessageBankStorage::InitializeResidents() {
    ResetGroups(true);
    auto* entry = &message_bank_rows::Residents()[0];
    for (unsigned left = message_bank_rows::kResidentRowCount; left != 0; --left, ++entry) {
        void* const block = entry->message;
        entry->occupied = 0;
        entry->tag = 0;
        entry->stamp = 0;
        entry->record = nullptr;
        entry->channel = 0xff;
        if (block != nullptr) MessageBankRuntime::Release(block);
        entry->message = nullptr;
    }
    *reinterpret_cast<volatile Word*>(NFS_AT(bss_009C2A1C)) = 0;
    *reinterpret_cast<volatile Half*>(NFS_AT(bss_009C29F0)) = 0;
}

// 831F03: inactive entries are untouched. The callback can change group.
void MessageBankStorage::ReleaseResidents() {
    auto* entry = &message_bank_rows::Residents()[0];
    for (unsigned left = message_bank_rows::kResidentRowCount; left != 0; --left, ++entry) {
        if (entry->occupied == 0) continue;
        void* const block = entry->message;
        entry->occupied = 0;
        if (block != nullptr) {
            MessageBankRuntime::Release(block);
            entry->message = nullptr;
        }
        const unsigned group = entry->channel;
        auto* const counters = Counters();
        counters[group] = counters[group] - 1u;
    }
    ResetGroups(false);
    MessageBankRuntime::ResetSlots();
    asm volatile("" ::: "memory");
}

// 833FC8: retain the channel address, release its block, then reset its rows.
void MessageBankStorage::ClearChannel(unsigned channel) {
    auto* const storage = ChannelAt(channel);
    void* const block = storage->indices;
    if (block != nullptr) {
        MessageBankRuntime::Release(block);
        storage->indices = nullptr;
    }
    ResetChannelFields(storage);
}
} // namespace nfs::audio
NFS_BIND_CODE(0x00831e63, nfs::audio::MessageBankStorage::InitializeResidents);
NFS_DIAGNOSTIC_CODE(0x00831e63, nfs::audio::MessageBankStorage::InitializeResidents);
NFS_BIND_CODE(0x00831f03, nfs::audio::MessageBankStorage::ReleaseResidents);
NFS_DIAGNOSTIC_CODE(0x00831f03, nfs::audio::MessageBankStorage::ReleaseResidents);
NFS_BIND_CODE(0x00833fc8, nfs::audio::MessageBankStorage::ClearChannel);
NFS_DIAGNOSTIC_CODE(0x00833fc8, nfs::audio::MessageBankStorage::ClearChannel);

namespace nfs::audio {
namespace {
bool ReplaceChannelIndices(ChannelStorage* storage, ChannelSelectionEntry* descriptor) {
    unsigned* const old = storage->indices;
    if (old != nullptr) MessageBankRuntime::Release(old);
    const int count = static_cast<signed char>(
        static_cast<const volatile ChannelSelectionEntry*>(descriptor)->unk_0b);
    auto* const allocation = static_cast<unsigned*>(
        MessageBankRuntime::Allocate(static_cast<unsigned>(count) * 4u + 4u));
    storage->indices = allocation;
    return allocation != nullptr;
}

void CopyChannelIndices(ChannelStorage* storage, ChannelSelectionEntry* descriptor,
                        const unsigned* source) {
    const auto* fields = static_cast<const volatile ChannelSelectionEntry*>(descriptor);
    const auto* indices = static_cast<const volatile unsigned*>(source);
    for (int index = 0; index <= static_cast<signed char>(fields->unk_0b); ++index) {
        // Native reloads the destination allocation before reading the source DWORD.
        auto* destination = static_cast<volatile unsigned*>(storage->indices);
        const unsigned value = indices[index];
        destination[index] = value;
    }
}

void ProjectChannelRows(ChannelStorage* storage, MessageBankResolvedSlot* records, unsigned count) {
    const auto* mapping = reinterpret_cast<const volatile unsigned char*>(records);
    unsigned sourceAddress = reinterpret_cast<unsigned>(records);
    unsigned destinationAddress = reinterpret_cast<unsigned>(storage) + 16u;
    for (unsigned left = count; left != 0; --left, sourceAddress += 12u, destinationAddress += 12u) {
        const auto* source = reinterpret_cast<const volatile MessageBankResolvedSlot*>(sourceAddress);
        auto* destination = reinterpret_cast<ChannelRow*>(destinationAddress);
        destination->tableIndex = source->tableIndex;
        destination->value = static_cast<unsigned>(source->value);
        destination->bound = source->bound;
        const unsigned char pick = source->unk_0a;
        destination->pick = mapping[0x92u + pick];
    }
}
} // namespace

void NFS_REGPARM3 MessageBankStorage::BindChannel(unsigned channel, unsigned,
        ChannelSelectionEntry* descriptor, MessageBankResolvedSlot* records,
        void* shape, unsigned char selected, const unsigned* indices) {
    auto* const storage = ChannelAt(channel);
    if (!ReplaceChannelIndices(storage, descriptor)) return;
    storage->shape = shape;
    storage->selected = selected;
    storage->descriptor = descriptor;
    CopyChannelIndices(storage, descriptor, indices);
    storage->active = 1;
    const unsigned copies = static_cast<const volatile unsigned char*>(shape)[2] >> 2;
    ProjectChannelRows(storage, records, copies);
    storage->rowCount = static_cast<unsigned char>(copies);
}
} // namespace nfs::audio

NFS_BIND_CODE(0x00834081, nfs::audio::MessageBankStorage::BindChannel);
NFS_DIAGNOSTIC_CODE(0x00834081, nfs::audio::MessageBankStorage::BindChannel);

namespace nfs::audio {
// Existing cdecl span provider; its output words are used only on success.
int Span_8349fa(void* record, int index, unsigned* start, unsigned* length);

namespace {
// Public packet passed by address to the one-argument cdecl notification hook.
struct ChannelEntryNote {
    unsigned key;
    unsigned position;
    unsigned length;
    unsigned word;
    unsigned channel;
    unsigned tag;
    unsigned kind;
    unsigned first;
};
using ChannelEntryNotify = void(ChannelEntryNote*);

unsigned char RecordByte(void* record, unsigned offset) {
    return static_cast<const volatile unsigned char*>(record)[offset];
}
unsigned short RecordHalf(void* record, unsigned offset) {
    return *reinterpret_cast<const volatile Half*>(reinterpret_cast<unsigned>(record) + offset);
}
ChannelEntryNotify* EntryNotify() {
    return *reinterpret_cast<ChannelEntryNotify* volatile*>(NFS_AT(bss_009C2BE0));
}
unsigned PairTable() {
    const volatile auto& state = record_table_detail::TableState();
    return state.slotAddress;
}
bool RevalidateChannelRows(unsigned channel, unsigned count) {
    for (unsigned index = 0; index < count; ++index) {
        auto* const row = PublishedRow(channel, index);
        const short cached = static_cast<short>(row->tableIndex);
        const unsigned key = row->value;
        const unsigned pairs = PairTable();
        // A cached -1 deliberately probes the pair immediately before the table.
        const auto* pair = reinterpret_cast<const volatile MessageBankRecordSlot*>(
            pairs + static_cast<unsigned>(cached) * 8u);
        if (pair->serial == key) continue;
        const int found = MessageBankRecordTable::IndexOf(reinterpret_cast<const void*>(key));
        row->tableIndex = static_cast<unsigned short>(found);
        if (static_cast<short>(found) < 0) return false;
    }
    return true;
}

void DropPublishedFlag(void* stream, unsigned entry, unsigned char flags) {
    if ((flags & 0x80u) == 0) return;
    if (*reinterpret_cast<volatile int*>(NFS_AT(data_0090D24C)) == 0) return;
    auto* const bits = static_cast<volatile unsigned char*>(MessageBankLayout::RowBase(stream));
    auto* const flag = bits + entry / 8u + 1u;
    *flag = static_cast<unsigned char>(*flag & ~static_cast<unsigned char>(1u << (entry % 8u)));
}

unsigned PositionInRepeat(void* stream, short repeat, unsigned start) {
    if (repeat == -1) return start;
    const unsigned scale = static_cast<unsigned>(RecordByte(stream, 7)) + 1u;
    const unsigned length = RecordHalf(stream, 8);
    const unsigned whole = scale * length * static_cast<unsigned>(repeat);
    return (whole << 8) + start;
}
} // namespace

int MessageBankStorage::PublishEntries(void* handle, void* record, unsigned* scratch) {
    if (EntryNotify() == nullptr) return 0;
    void* found = nullptr;
    if (MessageBankCache::Find(scratch, &found) == 0) return 0;
    auto* const route = static_cast<message_bank_queue::CachedPair*>(found);
    const unsigned channel = route->route;
    void* const payload = route->payload;
    const unsigned kind = RecordByte(payload, 9);
    const unsigned count = RecordByte(record, 2) >> 2;
    if (!RevalidateChannelRows(channel, count)) return 0;

    unsigned total = 0;
    for (unsigned index = 0; index < count; ++index) {
        const unsigned pairs = PairTable();
        auto* const row = PublishedRow(channel, index);
        const short cached = static_cast<short>(row->tableIndex);
        const unsigned entry = row->pick;
        const auto* pair = reinterpret_cast<const volatile MessageBankRecordSlot*>(
            pairs + static_cast<unsigned>(cached) * 8u);
        void* const stream = reinterpret_cast<void*>(pair->record);
        // Own native order: flags are read before holding the row's key.
        const unsigned char flags = RecordByte(stream, 4);
        const unsigned key = row->value;
        DropPublishedFlag(stream, entry, flags);

        unsigned start = 0;
        unsigned length = 0;
        if (Span_8349fa(stream, static_cast<int>(entry), &start, &length) == 0) continue;
        const short repeat = static_cast<short>(row->bound);
        const unsigned position = PositionInRepeat(stream, repeat, start);
        total += length;

        ChannelEntryNote note;
        note.key = key;
        note.position = position;
        note.length = length;
        note.word = *static_cast<volatile unsigned*>(scratch);
        note.channel = channel;
        note.tag = RecordHalf(stream, 2);
        note.kind = kind;
        note.first = index == 0 ? ((RecordByte(handle, 0x0a) >> 5) & 1u) : 0u;
        EntryNotify()(&note);
        MessageBankRowState::Push(stream, static_cast<unsigned char>(entry));
    }
    const int divisor = *reinterpret_cast<volatile int*>(NFS_AT(bss_009C29F4));
    if (divisor == 0) return 0;
    const int numerator = __builtin_bit_cast(int, total * 100u);
    return numerator / divisor;
}
} // namespace nfs::audio
