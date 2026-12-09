#pragma once

// Private boundary for game records that still use the x86 runtime ABI.
// GCC/MinGW or glibc own process startup, argv and the host environment.
namespace nfs::platform {
void InitializeCompatibilityProcessState();
// The Windows filter may use the game thread record after it has been created.
void EnableStartupExceptionFilter();
}  // namespace nfs::platform
