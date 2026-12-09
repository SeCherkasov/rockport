#pragma once

#include <cstddef>

namespace nfs::frontend {

struct MapIconCategory {
    unsigned kind;
    unsigned visibilityMask;
    const char* itemFormat;
    unsigned groupNameKey;
    unsigned rangeNameKey;
};

static_assert(sizeof(MapIconCategory) == 0x14);
static_assert(offsetof(MapIconCategory, visibilityMask) == 0x04);
static_assert(offsetof(MapIconCategory, itemFormat) == 0x08);
static_assert(offsetof(MapIconCategory, groupNameKey) == 0x0c);
static_assert(offsetof(MapIconCategory, rangeNameKey) == 0x10);

class MapIconCategories {
public:
    static constexpr unsigned Count = 17u;

    static MapIconCategory volatile* Rows();
    static MapIconCategory volatile& FindByMask(unsigned mask);
};

} // namespace nfs::frontend
