#if defined(__x86_64__)
#include "game/car/powertrain/native_racer_tuning.h"
namespace nfs::car {
RacerClutchTuning racerClutchTuning{
    20.0f, {{-10.0f, 1.0f}, {-7.5f, 0.96f}, {-3.5f, 0.925f}, {-0.3f, 0.875f}, {-0.05f, 0.0f}}};
float racerClutchGap = 300.0f;
math::ParameterGraph racerLowGearDragGraph{racerClutchTuning.lowGearDragPoints, 5};
} // namespace nfs::car
#endif
