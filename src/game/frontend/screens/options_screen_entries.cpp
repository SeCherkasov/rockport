#include "game/frontend/screens/uioptionsscreen.h"
#include "game/frontend/screens/screen_lifetime_entry.h"

#include "core/hook.h"
#include "core/original.h"

namespace nfs::sweep48 {
void* NFS_THISCALL ConstructScreen_54fd60(void* self, void* argument) {
    static_cast<::nfs::frontend::UIOptionsScreen*>(self)->Initialize(argument);
    return self;
}

}  // namespace nfs::sweep48

namespace nfs::frontend {
void NFS_THISCALL Destroy_529280(void* self) {
    static_cast<::nfs::frontend::UIOptionsScreen*>(self)->Destroy();
}

}  // namespace nfs::frontend

namespace nfs::frontend {
void* CreateScreen_570a80(void* argument) {
    return ::nfs::frontend::UIOptionsScreen::Create(argument);
}

void NFS_THISCALL HandleDialogMessage_545750(
    void* self, unsigned message, void* second, void* third, void* fourth) {
    static_cast<::nfs::frontend::UIOptionsScreen*>(self)->HandleMessage(
        message, second, third, fourth);
}

void NFS_THISCALL Rebuild_545c50(void* self) {
    static_cast<::nfs::frontend::UIOptionsScreen*>(self)->Rebuild();
}

void NFS_THISCALL BuildTuningRows_529310(void* self) {
    static_cast<::nfs::frontend::UIOptionsScreen*>(self)->BuildTuningPage();
}

void NFS_THISCALL BuildWidgetRows_5295f0(void* self) {
    static_cast<::nfs::frontend::UIOptionsScreen*>(self)->BuildDisplayPage();
}

void NFS_THISCALL BuildControlRows_529c10(void* self) {
    static_cast<::nfs::frontend::UIOptionsScreen*>(self)->BuildControlPage();
}

void NFS_THISCALL UIOptionsScreen_SetupPlayer(void* self) {
    static_cast<::nfs::frontend::UIOptionsScreen*>(self)->BuildPlayerPage();
}

void NFS_THISCALL Setup_52a290(void* self) {
    static_cast<::nfs::frontend::UIOptionsScreen*>(self)->BuildOnlinePage();
}

bool NFS_THISCALL Matches_510360(void* self) {
    return static_cast<::nfs::frontend::UIOptionsScreen*>(self)->SettingsMatch();
}

void NFS_THISCALL CopySelected_510450(void* self) {
    static_cast<::nfs::frontend::UIOptionsScreen*>(self)->RestoreSettings();
}

void NFS_THISCALL DispatchStateAndNotifyRing_51d170(void* self) {
    static_cast<::nfs::frontend::UIOptionsScreen*>(self)->RestoreDefaults();
}

unsigned NFS_THISCALL Commit_510300(void* self) {
    return static_cast<::nfs::frontend::UIOptionsScreen*>(self)
        ->CommitDisplaySettingsRegisters();
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0054fd60, nfs::sweep48::ConstructScreen_54fd60);
NFS_DIAGNOSTIC_CODE(0x0054fd60, nfs::sweep48::ConstructScreen_54fd60);
NFS_BIND_CODE(0x00529280, nfs::frontend::Destroy_529280);
NFS_DIAGNOSTIC_CODE(0x00529280, nfs::frontend::Destroy_529280);
NFS_BIND_CODE(0x00545730, nfs::frontend::DeleteAfterScreenDestruction<nfs::frontend::UIOptionsScreen, &nfs::frontend::Destroy_529280>);
NFS_DIAGNOSTIC_CODE(0x00545730, nfs::frontend::DeleteAfterScreenDestruction<nfs::frontend::UIOptionsScreen, &nfs::frontend::Destroy_529280>);
NFS_BIND_CODE(0x00570a80, nfs::frontend::CreateScreen_570a80);
NFS_DIAGNOSTIC_CODE(0x00570a80, nfs::frontend::CreateScreen_570a80);
NFS_BIND_CODE(0x00545750, nfs::frontend::HandleDialogMessage_545750);
NFS_DIAGNOSTIC_CODE(0x00545750, nfs::frontend::HandleDialogMessage_545750);
NFS_BIND_CODE(0x00545c50, nfs::frontend::Rebuild_545c50);
NFS_DIAGNOSTIC_CODE(0x00545c50, nfs::frontend::Rebuild_545c50);
NFS_BIND_CODE(0x00529310, nfs::frontend::BuildTuningRows_529310);
NFS_DIAGNOSTIC_CODE(0x00529310, nfs::frontend::BuildTuningRows_529310);
NFS_BIND_CODE(0x005295f0, nfs::frontend::BuildWidgetRows_5295f0);
NFS_DIAGNOSTIC_CODE(0x005295f0, nfs::frontend::BuildWidgetRows_5295f0);
NFS_BIND_CODE(0x00529c10, nfs::frontend::BuildControlRows_529c10);
NFS_DIAGNOSTIC_CODE(0x00529c10, nfs::frontend::BuildControlRows_529c10);
NFS_BIND_CODE(0x00529f10, nfs::frontend::UIOptionsScreen_SetupPlayer);
NFS_DIAGNOSTIC_CODE(0x00529f10, nfs::frontend::UIOptionsScreen_SetupPlayer);
NFS_BIND_CODE(0x0052a290, nfs::frontend::Setup_52a290);
NFS_DIAGNOSTIC_CODE(0x0052a290, nfs::frontend::Setup_52a290);
NFS_BIND_CODE(0x00510360, nfs::frontend::Matches_510360);
NFS_DIAGNOSTIC_CODE(0x00510360, nfs::frontend::Matches_510360);
NFS_BIND_CODE(0x00510450, nfs::frontend::CopySelected_510450);
NFS_DIAGNOSTIC_CODE(0x00510450, nfs::frontend::CopySelected_510450);
NFS_BIND_CODE(0x0051d170, nfs::frontend::DispatchStateAndNotifyRing_51d170);
NFS_DIAGNOSTIC_CODE(0x0051d170, nfs::frontend::DispatchStateAndNotifyRing_51d170);
NFS_BIND_CODE(0x00510300, nfs::frontend::Commit_510300);
NFS_DIAGNOSTIC_CODE(0x00510300, nfs::frontend::Commit_510300);
