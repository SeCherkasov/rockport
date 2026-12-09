#pragma once

#include <cstddef>

namespace nfs::audio::codec_detail {

struct CoefficientTables {
    unsigned masks[10];
    float levels[64];
};

static_assert(sizeof(unsigned) == 4 && sizeof(float) == 4);
static_assert(offsetof(CoefficientTables, levels) == 0x28);
static_assert(sizeof(CoefficientTables) == 0x128);

inline constexpr unsigned kShortLevelStart = 16;

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern const CoefficientTables coefficientTables;
#endif

inline const volatile CoefficientTables& Tables() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return coefficientTables;
#else
    return *reinterpret_cast<const volatile CoefficientTables*>(0x0090C930u);
#endif
}

} // namespace nfs::audio::codec_detail
