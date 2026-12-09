#pragma once

#include <cstddef>
#include "core/original.h"
#include "game/frontend/widgets/icon_panel_item.h"

namespace nfs::frontend {
struct __attribute__((may_alias)) CustomizePartOption {
    IconPanelItem item;
    void* selectedRecord;
    unsigned unk_21c;

    void Destroy();
    static void NFS_THISCALL DestroyStorage(void* option)
        __attribute__((noipa, force_align_arg_pointer));
};

static_assert(offsetof(CustomizePartOption, selectedRecord) == 0x4c);
static_assert(offsetof(CustomizePartOption, unk_21c) == 0x50);
static_assert(sizeof(CustomizePartOption) == 0x54);
}  // namespace nfs::frontend
