#include "game/frontend/garage/carcustomizemanager.h"
#include "core/hook.h"

namespace nfs::frontend::customization_level_entries {
void NFS_THISCALL Apply(CarCustomizeManager* owner, unsigned slot, unsigned value) {
    owner->ApplyPreviewLevel(slot, value);
}
void __attribute__((used, noipa)) CommitIncoming(CarCustomizeManager* owner,
                                               const volatile unsigned* arguments) {
    owner->CommitCustomizationLevelIncoming(arguments);
}
void __attribute__((naked, noipa)) NFS_THISCALL Commit(CarCustomizeManager*, unsigned, unsigned) {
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
        : : "i"(&CommitIncoming) : "memory");
}
bool NFS_THISCALL Pending(CarCustomizeManager* owner) {
    return owner->HasPendingCustomization();
}
} // namespace nfs::frontend::customization_level_entries
NFS_BIND_CODE(0x007a4bc0, nfs::frontend::customization_level_entries::Apply);
NFS_DIAGNOSTIC_CODE(0x007a4bc0, nfs::frontend::customization_level_entries::Apply);
NFS_BIND_CODE(0x007a4c20, nfs::frontend::customization_level_entries::Commit);
NFS_DIAGNOSTIC_CODE(0x007a4c20, nfs::frontend::customization_level_entries::Commit);
NFS_BIND_CODE(0x007aeeb0, nfs::frontend::customization_level_entries::Pending);
NFS_DIAGNOSTIC_CODE(0x007aeeb0, nfs::frontend::customization_level_entries::Pending);
