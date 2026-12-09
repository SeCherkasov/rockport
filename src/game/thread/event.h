#pragma once

#include <cstddef>

namespace nfs::thread {

// The event prefix is caller-owned. Only its handle at +4 is established here.
struct __attribute__((may_alias)) EventStorage {
    unsigned unk_00;
    void* handle;
};
static_assert(offsetof(EventStorage, handle) == 4);
static_assert(sizeof(EventStorage) == 8);

// Operations on the game's existing event storage; no implicit handle cleanup.
class Event {
public:
    static bool Create(void* storage);
    static int Signal(void* storage);
    static bool IsSignalled(void* storage);
    static unsigned Wait(void* storage);
    static int WaitTicks(void* storage, int ticks);
    static int Close(void* storage);
};

}  // namespace nfs::thread
