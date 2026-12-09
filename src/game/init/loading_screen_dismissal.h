#pragma once

namespace nfs::init {

// Queues the existing loading-screen-off event in the event arena. This
// admission boundary owns only construction failure, not the screen lifetime.
class LoadingScreenDismissal {
public:
    static void* Queue();

private:
    struct EventAdmission;
    static void* AllocateEvent();
    static void ConstructEvent(void* state);
    static void RollbackEvent(void* state);
    static void ReleaseUnconstructedEvent(void* const volatile* block);
};

}  // namespace nfs::init
