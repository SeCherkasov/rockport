#pragma once

namespace nfs::thread {

// Services attached to the calling thread. Cached handles remain owned by the
// existing thread-handle registry, not by callers of Handle().
class CurrentThread {
public:
    using ExitCallback = int(void* argument, unsigned context);

    static void* Handle();
    static int Priority();
    static unsigned SetPriority(int level);
    static unsigned Sleep(const unsigned* milliseconds);
    static unsigned __attribute__((naked)) InstallExitCallback(ExitCallback* callback, unsigned context);
    static int RunExitCallback(void* argument);
    // Publish the held exit code, release this thread's worker record and TLS
    // handle, then cross the existing CRT thread-exit boundary.
    static unsigned __attribute__((naked, noipa)) Exit(unsigned code);
    static unsigned __attribute__((naked, noipa)) End();
};

}  // namespace nfs::thread
