#include "game/file/async/deferred_callback_queue.h"
#include "game/file/file_storage.h"
#include "core/original.h"
#include "game/memory/byte_memory.h"
#include "core/original_data/shared/objects.h"

#include <cstdlib>
#ifdef _WIN32
#include <windows.h>
#endif

namespace nfs::file {
namespace {
constexpr unsigned kCapacity = 8;
constinit DeferredFileCallbackRecord callbackRecords[kCapacity]{};
static_assert(sizeof(callbackRecords) == 0x40);

struct OverflowRecord {
    OverflowRecord* next;
    DeferredFileCallbackRecord record;
};
OverflowRecord* overflowHead = nullptr;
OverflowRecord* overflowTail = nullptr;

volatile unsigned& Count() {
    return DeferredCallbackCount();
}
DeferredFileCallbackRecord* Records() {
    return callbackRecords;
}
void ValidateCount(unsigned count) {
    if (count > kCapacity) __builtin_trap();
}
void ReleaseOverflow(OverflowRecord* record) {
#ifdef _WIN32
    ::HeapFree(::GetProcessHeap(), 0, record);
#else
    std::free(record);
#endif
}
}  // namespace

void DeferredFileCallbackQueue::Refill() {
    ValidateCount(Count());
    while (overflowHead != nullptr && Count() < kCapacity) {
        OverflowRecord* const node = overflowHead;
        overflowHead = node->next;
        if (overflowHead == nullptr) overflowTail = nullptr;
        const unsigned slot = Count();
        Count() = slot + 1;
        Records()[slot] = node->record;
        ReleaseOverflow(node);
    }
}

unsigned DeferredFileCallbackQueue::EnqueueIncoming(volatile unsigned* actualPair) {
    const unsigned count = Count();
    asm volatile("" ::: "memory");
    const unsigned argument = actualPair[1];
    ValidateCount(count);
    const unsigned destination = reinterpret_cast<unsigned>(Records()) + count * 8u;
    if (count < kCapacity && overflowHead == nullptr) {
        // Native reads S8 before publishing count, then samples S4 late. The
        // raw entry lends those original cells rather than copying a packet.
        Count() = count + 1;
        asm volatile("" ::: "memory");
        auto* const callback = reinterpret_cast<DeferredFileCallback*>(actualPair[0]);
        auto* const slot = reinterpret_cast<volatile DeferredFileCallbackRecord*>(destination);
        slot->callback = callback;
        slot->argument = argument;
        return destination;
    }

    // Preserve the accepted bounded queue policy: no callback can be lost or
    // overwrite the separate file-completion ring after the eight fast slots.
    auto* const callback = reinterpret_cast<DeferredFileCallback*>(actualPair[0]);
    auto* const node = static_cast<OverflowRecord*>(
#ifdef _WIN32
        ::HeapAlloc(::GetProcessHeap(), 0, sizeof(OverflowRecord))
#else
        std::malloc(sizeof(OverflowRecord))
#endif
    );
    if (node == nullptr) std::abort();
    node->next = nullptr;
    node->record = {callback, argument};
    if (overflowTail == nullptr) overflowHead = node;
    else overflowTail->next = node;
    overflowTail = node;
    Refill();
    return destination;
}

void DeferredFileCallbackQueue::Enqueue(DeferredFileCallback* callback, unsigned argument) {
    unsigned pair[] = {reinterpret_cast<unsigned>(callback), argument};
    EnqueueIncoming(pair);
}

void DeferredFileCallbackQueue::Drain() {
    Refill();
    int count = static_cast<int>(Count());
    while (count != 0) {
        ValidateCount(static_cast<unsigned>(count));
        auto* const first = reinterpret_cast<volatile DeferredFileCallbackRecord*>(Records());
        DeferredFileCallback* const call = first->callback;
        asm volatile("" ::: "memory");
        const unsigned argument = first->argument;
        if (count > 1) {
            // Keep the accepted bounded shift, excluding the adjacent ring.
            memory::MoveBytes(Records(), Records() + 1,
                              static_cast<unsigned>(count - 1) << 3);
            count = static_cast<int>(Count());
        }
        Count() = static_cast<unsigned>(count) - 1u;
        Refill();
        call(argument);
        count = static_cast<int>(Count());
    }
}

}  // namespace nfs::file
