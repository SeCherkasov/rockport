#pragma once
#include "game/ai/vehicles/aivehiclehuman.h"

namespace nfs::ai {
struct AIVehicleHuman::Lifetime {
    AIVehicleHuman* self;
    void* owner;
    volatile int credit;
};
}  // namespace nfs::ai
