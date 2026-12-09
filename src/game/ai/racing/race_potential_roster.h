#pragma once
#include "game/math/calculation.h"

namespace nfs::ai {

struct RaceRosterQueries {
    void* context;
    void (*grip)(void* context, void* vehicle, void* threeWords);
    void (*nos)(void* context, void* vehicle, float* twoValues);
    bool (*speed)(void* context, void* vehicle, math::Calculation& value);
};

// Folds the live participant pointer range into the race action's own
// potential packet. Bounds are held for a fold; participants remain borrowed.
class RacePotentialRoster {
public:
    // Ordinary C++ callers pass raw binary32 words. Each call creates its own
    // mutable packet; the native entries below overwrite their actual homes.
    static void* MaximumExtents(void* output, void** begin, void** end,
        unsigned first, unsigned second, unsigned third, unsigned found);
#if defined(__i386__)
    static void* MinimumGrip(void* output, void** begin, void** end,
        unsigned first, unsigned second, unsigned validity);
    static void* MinimumNos(void* output, void** begin, void** end,
        unsigned first, unsigned second);
    static void* MinimumSpeed(void* output, void** begin, void** end,
        unsigned speed);
#else
    static void* MinimumGrip(void* output, void** begin, void** end,
        unsigned first, unsigned second, unsigned validity, const RaceRosterQueries& queries);
    static void* MinimumNos(void* output, void** begin, void** end,
        unsigned first, unsigned second, const RaceRosterQueries& queries);
    static void* MinimumSpeed(void* output, void** begin, void** end,
        unsigned speed, const RaceRosterQueries& queries);
#endif
    static void* MinimumInterfaceLimit(void* output, void** begin, void** end,
        unsigned key, unsigned limit);

#if defined(__i386__)
    // Compatibility bindings only: cdecl, full EAX=late output, no stack pop.
    static void* MaximumExtentsEntry(void*, void**, void**, unsigned, unsigned,
        unsigned, unsigned) __attribute__((naked, noipa));
    static void* MinimumGripEntry(void*, void**, void**, unsigned, unsigned,
        unsigned) __attribute__((naked, noipa));
    static void* MinimumNosEntry(void*, void**, void**, unsigned, unsigned)
        __attribute__((naked, noipa));
    static void* MinimumSpeedEntry(void*, void**, void**, unsigned)
        __attribute__((naked, noipa));
    static void* MinimumInterfaceLimitEntry(void*, void**, void**, unsigned, unsigned)
        __attribute__((naked, noipa));

#endif
private:
    struct ExtentsArguments;
    struct GripArguments;
    struct NosArguments;
    struct SpeedArguments;
    struct LimitArguments;
    static void* FoldExtents(volatile ExtentsArguments&)
        __attribute__((noipa, force_align_arg_pointer));
#if defined(__i386__)
    static void* FoldGrip(volatile GripArguments&)
        __attribute__((noipa, force_align_arg_pointer));
    static void* FoldNos(volatile NosArguments&)
        __attribute__((noipa, force_align_arg_pointer));
    static void* FoldSpeed(volatile SpeedArguments&)
        __attribute__((noipa, force_align_arg_pointer));
#else
    static void* FoldGrip(volatile GripArguments&, const RaceRosterQueries& queries)
        __attribute__((noipa, force_align_arg_pointer));
    static void* FoldNos(volatile NosArguments&, const RaceRosterQueries& queries)
        __attribute__((noipa, force_align_arg_pointer));
    static void* FoldSpeed(volatile SpeedArguments&, const RaceRosterQueries& queries)
        __attribute__((noipa, force_align_arg_pointer));
#endif
    static void* FoldLimit(volatile LimitArguments&)
        __attribute__((noipa, force_align_arg_pointer));
};

}  // namespace nfs::ai
