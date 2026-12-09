#pragma once

#include "core/original_data/location.h"
#include "core/original_data/shared/objects.h"

namespace nfs::ai::dispatch {

// Several class and inherited interface tables occupy each original ABI image.
// A view identifies the owning image and keeps entry offsets within that image.
template <class Image, auto& Symbol, unsigned StockBase>
struct TableImage {
    template <unsigned Offset = 0>
    static constexpr auto Location() {
        static_assert(Offset % sizeof(NfsCodePtr) == 0);
        static_assert(Offset + sizeof(NfsCodePtr) <= sizeof(Image));
        return copy::Location<Symbol, Offset, StockBase + Offset>{};
    }

    template <unsigned Offset = 0>
    static __attribute__((always_inline)) inline Address At() {
        return Location<Offset>().Address();
    }
};

using CopManagerAndVehicleStorage = TableImage<
    copy::Rdata_008918D8, copy::raw::rdata_008918D8, copy::at::rdata_008918D8>;
using PursuitVehiclesAndTraffic = TableImage<
    copy::Rdata_00891F18, copy::raw::rdata_00891F18, copy::at::rdata_00891F18>;
using PursuitAndRaceVehicles = TableImage<
    copy::Rdata_0089223C, copy::raw::rdata_0089223C, copy::at::rdata_0089223C>;

inline constexpr auto kRaceActionFactoryName = NFS_COPY_LOCATION(rdata_008918B0);
inline constexpr auto kTrafficManagerFactoryName = NFS_COPY_LOCATION(rdata_00892228);

}  // namespace nfs::ai::dispatch
