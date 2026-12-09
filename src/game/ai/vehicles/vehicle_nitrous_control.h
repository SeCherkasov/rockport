#pragma once

namespace nfs::ai {
// Both interfaces are live. The controller may change while the AI queries
// its speed, destination, position and facing.
void UpdateVehicleNitrous(void* vehicleAi, void* volatile& controller, void* (*findAim)(void* simable));
} // namespace nfs::ai
