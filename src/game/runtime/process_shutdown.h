#pragma once

namespace nfs::runtime {
class ProcessShutdown {
public:
    // quick skips the registered callbacks; returnToCaller leaves the process
    // alive after the fixed cleanup table, as the game's normal main requires.
    static void Run(int code, int quick, int returnToCaller);
    static void Exit(int code);
    static void ExitWithoutRegisteredCallbacks(int code);
    static void ExitHost(unsigned code);
    static bool IsReturningToCaller();
};
}
