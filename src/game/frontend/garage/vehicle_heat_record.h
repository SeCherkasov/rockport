#pragma once

#include "core/original.h"

namespace nfs::frontend {

// Career and temporary tuning records expose the heat in the same float cell.
float NFS_THISCALL ReadVehicleHeat(const void* record);

}  // namespace nfs::frontend
