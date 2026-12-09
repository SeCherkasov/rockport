#pragma once

#include "platform/runtime_cleanup.h"

namespace nfs::audio::road_noise_detail {
int FreeLibraryNode(void* allocation);
void FreeLoopAllocation(void* allocation);

template <class Populate, class Release>
void Construct(void* allocation, Populate populate, Release release) {
    struct Work {
        void* allocation;
        Populate* populate;
        Release* release;
        volatile bool armed;
    };
    Work work{allocation, &populate, &release, true};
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
                (*work.release)(work.allocation);
            }
        }, &work);
}
}  // namespace nfs::audio::road_noise_detail
