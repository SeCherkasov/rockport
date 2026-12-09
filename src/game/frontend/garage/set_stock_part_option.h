#pragma once

#include <cstddef>

#include "game/frontend/widgets/icon_panel_item.h"

namespace nfs::frontend {

// The native object is known through +0x58; no total size is asserted.
struct __attribute__((may_alias)) SetStockPartOption {
    IconPanelItem base;
    unsigned field_4c;
    unsigned field_50;
    unsigned field_54;
    void* field_58;

    SetStockPartOption* Initialize(void* owned, unsigned key, unsigned value);
    void Destroy();
    SetStockPartOption* DeleteIncoming(const volatile unsigned* actualFlags);
    static void NFS_THISCALL DestroyStorage(SetStockPartOption* self)
        __attribute__((noipa, force_align_arg_pointer));
};

static_assert(offsetof(SetStockPartOption, base) == 0x0);
static_assert(offsetof(SetStockPartOption, field_4c) == 0x4c);
static_assert(offsetof(SetStockPartOption, field_50) == 0x50);
static_assert(offsetof(SetStockPartOption, field_54) == 0x54);
static_assert(offsetof(SetStockPartOption, field_58) == 0x58);

}  // namespace nfs::frontend
