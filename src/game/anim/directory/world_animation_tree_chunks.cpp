#include "game/anim/directory/world_animation_chunks.h"
#include "game/anim/directory/animation_tree_definition.h"

#include "core/hook.h"
#include "core/original.h"
#include "game/anim/directory/directory.h"
#include "game/containers/linked_list.h"
#include "game/runtime/exit_registry.h"
#include "game/memory/runtime_memory.h"
#include "game/memory/pools/pooled_list_nodes.h"
#include "game/memory/pools/slotpool.h"
#include "game/anim/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include <bit>

namespace nfs::stl {
unsigned NFS_THISCALL RingPositionOf(const void*, const void*);
void* NFS_THISCALL ListLinkTail(void*, unsigned);
}
namespace nfs::anim {
namespace {
template<class T> volatile T& Cell(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
unsigned Payload(unsigned chunk) { return (chunk + 0x17u) & ~15u; }
bool AnimationStopped() { return Cell<unsigned char>(NFS_AT(data_0090D9EC)) != 0; }
bool ResourceStopped() { return Cell<unsigned>(NFS_AT(bss_009260D8)) != 0; }
unsigned PendingHead() { return NFS_AT(data_0090DAF0); }

void ReleasePendingAnimationEntities() {
    AnimationTreeDefinition::DrainRingEntry(reinterpret_cast<void*>(PendingHead()));
}

int InitializePendingAnimationEntities() {
    containers::RingLinks::InitializeSentinel(
        reinterpret_cast<containers::RingLinks*>(PendingHead()));
    return runtime::ExitRegistry::RegisterAtExit(&ReleasePendingAnimationEntities);
}
}

int WorldAnimationChunks::LoadEntities(void* image) {
    const unsigned chunk = reinterpret_cast<unsigned>(image);
    if (Cell<unsigned>(chunk) != 0x37080u) return 0;
    const unsigned size = Cell<unsigned>(chunk + 4u);
    const unsigned start = Payload(chunk);
    const int count = static_cast<int>((size - start + chunk + 8u) / 0x70u);
    unsigned offset = 0;
    for (int index = 0; index < count; ++index) {
        if (AnimationStopped() || ResourceStopped()) break;
        ::nfs::stl::ListLinkTail(reinterpret_cast<void*>(PendingHead()), start + offset);
        offset += 0x70u;
    }
    return 1;
}

int WorldAnimationChunks::UnloadTree(void* image) {
    const unsigned chunk = reinterpret_cast<unsigned>(image);
    if (Cell<unsigned>(chunk) != 0x37110u) return 0;
    if (!AnimationStopped() && !ResourceStopped()) {
        const void* const key = reinterpret_cast<const void*>(Cell<unsigned>(Payload(chunk)));
        WorldAnimInstanceDirectory::Shared().RemoveTreeDefinition(key);
    }
    return 1;
}

int WorldAnimationChunks::LoadTreeArgument(volatile unsigned& argument) {
    const unsigned chunk = argument;
    if (Cell<unsigned>(chunk) != 0x37110u) return 0;
    if (WorldAnimInstanceDirectory::Shared().poolsReady == 0) {
        Cell<unsigned char>(NFS_AT(data_0090D9EC)) = 1;
        return 1;
    }
    if (AnimationStopped() || ResourceStopped()) return 1;
    const unsigned payload = Payload(chunk);
    const unsigned head = PendingHead();
    const unsigned initialNode = Cell<unsigned>(head);
    const unsigned first = Cell<unsigned>(payload);
    if (initialNode == head) return 1;
    const unsigned count = ::nfs::stl::RingPositionOf(reinterpret_cast<void*>(head), nullptr);
    const unsigned bytes = count * 4u;
    const unsigned table = reinterpret_cast<unsigned>(::nfs::memory::runtime::Allocate(bytes));
    // The native REP uses the wrapped allocation byte count, not count.
    for (unsigned i = 0; i < (bytes >> 2); ++i) Cell<unsigned>(table + i * 4u) = 0;
    unsigned node = Cell<unsigned>(head);
    argument = table;  // Actual incoming S4 is reused after the first head read.
    unsigned out = table;
    while (node != head) {
        const unsigned value = Cell<unsigned>(node + 8u);
        Cell<unsigned>(out) = value;
        node = Cell<unsigned>(node);
        out += 4u;
    }
    node = Cell<unsigned>(head);
    while (node != head) {
        const unsigned value = Cell<unsigned>(node + 8u);
        const signed char slot = Cell<signed char>(value + 0x29u);
        if (slot >= 0) {
            const unsigned currentTable = argument;
            const unsigned referenced = Cell<unsigned>(currentTable + static_cast<unsigned>(slot) * 4u);
            Cell<unsigned>(value + 0x18u) = referenced;
        } else Cell<unsigned>(value + 0x18u) = 0;
        node = Cell<unsigned>(node);
    }
    const unsigned used = Cell<unsigned>(NFS_AT(data_0090DA00)) + 1u;
    const unsigned peak = Cell<unsigned>(NFS_AT(data_0090DA04));
    Cell<unsigned>(NFS_AT(data_0090DA00)) = used;
    if (std::bit_cast<int>(used) > std::bit_cast<int>(peak))
        Cell<unsigned>(NFS_AT(data_0090DA04)) = used;
    auto* const pool = reinterpret_cast<::nfs::memory::SlotPool*>(WorldAnimInstanceDirectory::Shared().pools[2]);
    void* const storage = pool->Allocate();
    unsigned attached = 0;
    if (storage != nullptr) {
        attached = reinterpret_cast<unsigned>(AnimationTreeDefinition::ConstructEntry(
            static_cast<AnimationTreeDefinition*>(storage), reinterpret_cast<void*>(first), reinterpret_cast<void*>(head),
            reinterpret_cast<const unsigned*>(payload + 0x10u)));
    }
    if (!ResourceStopped() && !AnimationStopped()) {
        if (WorldAnimInstanceDirectory::Shared().poolsReady == 0) WorldAnimInstanceDirectory::Shared().InitializePools();
        const unsigned link = attached == 0 ? 0 : attached + 4u;
        auto& head = WorldAnimInstanceDirectory::Shared().treeDefinitions;
        const unsigned tail = reinterpret_cast<unsigned>(head.previous);
        Cell<unsigned>(tail) = link;
        head.previous = reinterpret_cast<DirectoryLink*>(link);
        Cell<unsigned>(link + 4u) = tail;
        Cell<unsigned>(link) = reinterpret_cast<unsigned>(&head);
    }
    node = Cell<unsigned>(head);
    while (node != head) {
        const bool stopped = ResourceStopped();
        const unsigned value = Cell<unsigned>(node + 8u);
        if (!stopped && !AnimationStopped()) {
            if (WorldAnimInstanceDirectory::Shared().poolsReady == 0) WorldAnimInstanceDirectory::Shared().InitializePools();
            ::nfs::stl::ListLinkTail(&WorldAnimInstanceDirectory::Shared().loadedPayloads, value);
        }
        node = Cell<unsigned>(node);
    }
    while (Cell<unsigned>(head) != head) {
        const unsigned last = Cell<unsigned>(head + 4u);
        const unsigned next = Cell<unsigned>(last);
        const unsigned previous = Cell<unsigned>(last + 4u);
        Cell<unsigned>(previous) = next;
        Cell<unsigned>(next + 4u) = previous;
        ::nfs::memory::PooledListNodes::Release(reinterpret_cast<void*>(last));
    }
    ::nfs::memory::runtime::Release(reinterpret_cast<void*>(argument));
    return 1;
}

int WorldAnimationChunks::LoadTree(void* chunk) {
    volatile unsigned argument = reinterpret_cast<unsigned>(chunk);
    return LoadTreeArgument(argument);
}

int WorldAnimationChunks::LoadTreeEntry(void*) {
    asm volatile(
        "pushl %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 3,-8\n\t"
        "pushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-12\n\t"
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-16\n\t"
        "pushl %%edi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 7,-20\n\t"
        "leal 20(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\t"
        "popl %%edi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 7\n\t"
        "popl %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\t"
        "popl %%ebp\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 5\n\t"
        "popl %%ebx\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 3\n\tret\n\t"
        : : "i"(&WorldAnimationChunks::LoadTreeArgument));
}
}
NFS_BIND_CODE(0x0044cb70, nfs::anim::WorldAnimationChunks::LoadEntities);
NFS_DIAGNOSTIC_CODE(0x0044cb70, nfs::anim::WorldAnimationChunks::LoadEntities);
NFS_BIND_CODE(0x0044cb30, nfs::anim::WorldAnimationChunks::UnloadTree);
NFS_DIAGNOSTIC_CODE(0x0044cb30, nfs::anim::WorldAnimationChunks::UnloadTree);
NFS_BIND_CODE(0x0044f730, nfs::anim::WorldAnimationChunks::LoadTreeEntry);
NFS_DIAGNOSTIC_CODE(0x0044f730, nfs::anim::WorldAnimationChunks::LoadTreeEntry);
NFS_BIND_CODE(0x00884a40, nfs::anim::InitializePendingAnimationEntities);
NFS_DIAGNOSTIC_CODE(0x00884a40, nfs::anim::InitializePendingAnimationEntities);
