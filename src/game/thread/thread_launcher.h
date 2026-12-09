#pragma once
#include <cstddef>
#include "core/original.h"
namespace nfs::thread {
using ThreadEntry = int(unsigned);

// The launching frame owns this packet until Dispatch acknowledges its copy.
struct __attribute__((may_alias)) ThreadLaunchPacket {
    unsigned volatile claimed;
    ThreadEntry* volatile function;
    unsigned volatile argument;
};
static_assert(sizeof(ThreadLaunchPacket) == 12);
static_assert(offsetof(ThreadLaunchPacket, function) == 4);
static_assert(offsetof(ThreadLaunchPacket, argument) == 8);
class ThreadLauncher {
public:
    static bool Launch(void* record, ThreadEntry* function, void* argument,
        void* reserved, unsigned stackSize, int priority);
    static bool __attribute__((naked,noipa)) Start(void* record,void* function,
        void* argument,unsigned unused,unsigned stackSize,int priority);
    static int NFS_STDCALL Dispatch(ThreadLaunchPacket* packet);
};
}  // namespace nfs::thread
