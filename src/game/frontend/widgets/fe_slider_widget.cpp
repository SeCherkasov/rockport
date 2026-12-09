#include "game/frontend/widgets/fe_slider_widget.h"
#include "game/frontend/widgets/fe_toggle_widget.h"

#include "core/original.h"
#include "core/hook.h"
#include "game/memory/scalar_deleting_storage.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::str {
unsigned HashUpperUnsigned(const char* text);
}  // namespace nfs::str

namespace nfs::frontend {

void FESliderWidget::Initialize(unsigned flagWord) {
    reinterpret_cast<FEToggleWidget*>(this)->Initialize(
        static_cast<unsigned char>(flagWord));
    volatile FESliderWidget* const fields = this;
    fields->table = NFS_AT(rdata_008A1490);
    control.ClearState();
    control.Destroy();
    // The constructor transports 9.5f as a word without an x87 load.
    using RawWord __attribute__((may_alias)) = unsigned;
    *reinterpret_cast<volatile RawWord*>(&fields->placementOffset) = 0x41180000u;
}

void FESliderWidget::Destroy() {
    volatile FESliderWidget* const fields = this;
    control.Destroy();
    fields->table = NFS_AT(rdata_0089B890);
}

FESliderWidget* FESliderWidget::Delete(const volatile unsigned char* flags) {
    Destroy();
    if ((*flags & 1u) != 0) {
        ::nfs::memory::runtime::Release(this);
    }
    return this;
}

void FESliderWidget::PrepareScript() {
    const unsigned key = ::nfs::str::HashUpperUnsigned(
        reinterpret_cast<const char*>(NFS_AT_INT(rdata_008A0BAC, 4)));
    volatile FESliderWidget* const fields = this;
    fields->scriptKey = key;
    fields->dirty = 0;
    reinterpret_cast<FEToggleWidget*>(this)->SetScript(key);
}

void FESliderWidget::MarkDirty() {
    static_cast<volatile FESliderWidget*>(this)->dirty = 1;
}

// 589540 captures the incoming DWORD before any object stores.
FESliderWidget* NFS_THISCALL FESliderWidget::InitializeStorage(
    FESliderWidget* widget, unsigned flagWord) {
    const volatile unsigned capturedFlag = flagWord;
    widget->Initialize(capturedFlag);
    return widget;
}

void NFS_THISCALL FESliderWidget::DestroyStorage(
    FESliderWidget* widget) {
    widget->Destroy();
}

// 5895B8 tests the original incoming S4 byte after destruction.
FESliderWidget* NFS_THISCALL FESliderWidget::DeleteStorage(
    FESliderWidget* widget, unsigned flags) {
    return widget->Delete(reinterpret_cast<const volatile unsigned char*>(&flags));
}

void NFS_THISCALL FESliderWidget::PrepareScriptStorage(
    FESliderWidget* widget) {
    widget->PrepareScript();
}

void NFS_THISCALL FESliderWidget::PositionStorage(
    FESliderWidget* widget) {
    widget->Position();
}

void NFS_THISCALL FESliderWidget::HideStorage(
    FESliderWidget* widget) {
    widget->Hide();
}

void NFS_THISCALL FESliderWidget::ShowStorage(
    FESliderWidget* widget) {
    widget->Show();
}

void NFS_THISCALL FESliderWidget::MarkDirtyStorage(
    FESliderWidget* widget) {
    widget->MarkDirty();
}

void NFS_THISCALL FESliderWidget::FocusStorage(
    FESliderWidget* widget, const char* package) {
    widget->Focus(package);
}

void NFS_THISCALL FESliderWidget::PlayScriptStorage(
    FESliderWidget* widget) {
    widget->PlayScript();
}

void NFS_THISCALL FESliderWidget::AcceptIfMatchedStorage(
    FESliderWidget* widget, void* subject) {
    widget->AcceptIfMatched(subject);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00589540, nfs::frontend::FESliderWidget::InitializeStorage);
NFS_DIAGNOSTIC_CODE(0x00589540, nfs::frontend::FESliderWidget::InitializeStorage);
NFS_BIND_CODE(0x0051a4c0, nfs::frontend::FESliderWidget::DestroyStorage);
NFS_DIAGNOSTIC_CODE(0x0051a4c0, nfs::frontend::FESliderWidget::DestroyStorage);
NFS_BIND_CODE(0x005895b0, nfs::frontend::FESliderWidget::DeleteStorage);
NFS_DIAGNOSTIC_CODE(0x005895b0, nfs::frontend::FESliderWidget::DeleteStorage);
NFS_BIND_CODE(0x005895d0, nfs::frontend::FESliderWidget::PrepareScriptStorage);
NFS_DIAGNOSTIC_CODE(0x005895d0, nfs::frontend::FESliderWidget::PrepareScriptStorage);
NFS_BIND_CODE(0x00574950, nfs::frontend::FESliderWidget::PositionStorage);
NFS_DIAGNOSTIC_CODE(0x00574950, nfs::frontend::FESliderWidget::PositionStorage);
NFS_BIND_CODE(0x00574aa0, nfs::frontend::FESliderWidget::HideStorage);
NFS_DIAGNOSTIC_CODE(0x00574aa0, nfs::frontend::FESliderWidget::HideStorage);
NFS_BIND_CODE(0x00574ae0, nfs::frontend::FESliderWidget::ShowStorage);
NFS_DIAGNOSTIC_CODE(0x00574ae0, nfs::frontend::FESliderWidget::ShowStorage);
NFS_BIND_CODE(0x00574b20, nfs::frontend::FESliderWidget::MarkDirtyStorage);
NFS_DIAGNOSTIC_CODE(0x00574b20, nfs::frontend::FESliderWidget::MarkDirtyStorage);
NFS_BIND_CODE(0x00574b30, nfs::frontend::FESliderWidget::FocusStorage);
NFS_DIAGNOSTIC_CODE(0x00574b30, nfs::frontend::FESliderWidget::FocusStorage);
NFS_BIND_CODE(0x00574b80, nfs::frontend::FESliderWidget::PlayScriptStorage);
NFS_DIAGNOSTIC_CODE(0x00574b80, nfs::frontend::FESliderWidget::PlayScriptStorage);
NFS_BIND_CODE(0x00574bc0, nfs::frontend::FESliderWidget::AcceptIfMatchedStorage);
NFS_DIAGNOSTIC_CODE(0x00574bc0, nfs::frontend::FESliderWidget::AcceptIfMatchedStorage);

namespace nfs::frontend {
namespace {

// The native base destructor leaves EAX, EDX and flags unchanged. Each entry
// retains its own identity because the original tables and EH can call it.
template <unsigned EntryAddress>
__attribute__((naked, noipa))
void NFS_THISCALL RestoreSliderWidgetDispatch(FESliderWidget*) {
    asm volatile("movl $%c[controlTable],%c[control](%%ecx)\n\t"
                 "movl $%c[widgetTable],%c[dispatch](%%ecx)\n\tret"
                 :
                 : [controlTable] "i"(NFS_AT(rdata_0089B070)),
                   [control] "i"(offsetof(FESliderWidget, control) +
                                 offsetof(SliderControl, table)),
                   [widgetTable] "i"(NFS_AT(rdata_0089B890)),
                   [dispatch] "i"(offsetof(FESliderWidget, table))
                 : "memory");
}

}  // namespace
}  // namespace nfs::frontend

NFS_BIND_CODE(0x005282d0, nfs::frontend::RestoreSliderWidgetDispatch<0x005282d0>);
NFS_DIAGNOSTIC_CODE(0x005282d0, nfs::frontend::RestoreSliderWidgetDispatch<0x005282d0>);
NFS_BIND_CODE(0x005282b0, nfs::memory::DeleteOwnedStorage<0x005282b0, &nfs::frontend::RestoreSliderWidgetDispatch<0x005282d0>>);
NFS_DIAGNOSTIC_CODE(0x005282b0, nfs::memory::DeleteOwnedStorage<0x005282b0, &nfs::frontend::RestoreSliderWidgetDispatch<0x005282d0>>);
NFS_BIND_CODE(0x00528360, nfs::frontend::RestoreSliderWidgetDispatch<0x00528360>);
NFS_DIAGNOSTIC_CODE(0x00528360, nfs::frontend::RestoreSliderWidgetDispatch<0x00528360>);
NFS_BIND_CODE(0x00528340, nfs::memory::DeleteOwnedStorage<0x00528340, &nfs::frontend::RestoreSliderWidgetDispatch<0x00528360>>);
NFS_DIAGNOSTIC_CODE(0x00528340, nfs::memory::DeleteOwnedStorage<0x00528340, &nfs::frontend::RestoreSliderWidgetDispatch<0x00528360>>);
NFS_BIND_CODE(0x00528390, nfs::frontend::RestoreSliderWidgetDispatch<0x00528390>);
NFS_DIAGNOSTIC_CODE(0x00528390, nfs::frontend::RestoreSliderWidgetDispatch<0x00528390>);
NFS_BIND_CODE(0x00528370, nfs::memory::DeleteOwnedStorage<0x00528370, &nfs::frontend::RestoreSliderWidgetDispatch<0x00528390>>);
NFS_DIAGNOSTIC_CODE(0x00528370, nfs::memory::DeleteOwnedStorage<0x00528370, &nfs::frontend::RestoreSliderWidgetDispatch<0x00528390>>);
NFS_BIND_CODE(0x005283c0, nfs::frontend::RestoreSliderWidgetDispatch<0x005283c0>);
NFS_DIAGNOSTIC_CODE(0x005283c0, nfs::frontend::RestoreSliderWidgetDispatch<0x005283c0>);
NFS_BIND_CODE(0x005283a0, nfs::memory::DeleteOwnedStorage<0x005283a0, &nfs::frontend::RestoreSliderWidgetDispatch<0x005283c0>>);
NFS_DIAGNOSTIC_CODE(0x005283a0, nfs::memory::DeleteOwnedStorage<0x005283a0, &nfs::frontend::RestoreSliderWidgetDispatch<0x005283c0>>);
NFS_BIND_CODE(0x005283f0, nfs::frontend::RestoreSliderWidgetDispatch<0x005283f0>);
NFS_DIAGNOSTIC_CODE(0x005283f0, nfs::frontend::RestoreSliderWidgetDispatch<0x005283f0>);
NFS_BIND_CODE(0x005283d0, nfs::memory::DeleteOwnedStorage<0x005283d0, &nfs::frontend::RestoreSliderWidgetDispatch<0x005283f0>>);
NFS_DIAGNOSTIC_CODE(0x005283d0, nfs::memory::DeleteOwnedStorage<0x005283d0, &nfs::frontend::RestoreSliderWidgetDispatch<0x005283f0>>);
NFS_BIND_CODE(0x00528480, nfs::frontend::RestoreSliderWidgetDispatch<0x00528480>);
NFS_DIAGNOSTIC_CODE(0x00528480, nfs::frontend::RestoreSliderWidgetDispatch<0x00528480>);
NFS_BIND_CODE(0x00528460, nfs::memory::DeleteOwnedStorage<0x00528460, &nfs::frontend::RestoreSliderWidgetDispatch<0x00528480>>);
NFS_DIAGNOSTIC_CODE(0x00528460, nfs::memory::DeleteOwnedStorage<0x00528460, &nfs::frontend::RestoreSliderWidgetDispatch<0x00528480>>);
NFS_BIND_CODE(0x005284b0, nfs::frontend::RestoreSliderWidgetDispatch<0x005284b0>);
NFS_DIAGNOSTIC_CODE(0x005284b0, nfs::frontend::RestoreSliderWidgetDispatch<0x005284b0>);
NFS_BIND_CODE(0x00528490, nfs::memory::DeleteOwnedStorage<0x00528490, &nfs::frontend::RestoreSliderWidgetDispatch<0x005284b0>>);
NFS_DIAGNOSTIC_CODE(0x00528490, nfs::memory::DeleteOwnedStorage<0x00528490, &nfs::frontend::RestoreSliderWidgetDispatch<0x005284b0>>);
NFS_BIND_CODE(0x00528540, nfs::frontend::RestoreSliderWidgetDispatch<0x00528540>);
NFS_DIAGNOSTIC_CODE(0x00528540, nfs::frontend::RestoreSliderWidgetDispatch<0x00528540>);
NFS_BIND_CODE(0x00528520, nfs::memory::DeleteOwnedStorage<0x00528520, &nfs::frontend::RestoreSliderWidgetDispatch<0x00528540>>);
NFS_DIAGNOSTIC_CODE(0x00528520, nfs::memory::DeleteOwnedStorage<0x00528520, &nfs::frontend::RestoreSliderWidgetDispatch<0x00528540>>);
NFS_BIND_CODE(0x00528570, nfs::frontend::RestoreSliderWidgetDispatch<0x00528570>);
NFS_DIAGNOSTIC_CODE(0x00528570, nfs::frontend::RestoreSliderWidgetDispatch<0x00528570>);
NFS_BIND_CODE(0x00528550, nfs::memory::DeleteOwnedStorage<0x00528550, &nfs::frontend::RestoreSliderWidgetDispatch<0x00528570>>);
NFS_DIAGNOSTIC_CODE(0x00528550, nfs::memory::DeleteOwnedStorage<0x00528550, &nfs::frontend::RestoreSliderWidgetDispatch<0x00528570>>);
NFS_BIND_CODE(0x005285a0, nfs::frontend::RestoreSliderWidgetDispatch<0x005285a0>);
NFS_DIAGNOSTIC_CODE(0x005285a0, nfs::frontend::RestoreSliderWidgetDispatch<0x005285a0>);
NFS_BIND_CODE(0x00528580, nfs::memory::DeleteOwnedStorage<0x00528580, &nfs::frontend::RestoreSliderWidgetDispatch<0x005285a0>>);
NFS_DIAGNOSTIC_CODE(0x00528580, nfs::memory::DeleteOwnedStorage<0x00528580, &nfs::frontend::RestoreSliderWidgetDispatch<0x005285a0>>);
NFS_BIND_CODE(0x00528630, nfs::frontend::RestoreSliderWidgetDispatch<0x00528630>);
NFS_DIAGNOSTIC_CODE(0x00528630, nfs::frontend::RestoreSliderWidgetDispatch<0x00528630>);
NFS_BIND_CODE(0x00528610, nfs::memory::DeleteOwnedStorage<0x00528610, &nfs::frontend::RestoreSliderWidgetDispatch<0x00528630>>);
NFS_DIAGNOSTIC_CODE(0x00528610, nfs::memory::DeleteOwnedStorage<0x00528610, &nfs::frontend::RestoreSliderWidgetDispatch<0x00528630>>);
NFS_BIND_CODE(0x005286c0, nfs::frontend::RestoreSliderWidgetDispatch<0x005286c0>);
NFS_DIAGNOSTIC_CODE(0x005286c0, nfs::frontend::RestoreSliderWidgetDispatch<0x005286c0>);
NFS_BIND_CODE(0x005286a0, nfs::memory::DeleteOwnedStorage<0x005286a0, &nfs::frontend::RestoreSliderWidgetDispatch<0x005286c0>>);
NFS_DIAGNOSTIC_CODE(0x005286a0, nfs::memory::DeleteOwnedStorage<0x005286a0, &nfs::frontend::RestoreSliderWidgetDispatch<0x005286c0>>);
