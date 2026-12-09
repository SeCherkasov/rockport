#pragma once

#include <cstddef>
#include <cstdint>
#include "game/stl/lists/listlink.h"

namespace nfs::world {

// Runtime prefixes from 0x7484A0/0x7484E0, 0x759990 and 0x75B540/0x75B640.
// These prefixes do not establish allocation or static storage extents.
struct WheelSlotRuntimePrefix {
    uint8_t unk_00[8];
    void* field_08;
    uint16_t field_0c;
    uint8_t field_0e;
};
struct WheelLoadedRecordRuntimePrefix {
    uint8_t unk_00[8];
    int32_t field_08;
    int32_t field_0c;
    int32_t field_10;
    uint8_t unk_14[0x40];
    // Eight individual DWORD pointer loads at 0x74850E..0x74857F.
    void* wheel_slots[8];
    int32_t field_74;
    int32_t field_78;
};
struct WheelQueueLinkRuntimePrefix {
    ::nfs::stl::ListLinkPrefix links;
    uint8_t unk_08[0x344];
    WheelLoadedRecordRuntimePrefix* field_34c;
};
static_assert(offsetof(WheelSlotRuntimePrefix, field_08) == 8);
static_assert(offsetof(WheelSlotRuntimePrefix, field_0c) == 0xc);
static_assert(offsetof(WheelSlotRuntimePrefix, field_0e) == 0xe);
static_assert(offsetof(WheelLoadedRecordRuntimePrefix, field_08) == 8);
static_assert(offsetof(WheelLoadedRecordRuntimePrefix, field_0c) == 0xc);
static_assert(offsetof(WheelLoadedRecordRuntimePrefix, field_10) == 0x10);
static_assert(offsetof(WheelLoadedRecordRuntimePrefix, wheel_slots) == 0x54);
static_assert(offsetof(WheelLoadedRecordRuntimePrefix, field_74) == 0x74);
static_assert(offsetof(WheelLoadedRecordRuntimePrefix, field_78) == 0x78);
static_assert(sizeof(WheelLoadedRecordRuntimePrefix) == 0x7c);
static_assert(offsetof(WheelQueueLinkRuntimePrefix, field_34c) == 0x34c);
static_assert(sizeof(WheelQueueLinkRuntimePrefix) == 0x350);

}  // namespace nfs::world
