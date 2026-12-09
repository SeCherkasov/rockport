#include "game/containers/pair_sequence.h"
#include "game/stl/original_data/low_rdata.h"
#include "game/containers/pair_range.h"
#include "game/memory/legacy/memory.h"
#include "game/stl/legacy/xlen.h"
#include "platform/runtime_cleanup.h"

namespace nfs::containers {
namespace {
constexpr unsigned kMaximumPairs = 0x1fffffffu;
struct __attribute__((may_alias)) PairValue {
    volatile unsigned first;
    volatile unsigned second;
};

unsigned PairDistance(unsigned first, unsigned last) {
    return static_cast<unsigned>(static_cast<int>(last - first) >> 3);
}
unsigned SizeFromFirst(const PairSequenceState* storage, unsigned first) {
    return first != 0u ? PairDistance(first, storage->last) : 0u;
}

struct Insertion {
    PairSequenceState* storage;
    volatile PairInsertArguments* incoming;
    PairValue value;
    unsigned count;
    unsigned allocation;
    unsigned firstAfterAllocation;
    volatile bool allocationArmed;
};

void BuildReplacement(void* payload) {
    auto& operation = *static_cast<Insertion*>(payload);
    const unsigned where = operation.incoming->where;
    const unsigned hole = reinterpret_cast<unsigned>(PairRange::CopyForward(
        reinterpret_cast<void*>(operation.firstAfterAllocation),
        reinterpret_cast<void*>(where), reinterpret_cast<void*>(operation.allocation)));
    PairRange::FillCount(reinterpret_cast<void*>(hole), operation.count,
                         &operation.value);
    const unsigned tailFirst = operation.incoming->where;
    const unsigned tailLast = operation.storage->last;
    PairRange::CopyForward(reinterpret_cast<void*>(tailFirst),
                           reinterpret_cast<void*>(tailLast),
                           reinterpret_cast<void*>(hole + operation.count * 8u));
    // Native leaves its catch scope before calculating/releasing the old block.
    operation.allocationArmed = false;
}

void ReleaseIncompleteAllocation(void* payload) {
    auto& operation = *static_cast<Insertion*>(payload);
    if (operation.allocationArmed) {
        operation.allocationArmed = false;
        // The catch funclet reads the overwritten caller words, not the held
        // allocation and desired capacity that started the operation.
        const unsigned capacity = operation.incoming->value;
        const unsigned buffer = operation.incoming->count;
        memory::FastMem::RecyclePairArray(reinterpret_cast<void*>(buffer), capacity);
    }
}

unsigned ReplaceStorage(Insertion& operation, unsigned first, unsigned capacity) {
    auto* const storage = operation.storage;
    auto* const incoming = operation.incoming;
    const unsigned half = capacity >> 1;
    unsigned wanted = kMaximumPairs - half < capacity ? 0u : capacity + half;
    incoming->value = wanted;
    if (wanted < SizeFromFirst(storage, first) + operation.count) {
        wanted = SizeFromFirst(storage, first) + operation.count;
        incoming->value = wanted;
    }
    const unsigned bytes = wanted * 8u;
    operation.allocation = reinterpret_cast<unsigned>(memory::FastMemAlloc(
        memory::kFastMem, bytes,
        reinterpret_cast<const char*>(NFS_AT(stlPoolTag))));
    operation.firstAfterAllocation = storage->first;
    incoming->count = operation.allocation;
    operation.allocationArmed = true;
    platform::RunWithRuntimeCleanup(BuildReplacement, ReleaseIncompleteAllocation,
                                    &operation);

    const unsigned oldFirst = storage->first;
    const unsigned filled = operation.count + SizeFromFirst(storage, oldFirst);
    if (oldFirst != 0u) {
        const unsigned oldCapacity = PairDistance(oldFirst, storage->end);
        memory::FastMem::RecyclePairArray(reinterpret_cast<void*>(oldFirst), oldCapacity);
    }
    const unsigned buffer = incoming->count;
    storage->end = buffer + bytes;
    storage->last = buffer + filled * 8u;
    storage->first = buffer;
    return buffer;
}

unsigned InsertWithinStorage(Insertion& operation) {
    auto* const storage = operation.storage;
    auto* const incoming = operation.incoming;
    const unsigned last = storage->last;
    unsigned where = incoming->where;
    asm volatile("" : "+r"(where) : : "memory");
    const unsigned bytes = operation.count * 8u;
    const unsigned tail = PairDistance(where, last);
    incoming->where = bytes;
    incoming->value = last;
    if (tail < operation.count) {
        PairRange::CopyForward(reinterpret_cast<void*>(where),
                               reinterpret_cast<void*>(last),
                               reinterpret_cast<void*>(where + bytes));
        const unsigned standing = storage->last;
        const unsigned remaining = operation.count - PairDistance(where, standing);
        // Native's second catch is rethrow-only: there is no owned allocation
        // to release when constructing the part beyond the old end.
        PairRange::FillCount(reinterpret_cast<void*>(standing), remaining,
                             &operation.value);
        const unsigned oldLast = storage->last;
        const unsigned insertedBytes = incoming->where;
        storage->last = oldLast + insertedBytes;
        return reinterpret_cast<unsigned>(PairRange::Fill(
            reinterpret_cast<void*>(where), reinterpret_cast<void*>(oldLast),
            &operation.value));
    }
    const unsigned opened = last - bytes;
    storage->last = reinterpret_cast<unsigned>(PairRange::CopyForward(
        reinterpret_cast<void*>(opened), reinterpret_cast<void*>(last),
        reinterpret_cast<void*>(last)));
    const unsigned oldLast = incoming->value;
    PairRange::MoveBackward(reinterpret_cast<void*>(where),
                            reinterpret_cast<void*>(opened),
                            reinterpret_cast<void*>(oldLast));
    const unsigned insertedBytes = incoming->where;
    return reinterpret_cast<unsigned>(PairRange::Fill(
        reinterpret_cast<void*>(where), reinterpret_cast<void*>(where + insertedBytes),
        &operation.value));
}
}  // namespace

unsigned PairSequence::Insert(PairSequenceState* storage, void* where,
                              unsigned count, const void* value) {
    PairInsertArguments incoming{reinterpret_cast<unsigned>(where), count,
                                 reinterpret_cast<unsigned>(value)};
    return InsertIncoming(storage, &incoming);
}

__attribute__((noipa))
unsigned PairSequence::InsertIncoming(PairSequenceState* storage,
                                      volatile PairInsertArguments* incoming) {
    const auto* value = reinterpret_cast<const PairValue*>(incoming->value);
    const unsigned second = value->second;
    const unsigned firstValue = value->first;
    const unsigned first = storage->first;
    const unsigned capacity = first != 0u ? PairDistance(first, storage->end) : 0u;
    const unsigned count = incoming->count;
    if (count == 0u) return capacity;
    if (kMaximumPairs - SizeFromFirst(storage, first) < count) {
        stl::ThrowVectorTooLong();
    }
    Insertion operation{storage, incoming, {firstValue, second}, count, 0u, 0u, false};
    if (capacity < SizeFromFirst(storage, first) + count) {
        return ReplaceStorage(operation, first, capacity);
    }
    return InsertWithinStorage(operation);
}
}  // namespace nfs::containers
