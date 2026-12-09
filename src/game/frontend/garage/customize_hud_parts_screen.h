#pragma once

#include <cstddef>
#include "core/original.h"
#include "game/frontend/garage/customization_parts_screen.h"

namespace nfs::frontend {
void NFS_THISCALL HandleShowcaseList_7b7380(void*, unsigned, void*, void*, void*);

// Concrete HUD parts screen. Streaming continuations keep their physical ABI.
struct __attribute__((may_alias)) CustomizeHudPartsScreen {
    union {
        struct {
            CustomizationPartsScreen parts;
            unsigned gaugeProbeIndex;
            unsigned char unk_1c0[4];
            int tachometerCeiling;
            unsigned char retainHudPacks;
            unsigned char unk_1c9[3];
        };
        struct {
            unsigned char pad_0[0x10];
            void* field_10;
            unsigned char pad_14[0xd8];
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
            unsigned char pad_12a[0x22];
            unsigned field_14c;
            unsigned char pad_150[0xc];
            unsigned field_15c;
            unsigned char pad_160[0x54];
            unsigned char field_1b4;
            unsigned char pad_1b5[0x3];
            int field_1b8;
            unsigned field_1bc;
            unsigned char pad_1c0[0x4];
            unsigned field_1c4;
            unsigned char field_1c8;
        };
    };
    CustomizeHudPartsScreen* Initialize(void* setup);
    void Destroy();
    static CustomizeHudPartsScreen* Create(void* setup);
    void FillOptions();
    void Refresh();
    void RefreshTachometer();
    void RefreshColors();
    void BeginGaugeProbe();
    void ShowHud();
    void HandleMessage(unsigned message, void* first, void* second, void* third);

private:
    static CustomizeHudPartsScreen* CreateArgument(void* const& setup);
    void HandleMessageArguments(unsigned message, void* const& first,
                                void* const& second, void* const& third);
    friend void NFS_THISCALL HandleShowcaseList_7b7380(void*, unsigned, void*, void*, void*);
};
static_assert(sizeof(CustomizeHudPartsScreen) == 0x1cc);
static_assert(offsetof(CustomizeHudPartsScreen, parts) == 0);
static_assert(offsetof(CustomizeHudPartsScreen, gaugeProbeIndex) == 0x1bc);
static_assert(offsetof(CustomizeHudPartsScreen, tachometerCeiling) == 0x1c4);
static_assert(offsetof(CustomizeHudPartsScreen, retainHudPacks) == 0x1c8);
static_assert(offsetof(CustomizeHudPartsScreen, field_10) == 0x10);
static_assert(offsetof(CustomizeHudPartsScreen, field_ec) == 0xec);
static_assert(offsetof(CustomizeHudPartsScreen, field_110) == 0x110);
static_assert(offsetof(CustomizeHudPartsScreen, field_119) == 0x119);
static_assert(offsetof(CustomizeHudPartsScreen, field_11a) == 0x11a);
static_assert(offsetof(CustomizeHudPartsScreen, field_11c) == 0x11c);
static_assert(offsetof(CustomizeHudPartsScreen, field_129) == 0x129);
static_assert(offsetof(CustomizeHudPartsScreen, field_14c) == 0x14c);
static_assert(offsetof(CustomizeHudPartsScreen, field_15c) == 0x15c);
static_assert(offsetof(CustomizeHudPartsScreen, field_1b4) == 0x1b4);
static_assert(offsetof(CustomizeHudPartsScreen, field_1b8) == 0x1b8);
static_assert(offsetof(CustomizeHudPartsScreen, field_1bc) == 0x1bc);
static_assert(offsetof(CustomizeHudPartsScreen, field_1c4) == 0x1c4);
static_assert(offsetof(CustomizeHudPartsScreen, field_1c8) == 0x1c8);

}  // namespace nfs::frontend
