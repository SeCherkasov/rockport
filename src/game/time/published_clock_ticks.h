#pragma once

#include <cstdint>

namespace nfs::copy {

// Simulation time is replaced on each world step; wall time accumulates deltas.
extern std::int32_t publishedWorldClockTicks __asm__("publishedWorldClockTicks");
extern std::int32_t publishedWallClockTicks __asm__("publishedWallClockTicks");

namespace raw {
extern unsigned char publishedWorldClockTicks[] __asm__("publishedWorldClockTicks");
extern unsigned char publishedWallClockTicks[] __asm__("publishedWallClockTicks");
}
namespace at {
inline constexpr unsigned publishedWorldClockTicks = 0x00925ae8u;
inline constexpr unsigned publishedWallClockTicks = 0x00925b14u;
}

}  // namespace nfs::copy
