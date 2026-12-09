#pragma once

#include "core/original.h"

namespace nfs::message {

struct EventArenaEntries;

struct QueuedEvent {
    unsigned vtable;
    unsigned bytes;
    void ResetBase();
    static void NFS_THISCALL ResetBaseStorage(void* event);
};
static_assert(sizeof(QueuedEvent) == 8);

// Events are retired by accounting their size; storage is recycled as an arena.
class EventArena {
public:
    static void* Initialize();
    static void* Rewind();
    static unsigned HasPending();
    // Retire queued events through their own deleting callbacks, then rewind.
    static unsigned Drain();
    static void* Allocate(unsigned bytes);
    // Fixed records supply their complete charge. The cursor advances even
    // when its previous value is zero; the caller then skips record stores.
    static unsigned char* ReserveRecord(unsigned charge);
    static void* Account(void* event);
    static void Retire(const QueuedEvent& event);
    static void RetireCharge(const unsigned& bytes);
    // Text storage is charged to its event, then advances the shared cursor.
    static char* CopyText(void* event, const char* text);
    static unsigned Release();

private:
    friend struct EventArenaEntries;
    // The native copy can overwrite the incoming event pointer cell.
    static char* CopyTextBorrowed(void* const volatile& event, const char* text)
        __attribute__((noinline, noipa));
};

}  // namespace nfs::message
