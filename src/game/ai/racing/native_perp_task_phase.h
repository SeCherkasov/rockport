#pragma once
namespace nfs::ai {
// AIPerpVehicle43CFF0 captures data90D600 once per constructed owner.
// This counter belongs to the process, not to an action, race or grid slot.
inline float AcquireNativePerpTaskPhase() {
    static float next=0;
    const float phase=next;
    next+=.5f;
    if(next>1.f)next=0;
    return phase;
}
}
