#pragma once
#include "game/frontend/widgets/dial_numeric.h"
#include "game/frontend/types/fe_color_channels.h"
#include "game/math/calculation.h"

namespace nfs::frontend {
struct TachPublication : DialPublication {
    virtual void Origin(void*, float* across, float* down) = 0;
    virtual void Extent(void*, float* across, float* down) = 0;
    virtual void SetExtent(void*, unsigned across, unsigned down) = 0;
    virtual void Place(void*, float across, float down) = 0;
    virtual void Character(void*, const char* format, int character) = 0;
    virtual void ReadColor(void*, FEColorChannels*) = 0;
    virtual void PackedColor(void*, unsigned) = 0;
};
struct TachRuntime {
    virtual ~TachRuntime() = default;
    virtual unsigned UserMode() = 0;
    virtual bool DragRace() = 0;
};
struct TachScales {
    const volatile float* steps[4];
    const volatile float& sweep;
    const volatile float& base;
    const volatile float& dragSweep;
    const volatile float& dragBias;
    const volatile float& boostOffset;
    const volatile float& boostScale;
    const volatile float& boostDragSweep;
    const volatile float& boostDragBias;
    const volatile float& boostSweep;
    const volatile float& boostBias;
    const char* gearFormat;
};
struct TachometerState {
    void* volatile needle;
    void* volatile label;
    void* volatile launch;
    volatile float reading, redline, scaleRpm;
    volatile int gear;
    volatile unsigned char dim, wide, standing;
    volatile int launchState;
    volatile float width, lift;
    TachPublication& publication;
    TachRuntime& runtime;
    const TachScales& scales;
    const DialScales& turn;
};
struct NativeTachometer : TachometerState { void Update(); }; // 57A6E0
struct NativeDragTachometer : TachometerState { void Update(); }; // 57D130
struct NativeTurboGauge {
    volatile unsigned char dirty;
    volatile float boost;
    void* volatile needle;
    TachPublication& publication;
    TachRuntime& runtime;
    const TachScales& scales;
    const DialScales& turn;
    void Update(); // 57BB40
};
math::Calculation TachometerNeedleAngle(float reading, float limit, bool drag, const TachScales&);
#if defined(__x86_64__)
using Tachometer = NativeTachometer;
using DragTachometer = NativeDragTachometer;
#endif
} // namespace nfs::frontend
