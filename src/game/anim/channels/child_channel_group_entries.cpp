#include "game/anim/channels/child_channel_group.h"
#include "core/hook.h"

extern "C" __attribute__((noipa, force_align_arg_pointer)) unsigned
ChildGroupResolveBody(unsigned self, unsigned manager, unsigned vtable) {
    return nfs::anim::ChildChannelGroup::ResolveBody(self, manager, vtable);
}
extern "C" __attribute__((noipa, force_align_arg_pointer)) unsigned
ChildGroupRetireBody(unsigned self, unsigned definition) {
    return nfs::anim::ChildChannelGroup::RetireBody(self, definition);
}

namespace nfs::anim {
__attribute__((naked)) unsigned NFS_THISCALL ChildChannelGroup::Resolve(void*) {
    asm volatile(
        "push %%ebx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 3,-8\n\t"
        "push %%esi\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 6,-12\n\t"
        "mov %%ecx,%%ebx\n\t"
        // Direct project data label, without compiler register setup. The
        // publication and its vtable must be read before the EDI home.
        "mov bss_009117F4,%%ecx\n\t"
        "mov (%%ecx),%%edx\n\t"
        "push %%edi\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 7,-16\n\t"
        "push %%edx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push %%ebx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\t"
        "add $12,%%esp\n\t"
        ".cfi_adjust_cfa_offset -12\n\t"
        "pop %%edi\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        ".cfi_restore 7\n\t"
        "pop %%esi\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        ".cfi_restore 6\n\t"
        "pop %%ebx\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        ".cfi_restore 3\n\t"
        "ret\n\t"
        : : [body] "i"(&ChildGroupResolveBody) : "memory");
}

__attribute__((naked)) unsigned NFS_THISCALL ChildChannelGroup::Rebind(void*, void*) {
    asm volatile(
        "mov 4(%%esp),%%eax\n\t"
        "push %%esi\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 6,-8\n\t"
        "mov %%ecx,%%esi\n\t"
        "mov 16(%%esi),%%ecx\n\t"
        "test %%ecx,%%ecx\n\t"
        "mov %%eax,12(%%esi)\n\t"
        "je 1f\n\t"
        ".cfi_remember_state\n\t"
        "push %%edi\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 7,-12\n\t"
        "push %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push %%esi\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\t"
        "add $8,%%esp\n\t"
        ".cfi_adjust_cfa_offset -8\n\t"
        "pop %%edi\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        ".cfi_restore 7\n\t"
        // Both paths have CFA8 here; restoring also covers the branch
        // which skipped the conditional EDI home and both helper words.
        ".cfi_restore_state\n\t"
        "1:\n\t"
        "movl $0,16(%%esi)\n\t"
        "pop %%esi\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        ".cfi_restore 6\n\t"
        "ret $4\n\t"
        : : [body] "i"(&ChildGroupRetireBody) : "memory");
}
}  // namespace nfs::anim

NFS_BIND_CODE(0x0048f320, nfs::anim::ChildChannelGroup::Resolve);
NFS_DIAGNOSTIC_CODE(0x0048f320, nfs::anim::ChildChannelGroup::Resolve);
NFS_BIND_CODE(0x0048f2d0, nfs::anim::ChildChannelGroup::Rebind);
NFS_DIAGNOSTIC_CODE(0x0048f2d0, nfs::anim::ChildChannelGroup::Rebind);
