#include "game/sim/interface_registry.h"
#include "game/sim/interface_registry_storage.h"

#include "game/memory/heap/general_heap.h"
#include "game/memory/pools/fast_memory.h"

namespace nfs::sim {
namespace {
typedef void* PoolLink __attribute__((may_alias));
}

void detail::ReleaseInterfaceRecords(InterfaceRecord* owned, unsigned count) {
    if (owned != nullptr) {
        const unsigned bytes = count << 3;
        if (bytes > memory::kSmallLimit) {
            memory::GeneralHeap::Free(owned);
        } else {
            const unsigned bucket = memory::BucketOf(bytes);
            // Keep the native unsigned address arithmetic even for zero size.
            // There is no size guard before returning the block to this pool.
            auto* const head = reinterpret_cast<volatile PoolLink*>(
                reinterpret_cast<unsigned>(&memory::FastMem::Global()) + (bucket << 2));
            void* const previous = *head;
            *reinterpret_cast<volatile PoolLink*>(owned) = previous;
            *head = owned;
        }
    }
}

void InterfaceRegistry::Release() {
    InterfaceRecord* const owned = first;
    if (owned != nullptr) {
        const unsigned distance = reinterpret_cast<unsigned>(end) -
                                  reinterpret_cast<unsigned>(owned);
        const unsigned count = static_cast<unsigned>(static_cast<int>(distance) >> 3);
        detail::ReleaseInterfaceRecords(owned, count);
    }
    first = nullptr;
    last = nullptr;
    end = nullptr;
}
}  // namespace nfs::sim
