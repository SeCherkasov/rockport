#pragma once

#include "core/original.h"

#include <cstddef>

namespace nfs::frontend {

// Native script events are three storage words, not pointers to event objects.
struct __attribute__((may_alias)) FEEventRecord {
    unsigned message;
    unsigned kind;
    unsigned position;
};
static_assert(sizeof(FEEventRecord) == 0xc);
static_assert(offsetof(FEEventRecord, kind) == 4);
static_assert(offsetof(FEEventRecord, position) == 8);

// Embedded at FEScript+0x24. Release clears only the pointer, not the count.
struct __attribute__((may_alias)) FEEventArray {
    unsigned count;
    FEEventRecord* records;

    static void NFS_THISCALL Resize(FEEventArray* self, unsigned count);
    static void NFS_THISCALL Release(FEEventArray* self);
    void ResizeBorrowed(volatile unsigned& incoming);

private:
    static void CopyForward(void* destination, const void* source, unsigned bytes);
    static void ClearForward(void* destination, unsigned bytes);
};
static_assert(sizeof(FEEventArray) == 8);
static_assert(offsetof(FEEventArray, records) == 4);

// Actual five incoming words of 5BC530. The third becomes the index; the
// inclusive-end adjustment changes the fifth before any event callbacks.
struct __attribute__((may_alias)) ScriptEventPacket {
    volatile unsigned engine;
    volatile unsigned object;
    volatile unsigned scriptOrIndex;
    volatile unsigned first;
    volatile unsigned limit;
};
static_assert(sizeof(ScriptEventPacket) == 20);
static_assert(offsetof(ScriptEventPacket, scriptOrIndex) == 8);
static_assert(offsetof(ScriptEventPacket, limit) == 16);

}  // namespace nfs::frontend
