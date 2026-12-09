#pragma once
#include "core/original.h"
#include "game/math/calculation.h"
#include <cstddef>

namespace nfs::ai {
enum class PotentialAttributeClass { Chassis, Tires, Body, Nitrous };
// Runtime handles retain their provider's own representation. The base pointer
// is native width; neither records nor saved attribute formats are widened.
struct PotentialAttributeHandle {
    const void* volatile base;
    alignas(void*) std::byte storage[32];
};
struct VehiclePotentialServices {
    void* context;
    void* (*findSpeed)(void* context, void* registry);
    const void* (*value)(void* context, void* collection, unsigned key, int index);
    const void* (*handleValue)(void* context, const PotentialAttributeHandle&, unsigned key, int index);
    const void* (*defaultValue)(void* context, unsigned size);
    // Successful opens retain one handle; a failed open cleans its own partial
    // state. PhysicsVehicle uses its existing 0x50-byte default record.
    void (*copyVehicle)(void* context, PotentialAttributeHandle&, const void* source);
    // The existing defaults are Chassis 0x74, Tires 0x50, Body 0x108, NOS 0x20.
    void (*bind)(void* context, PotentialAttributeHandle&, const void* reference, PotentialAttributeClass);
    void (*release)(void* context, PotentialAttributeHandle&);
};
namespace potential_interfaces {
using Query = void* NFS_THISCALL(void*);
using Scalar = math::Calculation NFS_THISCALL(void*);
struct VehicleTable {
    void* unknown00[18];
    Query* volatile attributes;
    void* unknown4c[32];
    Query* volatile step;
};
struct Vehicle {
    VehicleTable* volatile table;
    void* volatile interfaces;
};
struct SpeedTable {
    void* unknown00[29];
    Scalar* volatile maximum;
};
struct Speed {
    SpeedTable* volatile table;
};
struct RacerTable {
    void* unknown00[20];
    Query* volatile attributes;
};
struct Racer {
    RacerTable* volatile table;
};
struct Attributes {
    void* unknown00;
    void* volatile instance;
};
struct AttributeInstance {
    void* unknown00;
    void* collection;
};
static_assert(offsetof(VehicleTable, attributes) == 18 * sizeof(void*));
static_assert(offsetof(VehicleTable, step) == 51 * sizeof(void*));
static_assert(offsetof(SpeedTable, maximum) == 29 * sizeof(void*));
} // namespace potential_interfaces
void* MeasureVehiclePotentialGrip(void* storage, void* vehicle, const VehiclePotentialServices& services);
void* MeasureVehiclePotentialNos(float* output, void* vehicle, const VehiclePotentialServices& services);
bool ReadVehiclePotentialSpeed(void* vehicle, math::Calculation& value,
                               const VehiclePotentialServices& services);
#if defined(__i386__)
const VehiclePotentialServices& LegacyVehiclePotentialServices();
#endif
} // namespace nfs::ai
