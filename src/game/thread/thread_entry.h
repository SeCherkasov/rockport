#pragma once

#include "platform/legacy_abi.h"

namespace nfs::thread {
void NoThreadLifecycleHook();
unsigned NFS_PLATFORM_CALL RunStartedThread(void* record);
void EndThread_85d7f0(unsigned code);
}
