#pragma once

#include "core/original_data/copy.h"
#include "core/original_data/location.h"

namespace nfs::copy::raw {
extern unsigned char behaviorTransformNoticeTable[] __asm__("behaviorTransformNoticeTable");
}  // namespace nfs::copy::raw

namespace nfs::message {

using BehaviorTransformNoticeTable = NfsCodePtr[6];
static_assert(sizeof(BehaviorTransformNoticeTable) == 0x18);

inline constexpr copy::Location<copy::raw::behaviorTransformNoticeTable, 0, 0x008a9478u>
    kBehaviorTransformNoticeTable{};

}  // namespace nfs::message
