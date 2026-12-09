#include "game/world/collision/wcollider.h"
#include "game/world/collision/collider_registry.h"
#include "game/memory/pools/fast_memory.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include <cstdint>

// Existing list operations retain their accepted contracts and algorithms.
namespace nfs::sweep13 { void NFS_THISCALL WCollisionTriList_clear_all(void*); }
namespace nfs::sweep04 { void NFS_THISCALL ReleaseTable_77c6e0(void*); }

namespace nfs::world {
namespace {
static_assert(sizeof(unsigned) == 4);
static_assert(sizeof(std::uintptr_t) == 4);

// Native SUB/SAR2/SHL2 keeps the wrapped byte difference with its low bits clear.
// The capacity is read only for a non-null allocation, and before freeing it.
void ReturnWordStorage(volatile unsigned& first, volatile unsigned& capacity) {
    const unsigned begin = first;
    if (begin == 0u) return;
    const unsigned bytes = (capacity - begin) & ~3u;
    auto* const pool = reinterpret_cast<memory::FastMem*>(NFS_AT(fastMemoryPool));
    pool->Free(reinterpret_cast<void*>(begin), bytes, nullptr);
}
void ClearCollisionStorage(volatile WCollider& collider) {
    ReturnWordStorage(collider.field_40, collider.field_48);
    collider.field_40 = 0;
    collider.field_44 = 0;
    collider.field_48 = 0;
}
void ClearAuxiliaryStorage(volatile WCollider& collider) {
    ReturnWordStorage(collider.field_74, collider.field_7c);
    collider.field_74 = 0;
    collider.field_78 = 0;
    collider.field_7c = 0;
}
}  // namespace

// 782A30: keep the collider retained across all frees and list callbacks.
void WCollider::Clear() {
    auto* const state = static_cast<volatile WCollider*>(this);
    if (state->field_80 == 0) return;
    ClearCollisionStorage(*state);
    nfs::sweep13::WCollisionTriList_clear_all(reinterpret_cast<unsigned char*>(this) + 0x5c);
    nfs::sweep04::ReleaseTable_77c6e0(reinterpret_cast<unsigned char*>(this) + 0x4c);
    ClearAuxiliaryStorage(*state);
    state->field_80 = 0;
}

// 782B00: retain the array extent, but reload each slot after its clear callback.
void WCollider::ClearAll() {
    const auto& descriptor = static_cast<const volatile array::Array&>(WorldColliderRegistry().descriptor);
    const unsigned count = static_cast<unsigned>(descriptor.count);
    const auto first = descriptor.data;
    unsigned cursor = static_cast<unsigned>(reinterpret_cast<std::uintptr_t>(first));
    const unsigned end = cursor + (count << 2);
    for (; cursor != end; cursor += 4) {
        auto* const slot = reinterpret_cast<volatile unsigned*>(cursor);
        auto* const incoming = reinterpret_cast<WCollider*>(*slot);
        incoming->Clear();
        auto* const refreshed = reinterpret_cast<WCollider*>(*slot);
        static_cast<volatile WCollider*>(refreshed)->field_80 = 0;
    }
}

struct ColliderResetEntries {
    static void NFS_THISCALL Clear(void* self) {
        static_cast<WCollider*>(self)->Clear();
    }
};
}  // namespace nfs::world

NFS_BIND_CODE(0x00782a30, nfs::world::ColliderResetEntries::Clear);
NFS_DIAGNOSTIC_CODE(0x00782a30, nfs::world::ColliderResetEntries::Clear);
NFS_BIND_CODE(0x00782b00, nfs::world::WCollider::ClearAll);
NFS_DIAGNOSTIC_CODE(0x00782b00, nfs::world::WCollider::ClearAll);
