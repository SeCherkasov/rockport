#include "game/world/streaming/streaming_memory_override.h"

#include "core/hook.h"
#include "game/world/legacy/tsmemorypool.h"
#include "game/world/streaming/streaming_memory_blocks.h"
#include "game/world/streaming/streaming_memory_reservation.h"
#include <cstddef>

namespace nfs::world {
namespace {
struct __attribute__((may_alias)) DescriptorLinks {
    DescriptorLinks* next;
    DescriptorLinks* previous;
};
static_assert(sizeof(DescriptorLinks) == 8);
static_assert(offsetof(TSMemoryPool, field_28) == 0x28);
static_assert(offsetof(TSMemoryPool, field_2c) == 0x2c);

volatile DescriptorLinks& TakenDescriptors(TSMemoryPool* owner) {
    return *reinterpret_cast<volatile DescriptorLinks*>(&owner->field_28);
}
}  // namespace

unsigned StreamingMemoryOverride::Allocate(unsigned bytes, const char* name, unsigned flags) {
    // SAR17/AND1FFC selects the same low thirteen bits as this unsigned shift.
    unsigned displacement = (flags >> 17) & 0x1ffcu;
    // Native keeps this value in ESI across reservation, even if the pool aliases the packet.
    __asm__ volatile("" : "+r"(displacement) : : "memory");
    const unsigned fromFront = (flags >> 6) & 0xffffff01u;
    const unsigned bestFit = (flags >> 7) & 0xffffff01u;
    if (displacement != 0) {
        const unsigned reserved = ReserveStreamingMemory(
            owner_, bytes + 0x80u, name, bestFit, fromFront, 0);
        return reserved + (0x80u - displacement);
    }
    return ReserveStreamingMemory(owner_, bytes, name, bestFit, fromFront, 0);
}

unsigned StreamingMemoryOverride::Release(unsigned address) {
    return ReleaseStreamingMemoryBlock(owner_, reinterpret_cast<void*>(address & 0xffffff80u));
}

unsigned StreamingMemoryOverride::AvailableBytes() const {
    auto& ring = TakenDescriptors(owner_);
    auto* const sentinel = const_cast<DescriptorLinks*>(&ring);
    DescriptorLinks* node = ring.next;
    // The native callback validates the whole ring even though it returns +14.
    // Retain those reads, including nontermination for a malformed ring.
    while (node != sentinel) node = static_cast<volatile DescriptorLinks&>(*node).next;
    return static_cast<unsigned>(static_cast<volatile TSMemoryPool&>(*owner_).field_14);
}

void* StreamingMemoryOverride::End(unsigned char fromFront) const {
    auto& ring = TakenDescriptors(owner_);
    auto* const sentinel = const_cast<DescriptorLinks*>(&ring);
    DescriptorLinks* const end = fromFront != 0 ? ring.next : ring.previous;
    return end == sentinel ? nullptr : end;
}

unsigned AllocateStreamingPoolOverride(TSMemoryPool* owner, unsigned bytes,
    const char* name, unsigned, unsigned flags) {
    return StreamingMemoryOverride(owner).Allocate(bytes, name, flags);
}
unsigned ReleaseStreamingPoolOverride(TSMemoryPool* owner, unsigned address) {
    return StreamingMemoryOverride(owner).Release(address);
}
unsigned ReadStreamingPoolAvailableBytes(TSMemoryPool* owner) {
    return StreamingMemoryOverride(owner).AvailableBytes();
}
void* NFS_THISCALL FindStreamingPoolEnd(void* owner, unsigned char fromFront) {
    return StreamingMemoryOverride(static_cast<TSMemoryPool*>(owner)).End(fromFront);
}
}  // namespace nfs::world

NFS_BIND_CODE(0x0072bb30, nfs::world::FindStreamingPoolEnd);
NFS_DIAGNOSTIC_CODE(0x0072bb30, nfs::world::FindStreamingPoolEnd);
NFS_BIND_CODE(0x0072bb80, nfs::world::AllocateStreamingPoolOverride);
NFS_DIAGNOSTIC_CODE(0x0072bb80, nfs::world::AllocateStreamingPoolOverride);
NFS_BIND_CODE(0x0072bc00, nfs::world::ReleaseStreamingPoolOverride);
NFS_DIAGNOSTIC_CODE(0x0072bc00, nfs::world::ReleaseStreamingPoolOverride);
NFS_BIND_CODE(0x0072bc20, nfs::world::ReadStreamingPoolAvailableBytes);
NFS_DIAGNOSTIC_CODE(0x0072bc20, nfs::world::ReadStreamingPoolAvailableBytes);
