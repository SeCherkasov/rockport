#pragma once

#include <cstddef>

#include "core/original.h"

namespace nfs::render {

// Prefix accepted by the native relocation entry at 0x004FD5E0.
struct DefragFixer {
    unsigned low;
    unsigned high;
    int rangeCount;
};

struct __attribute__((may_alias)) DefragRange {
    unsigned low;
    unsigned high;
    unsigned delta;
};

struct DefragRelocationMap {
    DefragFixer bounds;
    DefragRange ranges[128];
    unsigned trailingPadding;
};

static_assert(sizeof(DefragRange) == 0x0C);
static_assert(offsetof(DefragRange, high) == 0x04);
static_assert(offsetof(DefragRange, delta) == 0x08);
static_assert(sizeof(DefragFixer) == 0x0C);
static_assert(offsetof(DefragFixer, high) == 0x04);
static_assert(offsetof(DefragFixer, rangeCount) == 0x08);
static_assert(offsetof(DefragRelocationMap, ranges) == 0x0C);
static_assert(offsetof(DefragRelocationMap, trailingPadding) == 0x60C);
static_assert(sizeof(DefragRelocationMap) == 0x610);

DefragRelocationMap& CurrentDefragRelocationMap();
unsigned NFS_THISCALL DefragFixer_Fix(DefragFixer* self, unsigned address);

}  // namespace nfs::render
