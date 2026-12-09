#pragma once

#include <cstddef>
#include "core/original.h"
#include "game/frontend/widgets/ui_widget_menu_item.h"

namespace nfs::frontend {
struct Class_008B751C;

// Observed 0x58-byte menu row. The pending-part node belongs to the garage;
// package widgets and the external base retain their existing lifetime rules.
struct __attribute__((may_alias)) FEShoppingCartItem {
    union {
        UIWidgetMenuItem menuItem;
        struct {
            union { unsigned table; unsigned field_0; };
            union {
                struct {
                    void* next;
                    void* previous;
                    union { float x; unsigned xWord; };
                    union { float y; unsigned yWord; };
                    float dataInset;
                    unsigned unk_18;
                    float backingOffsetX;
                    float backingOffsetY;
                };
                unsigned char pad_4[0x20];
            };
            union { void* backing; void* field_24; };
            unsigned char pad_28[4];
            union { void* name; void* field_2c; };
            union { void* data; void* field_30; };
            union {
                struct {
                    unsigned nameWidth, nameHeight, dataWidth, dataHeight;
                    union { float dataX; unsigned dataXWord; };
                    union { float dataY; unsigned dataYWord; };
                };
                unsigned char pad_34[0x18];
            };
        };
    };
    union { void* image; void* field_4c; };
    union { void* amount; void* field_50; };
    union { Class_008B751C* pendingPart; Class_008B751C* field_54; };

    FEShoppingCartItem* Initialize(Class_008B751C* part);
    static void NFS_THISCALL DestroyEntry(FEShoppingCartItem*);
    void Show();
    void Hide();
    void Layout();
    void SetFocus(unsigned token);
    void RemoveFocus();
    void Refresh();
    void RefreshCaption();

private:
    FEShoppingCartItem* InitializeArgument(const unsigned& part);
    friend void* NFS_THISCALL Construct_7a9f90(void*, unsigned);
};
static_assert(sizeof(FEShoppingCartItem) == 0x58);
static_assert(offsetof(FEShoppingCartItem, menuItem) == 0);
static_assert(offsetof(FEShoppingCartItem, field_0) == 0);
static_assert(offsetof(FEShoppingCartItem, next) == 4);
static_assert(offsetof(FEShoppingCartItem, previous) == 8);
static_assert(offsetof(FEShoppingCartItem, x) == 0xc);
static_assert(offsetof(FEShoppingCartItem, y) == 0x10);
static_assert(offsetof(FEShoppingCartItem, dataInset) == 0x14);
static_assert(offsetof(FEShoppingCartItem, backingOffsetX) == 0x1c);
static_assert(offsetof(FEShoppingCartItem, backingOffsetY) == 0x20);
static_assert(offsetof(FEShoppingCartItem, field_24) == 0x24);
static_assert(offsetof(FEShoppingCartItem, field_2c) == 0x2c);
static_assert(offsetof(FEShoppingCartItem, field_30) == 0x30);
static_assert(offsetof(FEShoppingCartItem, nameWidth) == 0x34);
static_assert(offsetof(FEShoppingCartItem, dataX) == 0x44);
static_assert(offsetof(FEShoppingCartItem, dataY) == 0x48);
static_assert(offsetof(FEShoppingCartItem, field_4c) == 0x4c);
static_assert(offsetof(FEShoppingCartItem, field_50) == 0x50);
static_assert(offsetof(FEShoppingCartItem, field_54) == 0x54);
}  // namespace nfs::frontend
