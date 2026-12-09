#pragma once
#include "core/original.h"
#include <cstddef>
namespace nfs::audio {
struct StreamingRecord {
    volatile unsigned fallback;
    volatile int handle;
    volatile unsigned settled;
    volatile int mark;
    volatile unsigned position;
};
static_assert(sizeof(StreamingRecord) == 20);
// Device table 8C5F30, allocated as 114h bytes by CreateStream_82b640.
struct StreamingVoice {
    volatile unsigned table;
    volatile int handle;
    unsigned unk_08;
    volatile unsigned configuration, position;
    volatile int level, recordCount, lastQueued;
    volatile unsigned changed, sharedValue;
    volatile int mark;
    unsigned unk_2c;
    volatile unsigned markPosition;
    volatile int firstMark, firstHandle, complete;
    volatile unsigned counters[8];
    unsigned sharedFields[7];
    unsigned buffer[32];
    void* volatile header;
    volatile unsigned groupLevel, payload;
    StreamingRecord* volatile records;
    volatile unsigned windowBase, windowLength;

    StreamingVoice* Construct(volatile unsigned* arguments);
    void Destroy();
    StreamingVoice* Delete(volatile unsigned* arguments);
    int Claim(volatile unsigned* arguments);
    int ReleasePayload(volatile unsigned* arguments);
    int Rescale(volatile unsigned* arguments);
    int RebuildCounters();
    int SetLevel(volatile unsigned* arguments);
    int Seek(volatile unsigned* arguments);
    int Configure(volatile unsigned* arguments);
    unsigned Submit(volatile unsigned* arguments);
    int SetGroupLevel(volatile unsigned* arguments);
    int SetRate(volatile unsigned* arguments);
    unsigned SetWindow(volatile unsigned* arguments);
    int RecordStatus(volatile unsigned* arguments);
    int Queue(volatile unsigned* arguments);
    int ReleaseSlot();
    void LoadBuffer(volatile unsigned* arguments);
    void AccumulateRecord(int index, const int* reply,int tag);
    bool ShiftQueue();
    static int Create(volatile unsigned* arguments);
};
static_assert(offsetof(StreamingVoice, counters) == 0x40);
static_assert(offsetof(StreamingVoice, buffer) == 0x7c);
static_assert(offsetof(StreamingVoice, header) == 0xfc);
static_assert(offsetof(StreamingVoice, records) == 0x108);
static_assert(sizeof(StreamingVoice) == 0x114);
StreamingVoice* NFS_THISCALL ConstructStreaming_82adb0(StreamingVoice*, unsigned);
void NFS_THISCALL DestroyStreaming_82ae50(StreamingVoice*);
StreamingVoice* NFS_THISCALL DeleteStreaming_82b900(StreamingVoice*, unsigned);
int NFS_STDCALL CreateStream_82b640(void**, void*, float, int);
}
