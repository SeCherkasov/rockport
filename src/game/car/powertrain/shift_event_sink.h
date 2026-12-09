#pragma once
#include "core/original.h"
namespace nfs::car {
enum class ShiftEventKind : unsigned { PlayerShift, PerfectShift, OverRev, EngineBlown };
struct ShiftEventPayload {
    ShiftEventKind kind;
    unsigned ownerKey;
    unsigned ratio;
    unsigned char how;
    unsigned previousGear;
    int gear;
    unsigned strengthBits;
};
// Required runtime boundary. The arena owns allocation and publication; this
// numerical layer supplies the actual event payload and never drops a notice.
struct ShiftEventSink {
    void* context;
    void (*publish)(void*, const ShiftEventPayload&);
    void Publish(const ShiftEventPayload& event) const { publish(context, event); }
};
#if defined(__i386__)
ShiftEventSink OriginalShiftEventSink();
#endif
} // namespace nfs::car
