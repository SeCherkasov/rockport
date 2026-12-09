#pragma once

#include "core/original.h"
#include "game/net/original_data/objects.h"

namespace nfs::net {

inline void ClearReportingPlayerNames() {
    auto& players = *reinterpret_cast<volatile copy::Bss_009B475C*>(NFS_AT(bss_009B475C));
    for (auto& player : players) {
        player.value[0] = '\0';
    }
    *reinterpret_cast<volatile unsigned char*>(NFS_AT(bss_009B479C)) = 0;
}

inline void ClearReportingState() {
    *reinterpret_cast<volatile char*>(NFS_AT(bss_009B4708)) = '\0';
    *reinterpret_cast<volatile uint32_t*>(NFS_AT(bss_009B4748)) = 0;
    *reinterpret_cast<volatile char*>(NFS_AT(bss_009B474C)) = '\0';
    ClearReportingPlayerNames();
}

}  // namespace nfs::net
