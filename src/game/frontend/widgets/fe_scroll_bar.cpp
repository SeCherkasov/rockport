#include "core/original_data/shared/text_tokens.h"
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/widgets/fe_scroll_bar.h"

#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::str {
unsigned HashUpperUnsigned(const char* text);
}

namespace nfs::frontend {
void ElementOrigin_514fd0(void* element, float* across, float* down);
void ElementExtent_515520(void* element, float* across, float* down);
void ClearSubtree(void* node);
void MarkSubtree(void* node);
void SelectEntryByKey(void* node, const void* key, char alsoClear);

namespace {
using Word __attribute__((may_alias)) = unsigned;

void ClearWord(float& value) {
    *reinterpret_cast<volatile Word*>(&value) = 0;
}

void FormatName(char* buffer, const char* name, const char* suffix) {
    using Format = int(char*, unsigned, const char*, ...);
    ::nfs::CodeAt<Format>(0x00515e20u)(
        buffer, 0x20u, reinterpret_cast<const char*>(NFS_AT(joinedNamesFormat)),
        name, suffix);
}

void* FindElement(void* screen, const char* name) {
    return FEPackage::FindCurrentObjectByHash(
        static_cast<const char*>(screen), ::nfs::str::HashUpperUnsigned(name));
}

// This local ABI bridge observes the void provider's physical EAX only.
// The three cdecl words and the ordinary caller's aligned frame stay intact.
unsigned __attribute__((naked, noipa)) SelectNodeWithReply(void*, const void*, char) {
    asm volatile("jmp %P[body]" : : [body] "i"(&SelectEntryByKey));
}

unsigned PaintNode(void* node, bool highlighted) {
    if (highlighted) {
        ClearSubtree(node);
    } else {
        MarkSubtree(node);
    }
    const unsigned key = highlighted ? 0x001ca7c0u : 0x0016a259u;
    return SelectNodeWithReply(node, reinterpret_cast<const void*>(key), 1);
}
}  // namespace

void FEScrollBar::Initialize(void* screen, const char* name,
                             unsigned char axisValue,
                             unsigned char stretchHandleValue,
                             unsigned char styleValue) {
    InitializeBorrowed(&screen, &name, &axisValue, &stretchHandleValue, &styleValue);
}

FEScrollBar* NFS_THISCALL FEScrollBar::InitializeStorage(
    FEScrollBar* bar, void* screen, const char* name, unsigned char axis,
    unsigned char stretchHandle, unsigned char style) {
    bar->InitializeBorrowed(&screen, &name, &axis, &stretchHandle, &style);
    return bar;
}

void FEScrollBar::InitializeBorrowed(
    void* const volatile* screenCell, const char* const volatile* nameCell,
    const volatile unsigned char* axisCell,
    const volatile unsigned char* stretchCell,
    const volatile unsigned char* styleCell) {
    volatile FEScrollBar* const fields = this;
    const unsigned char axisValue = *axisCell;
    const unsigned char styleValue = *styleCell;
    const unsigned char stretchHandleValue = *stretchCell;
    fields->axis = axisValue;
    fields->stretchHandle = stretchHandleValue;
    fields->dragging = 0;
    fields->style = styleValue;
    fields->highlighted = 0;
    ClearWord(pointerStartX);
    ClearWord(pointerStartY);
    ClearWord(handlePositionX);
    ClearWord(handlePositionY);
    ClearWord(pointerOffsetX);
    ClearWord(pointerOffsetY);
    ClearWord(originX);
    ClearWord(originY);
    ClearWord(extentX);
    ClearWord(extentY);
    ClearWord(handleExtentX);
    ClearWord(handleExtentY);
    fields->unk_3c = 0;
    const char* const name = *nameCell;
    fields->backing = nullptr;
    fields->handle = nullptr;
    fields->firstArrow = nullptr;
    fields->secondArrow = nullptr;
    fields->firstBackingEnd = nullptr;
    fields->secondBackingEnd = nullptr;
    if (name == nullptr) {
        return;
    }

    // Publish each Find result before the next Format callback.
    char full[0x20];
    FormatName(full, name, reinterpret_cast<const char*>(NFS_AT(rdata_008A0C18)));
    const unsigned firstKey = ::nfs::str::HashUpperUnsigned(full);
    void* const screen = *screenCell;
    void* found = FEPackage::FindCurrentObjectByHash(static_cast<const char*>(screen), firstKey);
    fields->backing = found;
    FormatName(full, name, reinterpret_cast<const char*>(NFS_AT(rdata_008A0C10)));
    found = FindElement(screen, full);
    fields->handle = found;
    FormatName(full, name, reinterpret_cast<const char*>(NFS_AT(rdata_008A0C04)));
    found = FindElement(screen, full);
    fields->firstArrow = found;
    FormatName(full, name, reinterpret_cast<const char*>(NFS_AT(rdata_008A0BF8)));
    found = FindElement(screen, full);
    fields->secondArrow = found;
    FormatName(full, name, reinterpret_cast<const char*>(NFS_AT(rdata_008A0BE8)));
    found = FindElement(screen, full);
    fields->firstBackingEnd = found;
    FormatName(full, name, reinterpret_cast<const char*>(NFS_AT(rdata_008A0BD8)));
    found = FindElement(screen, full);
    void* const backingNode = fields->backing;
    fields->secondBackingEnd = found;
    ElementOrigin_514fd0(backingNode, &originX, &originY);
    ElementExtent_515520(fields->backing, &extentX, &extentY);
    if (fields->stretchHandle == 0) {
        ElementExtent_515520(fields->handle, &handleExtentX, &handleExtentY);
        return;
    }

    const long double anchor = fields->axis != 0 ? fields->extentX
                                                : fields->extentY;
    asm volatile("fsts %0; fstps %1"
                 : "=m"(fields->handleExtentY), "=m"(fields->handleExtentX)
                 : "t"(anchor)
                 : "st", "memory");
}

void FEScrollBar::SetHighlighted(unsigned char value) {
    SetHighlightedWithReply(value);
}

unsigned FEScrollBar::SetHighlightedWithReply(unsigned char value) {
    volatile FEScrollBar* const fields = this;
    void* node = fields->backing;
    fields->highlighted = value != 0 ? 1 : 0;
    const bool lit = value != 0;
    PaintNode(node, lit);
    node = fields->handle;
    PaintNode(node, lit);
    node = fields->firstArrow;
    PaintNode(node, lit);
    node = fields->secondArrow;
    unsigned reply = PaintNode(node, lit);
    if (!lit) {
        node = fields->firstBackingEnd;
        PaintNode(node, false);
        node = fields->secondBackingEnd;
        reply = PaintNode(node, false);
    }
    return reply;
}

void FEScrollBar::SetArrowHighlighted(int arrow, unsigned char value) {
    volatile FEScrollBar* const fields = this;
    void* node;
    if (arrow == 1) {
        node = fields->firstArrow;
    } else if (arrow == 2) {
        node = fields->secondArrow;
    } else {
        return;
    }
    PaintNode(node, value != 0);
}

void FEScrollBar::SelectArrowState(unsigned arrow, unsigned char selected) {
    volatile FEScrollBar* const fields = this;
    void* const node = arrow == 1 ? fields->firstArrow : fields->secondArrow;
    const unsigned key = 0x6ebbfb68u + (selected != 0 ? 0x9144a331u : 0u);
    SelectEntryByKey(node, reinterpret_cast<const void*>(key), 1);
}

void FEScrollBar::Update(int visibleCount, int totalCount, int position,
                         int selected) {
    UpdateWithReply(visibleCount, totalCount, position, selected);
}

unsigned FEScrollBar::UpdateWithReply(int visibleCount, int totalCount, int position,
                                      int selected) {
    return UpdateBorrowed(&visibleCount, &totalCount, &position, &selected);
}

unsigned NFS_THISCALL FEScrollBar::UpdateStorage(
    FEScrollBar* bar, int visibleCount, int totalCount, int position, int selected) {
    return bar->UpdateBorrowed(&visibleCount, &totalCount, &position, &selected);
}

unsigned FEScrollBar::UpdateBorrowed(
    const volatile int* visibleCell, const volatile int* totalCell,
    const volatile int* positionCell, const volatile int* selectedCell) {
    const int selected = *selectedCell;
    const int chosen = selected == -1 ? *positionCell : selected;
    const int totalCount = *totalCell;
    const int visibleCount = *visibleCell;
    if (totalCount <= visibleCount || totalCount == 0) {
        return SetHighlightedWithReply(0);
    }
    SetHighlightedWithReply(1);
    const unsigned reply = ResizeHandleWithReply(visibleCount, totalCount, *positionCell);
    volatile FEScrollBar* const fields = this;
    if (chosen == 1) {
        return SelectNodeWithReply(fields->firstArrow,
                         reinterpret_cast<const void*>(0x9e99u), 1);
    } else if (chosen == totalCount) {
        return SelectNodeWithReply(fields->secondArrow,
                         reinterpret_cast<const void*>(0x9e99u), 1);
    }
    return reply;
}

}  // namespace nfs::frontend

namespace nfs::frontend {
template <unsigned Arrow>
void NFS_THISCALL FEScrollBar::SelectArrowStateStorage(
    FEScrollBar* bar, unsigned char selected) {
    bar->SelectArrowState(Arrow, selected);
}

unsigned NFS_THISCALL FEScrollBar::SetHighlightedStorage(
    FEScrollBar* bar, unsigned char value) {
    return bar->SetHighlightedWithReply(value);
}

void NFS_THISCALL FEScrollBar::SetArrowHighlightedStorage(
    FEScrollBar* bar, int arrow, unsigned char value) {
    bar->SetArrowHighlighted(arrow, value);
}

template <unsigned Arrow>
void NFS_THISCALL FEScrollBar::HighlightArrowStorage(FEScrollBar* bar, unsigned flag) {
    bar->SetArrowHighlighted(Arrow, static_cast<unsigned char>(flag));
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x005750D0, nfs::frontend::FEScrollBar::InitializeStorage);
NFS_DIAGNOSTIC_CODE(0x005750D0, nfs::frontend::FEScrollBar::InitializeStorage);
NFS_BIND_CODE(0x00575850, nfs::frontend::FEScrollBar::SelectArrowStateStorage<1>);
NFS_DIAGNOSTIC_CODE(0x00575850, nfs::frontend::FEScrollBar::SelectArrowStateStorage<1>);
NFS_BIND_CODE(0x00575880, nfs::frontend::FEScrollBar::SelectArrowStateStorage<2>);
NFS_DIAGNOSTIC_CODE(0x00575880, nfs::frontend::FEScrollBar::SelectArrowStateStorage<2>);
NFS_BIND_CODE(0x00589770, nfs::frontend::FEScrollBar::SetHighlightedStorage);
NFS_DIAGNOSTIC_CODE(0x00589770, nfs::frontend::FEScrollBar::SetHighlightedStorage);
NFS_BIND_CODE(0x00589870, nfs::frontend::FEScrollBar::UpdateStorage);
NFS_DIAGNOSTIC_CODE(0x00589870, nfs::frontend::FEScrollBar::UpdateStorage);
NFS_BIND_CODE(0x005899F0, nfs::frontend::FEScrollBar::SetArrowHighlightedStorage);
NFS_DIAGNOSTIC_CODE(0x005899F0, nfs::frontend::FEScrollBar::SetArrowHighlightedStorage);
NFS_BIND_CODE(0x0050E720, nfs::frontend::FEScrollBar::HighlightArrowStorage<1>);
NFS_DIAGNOSTIC_CODE(0x0050E720, nfs::frontend::FEScrollBar::HighlightArrowStorage<1>);
NFS_BIND_CODE(0x0050E730, nfs::frontend::FEScrollBar::HighlightArrowStorage<2>);
NFS_DIAGNOSTIC_CODE(0x0050E730, nfs::frontend::FEScrollBar::HighlightArrowStorage<2>);
