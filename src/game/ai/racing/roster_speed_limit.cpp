#include "game/ai/racing/race_potential_roster.h"
#include "game/ai/racing/vehicle_speed_limit.h"
#include <cstddef>

namespace nfs::ai {
struct __attribute__((may_alias)) RacePotentialRoster::LimitArguments {
    void* output;
    void** begin;
    void** end;
    unsigned key;
    union {
        unsigned bits;
        float value;
    } limit;
};

void* RacePotentialRoster::FoldLimit(volatile LimitArguments& arguments) {
#if defined(__i386__)
    static_assert(sizeof(LimitArguments) == 20);
    static_assert(offsetof(LimitArguments, limit) == 16);
#endif
    // 40EDD0 holds key and range, but updates the actual fifth argument.
    const unsigned key = arguments.key;
    void* const volatile* current = arguments.begin;
    void* const volatile* const end = arguments.end;
    while (current != end) {
        VehicleSpeedLimit::LowerCapturedKey(arguments.limit.value, key, *current);
        ++current;
    }
    void* const output = arguments.output;
    const unsigned limit = arguments.limit.bits;
    auto* words = static_cast<volatile unsigned*>(output);
    words[0] = key;
    words[1] = limit;
    return output;
}

void* RacePotentialRoster::MinimumInterfaceLimit(void* output, void** begin, void** end, unsigned key,
                                                 unsigned limit) {
    LimitArguments arguments{output, begin, end, key, {limit}};
    return FoldLimit(arguments);
}

} // namespace nfs::ai
