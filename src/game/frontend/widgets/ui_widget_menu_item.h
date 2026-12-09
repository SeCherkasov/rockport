#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::frontend {

// Observed menu-row prefix. Package elements keep their existing lifetime;
// links and the byte at 0x2b are deliberately untouched by Initialize.
struct __attribute__((may_alias)) UIWidgetMenuItem {
    union { unsigned table; unsigned field_0; };
    union {
        struct { void* next; void* previous; };
        unsigned char pad_4[8];
    };
    union { float x; unsigned xWord; unsigned field_c; };
    union { float y; unsigned yWord; unsigned field_10; };
    union { float dataInset; unsigned dataInsetWord; unsigned field_14; };
    union { unsigned unk_18; unsigned field_18; };
    union { float backingOffsetX; unsigned backingOffsetXWord; unsigned field_1c; };
    union { float backingOffsetY; unsigned backingOffsetYWord; unsigned field_20; };
    union { void* backing; unsigned field_24; };
    union { unsigned char enabled; unsigned char field_28; };
    union { unsigned char unk_29; unsigned char field_29; };
    union { unsigned char unk_2a; unsigned char field_2a; };
    unsigned char pad_2b[1];
    union { void* name; unsigned field_2c; };
    union { void* data; unsigned field_30; };
    union { float nameWidth; unsigned nameWidthWord; unsigned field_34; };
    union { float nameHeight; unsigned nameHeightWord; unsigned field_38; };
    union { float dataWidth; unsigned dataWidthWord; unsigned field_3c; };
    union { float dataHeight; unsigned dataHeightWord; unsigned field_40; };
    union { float dataOriginX; unsigned dataOriginXWord; unsigned field_44; };
    union { float dataOriginY; unsigned dataOriginYWord; unsigned field_48; };

    UIWidgetMenuItem* __attribute__((force_align_arg_pointer,
        optimize("no-optimize-sibling-calls"))) Initialize(unsigned char flag);
    void __attribute__((force_align_arg_pointer,
        optimize("no-optimize-sibling-calls"))) Destroy();
    UIWidgetMenuItem* __attribute__((noipa, force_align_arg_pointer,
        optimize("no-optimize-sibling-calls"))) Delete(const unsigned& flags);
    void __attribute__((force_align_arg_pointer,
        optimize("no-optimize-sibling-calls"))) Layout();
    void __attribute__((force_align_arg_pointer,
        optimize("no-optimize-sibling-calls"))) Show();
    void __attribute__((force_align_arg_pointer,
        optimize("no-optimize-sibling-calls"))) Hide();

    static UIWidgetMenuItem* NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        InitializeStorage(UIWidgetMenuItem* item, unsigned char flag);
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        DestroyStorage(UIWidgetMenuItem* item);
    static UIWidgetMenuItem* NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        DeleteStorage(UIWidgetMenuItem* item, unsigned flags);
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        LayoutStorage(UIWidgetMenuItem* item);
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        ShowStorage(UIWidgetMenuItem* item);
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        HideStorage(UIWidgetMenuItem* item);
};
static_assert(sizeof(UIWidgetMenuItem) == 0x4c);
static_assert(offsetof(UIWidgetMenuItem, next) == 4);
static_assert(offsetof(UIWidgetMenuItem, previous) == 8);
static_assert(offsetof(UIWidgetMenuItem, field_0) == 0x0);
static_assert(offsetof(UIWidgetMenuItem, field_c) == 0xc);
static_assert(offsetof(UIWidgetMenuItem, field_10) == 0x10);
static_assert(offsetof(UIWidgetMenuItem, field_14) == 0x14);
static_assert(offsetof(UIWidgetMenuItem, field_18) == 0x18);
static_assert(offsetof(UIWidgetMenuItem, field_1c) == 0x1c);
static_assert(offsetof(UIWidgetMenuItem, field_20) == 0x20);
static_assert(offsetof(UIWidgetMenuItem, field_24) == 0x24);
static_assert(offsetof(UIWidgetMenuItem, field_28) == 0x28);
static_assert(offsetof(UIWidgetMenuItem, field_29) == 0x29);
static_assert(offsetof(UIWidgetMenuItem, field_2a) == 0x2a);
static_assert(offsetof(UIWidgetMenuItem, field_2c) == 0x2c);
static_assert(offsetof(UIWidgetMenuItem, field_30) == 0x30);
static_assert(offsetof(UIWidgetMenuItem, field_34) == 0x34);
static_assert(offsetof(UIWidgetMenuItem, field_38) == 0x38);
static_assert(offsetof(UIWidgetMenuItem, field_3c) == 0x3c);
static_assert(offsetof(UIWidgetMenuItem, field_40) == 0x40);
static_assert(offsetof(UIWidgetMenuItem, field_44) == 0x44);
static_assert(offsetof(UIWidgetMenuItem, field_48) == 0x48);
}  // namespace nfs::frontend
