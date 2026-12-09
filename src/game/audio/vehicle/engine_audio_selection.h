#pragma once

namespace nfs::audio {

struct VehicleSoundState;

// Chooses the engine-audio collection for the vehicle's current upgrade level.
class EngineAudioSelection final {
public:
    static unsigned Select(VehicleSoundState* vehicle, int upgrade)
        __attribute__((naked, noinline));

private:
    struct Selection;
    static unsigned SelectBorrowed(const volatile unsigned* arguments);
    static void Resolve(void* payload);
    static void ReleaseOnUnwind(void* payload);
};

}  // namespace nfs::audio
