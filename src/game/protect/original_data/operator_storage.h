#pragma once

#include "core/original_data/copy.h"
#include "game/protect/value.h"

namespace nfs::protect {

struct OperatorContextPrefix {
    std::uint32_t unknown_00;
    std::uint8_t unknown_04[176];
    std::uint32_t unknown_b4[3];
};

// The original region loader encodes zero as a fixed sentinel. Its last key
// word at 0x008FBC8C also starts a legacy label; splitting the key at that
// label changes the sentinel when the linker moves either fragment.
struct RegionOperatorStorage {
    OperatorContextPrefix regionContext;
    Keys regionKeys;
    std::uint32_t hookWords[2];
    std::uint8_t unknown_100[128];
    std::uint32_t hookArgument;
    OperatorContextPrefix gameplayContext;
    Keys gameplayKeys;
};

static_assert(sizeof(OperatorContextPrefix) == 0xc0);
static_assert(sizeof(Keys) == 0x38);
static_assert(offsetof(RegionOperatorStorage, regionKeys) == 0xc0);
static_assert(offsetof(RegionOperatorStorage, regionKeys) + offsetof(Keys, mul_34) == 0xf4);
static_assert(offsetof(RegionOperatorStorage, hookWords) == 0xf8);
static_assert(offsetof(RegionOperatorStorage, hookArgument) == 0x180);
static_assert(offsetof(RegionOperatorStorage, gameplayContext) == 0x184);
static_assert(offsetof(RegionOperatorStorage, gameplayKeys) == 0x244);
static_assert(sizeof(RegionOperatorStorage) == 0x27c);

extern RegionOperatorStorage NFS_COPY_NAME(regionOperatorStorage);

}  // namespace nfs::protect
