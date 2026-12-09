#pragma once
#include "game/math/curves/parameter_graph.h"
namespace nfs::car {
struct RacerClutchTuning {
    float gain;
    math::ParameterGraphPoint lowGearDragPoints[5];
};
// Original mutable 8F8D9C / 8F8DC8 / 8F8FD8 storage and its interior alias.
extern RacerClutchTuning racerClutchTuning;
extern float racerClutchGap;
extern math::ParameterGraph racerLowGearDragGraph;
} // namespace nfs::car
