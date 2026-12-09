#pragma once
#include "game/ai/vehicles/pedal_control.h"
namespace nfs::ai {
struct VehicleDriverState {
    const volatile unsigned char& channels;
    const volatile unsigned& targetSpeed;
    const volatile float* destination;
    volatile unsigned& reverseTimer;
    volatile unsigned char& reverseSelection;
    volatile unsigned char& turning;
};
struct VehicleDriverSource {
    void* context;
    void* (*controls)(void*);
    void (*gas)(void*, unsigned);
    void (*brake)(void*, unsigned);
    void (*handbrake)(void*, unsigned);
    void (*auxiliary)(void*, unsigned);
    void (*steering)(void*, unsigned);
    void* (*pulse)(void*);
    float (*evidence)(void*);
    VehicleControlTail (*gasSlot)(void*);
    VehicleControlTail (*brakeSlot)(void*);
    VehicleControlTail (*handbrakeSlot)(void*);
    void* (*gear)(void*);
    bool (*reversing)(void*);
    int (*gearKind)(void*);
    void (*setGear)(void*, unsigned);
    VehicleControlTail (*gearSlot)(void*);
    void* (*vehicle)(void*);
    void* (*state)(void* vehicle);
    int (*stateKind)(void*);
    unsigned char (*stateEngaged)(void*);
    math::Calculation (*stateSpeed)(void*);
    bool (*player)(void* vehicle);
    void* (*target)(void*);
    const float* (*position)(void* target);
    const float* (*matrix)(void* target);
    void* (*body)(void* vehicle);
    math::Calculation (*bodySpeed)(void*);
    void* (*navigation)(void* vehicle);
    void (*updateOcclusion)(void* nav);
    const void* (*vehicleTable)(void* vehicle);
    const float* (*occludedPosition)(void* nav);
    void (*setPoint)(void* vehicle, const void* heldTable, const float*);
    void* (*rate)(void*);
    math::Calculation (*period)(void* rate);
};
struct VehicleDriverTuning {
    float reverseDot, awayDot, radiansPerTurn;
};
VehicleControlTail SelectVehiclePedalOutput(const VehicleDriverState&, const VehicleDriverSource&);
void PublishVehiclePedalOutput(volatile unsigned& incoming, const VehicleDriverState&,
                               const VehicleDriverSource&);
VehicleControlTail SelectVehicleReverseExpiry(const volatile unsigned& elapsed, const VehicleDriverState&,
                                              const VehicleDriverSource&);
void PublishVehicleReverseExpiry(volatile unsigned& elapsed, const VehicleDriverState&,
                                 const VehicleDriverSource&);
void UpdateVehicleReverseSelection(const VehicleDriverState&, const VehicleDriverSource&,
                                   const VehicleDriverTuning&);
void UpdateVehicleSteering(const VehicleDriverState&, const VehicleDriverSource&, const VehicleDriverTuning&);
} // namespace nfs::ai
