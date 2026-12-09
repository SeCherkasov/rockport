#include "game/frontend/garage/carcustomizemanager.h"
#include "core/hook.h"

namespace nfs::frontend::customization_state_entries {

CarCustomizeManager* NFS_THISCALL Initialize(CarCustomizeManager* self) {
    return self->InitializeState();
}
void NFS_THISCALL Destroy(CarCustomizeManager* self) { self->DestroyState(); }
void NFS_THISCALL Refresh(CarCustomizeManager* self) { self->RefreshGarage(); }
void NFS_THISCALL ClearStagedChangesAndRefresh(CarCustomizeManager* self) {
    self->ClearStagedChangesAndRefresh();
}
void NFS_THISCALL Publish(CarCustomizeManager* self, unsigned index, void* item) {
    self->PublishPart(index, item);
}
void __attribute__((used, noipa)) StoreIncoming(CarCustomizeManager* self,
                                               const volatile unsigned* arguments) {
    self->StoreAndPublishIncoming(arguments);
}
void __attribute__((naked, noipa)) NFS_THISCALL Store(CarCustomizeManager*, unsigned, void*) {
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
        : : "i"(&StoreIncoming) : "memory");
}

} // namespace nfs::frontend::customization_state_entries

NFS_BIND_CODE(0x007b57c0, nfs::frontend::customization_state_entries::Initialize);
NFS_DIAGNOSTIC_CODE(0x007b57c0, nfs::frontend::customization_state_entries::Initialize);
NFS_BIND_CODE(0x007b5820, nfs::frontend::customization_state_entries::Destroy);
NFS_DIAGNOSTIC_CODE(0x007b5820, nfs::frontend::customization_state_entries::Destroy);
NFS_BIND_CODE(0x007b5a50, nfs::frontend::customization_state_entries::Refresh);
NFS_DIAGNOSTIC_CODE(0x007b5a50, nfs::frontend::customization_state_entries::Refresh);
NFS_BIND_CODE(0x007bab40, nfs::frontend::customization_state_entries::ClearStagedChangesAndRefresh);
NFS_DIAGNOSTIC_CODE(0x007bab40, nfs::frontend::customization_state_entries::ClearStagedChangesAndRefresh);
NFS_BIND_CODE(0x007af110, nfs::frontend::customization_state_entries::Publish);
NFS_DIAGNOSTIC_CODE(0x007af110, nfs::frontend::customization_state_entries::Publish);
NFS_BIND_CODE(0x007af1d0, nfs::frontend::customization_state_entries::Store);
NFS_DIAGNOSTIC_CODE(0x007af1d0, nfs::frontend::customization_state_entries::Store);
