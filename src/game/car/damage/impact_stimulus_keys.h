#pragma once
#include <cstdint>

namespace nfs::car::detail {
// DamageZoneCatalog::ReadImpactStimulus, 768C00; all seven are used by 669D70.
inline constexpr std::uint32_t impactStimulusKeys[7]{
    0x4867478bu,0xc6c065c5u,0x5b5eef00u,0xa0021482u,
    0x8f96f68bu,0x5bd74b1bu,0x89b3fb50u
};
}
