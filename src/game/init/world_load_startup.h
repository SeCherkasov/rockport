#pragma once

namespace nfs::init {

// Initializes world systems at process startup and enters the existing world
// after track loading. World, simulation and
// visual-treatment storage retain their accepted owners and allocation rules.
class WorldLoadStartup {
public:
    static unsigned Begin();
    static unsigned InitializeSystems();

private:
    static void InitializeScheduler();
    static void InitializeWorldData();
    static void InitializeVehicleResources();
    static void InitializeSceneServices();
    static unsigned CompleteSystemInitialization();
    struct WorldAdmission;
    static void DismissFrontend();
    static void StartWorldServices();
    static void ConstructWorld(void* payload);
    static void UnwindWorld(void* payload);
    static void* AllocateWorld();
    static unsigned ChooseMode(unsigned quickSession);
    static const char* ChooseName();
    static void InitializeSimulation(unsigned mode, const char* name);
    static unsigned ResetVisualTreatment();
    static void PublishSimulationWait(unsigned rawScope);
};

}  // namespace nfs::init
