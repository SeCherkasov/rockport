#include "game/car/original_data/car_resource_slots.h"
#include "game/array/element_lifetime.h"
#include "game/car/render/car_render_info_lifetime.h"
#include "game/render/models/scene_model.h"
#include "game/memory/pools/fast_memory.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"
#include <bit>
#include <cstdint>

namespace nfs::memory { void NFS_THISCALL Release_45f2e0(void*, void*); }
namespace nfs::world { void NFS_THISCALL EmptyRing_74c6f0(void*); }

namespace nfs::car {
namespace {
template<class T> T* Held(T* pointer) {
    asm volatile("" : "+r"(pointer) : : "memory");
    return pointer;
}
using DeleteAuxiliaryFn = void NFS_THISCALL(void*, unsigned);
struct __attribute__((may_alias)) AuxiliaryObject {
    DeleteAuxiliaryFn** volatile table;
};
void* PartModelPool() {
    return *reinterpret_cast<void* const volatile*>(NFS_AT(partModelPool));
}
}

struct CarRenderInfoDestruction {
    CarRenderInfoResources* owner;
    volatile int credit;
};

void CarRenderInfoResources::ReleaseModelBindings() {
    auto* const owner = Held(this);
    for (unsigned row = 0; row != 0x4c; ++row) {
        const int first = owner->firstModelColumn;
        unsigned column = std::bit_cast<unsigned>(first);
        if (std::bit_cast<int>(column) > owner->lastModelColumn) continue;
        // Native retains the slot cursor across both release callbacks.
        auto* slot = Held(reinterpret_cast<volatile RenderInfoWord*>(
            reinterpret_cast<std::uintptr_t>(owner) + 0xb84u +
            (column + row * 5u) * 4u));
        for (;;) {
            auto* const model = Held(reinterpret_cast<render::SceneModel*>(
                static_cast<std::uintptr_t>(*slot & ~3u)));
            if (model && model->key) {
                model->Release();
                memory::Release_45f2e0(PartModelPool(), model);
                *slot = *slot & 1u;
            }
            *slot = 0u;
            const int last = owner->lastModelColumn;
            ++column;
            slot = reinterpret_cast<volatile RenderInfoWord*>(
                reinterpret_cast<std::uintptr_t>(slot) + 4u);
            if (std::bit_cast<int>(column) > last) break;
        }
    }
}

void CarRenderInfoResources::DeleteAuxiliary() {
    auto* const owner = Held(this);
    auto* const object = Held(static_cast<AuxiliaryObject*>(owner->auxiliary));
    if (object) {
        object->table[0](object, 1u);
        owner->auxiliary = nullptr;
    }
}

void CarRenderInfoResources::DestroyModelSlots() {
    ::nfs::array::DestroyElements(
        const_cast<RenderInfoWord*>(modelSlots), 4u, 0x17c,
        &DestroyPartModelSlot);
}

void CarRenderInfoResources::DestroyPartLists() {
    ::nfs::array::DestroyElements(partLists, 8u, 0x1c, &world::EmptyRing_74c6f0);
}

void CarRenderInfoResources::ClearEffectNodes(RenderInfoEffectNode* first) {
    auto* const owner = Held(this);
    for (auto* node = first; node != &owner->effects;
         node = owner->effects.next) {
        node = Held(node);
        auto* const next = node->next;
        auto* const previous = node->previous;
        previous->next = next;
        next->previous = previous;
        memory::FastMem::Global().Free(node, 0x30u, nullptr);
    }
}

void CarRenderInfoResources::DestroyBody(void* payload) {
    auto& destruction = *static_cast<CarRenderInfoDestruction*>(payload);
    auto* const owner = Held(destruction.owner);
    owner->ReleaseModelBindings();
    owner->DeleteAuxiliary();
    destruction.credit = 2;
    owner->attributes.Release();
    destruction.credit = 1;
    owner->DestroyModelSlots();
    destruction.credit = 0;
    owner->DestroyPartLists();
    // The normal path reads its first node before disarming the last credit.
    auto* const first = Held(owner->effects.next);
    destruction.credit = -1;
    owner->ClearEffectNodes(first);
}

void CarRenderInfoResources::ReleaseOne(void* payload) {
    auto& destruction = *static_cast<CarRenderInfoDestruction*>(payload);
    auto* const owner = destruction.owner;
    const int credit = destruction.credit;
    destruction.credit = credit - 1;
    // Native map8E496C: attributes, model slots, part lists, effect nodes.
    switch (credit) {
    case 3: owner->attributes.Release(); break;
    case 2: owner->DestroyModelSlots(); break;
    case 1: owner->DestroyPartLists(); break;
    case 0: owner->ClearEffectNodes(owner->effects.next); break;
    }
}

void CarRenderInfoResources::FinishRemaining(void* payload) {
    auto& destruction = *static_cast<CarRenderInfoDestruction*>(payload);
    if (destruction.credit < 0) return;
    // Each consumed credit precedes its callback. The nested scope continues
    // lower credits if an unwind cleanup itself throws; normal completion
    // reaches credit -1 and the outer normal cleanup has no work left.
    platform::RunWithRuntimeCleanup(ReleaseOne, FinishRemaining, payload);
}

void CarRenderInfoResources::Destroy() {
    CarRenderInfoDestruction destruction {Held(this), 3};
    platform::RunWithRuntimeCleanup(DestroyBody, FinishRemaining, &destruction);
}

// The array callback is declared void; the native constructor still leaves
// the element address in the full physical EAX register.
__attribute__((naked, noipa))
void NFS_THISCALL ConstructPartModelSlot(void*) {
    asm volatile("movl %%ecx,%%eax\n\tmovl $0,(%%eax)\n\tret" : : : "memory");
}

__attribute__((naked, noipa))
void NFS_THISCALL DestroyPartModelSlot(void*) {
    asm volatile("movl $0,(%%ecx)\n\tret" : : : "memory");
}

void NFS_THISCALL DestroyCarRenderInfo(void* self) {
    static_cast<CarRenderInfoResources*>(self)->Destroy();
}
}  // namespace nfs::car

NFS_BIND_CODE(0x007556c0, nfs::car::DestroyCarRenderInfo);
NFS_DIAGNOSTIC_CODE(0x007556c0, nfs::car::DestroyCarRenderInfo);
NFS_BIND_CODE(0x007374c0, nfs::car::DestroyPartModelSlot);
NFS_DIAGNOSTIC_CODE(0x007374c0, nfs::car::DestroyPartModelSlot);

NFS_BIND_CODE(0x007374b0, nfs::car::ConstructPartModelSlot);
NFS_DIAGNOSTIC_CODE(0x007374b0, nfs::car::ConstructPartModelSlot);
