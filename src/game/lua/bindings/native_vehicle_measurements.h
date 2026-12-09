#pragma once
#include "game/math/calculation.h"
#include "game/lua/values/numeric_runtime.h"

namespace nfs::lua {
// Borrowed object/vtable services. Vector getters copy existing raw words;
// the provider supplies live objects and owns their lifetime and lookup.
struct VehicleMeasurementSource {
    void* context;
    void* (*body)(void*, void* object);
    math::Calculation (*speed)(void*, void* body);
    void (*forward)(void*, void* body, float* output);
    const volatile unsigned* (*positionWords)(void*, void* object);
    void (*direction)(void*, void* target, float* output);
    void (*position)(void*, void* target, float* output);
};
class ScriptVehicleOperations final {
public:
    static math::Calculation SpeedKmh(void*, const VehicleMeasurementSource&);
    static math::Calculation ForwardAlignment(void*, void*, const VehicleMeasurementSource&);
    static math::Calculation DistanceToRuntimeObject(void*, void*, const VehicleMeasurementSource&);
};
enum class VehicleMeasurement { SpeedKmh, ForwardAlignment, Distance };
struct VehicleMeasurementBinding {
    void* context;
    VehicleMeasurement (*function)(void*);
    void* (*simulationObject)(void*, unsigned index);
    void* (*object)(void*, unsigned index);
};
// Real NumberFromSimulationObject/NumberFromSimulationObjectAndObject path.
// Closure unboxing is an owner service; calculation and F32 publication are here.
int InvokeVehicleMeasurement(numeric::Stack&, const VehicleMeasurementBinding&,
                             const VehicleMeasurementSource&);
}
