#include "game/car/vehicles/vehicle_runtime_names.h"
#include "game/car/damage/damagecopcar.h"

#include "core/hash.h"
#include "core/hook.h"
#include "game/car/damage/damagevehicle.h"
#include "game/sim/object.h"
#include "platform/runtime_cleanup.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::car {

struct DamageCopCar::Construction {
    DamageCopCar* const owner;
    volatile unsigned* const originalWords;
    volatile bool baseCredit = false;

    static void Build(void* payload) {
        auto& state = *static_cast<Construction*>(payload);
        // Native 6B9DA6 holds S8 before reading S4. The base gets copies.
        unsigned second = state.originalWords[1];
        asm volatile("" : "+r"(second) : : "memory");
        void* const first = reinterpret_cast<void*>(state.originalWords[0]);
        DamageVehicle::ConstructEntry(state.owner, first, reinterpret_cast<void*>(second));
        state.baseCredit = true;

        auto& owner = *static_cast<volatile DamageCopCar*>(state.owner);
        owner.field_0 = NFS_AT(rdata_008AD230, 0x208);
        owner.field_8 = NFS_AT(rdata_008AD230, 0x200);
        owner.field_4c = NFS_AT(rdata_008AD230, 0x1dc);
        owner.field_54 = NFS_AT(rdata_008AD230, 0x1d8);
        owner.field_58 = NFS_AT(rdata_008AD230, 0x1cc);
        owner.field_60 = NFS_AT(rdata_008AD230, 0x1c4);
        owner.uprightTime = 0.0f;

        const unsigned hash = HashString_5cc240(
            reinterpret_cast<const char*>(NFS_AT(physicsTaskName)));
        // Native 6B9E0F/16 publishes and then replaces the actual S8 cell.
        const void* const key = const_cast<const unsigned*>(&state.originalWords[1]);
        state.originalWords[1] = hash;
        owner.field_bc = reinterpret_cast<sim::SimObject*>(state.owner)->AddTaskEncoded(
            key, 0x3dcccccdu, 0u, 1u);
        state.baseCredit = false;
    }

    static void Release(void* payload) {
        auto& state = *static_cast<Construction*>(payload);
        if (!state.baseCredit) return;
        state.baseCredit = false;
        DamageVehicle::DestroyEntry(state.owner);
    }
};

DamageCopCar* DamageCopCar::ConstructIncoming(DamageCopCar* owner,
                                              volatile unsigned* originalWords) {
    Construction state{owner, originalWords};
    platform::RunWithRuntimeCleanup(Construction::Build, Construction::Release, &state);
    return owner;
}

DamageCopCar* DamageCopCar::Construct(DamageCopCar* owner, void* source, unsigned scratch) {
    volatile unsigned words[2]{reinterpret_cast<unsigned>(source), scratch};
    return ConstructIncoming(owner, words);
}

__attribute__((naked, noipa)) DamageCopCar* NFS_THISCALL
DamageCopCar::ConstructEntry(DamageCopCar*, void*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[run]\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $8"
                 : : [run] "i"(&DamageCopCar::ConstructIncoming) : "memory");
}

}  // namespace nfs::car

NFS_BIND_CODE(0x006b9d90, nfs::car::DamageCopCar::ConstructEntry);
NFS_DIAGNOSTIC_CODE(0x006b9d90, nfs::car::DamageCopCar::ConstructEntry);
