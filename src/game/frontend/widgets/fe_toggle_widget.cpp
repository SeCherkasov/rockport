#include "game/frontend/widgets/fe_toggle_widget.h"

#include "core/original.h"
#include "core/hook.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::frontend {

void FEToggleWidget::Initialize(unsigned char flag) {
    auto* const fields = static_cast<volatile FEToggleWidget*>(this);
    fields->originXWord = 0;
    fields->originYWord = 0;
    fields->spanXWord = 0;
    fields->spanYWord = 0;
    fields->insetXWord = 0xc38a0000u;
    fields->insetYWord = 0xc1200000u;
    fields->frame = nullptr;
    fields->stateFlag = flag;
    fields->unk_29 = 0;
    fields->accepted = 0;
    fields->primaryElement = nullptr;
    fields->secondaryElement = nullptr;
    fields->unk_34 = 0;
    fields->primaryHeightWord = 0;
    fields->trackWidthWord = 0;
    fields->unk_40 = 0;
    fields->trackXWord = 0;
    fields->trackYWord = 0;
    fields->table = NFS_AT(rdata_008A139C, 0x70);
    fields->firstEndCap = nullptr;
    fields->secondEndCap = nullptr;
    fields->activeScript = 0x7ab5521au;
    fields->greyScript = 0x36819d93u;
}

void FEToggleWidget::Destroy() {
    static_cast<volatile FEToggleWidget*>(this)->table = NFS_AT(rdata_0089B890);
}

FEToggleWidget* FEToggleWidget::Delete(const volatile unsigned char* flags) {
    Destroy();
    if ((*flags & 1u) != 0) {
        ::nfs::memory::runtime::Release(this);
    }
    return this;
}

FEToggleWidget* NFS_THISCALL FEToggleWidget::InitializeStorage(
    FEToggleWidget* widget, unsigned char flag) {
    // Capture native S4 before initialization can overwrite aliased storage.
    const volatile unsigned char capturedFlag = flag;
    widget->Initialize(capturedFlag);
    return widget;
}

void NFS_THISCALL FEToggleWidget::DestroyStorage(FEToggleWidget* widget) {
    widget->Destroy();
}

// Native589378 reads the original incoming S4 byte after the table store.
FEToggleWidget* NFS_THISCALL FEToggleWidget::DeleteStorage(
    FEToggleWidget* widget, unsigned flags) {
    return widget->Delete(reinterpret_cast<const volatile unsigned char*>(&flags));
}

void FEToggleWidget::CheckMouse(unsigned, unsigned, unsigned) {}

void FEToggleWidget::Notify(unsigned) {}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00589300, nfs::frontend::FEToggleWidget::InitializeStorage);
NFS_DIAGNOSTIC_CODE(0x00589300, nfs::frontend::FEToggleWidget::InitializeStorage);
NFS_BIND_CODE(0x0051a4b0, nfs::frontend::FEToggleWidget::DestroyStorage);
NFS_DIAGNOSTIC_CODE(0x0051a4b0, nfs::frontend::FEToggleWidget::DestroyStorage);
NFS_BIND_CODE(0x00589370, nfs::frontend::FEToggleWidget::DeleteStorage);
NFS_DIAGNOSTIC_CODE(0x00589370, nfs::frontend::FEToggleWidget::DeleteStorage);
