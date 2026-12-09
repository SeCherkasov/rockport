#include "game/world/roads/quick_spline_registry.h"

#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/containers/linked_list.h"
#include "game/memory/pools/pooled_list_nodes.h"
#include "game/runtime/exit_registry.h"
#include "core/original_data/shared/objects.h"


namespace nfs::world {
namespace {

struct __attribute__((may_alias)) Chunk {
    volatile unsigned tag;
    volatile unsigned bytes;
};
struct __attribute__((may_alias)) SplineRegistration {
    containers::RingLinks links;
    math::QuickSpline* volatile spline;
};
static_assert(sizeof(Chunk) == 8);
static_assert(offsetof(SplineRegistration, spline) == 8);

containers::RingLinks* RegisteredSplines() {
    return OpaqueAt<containers::RingLinks>(NFS_AT(bss_00925B08));
}

void* NFS_THISCALL RegisterSplineInRing(containers::RingLinks* ring, math::QuickSpline* spline) {
    return ring->AppendValue(reinterpret_cast<unsigned>(spline));
}

containers::RingLinks* NFS_THISCALL ReleaseSplineRing(containers::RingLinks* ring) {
    return ring->ClearPooled();
}

void ReleaseRegisteredSplines() { ReleaseSplineRing(RegisteredSplines()); }

int InitializeSplineRegistry() {
    containers::RingLinks::InitializeSentinel(RegisteredSplines());
    return runtime::ExitRegistry::RegisterAtExit(&ReleaseRegisteredSplines);
}

void RemoveSplineFromChunk(const unsigned char* cursor) {
    auto* const sentinel = RegisteredSplines();
    auto* node = static_cast<containers::RingLinks*>(
        static_cast<volatile containers::RingLinks*>(sentinel)->next);
    const auto* const aligned = reinterpret_cast<const volatile unsigned*>(
        (reinterpret_cast<unsigned>(cursor) + 0x1fu) & ~0xfu);
    const unsigned key = *aligned;
    while (node != sentinel) {
        auto* const entry = reinterpret_cast<SplineRegistration*>(node);
        auto* const links = static_cast<volatile containers::RingLinks*>(node);
        const auto* const registeredKey = reinterpret_cast<const volatile unsigned*>(entry->spline);
        if (key == *registeredKey) {
            void* const next = links->next;
            void* const previous = links->previous;
            static_cast<volatile containers::RingLinks*>(previous)->next = next;
            static_cast<volatile containers::RingLinks*>(next)->previous = previous;
            memory::PooledListNodes::Release(node);
            return;
        }
        node = static_cast<containers::RingLinks*>(links->next);
    }
}

int UnloadSplineChunk(void* block) {
    auto* const top = static_cast<Chunk*>(block);
    if (top->tag != 0x8003b000u) return 0;
    auto* const base = static_cast<unsigned char*>(block);
    auto* cursor = base + sizeof(Chunk);
    while (cursor < base + sizeof(Chunk) + top->bytes) {
        RemoveSplineFromChunk(cursor);
        cursor += sizeof(Chunk) + reinterpret_cast<Chunk*>(cursor)->bytes;
    }
    return 1;
}

}  // namespace

void QuickSplineRegistry::Register(math::QuickSpline* spline) {
    RegisterSplineInRing(RegisteredSplines(), spline);
}

}  // namespace nfs::world

NFS_BIND_CODE(0x0065c860, nfs::world::RegisterSplineInRing);
NFS_DIAGNOSTIC_CODE(0x0065c860, nfs::world::RegisterSplineInRing);
NFS_BIND_CODE(0x0065e4e0, nfs::world::ReleaseSplineRing);
NFS_DIAGNOSTIC_CODE(0x0065e4e0, nfs::world::ReleaseSplineRing);
NFS_BIND_CODE(0x0065e550, nfs::world::UnloadSplineChunk);
NFS_DIAGNOSTIC_CODE(0x0065e550, nfs::world::UnloadSplineChunk);
NFS_BIND_CODE(0x00886bc0, nfs::world::InitializeSplineRegistry);
NFS_DIAGNOSTIC_CODE(0x00886bc0, nfs::world::InitializeSplineRegistry);
