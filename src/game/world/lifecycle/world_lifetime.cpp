#include "game/world/original_data/world_object_slots.h"
#include "game/world/world.h"
#include "game/memory/runtime_memory.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math {
unsigned RandomBelow(unsigned bound);
}

namespace nfs::world {
namespace {
template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
}  // namespace

// 0x0074D1F0: self-linked root, publication, random serial and state words.
__attribute__((force_align_arg_pointer))
void* NFS_THISCALL World::Initialize(void* self) {
    auto* const world = static_cast<::nfs::world::World*>(self);
    world->field_0 = self;
    world->field_4 = self;
    NFS_OBJ(activeWorldInstance) = self;
    world->field_e8 = ::nfs::math::RandomBelow(0x7fffffffu);
    world->field_8 = 0u;
    world->field_c = 0u;
    world->field_14 = 0u;
    world->field_18 = 0u;
    world->field_f0 = 0u;
    world->field_fc = 0u;
    world->field_ec = 0u;
    world->field_100 = 0u;
    world->field_104 = 0u;
    world->field_f4 = 0u;
    world->field_f8 = 0x3f800000u;
    world->field_10c = 1u;
    world->field_110 = 1u;
    world->field_70 = 0u;
    world->field_74 = 0u;
    world->field_78 = 0u;
    world->field_7c = 0u;
    world->field_80 = 0u;
    world->field_84 = 0u;
    world->field_88 = 0u;
    world->field_8c = 0u;
    world->field_90 = 0u;
    world->field_94 = 0u;
    world->field_98 = 0u;
    world->field_9c = 0u;
    world->field_a0 = 0u;
    world->field_a4 = 0u;
    world->field_a8 = 0u;
    world->field_ac = 0u;
    world->field_b0 = 0u;
    world->field_b4 = 0u;
    world->field_b8 = 0u;
    world->field_bc = 0u;
    world->field_c0 = 0u;
    world->field_c4 = 0u;
    world->field_c8 = 0u;
    world->field_cc = 0u;
    world->field_d0 = 0u;
    world->field_d4 = 0u;
    world->field_d8 = 0u;
    world->field_dc = 0u;
    world->field_e0 = 0u;
    world->field_e4 = 0u;
    return self;
}

// 0x0074D2C0: preserve both original ring passes and the publication boundary.
__attribute__((force_align_arg_pointer))
void NFS_THISCALL World::Destroy(void* self) {
    auto* const world = static_cast<::nfs::world::World*>(self);
    void* node = world->field_0;
    while (node != self) {
        void* const next = At<void*>(node, 0x0);
        void* const previous = At<void*>(node, 0x4);
        At<void*>(previous, 0x0) = next;
        At<void*>(next, 0x4) = previous;
        ::nfs::memory::runtime::Release(node);
        node = world->field_0;
    }
    Global<unsigned>(NFS_AT(activeWorldInstance)) = 0u;
    node = world->field_0;
    while (node != self) {
        void* const next = At<void*>(node, 0x0);
        void* const previous = At<void*>(node, 0x4);
        At<void*>(previous, 0x0) = next;
        At<void*>(next, 0x4) = previous;
        ::nfs::memory::runtime::Release(node);
        node = world->field_0;
    }
}

// 0x00659610: destruction precedes the optional runtime release.
__attribute__((force_align_arg_pointer))
void* NFS_THISCALL World::Delete(void* self, unsigned flags) {
    World::Destroy(self);
    if ((flags & 1u) != 0u) {
        ::nfs::memory::runtime::Release(self);
    }
    return self;
}

}  // namespace nfs::world

NFS_BIND_CODE(0x0074d1f0, nfs::world::World::Initialize);
NFS_DIAGNOSTIC_CODE(0x0074d1f0, nfs::world::World::Initialize);
NFS_BIND_CODE(0x0074d2c0, nfs::world::World::Destroy);
NFS_DIAGNOSTIC_CODE(0x0074d2c0, nfs::world::World::Destroy);
NFS_BIND_CODE(0x00659610, nfs::world::World::Delete);
NFS_DIAGNOSTIC_CODE(0x00659610, nfs::world::World::Delete);
