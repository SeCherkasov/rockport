#include "game/frontend/garage/carcustomizemanager.h"
#include "game/frontend/garage/customization_part_offers.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::frontend::customization_upgrade_entries {
int __attribute__((used, noipa)) SelectionIncoming(const volatile unsigned* arguments) {
    return CustomizationPartOffers::SelectionStatusIncoming(arguments);
}
int __attribute__((used, noipa)) ProgressIncoming(const volatile unsigned* arguments) {
    return CustomizationPartOffers::ProgressStatusIncoming(arguments);
}
void __attribute__((used, noipa)) RowsIncoming(CarCustomizeManager* owner,
                                            const volatile unsigned* arguments) {
    owner->BuildUpgradeRowsIncoming(arguments);
}

int __attribute__((naked, noipa)) NFS_STDCALL Selection(const SelectablePartRecord*, unsigned) {
    asm volatile(
        "leal 4(%%esp), %%eax\n\t"
        "pushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\t"
        "addl $4, %%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "ret $8\n\t"
        : : "i"(&SelectionIncoming) : "memory");
}
int __attribute__((naked, noipa)) NFS_STDCALL Progress(const SelectablePartRecord*, unsigned) {
    asm volatile(
        "leal 4(%%esp), %%eax\n\t"
        "pushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\t"
        "addl $4, %%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "ret $8\n\t"
        : : "i"(&ProgressIncoming) : "memory");
}
void __attribute__((naked, noipa)) NFS_THISCALL Rows(CarCustomizeManager*, unsigned,
                                                 SelectablePartList*) {
    asm volatile(
        "leal 4(%%esp), %%eax\n\t"
        "pushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\t"
        "addl $8, %%esp\n\t"
        ".cfi_adjust_cfa_offset -8\n\t"
        "ret $8\n\t"
        : : "i"(&RowsIncoming) : "memory");
}
} // namespace nfs::frontend::customization_upgrade_entries

NFS_BIND_CODE(0x007A4E50, nfs::frontend::customization_upgrade_entries::Selection);
NFS_DIAGNOSTIC_CODE(0x007A4E50, nfs::frontend::customization_upgrade_entries::Selection);
NFS_BIND_CODE(0x007A4FF0, nfs::frontend::customization_upgrade_entries::Progress);
NFS_DIAGNOSTIC_CODE(0x007A4FF0, nfs::frontend::customization_upgrade_entries::Progress);
NFS_BIND_CODE(0x007AF8D0, nfs::frontend::customization_upgrade_entries::Rows);
NFS_DIAGNOSTIC_CODE(0x007AF8D0, nfs::frontend::customization_upgrade_entries::Rows);
