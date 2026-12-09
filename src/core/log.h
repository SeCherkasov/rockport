#pragma once

// The log is written to nfsmw_decomp.log next to the game and mirrored to the
// debug output. Under Wine the latter is visible in the console the process was
// started from, so no separate fiddling with a console is needed.

namespace nfs {

void LogInit();
void LogShutdown();

void LogInfo(const char* fmt, ...) __attribute__((format(printf, 1, 2)));
void LogWarn(const char* fmt, ...) __attribute__((format(printf, 1, 2)));
void LogError(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

}  // namespace nfs
