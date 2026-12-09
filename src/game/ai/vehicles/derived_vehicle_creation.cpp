#include "game/ai/racing/aivehicleracecar.h"
#include "game/ai/navigation/aivehicletraffic.h"
#include "game/ai/pursuit/aivehiclehelicopter.h"
#include "game/ai/pursuit/pursuit_vehicle_construction.h"
#include "game/car/legacy/vehiclefactory.h"
#include "game/memory/legacy/memory.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"

namespace nfs::ai {

struct AIVehicleRacecar::Creation {
    const volatile unsigned* owner;
    void* volatile allocation;
    void* volatile result;
    volatile int credit;
    volatile bool completed;
};

void AIVehicleRacecar::BuildCreation(void* payload) {
    auto& creation = *static_cast<Creation*>(payload);
    void* const allocation = memory::PoolAlloc(0x7cc, nullptr);
    creation.allocation = allocation;
    // Native saves the allocation before state0 is armed, including NULL.
    asm volatile("" : : : "memory");
    creation.credit = 0;
    if (allocation != nullptr) {
        const unsigned owner = *creation.owner;
        creation.result = AIVehicleRacecar::Construct(
            static_cast<AIVehicleRacecar*>(allocation), reinterpret_cast<void*>(owner));
    } else {
        creation.result = nullptr;
    }
    // RuntimeCleanup also calls its callback normally. Native state remains0
    // until its registration is removed; completion suppresses normal release.
    creation.completed = true;
}

void AIVehicleRacecar::ReleaseCreation(void* payload) {
    auto& creation = *static_cast<Creation*>(payload);
    if (creation.completed || creation.credit != 0)
        return;
    creation.credit = -1;
    memory::FastMem::ReleaseBlock(creation.allocation, 0x7cc);
}

void* AIVehicleRacecar::RunCreation(const volatile unsigned* owner) {
    Creation creation{owner, nullptr, nullptr, -1, false};
    platform::RunWithRuntimeCleanup(BuildCreation, ReleaseCreation, &creation);
    return creation.result;
}

void* AIVehicleRacecar::Create(unsigned) {
    // Only the public E+4 home is borrowed; no synthetic FS registration.
    asm volatile("push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tand $-16,%%esp\n\t"
        "sub $12,%%esp\n\tlea 8(%%ebp),%%eax\n\tpush %%eax\n\tcall %P[run]\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret"
        : : [run] "i"(&RunCreation) : "memory");
}

struct AIVehicleTraffic::Creation {
    const volatile unsigned* owner;
    void* volatile allocation;
    void* volatile result;
    volatile int credit;
    volatile bool completed;
};

void AIVehicleTraffic::BuildCreation(void* payload) {
    auto& creation = *static_cast<Creation*>(payload);
    void* const allocation = memory::PoolAlloc(0x744, nullptr);
    creation.allocation = allocation;
    // Native saves the allocation before state0 is armed, including NULL.
    asm volatile("" : : : "memory");
    creation.credit = 0;
    if (allocation != nullptr) {
        const unsigned owner = *creation.owner;
        creation.result = AIVehicleTraffic::ConstructEntry(
            static_cast<AIVehicleTraffic*>(allocation), reinterpret_cast<void*>(owner));
    } else {
        creation.result = nullptr;
    }
    // RuntimeCleanup also calls its callback normally. Native state remains0
    // until its registration is removed; completion suppresses normal release.
    creation.completed = true;
}

void AIVehicleTraffic::ReleaseCreation(void* payload) {
    auto& creation = *static_cast<Creation*>(payload);
    if (creation.completed || creation.credit != 0)
        return;
    creation.credit = -1;
    memory::FastMem::ReleaseBlock(creation.allocation, 0x744);
}

void* AIVehicleTraffic::RunCreation(const volatile unsigned* owner) {
    Creation creation{owner, nullptr, nullptr, -1, false};
    platform::RunWithRuntimeCleanup(BuildCreation, ReleaseCreation, &creation);
    return creation.result;
}

void* AIVehicleTraffic::Create(unsigned) {
    // Only the public E+4 home is borrowed; no synthetic FS registration.
    asm volatile("push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tand $-16,%%esp\n\t"
        "sub $12,%%esp\n\tlea 8(%%ebp),%%eax\n\tpush %%eax\n\tcall %P[run]\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret"
        : : [run] "i"(&RunCreation) : "memory");
}

struct AIVehicleHelicopter::Creation {
    const volatile unsigned* owner;
    void* volatile allocation;
    void* volatile result;
    volatile int credit;
    volatile bool completed;
};

void AIVehicleHelicopter::BuildCreation(void* payload) {
    auto& creation = *static_cast<Creation*>(payload);
    void* const allocation = memory::PoolAlloc(0x8c0, nullptr);
    creation.allocation = allocation;
    // Native saves the allocation before state0 is armed, including NULL.
    asm volatile("" : : : "memory");
    creation.credit = 0;
    if (allocation != nullptr) {
        const unsigned owner = *creation.owner;
        creation.result = PursuitVehicleConstruction::Helicopter(
            static_cast<AIVehicleHelicopter*>(allocation), reinterpret_cast<void*>(owner));
    } else {
        creation.result = nullptr;
    }
    // RuntimeCleanup also calls its callback normally. Native state remains0
    // until its registration is removed; completion suppresses normal release.
    creation.completed = true;
}

void AIVehicleHelicopter::ReleaseCreation(void* payload) {
    auto& creation = *static_cast<Creation*>(payload);
    if (creation.completed || creation.credit != 0)
        return;
    creation.credit = -1;
    memory::FastMem::ReleaseBlock(creation.allocation, 0x8c0);
}

void* AIVehicleHelicopter::RunCreation(const volatile unsigned* owner) {
    Creation creation{owner, nullptr, nullptr, -1, false};
    platform::RunWithRuntimeCleanup(BuildCreation, ReleaseCreation, &creation);
    return creation.result;
}

void* AIVehicleHelicopter::Create(unsigned) {
    // Only the public E+4 home is borrowed; no synthetic FS registration.
    asm volatile("push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tand $-16,%%esp\n\t"
        "sub $12,%%esp\n\tlea 8(%%ebp),%%eax\n\tpush %%eax\n\tcall %P[run]\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret"
        : : [run] "i"(&RunCreation) : "memory");
}
} // namespace nfs::ai

static_assert(__is_same(decltype(nfs::ai::AIVehicleRacecar::Create), nfs::car::VehicleFactoryFn));
NFS_BIND_CODE(0x0043d400, nfs::ai::AIVehicleRacecar::Create);
NFS_DIAGNOSTIC_CODE(0x0043d400, nfs::ai::AIVehicleRacecar::Create);

static_assert(__is_same(decltype(nfs::ai::AIVehicleTraffic::Create), nfs::car::VehicleFactoryFn));
NFS_BIND_CODE(0x0043d470, nfs::ai::AIVehicleTraffic::Create);
NFS_DIAGNOSTIC_CODE(0x0043d470, nfs::ai::AIVehicleTraffic::Create);

static_assert(__is_same(decltype(nfs::ai::AIVehicleHelicopter::Create), nfs::car::VehicleFactoryFn));
NFS_BIND_CODE(0x0043b4c0, nfs::ai::AIVehicleHelicopter::Create);
NFS_DIAGNOSTIC_CODE(0x0043b4c0, nfs::ai::AIVehicleHelicopter::Create);
