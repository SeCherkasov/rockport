#pragma once

#include <cstddef>
#include "game/frontend/widgets/heat_level_meter.h"
#include "core/original.h"
#include "game/frontend/screens/icon_scroller_menu.h"
#include "game/frontend/widgets/icon_panel_item.h"

namespace nfs::frontend {
void* NFS_THISCALL ConstructHeatMeterPanel_7bb3e0(void*, void*);
int NFS_THISCALL AddBindingRow_7bb560(void*, unsigned, unsigned, unsigned, unsigned);
void NFS_THISCALL RouteShowcaseMessage_7bb680(void*, unsigned, unsigned, unsigned, unsigned);
void* NFS_THISCALL ConstructBindingRow_7a9fe0(void*, unsigned, unsigned, unsigned, unsigned, unsigned);

using CustomizeHeatMeterState = HeatLevelMeter;


// Common observed prefix of the customization screens; allocation is external.
struct __attribute__((may_alias)) CustomizeScreen {
    IconScrollerMenu menu;
    unsigned char loadRequested;
    unsigned char unk_149[3];
    unsigned returnPackageWord;
    unsigned category;
    union { int initialSelection; unsigned initialSelectionWord; };
    CustomizeHeatMeterState heatMeter;

    CustomizeScreen* Initialize(void* record);
    void Destroy();
    static void* NFS_THISCALL DestroyEntry(CustomizeScreen*);
    void Refresh();
    void QueueSelectedCategoryParts();
    void HandleMessage(unsigned message, unsigned first, unsigned second, unsigned third);
    int AppendOption(unsigned data, unsigned name, unsigned help, unsigned action);

private:
    CustomizeScreen* InitializeArgument(void*& record);
    int AppendOptionArguments(const unsigned& data, const unsigned& name,
                              const unsigned& help, unsigned& action);
    void HandleMessageArguments(const unsigned& message, const unsigned& first,
                                const unsigned& second, const unsigned& third);
    friend void* NFS_THISCALL ConstructHeatMeterPanel_7bb3e0(void*, void*);
    friend int NFS_THISCALL AddBindingRow_7bb560(void*, unsigned, unsigned, unsigned, unsigned);
    friend void NFS_THISCALL RouteShowcaseMessage_7bb680(void*, unsigned, unsigned, unsigned, unsigned);
};
static_assert(sizeof(CustomizeScreen) == 0x1a8);
static_assert(offsetof(CustomizeScreen, loadRequested) == 0x148);
static_assert(offsetof(CustomizeScreen, returnPackageWord) == 0x14c);
static_assert(offsetof(CustomizeScreen, category) == 0x150);
static_assert(offsetof(CustomizeScreen, initialSelection) == 0x154);
static_assert(offsetof(CustomizeScreen, heatMeter) == 0x158);
static_assert(offsetof(CustomizeHeatMeterState, indicatorObject) == 0x4c);

struct __attribute__((may_alias)) CustomizeMainOption {
    union {
        struct {
            IconPanelItem item;
            unsigned data;
            unsigned combinedKey;
            int status;
        };
        struct {
            unsigned field_0;
            unsigned char pad_4[0x48];
            unsigned field_4c;
            unsigned field_50;
            int field_54;
        };
    };

    CustomizeMainOption* Initialize(unsigned data, unsigned name, unsigned help,
                                    unsigned action, unsigned group);
    unsigned React(const volatile unsigned* actualArguments, unsigned entryEax);
    static unsigned NFS_THISCALL ReactEntry(CustomizeMainOption*, unsigned,
        unsigned, unsigned, unsigned, unsigned) __attribute__((naked, noipa));

private:
    CustomizeMainOption* InitializeArguments(const unsigned& data, const unsigned& name,
        const unsigned& help, const unsigned& action, const unsigned& group);
    friend void* NFS_THISCALL ConstructBindingRow_7a9fe0(void*, unsigned, unsigned, unsigned, unsigned, unsigned);
};
static_assert(sizeof(CustomizeMainOption) == 0x58);
static_assert(offsetof(CustomizeMainOption, data) == 0x4c);
static_assert(offsetof(CustomizeMainOption, combinedKey) == 0x50);
static_assert(offsetof(CustomizeMainOption, status) == 0x54);
}  // namespace nfs::frontend
