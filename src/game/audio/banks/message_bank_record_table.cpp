#include "game/audio/banks/message_bank_record_table.h"
#include "game/audio/banks/message_bank_row_state.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
namespace nfs::audio {
namespace record_table_detail {
alignas(16) constinit State recordTableState{};

unsigned ResetState() {
    volatile auto& state = TableState();
    state.slotAddress = 0;
    state.capacity = 0;
    state.count = 0;
    state.nextSerial = 0;
    return 0;
}
}

namespace {
using Slot = MessageBankRecordSlot;
typedef unsigned short AliasHalf __attribute__((may_alias));
typedef unsigned AliasWord __attribute__((may_alias));
struct __attribute__((may_alias)) RecordKey {
    unsigned short first;
    unsigned short second;
    unsigned char flags;
    unsigned char unk_05[5];
    unsigned short bound;
};
static_assert(offsetof(RecordKey, flags) == 4);
static_assert(offsetof(RecordKey, bound) == 0x0a);
volatile RecordKey& Key(unsigned address) { return *reinterpret_cast<volatile RecordKey*>(address); }
template<class T> volatile T& Cell(unsigned address) { return *reinterpret_cast<volatile T*>(address); }
volatile Slot& AtSlot(const volatile Slot* table, unsigned index) {
    return *reinterpret_cast<volatile Slot*>(reinterpret_cast<unsigned>(table) + index * 8u);
}
volatile record_table_detail::State& LiveState() { return record_table_detail::TableState(); }
volatile Slot* Storage() { return reinterpret_cast<volatile Slot*>(LiveState().slotAddress); }
volatile unsigned& Capacity() { return LiveState().capacity; }
volatile unsigned& Count() { return LiveState().count; }
volatile unsigned& Serial() { return LiveState().nextSerial; }
unsigned KeyAddress(record_table_detail::Incoming& in) { return in.words[0]; }
unsigned short Second(record_table_detail::Incoming& in) { return Key(KeyAddress(in)).second; }
unsigned short Wanted(record_table_detail::Incoming& in) { return *reinterpret_cast<volatile AliasHalf*>(&in.words[0]); }
int WrappedAdd(int a, int b) { return static_cast<int>(static_cast<unsigned>(a) + static_cast<unsigned>(b)); }
int Middle(int low, int high) { return WrappedAdd(low, high) / 2; }
unsigned Failure(unsigned eax) { return eax | 0xffffu; }
unsigned WithLow(unsigned eax, unsigned low) { return (eax & 0xffff0000u) | (low & 0xffffu); }
// Each comparison owns its reads; the incoming key pointer and its second
// WORD can alias the table and must not be carried across comparisons.
bool Below(unsigned first, record_table_detail::Incoming& in, unsigned entry) {
    const unsigned other = Key(entry).first;
    if (first == other) return Second(in) < Key(entry).second;
    return first < other;
}
bool Above(unsigned first, record_table_detail::Incoming& in, unsigned entry) {
    const unsigned other = Key(entry).first;
    if (first == other) return Second(in) > Key(entry).second;
    return first > other;
}
}
unsigned MessageBankRecordTable::BytesFor(unsigned count) { return count * sizeof(Slot); }
namespace record_table_detail {
__attribute__((noipa)) void SetStorage(Incoming& in) {
    const unsigned block = in.words[1];
    const int count = static_cast<int>(in.words[0]);
    Capacity() = static_cast<unsigned>(count);
    LiveState().slotAddress = block;
    if (!block || count <= 0) return;
    unsigned index = 0;
    do {
        // Native AND-zero operations read their destination before writing.
        auto* slot = &AtSlot(Storage(), static_cast<unsigned>(index));
        const unsigned priorSerial = slot->serial; (void)priorSerial;
        slot->serial = 0;
        slot = &AtSlot(Storage(), static_cast<unsigned>(index));
        const unsigned priorRecord = slot->record; (void)priorRecord;
        slot->record = 0;
        ++index;
    } while (static_cast<int>(index) < static_cast<int>(Capacity()));
}
__attribute__((noipa)) unsigned InsertionIndex(Incoming& in) {
    const unsigned count = Count();
    int low = 0, high = static_cast<int>(count - 1u);
    unsigned result = count;
    if (count == 0) return WithLow(result, 0);
    if (high < 0) return Failure(result);
    const unsigned keyAddress = KeyAddress(in);
    const auto* table = Storage();
    const unsigned first = Key(keyAddress).first;
    for (;;) {
        const int middle = Middle(low, high);
        result = static_cast<unsigned>(middle);
        const unsigned entry = AtSlot(table, static_cast<unsigned>(middle)).record;
        if (first == Key(entry).first && Second(in) == Key(entry).second) return Failure(result);
        if (middle == 0 && Below(first, in, AtSlot(table, 0).record)) return WithLow(result, 0);
        if (Below(first, in, entry) && Above(first, in, AtSlot(table, static_cast<unsigned>(middle) - 1u).record)) return result;
        if (Above(first, in, entry)) {
            low = WrappedAdd(middle, 1);
            if (AtSlot(table, static_cast<unsigned>(low)).record == 0) return WithLow(result, static_cast<unsigned>(low));
        } else high = WrappedAdd(middle, -1);
        if (low > high) return Failure(result);
    }
}
__attribute__((noipa)) unsigned FindFirst(Incoming& in) {
    const auto* table = Storage();
    const unsigned count = Count();
    int low = 0, high = static_cast<int>(count - 1u);
    unsigned result = count;
    if (!table || count == 0 || high < 0) return Failure(result);
    for (;;) {
        const int middle = Middle(low, high);
        result = static_cast<unsigned>(middle);
        const unsigned entry = AtSlot(table, static_cast<unsigned>(middle)).record;
        const unsigned key = Key(entry).first;
        unsigned wanted = Wanted(in);
        if (wanted == key) {
            const unsigned serial = AtSlot(table, static_cast<unsigned>(middle)).serial;
            *reinterpret_cast<volatile AliasWord*>(in.words[1]) = serial;
            return result;
        }
        if (wanted > key) low = WrappedAdd(middle, 1);
        else high = WrappedAdd(middle, -1);
        if (low > high) return Failure(result);
    }
}
__attribute__((noipa)) unsigned FindPair(Incoming& in) {
    const auto* table = Storage();
    const unsigned count = Count();
    int low = 0, high = static_cast<int>(count - 1u);
    unsigned result = count;
    if (!table || count == 0 || high < 0) return Failure(result);
    const unsigned tie = *reinterpret_cast<volatile AliasHalf*>(&in.words[1]);
    for (;;) {
        const int middle = Middle(low, high);
        result = static_cast<unsigned>(middle);
        const unsigned entry = AtSlot(table, static_cast<unsigned>(middle)).record;
        const unsigned key = Key(entry).first;
        unsigned wanted = Wanted(in);
        if (wanted == key) {
            if (tie == Key(entry).second) {
                const unsigned serial = AtSlot(table, static_cast<unsigned>(middle)).serial;
                *reinterpret_cast<volatile AliasWord*>(in.words[2]) = serial;
                return result;
            }
            wanted = Wanted(in);
        }
        bool moveUp = wanted > key;
        if (!moveUp) {
            wanted = Wanted(in);
            moveUp = wanted == key && tie > Key(entry).second;
        }
        if (moveUp) {
            low = WrappedAdd(middle, 1);
            result = static_cast<unsigned>(low);
        } else high = WrappedAdd(middle, -1);
        if (low > high) return Failure(result);
    }
}
__attribute__((noipa)) int AboveBound(Incoming& in) {
    const auto* table = Storage();
    if (!table) return 0;
    const int index = static_cast<int>(in.words[0]);
    if (index < 0) return 0;
    const unsigned value = Key(AtSlot(table, static_cast<unsigned>(index)).record).bound;
    if (value == 0xffffu) return 0;
    return value > in.words[1] ? 1 : 0;
}
__attribute__((noipa)) int IndexOf(Incoming& in) {
    const int count = static_cast<int>(Count());
    if (count <= 0) return -1;
    int index = 0;
    do {
        const unsigned serial = AtSlot(Storage(), static_cast<unsigned>(index)).serial;
        if (serial == in.words[0]) return index;
        ++index;
    } while (index < count);
    return -1;
}
}
int MessageBankRecordTable::Insert(void* record) {
    if (!Storage()) return -1;
    const int place = InsertionIndex(record);
    if (place >= static_cast<int>(Capacity()) || place < 0) return -1;
    if (Key(reinterpret_cast<unsigned>(record)).flags & 0x80u)
        MessageBankRowState::MarkBitmapRange(record);
    int index = static_cast<int>(Count());
    while (index > place) {
        auto* slot = &AtSlot(Storage(), static_cast<unsigned>(index));
        slot->serial = AtSlot(slot, 0xffffffffu).serial;
        slot->record = AtSlot(slot, 0xffffffffu).record;
        --index;
    }
    AtSlot(Storage(), static_cast<unsigned>(place)).record = reinterpret_cast<unsigned>(record);
    const unsigned serial = Serial();
    AtSlot(Storage(), static_cast<unsigned>(place)).serial = serial;
    Serial() = Serial() + 1u;
    Count() = Count() + 1u;
    return static_cast<int>(serial);
}
unsigned MessageBankRecordTable::RecordFor(const void* serial) {
    if (Cell<AliasWord>(NFS_AT(bss_009C2C0C)) != 0x01789a34u) return 0;
    const auto* table = Storage();
    if (!table) return 0;
    const int index = IndexOf(serial);
    return index < 0 ? 0 : AtSlot(table, static_cast<unsigned>(index)).record;
}
}
