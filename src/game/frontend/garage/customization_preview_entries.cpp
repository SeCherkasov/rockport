#include "game/frontend/garage/carcustomizemanager.h"
#include "core/hook.h"

namespace nfs::frontend::customization_preview_entries {
void __attribute__((used, noipa)) LoadIncoming(CarCustomizeManager* owner,
                                            const volatile unsigned* arguments) {
    owner->LoadPreviewIncoming(arguments);
}
void __attribute__((naked, noipa)) NFS_THISCALL Load(CarCustomizeManager*, unsigned, void*) {
    asm volatile(
        "lea 4(%%esp), %%eax\n\t"
        "push %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\t"
        "add $8, %%esp\n\t"
        ".cfi_adjust_cfa_offset -8\n\t"
        "ret $8\n\t"
        : : "i"(&LoadIncoming) : "memory");
}
}
NFS_BIND_CODE(0x007c3690, nfs::frontend::customization_preview_entries::Load);
NFS_DIAGNOSTIC_CODE(0x007c3690, nfs::frontend::customization_preview_entries::Load);
