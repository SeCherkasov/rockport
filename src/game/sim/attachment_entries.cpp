#include "game/sim/attachments.h"
#include "core/hook.h"
#include "game/memory/pools/fast_mem_object_lifetime.h"

namespace nfs::sim {
struct SimAttachmentEntries {
    static void* Initialize(void* self, void* const* owner) {
        return SimAttachments::InitializeArgument(self, *owner);
    }
    static bool Attach(SimAttachments* self, void** object) {
        return self->AttachArgument(*object);
    }
    static bool Detach(SimAttachments* self, void** object) {
        return self->DetachArgument(*object);
    }
};
// Attach/Detach replace the caller's physical argument with the resolved face.
__attribute__((naked)) bool NFS_THISCALL Attach_6fbf80(void*, void*) {
    asm volatile("push %%ecx\n\tlea 8(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\tcall %P0\n\t"
                 "lea 8(%%esp),%%esp\n\tpop %%ecx\n\tret $4"
                 :: "i"(&SimAttachmentEntries::Attach));
}
__attribute__((naked)) bool NFS_THISCALL Detach_6fc060(void*, void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\tcall %P0\n\t"
                 "lea 8(%%esp),%%esp\n\tret $4"
                 :: "i"(&SimAttachmentEntries::Detach));
}
bool NFS_THISCALL Sim_Attachments_IsAttached(const void* self, const void* object) {
    return static_cast<const SimAttachments*>(self)->Contains(object);
}

// These vtable slots pass a stored attachment list to the native entry.
// Tail-call so Attach and Detach still see the caller's original argument cell.
template <unsigned Slot, unsigned MemberOffset, auto Target>
__attribute__((naked, noipa)) bool NFS_THISCALL ForwardAttachmentSlot(void*, void*) {
    asm volatile("mov %c0(%%ecx),%%ecx\n\tjmp %P1"
                 :: "i"(MemberOffset), "i"(Target));
}

void NFS_THISCALL Destroy_6fc560(void* self) { static_cast<SimAttachments*>(self)->Destroy(); }
}  // namespace nfs::sim
namespace nfs::dead {
__attribute__((naked)) void* NFS_THISCALL ConstructNodeOwner_484b70(void*, void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\tcall %P0\n\t"
                 "lea 8(%%esp),%%esp\n\tret $4"
                 :: "i"(&sim::SimAttachmentEntries::Initialize));
}
void NFS_THISCALL DetachAll_6fc110(void* self) { static_cast<sim::SimAttachments*>(self)->DetachAll(); }
}  // namespace nfs::dead
NFS_BIND_CODE(0x00484b70, nfs::dead::ConstructNodeOwner_484b70);
NFS_DIAGNOSTIC_CODE(0x00484b70, nfs::dead::ConstructNodeOwner_484b70);
NFS_BIND_CODE(0x00484ba0, nfs::memory::FastMemObjectLifetime<nfs::sim::SimAttachments>::DeleteEntry);
NFS_DIAGNOSTIC_CODE(0x00484ba0, nfs::memory::FastMemObjectLifetime<nfs::sim::SimAttachments>::DeleteEntry);
NFS_BIND_CODE(0x006fbf80, nfs::sim::Attach_6fbf80);
NFS_DIAGNOSTIC_CODE(0x006fbf80, nfs::sim::Attach_6fbf80);
NFS_BIND_CODE(0x006fc060, nfs::sim::Detach_6fc060);
NFS_DIAGNOSTIC_CODE(0x006fc060, nfs::sim::Detach_6fc060);
NFS_BIND_CODE(0x006f25e0, nfs::sim::Sim_Attachments_IsAttached);
NFS_DIAGNOSTIC_CODE(0x006f25e0, nfs::sim::Sim_Attachments_IsAttached);
NFS_BIND_CODE(0x006fc110, nfs::dead::DetachAll_6fc110);
NFS_DIAGNOSTIC_CODE(0x006fc110, nfs::dead::DetachAll_6fc110);
NFS_BIND_CODE(0x006fc560, nfs::sim::Destroy_6fc560);
NFS_DIAGNOSTIC_CODE(0x006fc560, nfs::sim::Destroy_6fc560);

NFS_BIND_CODE(0x0046a640, nfs::sim::ForwardAttachmentSlot<0x0046a640, 0x30, &nfs::sim::Attach_6fbf80>);
NFS_DIAGNOSTIC_CODE(0x0046a640, nfs::sim::ForwardAttachmentSlot<0x0046a640, 0x30, &nfs::sim::Attach_6fbf80>);
NFS_BIND_CODE(0x0046a650, nfs::sim::ForwardAttachmentSlot<0x0046a650, 0x30, &nfs::sim::Detach_6fc060>);
NFS_DIAGNOSTIC_CODE(0x0046a650, nfs::sim::ForwardAttachmentSlot<0x0046a650, 0x30, &nfs::sim::Detach_6fc060>);
NFS_BIND_CODE(0x0046a740, nfs::sim::ForwardAttachmentSlot<0x0046a740, 0x28, &nfs::sim::Attach_6fbf80>);
NFS_DIAGNOSTIC_CODE(0x0046a740, nfs::sim::ForwardAttachmentSlot<0x0046a740, 0x28, &nfs::sim::Attach_6fbf80>);
NFS_BIND_CODE(0x0046a750, nfs::sim::ForwardAttachmentSlot<0x0046a750, 0x28, &nfs::sim::Detach_6fc060>);
NFS_DIAGNOSTIC_CODE(0x0046a750, nfs::sim::ForwardAttachmentSlot<0x0046a750, 0x28, &nfs::sim::Detach_6fc060>);
NFS_BIND_CODE(0x0046a7a0, nfs::sim::ForwardAttachmentSlot<0x0046a7a0, 0x28, &nfs::sim::Attach_6fbf80>);
NFS_DIAGNOSTIC_CODE(0x0046a7a0, nfs::sim::ForwardAttachmentSlot<0x0046a7a0, 0x28, &nfs::sim::Attach_6fbf80>);
NFS_BIND_CODE(0x0046a7b0, nfs::sim::ForwardAttachmentSlot<0x0046a7b0, 0x28, &nfs::sim::Detach_6fc060>);
NFS_DIAGNOSTIC_CODE(0x0046a7b0, nfs::sim::ForwardAttachmentSlot<0x0046a7b0, 0x28, &nfs::sim::Detach_6fc060>);
NFS_BIND_CODE(0x0046a800, nfs::sim::ForwardAttachmentSlot<0x0046a800, 0x24, &nfs::sim::Attach_6fbf80>);
NFS_DIAGNOSTIC_CODE(0x0046a800, nfs::sim::ForwardAttachmentSlot<0x0046a800, 0x24, &nfs::sim::Attach_6fbf80>);
NFS_BIND_CODE(0x0046a810, nfs::sim::ForwardAttachmentSlot<0x0046a810, 0x24, &nfs::sim::Detach_6fc060>);
NFS_DIAGNOSTIC_CODE(0x0046a810, nfs::sim::ForwardAttachmentSlot<0x0046a810, 0x24, &nfs::sim::Detach_6fc060>);
NFS_BIND_CODE(0x0046aa20, nfs::sim::ForwardAttachmentSlot<0x0046aa20, 0x2c4, &nfs::sim::Attach_6fbf80>);
NFS_DIAGNOSTIC_CODE(0x0046aa20, nfs::sim::ForwardAttachmentSlot<0x0046aa20, 0x2c4, &nfs::sim::Attach_6fbf80>);
NFS_BIND_CODE(0x0046aa30, nfs::sim::ForwardAttachmentSlot<0x0046aa30, 0x2c4, &nfs::sim::Detach_6fc060>);
NFS_DIAGNOSTIC_CODE(0x0046aa30, nfs::sim::ForwardAttachmentSlot<0x0046aa30, 0x2c4, &nfs::sim::Detach_6fc060>);
NFS_BIND_CODE(0x00473a00, nfs::sim::ForwardAttachmentSlot<0x00473a00, 0x24, &nfs::sim::Sim_Attachments_IsAttached>);
NFS_DIAGNOSTIC_CODE(0x00473a00, nfs::sim::ForwardAttachmentSlot<0x00473a00, 0x24, &nfs::sim::Sim_Attachments_IsAttached>);
NFS_BIND_CODE(0x00473f10, nfs::sim::ForwardAttachmentSlot<0x00473f10, 0x2c4, &nfs::sim::Sim_Attachments_IsAttached>);
NFS_DIAGNOSTIC_CODE(0x00473f10, nfs::sim::ForwardAttachmentSlot<0x00473f10, 0x2c4, &nfs::sim::Sim_Attachments_IsAttached>);
NFS_BIND_CODE(0x00481230, nfs::sim::ForwardAttachmentSlot<0x00481230, 0x30, &nfs::sim::Sim_Attachments_IsAttached>);
NFS_DIAGNOSTIC_CODE(0x00481230, nfs::sim::ForwardAttachmentSlot<0x00481230, 0x30, &nfs::sim::Sim_Attachments_IsAttached>);
NFS_BIND_CODE(0x00481430, nfs::sim::ForwardAttachmentSlot<0x00481430, 0x28, &nfs::sim::Sim_Attachments_IsAttached>);
NFS_DIAGNOSTIC_CODE(0x00481430, nfs::sim::ForwardAttachmentSlot<0x00481430, 0x28, &nfs::sim::Sim_Attachments_IsAttached>);
NFS_BIND_CODE(0x00481630, nfs::sim::ForwardAttachmentSlot<0x00481630, 0x28, &nfs::sim::Sim_Attachments_IsAttached>);
NFS_DIAGNOSTIC_CODE(0x00481630, nfs::sim::ForwardAttachmentSlot<0x00481630, 0x28, &nfs::sim::Sim_Attachments_IsAttached>);
NFS_BIND_CODE(0x005e3c30, nfs::sim::ForwardAttachmentSlot<0x005e3c30, 0x54, &nfs::sim::Attach_6fbf80>);
NFS_DIAGNOSTIC_CODE(0x005e3c30, nfs::sim::ForwardAttachmentSlot<0x005e3c30, 0x54, &nfs::sim::Attach_6fbf80>);
NFS_BIND_CODE(0x005e3c40, nfs::sim::ForwardAttachmentSlot<0x005e3c40, 0x54, &nfs::sim::Detach_6fc060>);
NFS_DIAGNOSTIC_CODE(0x005e3c40, nfs::sim::ForwardAttachmentSlot<0x005e3c40, 0x54, &nfs::sim::Detach_6fc060>);
NFS_BIND_CODE(0x005e3c50, nfs::sim::ForwardAttachmentSlot<0x005e3c50, 0x54, &nfs::sim::Sim_Attachments_IsAttached>);
NFS_DIAGNOSTIC_CODE(0x005e3c50, nfs::sim::ForwardAttachmentSlot<0x005e3c50, 0x54, &nfs::sim::Sim_Attachments_IsAttached>);
NFS_BIND_CODE(0x006b9020, nfs::sim::ForwardAttachmentSlot<0x006b9020, 0xc, &nfs::sim::Attach_6fbf80>);
NFS_DIAGNOSTIC_CODE(0x006b9020, nfs::sim::ForwardAttachmentSlot<0x006b9020, 0xc, &nfs::sim::Attach_6fbf80>);
NFS_BIND_CODE(0x006b9030, nfs::sim::ForwardAttachmentSlot<0x006b9030, 0xc, &nfs::sim::Detach_6fc060>);
NFS_DIAGNOSTIC_CODE(0x006b9030, nfs::sim::ForwardAttachmentSlot<0x006b9030, 0xc, &nfs::sim::Detach_6fc060>);
NFS_BIND_CODE(0x006b9040, nfs::sim::ForwardAttachmentSlot<0x006b9040, 0xc, &nfs::sim::Sim_Attachments_IsAttached>);
NFS_DIAGNOSTIC_CODE(0x006b9040, nfs::sim::ForwardAttachmentSlot<0x006b9040, 0xc, &nfs::sim::Sim_Attachments_IsAttached>);
NFS_BIND_CODE(0x006f8560, nfs::sim::ForwardAttachmentSlot<0x006f8560, 0x10, &nfs::sim::Sim_Attachments_IsAttached>);
NFS_DIAGNOSTIC_CODE(0x006f8560, nfs::sim::ForwardAttachmentSlot<0x006f8560, 0x10, &nfs::sim::Sim_Attachments_IsAttached>);
