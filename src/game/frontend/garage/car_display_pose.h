#pragma once

namespace nfs::frontend {
using CarDisplayPoseWord = unsigned __attribute__((may_alias));
// Borrowed numeric fields of the rendering rig, not an allocation layout.
struct CarDisplayPoseRig {
    const volatile int& selection;
    CarDisplayPoseWord* position;
    CarDisplayPoseWord* body;
    CarDisplayPoseWord (*firstBank)[16];
    CarDisplayPoseWord (*secondBank)[16];
    volatile CarDisplayPoseWord& refused;
    volatile CarDisplayPoseWord& flag580;
    volatile CarDisplayPoseWord& flag584;
};
// The part frame stays owned by the render car. Reload it after copying a row.
struct CarDisplayPosePartFrame {
    void* attributes;
    const volatile CarDisplayPoseWord* rows;
};
struct CarDisplayPoseGlobals {
    volatile CarDisplayPoseWord& pending;
    const volatile CarDisplayPoseWord& probeX;
    const volatile CarDisplayPoseWord& probeY;
    const volatile float& wheelDegrees;
};
// Required runtime boundary for live UI/lifetime and attribute reads. Numeric
// transforms below call the actual shared rotation/vector kernels directly.
struct CarDisplayPoseRuntime {
    virtual bool RigFieldAddressValid() = 0;
    virtual CarDisplayPosePartFrame ReadPartFrame() = 0;
    virtual const float* FindPartDelta(CarDisplayPosePartFrame, int axle) = 0;
    virtual const float* DefaultPartDelta() = 0;
    virtual int ReadMode() = 0;
    virtual void NotifyPlacement(const CarDisplayPoseWord* probe) = 0;
};
unsigned GarageHeadingAngle(int mode);
// Complete 7A96C0 consumer: refusal, row gathering, heading/body, both wheel
// banks and final runtime notification. No ownership or raw32 pointers enter.
void UpdateCarDisplayPoseNative(CarDisplayPoseRig rig,
    const volatile unsigned& blocked, CarDisplayPoseRuntime& runtime,
    CarDisplayPoseGlobals globals);
} // namespace nfs::frontend
