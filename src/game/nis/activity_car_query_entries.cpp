#include "game/nis/nisactivity.h"

#include "core/hook.h"

namespace nfs::nis {
namespace {
__attribute__((noipa, force_align_arg_pointer))
volatile unsigned* FindCarNode(NISCarTree* tree,
                              volatile NISCarFindArguments* arguments) {
    return tree->FindIncoming(arguments);
}
__attribute__((noipa, force_align_arg_pointer))
void* FindHeldCar(NISActivity* activity, const volatile unsigned& key) {
    return activity->FindHeldCar(key);
}
__attribute__((noipa, force_align_arg_pointer))
unsigned HasNoCarIdentity(NISActivity* activity, void* const volatile& wanted) {
    return activity->HasNoCarIdentity(wanted);
}
}

__attribute__((naked)) void* NFS_THISCALL FindCarNodeEntry(void*, void*, const void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tlea 8(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $8"
                 : : "i"(&FindCarNode));
    __builtin_unreachable();
}

// Cinematic interface +48 owns the map at interface+364.
__attribute__((naked)) void* NFS_THISCALL FindHeldCarEntry(void*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "sub $0x48,%%ecx\n\tpush %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tlea 8(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 : : "i"(&FindHeldCar));
    __builtin_unreachable();
}

// Vehicle-cache interface +58 owns the head at interface+358.
__attribute__((naked)) unsigned NFS_THISCALL HasNoCarIdentityEntry(void*, void*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "sub $0x58,%%ecx\n\tpush %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tlea 8(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $8"
                 : : "i"(&HasNoCarIdentity));
    __builtin_unreachable();
}
}  // namespace nfs::nis

NFS_BIND_CODE(0x006f61d0, nfs::nis::FindCarNodeEntry);
NFS_DIAGNOSTIC_CODE(0x006f61d0, nfs::nis::FindCarNodeEntry);
NFS_BIND_CODE(0x006f70e0, nfs::nis::FindHeldCarEntry);
NFS_DIAGNOSTIC_CODE(0x006f70e0, nfs::nis::FindHeldCarEntry);
NFS_BIND_CODE(0x006f5190, nfs::nis::HasNoCarIdentityEntry);
NFS_DIAGNOSTIC_CODE(0x006f5190, nfs::nis::HasNoCarIdentityEntry);
