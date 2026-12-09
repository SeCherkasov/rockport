#pragma once

#include <cstdint>

namespace nfs::copy {

// Nonzero selects the same skid, sound and camera branches as the session mode.
// Preserve the stock word and its zero initial state.
extern std::uint32_t raceEffectModeOverride __asm__("raceEffectModeOverride");

namespace raw {
extern unsigned char raceEffectModeOverride[] __asm__("raceEffectModeOverride");
}

namespace at {
inline constexpr unsigned raceEffectModeOverride = 0x009B0894u;
}

}  // namespace nfs::copy
