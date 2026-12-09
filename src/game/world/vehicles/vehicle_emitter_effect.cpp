#include "game/render/geometry/render_pools.h"
#include "game/world/vehicles/vehicle_emitter_effect.h"
#include "game/memory/legacy/memory.h"
#include "game/render/particles/emittergroup.h"
#include "game/render/particles/emittersystem.h"
#include "game/attrib/collections/collection_handle.h"
#include "game/memory/pools/objpool.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::render { void NFS_THISCALL Destroy_5094c0(void*); }
namespace nfs::attrib {
struct Lookup_744890;
template<class ClassLookup>
CollectionHandle* NFS_THISCALL HandleBindByKey(CollectionHandle*, unsigned,
                                               unsigned, void*);
}
namespace nfs::world { void* eMulMatrix(void*, const void*, const void*); }

namespace nfs::world {
namespace {
using AliasWord = unsigned __attribute__((may_alias));
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
void StoreLifetime(render::EmitterGroup* group, unsigned bits) {
    // This field is transported as a raw word, not as a float argument.
    *reinterpret_cast<volatile AliasWord*>(reinterpret_cast<unsigned char*>(group) + 0x68) = bits;
}
__attribute__((noipa)) void UpdateIncoming(VehicleEmitterEffect* effect,
                                          volatile VehicleEmitterInput* incoming) {
    effect->UpdateIncoming(*incoming);
}
}  // namespace

struct VehicleEmitterEffect::Creation {
    VehicleEmitterEffect* effect;
    unsigned heldKey;
    attrib::CollectionHandle handle;
    volatile bool handleOwned = false;
    bool collectionPresent = false;
};

void VehicleEmitterEffect::Drop() {
    auto* owner = this;
    __asm__ volatile("" : "+r"(owner) : : "memory");
    render::EmitterGroup* const first = owner->emitter;
    if (!first) return;
    first->ClearCompletionCallback();
    render::EmitterGroup* held = owner->emitter;
    if (held) {
        __asm__ volatile("" : "+r"(held) : : "memory");
        render::Destroy_5094c0(held);
        memory::ObjPool::ReleaseObjectTo(Global<memory::ObjPool*>(static_cast<int>(::nfs::render::kEmitterGroupPool.Address())), held);
    }
    owner->emitter = nullptr;
}

void VehicleEmitterEffect::CreateEmitter(void* payload) {
    auto& creation = *static_cast<Creation*>(payload);
    // Reuse the existing emittergroup-class binding boundary, including its
    // own construction unwind and default data. It returns a 20-byte handle.
    attrib::HandleBindByKey<attrib::Lookup_744890>(
        &creation.handle, creation.heldKey, 0, nullptr);
    creation.handleOwned = true;
    auto* const collection = creation.handle.collection;
    if (!collection) return;
    creation.collectionPresent = true;
    auto* const made = render::EmitterSystem::Current().CreateGroup(collection, 0x10800000u);
    creation.effect->emitter = made;
    if (made) {
        render::EmitterGroup::SetCompletionCallback(made, creation.effect,
                                                    CodeAddress(0x00738920u));
    }
}
void VehicleEmitterEffect::ReleaseCreation(void* payload) {
    auto& creation = *static_cast<Creation*>(payload);
    if (!creation.handleOwned) return;
    creation.handleOwned = false;
    creation.handle.Release();
}

void VehicleEmitterEffect::PlaceAndAdvance(volatile VehicleEmitterInput& incoming) {
    auto* owner = this;
    __asm__ volatile("" : "+r"(owner) : : "memory");
    render::EmitterGroup* const held = owner->emitter;
    if (!held) return;
    const float* const matrix = incoming.matrix;
    if (matrix) {
        alignas(16) float world[16];
        eMulMatrix(world, owner->localTransform, matrix);
        owner->emitter->SetTransform(world);
    } else {
        held->SetTransform(owner->localTransform);
    }
    owner->emitter->EnableEmission();
    render::EmitterGroup* const lifetimeTarget = owner->emitter;
    const unsigned lifetime = incoming.lifetimeBits;
    __asm__ volatile("" : : "r"(lifetimeTarget), "r"(lifetime) : "memory");
    StoreLifetime(lifetimeTarget, lifetime);
    owner->emitter->MakeOneShot(0);
    const float* const velocity = incoming.velocity;
    if (velocity) owner->emitter->SetInheritedVelocity(velocity);
    const unsigned step = incoming.stepBits;
    owner->emitter->Update(step);
}

void VehicleEmitterEffect::UpdateIncoming(volatile VehicleEmitterInput& incoming) {
    auto* owner = this;
    unsigned heldKey = incoming.key;
    __asm__ volatile("" : "+r"(owner), "+r"(heldKey) : : "memory");
    if (heldKey != owner->key) {
        owner->Drop();
        owner->key = heldKey;
        if (!heldKey) return;
        Creation creation;
        creation.effect = owner;
        creation.heldKey = heldKey;
        platform::RunWithRuntimeCleanup(CreateEmitter, ReleaseCreation, &creation);
        // A missing collection returns before the placement stage in native.
        if (!creation.collectionPresent) return;
    }
    owner->PlaceAndAdvance(incoming);
}

void NFS_THISCALL DropVehicleEmitter(void* effect) {
    static_cast<VehicleEmitterEffect*>(effect)->Drop();
}
__attribute__((naked, noipa)) void NFS_THISCALL UpdateVehicleEmitter(
    VehicleEmitterEffect*, const float*, unsigned, unsigned, unsigned, const float*) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%ebp,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register %%ebp\n\t"
        "leal 8(%%ebp),%%eax\n\tpushl %%eax\n\tpushl %%ecx\n\t"
        "call %P[update]\n\taddl $8,%%esp\n\t"
        "leave\n\t.cfi_restore %%ebp\n\t.cfi_def_cfa %%esp,4\n\tret $20\n\t"
        : : [update] "i"(&UpdateIncoming) : "eax", "ecx", "edx", "cc", "memory");
}
// 0x0074C930: native4 entry, by-value flags and full storage pointer reply.
__attribute__((force_align_arg_pointer))
void* NFS_THISCALL VehicleEmitterEffect::Delete(void* storage, unsigned flags) {
    DropVehicleEmitter(storage);
    if ((flags & 1) != 0 && storage != nullptr) {
        memory::FastMemFree(memory::kFastMem, storage, 0x60, nullptr);
    }
    return storage;
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00744940, nfs::world::DropVehicleEmitter);
NFS_DIAGNOSTIC_CODE(0x00744940, nfs::world::DropVehicleEmitter);
NFS_BIND_CODE(0x00744a50, nfs::world::UpdateVehicleEmitter);
NFS_DIAGNOSTIC_CODE(0x00744a50, nfs::world::UpdateVehicleEmitter);

NFS_BIND_CODE(0x0074c930, nfs::world::VehicleEmitterEffect::Delete);
NFS_DIAGNOSTIC_CODE(0x0074c930, nfs::world::VehicleEmitterEffect::Delete);
