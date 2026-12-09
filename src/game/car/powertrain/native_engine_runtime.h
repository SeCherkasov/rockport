#pragma once
#include "game/car/powertrain/native_racer.h"
namespace nfs::car {
struct EngineDragster;
// Binds the numerical protocol on already constructed native state. Owner,
// control, wheels and attribute records remain the caller's actual objects.
void BindEngineNumerics(EngineRacer&, ShiftEventSink&);
void BindEngineNumerics(EngineDragster&, ShiftEventSink&);
} // namespace nfs::car
