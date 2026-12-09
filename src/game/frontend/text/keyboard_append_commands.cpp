#include "game/frontend/text/fekeyboard.h"
#include "core/hook.h"

namespace nfs::frontend {

// The providers consume one actual DWORD each. In particular, mapping may
// answer in AL while retaining upper EAX bits: preserve its entire outgoing
// word rather than narrowing through AppendChar's semantic byte parameter.
unsigned NFS_THISCALL FEKeyboard::AppendMappedKey(FEKeyboard*, unsigned) {
    asm volatile(
        "mov 4(%%esp),%%eax\n\t"
        "push %%esi\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 6,-8\n\t"
        "push %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "mov %%ecx,%%esi\n\t"
        "call %P[resolve]\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "mov %%esi,%%ecx\n\t"
        "push %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %P[append]\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "pop %%esi\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        ".cfi_restore 6\n\t"
        "ret $4\n\t"
        : : [resolve] "i"(&FEKeyboard::ResolveKeyCharacter),
            [append] "i"(&FEKeyboard::AppendChar) : "memory");
}

unsigned NFS_THISCALL FEKeyboard::AppendSpace(FEKeyboard* self) {
    const unsigned mode = static_cast<volatile FEKeyboard*>(self)->textMode;
    if (mode != 0u) return mode;
    return AppendChar(self, 0x20u);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005A6E80, nfs::frontend::FEKeyboard::AppendMappedKey);
NFS_DIAGNOSTIC_CODE(0x005A6E80, nfs::frontend::FEKeyboard::AppendMappedKey);
NFS_BIND_CODE(0x005A6EA0, nfs::frontend::FEKeyboard::AppendSpace);
NFS_DIAGNOSTIC_CODE(0x005A6EA0, nfs::frontend::FEKeyboard::AppendSpace);
