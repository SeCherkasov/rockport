#pragma once
#include "game/ai/pursuit/aiperpvehicle.h"
namespace nfs::ai {
struct PerpVehicleStateEntry {
    __attribute__((noipa)) static AIPerpVehicle* Build(AIPerpVehicle*, volatile unsigned*);
    __attribute__((noipa)) static unsigned Hidden(AIPerpVehicle*, const volatile unsigned*, unsigned);
};
}  // namespace nfs::ai
