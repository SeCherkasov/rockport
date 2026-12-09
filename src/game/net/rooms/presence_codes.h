#pragma once

#include <cstddef>
#include <cstdint>

#include "core/opaque.h"

namespace nfs::net {

struct PresenceCodeEntry {
    std::int32_t word;
    std::uint16_t code;
    std::uint16_t reserved;
    const char* text;
};

static_assert(offsetof(PresenceCodeEntry, code) == 4);
static_assert(offsetof(PresenceCodeEntry, text) == 8);
static_assert(sizeof(PresenceCodeEntry) == 12);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
// The shipped executable's first word is zero-filled and never published
// to. Keep the sentinel contract without borrowing adjacent socket state.
inline constexpr PresenceCodeEntry kPresenceCodes[]{{}};
#endif

inline const PresenceCodeEntry* PresenceCodeTable() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return ::nfs::Opaque(kPresenceCodes + 0);
#else
    return ::nfs::OpaqueAt<const PresenceCodeEntry>(0x009c36ecu);
#endif
}

}  // namespace nfs::net
