#pragma once

namespace nfs::init {

// The two game-flow steps borrow existing loader and receiver state. They do
// not construct that state or describe its complete lifetime.
class GameLoadCompletion {
public:
    static unsigned Finish();
    static unsigned WaitForSimulation();
    static void RememberDemoExitCode(unsigned code);

private:
    static void DrainCarLoads();
    static void ReleaseTransientMemory();
    static void ResetLoadClock();
    static void ClearLoadingScreen();
    static void FinalizeReceivers();
    static unsigned SnapshotCompletedMemory();
};

}  // namespace nfs::init
