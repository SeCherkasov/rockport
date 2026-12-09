#pragma once

#include "core/original_data/shared/objects.h"

namespace nfs::copy {

extern uint32_t nisRoadNoiseGate __asm__("nisRoadNoiseGate");

namespace raw {
extern unsigned char nisRoadNoiseGate[] __asm__("nisRoadNoiseGate");
}  // namespace raw

namespace at {
inline constexpr unsigned nisRoadNoiseGate = 0x009B09B0u;
}  // namespace at

}  // namespace nfs::copy
