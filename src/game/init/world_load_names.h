#pragma once

#include "core/original_data/location.h"

namespace nfs::init::world_load_names {

namespace detail {
inline constexpr char finishedGameLoading[20] = "FinishedGameLoading";
inline constexpr char waitForSimulation[20] = "WaitForSimulation";
inline constexpr char world[8] = "World";
inline constexpr char quickGame[12] = "QuickGame";
inline constexpr char careerGame[12] = "CareerGame";
inline constexpr char onlineGame[12] = "OnlineGame";

template <auto& Name, unsigned ComparisonAddress>
struct NameLocation : copy::Location<Name, 0, ComparisonAddress> {
    static const char* Text() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return Name;
#else
        return reinterpret_cast<const char*>(ComparisonAddress);
#endif
    }
};
}

inline constexpr detail::NameLocation<detail::finishedGameLoading, 0x008a8f0cu> FinishedGameLoading{};
inline constexpr detail::NameLocation<detail::waitForSimulation, 0x008a8f20u> WaitForSimulation{};
inline constexpr detail::NameLocation<detail::world, 0x008a8f34u> World{};
inline constexpr detail::NameLocation<detail::quickGame, 0x008a8f3cu> QuickGame{};
inline constexpr detail::NameLocation<detail::careerGame, 0x008a8f48u> CareerGame{};
inline constexpr detail::NameLocation<detail::onlineGame, 0x008a8f54u> OnlineGame{};

}
