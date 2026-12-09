#pragma once

#include "core/original.h"
#include <cstddef>

#include "game/frontend/widgets/fe_scroll_bar.h"

namespace nfs::frontend {

// Observed menu prefix. A standalone allocation size and a C++ screen-base
// relationship have not been established. Package widgets remain borrowed;
// only the items in the intrusive ring are destroyed by this owner.
struct __attribute__((may_alias)) UIWidgetMenu {
    union {
        unsigned char pad_0[0x30];
        struct {
            unsigned table;
            unsigned char unk_04[0x0c];
            void* package;
            unsigned char unk_14[0x18];
            void* itemHead;
        };
    };
    union { void* itemTail; void* field_30; };
    union { void* selectedItem; void* field_34; };
    union {
        unsigned char pad_38[0x0c];
        struct { void* firstVisibleItem; void* nameAnchor; void* dataAnchor; };
    };
    union { void* pendingPayload; void* field_44; };
    union { unsigned char pad_48[4]; void* unk_48; };
    union { void* outsideFocus; unsigned field_4c; };
    union {
        unsigned char pad_50[0x80];
        struct {
            void* cursorWidget;
            FEScrollBar scrollBar;
            const char* namePrefix;
            const char* dataPrefix;
            const char* imagePrefix;
            const char* backingPrefix;
            const char* leftArrowPrefix;
            const char* rightArrowPrefix;
            const char* sliderPrefix;
            float originX;
        };
    };
    union { float originY; unsigned field_d0; };
    union {
        unsigned char pad_d4[0x0c];
        struct { float nextX; float nextY; float rowWidth; };
    };
    union { float rowStep; float field_e0; };
    union {
        unsigned char pad_e4[0x28];
        struct {
            float nameWidth;
            float nameHeight;
            float dataWidth;
            float dataHeight;
            float dataOriginX;
            float dataOriginY;
            unsigned unk_fc;
            unsigned unk_100;
            unsigned nextRowIndex;
            unsigned selectionIndex;
        };
    };
    union { unsigned visibleCount; unsigned field_10c; };
    union { unsigned pendingMessage; unsigned field_110; };
    union { unsigned pendingArgumentA; unsigned field_114; };
    union { unsigned pendingArgumentB; unsigned field_118; };
    union { unsigned char pageNavigation; unsigned char field_11c; };
    union { unsigned char selectionInitialized; unsigned char field_11d; };
    union { unsigned char updateArrows; unsigned char field_11e; };
    union { unsigned char selectionOutsideWindow; unsigned char field_11f; };
    union { unsigned char inputEnabled; unsigned char field_120; };
    unsigned char unk_121[3];

    void Initialize(void* setup);
    unsigned Destroy();
    static unsigned NFS_THISCALL DestroyStorage(UIWidgetMenu*);
    static UIWidgetMenu* NFS_THISCALL DeleteStorage(UIWidgetMenu*, unsigned)
        __attribute__((naked, noipa));
    int FilterInputResult(unsigned name, int answer) const;
    void* FindCurrentString(const char* prefix);
    void* FindCurrentObject(const char* prefix);
    void SetInitialPositions();
    void* HitTest(unsigned xWord, unsigned yWord);
    int AppendEntry(void* row);
    int AppendEntryWithImage(void* row);
    int AppendNumberedRow(void* row);
    void __attribute__((noipa, force_align_arg_pointer,
        optimize("no-optimize-sibling-calls"))) BuildOnlineSettingsRows(const char* variant);
    static void NFS_THISCALL BuildOnlineSettingsRowsStorage(UIWidgetMenu*, const char*)
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")));
    void ClearItems();
    void RefreshItems();
    unsigned IndexOf(const void* item) const;
    void UpdateCursorPosition();
    void SetOption(void* option);
    void Reposition();
    void ResetSelection();
    void SettleSelection();
    void ScrollSelection(int backward);
    void StepSelectionPage(int forward);
    void ScrollWindow(int steps);
    void ScrollPageBackward();
    void ScrollPageForward();
    void SetInitialOption(unsigned index);
    void MovePointer();
    void ApplyPointerMove();
    void HandleMessage(unsigned message, void* payload, unsigned a, unsigned b);

private:
    void __attribute__((noipa, force_align_arg_pointer,
        optimize("no-optimize-sibling-calls"))) BuildOnlineSettingsRowsBorrowed(const char* volatile& scratch);
    void SelectInitialIndex(unsigned index);
};

static_assert(sizeof(UIWidgetMenu) == 0x124);
static_assert(offsetof(UIWidgetMenu, package) == 0x10);
static_assert(offsetof(UIWidgetMenu, itemHead) == 0x2c);
static_assert(offsetof(UIWidgetMenu, field_30) == 0x30);
static_assert(offsetof(UIWidgetMenu, field_34) == 0x34);
static_assert(offsetof(UIWidgetMenu, firstVisibleItem) == 0x38);
static_assert(offsetof(UIWidgetMenu, field_44) == 0x44);
static_assert(offsetof(UIWidgetMenu, field_4c) == 0x4c);
static_assert(offsetof(UIWidgetMenu, scrollBar) == 0x54);
static_assert(offsetof(UIWidgetMenu, namePrefix) == 0xb0);
static_assert(offsetof(UIWidgetMenu, field_d0) == 0xd0);
static_assert(offsetof(UIWidgetMenu, field_e0) == 0xe0);
static_assert(offsetof(UIWidgetMenu, nextRowIndex) == 0x104);
static_assert(offsetof(UIWidgetMenu, field_10c) == 0x10c);
static_assert(offsetof(UIWidgetMenu, field_110) == 0x110);
static_assert(offsetof(UIWidgetMenu, field_114) == 0x114);
static_assert(offsetof(UIWidgetMenu, field_118) == 0x118);
static_assert(offsetof(UIWidgetMenu, field_11c) == 0x11c);
static_assert(offsetof(UIWidgetMenu, field_11d) == 0x11d);
static_assert(offsetof(UIWidgetMenu, field_11e) == 0x11e);
static_assert(offsetof(UIWidgetMenu, field_11f) == 0x11f);
static_assert(offsetof(UIWidgetMenu, field_120) == 0x120);

}  // namespace nfs::frontend
