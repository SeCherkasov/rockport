#pragma once

#include <cstddef>
#include "game/frontend/garage/customize_part_option.h"
#include "game/frontend/garage/selectable_part_record.h"

namespace nfs::frontend {

// Garage option with the 0x008B7D4C table, allocated by 0x007B7A50.
struct __attribute__((may_alias)) SelectablePartListOption {
    CustomizePartOption base;
    void* kind;
    SelectablePartList parts;
    unsigned unk_60;

    void Destroy();
};
static_assert(offsetof(SelectablePartListOption, base) == 0);
static_assert(offsetof(SelectablePartListOption, kind) == 0x54);
static_assert(offsetof(SelectablePartListOption, parts) == 0x58);
static_assert(offsetof(SelectablePartListOption, unk_60) == 0x60);
static_assert(sizeof(SelectablePartListOption) == 0x64);

}  // namespace nfs::frontend
