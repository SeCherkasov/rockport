#include "game/net/containers/filtered_list.h"
#include "game/memory/allocation/heap.h"
#include "core/fill.h"
#include "core/original.h"
#include <bit>

namespace nfs::net {
void* Alloc_78af00(unsigned size);
namespace {
template<class T> T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
using AllocFn = void*(unsigned);
}

// 83E020: allocate and publish a free-slot chunk, then replace the side index.
// Growth calculations use wrapped x86 words followed by signed division.
// The second allocation is deliberately unchecked, and only totalCount words
// are copied into storage reserved for twice (totalCount + freeCount) words.
int FilteredList::GrowSlots(FilteredList* pool) {
    auto* const list = static_cast<volatile FilteredList*>(pool);
    const int span = std::bit_cast<int>(list->growthPercent);
    const int seen = std::bit_cast<int>(list->growthBase);

    int step;
    if (span >= 1) {
        step = std::bit_cast<int>(list->totalCount * 100u) / span;
        if (seen != 0) {
            step = std::bit_cast<int>(static_cast<unsigned>(step) + static_cast<unsigned>(seen)) / 2;
        }
    } else {
        step = seen;
    }
    if (step < 2) {
        step = 2;
    }
    step = std::bit_cast<int>(static_cast<unsigned>(step) + 2u);

    const unsigned bytes = static_cast<unsigned>(step) * 4u;
    void* const block = ::nfs::Named<AllocFn>(&::nfs::net::Alloc_78af00)(bytes);
    if (block == nullptr) {
        return 0;
    }

    ::nfs::FillBlock(block, 0u, bytes);
    At<unsigned>(block, 0) = reinterpret_cast<unsigned>(list->chunkHead);
    At<unsigned>(block, bytes - 4u) = 0xffffffffu;
    list->chunkHead = static_cast<Chunk*>(block);

    unsigned* cursor = &At<unsigned>(block, 4);
    int slots = 1;
    if (*cursor == 0u) {
        do {
            unsigned* const slot = cursor;
            *slot = reinterpret_cast<unsigned>(list->freeHead);
            cursor += 1;
            list->freeHead = reinterpret_cast<Node*>(slot);
            slots = std::bit_cast<int>(static_cast<unsigned>(slots) + 1u);
        } while (*cursor == 0u);
    }

    const int held = std::bit_cast<int>(list->freeCount + static_cast<unsigned>(slots) - 1u);
    list->freeCount = static_cast<unsigned>(held);

    const int entries = std::bit_cast<int>(list->totalCount);
    void* const fresh = ::nfs::Named<AllocFn>(&::nfs::net::Alloc_78af00)(
        (static_cast<unsigned>(entries) + static_cast<unsigned>(held)) * 8u);

    void* const stale = static_cast<void*>(list->index);
    if (stale != nullptr) {
        ::nfs::CopyBlock(fresh, stale, static_cast<unsigned>(entries) * 4u);
        ::nfs::memory::HeapFree(stale);
    }
    list->index = static_cast<Node**>(fresh);

    return std::bit_cast<int>(static_cast<unsigned>(slots) - 1u);
}

} // namespace nfs::net
