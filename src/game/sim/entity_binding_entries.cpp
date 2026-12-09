#include "game/sim/entity.h"
#include "core/hook.h"

namespace nfs::sim {
struct EntityBindingEntries {
    static bool Attach(EntityInterface* self, void* const& object) {
        return self->AttachArgument(object);
    }
    static bool Detach(EntityInterface* self, void*& object) {
        return self->DetachArgument(object);
    }
};

__attribute__((naked)) bool NFS_THISCALL Entity_Attach_6fc4b0(void*, void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t"
                 "call %P0\n\tlea 8(%%esp),%%esp\n\tret $4"
                 :: "i"(&EntityBindingEntries::Attach));
}

__attribute__((naked)) bool NFS_THISCALL Entity_Detach_6fc520(void*, void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t"
                 "call %P0\n\tlea 8(%%esp),%%esp\n\tret $4"
                 :: "i"(&EntityBindingEntries::Detach));
}

// Both interfaces borrow the caller's original object cell.
template <auto Bind>
__attribute__((naked, noipa)) bool NFS_THISCALL BindEntityFromInterface(void*, void*) {
    asm volatile("subl $0xc, %%ecx\n\tjmp %P0" : : "i"(Bind) : "memory");
}

// The nonnull branch must tail-dispatch with its original argument cell.
// Public AttachPhysics owns a value cell for ordinary C++ callers.
__attribute__((naked)) void NFS_THISCALL AttachPhysics_6e9d50(void*, void*) {
    asm volatile("mov 4(%esp),%eax\n\ttest %eax,%eax\n\tjnz 1f\n\t"
                 "mov (%ecx),%eax\n\tcall *8(%eax)\n\tret $4\n\t"
                 "1: mov (%ecx),%edx\n\tmov %eax,4(%esp)\n\tjmp *28(%edx)");
}

void NFS_THISCALL DetachPhysics_6e9d70(void* self) {
    static_cast<EntityInterface*>(self)->DetachPhysics();
}
}  // namespace nfs::sim

NFS_BIND_CODE(0x006fc4b0, nfs::sim::Entity_Attach_6fc4b0);
NFS_DIAGNOSTIC_CODE(0x006fc4b0, nfs::sim::Entity_Attach_6fc4b0);
NFS_BIND_CODE(0x006fc520, nfs::sim::Entity_Detach_6fc520);
NFS_DIAGNOSTIC_CODE(0x006fc520, nfs::sim::Entity_Detach_6fc520);
NFS_BIND_CODE(0x006e9d50, nfs::sim::AttachPhysics_6e9d50);
NFS_DIAGNOSTIC_CODE(0x006e9d50, nfs::sim::AttachPhysics_6e9d50);
NFS_BIND_CODE(0x006e9d70, nfs::sim::DetachPhysics_6e9d70);
NFS_DIAGNOSTIC_CODE(0x006e9d70, nfs::sim::DetachPhysics_6e9d70);

NFS_BIND_CODE(0x006fca10, nfs::sim::BindEntityFromInterface<&nfs::sim::Entity_Attach_6fc4b0>);
NFS_DIAGNOSTIC_CODE(0x006fca10, nfs::sim::BindEntityFromInterface<&nfs::sim::Entity_Attach_6fc4b0>);
NFS_BIND_CODE(0x006fca20, nfs::sim::BindEntityFromInterface<&nfs::sim::Entity_Detach_6fc520>);
NFS_DIAGNOSTIC_CODE(0x006fca20, nfs::sim::BindEntityFromInterface<&nfs::sim::Entity_Detach_6fc520>);
