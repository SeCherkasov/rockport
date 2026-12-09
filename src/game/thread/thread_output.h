#pragma once

namespace nfs::thread {

// Formatted developer output and the two destinations in the output table.
class ThreadOutput {
public:
    using Hook = void(const char* format, ...);

    static Hook** CaptureHook(Hook** destination);
    static void Printf(const char* format, ...);
    static void Fatal(const char* format, ...);
    static int PrintConsole(void* channel, const char* text);
    static void PrintDebugger(void* channel, const char* text);
};

}  // namespace nfs::thread
