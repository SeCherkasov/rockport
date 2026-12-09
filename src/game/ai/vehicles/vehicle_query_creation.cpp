#include "game/ai/vehicles/aivehicle.h"
#include "game/car/legacy/vehiclefactory.h"
#include "game/memory/legacy/memory.h"
#include "platform/runtime_cleanup.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "core/hook.h"

namespace nfs::ai {
namespace {
using RawWord = unsigned __attribute__((may_alias));
void SetAllocationCredit(volatile int& credit, int value) {
    credit = value;
    asm volatile("" : : : "memory");
}
}

struct AIVehicle::QueryCreation {
    const volatile unsigned* owner;
    AIVehicle* volatile allocation;
    AIVehicle* volatile result;
    volatile int allocationCredit;
};

void AIVehicle::InstallQueryInterfaceTables() {
    static_cast<volatile unsigned&>(field_0) = NFS_AT(raceGoalAndVehicleQueryTables, 0x128);
    static_cast<volatile unsigned&>(field_8) = NFS_AT(raceGoalAndVehicleQueryTables, 0x120);
    *reinterpret_cast<volatile RawWord*>(pad_4c) = NFS_AT(raceGoalAndVehicleQueryTables, 0x48);
    static_cast<volatile unsigned&>(field_54) = NFS_AT(raceGoalAndVehicleQueryTables, 0x40);
}

AIVehicle* AIVehicle::InitializeQueryInterfaces(void* owner) {
    // The accepted base receives its own four outgoing words, not the
    // factory's borrowed owner home. Its EAX reply does not replace this view.
    Construct_43a9a0(this, owner, 0x3f800000u, 0u, 1u);
    InstallQueryInterfaceTables();
    return this;
}

__attribute__((noipa, force_align_arg_pointer))
AIVehicle* NFS_THISCALL AIVehicle::ConstructWithQueryInterfaces(
    AIVehicle* self, void* owner) {
    return self->InitializeQueryInterfaces(owner);
}

__attribute__((noipa, force_align_arg_pointer))
void AIVehicle::BuildQueryCreation(void* payload) {
    auto& operation = *static_cast<QueryCreation*>(payload);
    auto* const allocation = static_cast<AIVehicle*>(memory::PoolAlloc(0x73c, nullptr));
    operation.allocation = allocation;
    // Native publishes the held allocation before arming, including NULL.
    asm volatile("" : : : "memory");
    SetAllocationCredit(operation.allocationCredit, 0);
    if (allocation != nullptr) {
        const unsigned owner = *operation.owner;
        allocation->InitializeQueryInterfaces(reinterpret_cast<void*>(owner));
    }
    operation.result = allocation;
    SetAllocationCredit(operation.allocationCredit, -1);
}

__attribute__((noipa, force_align_arg_pointer))
void AIVehicle::ReleaseQueryAllocation(void* payload) {
    auto& operation = *static_cast<QueryCreation*>(payload);
    if (operation.allocationCredit != 0) return;
    // Own state0 transitions to-1 before action8691F0 calls4052D0(block,73C).
    SetAllocationCredit(operation.allocationCredit, -1);
    ::nfs::memory::FastMem::ReleaseBlock(operation.allocation, 0x73c);
}

__attribute__((noipa, force_align_arg_pointer))
void* AIVehicle::RunQueryCreation(const volatile unsigned* owner) {
    QueryCreation operation{owner, nullptr, nullptr, -1};
    platform::RunWithRuntimeCleanup(BuildQueryCreation, ReleaseQueryAllocation, &operation);
    return operation.result;
}

__attribute__((naked, noipa))
void* AIVehicle::CreateWithQueryInterfaces(unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : "i"(&AIVehicle::RunQueryCreation) : "memory");
}
}  // namespace nfs::ai

static_assert(__is_same(decltype(nfs::ai::AIVehicle::CreateWithQueryInterfaces),
                       nfs::car::VehicleFactoryFn));
NFS_BIND_CODE(0x0043cde0, nfs::ai::AIVehicle::ConstructWithQueryInterfaces);
NFS_DIAGNOSTIC_CODE(0x0043cde0, nfs::ai::AIVehicle::ConstructWithQueryInterfaces);
NFS_BIND_CODE(0x0043ceb0, nfs::ai::AIVehicle::CreateWithQueryInterfaces);
NFS_DIAGNOSTIC_CODE(0x0043ceb0, nfs::ai::AIVehicle::CreateWithQueryInterfaces);
