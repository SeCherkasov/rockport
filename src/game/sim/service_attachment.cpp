#include "game/sim/service_attachment.h"

#include "core/hook.h"

namespace nfs::sim {

void AttachedSimulationService::CloseOnce() {
    if (closed != 1u) {
        closed = 1u;
        Policy* const callbacks = policy;
        callbacks->close(this);
    }
}

void SimulationServiceAttachment::ReleaseCurrent() {
    AttachedSimulationService* const service = current;
    if (service == nullptr) return;
    serviceCount = serviceCount - 1u;
    service->CloseOnce();
    // Native captures the policy after Close, before clearing the attachment.
    Policy* const callbacks = policy;
    current = nullptr;
    callbacks->detached(this);
    unk_68 = 0;
    unk_64 = 0;
}

void SimulationServiceAttachment::ReleaseAll() {
    ReleaseCurrent();
    void* const released = handle;
    if (released != nullptr) {
        auto* const callbacks = handleOwner.policy;
        callbacks->drop(&handleOwner, released);
        handle = nullptr;
    }
}

SimulationServiceAttachment& SimulationServiceAttachment::FromReleaseSubobject(
        void* subobject) {
    const unsigned address = reinterpret_cast<unsigned>(subobject) - 0x34u;
    return *reinterpret_cast<SimulationServiceAttachment*>(address);
}

bool SimulationServiceAttachment::CanAccept(const void* service) const {
    if (service != current) return false;
    return valueBlocked == 0;
}

struct ServiceAttachmentEntries {
    __attribute__((used, noinline)) static bool CanAccept(
            SimulationServiceAttachment* owner, const void* service) {
        return owner->CanAccept(service);
    }
};

// Only this entry needs register bookkeeping: a rejected call retains the
// service pointer's upper EAX bits, while acceptance forwards a virtual result.
unsigned NFS_THISCALL SimulationServiceAttachment::AcceptServiceValue(
        SimulationServiceAttachment*, void*, unsigned) {
    asm volatile("mov 4(%%esp),%%eax\n\t"
        "push %%edx\n\tpush %%ecx\n\tpush %%eax\n\t"
        "push %%eax\n\tpush %%ecx\n\tcall %P0\n\t"
        "lea 8(%%esp),%%esp\n\ttest %%al,%%al\n\t"
        "pop %%eax\n\tpop %%ecx\n\tpop %%edx\n\tjz 1f\n\t"
        "mov 8(%%esp),%%eax\n\tmov (%%ecx),%%edx\n\t"
        "push %%eax\n\tcall *20(%%edx)\n\tret $8\n\t"
        "1: xor %%al,%%al\n\tret $8"
        :: "i"(&ServiceAttachmentEntries::CanAccept) : "memory");
}

void NFS_THISCALL ReleaseService_6eec20(void* self) {
    static_cast<SimulationServiceAttachment*>(self)->ReleaseCurrent();
}
void NFS_THISCALL ReleaseAll_6eec90(void* subobject) {
    SimulationServiceAttachment::FromReleaseSubobject(subobject).ReleaseAll();
}

}  // namespace nfs::sim

NFS_BIND_CODE(0x006eec20, nfs::sim::ReleaseService_6eec20);
NFS_DIAGNOSTIC_CODE(0x006eec20, nfs::sim::ReleaseService_6eec20);
NFS_BIND_CODE(0x006eec90, nfs::sim::ReleaseAll_6eec90);
NFS_DIAGNOSTIC_CODE(0x006eec90, nfs::sim::ReleaseAll_6eec90);
NFS_BIND_CODE(0x006eec60, nfs::sim::SimulationServiceAttachment::AcceptServiceValue);
NFS_DIAGNOSTIC_CODE(0x006eec60, nfs::sim::SimulationServiceAttachment::AcceptServiceValue);
