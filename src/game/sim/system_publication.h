#pragma once

#include "core/original.h"

namespace nfs::sim {
struct SimSystem;
struct SimTask;
struct Scheduler;

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern SimSystem* publishedSimSystem __asm__("publishedSimSystem");
extern SimTask* volatile simTaskQueueHead __asm__("simTaskQueueHead");
extern volatile unsigned simTaskQueueCount __asm__("simTaskQueueCount");
extern Scheduler* publishedScheduler __asm__("publishedScheduler");
#endif

[[gnu::always_inline]] inline Scheduler*& SchedulerPublication() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return publishedScheduler;
#else
    return *reinterpret_cast<Scheduler**>(NFS_DATA(0x009203b0u));
#endif
}

[[gnu::always_inline]] inline Scheduler* ReadPublishedScheduler() {
    Scheduler* const volatile& slot = SchedulerPublication();
    return slot;
}

[[gnu::always_inline]] inline SimSystem*& SimSystemPublication() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return publishedSimSystem;
#else
    return *reinterpret_cast<SimSystem**>(NFS_DATA(0x009885e0u));
#endif
}

[[gnu::always_inline]] inline SimSystem* ReadPublishedSimSystem() {
    SimSystem* const volatile& slot = SimSystemPublication();
    return slot;
}

[[gnu::always_inline]] inline SimTask* volatile& SimTaskQueueHead() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return simTaskQueueHead;
#else
    return *reinterpret_cast<SimTask* volatile*>(NFS_DATA(0x009885d0u));
#endif
}

[[gnu::always_inline]] inline volatile unsigned& SimTaskQueueCount() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return simTaskQueueCount;
#else
    return *reinterpret_cast<volatile unsigned*>(NFS_DATA(0x00988ed0u));
#endif
}

}  // namespace nfs::sim
