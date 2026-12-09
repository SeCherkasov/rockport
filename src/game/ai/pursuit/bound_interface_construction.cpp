#include "game/sim/interface_list_storage.h"
#include "game/ai/actions/registered_activity_tables.h"
#include "game/sim/registered_interface.h"
#include "core/original_data/location.h"
#include "core/hook.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"

namespace nfs::stl {
void* NFS_THISCALL SortedInsert8(void* registry, unsigned key, const void* value);
}
namespace nfs::sweep25 {
template <auto Container>
void* NFS_THISCALL RegisterOwner(void* token);
}
namespace nfs::array {
void* NFS_THISCALL RegisterPursuitCauseId(void* token);
}

namespace nfs::sim {
namespace {
enum class BoundKind { Pursuit, RoadBlock, Cause };

struct BoundConstruction {
    RegisteredInterface* receiver;
    void* registry;
    unsigned key;
    RegisteredInterface* volatile savedReceiver;
    volatile int credit;
    bool completed;
};
static_assert(offsetof(BoundConstruction, receiver) == 0);
static_assert(offsetof(BoundConstruction, registry) == 4);
static_assert(offsetof(BoundConstruction, key) == 8);
static_assert(offsetof(BoundConstruction, savedReceiver) == 12);

// Native puts both outgoing words and its saved receiver in place before
// publishing the base link. The packet cells are generated outgoing homes;
// their addresses do not escape to the accepted two-value insertion provider.
void __attribute__((naked, noipa)) PublishBaseAndInsert(BoundConstruction*) {
    asm volatile(
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "and $-16,%%esp\n\tsub $8,%%esp\n\t"
        "mov 8(%%ebp),%%edx\n\tmov (%%edx),%%eax\n\t"
        "mov 4(%%edx),%%ecx\n\tpush %%eax\n\tpush 8(%%edx)\n\t"
        "mov %%eax,12(%%edx)\n\tmovl $%c[base],(%%eax)\n\t"
        "mov %%ecx,4(%%eax)\n\tcall %P[insert]\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t"
        ".cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret\n\t"
        : : [base] "i"(NFS_AT(sharedUnitAndBaseInterface, 4)),
            [insert] "i"(&stl::SortedInsert8)
        : "memory");
}

void ReleaseUnfinishedBound(void* payload) {
    auto& construction = *static_cast<BoundConstruction*>(payload);
    if (!construction.completed && construction.credit == 0) {
        // Each native state0 action lowers the credit to -1, then reads
        // its saved receiver and releases only the registered base link.
        construction.credit = -1;
        RegisteredInterface* const receiver = construction.savedReceiver;
        receiver->Release();
    }
}

template <BoundKind Kind>
void ConstructBoundBody(void* payload) {
    auto& construction = *static_cast<BoundConstruction*>(payload);
    RegisteredInterface* const receiver = construction.receiver;
    PublishBaseAndInsert(&construction);
    void* const token = reinterpret_cast<void*>(reinterpret_cast<unsigned>(receiver) + 8u);
    construction.credit = 0;
    if constexpr (Kind == BoundKind::Pursuit) {
        sweep25::RegisterOwner<NFS_COPY_LOCATION(pursuitParticipantRegistry)>(token);
        receiver->table = NFS_AT(pursuitInterfaceTable);
    } else if constexpr (Kind == BoundKind::RoadBlock) {
        sweep25::RegisterOwner<NFS_COPY_LOCATION(roadBlockRegistry)>(token);
        receiver->table = NFS_AT(registeredAiInterfaceTables);
    } else {
        array::RegisterPursuitCauseId(token);
        receiver->table = NFS_AT(registeredAiInterfaceTables, offsetof(::nfs::copy::RegisteredAiInterfaceTables, pursuitCause));
    }
    // Keep successful completion after the final callback-visible table store.
    asm volatile("" : : : "memory");
    // Native returns normally with state0 still armed. RuntimeCleanup also
    // invokes cleanup on normal completion, so do not release the link.
    construction.completed = true;
}

template <BoundKind Kind>
RegisteredInterface* InitializeBound(RegisteredInterface* receiver, void* registry) {
    unsigned key;
    if constexpr (Kind == BoundKind::Pursuit) key = CodeAddress(0x004038c0u);
    else if constexpr (Kind == BoundKind::RoadBlock) key = CodeAddress(0x004038d0u);
    else key = CodeAddress(0x00405020u);
    BoundConstruction construction{receiver, registry, key, nullptr, -1, false};
    platform::RunWithRuntimeCleanup(ConstructBoundBody<Kind>, ReleaseUnfinishedBound,
                                    &construction);
    return receiver;
}
}  // namespace

RegisteredInterface* NFS_THISCALL RegisteredInterface::InitializePursuit(
    RegisteredInterface* receiver, void* registry) {
    return InitializeBound<BoundKind::Pursuit>(receiver, registry);
}
RegisteredInterface* NFS_THISCALL RegisteredInterface::InitializeRoadBlock(
    RegisteredInterface* receiver, void* registry) {
    return InitializeBound<BoundKind::RoadBlock>(receiver, registry);
}
RegisteredInterface* NFS_THISCALL RegisteredInterface::InitializeCause(
    RegisteredInterface* receiver, void* registry) {
    return InitializeBound<BoundKind::Cause>(receiver, registry);
}
}  // namespace nfs::sim

NFS_BIND_CODE(0x0042e1e0, nfs::sim::RegisteredInterface::InitializePursuit);
NFS_DIAGNOSTIC_CODE(0x0042e1e0, nfs::sim::RegisteredInterface::InitializePursuit);
NFS_BIND_CODE(0x0042e290, nfs::sim::RegisteredInterface::InitializeRoadBlock);
NFS_DIAGNOSTIC_CODE(0x0042e290, nfs::sim::RegisteredInterface::InitializeRoadBlock);
NFS_BIND_CODE(0x0042e4a0, nfs::sim::RegisteredInterface::InitializeCause);
NFS_DIAGNOSTIC_CODE(0x0042e4a0, nfs::sim::RegisteredInterface::InitializeCause);
