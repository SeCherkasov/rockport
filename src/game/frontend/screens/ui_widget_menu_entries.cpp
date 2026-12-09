#include "game/frontend/screens/uiwidgetmenu.h"

#include "game/memory/runtime_memory.h"
#include "game/memory/scalar_deleting_entry.h"

#include <bit>

#include "core/hook.h"
#include "core/original.h"

namespace nfs::frontend {
int NFS_THISCALL AppendEntry_588570(void* self, void* row, void*) {
    return static_cast<UIWidgetMenu*>(self)->AppendEntry(row);
}

int NFS_THISCALL AppendEntryWithHandle_5886e0(void* self, void* row, void*) {
    return static_cast<UIWidgetMenu*>(self)->AppendEntryWithImage(row);
}

int NFS_THISCALL AppendNumberedRow_588860(void* self, void* row, int) {
    return static_cast<UIWidgetMenu*>(self)->AppendNumberedRow(row);
}

void* NFS_THISCALL Construct_593920(void* self, void* setup) {
    static_cast<::nfs::frontend::UIWidgetMenu*>(self)->Initialize(setup);
    return self;
}

unsigned NFS_THISCALL UIWidgetMenu::DestroyStorage(UIWidgetMenu* menu) {
    return menu->Destroy();
}

UIWidgetMenu* NFS_THISCALL UIWidgetMenu::DeleteStorage(UIWidgetMenu*, unsigned) {
    NFS_DELETE_AFTER_OWNED_DESTRUCTION(&DestroyStorage, &memory::runtime::Release);
}

int NFS_THISCALL Handle_573c60(void* self, unsigned name, int answer) {
    return static_cast<::nfs::frontend::UIWidgetMenu*>(self)->FilterInputResult(name, answer);
}

void* NFS_THISCALL GetCurrentFEString_573cc0(void* self, const char* prefix) {
    return static_cast<::nfs::frontend::UIWidgetMenu*>(self)->FindCurrentString(prefix);
}

void* NFS_THISCALL GetCurrentFEObject_573d80(void* self, const char* prefix) {
    return static_cast<::nfs::frontend::UIWidgetMenu*>(self)->FindCurrentObject(prefix);
}

void NFS_THISCALL Measure_573dd0(void* self) {
    static_cast<::nfs::frontend::UIWidgetMenu*>(self)->SetInitialPositions();
}

}  // namespace nfs::frontend

namespace nfs::sweep22 {
void* NFS_THISCALL HitTest_5882b0(void* self, float x, float y) {
    return static_cast<::nfs::frontend::UIWidgetMenu*>(self)->HitTest(
        std::bit_cast<unsigned>(x), std::bit_cast<unsigned>(y));
}

void NFS_THISCALL ResetPage_588c90(void* self) {
    static_cast<::nfs::frontend::UIWidgetMenu*>(self)->ClearItems();
}

}  // namespace nfs::sweep22

namespace nfs::frontend {
void NFS_THISCALL VisitEntries_588d20(void* self) {
    static_cast<::nfs::frontend::UIWidgetMenu*>(self)->RefreshItems();
}

unsigned NFS_THISCALL PositionOf_588d60(void* self, const void* item) {
    return static_cast<::nfs::frontend::UIWidgetMenu*>(self)->IndexOf(item);
}

void NFS_THISCALL UIWidgetMenu_UpdateCursorPos(void* self) {
    static_cast<::nfs::frontend::UIWidgetMenu*>(self)->UpdateCursorPosition();
}

void NFS_THISCALL SetOption_59bfb0(void* self, void* option) {
    static_cast<::nfs::frontend::UIWidgetMenu*>(self)->SetOption(option);
}

void NFS_THISCALL Reposition_59bff0(void* self) {
    static_cast<::nfs::frontend::UIWidgetMenu*>(self)->Reposition();
}

void NFS_THISCALL Reset_59c0b0(void* self) {
    static_cast<::nfs::frontend::UIWidgetMenu*>(self)->ResetSelection();
}

void NFS_THISCALL AdvanceSelection_59c100(void* self) {
    static_cast<::nfs::frontend::UIWidgetMenu*>(self)->SettleSelection();
}

void NFS_THISCALL UIWidgetMenu_Scroll(void* self, int backward) {
    static_cast<::nfs::frontend::UIWidgetMenu*>(self)->ScrollSelection(backward);
}

void NFS_THISCALL StepCursorPage_5a5a90(void* self, int forward) {
    static_cast<::nfs::frontend::UIWidgetMenu*>(self)->StepSelectionPage(forward);
}

void NFS_THISCALL Scroll_5a5d40(void* self, int steps) {
    static_cast<::nfs::frontend::UIWidgetMenu*>(self)->ScrollWindow(steps);
}

void NFS_THISCALL UIWidgetMenu_ScrollPageBackward(void* self) {
    static_cast<::nfs::frontend::UIWidgetMenu*>(self)->ScrollPageBackward();
}

void NFS_THISCALL UIWidgetMenu_ScrollPageForward(void* self) {
    static_cast<::nfs::frontend::UIWidgetMenu*>(self)->ScrollPageForward();
}

void NFS_THISCALL SelectIndexAndUpdateArrows_5a5ea0(void* self, unsigned index) {
    static_cast<::nfs::frontend::UIWidgetMenu*>(self)->SetInitialOption(index);
}

void NFS_THISCALL MovePointerOverList_5a8db0(void* self) {
    static_cast<::nfs::frontend::UIWidgetMenu*>(self)->MovePointer();
}

void NFS_THISCALL ApplyMove_5a8f60(void* self) {
    static_cast<::nfs::frontend::UIWidgetMenu*>(self)->ApplyPointerMove();
}

void NFS_THISCALL UIWidgetMenu_NotificationMessage(
    void* self, unsigned message, void* payload, unsigned a, unsigned b) {
    static_cast<::nfs::frontend::UIWidgetMenu*>(self)->HandleMessage(message, payload, a, b);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00593920, nfs::frontend::Construct_593920);
NFS_DIAGNOSTIC_CODE(0x00593920, nfs::frontend::Construct_593920);
NFS_BIND_CODE(0x00528e30, nfs::frontend::UIWidgetMenu::DestroyStorage);
NFS_DIAGNOSTIC_CODE(0x00528e30, nfs::frontend::UIWidgetMenu::DestroyStorage);
NFS_BIND_CODE(0x00528ea0, nfs::frontend::UIWidgetMenu::DeleteStorage);
NFS_DIAGNOSTIC_CODE(0x00528ea0, nfs::frontend::UIWidgetMenu::DeleteStorage);
NFS_BIND_CODE(0x00573c60, nfs::frontend::Handle_573c60);
NFS_DIAGNOSTIC_CODE(0x00573c60, nfs::frontend::Handle_573c60);
NFS_BIND_CODE(0x00573cc0, nfs::frontend::GetCurrentFEString_573cc0);
NFS_DIAGNOSTIC_CODE(0x00573cc0, nfs::frontend::GetCurrentFEString_573cc0);
NFS_BIND_CODE(0x00573d80, nfs::frontend::GetCurrentFEObject_573d80);
NFS_DIAGNOSTIC_CODE(0x00573d80, nfs::frontend::GetCurrentFEObject_573d80);
NFS_BIND_CODE(0x00573dd0, nfs::frontend::Measure_573dd0);
NFS_DIAGNOSTIC_CODE(0x00573dd0, nfs::frontend::Measure_573dd0);
NFS_BIND_CODE(0x005882b0, nfs::sweep22::HitTest_5882b0);
NFS_DIAGNOSTIC_CODE(0x005882b0, nfs::sweep22::HitTest_5882b0);
NFS_BIND_CODE(0x00588c90, nfs::sweep22::ResetPage_588c90);
NFS_DIAGNOSTIC_CODE(0x00588c90, nfs::sweep22::ResetPage_588c90);
NFS_BIND_CODE(0x00588d20, nfs::frontend::VisitEntries_588d20);
NFS_DIAGNOSTIC_CODE(0x00588d20, nfs::frontend::VisitEntries_588d20);
NFS_BIND_CODE(0x00588d60, nfs::frontend::PositionOf_588d60);
NFS_DIAGNOSTIC_CODE(0x00588d60, nfs::frontend::PositionOf_588d60);
NFS_BIND_CODE(0x00593b10, nfs::frontend::UIWidgetMenu_UpdateCursorPos);
NFS_DIAGNOSTIC_CODE(0x00593b10, nfs::frontend::UIWidgetMenu_UpdateCursorPos);
NFS_BIND_CODE(0x0059bfb0, nfs::frontend::SetOption_59bfb0);
NFS_DIAGNOSTIC_CODE(0x0059bfb0, nfs::frontend::SetOption_59bfb0);
NFS_BIND_CODE(0x0059bff0, nfs::frontend::Reposition_59bff0);
NFS_DIAGNOSTIC_CODE(0x0059bff0, nfs::frontend::Reposition_59bff0);
NFS_BIND_CODE(0x0059c0b0, nfs::frontend::Reset_59c0b0);
NFS_DIAGNOSTIC_CODE(0x0059c0b0, nfs::frontend::Reset_59c0b0);
NFS_BIND_CODE(0x0059c100, nfs::frontend::AdvanceSelection_59c100);
NFS_DIAGNOSTIC_CODE(0x0059c100, nfs::frontend::AdvanceSelection_59c100);
NFS_BIND_CODE(0x005a58c0, nfs::frontend::UIWidgetMenu_Scroll);
NFS_DIAGNOSTIC_CODE(0x005a58c0, nfs::frontend::UIWidgetMenu_Scroll);
NFS_BIND_CODE(0x005a5a90, nfs::frontend::StepCursorPage_5a5a90);
NFS_DIAGNOSTIC_CODE(0x005a5a90, nfs::frontend::StepCursorPage_5a5a90);
NFS_BIND_CODE(0x005a5d40, nfs::frontend::Scroll_5a5d40);
NFS_DIAGNOSTIC_CODE(0x005a5d40, nfs::frontend::Scroll_5a5d40);
NFS_BIND_CODE(0x005a5e40, nfs::frontend::UIWidgetMenu_ScrollPageBackward);
NFS_DIAGNOSTIC_CODE(0x005a5e40, nfs::frontend::UIWidgetMenu_ScrollPageBackward);
NFS_BIND_CODE(0x005a5e70, nfs::frontend::UIWidgetMenu_ScrollPageForward);
NFS_DIAGNOSTIC_CODE(0x005a5e70, nfs::frontend::UIWidgetMenu_ScrollPageForward);
NFS_BIND_CODE(0x005a5ea0, nfs::frontend::SelectIndexAndUpdateArrows_5a5ea0);
NFS_DIAGNOSTIC_CODE(0x005a5ea0, nfs::frontend::SelectIndexAndUpdateArrows_5a5ea0);
NFS_BIND_CODE(0x005a8db0, nfs::frontend::MovePointerOverList_5a8db0);
NFS_DIAGNOSTIC_CODE(0x005a8db0, nfs::frontend::MovePointerOverList_5a8db0);
NFS_BIND_CODE(0x005a8f60, nfs::frontend::ApplyMove_5a8f60);
NFS_DIAGNOSTIC_CODE(0x005a8f60, nfs::frontend::ApplyMove_5a8f60);
NFS_BIND_CODE(0x005a96c0, nfs::frontend::UIWidgetMenu_NotificationMessage);
NFS_DIAGNOSTIC_CODE(0x005a96c0, nfs::frontend::UIWidgetMenu_NotificationMessage);

NFS_BIND_CODE(0x00588570, nfs::frontend::AppendEntry_588570);
NFS_DIAGNOSTIC_CODE(0x00588570, nfs::frontend::AppendEntry_588570);
NFS_BIND_CODE(0x005886e0, nfs::frontend::AppendEntryWithHandle_5886e0);
NFS_DIAGNOSTIC_CODE(0x005886e0, nfs::frontend::AppendEntryWithHandle_5886e0);
NFS_BIND_CODE(0x00588860, nfs::frontend::AppendNumberedRow_588860);
NFS_DIAGNOSTIC_CODE(0x00588860, nfs::frontend::AppendNumberedRow_588860);
