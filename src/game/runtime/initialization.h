#pragma once

namespace nfs::game {

// Owns the process-wide game service order. This lifetime is distinct from
// loading/unloading a world or starting a race within a running session.
class GameServices {
public:
    // Native 665FC0 retains two cdecl words and the full completion count.
    static unsigned Initialize(int argc, char** argv);
    static void Shutdown();

private:
    static void InitializeMemoryAndStartup(int argc, char** argv);
    static void InitializeServicesAndGlobalData();
    static void InitializeInputAndManagers();
};

}  // namespace nfs::game
