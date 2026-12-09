#pragma once
#include <array>

namespace nfs::render {
// The legacy sky owner survives transitions between frontend and driving.
struct NativeSkyPhase {
    float phase=0.45f;
    int travel=-1;
};
struct NativeSunVectors {
    std::array<float,4> position{},direction{};
};
NativeSunVectors AdvanceNativeSkyPhase(float elapsed,float limit,float& phase,int& travel);
}
