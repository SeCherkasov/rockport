#pragma once

#include <cstdint>
#include "game/containers/linked_list.h"

namespace nfs::copy {

extern ::nfs::containers::NodeList vehicleOverlapRegistry __asm__("vehicleOverlapRegistry");
extern uint32_t tractorVehicleKindHash __asm__("tractorVehicleKindHash");
extern uint32_t trailerVehicleKindHash __asm__("trailerVehicleKindHash");
extern uint32_t carVehicleKindHash __asm__("carVehicleKindHash");

namespace raw {
extern unsigned char vehicleOverlapRegistry[] __asm__("vehicleOverlapRegistry");
extern unsigned char tractorVehicleKindHash[] __asm__("tractorVehicleKindHash");
extern unsigned char trailerVehicleKindHash[] __asm__("trailerVehicleKindHash");
extern unsigned char carVehicleKindHash[] __asm__("carVehicleKindHash");
}  // namespace raw

namespace at {
inline constexpr unsigned vehicleOverlapRegistry = 0x0092C4E4u;
inline constexpr unsigned tractorVehicleKindHash = 0x0092C4F0u;
inline constexpr unsigned trailerVehicleKindHash = 0x0092C504u;
inline constexpr unsigned carVehicleKindHash = 0x0092C52Cu;
}  // namespace at

}  // namespace nfs::copy
