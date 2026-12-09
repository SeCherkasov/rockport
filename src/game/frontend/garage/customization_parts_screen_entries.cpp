#include "game/frontend/garage/customization_parts_screen.h"
#include "game/frontend/screens/screen_lifetime_entry.h"

#include "core/hook.h"
#include "core/original.h"

namespace nfs::sweep51 {
void* NFS_THISCALL Construct_7bce90(void* self, const void* setup) {
    return static_cast<frontend::CustomizationPartsScreen*>(self)->Initialize(setup);
}
}  // namespace nfs::sweep51

namespace nfs::frontend {
void NFS_THISCALL Destroy_7bcf80(void* self) {
    static_cast<CustomizationPartsScreen*>(self)->Destroy();
}
void NFS_THISCALL Rebuild_7b1620(void* self) {
    static_cast<CustomizationPartsScreen*>(self)->Rebuild();
}
void* NFS_THISCALL FindKind_7b17d0(void* self) {
    return static_cast<CustomizationPartsScreen*>(self)->FindMarkedRecord();
}
void* NFS_THISCALL FindElement_7b1830(void* self, void* record) {
    return static_cast<CustomizationPartsScreen*>(self)->FindRowForRecordArgument(record);
}
void NFS_THISCALL AddItem_7b1740(void* self, unsigned record, unsigned key,
    void* payload, void* secondaryPayload, unsigned option, unsigned flag) {
    static_cast<CustomizationPartsScreen*>(self)->AppendPartArguments(
        record, key, payload, secondaryPayload, option, flag);
}
void NFS_THISCALL HandleShowcaseBase_7b7080(void* self, unsigned message,
    void* first, void* second, void* third) {
    static_cast<CustomizationPartsScreen*>(self)->HandleMessageArguments(message, first, second, third);
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x007bce90, nfs::sweep51::Construct_7bce90);
NFS_DIAGNOSTIC_CODE(0x007bce90, nfs::sweep51::Construct_7bce90);
NFS_BIND_CODE(0x007bcf80, nfs::frontend::Destroy_7bcf80);
NFS_DIAGNOSTIC_CODE(0x007bcf80, nfs::frontend::Destroy_7bcf80);
NFS_BIND_CODE(0x007c00a0, nfs::frontend::DeleteAfterScreenDestruction<nfs::frontend::CustomizationPartsScreen, &nfs::frontend::Destroy_7bcf80>);
NFS_DIAGNOSTIC_CODE(0x007c00a0, nfs::frontend::DeleteAfterScreenDestruction<nfs::frontend::CustomizationPartsScreen, &nfs::frontend::Destroy_7bcf80>);
NFS_BIND_CODE(0x007b1620, nfs::frontend::Rebuild_7b1620);
NFS_DIAGNOSTIC_CODE(0x007b1620, nfs::frontend::Rebuild_7b1620);
NFS_BIND_CODE(0x007bcf70, nfs::frontend::CustomizationPartsScreen::SelectedRecord);
NFS_DIAGNOSTIC_CODE(0x007bcf70, nfs::frontend::CustomizationPartsScreen::SelectedRecord);
NFS_BIND_CODE(0x007b17d0, nfs::frontend::FindKind_7b17d0);
NFS_DIAGNOSTIC_CODE(0x007b17d0, nfs::frontend::FindKind_7b17d0);
NFS_BIND_CODE(0x007b1830, nfs::frontend::FindElement_7b1830);
NFS_DIAGNOSTIC_CODE(0x007b1830, nfs::frontend::FindElement_7b1830);
NFS_BIND_CODE(0x007b1740, nfs::frontend::AddItem_7b1740);
NFS_DIAGNOSTIC_CODE(0x007b1740, nfs::frontend::AddItem_7b1740);
NFS_BIND_CODE(0x007b7080, nfs::frontend::HandleShowcaseBase_7b7080);
NFS_DIAGNOSTIC_CODE(0x007b7080, nfs::frontend::HandleShowcaseBase_7b7080);
