#include "game/frontend/widgets/ui_widget_menu_item.h"

#include "core/hook.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::frontend {
void ClearSubtree(void*);
void MarkSubtree(void*);

UIWidgetMenuItem* UIWidgetMenuItem::Initialize(unsigned char flag) {
    const unsigned char capturedFlag = *reinterpret_cast<const volatile unsigned char*>(&flag);
    auto* const fields = static_cast<volatile UIWidgetMenuItem*>(this);
    fields->xWord = 0;
    fields->yWord = 0;
    fields->dataInsetWord = 0;
    fields->unk_18 = 0;
    fields->backingOffsetXWord = 0xc38a0000u;
    fields->backingOffsetYWord = 0xc1200000u;
    fields->backing = nullptr;
    fields->enabled = capturedFlag;
    fields->unk_29 = 0;
    fields->unk_2a = 0;
    fields->table = NFS_AT(rdata_008A139C, 0x38);
    fields->name = nullptr;
    fields->data = nullptr;
    fields->nameWidthWord = 0;
    fields->nameHeightWord = 0;
    fields->dataWidthWord = 0;
    fields->dataHeightWord = 0;
    fields->dataOriginXWord = 0;
    fields->dataOriginYWord = 0;
    return this;
}

void UIWidgetMenuItem::Destroy() {
    static_cast<volatile UIWidgetMenuItem*>(this)->table = NFS_AT(rdata_0089B890);
}

UIWidgetMenuItem* UIWidgetMenuItem::Delete(const unsigned& flags) {
    Destroy();
    if ((*reinterpret_cast<const volatile unsigned char*>(&flags) & 1u) != 0)
        memory::runtime::Release(this);
    return this;
}

void UIWidgetMenuItem::Show() {
    auto* const fields = static_cast<volatile UIWidgetMenuItem*>(this);
    ClearSubtree(fields->name);
    ClearSubtree(fields->data);
    void* const currentBacking = fields->backing;
    if (currentBacking != nullptr) ClearSubtree(currentBacking);
}

void UIWidgetMenuItem::Hide() {
    auto* const fields = static_cast<volatile UIWidgetMenuItem*>(this);
    MarkSubtree(fields->name);
    MarkSubtree(fields->data);
    void* const currentBacking = fields->backing;
    if (currentBacking != nullptr) MarkSubtree(currentBacking);
}

UIWidgetMenuItem* NFS_THISCALL UIWidgetMenuItem::InitializeStorage(
    UIWidgetMenuItem* item, unsigned char flag) {
    // Native reads S4 before any potentially aliased object stores.
    const unsigned char capturedFlag = *reinterpret_cast<const volatile unsigned char*>(&flag);
    return item->Initialize(capturedFlag);
}

void NFS_THISCALL UIWidgetMenuItem::DestroyStorage(UIWidgetMenuItem* item) {
    item->Destroy();
}

UIWidgetMenuItem* NFS_THISCALL UIWidgetMenuItem::DeleteStorage(
    UIWidgetMenuItem* item, unsigned flags) {
    // Borrow the native S4 cell; Delete reads its byte after Destroy.
    return item->Delete(flags);
}

void NFS_THISCALL UIWidgetMenuItem::ShowStorage(UIWidgetMenuItem* item) {
    item->Show();
}

void NFS_THISCALL UIWidgetMenuItem::HideStorage(UIWidgetMenuItem* item) {
    item->Hide();
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x00589150, nfs::frontend::UIWidgetMenuItem::InitializeStorage);
NFS_DIAGNOSTIC_CODE(0x00589150, nfs::frontend::UIWidgetMenuItem::InitializeStorage);
NFS_BIND_CODE(0x0051a4a0, nfs::frontend::UIWidgetMenuItem::DestroyStorage);
NFS_DIAGNOSTIC_CODE(0x0051a4a0, nfs::frontend::UIWidgetMenuItem::DestroyStorage);
NFS_BIND_CODE(0x005891e0, nfs::frontend::UIWidgetMenuItem::DeleteStorage);
NFS_DIAGNOSTIC_CODE(0x005891e0, nfs::frontend::UIWidgetMenuItem::DeleteStorage);
NFS_BIND_CODE(0x00574420, nfs::frontend::UIWidgetMenuItem::ShowStorage);
NFS_DIAGNOSTIC_CODE(0x00574420, nfs::frontend::UIWidgetMenuItem::ShowStorage);
NFS_BIND_CODE(0x00574d20, nfs::frontend::UIWidgetMenuItem::ShowStorage);
NFS_DIAGNOSTIC_CODE(0x00574d20, nfs::frontend::UIWidgetMenuItem::ShowStorage);
NFS_BIND_CODE(0x00574fd0, nfs::frontend::UIWidgetMenuItem::ShowStorage);
NFS_DIAGNOSTIC_CODE(0x00574fd0, nfs::frontend::UIWidgetMenuItem::ShowStorage);
NFS_BIND_CODE(0x00574450, nfs::frontend::UIWidgetMenuItem::HideStorage);
NFS_DIAGNOSTIC_CODE(0x00574450, nfs::frontend::UIWidgetMenuItem::HideStorage);
NFS_BIND_CODE(0x00574d50, nfs::frontend::UIWidgetMenuItem::HideStorage);
NFS_DIAGNOSTIC_CODE(0x00574d50, nfs::frontend::UIWidgetMenuItem::HideStorage);
NFS_BIND_CODE(0x00575000, nfs::frontend::UIWidgetMenuItem::HideStorage);
NFS_DIAGNOSTIC_CODE(0x00575000, nfs::frontend::UIWidgetMenuItem::HideStorage);
