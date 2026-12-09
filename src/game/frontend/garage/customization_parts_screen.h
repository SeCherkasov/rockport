#pragma once

#include <cstddef>
#include "core/original.h"
#include "game/frontend/screens/icon_scroller_menu.h"
#include "game/frontend/widgets/heat_meter_panel.h"
#include "game/frontend/widgets/icon_panel_item.h"

namespace nfs::frontend {
void NFS_THISCALL Rebuild_7b1620(void*);
void* NFS_THISCALL FindElement_7b1830(void*, void*);
void NFS_THISCALL AddItem_7b1740(void*, unsigned, unsigned, void*, void*, unsigned, unsigned);
void NFS_THISCALL HandleShowcaseBase_7b7080(void*, unsigned, void*, void*, void*);

// The row allocated by this screen; record and payload cleanup remain external.
struct __attribute__((may_alias)) CustomizationPartRow {
    IconPanelItem item;
    void* record;
    unsigned optionWord;
};
static_assert(sizeof(CustomizationPartRow) == 0x54);
static_assert(offsetof(CustomizationPartRow, record) == 0x4c);
static_assert(offsetof(CustomizationPartRow, optionWord) == 0x50);

// Observed abstract screen prefix. The concrete allocation and slot14 provider
// belong to derived screens; the table's slot10 remains a purecall boundary.
struct __attribute__((may_alias)) CustomizationPartsScreen {
    union {
        struct {
            IconScrollerMenu menu;
            unsigned category;
            union { int subcategory; unsigned subcategoryWord; };
            CustomizationPartRow* adoptedRow;
            HeatMeterPanel details;
            unsigned char closePending;
            unsigned char unk_1b5[3];
            unsigned closeTick;
        };
        struct {
            unsigned field_0;
            unsigned char pad_4[0xc];
            void* field_10;
            unsigned char pad_14[0x24];
            void* field_38;
            unsigned char pad_3c[0xb0];
            int field_ec;
            unsigned char pad_f0[0x20];
            unsigned field_110;
            unsigned char pad_114[0x5];
            unsigned char field_119;
            unsigned char field_11a;
            unsigned char pad_11b[0x1];
            unsigned char field_11c;
            unsigned char pad_11d[0xc];
            unsigned char field_129;
            unsigned char pad_12a[0x1e];
            unsigned field_148;
            unsigned field_14c;
            void* field_150;
            unsigned field_154;
            unsigned char pad_158[0x9];
            unsigned char field_161;
            unsigned char pad_162[0x2];
            unsigned field_164;
            unsigned char pad_168[0x4c];
            unsigned char field_1b4;
            unsigned char pad_1b5[0x3];
            unsigned field_1b8;
        };
    };

    CustomizationPartsScreen* Initialize(const void* setup);
    void Destroy();
    void Rebuild();
    static void* NFS_THISCALL SelectedRecord(CustomizationPartsScreen*);
    void* FindMarkedRecord();
    CustomizationPartRow* FindRowForRecord(void* record);
    void AppendPart(void* record, unsigned key, void* payload, void* secondaryPayload,
                    unsigned option, unsigned char flag);
    void HandleMessage(unsigned message, void* first, void* second, void* third);

private:
    CustomizationPartRow* FindRowForRecordArgument(void* const& record);
    void AppendPartArguments(const unsigned& record, const unsigned& key,
        void* const& payload, void* const& secondaryPayload,
        const unsigned& option, const unsigned& flag);
    void HandleMessageArguments(unsigned message, void* const& first,
                                void* const& second, void* const& third);
    friend void* NFS_THISCALL FindElement_7b1830(void*, void*);
    friend void NFS_THISCALL AddItem_7b1740(void*, unsigned, unsigned, void*, void*, unsigned, unsigned);
    friend void NFS_THISCALL HandleShowcaseBase_7b7080(void*, unsigned, void*, void*, void*);
};
static_assert(sizeof(CustomizationPartsScreen) == 0x1bc);
static_assert(offsetof(CustomizationPartsScreen, category) == 0x148);
static_assert(offsetof(CustomizationPartsScreen, subcategory) == 0x14c);
static_assert(offsetof(CustomizationPartsScreen, adoptedRow) == 0x150);
static_assert(offsetof(CustomizationPartsScreen, details) == 0x154);
static_assert(offsetof(CustomizationPartsScreen, closePending) == 0x1b4);
static_assert(offsetof(CustomizationPartsScreen, closeTick) == 0x1b8);
static_assert(offsetof(CustomizationPartsScreen, field_0) == 0x0);
static_assert(offsetof(CustomizationPartsScreen, field_10) == 0x10);
static_assert(offsetof(CustomizationPartsScreen, field_38) == 0x38);
static_assert(offsetof(CustomizationPartsScreen, field_ec) == 0xec);
static_assert(offsetof(CustomizationPartsScreen, field_110) == 0x110);
static_assert(offsetof(CustomizationPartsScreen, field_119) == 0x119);
static_assert(offsetof(CustomizationPartsScreen, field_11a) == 0x11a);
static_assert(offsetof(CustomizationPartsScreen, field_11c) == 0x11c);
static_assert(offsetof(CustomizationPartsScreen, field_129) == 0x129);
static_assert(offsetof(CustomizationPartsScreen, field_148) == 0x148);
static_assert(offsetof(CustomizationPartsScreen, field_14c) == 0x14c);
static_assert(offsetof(CustomizationPartsScreen, field_150) == 0x150);
static_assert(offsetof(CustomizationPartsScreen, field_154) == 0x154);
static_assert(offsetof(CustomizationPartsScreen, field_161) == 0x161);
static_assert(offsetof(CustomizationPartsScreen, field_164) == 0x164);
static_assert(offsetof(CustomizationPartsScreen, field_1b4) == 0x1b4);
static_assert(offsetof(CustomizationPartsScreen, field_1b8) == 0x1b8);
}  // namespace nfs::frontend
