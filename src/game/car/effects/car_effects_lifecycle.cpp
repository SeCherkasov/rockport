#include "game/car/effects/car_effects.h"

#include "core/hook.h"
#include "game/memory/legacy/memory.h"
#include "game/sim/behavior_interface_change.h"
#include "platform/runtime_cleanup.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::car {
namespace {
using Word = unsigned __attribute__((may_alias));
typedef void* Pointer __attribute__((may_alias));

template<class T>
T Read(const void* storage, unsigned offset) {
    return *reinterpret_cast<const volatile T*>(reinterpret_cast<unsigned>(storage) + offset);
}
void PublishTables(CarEffects* effects) {
    auto* const words = reinterpret_cast<volatile Word*>(effects);
    words[0] = NFS_AT(rdata_008AB458);
    words[2] = NFS_AT(rdata_008AB408, 0x44u);
    words[0x48u / 4u] = NFS_AT(rdata_008AB408, 0x40u);
}
}  // namespace

struct CarEffects::Construction {
    CarEffects* effects;
    void* parameters;
    volatile bool baseConstructed = false;

    void ResolveEffectInterface() {
        void* owner = Read<Pointer>(effects, 0x34);
        asm volatile("" : "+r"(owner) : : "memory");
        PublishTables(effects);
        void* registry = Read<Pointer>(owner, 4);
        asm volatile("" : "+r"(registry) : : "memory");
        baseConstructed = true;
        effects->effectInterface = static_cast<sim::InterfaceRegistry*>(registry)->Find(
            CodeAddress(static_cast<unsigned>(sim::RegisteredInterface::Kind::Suspension)));
    }
    static void Build(void* payload) {
        auto& state = *static_cast<Construction*>(payload);
        Effects::ConstructEntry(state.effects, state.parameters);
        state.ResolveEffectInterface();
        state.baseConstructed = false;
    }
    static void Release(void* payload) {
        auto& state = *static_cast<Construction*>(payload);
        if (state.baseConstructed) {
            state.baseConstructed = false;
            Effects::DestroyEntry(state.effects);
        }
    }
};

void* NFS_THISCALL CarEffects::ConstructEntry(void* storage, void* parameters) {
    auto* const effects = static_cast<CarEffects*>(storage);
    Construction state{effects, parameters};
    platform::RunWithRuntimeCleanup(Construction::Build, Construction::Release, &state);
    return effects;
}

void NFS_THISCALL CarEffects::BehaviorChangedEntry(CarEffects* self, const void* message) {
    using Kind = sim::RegisteredInterface::Kind;
    const sim::BehaviorInterfaceChange change(message);
    auto& base = static_cast<volatile Effects&>(self->base);
    if (change.MatchesTypeSlot(NFS_AT(bss_0092C658))) {
        self->effectInterface = change.Find<Kind::Suspension>(base.field_34);
    }
    if (change.MatchesTypeSlot(NFS_AT(bss_0092C5E0))) {
        base.collisionBody = change.Find<Kind::CollisionBody>(base.field_34);
    }
}

void* CarEffects::DeleteIncoming(CarEffects* effects, const volatile unsigned char* originalFlags) {
    Effects::DestroyEntry(effects);
    if ((*originalFlags & 1u) != 0 && effects != nullptr) {
        memory::FastMemFree(memory::kFastMem, effects, sizeof(CarEffects), nullptr);
    }
    return effects;
}
__attribute__((naked, noipa)) void* NFS_THISCALL CarEffects::DeleteEntry(void*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 :: "i"(&CarEffects::DeleteIncoming) : "memory");
}
__attribute__((naked, noipa)) void* NFS_THISCALL CarEffects::DeleteInterfaceEntry(void*, unsigned) {
    asm volatile("sub $8,%%ecx\n\tjmp %P0" :: "i"(&CarEffects::DeleteEntry) : "memory");
}

}  // namespace nfs::car

NFS_BIND_CODE(0x0069bd80, nfs::car::CarEffects::ConstructEntry);
NFS_DIAGNOSTIC_CODE(0x0069bd80, nfs::car::CarEffects::ConstructEntry);
NFS_BIND_CODE(0x0069be10, nfs::car::CarEffects::BehaviorChangedEntry);
NFS_DIAGNOSTIC_CODE(0x0069be10, nfs::car::CarEffects::BehaviorChangedEntry);
NFS_BIND_CODE(0x006a7f40, nfs::car::CarEffects::DeleteEntry);
NFS_DIAGNOSTIC_CODE(0x006a7f40, nfs::car::CarEffects::DeleteEntry);
NFS_BIND_CODE(0x0069bdf0, nfs::car::CarEffects::DeleteInterfaceEntry);
NFS_DIAGNOSTIC_CODE(0x0069bdf0, nfs::car::CarEffects::DeleteInterfaceEntry);
