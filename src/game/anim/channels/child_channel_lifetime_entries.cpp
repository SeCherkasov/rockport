#include "core/original_data/shared/angular_and_sample_constants.h"
#include "game/anim/channels/child_channel_group.h"
#include "core/hook.h"

extern "C" __attribute__((noipa, force_align_arg_pointer)) unsigned long long
ChildGroupDestroyBody(unsigned frame, unsigned self, unsigned incomingEdi) {
    return nfs::anim::ChildChannelGroup::DestroyBody(frame, self, incomingEdi);
}

namespace nfs::anim {
__attribute__((naked)) unsigned NFS_THISCALL ChildChannelGroup::Destroy(void*) {
    asm volatile(
        // Keep the original credit, state and saved-register cell addresses.
        // The platform cleanup boundary owns the active EH registration.
        "sub $12,%%esp\n\t"
        ".cfi_adjust_cfa_offset 12\n\t"
        "push %%ecx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push %%esi\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 6,-24\n\t"
        "mov %%ecx,%%esi\n\t"
        "mov %%esi,4(%%esp)\n\t"
        // Reserve actual S-18h without writing it on the empty-array path.
        // EDI stays unchanged in the machine register across the C++ bridge;
        // only its witnessed conditional home is written by the owner.
        "sub $4,%%esp\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "lea 4(%%esp),%%eax\n\t"
        "push %%edi\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push %%esi\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\t"
        "add $12,%%esp\n\t"
        ".cfi_adjust_cfa_offset -12\n\t"
        "test %%edx,%%edx\n\t"
        "je 1f\n\t"
        // Actual EDI home is reloaded after the final manager call, before
        // the normal base publication. EAX is not a Boolean transport.
        "mov (%%esp),%%edi\n\t"
        "1:\n\t"
        "add $4,%%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "movl $" NFS_ASM_AT(animationChannelDispatch, +0x0, 0x00895520) ",(%%esi)\n\t"
        "pop %%esi\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        ".cfi_restore 6\n\t"
        "add $16,%%esp\n\t"
        ".cfi_adjust_cfa_offset -16\n\t"
        "ret\n\t"
        : : [body] "i"(&ChildGroupDestroyBody) : "memory");
}

__attribute__((naked)) void* NFS_THISCALL ChildChannelGroup::Delete(void*, unsigned) {
    asm volatile(
        "push %%esi\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 6,-8\n\t"
        "mov %%ecx,%%esi\n\t"
        "call %P[destroy]\n\t"
        // The late flag is the actual original S4 BYTE after destruction.
        "testb $1,8(%%esp)\n\t"
        "je 1f\n\t"
        ".cfi_remember_state\n\t"
        "push $24\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push %%esi\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        // The witnessed import has a cdecl two-word packet. Its address is
        // fetched after both pushes, matching native4A86DF..4A86E2.
        "call *data_008EE4D4\n\t"
        "add $8,%%esp\n\t"
        ".cfi_adjust_cfa_offset -8\n\t"
        ".cfi_restore_state\n\t"
        "1:\n\t"
        "mov %%esi,%%eax\n\t"
        "pop %%esi\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        ".cfi_restore 6\n\t"
        "ret $4\n\t"
        : : [destroy] "i"(&ChildChannelGroup::Destroy) : "memory");
}
}  // namespace nfs::anim

NFS_BIND_CODE(0x004a06b0, nfs::anim::ChildChannelGroup::Construct);
NFS_DIAGNOSTIC_CODE(0x004a06b0, nfs::anim::ChildChannelGroup::Construct);
NFS_BIND_CODE(0x004a11d0, nfs::anim::ChildChannelGroup::Destroy);
NFS_DIAGNOSTIC_CODE(0x004a11d0, nfs::anim::ChildChannelGroup::Destroy);
NFS_BIND_CODE(0x004a86d0, nfs::anim::ChildChannelGroup::Delete);
NFS_DIAGNOSTIC_CODE(0x004a86d0, nfs::anim::ChildChannelGroup::Delete);
