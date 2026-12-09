#pragma once

#include "core/original_data/location.h"

namespace nfs::sim::activity_names {

namespace detail {
inline constexpr char gps[] = "Gps";
inline constexpr char nisListener[] = "NISListenerActivity";
}

inline constexpr copy::Location<detail::gps, 0, 0x00893084u> Gps{};
inline constexpr copy::Location<detail::nisListener, 0, 0x00893b50u> NisListener{};

}  // namespace nfs::sim::activity_names
