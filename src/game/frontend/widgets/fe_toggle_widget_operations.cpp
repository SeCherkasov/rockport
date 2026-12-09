#include "game/frontend/widgets/fe_toggle_widget.h"

#include "core/hook.h"

namespace nfs::frontend {

void NFS_THISCALL FEToggleWidget::SetOriginXStorage(
    FEToggleWidget* widget, unsigned valueWord) {
    widget->SetOriginX(valueWord);
}

void NFS_THISCALL FEToggleWidget::SetOriginYStorage(
    FEToggleWidget* widget, unsigned valueWord) {
    widget->SetOriginY(valueWord);
}

void NFS_THISCALL FEToggleWidget::SetOriginStorage(
    FEToggleWidget* widget, const unsigned* pair) {
    widget->SetOrigin(pair);
}

unsigned NFS_THISCALL FEToggleWidget::SetScriptStorage(
    FEToggleWidget* widget, unsigned script) {
    return widget->ApplyScriptWithReply(script);
}

void NFS_THISCALL FEToggleWidget::HideStorage(
    FEToggleWidget* widget) {
    widget->Hide();
}

void NFS_THISCALL FEToggleWidget::ShowStorage(
    FEToggleWidget* widget) {
    widget->Show();
}

unsigned NFS_THISCALL FEToggleWidget::FocusStorage(
    FEToggleWidget* widget, const char* name) {
    return widget->FocusWithReply(name);
}

unsigned NFS_THISCALL FEToggleWidget::UnfocusStorage(
    FEToggleWidget* widget) {
    return widget->UnfocusWithReply();
}

void NFS_THISCALL FEToggleWidget::PositionStorage(
    FEToggleWidget* widget) {
    widget->Position();
}

void NFS_THISCALL FEToggleWidget::ResetStorage(
    FEToggleWidget* widget) {
    widget->Reset();
}

void NFS_THISCALL FEToggleWidget::SetGreyStorage(
    FEToggleWidget* widget) {
    widget->SetGrey();
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00574480, nfs::frontend::FEToggleWidget::SetOriginXStorage);
NFS_DIAGNOSTIC_CODE(0x00574480, nfs::frontend::FEToggleWidget::SetOriginXStorage);
NFS_BIND_CODE(0x005744e0, nfs::frontend::FEToggleWidget::SetOriginYStorage);
NFS_DIAGNOSTIC_CODE(0x005744e0, nfs::frontend::FEToggleWidget::SetOriginYStorage);
NFS_BIND_CODE(0x00574540, nfs::frontend::FEToggleWidget::CheckMouse);
NFS_DIAGNOSTIC_CODE(0x00574540, nfs::frontend::FEToggleWidget::CheckMouse);
NFS_BIND_CODE(0x00574550, nfs::frontend::FEToggleWidget::SetScriptStorage);
NFS_DIAGNOSTIC_CODE(0x00574550, nfs::frontend::FEToggleWidget::SetScriptStorage);
NFS_BIND_CODE(0x005745b0, nfs::frontend::FEToggleWidget::HideStorage);
NFS_DIAGNOSTIC_CODE(0x005745b0, nfs::frontend::FEToggleWidget::HideStorage);
NFS_BIND_CODE(0x005745f0, nfs::frontend::FEToggleWidget::ShowStorage);
NFS_DIAGNOSTIC_CODE(0x005745f0, nfs::frontend::FEToggleWidget::ShowStorage);
NFS_BIND_CODE(0x00574630, nfs::frontend::FEToggleWidget::FocusStorage);
NFS_DIAGNOSTIC_CODE(0x00574630, nfs::frontend::FEToggleWidget::FocusStorage);
NFS_BIND_CODE(0x00574660, nfs::frontend::FEToggleWidget::UnfocusStorage);
NFS_DIAGNOSTIC_CODE(0x00574660, nfs::frontend::FEToggleWidget::UnfocusStorage);
NFS_BIND_CODE(0x00574670, nfs::frontend::FEToggleWidget::Notify);
NFS_DIAGNOSTIC_CODE(0x00574670, nfs::frontend::FEToggleWidget::Notify);
NFS_BIND_CODE(0x00589390, nfs::frontend::FEToggleWidget::PositionStorage);
NFS_DIAGNOSTIC_CODE(0x00589390, nfs::frontend::FEToggleWidget::PositionStorage);
NFS_BIND_CODE(0x00589410, nfs::frontend::FEToggleWidget::ResetStorage);
NFS_DIAGNOSTIC_CODE(0x00589410, nfs::frontend::FEToggleWidget::ResetStorage);
NFS_BIND_CODE(0x00589440, nfs::frontend::FEToggleWidget::SetGreyStorage);
NFS_DIAGNOSTIC_CODE(0x00589440, nfs::frontend::FEToggleWidget::SetGreyStorage);
NFS_BIND_CODE(0x0051a6c0, nfs::frontend::FEToggleWidget::SetOriginStorage);
NFS_DIAGNOSTIC_CODE(0x0051a6c0, nfs::frontend::FEToggleWidget::SetOriginStorage);
NFS_BIND_CODE(0x0051f0c0, nfs::frontend::FEToggleWidget::SetOriginStorage);
NFS_DIAGNOSTIC_CODE(0x0051f0c0, nfs::frontend::FEToggleWidget::SetOriginStorage);
