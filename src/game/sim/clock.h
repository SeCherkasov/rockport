#pragma once

namespace nfs::sim {

// Simulation time advances with completed simulation steps, independently of
// rendering and loading frames. Storage remains shared with serialized state.
class SimulationClock {
public:
    static float ElapsedSeconds();
    static float StepSeconds();
    static float FrameSeconds();
    static float TimeScale();
    static unsigned CallCount();
    static unsigned Tick();
    static void AdvanceStep(unsigned secondsBits);
    static void ResetFrameProfile();
};

// The world publishes animation time once, then consumes it at frame end.
// Its fixed tick counters and fractional carry retain the original units.
class WorldClock {
public:
    static void PrepareEncoded(unsigned secondsBits);
    static void PublishAnimation(float seconds);
    static void Advance();
};

}  // namespace nfs::sim
