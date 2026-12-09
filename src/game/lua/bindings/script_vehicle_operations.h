#pragma once
#if defined(__x86_64__)
#include "game/lua/bindings/native_vehicle_measurements.h"
#else

namespace nfs::lua {

// Script queries and commands for a simulation object's body and engine.
class ScriptVehicleOperations final {
public:
    static long double SpeedKmh(void* object);
    static long double ForwardAlignment(void* object, void* target);
    static long double DistanceToRuntimeObject(void* object, void* target);
    static void BlowEngine(void* object);
    static void SabotageEngine(void* object, unsigned amount);
    static void SabotageEngineIncoming(volatile unsigned* arguments);
};

} // namespace nfs::lua

#endif
