// The 32-bit process must keep diagnostic output beyond the 2 GiB boundary.
// Keep the large-file ABI local to this translation unit.
#define _FILE_OFFSET_BITS 64

#include "core/log.h"

#include <limits.h>
#define MAX_PATH PATH_MAX
static void OutputDebugStringA(const char*);

#include <cstdarg>
#include <cstdio>

#include "core/paths.h"

static void OutputDebugStringA(const char* text) { fputs(text, stderr); }

namespace nfs {
namespace {

FILE* g_file = nullptr;

void Write(const char* level, const char* fmt, va_list args) {
    char message[1024];
    vsnprintf(message, sizeof(message), fmt, args);

    char line[1152];
    snprintf(line, sizeof(line), "[%-5s] %s\n", level, message);

    if (g_file != nullptr) {
        fputs(line, g_file);
        // Without a buffer flush, a crash of the game takes the last lines
        // with it — exactly the ones the log is read for.
        fflush(g_file);
    }
    OutputDebugStringA(line);
}

}  // namespace

void LogInit() {
    if (g_file != nullptr) {
        return;
    }
    char path[MAX_PATH];
    PathNextToModule(NFS_FILE_STEM ".log", path, sizeof(path));

    // The previous run is kept as .log.prev instead of being written over.
    // A defect caught while playing is followed by starting the game again
    // more often than not -- to check, to show, or out of habit -- and until
    // 19 September 2026 that second start silently took the evidence of the
    // first one with it.
    char kept[MAX_PATH];
    PathNextToModule(NFS_FILE_STEM ".log.prev", kept, sizeof(kept));
    remove(kept);
    rename(path, kept);

    g_file = fopen(path, "w");
    LogInfo("=== " NFS_FILE_STEM " ===");
}

void LogShutdown() {
    if (g_file != nullptr) {
        fclose(g_file);
        g_file = nullptr;
    }
}

#define NFS_DEFINE_LOG(fn, level)                 \
    void fn(const char* fmt, ...) {               \
        va_list args;                             \
        va_start(args, fmt);                      \
        Write(level, fmt, args);                  \
        va_end(args);                             \
    }

NFS_DEFINE_LOG(LogInfo, "info")
NFS_DEFINE_LOG(LogWarn, "warn")
NFS_DEFINE_LOG(LogError, "error")

#undef NFS_DEFINE_LOG

}  // namespace nfs
