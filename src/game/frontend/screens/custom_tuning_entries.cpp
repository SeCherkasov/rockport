#include "game/frontend/screens/customtuningscreen.h"
#include "game/frontend/screens/screen_lifetime_entry.h"

#include "core/hook.h"
#include "core/original.h"

namespace nfs::frontend {
unsigned NFS_THISCALL Post_575f70(void* self, unsigned code) {
    return static_cast<CustomTuningScreen*>(self)->ApplyPresetScript(code);
}

unsigned NFS_STDCALL Code_575fd0(unsigned index, unsigned char flag) {
    return CustomTuningScreen::SliderKey(index, flag);
}

unsigned NFS_STDCALL Code_576050(
    unsigned index, unsigned char row, unsigned char flag) {
    return CustomTuningScreen::SliderRowKey(index, row, flag);
}

void NFS_THISCALL CustomTuningScreen_StoreSettings(void* self) {
    static_cast<CustomTuningScreen*>(self)->StoreSettings();
}

bool NFS_THISCALL CustomTuningScreen_SettingsDidNotChange(void* self) {
    return static_cast<CustomTuningScreen*>(self)->SettingsDidNotChange();
}

void NFS_THISCALL Close_589fc0(void* self) {
    static_cast<CustomTuningScreen*>(self)->CloseHelp();
}

void NFS_THISCALL Cycle_593ed0(void* self, int direction) {
    static_cast<CustomTuningScreen*>(self)->StepPreset(direction);
}

bool CustomTuningScreen_IsTuningAvailable(
    void* table, void* record, unsigned which) {
    return CustomTuningScreen::IsTuningAvailable(table, record, which);
}

void NFS_THISCALL CustomTuningScreen_AddTuningSlider(
    void* self, void* table, void* record, unsigned index, unsigned flag) {
    static_cast<CustomTuningScreen*>(self)->AddTuningSlider(
        table, record, index, flag);
}

void NFS_THISCALL Setup_5a6060(void* self) {
    static_cast<CustomTuningScreen*>(self)->Setup();
}

void* NFS_THISCALL Construct_5a8fe0(void* self, void* setup) {
    static_cast<CustomTuningScreen*>(self)->Initialize(setup);
    return self;
}

void NFS_THISCALL Destroy_5a90d0(void* self) {
    static_cast<CustomTuningScreen*>(self)->Destroy();
}

void NFS_THISCALL Notify_5a9910(
    void* self, unsigned message, unsigned a, unsigned b, unsigned c) {
    static_cast<CustomTuningScreen*>(self)->HandleMessage(message, a, b, c);
}
}  // namespace nfs::frontend

namespace nfs::sweep22 {
void NFS_THISCALL SpreadRow_589f10(void* self) {
    static_cast<::nfs::frontend::CustomTuningScreen*>(self)->UpdateSliders();
}
}  // namespace nfs::sweep22

NFS_BIND_CODE(0x00575f70, nfs::frontend::Post_575f70);
NFS_DIAGNOSTIC_CODE(0x00575f70, nfs::frontend::Post_575f70);
NFS_BIND_CODE(0x00575fd0, nfs::frontend::Code_575fd0);
NFS_DIAGNOSTIC_CODE(0x00575fd0, nfs::frontend::Code_575fd0);
NFS_BIND_CODE(0x00576050, nfs::frontend::Code_576050);
NFS_DIAGNOSTIC_CODE(0x00576050, nfs::frontend::Code_576050);
NFS_BIND_CODE(0x00576170, nfs::frontend::CustomTuningScreen_StoreSettings);
NFS_DIAGNOSTIC_CODE(0x00576170, nfs::frontend::CustomTuningScreen_StoreSettings);
NFS_BIND_CODE(0x005762c0, nfs::frontend::CustomTuningScreen_SettingsDidNotChange);
NFS_DIAGNOSTIC_CODE(0x005762c0, nfs::frontend::CustomTuningScreen_SettingsDidNotChange);
NFS_BIND_CODE(0x00589f10, nfs::sweep22::SpreadRow_589f10);
NFS_DIAGNOSTIC_CODE(0x00589f10, nfs::sweep22::SpreadRow_589f10);
NFS_BIND_CODE(0x00589fc0, nfs::frontend::Close_589fc0);
NFS_DIAGNOSTIC_CODE(0x00589fc0, nfs::frontend::Close_589fc0);
NFS_BIND_CODE(0x00593ed0, nfs::frontend::Cycle_593ed0);
NFS_DIAGNOSTIC_CODE(0x00593ed0, nfs::frontend::Cycle_593ed0);
NFS_BIND_CODE(0x00593f20, nfs::frontend::CustomTuningScreen_IsTuningAvailable);
NFS_DIAGNOSTIC_CODE(0x00593f20, nfs::frontend::CustomTuningScreen_IsTuningAvailable);
NFS_BIND_CODE(0x00594090, nfs::frontend::CustomTuningScreen_AddTuningSlider);
NFS_DIAGNOSTIC_CODE(0x00594090, nfs::frontend::CustomTuningScreen_AddTuningSlider);
NFS_BIND_CODE(0x005a6060, nfs::frontend::Setup_5a6060);
NFS_DIAGNOSTIC_CODE(0x005a6060, nfs::frontend::Setup_5a6060);
NFS_BIND_CODE(0x005a8fe0, nfs::frontend::Construct_5a8fe0);
NFS_DIAGNOSTIC_CODE(0x005a8fe0, nfs::frontend::Construct_5a8fe0);
NFS_BIND_CODE(0x005a90b0, nfs::frontend::DeleteAfterScreenDestruction<nfs::frontend::CustomTuningScreen, &nfs::frontend::Destroy_5a90d0>);
NFS_DIAGNOSTIC_CODE(0x005a90b0, nfs::frontend::DeleteAfterScreenDestruction<nfs::frontend::CustomTuningScreen, &nfs::frontend::Destroy_5a90d0>);
NFS_BIND_CODE(0x005a90d0, nfs::frontend::Destroy_5a90d0);
NFS_DIAGNOSTIC_CODE(0x005a90d0, nfs::frontend::Destroy_5a90d0);
NFS_BIND_CODE(0x005a9910, nfs::frontend::Notify_5a9910);
NFS_DIAGNOSTIC_CODE(0x005a9910, nfs::frontend::Notify_5a9910);
NFS_BIND_CODE(0x005a9600, nfs::frontend::CustomTuningScreen::Create);
NFS_DIAGNOSTIC_CODE(0x005a9600, nfs::frontend::CustomTuningScreen::Create);
