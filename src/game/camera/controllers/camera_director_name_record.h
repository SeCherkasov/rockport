#pragma once

#include "game/attrib/keys/attrib_stringkey.h"

#include <cstddef>

namespace nfs::camera {

struct __attribute__((may_alias)) DirectorActionNameRecord {
    attrib::StringKey name;
    unsigned initialized;
};
static_assert(sizeof(attrib::StringKey) == 0x10);
static_assert(offsetof(DirectorActionNameRecord, initialized) == 0x10);
static_assert(sizeof(DirectorActionNameRecord) == 0x14);
static_assert(alignof(DirectorActionNameRecord) == 4);

template <unsigned PaddingWords>
struct DirectorActionNameStorage {
    DirectorActionNameRecord record;
    unsigned unused[PaddingWords];
};
static_assert(sizeof(DirectorActionNameStorage<1>) == 0x18);
static_assert(sizeof(DirectorActionNameStorage<3>) == 0x20);

} // namespace nfs::camera
