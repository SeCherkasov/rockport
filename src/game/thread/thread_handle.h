#pragma once

namespace nfs::thread {

// Operations on borrowed game thread records. A null record selects the main
// thread where supported; the all-bits-one sentinel selects the calling thread.
class ThreadHandle {
public:
    static int TerminateAndClose(void* record);
    static bool IsCurrent(void* record);
    static int Priority(void* record);
    static bool SetPriority(void* record, int level);
    static bool __attribute__((naked, noipa)) HasStopped(void* record);
    static bool __attribute__((naked, noipa)) WaitStopped(void* record, int timeout);
};

}  // namespace nfs::thread
