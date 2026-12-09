#include "game/memory/byte_memory.h"
#include "game/memory/original_data/objects.h"
#include "game/memory/formatting/release_printf.h"
#include "game/memory/pools/fast_memory.h"
#include "game/memory/heap/general_heap.h"
#include "core/fill.h"
#include "core/original_data/shared/objects.h"

namespace nfs::file {
void Configure_64a560(unsigned*, const char**, unsigned*, unsigned*);
}
namespace nfs::memory {

FastMem& FastMem::Global() {
    return *reinterpret_cast<FastMem*>(NFS_AT_INT(fastMemoryPool));
}

void FastMem::Initialize() {
    if (ready != 0) return;
    file::Configure_64a560(&slab_size, &name, &grow_step, &unknown_324);
    // The three matching words are cleared together, in their original order.
    for (unsigned index = 0; index < kBucketCount; ++index) {
        static_cast<void* volatile*>(heads)[index] = nullptr;
        static_cast<void* volatile*>(unknown_11c)[index] = nullptr;
        static_cast<void* volatile*>(unknown_21c)[index] = nullptr;
    }
    slab = static_cast<Slab*>(GeneralHeap::Allocate(slab_size, 0));
    // Keep the accepted retryable failure path; never publish an empty pool.
    if (slab == nullptr) {
        slab_used = 0;
        return;
    }
    if (grow_step != 0) {
        slab->next = nullptr;
        slab->size = slab_size;
        slab_used = 0x10;
    }
    ready = 1;
}

unsigned FastMem::ShutdownWithReply(FastMem* self, unsigned incomingEax) {
    volatile FastMem& pool = *self;
    if (pool.ready == 0) {
        // The native unready path replaces only AL.
        return incomingEax & 0xffffff00u;
    }
    Slab* current = pool.slab;
    while (current != nullptr) {
        Slab* const next = pool.grow_step != 0
            ? static_cast<volatile Slab*>(current)->next : nullptr;
        GeneralHeap::Free(current);
        current = next;
    }

    // The native shutdown leaves ready alone.
    pool.unknown_31c = 0;
    pool.name = nullptr;
    pool.slab = nullptr;
    pool.slab_size = 0;
    pool.slab_used = 0;
    pool.grow_step = 0;
    for (unsigned index = 0; index < kBucketCount; ++index) {
        pool.heads[index] = nullptr;
        pool.unknown_11c[index] = nullptr;
        pool.unknown_21c[index] = nullptr;
    }
    return reinterpret_cast<unsigned>(&self->unknown_31c);
}

bool FastMem::Grow() {
    const unsigned size = grow_step;
    if (size == 0 || grow_denied != 0) return false;
    auto* const block = static_cast<Slab*>(GeneralHeap::Allocate(size, 0));
    if (block == nullptr) return false;
    block->next = slab;
    block->size = grow_step;
    slab = block;
    slab_size = grow_step;
    slab_used = 0x10;
    return true;
}

bool FastMem::Carve(unsigned size) {
    if (size == 0 || size > kSmallLimit || slab == nullptr ||
        slab_used > slab_size) return false;
    if (size > slab_size - slab_used) {
        if (slab_size - slab_used > 0x10 && (slab_used & 0x1f) != 0)
            Carve(0x10);
        while (slab_size - slab_used > 0x20) Carve(0x20);
        if (!Grow()) return false;
        if (slab_used > slab_size || size > slab_size - slab_used) return false;
    }
    const unsigned offset = slab_used;
    auto* const block = reinterpret_cast<unsigned char*>(slab) + offset;
    slab_used = offset + size;
    const unsigned bucket = BucketOf(size);
    *reinterpret_cast<void**>(block) = heads[bucket];
    heads[bucket] = block;
    return true;
}

bool FastMem::Refill(unsigned bucket) {
    if (bucket >= kBucketCount) return false;
    if (ready == 0) {
        Initialize();
        if (ready == 0) return false;
    }
    const unsigned size = (bucket + 1u) * kBucketStep;
    const unsigned mask = size - 1u;
    if ((size & mask) == 0) {
        if (bucket > 0 && (slab_used & 0x1f) != 0 && !Carve(0x10))
            return false;
        if (bucket > 1) {
            unsigned remaining = 3;
            while ((slab_used & 0x3f) != 0 && remaining != 0) {
                --remaining;
                if (!Carve(0x20)) return false;
            }
        }
        if (bucket > 3) {
            const unsigned within = mask & 0x7f;
            while ((slab_used & within) != 0) {
                if (!Carve(0x40)) return false;
            }
        }
    }
    return Carve(size);
}

void* FastMem::Allocate(unsigned size, const char*) {
    if (size == 0) return nullptr;
    void* block;
    if (size > kSmallLimit) {
        block = GeneralHeap::Allocate(size, 0);
        if (block == nullptr) return nullptr;
    } else {
        const unsigned bucket = BucketOf(size);
        if (heads[bucket] == nullptr && !Refill(bucket)) {
            ReleasePrintf(reinterpret_cast<const char*>(NFS_AT(rdata_008A3534)));
            asm volatile("int3");
            return nullptr;
        }
        block = heads[bucket];
        heads[bucket] = *static_cast<void**>(block);
    }
    FillBlock(block, 0, size);
    return block;
}

void FastMem::Free(void* block, unsigned size, const char*) {
    if (size > kSmallLimit) {
        GeneralHeap::Free(block);
        return;
    }
    if (size == 0 || block == nullptr) return;
    const unsigned bucket = BucketOf(size);
    *static_cast<void**>(block) = heads[bucket];
    heads[bucket] = block;
}

void* FastMem::Reallocate(void* block, unsigned size, unsigned wanted, const char* tag) {
    if (block == nullptr && size != 0) return nullptr;
    if (wanted == 0) {
        Free(block, size, tag);
        return nullptr;
    }
    void* const fresh = Allocate(wanted, tag);
    if (fresh == nullptr) return nullptr;
    const unsigned copied = size < wanted ? size : wanted;
    if (copied != 0) ::nfs::memory::Copy(fresh, block, copied);
    Free(block, size, tag);
    return fresh;
}
}  // namespace nfs::memory
