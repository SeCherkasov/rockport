#pragma once
#include "game/car/powertrain/powertrain_collection.h"
namespace nfs::car {
struct PowertrainNudge;
// Mandatory collection ownership boundary; all numerical work is in the caller.
struct PowertrainRatingServices {
    void* context;
    void (*copyVehicle)(void*, void* owner, PowertrainCollection*);
    void (*openCurve)(void*, const PowertrainCollection*, unsigned key, PowertrainCollection*);
    void (*openDefaultInduction)(void*, PowertrainCollection*);
    void (*release)(void*, PowertrainCollection*);
};
float PeakInductedTorque(const PowertrainCollection*, const PowertrainCollection*, float* ceiling,
                        const PowertrainNudge* = nullptr);
float PeakInductedHorsepower(const PowertrainCollection*, const PowertrainCollection*,
                            const PowertrainNudge* = nullptr);
// Publishes torque in Nm (the original binary32 1.3558 factor), then horsepower.
void SamplePowertrainRatings(const PowertrainRatingServices&, const PowertrainCollection*,
                            volatile float* ceiling, volatile float* torque, volatile float* horsepower);
#if defined(__i386__)
PowertrainRatingServices OriginalPowertrainRatingServices();
#endif
}
