#pragma once

#include <cstddef>
#include <cstdint>
#include "core/original.h"
#include "game/stl/lists/listlink.h"

namespace nfs::net {

// Observed receiver prefix; no ownership or complete object extent is inferred.
struct __attribute__((packed, may_alias)) OnlineSessionRuntimePrefix {
    static uint8_t NFS_THISCALL ReadGateFlag(const OnlineSessionRuntimePrefix*);
    static void NFS_THISCALL WriteAvailabilityFlag(OnlineSessionRuntimePrefix*, uint8_t);

    uint32_t field_00;
    uint8_t field_04;
    uint8_t unk_05[3];
    ::nfs::stl::ListLinkPrefix links_08;
    uint8_t field_10;
    uint8_t field_11;
    uint8_t field_12;
};
static_assert(offsetof(OnlineSessionRuntimePrefix, field_04) == 4);
static_assert(offsetof(OnlineSessionRuntimePrefix, links_08) == 8);
static_assert(offsetof(OnlineSessionRuntimePrefix, field_10) == 0x10);
static_assert(offsetof(OnlineSessionRuntimePrefix, field_11) == 0x11);
static_assert(offsetof(OnlineSessionRuntimePrefix, field_12) == 0x12);

// Retail readiness reply at 78B010, distinct from the live availability query.
unsigned char NFS_THISCALL RetailOnlineReady(const OnlineSessionRuntimePrefix*);

}  // namespace nfs::net
