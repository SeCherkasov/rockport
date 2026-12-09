#include "game/ai/vehicles/control_requests.h"
namespace nfs::ai {
void DispatchVehicleDriving(unsigned request, const VehicleDrivingSource& source) {
    source.reverse(source.context, request);
    source.steering(source.context, request);
    source.pedals(source.context, request);
}
unsigned ResetVehicleDriving(const VehicleDrivingResetSource& source) {
    return source.reset(source.context, 1);
}
int VehicleGoalMatches(unsigned expected, unsigned current) { return expected == current ? 1 : 0; }
unsigned* ReadVehicleActionName(const VehicleActionNameSource& source) {
    unsigned key;
    if (!source.nameKey(source.context, key))
        key = source.nullNameKey(source.context);
    unsigned* const output = source.output(source.context);
    *static_cast<volatile unsigned*>(output) = key;
    return output;
}
void RequestVehicleControls(volatile unsigned& requests, unsigned channels) {
    requests = requests | channels;
}
unsigned ClearVehicleReverseOverride(volatile unsigned& timer, volatile unsigned char& turning,
                                     volatile unsigned char& reverseSelection) {
    timer = 0;
    turning = 0;
    reverseSelection = 0;
    return 0;
}
ReverseOverrideTail PrepareVehicleReverseOverride(volatile unsigned& value, volatile unsigned& timer,
                                                  const ReverseOverrideSource& source) {
    void* const initial = source.controller(source.context);
    if (!initial)
        return {};
    timer = value;
    const bool enabled = source.enabled(initial);
    void* const current = source.controller(source.context);
    const void* const table = source.table(current);
    value = enabled ? 2 : 0;
    return {current, table};
}
void PublishVehicleReverseOverride(volatile unsigned& value, volatile unsigned& timer,
                                   const ReverseOverrideSource& source) {
    const ReverseOverrideTail tail = PrepareVehicleReverseOverride(value, timer, source);
    if (tail.receiver)
        source.setMode(tail.receiver, tail.table, value);
}
} // namespace nfs::ai
