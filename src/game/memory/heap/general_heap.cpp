#include "game/memory/heap/general_heap.h"
#include "game/memory/original_data/objects.h"
#include "game/memory/formatting/release_printf.h"
#include "game/string/string.h"
#include "core/opaque.h"
#include "core/original_data/shared/objects.h"

namespace nfs::memory {
namespace {
// Original array at 0x0090DFF0: 16 pools with one trailing word per slot.
struct HeapPoolSlot {
    HeapPool pool;
    unsigned reserved;
};
static_assert(sizeof(HeapPoolSlot) == 0x64);

constinit HeapPoolSlot gHeapPoolStorage[kPoolCount] = {};
static_assert(sizeof(gHeapPoolStorage) == 0x640);
constinit HeapRedirect kRedirect[kPoolCount] = {};
constinit HeapPool* kPools[kPoolCount] = {};

void LockEnter(void* lock) { thread::SystemMutex::Lock(lock); }
void LockLeave(void* lock) { thread::SystemMutex::Unlock(lock); }
void Breakpoint() { asm volatile("int3"); }
const char* Text(unsigned address) { return reinterpret_cast<const char*>(address); }
// Range comparisons are signed; the endpoint itself wraps as a 32-bit address.
bool InRange(int address, unsigned base, unsigned size) {
    return address >= static_cast<int>(base) && address < static_cast<int>(base + size);
}
__attribute__((always_inline)) inline void Report(const char* format, ...) {
    ReleasePrintf(format, __builtin_va_arg_pack());
}
constexpr auto kOutOfMemory = NFS_DATA_LOCATION(rdata_008944C8);
const char** const kPendingAllocName = reinterpret_cast<const char**>(NFS_AT_INT(bss_0090E680));
const char** const kPendingAllocName2 = reinterpret_cast<const char**>(NFS_AT_INT(bss_0090E684));
}

void* GeneralHeap::AllocateNamed(unsigned size, const char* name, const char* name2, unsigned flags) {
    HeapRedirect* record = &kRedirect[flags & 0xf];

    // Ask the alternate whether it could do better. Note that the comparison
    // is strict and signed: an alternate whose largest free block is exactly
    // the size asked for is not taken.
    if (record->alternate != -1) {
        const unsigned alternate_flags =
            (flags & ~0xfu) | (static_cast<unsigned>(record->alternate) & 0xf);
        if (static_cast<int>(LargestFreeBlock(alternate_flags)) >
            static_cast<int>(size)) {
            record = &kRedirect[record->alternate];
            flags = alternate_flags;
        }
    }

    if (record->invert_top != 0) {
        flags ^= kHeapFromBottom;
    }

    // A delegate answers instead of the pool, and answers completely: no
    // header is written, no counter moves, and Heap_Free finds its way back
    // here by the address range the delegate declares.
    if (HeapDelegate* const delegate = record->delegate) {
        return delegate->alloc(delegate->context, size, name, name2, flags);
    }

    *kPendingAllocName2 = name2;
    *kPendingAllocName = name;
    if (*kHeapReady == 0) {
        Initialize();
    }

    // Every so many allocations, walk the pool and verify it. The period is
    // zero in the retail build, so this never fires.
    const int period = *kCheckPeriod;
    if (period != 0 && *kAllocCounter % period == 0) {
        if (HeapPool* const checked = kPools[flags & 0xf]) {
            checked->Verify(1);
        }
    }

    unsigned alignment = (flags >> 6) & 0x1ffc;
    if (alignment == 0) {
        alignment = 0x10;
    }
    const unsigned offset = ((flags >> 17) & 0x1ffc) + sizeof(HeapBlock);
    const unsigned from_top = flags & kHeapFromBottom;
    const unsigned flag80 = flags & 0x80;

    // The original passes the address of its own flags argument as the
    // out-parameter and lets the pool write over it, so what goes in is the
    // flags word. Nothing reads it before the pool writes, but it is what the
    // original puts there.
    unsigned taken = flags;

    HeapPool* const pool = kPools[flags & 0xf];
    void* const raw = pool->Allocate(size + sizeof(HeapBlock), alignment,
                                    offset, from_top, flag80, &taken);

    if (raw == nullptr) {
        // The pool may be missing entirely, in which case the total comes from
        // the delegate that stands in for it — and if there is no delegate
        // either, from nothing at all.
        unsigned total = 0;
        if (pool != nullptr) {
            total = pool->TotalFree();
        } else if (HeapDelegate* const delegate = kRedirect[flags & 0xf].delegate) {
            total = delegate->total_free(delegate->context);
        }

        // pool is null on the branch just above, and this dereferences it. The
        // original does exactly that: the report is written for the case where
        // the pool exists and ran out, and the case where it never existed
        // falls into the same line.
        Report(Text(NFS_LOCATION_ADDRESS(kOutOfMemory)), pool->name, name, size,
               LargestFreeBlock(flags), total);
        Breakpoint();

        if (HeapPool* const dumped = kPools[flags & 0xf]) {
            dumped->PrintAllocationsByAddress(0, 0x7fffffff);
        }
        Breakpoint();
        return nullptr;
    }

    // Alignment padding is applied only when the block came off the top. From
    // the bottom the pool has already placed it. The modulo turns a padding of
    // exactly one whole alignment step back into none.
    unsigned padding = 0;
    if (from_top != 0) {
        const unsigned misaligned =
            (reinterpret_cast<unsigned>(raw) + offset) & (alignment - 1);
        padding = (alignment - misaligned) % alignment;
    }

    auto* const header =
        reinterpret_cast<HeapBlock*>(static_cast<unsigned char*>(raw) + padding);

    // Append to the pool's list of live blocks. The sentinel is embedded in
    // the pool at +0x0C, and a block's next may point at it.
    auto* const sentinel = reinterpret_cast<HeapBlock*>(&pool->list_next);
    HeapBlock* const tail = pool->list_prev;
    tail->next = header;
    pool->list_prev = header;

    header->padding = static_cast<unsigned short>(padding);
    header->prev = tail;
    header->next = sentinel;
    header->pool = static_cast<unsigned char>(flags & 0xf);
    header->tag = kBlockAllocated;
    header->taken = taken;
    header->size = size;

    // A tripwire on the n-th allocation of the run. The global is -1 in the
    // image, so it never fires.
    if (*kAllocCounter == *kAllocBreak) {
        Breakpoint();
    }
    *kAllocCounter = static_cast<int>(static_cast<unsigned>(*kAllocCounter) + 1u);

    return header + 1;
}

void* GeneralHeap::Allocate(unsigned size, unsigned flags) {
    return AllocateNamed(size, nullptr, nullptr, flags);
}

void GeneralHeap::Free(void* block) {
    if (block == nullptr) {
        return;
    }
    const int address = static_cast<int>(reinterpret_cast<unsigned>(block));

    // A delegate claims an address range, but a pool's range may lie inside a
    // delegate's, and then the block belongs to the pool. So a match on the
    // range is not enough: the address has to be outside every pool as well.
    //
    // Every pool but pool 0. That is not an oversight to be corrected — the
    // main pool is where a delegate would be layered over in the first place,
    // and testing it would send every such block back to the pool.
    for (unsigned index = 0; index < kPoolCount; ++index) {
        HeapDelegate* const delegate = kRedirect[index].delegate;
        if (delegate == nullptr ||
            !InRange(address, delegate->range_base, delegate->range_size)) {
            continue;
        }

        bool inside_a_pool = false;
        for (unsigned pool_index = 1; pool_index < kPoolCount; ++pool_index) {
            HeapPool* const pool = kPools[pool_index];
            if (pool != nullptr &&
                InRange(address, pool->range_base, pool->range_size)) {
                inside_a_pool = true;
                break;
            }
        }
        if (inside_a_pool) {
            continue;
        }

        delegate->free(delegate->context, block);
        return;
    }

    HeapBlock* const header = static_cast<HeapBlock*>(block) - 1;
    HeapPool* const pool = kPools[header->pool];

    // Zeroed here, before the tag is looked at, so that it is zeroed on the
    // path that stops at the breakpoint too.
    unsigned char scratch[0x20] = {};

    const int period = *kCheckPeriod;
    if (period != 0 && *kAllocCounter % period == 0 && pool != nullptr) {
        pool->Verify(1);
    }

    // Freeing something that is not a live block of this heap: a breakpoint,
    // and then nothing. The pool is left alone, which is the only reason a
    // double free here is survivable at all.
    if (header->tag != kBlockAllocated) {
        Breakpoint();
        return;
    }

    HeapBlock* const next = header->next;
    HeapBlock* const prev = header->prev;
    unsigned char* const raw =
        reinterpret_cast<unsigned char*>(header) - header->padding;
    const unsigned taken = header->taken;

    header->tag = 0;
    prev->next = next;
    next->prev = prev;

    LockEnter(&pool->mutex);
    pool->AddFreeMemory(raw, taken, scratch);
    const unsigned used = pool->used - taken;
    pool->free = pool->total - used;
    pool->alloc_count = static_cast<int>(static_cast<unsigned>(pool->alloc_count) - 1u);
    pool->used = used;
    LockLeave(&pool->mutex);

    // The last block of the main pool takes the main pool with it, and puts
    // the heap back to where the lazy init found it. The next allocation
    // builds it again.
    if (*kHeapReady != 0 && kPools[0]->alloc_count == 0) {
        kPools[0]->Close();
        kPools[0] = nullptr;
        *kHeapReady = 0;
    }
}

unsigned GeneralHeap::TotalFree(unsigned pool_index) {
    if (HeapPool* const pool = kPools[pool_index]) {
        return pool->TotalFree();
    }
    HeapDelegate* const delegate = kRedirect[pool_index].delegate;
    if (delegate == nullptr) {
        return 0;
    }
    return delegate->total_free(delegate->context);
}

unsigned GeneralHeap::LargestFreeBlock(unsigned flags) {
    const unsigned index = flags & 0xf;
    HeapPool* const pool = kPools[index];
    if (pool == nullptr) {
        HeapDelegate* const delegate = kRedirect[index].delegate;
        if (delegate == nullptr) {
            return 0;
        }
        return delegate->largest_free(delegate->context);
    }

    // Pool 0 is never measured. It is created empty, with a base and a size of
    // zero, and grows by asking the CRT for more memory when it runs short —
    // so what its free list happens to hold says nothing about what it could
    // still hand out. The constant stands in for "as much as you like".
    if (index == 0) {
        return 0x6300000;
    }

    // What is left after the free block's own header and the alignment the
    // request would cost. Where the 0x5C comes from is not established: the
    // allocated header is 0x14, the free one 0x10, and no combination of them
    // is 92. The floor of 0x80 on the alignment is the same kind of guess.
    int largest = static_cast<int>(pool->LargestFree()) - 0x5c;
    unsigned alignment = (flags >> 6) & 0x1ffc;
    if (alignment == 0) {
        alignment = 0x10;
    }
    largest -= alignment >= 0x80 ? static_cast<int>(alignment) : 0x80;
    return largest < 0 ? 0u : static_cast<unsigned>(largest);
}

unsigned GeneralHeap::AllocationCount() { return static_cast<unsigned>(*kAllocCounter);
}

int GeneralHeap::FindPoolByName(const char* name) {
    for (int index = 0; index < static_cast<int>(kPoolCount); ++index) {
        HeapPool* const pool = kPools[index];
        if (pool != nullptr && str::CompareNoCase(pool->name, name) == 0) {
            return index;
        }
        HeapDelegate* const delegate = kRedirect[index].delegate;
        if (delegate != nullptr && str::CompareNoCase(delegate->name, name) == 0) {
            return index;
        }
    }
    return -1;
}

int GeneralHeap::FindFreePool() {
    for (unsigned index = 0; index < kPoolCount; ++index) {
        const HeapRedirect& record = kRedirect[index];
        if (record.reserved == 0 && kPools[index] == nullptr &&
            record.delegate == nullptr) {
            return static_cast<int>(index);
        }
    }
    return -1;
}

HeapPool* GeneralHeap::ActivePool(unsigned index) {
    return static_cast<HeapPool* volatile*>(kPools)[index];
}

const char* GeneralHeap::PoolName(unsigned index) {
    if (const HeapPool* pool = kPools[index]) {
        return pool->name;
    }
    const HeapDelegate* delegate = kRedirect[index].delegate;
    return delegate != nullptr ? delegate->name : nullptr;
}

void GeneralHeap::SetPoolOverride(unsigned index, HeapDelegate* delegate) {
    HeapRedirect& record = kRedirect[index];
    record.delegate = delegate;
    record.alternate = -1;
}

void GeneralHeap::ReservePool(int pool_index) { kRedirect[pool_index].reserved = 1;
}

void GeneralHeap::DumpPool(int pool_index, int unknown_a, int unknown_b) {
    HeapPool* const pool = kPools[pool_index];
    if (pool == nullptr) {
        return;
    }
    pool->PrintAllocationsByAddress(unknown_a, unknown_b);
}

void GeneralHeap::CreatePool(int index, unsigned base, unsigned size, const char* name) {
    memory::HeapRedirect* const record = &memory::kRedirect[index];
    record->invert_top = 0;
    record->alternate = -1;

    HeapPool* const pool = &gHeapPoolStorage[index].pool;
    memory::kPools[index] = pool;

    pool->Initialize(reinterpret_cast<void*>(base), size, name);
}

void GeneralHeap::ClosePool(int index) {
    memory::kPools[index]->Close();
    memory::kPools[index] = nullptr;
}

void GeneralHeap::Initialize() {
    if (*memory::kHeapReady != 0) {
        return;
    }
    memory::kRedirect[0].invert_top = 0;
    memory::kRedirect[0].alternate = -1;

    HeapPool* const pool = &gHeapPoolStorage[0].pool;
    memory::kPools[0] = pool;

    // The name at 0x00894468, read out of the image: MemoryPool::Init keeps
    // the pointer (`mov DWORD PTR [esi],eax` at 0x00464DD7), and the main
    // pool outlives everything we could hand it.
    pool->Initialize(nullptr, 0,
                               ::nfs::OpaqueAt<const char>(NFS_AT(rdata_00894468)));

    *memory::kHeapReady = 1;
}

void GeneralHeap::Shutdown() {
    if (*memory::kHeapReady == 0) {
        return;
    }
    memory::kPools[0]->Close();
    memory::kPools[0] = nullptr;
    *memory::kHeapReady = 0;
}

void GeneralHeap::VerifyPool(int pool_index) {
    memory::HeapPool* const pool = memory::kPools[pool_index];
    if (pool == nullptr) {
        return;
    }
    pool->Verify(1);
}

void GeneralHeap::TakeFreeBlock(int pool_index, HeapFreeBlock* block, unsigned size) {
    memory::kPools[pool_index]->TakeFreeBlock(block, size);
}

int GeneralHeap::GetAllocations(int pool_index, void** out, int capacity) {
    memory::HeapPool* const pool = memory::kPools[pool_index];
    if (pool == nullptr) {
        return 0;
    }
    return pool->GetAllocations(out, capacity);
}

void GeneralHeap::AddPoolMemory(int pool_index, void* block, unsigned size) {
    memory::kPools[pool_index]->AddMemory(block, size);
}

void GeneralHeap::PrintPoolAllocations(int pool_index, int first, int last) {
    memory::kPools[pool_index]->PrintAllocations(first, last);
}

unsigned char GeneralHeap::SetDebugFill(int index, unsigned char fill) {
    HeapPool* const pool = kPools[index];
    const unsigned char old = pool->debug_fill;
    pool->debug_fill = fill;
    return old;
}
void GeneralHeap::SetTopDirection(int index, unsigned char invert) {
    kRedirect[index].invert_top = invert;
}
void GeneralHeap::SetAlternatePool(int index, int alternate) {
    kRedirect[index].alternate = alternate;
}
unsigned GeneralHeap::PoolSize(int index) {
    HeapPool* const pool = kPools[index];
    return pool == nullptr ? 0 : pool->total;
}

unsigned GeneralHeap::SumByName(const char* name, int poolIndex) {
    HeapPool* const pool = kPools[poolIndex];
    return pool == nullptr ? 0 : static_cast<unsigned>(pool->SumMatching(name));
}

void* GeneralHeap::Find(int poolIndex, const void* key) {
    HeapPool* const pool = kPools[poolIndex];
    if (pool == nullptr) return nullptr;
    HeapBlock* const node = pool->Find(key);
    return node == nullptr ? nullptr : node + 1;
}

}  // namespace nfs::memory
