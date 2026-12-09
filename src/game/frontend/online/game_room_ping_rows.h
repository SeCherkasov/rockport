#pragma once

#include "core/original_data/location.h"
#include "game/frontend/original_data/objects.h"

#include <type_traits>

namespace nfs::frontend {

template <auto Table>
inline constexpr bool usesGameRoomPingRows =
    std::is_same_v<std::remove_cv_t<decltype(Table)>,
                   decltype(NFS_COPY_LOCATION(data_008F32FC))>;

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
inline constexpr unsigned gameRoomPingRowCount =
    sizeof(copy::Data_008F3300::pingRowKeys) / sizeof(unsigned);

inline unsigned GameRoomPingRowKey(unsigned row) {
    // Row zero used the complete announcement word; rows 1–4 are widget keys
    // at a separate address. The following bytes hold mutable player text.
    const volatile auto& announced = copy::data_008F32FC;
    const volatile auto& rows = copy::data_008F3300;
    return row == 0 ? announced : rows.pingRowKeys[row - 1];
}
#endif

} // namespace nfs::frontend
