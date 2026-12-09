#include "game/car/damage/damageracer.h"

#include "core/hook.h"
#include "game/car/damage/damagevehicle.h"
#include "game/car/physics/body_interfaces.h"
#include "platform/runtime_cleanup.h"
#include "game/car/original_data/objects.h"

namespace nfs::array {
// Existing TC1 bound-interface provider; its internal registration stays borrowed.
struct C_6b66b0;
template <class Traits> void* NFS_THISCALL ConstructBound(void*, void*);
}
namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void*, unsigned);
}

namespace nfs::car {
namespace {
using Word = unsigned __attribute__((may_alias));
void* ReadPointer(const void* storage, unsigned offset) {
    return reinterpret_cast<void*>(*reinterpret_cast<const volatile Word*>(
        reinterpret_cast<unsigned>(storage) + offset));
}
void* TireInterface(DamageRacer* owner) {
    return reinterpret_cast<unsigned char*>(owner) + 0xb8u;
}
}  // namespace

struct DamageRacer::Construction {
    DamageRacer* const owner;
    volatile int credit = -1;
    const volatile unsigned* const arguments;
    void* heldRegistry = nullptr;

    static void Build(void*) __attribute__((noipa));
    static void Release(void*) __attribute__((noipa));
    static void ReleaseTires(void*) __attribute__((noipa));
    static void* FindSuspensionArmed(Construction*) __attribute__((naked, noipa));
};

void* DamageRacer::Construction::FindSuspensionArmed(Construction*) {
    static_assert(offsetof(Construction, credit) == 4);
    static_assert(offsetof(Construction, heldRegistry) == 12);
    asm volatile("mov 4(%%esp),%%eax\n\t"
                 "mov 12(%%eax),%%ecx\n\t"
                 "push $" NFS_ASM_CODE(4210752) "\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "movb $1,4(%%eax)\n\t"
                 "call %P[find]\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : [find] "i"(&stl::SortedFindValue8) : "memory");
}

void DamageRacer::Construction::Build(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    // Native captures S8 first, then holds S4 across the common construction.
    unsigned scratch = state.arguments[1];
    asm volatile("" : "+r"(scratch) : : "memory");
    void* const params = reinterpret_cast<void*>(state.arguments[0]);
    DamageVehicle::ConstructEntry(state.owner, params, reinterpret_cast<void*>(scratch));

    // This read still has native state -1; only the subsequent region owns base cleanup.
    void* const sourceOwner = ReadPointer(params, 4);
    state.credit = 0;
    void* const sourceRegistry = sourceOwner == nullptr ? nullptr :
        reinterpret_cast<void*>(reinterpret_cast<unsigned>(sourceOwner) + 0x10u);
    array::ConstructBound<array::C_6b66b0>(TireInterface(state.owner), sourceRegistry);

    auto& owner = *static_cast<volatile DamageRacer*>(state.owner);
    void* const behavior = owner.field_34;
    owner.primaryTable = NFS_AT(rdata_008AD230, 0x120);
    owner.interfaceTable08 = NFS_AT(rdata_008AD230, 0x118);
    owner.damageListenerTable = NFS_AT(rdata_008AD230, 0xf4);
    owner.collisionListenerTable = NFS_AT(rdata_008AD230, 0xf0);
    owner.eventListenerTable = NFS_AT(rdata_008AD230, 0xe4);
    owner.sequencerListenerTable = NFS_AT(rdata_008AD230, 0xdc);
    owner.tireInterfaceTable = NFS_AT(rdata_008AD230, 0xcc);
    state.heldRegistry = ReadPointer(behavior, 4);
    owner.boundVehicleInterface = FindSuspensionArmed(&state);
    owner.countdownWords[0] = 0;
    owner.countdownWords[1] = 0;
    owner.countdownWords[2] = 0;
    owner.countdownWords[3] = 0;
    owner.tireStatesWord = 0;
    state.credit = -1;
}

void DamageRacer::Construction::ReleaseTires(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    PhysicsBodyInterfaces::DestroySmackable(TireInterface(state.owner));
}

void DamageRacer::Construction::Release(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    if (state.credit == 1) {
        state.credit = 0;
        // The native map retains base cleanup if the member cleanup itself throws.
        platform::RunWithRuntimeCleanup(ReleaseTires, Release, &state);
    }
    if (state.credit == 0) {
        state.credit = -1;
        DamageVehicle::DestroyEntry(state.owner);
    }
}

DamageRacer* DamageRacer::ConstructIncoming(DamageRacer* owner,
                                            const volatile unsigned* arguments) {
    Construction state{owner, -1, arguments};
    platform::RunWithRuntimeCleanup(Construction::Build, Construction::Release, &state);
    return owner;
}

DamageRacer* NFS_THISCALL DamageRacer::ConstructEntry(DamageRacer*, void*, void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[build]\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $8"
                 : : [build] "i"(&ConstructIncoming) : "memory");
}

}  // namespace nfs::car

NFS_BIND_CODE(0x006b9b20, nfs::car::DamageRacer::ConstructEntry);
NFS_DIAGNOSTIC_CODE(0x006b9b20, nfs::car::DamageRacer::ConstructEntry);
