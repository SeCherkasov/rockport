#pragma once
#include "game/attrib/render/environment_numeric.h"
#include "game/math/calculation.h"

namespace nfs::attrib {
struct VisualLookEffect {
    const void* attributes;
    float accumulator, span;
    unsigned char worldClock, clearBeforeBound, clearAfterSpan;
};
struct VisualLookTarget {
    const void* attributes;
    float accumulator, current, target;
};
struct VisualLookClock {
    const volatile int* world;
    const volatile int* wall;
    const volatile float* targetProgress;
    bool cinematicActive;
};
struct VisualTreatment {
    float channels[0x184/4];
    const void* firstAttributes;
    const void* secondAttributes;
    VisualLookEffect* effects[4]; // lead, spare, gate, trail
    VisualLookTarget* targets[2];
    float stepped, desaturationOverride, bloomOverride;
    unsigned engaged;
};
math::Calculation SampleVisualLookEffect(VisualLookEffect&, float time,
                                        const VisualLookClock&,
                                        const EnvironmentAttributes&);
float UpdateVisualLookTarget(VisualLookTarget&, const VisualLookClock&,
                             const EnvironmentAttributes&);
void RecordVisualLookLevels(VisualTreatment&, const VisualLookClock&,
                            const EnvironmentAttributes&);
void UpdateVisualTreatment(VisualTreatment&, float time, unsigned char engaged,
                           const VisualLookClock&, const EnvironmentAttributes&,
                           bool consoleColourCurve = false);
} // namespace nfs::attrib
