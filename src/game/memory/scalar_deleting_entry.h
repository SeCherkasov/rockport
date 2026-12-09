#pragma once

// Body of a native i386 thiscall entry whose base destructor only restores
// dispatch. The low flag byte can alias the dispatch store; test it first.
// The release function is cdecl with one stack word. The entry itself returns
// the original ECX in EAX and removes the incoming flag word.
#define NFS_DELETE_AFTER_BASE_DISPATCH(TableAddress, ReleaseFunction)           \
    asm volatile(                                                              \
        "testb $1,4(%%esp)\n\t"                                                 \
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-8\n\t"         \
        "mov %%ecx,%%esi\n\tmovl $%c[table],(%%esi)\n\tjz 1f\n\t"              \
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[release]\n\t"         \
        "add $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\t"                          \
        "1: mov %%esi,%%eax\n\t"                                                \
        "pop %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\tret $4"     \
        : : [table] "i"(TableAddress), [release] "i"(ReleaseFunction)             \
        : "memory", "cc")

// Framed native variants address the original flag through EBP. They differ
// in whether discarding the cdecl argument also overwrites ECX.
#define NFS_DETAIL_DELETE_AFTER_FRAMED_BASE_DISPATCH(TableAddress, ReleaseFunction, DisposeArgument) \
    asm volatile(                                                              \
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"         \
        "mov %%esp,%%ebp\n\ttestb $1,8(%%ebp)\n\t"                               \
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-12\n\t"        \
        "mov %%ecx,%%esi\n\tmovl $%c[table],(%%esi)\n\tjz 1f\n\t"              \
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[release]\n\t"         \
        DisposeArgument "\n\t.cfi_adjust_cfa_offset -4\n\t"                       \
        "1: mov %%esi,%%eax\n\t"                                                \
        "pop %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\t"          \
        "pop %%ebp\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 5\n\tret $4"     \
        : : [table] "i"(TableAddress), [release] "i"(ReleaseFunction)             \
        : "memory", "cc")

#define NFS_DELETE_AFTER_FRAMED_BASE_DISPATCH(TableAddress, ReleaseFunction)    \
    NFS_DETAIL_DELETE_AFTER_FRAMED_BASE_DISPATCH(TableAddress, ReleaseFunction, "pop %%ecx")

#define NFS_DELETE_AFTER_FRAMED_BASE_DISPATCH_KEEP_ECX(TableAddress, ReleaseFunction) \
    NFS_DETAIL_DELETE_AFTER_FRAMED_BASE_DISPATCH(TableAddress, ReleaseFunction, "addl $4,%%esp")

// The native destructor receives the original ECX. Read the caller's flag
// byte only after it returns, then conditionally call the cdecl release.
#define NFS_DELETE_AFTER_OWNED_DESTRUCTION(Destructor, ReleaseFunction)        \
    asm volatile(                                                             \
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-8\n\t"        \
        "mov %%ecx,%%esi\n\tcall %P[destroy]\n\ttestb $1,8(%%esp)\n\tjz 1f\n\t" \
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[release]\n\t"        \
        "addl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\t"                        \
        "1: mov %%esi,%%eax\n\t"                                              \
        "pop %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\tret $4"    \
        : : [destroy] "i"(Destructor), [release] "i"(ReleaseFunction)         \
        : "memory", "cc")
