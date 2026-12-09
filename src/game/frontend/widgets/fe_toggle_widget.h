#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::frontend {

// Common toggle state. Derived widgets keep their own storage after this prefix.
struct __attribute__((may_alias)) FEToggleWidget {
    union { unsigned table; unsigned field_0; };
    union {
        struct { unsigned unk_4; unsigned unk_8; };
        unsigned char pad_4[8];
    };
    union { unsigned originXWord; unsigned field_c; float originX; };
    union { unsigned originYWord; unsigned field_10; float originY; };
    union { unsigned spanXWord; unsigned field_14; };
    union { unsigned spanYWord; unsigned field_18; };
    union { unsigned insetXWord; unsigned field_1c; float insetX; };
    union { unsigned insetYWord; unsigned field_20; float insetY; };
    union { void* frame; unsigned field_24; };
    union { unsigned char stateFlag; unsigned char field_28; };
    union { unsigned char unk_29; unsigned char field_29; };
    union { unsigned char accepted; unsigned char field_2a; };
    union { unsigned char unk_2b; unsigned char pad_2b[1]; };
    union { void* primaryElement; void* field_2c; };
    union {
        struct { void* secondaryElement; unsigned unk_34; };
        unsigned char pad_30[8];
    };
    union { float primaryHeight; float field_38; unsigned primaryHeightWord; };
    union { float trackWidth; float field_3c; unsigned trackWidthWord; };
    union { unsigned unk_40; unsigned char pad_40[4]; };
    union { float trackX; float field_44; unsigned trackXWord; };
    union { float trackY; float field_48; unsigned trackYWord; };
    union { void* firstEndCap; void* field_4c; };
    union { void* secondEndCap; void* field_50; };
    union { unsigned activeScript; unsigned field_54; };
    union { unsigned greyScript; unsigned field_58; };

    void Initialize(unsigned char flag);
    FEToggleWidget* __attribute__((force_align_arg_pointer))
    InitializeDerived(unsigned flagWord, unsigned derivedTable);
    void Destroy();
    FEToggleWidget* __attribute__((noipa)) Delete(const volatile unsigned char* flags);
    static FEToggleWidget* NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        InitializeStorage(FEToggleWidget* widget, unsigned char flag);
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        DestroyStorage(FEToggleWidget* widget);
    static FEToggleWidget* NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        DeleteStorage(FEToggleWidget* widget, unsigned flags);
    // Native script replies are raw EAX words, not status values.
    unsigned FocusWithReply(const char* name);
    unsigned UnfocusWithReply();
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        SetOriginXStorage(FEToggleWidget* widget, unsigned valueWord);
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        SetOriginYStorage(FEToggleWidget* widget, unsigned valueWord);
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        SetOriginStorage(FEToggleWidget* widget, const unsigned* pair);
    static unsigned NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        SetScriptStorage(FEToggleWidget* widget, unsigned script);
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        HideStorage(FEToggleWidget* widget);
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        ShowStorage(FEToggleWidget* widget);
    static unsigned NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        FocusStorage(FEToggleWidget* widget, const char* name);
    static unsigned NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        UnfocusStorage(FEToggleWidget* widget);
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        PositionStorage(FEToggleWidget* widget);
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        ResetStorage(FEToggleWidget* widget);
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        SetGreyStorage(FEToggleWidget* widget);
    void SetOriginX(unsigned valueWord);
    void SetOriginY(unsigned valueWord);
    void SetOrigin(const unsigned* pair);
    void Position();
    void SetScript(unsigned script);
    void Hide();
    void Show();
    void Focus(const char* name);
    void Unfocus();
    void Reset();
    void SetGrey();
    static void NFS_STDCALL CheckMouse(unsigned first, unsigned second, unsigned third);
    static void NFS_STDCALL Notify(unsigned message);

private:
    unsigned ApplyScriptWithReply(unsigned script);
};

static_assert(sizeof(FEToggleWidget) == 0x5c);
static_assert(offsetof(FEToggleWidget, originXWord) == 0xc);
static_assert(offsetof(FEToggleWidget, originYWord) == 0x10);
static_assert(offsetof(FEToggleWidget, insetXWord) == 0x1c);
static_assert(offsetof(FEToggleWidget, frame) == 0x24);
static_assert(offsetof(FEToggleWidget, stateFlag) == 0x28);
static_assert(offsetof(FEToggleWidget, accepted) == 0x2a);
static_assert(offsetof(FEToggleWidget, primaryElement) == 0x2c);
static_assert(offsetof(FEToggleWidget, secondaryElement) == 0x30);
static_assert(offsetof(FEToggleWidget, primaryHeight) == 0x38);
static_assert(offsetof(FEToggleWidget, trackWidth) == 0x3c);
static_assert(offsetof(FEToggleWidget, trackX) == 0x44);
static_assert(offsetof(FEToggleWidget, trackY) == 0x48);
static_assert(offsetof(FEToggleWidget, firstEndCap) == 0x4c);
static_assert(offsetof(FEToggleWidget, secondEndCap) == 0x50);
static_assert(offsetof(FEToggleWidget, activeScript) == 0x54);
static_assert(offsetof(FEToggleWidget, greyScript) == 0x58);

}  // namespace nfs::frontend
