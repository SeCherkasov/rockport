#pragma once

#include "game/math/calculation.h"

namespace nfs::sim {
struct SimSystem;

// Native bindings for the subsystems whose legacy object layouts are not part
// of the simulation clock. Every callback is required; ownership stays with
// the embedding runtime, and callbacks may replace the system's bindings.
struct NativeSimulationServices {
    void (*collectObjects)();
    void (*collectTasks)();
    unsigned (*frameStamp)();
    unsigned (*readTicker)();
    math::Calculation (*secondsSinceReading)(unsigned);
    void (*runTasks)(unsigned stepBits, unsigned carriedBits);
    void (*fetchCameras)(SimSystem&);
    void (*pauseInput)(SimSystem&, unsigned char);
    void (*simpleDynamics)(unsigned);
    void (*beginDynamics)();
    void (*dynamics)(unsigned);
    void (*trackTargets)();
    void (*updateTriggers)(unsigned);
    void (*updateGrids)();
    void (*advanceSequencers)(unsigned);
    void (*updateWorldInterfaces)();
    void (*updateModels)(unsigned);
    void (*endDynamics)();
    unsigned (*deferFrame)(void (*)(), unsigned, unsigned, unsigned);
};

struct NativeTimePolicy {
    math::Calculation (*scale)(NativeTimePolicy*, unsigned, unsigned);
};
struct NativeModePolicy {
    int (*select)(NativeModePolicy*, int);
    unsigned (*paused)(NativeModePolicy*);
};
struct NativeSystemController {
    void* (*find)(NativeSystemController*, unsigned);
    void* (*release)(NativeSystemController*);
};

// Binary32/word publications retain their original units and update order.
struct SimulationFrameState {
    unsigned tick = 0;
    unsigned callCount = 0;
    float profileSeconds = 0.0f;
    unsigned frameStamp = 0;
    float frameSeconds = 0.0f;
    unsigned deferral = 0;
};
extern SimulationFrameState simulationFrameState;
} // namespace nfs::sim
