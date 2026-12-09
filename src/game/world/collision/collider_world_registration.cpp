#include "game/world/collision/collider_registry.h"
#include "game/world/collision/wcollider.h"
#include "core/hook.h"

namespace nfs::world {
namespace detail {
alignas(16) constinit ColliderRegistry colliderRegistry{};
}  // namespace detail

namespace {
using GrowthSize = unsigned NFS_THISCALL(void*, unsigned);
using Reserve = void NFS_THISCALL(void*, unsigned);
using SlotWord = unsigned __attribute__((may_alias));
}

struct WCollider::WorldRegistration {
    __attribute__((force_align_arg_pointer))
    static unsigned PrepareAppendIndex(array::Array* descriptor) {
        auto* const fields = static_cast<volatile array::Array*>(descriptor);
        const unsigned count = static_cast<unsigned>(fields->count);
        const unsigned capacity = fields->capacity;
        if (count < capacity) return count;
        void** const table = fields->vtable;
        const auto grow = reinterpret_cast<GrowthSize*>(table[3]);
        const unsigned requested = grow(descriptor, count + 1u);
        // Existing reserve contract; its allocation algorithm is not owned here.
        CodeAt<Reserve>(0x00771480u)(descriptor, requested);
        return static_cast<unsigned>(fields->count);
    }

    static void Publish(array::Array* descriptor, WCollider* collider,
                        unsigned index) {
        auto* const fields = static_cast<volatile array::Array*>(descriptor);
        const unsigned* const elements = fields->data;
        // Use word arithmetic: native permits the computed slot to be null.
        const unsigned slotWord = reinterpret_cast<unsigned>(elements) + (index << 2);
        if (slotWord != 0u) {
            *reinterpret_cast<volatile SlotWord*>(slotWord) = reinterpret_cast<unsigned>(collider);
            // The element can alias registry state. Only the actual store path
            // reloads count; the null-slot path keeps its prepared index.
            index = static_cast<unsigned>(fields->count);
        }
        fields->count = static_cast<int>(index + 1u);
    }
};

__attribute__((force_align_arg_pointer)) WCollider* NFS_THISCALL WCollider::RegisterInWorld(
    void* self) {
    auto* const collider = static_cast<WCollider*>(self);
    auto* const descriptor = &WorldColliderRegistry().descriptor;
    const unsigned index = WorldRegistration::PrepareAppendIndex(descriptor);
    WorldRegistration::Publish(descriptor, collider, index);
    return collider;
}
void NFS_THISCALL __attribute__((force_align_arg_pointer))
WCollider::UnregisterFromWorld(WCollider* collider) {
    WorldColliderRegistry().descriptor.RemoveValues(reinterpret_cast<unsigned>(collider));
}
}  // namespace nfs::world

NFS_BIND_CODE(0x00772300, nfs::world::WCollider::RegisterInWorld);
NFS_DIAGNOSTIC_CODE(0x00772300, nfs::world::WCollider::RegisterInWorld);
NFS_BIND_CODE(0x0077a3b0, nfs::world::WCollider::UnregisterFromWorld);
NFS_DIAGNOSTIC_CODE(0x0077a3b0, nfs::world::WCollider::UnregisterFromWorld);
NFS_BIND_CODE(0x0077c960, nfs::world::WCollider::UnregisterFromWorld);
NFS_DIAGNOSTIC_CODE(0x0077c960, nfs::world::WCollider::UnregisterFromWorld);
