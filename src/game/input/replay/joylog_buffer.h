#pragma once

#include <cstddef>

#include "core/original.h"

namespace nfs::replay {

struct JoylogEntry {
    int kind;
    int width;
    unsigned value;
};
static_assert(sizeof(JoylogEntry) == 12);
static_assert(offsetof(JoylogEntry, kind) == 0);
static_assert(offsetof(JoylogEntry, width) == 4);
static_assert(offsetof(JoylogEntry, value) == 8);

struct JoylogBuffer {
    int position;
    unsigned pending;
    int windowEnd;
    int windowBase;
    int streamEnd;
    char path[0x104];
    unsigned char data[0x4000];

    static JoylogBuffer* Construct(void* storage, const char* path, int streamEnd);
    static JoylogBuffer* Create(const char* path, int streamEnd);
    // Release storage only; EOF and destruction do not implicitly flush.
    void Release();
    void LoadWindow(int position);
    unsigned AddEntry(const JoylogEntry& entry, unsigned position);
    static unsigned DecodeEntry(JoylogEntry& entry, const unsigned char* source);
    unsigned ReadEntryAt(JoylogEntry& entry, unsigned position) const;
    unsigned GetData(unsigned bits, unsigned channel);
    // The physical entry retains its native pending entry and saved ESI cells.
    __attribute__((naked, noipa))
    static int NFS_THISCALL AddData(JoylogBuffer* self, unsigned value, int bits, unsigned channel);
    // Flush the current recording buffer; transports the native branch EAX.
    __attribute__((naked, noipa))
    static unsigned FlushOutput();
    void Flush();
    int ScanNearby() const;

private:
    __attribute__((noipa, force_align_arg_pointer))
    static int AppendRecordedEntry(JoylogBuffer* self, JoylogEntry* entry, int bytes);
    __attribute__((noipa, force_align_arg_pointer))
    static unsigned FlushHeld(JoylogBuffer* self, int remaining);
    void Refill();
    const unsigned char* CompleteRecordAt(int position) const;
};
static_assert(sizeof(JoylogBuffer) == 0x4118);
static_assert(offsetof(JoylogBuffer, position) == 0x00);
static_assert(offsetof(JoylogBuffer, pending) == 0x04);
static_assert(offsetof(JoylogBuffer, windowEnd) == 0x08);
static_assert(offsetof(JoylogBuffer, windowBase) == 0x0c);
static_assert(offsetof(JoylogBuffer, streamEnd) == 0x10);
static_assert(offsetof(JoylogBuffer, path) == 0x14);
static_assert(offsetof(JoylogBuffer, data) == 0x118);

}  // namespace nfs::replay
