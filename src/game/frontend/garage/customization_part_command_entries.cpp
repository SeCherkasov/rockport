#include "game/frontend/garage/carcustomizemanager.h"
#include "game/frontend/garage/customize_screen.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::frontend::customization_part_commands {
void NFS_STDCALL Queue(unsigned code) {
    CarCustomizeManager::Instance()->QueuePart(code);
}
void __attribute__((used, noipa)) AvailableIncoming(const volatile unsigned* argument) {
    CarCustomizeManager::Instance()->QueueAvailablePartIncoming(argument);
}
void __attribute__((naked, noipa)) NFS_STDCALL Available(unsigned) {
    asm volatile(
        "leal 4(%%esp), %%eax\n\t"
        "pushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\t"
        "addl $4, %%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "ret $4\n\t"
        : : "i"(&AvailableIncoming) : "memory");
}
void TogglePairedStyle() {
    CarCustomizeManager::Instance()->TogglePairedStyleParts();
}
void NFS_THISCALL QueueSelection(CustomizeScreen* screen) {
    screen->QueueSelectedCategoryParts();
}
} // namespace nfs::frontend::customization_part_commands

NFS_BIND_CODE(0x007B59E0, nfs::frontend::customization_part_commands::Queue);
NFS_DIAGNOSTIC_CODE(0x007B59E0, nfs::frontend::customization_part_commands::Queue);
NFS_BIND_CODE(0x007B7030, nfs::frontend::customization_part_commands::Available);
NFS_DIAGNOSTIC_CODE(0x007B7030, nfs::frontend::customization_part_commands::Available);
NFS_BIND_CODE(0x007B0070, nfs::frontend::customization_part_commands::TogglePairedStyle);
NFS_DIAGNOSTIC_CODE(0x007B0070, nfs::frontend::customization_part_commands::TogglePairedStyle);
NFS_BIND_CODE(0x007BBCC0, nfs::frontend::customization_part_commands::QueueSelection);
NFS_DIAGNOSTIC_CODE(0x007BBCC0, nfs::frontend::customization_part_commands::QueueSelection);
