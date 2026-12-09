#pragma once

#include "game/frontend/widgets/slider_control.h"

#include <cstddef>

namespace nfs::frontend {

struct __attribute__((may_alias)) FESliderWidget {
    using Control = SliderControl;

    union { unsigned table; unsigned field_0; };
    unsigned unk_4;
    unsigned unk_8;
    union { unsigned originXWord; float originX; };
    union { float originY; float field_10; };
    unsigned spanXWord;
    unsigned spanYWord;
    union { float insetX; float field_1c; };
    union { float insetY; float field_20; };
    union { void* frame; void* field_24; };
    union { unsigned char dirty; unsigned char field_28; };
    unsigned char unk_29;
    union { unsigned char accepted; unsigned char field_2a; };
    unsigned char unk_2b;
    union { void* knob; void* field_2c; };
    unsigned unk_30;
    union { float knobWidth; float field_34; };
    union { float knobHeight; float field_38; };
    union { unsigned barWidthWord; float barWidth; float field_3c; };
    unsigned unk_40;
    union { unsigned barXWord; float barX; };
    union { unsigned barYWord; float barY; float field_48; };
    union { void* firstEndCap; void* field_4c; };
    union { void* secondEndCap; void* field_50; };
    unsigned unk_54;
    unsigned scriptKey;
    union {
        Control control;
        struct {
            unsigned field_5c;
            void* field_60;
            unsigned char pad_64[0x34];
        };
    };
    union { float placementOffset; float field_98; };

    void Initialize(unsigned flagWord);
    FESliderWidget* __attribute__((force_align_arg_pointer))
    InitializeDerived(unsigned flagWord, unsigned derivedTable);
    void Destroy();
    FESliderWidget* __attribute__((noipa)) Delete(const volatile unsigned char* flags);
    static FESliderWidget* NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        InitializeStorage(FESliderWidget* widget, unsigned flagWord);
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        DestroyStorage(FESliderWidget* widget);
    static FESliderWidget* NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        DeleteStorage(FESliderWidget* widget, unsigned flags);
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        PrepareScriptStorage(FESliderWidget* widget);
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        PositionStorage(FESliderWidget* widget);
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        HideStorage(FESliderWidget* widget);
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        ShowStorage(FESliderWidget* widget);
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        MarkDirtyStorage(FESliderWidget* widget);
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        FocusStorage(FESliderWidget* widget, const char* package);
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        PlayScriptStorage(FESliderWidget* widget);
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        AcceptIfMatchedStorage(FESliderWidget* widget, void* subject);
    void PrepareScript();
    void Position();
    void Hide();
    void Show();
    void MarkDirty();
    void Focus(const char* package);
    void PlayScript();
    void AcceptIfMatched(void* subject);
};

static_assert(sizeof(FESliderWidget::Control) == 0x3c);
static_assert(offsetof(FESliderWidget::Control, node) == 4);
static_assert(sizeof(FESliderWidget) == 0x9c);
static_assert(offsetof(FESliderWidget, table) == 0);
static_assert(offsetof(FESliderWidget, originXWord) == 0xc);
static_assert(offsetof(FESliderWidget, originY) == 0x10);
static_assert(offsetof(FESliderWidget, spanXWord) == 0x14);
static_assert(offsetof(FESliderWidget, spanYWord) == 0x18);
static_assert(offsetof(FESliderWidget, insetX) == 0x1c);
static_assert(offsetof(FESliderWidget, insetY) == 0x20);
static_assert(offsetof(FESliderWidget, frame) == 0x24);
static_assert(offsetof(FESliderWidget, dirty) == 0x28);
static_assert(offsetof(FESliderWidget, accepted) == 0x2a);
static_assert(offsetof(FESliderWidget, knob) == 0x2c);
static_assert(offsetof(FESliderWidget, knobWidth) == 0x34);
static_assert(offsetof(FESliderWidget, knobHeight) == 0x38);
static_assert(offsetof(FESliderWidget, barWidthWord) == 0x3c);
static_assert(offsetof(FESliderWidget, barXWord) == 0x44);
static_assert(offsetof(FESliderWidget, barYWord) == 0x48);
static_assert(offsetof(FESliderWidget, firstEndCap) == 0x4c);
static_assert(offsetof(FESliderWidget, secondEndCap) == 0x50);
static_assert(offsetof(FESliderWidget, scriptKey) == 0x58);
static_assert(offsetof(FESliderWidget, control) == 0x5c);
static_assert(offsetof(FESliderWidget, field_60) == 0x60);
static_assert(offsetof(FESliderWidget, placementOffset) == 0x98);

}  // namespace nfs::frontend
