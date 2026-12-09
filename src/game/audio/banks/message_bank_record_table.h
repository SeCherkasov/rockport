#pragma once
#include <cstddef>
namespace nfs::audio {
// The table stores a serial followed by the address of its bank record.
struct __attribute__((may_alias)) MessageBankRecordSlot {
    unsigned serial;
    unsigned record;
};
static_assert(sizeof(unsigned) == 4 && sizeof(void*) == 4);
static_assert(sizeof(MessageBankRecordSlot) == 8);
static_assert(offsetof(MessageBankRecordSlot, record) == 4);
class MessageBankRecordTable {
public:
    static unsigned BytesFor(unsigned count);
    static void SetStorage(int count, void* block);
    static short InsertionIndex(void* record);
    static short FindFirst(unsigned key, void* found);
    static short FindPair(unsigned key, unsigned tie, void* found);
    static int AboveBound(int index, unsigned bound);
    static int IndexOf(const void* serial);
    static int Insert(void* record);
    static unsigned RecordFor(const void* serial);
};
namespace record_table_detail {
struct __attribute__((may_alias)) State {
    unsigned slotAddress;
    unsigned nextSerial;
    unsigned capacity;
    unsigned count;
};
static_assert(sizeof(State) == 16);
static_assert(offsetof(State, slotAddress) == 0 && offsetof(State, nextSerial) == 4);
static_assert(offsetof(State, capacity) == 8 && offsetof(State, count) == 12);
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
alignas(16) extern State recordTableState;
#endif
inline State& TableState() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return recordTableState;
#else
    return *reinterpret_cast<State*>(0x009c2c10u);
#endif
}
unsigned ResetState();

struct __attribute__((may_alias)) Incoming { volatile unsigned words[3]; };
void SetStorage(Incoming&);
unsigned InsertionIndex(Incoming&);
unsigned FindFirst(Incoming&);
unsigned FindPair(Incoming&);
int AboveBound(Incoming&);
int IndexOf(Incoming&);
}
}
