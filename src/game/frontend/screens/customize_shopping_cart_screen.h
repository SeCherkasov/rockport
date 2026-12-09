#pragma once

#include <cstddef>
#include "core/original.h"
#include "game/frontend/screens/uiwidgetmenu.h"
#include "game/frontend/widgets/heat_level_meter.h"

namespace nfs::frontend {
void NFS_THISCALL AddWidget_7b09f0(void*, unsigned);
}
namespace nfs::frontend {

// The shopping-cart screen owns its menu items; pending-part records and
// package widgets retain their existing external lifetime policies.
struct __attribute__((may_alias)) CustomizeShoppingCartScreen {
    union {
        UIWidgetMenu menu;
        struct {
            unsigned field_0;
            unsigned char pad_4[0xc];
            void* field_10;
            unsigned char pad_14[0x18];
            void* field_2c;
            unsigned char pad_30[4];
            void* field_34;
            unsigned char pad_38[0xec];
        };
    };
    union { HeatLevelMeter heatMeter; unsigned field_124; };

    CustomizeShoppingCartScreen* Initialize(void* setup);
    void Destroy();
    static CustomizeShoppingCartScreen* NFS_THISCALL DestroyEntry(CustomizeShoppingCartScreen*);
    static CustomizeShoppingCartScreen* Create(void* setup);
    void Refresh();
    void UpdateDetails();
    void AppendPendingPart(void* part);
    void ResetSelection();
    void ToggleSelectedPart();
    void PublishCounts();
    static bool CanAfford();
    void HandleMessage(unsigned message, void* payload, unsigned third, unsigned fourth);

private:
    static CustomizeShoppingCartScreen* CreateArgument(void* const& setup);
    void AppendPendingPartArgument(const unsigned& part);
    friend void NFS_THISCALL AddWidget_7b09f0(void*, unsigned);
};
static_assert(sizeof(CustomizeShoppingCartScreen) == 0x174);
static_assert(offsetof(CustomizeShoppingCartScreen, menu) == 0);
static_assert(offsetof(CustomizeShoppingCartScreen, field_0) == 0);
static_assert(offsetof(CustomizeShoppingCartScreen, field_10) == 0x10);
static_assert(offsetof(CustomizeShoppingCartScreen, field_2c) == 0x2c);
static_assert(offsetof(CustomizeShoppingCartScreen, field_34) == 0x34);
static_assert(offsetof(CustomizeShoppingCartScreen, heatMeter) == 0x124);
static_assert(offsetof(CustomizeShoppingCartScreen, field_124) == 0x124);
}  // namespace nfs::frontend
