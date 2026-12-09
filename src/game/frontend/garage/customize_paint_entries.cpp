#include "game/frontend/garage/customizepaint.h"
#include "game/frontend/screens/screen_lifetime_entry.h"

#include "core/hook.h"
#include "core/original.h"

namespace nfs::frontend {
void* NFS_THISCALL Construct_7c2a40(void* self, void* setup) {
    return static_cast<CustomizePaint*>(self)->Initialize(setup);
}

void NFS_THISCALL Destroy_7c2b30(void* self) {
    static_cast<CustomizePaint*>(self)->Destroy();
}

void NFS_THISCALL Setup_7c0980(void* self) {
    static_cast<CustomizePaint*>(self)->Setup();
}

void NFS_THISCALL HandleShowcaseSlots_7c0530(void* self, unsigned message,
                                             void* second, void* third, void* fourth) {
    static_cast<CustomizePaint*>(self)->HandleMessageArguments(message, second, third, fourth);
}

void NFS_THISCALL Refresh_7b27e0(void* self) {
    static_cast<CustomizePaint*>(self)->Refresh();
}

void NFS_THISCALL RebuildSlotEntries_7bde00(void* self) {
    static_cast<CustomizePaint*>(self)->RebuildLayerEntries();
}

void NFS_THISCALL Step_7bdc60(void* self, int direction) {
    static_cast<CustomizePaint*>(self)->StepLayerArgument(direction);
}

void NFS_THISCALL ReleaseChildren_7b7fd0(void* self) {
    static_cast<CustomizePaint*>(self)->ReleaseLayerEntries();
}

void* NFS_THISCALL FindItem_7a6f20(void* self) {
    return static_cast<CustomizePaint*>(self)->FindMarkedEntry();
}

void* NFS_THISCALL Select_7a6f70(void* self, void* wanted) {
    return static_cast<CustomizePaint*>(self)->OptionForEntryArgument(wanted);
}

unsigned NFS_THISCALL BrandHash_7a6fd0(void* self, void* record) {
    return static_cast<CustomizePaint*>(self)->BrandHash(record);
}

void NFS_THISCALL SetupRimPaint_7bddc0(void* self) {
    static_cast<CustomizePaint*>(self)->SetupRimPaint();
}
}  // namespace nfs::frontend

namespace nfs::car {
int NFS_THISCALL FilterOption_7a6ed0(void* self, void* /*unused*/, int id) {
    return static_cast<frontend::CustomizePaint*>(self)->FilterOption(id);
}
}  // namespace nfs::car

NFS_BIND_CODE(0x00571980, nfs::frontend::CreateScreenFromArgumentCell<nfs::frontend::CustomizePaint>);
NFS_DIAGNOSTIC_CODE(0x00571980, nfs::frontend::CreateScreenFromArgumentCell<nfs::frontend::CustomizePaint>);
NFS_BIND_CODE(0x007c2a40, nfs::frontend::Construct_7c2a40);
NFS_DIAGNOSTIC_CODE(0x007c2a40, nfs::frontend::Construct_7c2a40);
NFS_BIND_CODE(0x007c2b10, nfs::frontend::DeleteAfterScreenDestruction<nfs::frontend::CustomizePaint, &nfs::frontend::Destroy_7c2b30>);
NFS_DIAGNOSTIC_CODE(0x007c2b10, nfs::frontend::DeleteAfterScreenDestruction<nfs::frontend::CustomizePaint, &nfs::frontend::Destroy_7c2b30>);
NFS_BIND_CODE(0x007c2b30, nfs::frontend::Destroy_7c2b30);
NFS_DIAGNOSTIC_CODE(0x007c2b30, nfs::frontend::Destroy_7c2b30);
NFS_BIND_CODE(0x007c0980, nfs::frontend::Setup_7c0980);
NFS_DIAGNOSTIC_CODE(0x007c0980, nfs::frontend::Setup_7c0980);
NFS_BIND_CODE(0x007c0530, nfs::frontend::HandleShowcaseSlots_7c0530);
NFS_DIAGNOSTIC_CODE(0x007c0530, nfs::frontend::HandleShowcaseSlots_7c0530);
NFS_BIND_CODE(0x007b27e0, nfs::frontend::Refresh_7b27e0);
NFS_DIAGNOSTIC_CODE(0x007b27e0, nfs::frontend::Refresh_7b27e0);
NFS_BIND_CODE(0x007bde00, nfs::frontend::RebuildSlotEntries_7bde00);
NFS_DIAGNOSTIC_CODE(0x007bde00, nfs::frontend::RebuildSlotEntries_7bde00);
NFS_BIND_CODE(0x007bdc60, nfs::frontend::Step_7bdc60);
NFS_DIAGNOSTIC_CODE(0x007bdc60, nfs::frontend::Step_7bdc60);
NFS_BIND_CODE(0x007b7fd0, nfs::frontend::ReleaseChildren_7b7fd0);
NFS_DIAGNOSTIC_CODE(0x007b7fd0, nfs::frontend::ReleaseChildren_7b7fd0);
NFS_BIND_CODE(0x007c2b00, nfs::frontend::CustomizePaint::SelectedEntry);
NFS_DIAGNOSTIC_CODE(0x007c2b00, nfs::frontend::CustomizePaint::SelectedEntry);
NFS_BIND_CODE(0x007a6f20, nfs::frontend::FindItem_7a6f20);
NFS_DIAGNOSTIC_CODE(0x007a6f20, nfs::frontend::FindItem_7a6f20);
NFS_BIND_CODE(0x007a6f70, nfs::frontend::Select_7a6f70);
NFS_DIAGNOSTIC_CODE(0x007a6f70, nfs::frontend::Select_7a6f70);
NFS_BIND_CODE(0x007a6ed0, nfs::car::FilterOption_7a6ed0);
NFS_DIAGNOSTIC_CODE(0x007a6ed0, nfs::car::FilterOption_7a6ed0);
NFS_BIND_CODE(0x007a6fd0, nfs::frontend::BrandHash_7a6fd0);
NFS_DIAGNOSTIC_CODE(0x007a6fd0, nfs::frontend::BrandHash_7a6fd0);
NFS_BIND_CODE(0x007bddc0, nfs::frontend::SetupRimPaint_7bddc0);
NFS_DIAGNOSTIC_CODE(0x007bddc0, nfs::frontend::SetupRimPaint_7bddc0);
