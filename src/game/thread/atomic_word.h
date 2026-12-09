#pragma once

#include "core/original.h"

namespace nfs::thread {

// A view of a native thread-library word; it does not own the surrounding record.
struct __attribute__((may_alias)) AtomicWord {
    int value;

    int ReadLocked();
    int DecrementAndRead();
    int IncrementAndRead();
    int AddAndRead(const volatile int& amount);
    int Exchange(int replacement);
    AtomicWord* Store(int replacement);
    AtomicWord* AssignAtomically(int replacement);
    AtomicWord* Add(int amount);
    AtomicWord* Subtract(int amount);
    AtomicWord* Increment();
    AtomicWord* Decrement();
    // Keep the actual-cell reread in its own function when called by a packet bridge.
    __attribute__((noipa)) int CompareAndCheck(int replacement, const volatile int& expected);
};
static_assert(sizeof(AtomicWord) == 4);

}  // namespace nfs::thread
