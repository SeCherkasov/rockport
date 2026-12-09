#pragma once

#include "game/car/vehicles/native_driving_vehicle.h"

namespace nfs::race::native {
bool ReadCareerSpawn(const std::filesystem::path& root, std::span<const std::uint8_t> profile,
                     car::DrivingPose& spawn, std::string& error,bool safehouseExit=false);
}
