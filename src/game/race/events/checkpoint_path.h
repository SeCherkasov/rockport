#pragma once

#include "core/original.h"

namespace nfs::race {
struct RaceStatus;

// Route search and alternative-road scaling between two checkpoint samples.
class RaceCheckpointPath final {
public:
    static float Measure(RaceStatus*, const void* points, const void* headings,
                         unsigned from, unsigned to);
    static float NFS_THISCALL MeasureEntry(RaceStatus*, const void*, const void*,
                                           unsigned, unsigned)
        __attribute__((naked, noipa));

private:
    struct State;
    static void Run(void*) __attribute__((noipa));
    static void Unwind(void*) __attribute__((noipa));
    static float Incoming(RaceStatus*, volatile unsigned*, volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
};
}  // namespace nfs::race
