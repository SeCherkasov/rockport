#pragma once

#include <cstddef>
#include "core/original.h"
#include "game/frontend/widgets/fe_scroll_bar.h"
#include "game/frontend/widgets/icon_panel.h"

namespace nfs::frontend {

void* NFS_THISCALL ConstructScrollBar_59b8a0(void*, const char*, const char*, void*, const char*, void*);

using IconScrollerItem = IconPanelItem;

// Observed scroller prefix; ring element cleanup and derived tables remain external.
struct __attribute__((may_alias)) IconScroller {
    union {
        IconPanel panel;
        struct {
            union { unsigned table; unsigned char pad_0[4]; };
            union { unsigned char* firstLink; unsigned char* field_4; };
            union { void* lastLink; void* field_8; };
            union { void* selected; void* field_c; };
            unsigned char pad_10[4];
            union { void* hitRegion; void* field_14; };
            union { void* package; void* field_18; };
            union { const char* imagePrefix; const char* field_1c; };
            union { float spacing; float field_20; };
            union { int itemCount; int field_24; };
            union { unsigned char wrap; unsigned char field_28; };
            union { unsigned char horizontal; unsigned char field_29; };
            union { unsigned char selectionDirty; unsigned char field_2a; };
            union { unsigned char inputLive; unsigned char pad_2b[1]; };
        };
    };
    union { void* beforeWindow; void* field_2c; };
    union { void* afterWindow; void* field_30; };
    union {
        FEScrollBar scrollBar;
        struct {
            unsigned char pad_34[0x48];
            union { void* firstArrow; void* field_7c; };
            union { void* lastArrow; void* field_80; };
            unsigned char pad_84[0xc];
        };
    };
    union { float offset; float field_90; };
    union {
        struct { unsigned targetOffsetWord; unsigned unk_98; };
        unsigned char pad_94[8];
    };
    unsigned field_9c;
    union {
        struct {
            unsigned unk_a0;
            unsigned unk_a4;
            unsigned unk_a8;
            unsigned unk_ac;
            unsigned unk_b0;
            union { unsigned tweenStepWord; float tweenStep; };
        };
        unsigned char pad_a0[0x18];
    };
    unsigned short field_b8;
    union { unsigned short initializing; unsigned char pad_ba[2]; };
    union { unsigned resizeMode; unsigned field_bc; };
    union { int windowCount; int field_c0; };
    unsigned char pad_c4[4];
    union { int selectedIndex; int field_c8; };
    union { float viewportWidth; float field_cc; };
    union { unsigned unk_d0; unsigned char pad_d0[4]; };
    union { float centre; float field_d4; };
    union { float crossPosition; float field_d8; };
    union {
        struct { unsigned unk_dc; unsigned unk_e0; };
        unsigned char pad_dc[8];
    };
    union { float transition; float field_e4; };
    union { unsigned transitionStepWord; unsigned char pad_e8[4]; };
    union { unsigned char blendColors; unsigned char field_ec; };
    union { unsigned char expanding; unsigned char field_ed; };
    union { unsigned char collapsing; unsigned char field_ee; };
    union { unsigned char rebuilt; unsigned char field_ef; };
    union { unsigned char suspended; unsigned char field_f0; };
    unsigned char pad_f1[3];
    union { unsigned targetColor; unsigned field_f4; };
    unsigned sourceColor;

    void Initialize(const char* screen, const char* masterName, const char* prefix,
                    const char* regionName, float viewportWidth);
    void Destroy();
    __attribute__((noipa)) containers::RingLinks* DestroyWithReply();
    __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
    IconScroller* Delete(unsigned flags);
    static IconScroller* NFS_THISCALL
        __attribute__((noipa, no_icf, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        DeleteStorage(IconScroller*, unsigned flags);
    static containers::RingLinks* NFS_THISCALL
        __attribute__((noipa, no_icf, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        DestroyStorage(void* storage);
    void* AddOption(void* option);
    void FillWindow();
    void RebuildWindow(int index);
    void ClearItems();
    bool Select(void* entry);
    int IndexOf(void* target);
    void Scroll(int direction);
    void ScrollWrapped(int direction);
    bool ProcessPointer();
    void UpdateArrows();
    void Update();
    void ClipItem(void* item, const volatile float& position);
    void BlendItemColor(void* item, const volatile float& mix);
    void AdvanceItem(void* item);

    static void* NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        AddOptionStorage(IconScroller* scroller, void* option);
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        RebuildWindowStorage(IconScroller* scroller, int index);
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        ScrollStorage(IconScroller* scroller, int direction);
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        ScrollWrappedStorage(IconScroller* scroller, int direction);
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        AdvanceItemStorage(IconScroller* scroller, void* item);
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        ClipItemStorage(IconScroller* scroller, void* item, float position);
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        BlendItemColorStorage(IconScroller* scroller, void* item, float mix);
    static bool NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        SelectStorage(IconScroller* scroller, void* entry);
    static int NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        IndexOfStorage(IconScroller* scroller, void* target);
    static bool NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        ProcessPointerStorage(IconScroller* scroller);
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        FillWindowStorage(IconScroller* scroller);
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        ClearItemsStorage(IconScroller* scroller);
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        UpdateArrowsStorage(IconScroller* scroller);
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        UpdateStorage(IconScroller* scroller);

private:
    __attribute__((noipa)) IconScroller* DeleteBorrowed(const volatile unsigned char* flags);
    // Shared implementations retain actual physical argument cells where needed.
    void InitializeArguments(const char* const& screen, const char* const& masterName,
                             void* const& prefix, const char* const& regionName,
                             void* const& viewportWord);
    friend void* NFS_THISCALL ConstructScrollBar_59b8a0(
        void*, const char*, const char*, void*, const char*, void*);
    __attribute__((noipa)) void* AddOptionArgument(void*& argument);
    __attribute__((noipa)) void RebuildWindowArgument(const int& argument);
    __attribute__((noipa)) void ScrollArgument(const int& argument);
    __attribute__((noipa)) void ScrollWrappedArgument(const int& argument);
    __attribute__((noipa)) void AdvanceItemArgument(void*& argument);
    __attribute__((noipa)) void BlendItemColorArgument(void*& argument, const volatile float& mix);
    static volatile IconScrollerItem* Item(void* value) {
        return static_cast<volatile IconScrollerItem*>(value);
    }
    using Word __attribute__((may_alias)) = unsigned;
    using Float __attribute__((may_alias)) = float;
    template <class T> static volatile T& At(void* base, unsigned offset) {
        return *reinterpret_cast<volatile T*>(reinterpret_cast<unsigned>(base) + offset);
    }
    template <class Fn> static Fn* Slot(void* object, unsigned offset) {
        void* const table = At<void*>(object, 0);
        return At<Fn*>(table, offset);
    }
    static void* Record(void* link) {
        return link == nullptr ? nullptr : reinterpret_cast<void*>(reinterpret_cast<unsigned>(link) - 4u);
    }
    static int Signed(unsigned value);
    static void* MakeItem();
    static long double Load(const volatile float& value);
    static void Store(volatile float& destination, long double value);
    static void StoreAndKeep(volatile float& destination, long double value);
};

static_assert(sizeof(IconScroller) == 0xfc);
static_assert(offsetof(IconScroller, panel) == 0);
static_assert(offsetof(IconScroller, firstLink) == 4);
static_assert(offsetof(IconScroller, selected) == 0xc);
static_assert(offsetof(IconScroller, beforeWindow) == 0x2c);
static_assert(offsetof(IconScroller, firstArrow) == 0x7c);
static_assert(offsetof(IconScroller, offset) == 0x90);
static_assert(offsetof(IconScroller, windowCount) == 0xc0);
static_assert(offsetof(IconScroller, transition) == 0xe4);
static_assert(offsetof(IconScroller, targetColor) == 0xf4);
static_assert(offsetof(IconScroller, sourceColor) == 0xf8);

}  // namespace nfs::frontend
