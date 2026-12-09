#include "game/frontend/garage/performance_upgrade_screen.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::frontend::performance_upgrade_entries {
PerformanceUpgradeScreen* NFS_THISCALL Initialize(void* self, const void* setup) {
    return static_cast<PerformanceUpgradeScreen*>(self)->Initialize(setup);
}

void NFS_THISCALL Destroy(void* self) {
    static_cast<PerformanceUpgradeScreen*>(self)->Destroy();
}

void NFS_THISCALL Setup(void* self) {
    static_cast<PerformanceUpgradeScreen*>(self)->Setup();
}

void NFS_THISCALL RefreshHeader(void* self) {
    static_cast<PerformanceUpgradeScreen*>(self)->RefreshHeader();
}

int NFS_THISCALL MapSlot(void* self, int, int value) {
    return static_cast<PerformanceUpgradeScreen*>(self)->MapSlot(value);
}

void HandleBorrowed(PerformanceUpgradeScreen* self, const volatile unsigned* arguments) {
    self->HandleMessage(arguments);
}

PerformanceUpgradeScreen* DeleteBorrowed(PerformanceUpgradeScreen* self, const volatile unsigned* flags) {
    return self->Delete(*flags);
}
// Native reads these true input cells after Count/Destroy/Allocate callbacks.
__attribute__((naked, noipa)) void NFS_THISCALL Notify(void*, unsigned, unsigned, unsigned, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $16"
        ::"i"(&HandleBorrowed):"memory");
}
__attribute__((naked, noipa)) PerformanceUpgradeScreen* NFS_THISCALL Delete(void*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        ::"i"(&DeleteBorrowed):"memory");
}
__attribute__((naked, noipa)) PerformanceUpgradeScreen* Create(const void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        ::"i"(&PerformanceUpgradeScreen::Create):"memory");
}
} // namespace nfs::frontend::performance_upgrade_entries
#define UPGRADE_ENTRY(address, name) \
    NFS_BIND_CODE(address, nfs::frontend::performance_upgrade_entries::name); \
    NFS_DIAGNOSTIC_CODE(address, nfs::frontend::performance_upgrade_entries::name)
UPGRADE_ENTRY(0x007be3f0, Initialize);
UPGRADE_ENTRY(0x007bf240, Destroy);
UPGRADE_ENTRY(0x007bf220, Delete);
UPGRADE_ENTRY(0x00571aa0, Create);
UPGRADE_ENTRY(0x007b8f10, Setup);
UPGRADE_ENTRY(0x007b2ff0, RefreshHeader);
UPGRADE_ENTRY(0x007b8e40, Notify);
UPGRADE_ENTRY(0x007a7130, MapSlot);
#undef UPGRADE_ENTRY
