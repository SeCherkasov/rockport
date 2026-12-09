#pragma once
namespace nfs::ai {
struct VehicleDrivingSource {
    void* context;
    void (*reverse)(void*, unsigned);
    void (*steering)(void*, unsigned);
    void (*pedals)(void*, unsigned);
};
void DispatchVehicleDriving(unsigned request, const VehicleDrivingSource&);
struct VehicleDrivingResetSource {
    void* context;
    unsigned (*reset)(void*, unsigned);
};
unsigned ResetVehicleDriving(const VehicleDrivingResetSource&);
int VehicleGoalMatches(unsigned expected, unsigned current);
struct VehicleActionNameSource {
    void* context;
    bool (*nameKey)(void*, unsigned&);
    unsigned (*nullNameKey)(void*);
    unsigned* (*output)(void*);
};
unsigned* ReadVehicleActionName(const VehicleActionNameSource&);
void RequestVehicleControls(volatile unsigned& requests, unsigned channels);
unsigned ClearVehicleReverseOverride(volatile unsigned& timer, volatile unsigned char& turning,
                                     volatile unsigned char& reverseSelection);
struct ReverseOverrideTail {
    void* receiver;
    const void* table;
};
struct ReverseOverrideSource {
    void* context;
    void* (*controller)(void*);
    bool (*enabled)(void* controller);
    const void* (*table)(void* controller);
    void (*setMode)(void* controller, const void* heldTable, unsigned mode);
};
ReverseOverrideTail PrepareVehicleReverseOverride(volatile unsigned& value, volatile unsigned& timer,
                                                  const ReverseOverrideSource&);
void PublishVehicleReverseOverride(volatile unsigned& value, volatile unsigned& timer,
                                   const ReverseOverrideSource&);
} // namespace nfs::ai
