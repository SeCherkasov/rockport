#include "game/world/streaming/track_streamer_user_memory.h"

#include "core/hook.h"
#include "game/memory/allocation/heap.h"
#include "game/world/roads/trackstreamer.h"
#include <cstddef>

namespace nfs::world {
namespace {
// TSMemoryPool embeds its allocation list at +0x28. These are read-only
// visits, not ownership transfers; the second visit uses the pool after Free.
struct __attribute__((may_alias)) AllocationLink {
    AllocationLink* next;
};
static_assert(offsetof(TrackUserMemoryRequest, bytes) == 0);
static_assert(offsetof(TrackUserMemoryRequest, tag) == 8);

[[gnu::noipa]] void* AllocateIncoming(volatile TrackUserMemoryRequest* incoming) {
    return TrackStreamerUserMemory::Allocate(*incoming);
}
}  // namespace

void* TrackStreamerUserMemory::Allocate(volatile TrackUserMemoryRequest& incoming) {
    const unsigned largest = memory::HeapLargestFreeBlock(7u);
    // Native 723A07 reads the real first formal only after the pool callback.
    const unsigned bytes = incoming.bytes;
    const bool useFallback = __builtin_bit_cast(int, bytes) >
                             __builtin_bit_cast(int, largest);
    const unsigned flags = ((incoming.tag & 0x1ffcu) << 17) +
                           (useFallback ? 0x2000u : 0x2047u);
    return memory::HeapAlloc(bytes, flags);
}

void* TrackStreamerUserMemory::VisitAllocationRing(TrackStreamer& owner) {
    auto& actual = static_cast<volatile TrackStreamer&>(owner);
    auto* pool = actual.field_844;
    auto* head = reinterpret_cast<AllocationLink*>(
        reinterpret_cast<unsigned char*>(pool) + 0x28u);
    AllocationLink* node = static_cast<volatile AllocationLink*>(head)->next;
    while (node != head) {
        node = static_cast<volatile AllocationLink*>(node)->next;
    }
    return node;
}

void* TrackStreamerUserMemory::Release(void* block) {
    TrackStreamer* heldOwner = &owner_;
    // Native ESI retains the owner while HeapFree may replace its pool.
    __asm__ volatile("" : "+r"(heldOwner) : : "memory");
    VisitAllocationRing(*heldOwner);
    memory::HeapFree(block);
    return VisitAllocationRing(*heldOwner);
}

// Only this boundary borrows the original three words. Ordinary C++ callers
// keep the same thiscall packet; allocation itself is expressed by the owner.
__attribute__((naked)) void* NFS_THISCALL AllocateTrackUserMemory(
    void*, unsigned, const char*, unsigned) {
    __asm__ volatile(
        "pushl %%ebp\n\t"
        ".cfi_def_cfa_offset 8\n\t"
        ".cfi_offset %%ebp,-8\n\t"
        "movl %%esp,%%ebp\n\t"
        ".cfi_def_cfa_register %%ebp\n\t"
        "leal 8(%%ebp),%%eax\n\t"
        "pushl %%eax\n\t"
        "call %P[allocate]\n\t"
        "addl $4,%%esp\n\t"
        "popl %%ebp\n\t"
        ".cfi_def_cfa %%esp,4\n\t"
        ".cfi_restore %%ebp\n\t"
        "ret $12\n\t"
        : : [allocate] "i" (&AllocateIncoming) : "memory");
}

void* NFS_THISCALL ReleaseTrackUserMemory(void* owner, void* block) {
    return TrackStreamerUserMemory(*static_cast<TrackStreamer*>(owner)).Release(block);
}
}  // namespace nfs::world

NFS_BIND_CODE(0x00723a00, nfs::world::AllocateTrackUserMemory);
NFS_DIAGNOSTIC_CODE(0x00723a00, nfs::world::AllocateTrackUserMemory);
NFS_BIND_CODE(0x007283d0, nfs::world::ReleaseTrackUserMemory);
NFS_DIAGNOSTIC_CODE(0x007283d0, nfs::world::ReleaseTrackUserMemory);
