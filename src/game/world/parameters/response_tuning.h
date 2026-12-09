#pragma once

#include <cstddef>
#include <cstdint>

namespace nfs::world {

struct ResponseGraphSettings {
    std::int32_t minimumCheatThreshold;
    std::byte unk_04[4];
    float graph[16];
};

static_assert(offsetof(ResponseGraphSettings, graph) == 0x8);
static_assert(sizeof(ResponseGraphSettings) == 0x48);

using ResponseRemapTable = float[4];
static_assert(sizeof(ResponseRemapTable) == 0x10);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern ResponseGraphSettings responseGraphSettings;
extern ResponseRemapTable responseRemapRates;
#endif

inline ResponseGraphSettings& ResponseGraph() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return responseGraphSettings;
#else
    return *reinterpret_cast<ResponseGraphSettings*>(0x009032A8u);
#endif
}

inline ResponseRemapTable& ResponseRemapRates() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return responseRemapRates;
#else
    return *reinterpret_cast<ResponseRemapTable*>(0x00905DE8u);
#endif
}

}  // namespace nfs::world
