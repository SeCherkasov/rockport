#pragma once

#include "core/original_data/copy.h"

namespace nfs::memory { struct SlotPool; }

namespace nfs::world {

struct __attribute__((may_alias)) SceneryRecord {
    short holderIndex;
    unsigned short unk_02;
    unsigned short flags;
};

static_assert(sizeof(SceneryRecord) == 6);
static_assert(offsetof(SceneryRecord, flags) == 4);

}  // namespace nfs::world

namespace nfs::copy {

extern memory::SlotPool* skidSetPool __asm__("skidSetPool");

extern world::SceneryRecord* sceneryRecordTable __asm__("sceneryRecordTable");

namespace raw {
extern unsigned char skidSetPool[] __asm__("skidSetPool");
extern unsigned char sceneryRecordTable[] __asm__("sceneryRecordTable");
}  // namespace raw

namespace at {
inline constexpr unsigned skidSetPool = 0x009A39F4u;
inline constexpr unsigned sceneryRecordTable = 0x009A3A64u;
}  // namespace at
}  // namespace nfs::copy
