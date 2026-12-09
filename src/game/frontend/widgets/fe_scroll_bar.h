#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::frontend {

// A non-owning scrollbar assembled from six nodes in a screen package.
// Initialize leaves padding, step, and pendingMove untouched.
struct __attribute__((may_alias)) FEScrollBar {
    union { unsigned char axis; unsigned char field_0; };
    union { unsigned char stretchHandle; unsigned char field_1; };
    union { unsigned char dragging; unsigned char field_2; };
    union { unsigned char style; unsigned char field_3; };
    union { unsigned char highlighted; unsigned char field_4; };
    unsigned char unk_05[3];
    float pointerStartX;
    float pointerStartY;
    float handlePositionX;
    float handlePositionY;
    float pointerOffsetX;
    float pointerOffsetY;
    union { float originX; float field_20; };
    union { float originY; float field_24; };
    union { float extentX; float field_28; };
    union { float extentY; float field_2c; };
    union { float handleExtentX; float field_30; };
    union { float handleExtentY; float field_34; };
    float step;
    unsigned unk_3c;
    union { void* backing; void* field_40; };
    union { void* handle; void* field_44; };
    union { void* firstArrow; void* field_48; };
    union { void* secondArrow; void* field_4c; };
    void* firstBackingEnd;
    void* secondBackingEnd;
    int pendingMove;

    void Initialize(void* screen, const char* name, unsigned char axis,
                    unsigned char stretchHandle, unsigned char style)
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")));
    void ResizeHandle(int visibleCount, int totalCount, int position)
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")));
    // Native raw EAX transport; these words have no semantic status meaning.
    unsigned ResizeHandleWithReply(int visibleCount, int totalCount, int position)
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")));
    unsigned SetHighlightedWithReply(unsigned char value)
        __attribute__((noipa, optimize("no-optimize-sibling-calls")));
    unsigned UpdateWithReply(int visibleCount, int totalCount, int position, int selected)
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")));
    void SetPosition(int first, int last, int position)
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")));
    void PollArrows() __attribute__((noipa,
                                   optimize("no-optimize-sibling-calls")));
    void DragHandle() __attribute__((noipa,
                                   optimize("no-optimize-sibling-calls")));
    void PageTowardPointer() __attribute__((noipa,
                                          optimize("no-optimize-sibling-calls")));
    void SelectArrowState(unsigned arrow, unsigned char selected)
        __attribute__((noipa,
                       optimize("no-optimize-sibling-calls")));
    void SetHighlighted(unsigned char value)
        __attribute__((noipa,
                       optimize("no-optimize-sibling-calls")));
    void Update(int visibleCount, int totalCount, int position, int selected)
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")));
    void UpdatePointer() __attribute__((noipa,
                                       optimize("no-optimize-sibling-calls")));
    void SetArrowHighlighted(int arrow, unsigned char value)
        __attribute__((noipa,
                       optimize("no-optimize-sibling-calls")));

    static FEScrollBar* NFS_THISCALL InitializeStorage(
        FEScrollBar* bar, void* screen, const char* name, unsigned char axis,
        unsigned char stretchHandle, unsigned char style)
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")));
    static unsigned NFS_THISCALL ResizeHandleStorage(
        FEScrollBar* bar, int visibleCount, int totalCount, int position)
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")));
    static void NFS_THISCALL SetPositionStorage(
        FEScrollBar* bar, int first, int last, int position)
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")));
    static void NFS_THISCALL PollArrowsStorage(FEScrollBar* bar)
        __attribute__((force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")));
    static void NFS_THISCALL DragHandleStorage(FEScrollBar* bar)
        __attribute__((force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")));
    static void NFS_THISCALL PageTowardPointerStorage(FEScrollBar* bar)
        __attribute__((force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")));
    template <unsigned Arrow>
    static void NFS_THISCALL SelectArrowStateStorage(FEScrollBar* bar,
                                                    unsigned char selected)
        __attribute__((no_icf, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")));
    static unsigned NFS_THISCALL SetHighlightedStorage(FEScrollBar* bar,
                                                  unsigned char value)
        __attribute__((force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")));
    static unsigned NFS_THISCALL UpdateStorage(
        FEScrollBar* bar, int visibleCount, int totalCount, int position, int selected)
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")));
    static void NFS_THISCALL UpdatePointerStorage(FEScrollBar* bar)
        __attribute__((force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")));
    static void NFS_THISCALL SetArrowHighlightedStorage(
        FEScrollBar* bar, int arrow, unsigned char value)
        __attribute__((force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")));
    template <unsigned Arrow>
    static void NFS_THISCALL HighlightArrowStorage(FEScrollBar* bar, unsigned flag)
        __attribute__((no_icf, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")));

private:
    void __attribute__((noipa)) InitializeBorrowed(
        void* const volatile* screen, const char* const volatile* name,
        const volatile unsigned char* axis,
        const volatile unsigned char* stretchHandle,
        const volatile unsigned char* style);
    unsigned __attribute__((noipa)) ResizeHandleBorrowed(
        volatile unsigned* visibleCount, volatile unsigned* totalCount,
        volatile unsigned* position);
    void __attribute__((noipa)) SetPositionBorrowed(
        volatile unsigned* first, volatile unsigned* last, volatile unsigned* position);
    unsigned __attribute__((noipa)) UpdateBorrowed(
        const volatile int* visibleCount, const volatile int* totalCount,
        const volatile int* position, const volatile int* selected);
};

static_assert(sizeof(FEScrollBar) == 0x5c);
static_assert(offsetof(FEScrollBar, axis) == 0x00);
static_assert(offsetof(FEScrollBar, stretchHandle) == 0x01);
static_assert(offsetof(FEScrollBar, dragging) == 0x02);
static_assert(offsetof(FEScrollBar, style) == 0x03);
static_assert(offsetof(FEScrollBar, highlighted) == 0x04);
static_assert(offsetof(FEScrollBar, pointerStartX) == 0x08);
static_assert(offsetof(FEScrollBar, pointerStartY) == 0x0c);
static_assert(offsetof(FEScrollBar, handlePositionX) == 0x10);
static_assert(offsetof(FEScrollBar, handlePositionY) == 0x14);
static_assert(offsetof(FEScrollBar, pointerOffsetX) == 0x18);
static_assert(offsetof(FEScrollBar, pointerOffsetY) == 0x1c);
static_assert(offsetof(FEScrollBar, originX) == 0x20);
static_assert(offsetof(FEScrollBar, originY) == 0x24);
static_assert(offsetof(FEScrollBar, extentX) == 0x28);
static_assert(offsetof(FEScrollBar, extentY) == 0x2c);
static_assert(offsetof(FEScrollBar, handleExtentX) == 0x30);
static_assert(offsetof(FEScrollBar, handleExtentY) == 0x34);
static_assert(offsetof(FEScrollBar, step) == 0x38);
static_assert(offsetof(FEScrollBar, unk_3c) == 0x3c);
static_assert(offsetof(FEScrollBar, backing) == 0x40);
static_assert(offsetof(FEScrollBar, handle) == 0x44);
static_assert(offsetof(FEScrollBar, firstArrow) == 0x48);
static_assert(offsetof(FEScrollBar, secondArrow) == 0x4c);
static_assert(offsetof(FEScrollBar, firstBackingEnd) == 0x50);
static_assert(offsetof(FEScrollBar, secondBackingEnd) == 0x54);
static_assert(offsetof(FEScrollBar, pendingMove) == 0x58);

}  // namespace nfs::frontend
