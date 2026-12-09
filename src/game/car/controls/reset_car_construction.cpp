#include "game/car/vehicles/vehicle_runtime_names.h"
#include "game/car/legacy/resetcar.h"
#include "game/attrib/behavior_component.h"
#include "game/sim/registered_interface.h"
#include "game/sim/object.h"
#include "game/stl/algorithms/sortedmap.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs { unsigned HashString(const char*); }
namespace nfs::car {
namespace {
template<class T> struct __attribute__((may_alias)) Cell { volatile T value; };
template<class T> volatile T& At(void* p, unsigned offset) {
    return reinterpret_cast<Cell<T>*>(static_cast<unsigned char*>(p) + offset)->value;
}
// Native6A4257 pushes the name before arming state 1 and then initializes
// the remaining ring words while that name is pending for HashString.
__attribute__((naked, noipa)) unsigned HashAndArm(ResetCar*, volatile int*, const char*) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tandl $-16,%%esp\n\t"
        "subl $12,%%esp\n\tmovl 8(%%ebp),%%edx\n\tmovl 12(%%ebp),%%ecx\n\t"
        "pushl 16(%%ebp)\n\tmovl $1,(%%ecx)\n\tmovl $0,88(%%edx)\n\t"
        "movl $-1,92(%%edx)\n\tmovl $4,96(%%edx)\n\tcall %P[hash]\n\t"
        "movl %%ebp,%%esp\n\tpopl %%ebp\n\t.cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret"
        :: [hash] "i"(&::nfs::HashString) : "memory");
}
}
struct ResetCar::Construction {
    ResetCar* car; // Same held self value saved at native E-16.
    volatile unsigned* argument;
    volatile int credit = -1;
    bool completed = false;
    static void Run(void* payload) {
        auto& op = *static_cast<Construction*>(payload);
        void* heldDescription = reinterpret_cast<void*>(*op.argument);
        attrib::BehaviorComponent::ConstructEntry(op.car, heldDescription, nullptr);
        void* holder = At<void*>(heldDescription, 4);
        // The read through heldDescription precedes native state 0.
        asm volatile("" : "+r"(holder) :: "memory");
        op.credit = 0;
        void* registry = holder != nullptr ? static_cast<unsigned char*>(holder) + 0x10 : nullptr;
        auto* listener = reinterpret_cast<sim::RegisteredInterface*>(
            reinterpret_cast<unsigned char*>(op.car) + 0x4c);
        listener->table = NFS_AT(sharedUnitAndBaseInterface, 4);
        listener->registry = registry;
        stl::SortedInsert8(registry, CodeAddress(0x00620250u), listener);
        listener->table = NFS_AT(rdata_008AAF88, 0x78);
        At<unsigned>(op.car, 0) = NFS_AT(rdata_008ABA10, 0x1c);
        At<unsigned>(op.car, 8) = NFS_AT(rdata_008ABA10, 0x14);
        listener->table = NFS_AT(rdata_008ABA10);
        op.car->stalledTimeBits = 0;
        const unsigned hash = HashAndArm(op.car, &op.credit,
            reinterpret_cast<const char*>(NFS_AT(physicsTaskName)));
        // Original incoming S4 is reused, and its actual address goes to AddTask.
        *op.argument = hash;
        void* task = reinterpret_cast<sim::SimObject*>(op.car)->AddTask(
            const_cast<const unsigned*>(op.argument), 0x3f800000u, 0u, 1u);
        At<void*>(op.car, 0xf4) = task;
        void* owner = op.car->behaviorOwner;
        op.car->binding4039c0 = stl::SortedFindValue8(At<void*>(owner, 4), CodeAddress(0x004039c0u));
        owner = op.car->behaviorOwner;
        op.car->binding404040 = stl::SortedFindValue8(At<void*>(owner, 4), CodeAddress(0x00404040u));
        owner = op.car->behaviorOwner;
        op.car->binding4039e0 = stl::SortedFindValue8(At<void*>(owner, 4), CodeAddress(0x004039e0u));
        op.completed = true; // Native returns with credit 1; no normal cleanup.
    }
    static void Release(void* payload) {
        auto& op = *static_cast<Construction*>(payload);
        if (op.completed) return;
        if (op.credit == 1) {
            op.credit = 0;
            reinterpret_cast<sim::RegisteredInterface*>(
                reinterpret_cast<unsigned char*>(op.car) + 0x4c)->Release();
        }
        if (op.credit == 0) {
            op.credit = -1;
            attrib::Behavior::ReleaseBaseEntry(op.car);
        }
    }
};
ResetCar* ResetCar::ConstructIncoming(ResetCar* car, volatile unsigned* argument) {
    Construction op;
    op.car = car; op.argument = argument;
    platform::RunWithRuntimeCleanup(&Construction::Run, &Construction::Release, &op);
    return car;
}
ResetCar* ResetCar::Construct(void* storage, void* description) {
    volatile unsigned home = reinterpret_cast<unsigned>(description);
    return ConstructIncoming(static_cast<ResetCar*>(storage), &home);
}
ResetCar* NFS_THISCALL __attribute__((naked, noipa)) ResetCar::ConstructEntry(void*, void*) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tandl $-16,%%esp\n\t"
        "leal 8(%%ebp),%%eax\n\tsubl $8,%%esp\n\tpushl %%eax\n\tpushl %%ecx\n\t"
        "call %P[helper]\n\tmovl %%ebp,%%esp\n\tpopl %%ebp\n\t"
        ".cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret $4"
        :: [helper] "i"(&ResetCar::ConstructIncoming) : "memory");
}
} // namespace nfs::car
NFS_BIND_CODE(0x006a41e0, nfs::car::ResetCar::ConstructEntry);
NFS_DIAGNOSTIC_CODE(0x006a41e0, nfs::car::ResetCar::ConstructEntry);
