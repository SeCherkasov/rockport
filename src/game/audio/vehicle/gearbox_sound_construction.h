#pragma once
#include "platform/runtime_cleanup.h"
namespace nfs::audio {
int RegisterUnderMutex(void* block);
namespace gearbox_detail {
// Native 86d160..86d204 release the allocated node if its constructor unwinds.
// Normal completion transfers it to the sound source, without destroying it.
template<class Populate>
void ConstructNode(void* allocation, Populate populate) {
    struct Work {
        void* allocation;
        Populate* populate;
        volatile bool armed;
    } work{allocation, &populate, true};
    platform::RunWithRuntimeCleanup(
        [](void* payload) {
            auto& work = *static_cast<Work*>(payload);
            (*work.populate)();
            work.armed = false;
        },
        [](void* payload) {
            auto& work = *static_cast<Work*>(payload);
            if (work.armed) {
                work.armed = false;
                RegisterUnderMutex(work.allocation);
            }
        }, &work);
}
}  // namespace gearbox_detail
}  // namespace nfs::audio
