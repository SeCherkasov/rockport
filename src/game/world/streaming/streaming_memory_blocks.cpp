#include "game/world/streaming/streaming_memory_blocks.h"

#include "core/hook.h"
#include "game/world/legacy/tsmemorypool.h"
#include "game/world/original_data/objects.h"
#include <cstddef>

namespace nfs::world {
namespace {
struct __attribute__((may_alias)) MemoryBlock {
    MemoryBlock* next;
    MemoryBlock* previous;
    unsigned address;
    unsigned bytes;
    unsigned char reserved;
    char name[0x20];
    unsigned char unk_31[3];
};
struct __attribute__((may_alias)) BlockRing {
    MemoryBlock* first;
    MemoryBlock* last;
};
struct __attribute__((may_alias)) PoolAccounting {
    unsigned char unk_00[0x0c];
    unsigned char traceEnabled;
    unsigned char allocationsChanged;
    unsigned char unk_0e[2];
    unsigned allocationCount;
    unsigned freeBytes;
    unsigned largestFreeBytes;
    unsigned char largestChanged;
    unsigned char unk_1d[3];
    BlockRing spare;
    BlockRing blocks;
};
static_assert(sizeof(MemoryBlock) == 0x34);
static_assert(offsetof(MemoryBlock, reserved) == 0x10);
static_assert(offsetof(PoolAccounting, freeBytes) == 0x14);
static_assert(offsetof(PoolAccounting, spare) == 0x20);
static_assert(offsetof(PoolAccounting, blocks) == 0x28);
volatile PoolAccounting& Accounting(TSMemoryPool& owner) {
    return *reinterpret_cast<volatile PoolAccounting*>(&owner);
}
volatile MemoryBlock& Block(MemoryBlock* item) { return *item; }
MemoryBlock* Sentinel(TSMemoryPool& owner, unsigned offset) {
    return reinterpret_cast<MemoryBlock*>(reinterpret_cast<unsigned char*>(&owner) + offset);
}
int Signed(unsigned bits) { return __builtin_bit_cast(int, bits); }

class BlockOwnership {
public:
    explicit BlockOwnership(TSMemoryPool& owner) : owner_(owner) {}
    MemoryBlock* Find(volatile unsigned& actualAddress, MemoryBlock* first) {
        MemoryBlock* const end = Sentinel(owner_, 0x28);
        for (MemoryBlock* item = first; item != end; item = Block(item).next) {
            const unsigned address = Block(item).address;
            if (address == actualAddress) return item;
        }
        return end;
    }
    void MergePrevious(MemoryBlock* item, MemoryBlock* previous, unsigned originalBytes) {
        if (previous == Sentinel(owner_, 0x28) || Block(previous).reserved != 0) return;
        const unsigned preceding = Block(previous).bytes;
        const unsigned address = Block(item).address;
        Block(item).address = address - preceding;
        // Native rereads this size after publishing the lowered address.
        const unsigned freshPreceding = Block(previous).bytes;
        Block(item).bytes = freshPreceding + originalBytes;
        Recycle(previous);
    }
    void MergeNext(MemoryBlock* item) {
        MemoryBlock* const next = Block(item).next;
        if (next == Sentinel(owner_, 0x28) || Block(next).reserved != 0) return;
        const unsigned current = Block(item).bytes;
        const unsigned following = Block(next).bytes;
        Block(item).bytes = current + following;
        Recycle(next);
    }
private:
    void Recycle(MemoryBlock* item) {
        MemoryBlock* const after = Block(item).next;
        MemoryBlock* const before = Block(item).previous;
        Block(before).next = after;
        Block(after).previous = before;
        MemoryBlock* const tail = Accounting(owner_).spare.last;
        MemoryBlock* const head = Sentinel(owner_, 0x20);
        Block(tail).next = item;
        Accounting(owner_).spare.last = item;
        Block(item).previous = tail;
        Block(item).next = head;
    }
    TSMemoryPool& owner_;
};

unsigned ScanLargest(TSMemoryPool& owner) {
    unsigned largest = 0;
    MemoryBlock* const end = Sentinel(owner, 0x28);
    for (MemoryBlock* item = Accounting(owner).blocks.first; item != end;
         item = Block(item).next) {
        if (Block(item).reserved != 0) continue;
        const unsigned bytes = Block(item).bytes;
        if (Signed(bytes) > Signed(largest)) largest = bytes;
    }
    return largest;
}
[[gnu::noipa]] unsigned ReleaseIncoming(TSMemoryPool* owner, volatile unsigned* actualAddress) {
    return StreamingMemoryBlocks(*owner).Release(*actualAddress);
}
}  // namespace

unsigned StreamingMemoryBlocks::Release(volatile unsigned& actualAddress) {
    TSMemoryPool* heldOwner = &owner_;
    __asm__ volatile("" : "+r"(heldOwner) : : "memory");
    auto& fields = Accounting(*heldOwner);
    MemoryBlock* const first = fields.blocks.first;
    fields.allocationsChanged = 1;
    BlockOwnership ownership(*heldOwner);
    MemoryBlock* item = ownership.Find(actualAddress, first);
    MemoryBlock* const end = Sentinel(*heldOwner, 0x28);
    if (item == end) return reinterpret_cast<unsigned>(end);
    __asm__ volatile("" : "+r"(item) : : "memory");
    MemoryBlock* const previous = Block(item).previous;
    const unsigned originalBytes = Block(item).bytes;
    Block(item).reserved = 0;
    Block(item).name[0] = '\0';
    ownership.MergePrevious(item, previous, originalBytes);
    ownership.MergeNext(item);
    const unsigned freeBefore = fields.freeBytes;
    const unsigned previousLargest = fields.largestFreeBytes;
    fields.freeBytes = freeBefore + originalBytes;
    const unsigned mergedBytes = Block(item).bytes;
    if (Signed(mergedBytes) > Signed(previousLargest)) fields.largestFreeBytes = mergedBytes;

    // Callback72BC00 forwards full EAX. Native replaces AL after loading size.
    const unsigned char tracing = fields.traceEnabled;
    unsigned reply = (mergedBytes & 0xffffff00u) | tracing;
    if (tracing != 0) {
        const unsigned enabled = *reinterpret_cast<const volatile unsigned*>(NFS_AT(bss_0090E674));
        reply = enabled;
        if (enabled != 0) reply = actualAddress;
        // Accepted4624A0 is C3: its notice packet has no observable consumer.
    }
    return reply;
}

unsigned StreamingMemoryBlocks::FreeBytes() const {
    TSMemoryPool* heldOwner = &owner_;
    __asm__ volatile("" : "+r"(heldOwner) : : "memory");
    MemoryBlock* const end = Sentinel(*heldOwner, 0x28);
    for (MemoryBlock* item = Accounting(*heldOwner).blocks.first; item != end;
         item = Block(item).next) {}
    return Accounting(*heldOwner).freeBytes;
}
int StreamingMemoryBlocks::LargestFreeSpan() {
    TSMemoryPool* heldOwner = &owner_;
    __asm__ volatile("" : "+r"(heldOwner) : : "memory");
    auto& fields = Accounting(*heldOwner);
    if (fields.largestChanged != 0) {
        const unsigned largest = ScanLargest(*heldOwner);
        fields.largestChanged = 0;
        fields.largestFreeBytes = largest;
    }
    // Native's second traversal/tag/size reads remain, its maximum is discarded.
    (void)ScanLargest(*heldOwner);
    return Signed(fields.largestFreeBytes);
}

unsigned NFS_THISCALL CountStreamingMemoryFreeBytes(TSMemoryPool* owner) {
    return StreamingMemoryBlocks(*owner).FreeBytes();
}
int NFS_THISCALL LargestStreamingMemorySpan(TSMemoryPool* owner) {
    return StreamingMemoryBlocks(*owner).LargestFreeSpan();
}
int ReadLargestStreamingMemorySpan(TSMemoryPool* owner) {
    return StreamingMemoryBlocks(*owner).LargestFreeSpan();
}
// The scan and optional tracing reply reread the real incoming word, which
// can alias ring/counter writes made by Release. Borrow S+4 explicitly.
__attribute__((naked)) unsigned NFS_THISCALL ReleaseStreamingMemoryBlock(TSMemoryPool*, void*) {
    __asm__ volatile(
        "pushl %%ebp\n\t"
        ".cfi_def_cfa_offset 8\n\t"
        ".cfi_offset %%ebp,-8\n\t"
        "movl %%esp,%%ebp\n\t"
        ".cfi_def_cfa_register %%ebp\n\t"
        "leal 8(%%ebp),%%eax\n\t"
        "pushl %%eax\n\t"
        "pushl %%ecx\n\t"
        "call %P[release]\n\t"
        "addl $8,%%esp\n\t"
        "popl %%ebp\n\t"
        ".cfi_def_cfa %%esp,4\n\t"
        ".cfi_restore %%ebp\n\t"
        "ret $4\n\t"
        : : [release] "i" (&ReleaseIncoming) : "memory");
}
}  // namespace nfs::world

NFS_BIND_CODE(0x00727990, nfs::world::ReleaseStreamingMemoryBlock);
NFS_DIAGNOSTIC_CODE(0x00727990, nfs::world::ReleaseStreamingMemoryBlock);
NFS_BIND_CODE(0x00727a90, nfs::world::CountStreamingMemoryFreeBytes);
NFS_DIAGNOSTIC_CODE(0x00727a90, nfs::world::CountStreamingMemoryFreeBytes);
NFS_BIND_CODE(0x00727ab0, nfs::world::LargestStreamingMemorySpan);
NFS_DIAGNOSTIC_CODE(0x00727ab0, nfs::world::LargestStreamingMemorySpan);
NFS_BIND_CODE(0x0072bc40, nfs::world::ReadLargestStreamingMemorySpan);
NFS_DIAGNOSTIC_CODE(0x0072bc40, nfs::world::ReadLargestStreamingMemorySpan);
