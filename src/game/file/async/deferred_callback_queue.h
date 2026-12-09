#pragma once
#include <cstddef>

namespace nfs::file {

using DeferredFileCallback = void(unsigned argument);
struct DeferredFileCallbackRecord {
    DeferredFileCallback* callback;
    unsigned argument;
};
static_assert(sizeof(DeferredFileCallbackRecord) == 8);
static_assert(offsetof(DeferredFileCallbackRecord, argument) == 4);

// Completions are removed before invocation. Nested posts follow callbacks
// already waiting, including the process-owned overflow FIFO.
class DeferredFileCallbackQueue final {
public:
    static void Enqueue(DeferredFileCallback* callback, unsigned argument);
    static void Drain();

private:
    friend struct DeferredFileCallbackEntries;
    static unsigned EnqueueIncoming(volatile unsigned* actualPair)
        __attribute__((noipa));
    static void Refill();
};

}  // namespace nfs::file
