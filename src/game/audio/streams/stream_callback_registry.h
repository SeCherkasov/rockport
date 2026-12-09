#pragma once

#include "core/original.h"
#include <cstddef>

namespace nfs::audio {
using StreamCallbackSlotTable = unsigned[32];
static_assert(sizeof(StreamCallbackSlotTable) == 0x80);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern StreamCallbackSlotTable streamCallbackSlots;
#endif

[[gnu::always_inline]] inline StreamCallbackSlotTable& StreamCallbackSlots() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return streamCallbackSlots;
#else
    return *reinterpret_cast<StreamCallbackSlotTable*>(0x009C1F44u);
#endif
}

struct __attribute__((may_alias)) StreamCallbackEntry {
    unsigned sequence;
    unsigned amountFlags;
    unsigned payload[6];
};
struct __attribute__((may_alias)) StreamCallbackSubmission {
    unsigned unk_00;
    unsigned amountFlags;
    unsigned unk_08;
    unsigned payload[6];
};
struct __attribute__((may_alias)) StreamCallbackEvent {
    unsigned short kind;
    unsigned short handle;
    unsigned value;
};
struct __attribute__((may_alias)) StreamCallbackRecord {
    int playbackGroup;
    unsigned sequence;
    unsigned writeWatermark;
    unsigned readWatermark;
    unsigned epochs[6];
    unsigned short selectors[6];
    unsigned short pending[6];
    short ringLength;
    signed char refundChannel;
    unsigned char unk_43;
    unsigned short readCursor;
    unsigned short writeCursor;
    unsigned pendingBytes;
    unsigned completedBytes;
    void* storage;
    void* singleCallback;
    void* tripleCallback;
    int context;
    unsigned short unk_60;
    unsigned char channels;
    unsigned char unk_63;
    unsigned ownedBuffers[6];
};
static_assert(sizeof(StreamCallbackEntry) == 0x20);
static_assert(offsetof(StreamCallbackSubmission, amountFlags) == 4);
static_assert(offsetof(StreamCallbackSubmission, payload) == 0x0c);
static_assert(sizeof(StreamCallbackEvent) == 8);
static_assert(sizeof(StreamCallbackRecord) == 0x7c);
static_assert(offsetof(StreamCallbackRecord, epochs) == 0x10);
static_assert(offsetof(StreamCallbackRecord, selectors) == 0x28);
static_assert(offsetof(StreamCallbackRecord, pending) == 0x34);
static_assert(offsetof(StreamCallbackRecord, ringLength) == 0x40);
static_assert(offsetof(StreamCallbackRecord, refundChannel) == 0x42);
static_assert(offsetof(StreamCallbackRecord, readCursor) == 0x44);
static_assert(offsetof(StreamCallbackRecord, writeCursor) == 0x46);
static_assert(offsetof(StreamCallbackRecord, pendingBytes) == 0x48);
static_assert(offsetof(StreamCallbackRecord, storage) == 0x50);
static_assert(offsetof(StreamCallbackRecord, singleCallback) == 0x54);
static_assert(offsetof(StreamCallbackRecord, context) == 0x5c);
static_assert(offsetof(StreamCallbackRecord, channels) == 0x62);
static_assert(offsetof(StreamCallbackRecord, ownedBuffers) == 0x64);

class StreamCallbackRegistry {
public:
    static unsigned StorageBytes(int extent);
    static int Register(void* single, void* triple, int context, void* storage, int bytes);
    static int Append(int handle, void* source);
    static int Headroom(int handle);
    static int Total(int handle);
    static int Drop(int handle);
    static int Take(int handle, int channel, int* length, int* flag);
    static void Refund(int handle, int channel, int amount);
    static void DispatchPending();
    static int Reset(int handle);

    static unsigned StorageBytesIncoming(volatile unsigned* input);
    static int RegisterIncoming(volatile unsigned* input);
    static int DropIncoming(volatile unsigned* input);
    static int TakeIncoming(volatile unsigned* input);
};
}  // namespace nfs::audio
