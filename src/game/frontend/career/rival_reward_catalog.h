#pragma once

#include <cstddef>

namespace nfs::frontend {

struct RivalRewardRecord {
    unsigned identifier;
    unsigned selectedIcon;
    unsigned rivalAndUnselectedIcon;
    unsigned selectedCaption;
    unsigned unselectedCaption;
    unsigned selectedBody;
    unsigned unselectedBody;
};
static_assert(sizeof(RivalRewardRecord) == 0x1c);
static_assert(offsetof(RivalRewardRecord, selectedIcon) == 0x04);
static_assert(offsetof(RivalRewardRecord, rivalAndUnselectedIcon) == 0x08);
static_assert(offsetof(RivalRewardRecord, selectedCaption) == 0x0c);
static_assert(offsetof(RivalRewardRecord, unselectedCaption) == 0x10);
static_assert(offsetof(RivalRewardRecord, selectedBody) == 0x14);
static_assert(offsetof(RivalRewardRecord, unselectedBody) == 0x18);

class RivalRewardCatalog {
public:
    static unsigned Kind(const char* type,const char* part);
    static RivalRewardRecord* Find(unsigned identifier);
};

} // namespace nfs::frontend
