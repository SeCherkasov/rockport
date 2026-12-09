#pragma once

#include "game/render/passes/xbox360_treatment.h"

namespace nfs::camera { struct CameraFrame; }

namespace nfs::render::xbox360 {

struct MotionCamera {
    // Native camera bytes00..3f: four rows, row-vector multiplication. This
    // is the camera matrix, not the GPU's transposed/projection matrix.
    std::array<float,16> viewRows;
    Vector previousForward; // camera130..138; w unused
    Vector currentForward;  // camera050..058; w unused
    Vector velocity;        // camera200..208; w unused
};
// Captures the existing 0x2c0 camera layout without retaining a borrowed pointer.
// Null camera returns false and leaves the output unchanged.
bool CaptureMotionCamera(const camera::CameraFrame*, MotionCamera&);

enum class MotionEdgeMode : unsigned {
    Original = 0,
    FixDiagonal = 1,
    RemoveReversal = 2
};
struct MotionInputs {
    MotionCamera camera;
    float angularStrength;     // supplied setting defaults to0
    float directionalStrength; // supplied setting defaults to1
    float renderAspect;        // renderWidth / renderHeight
    float treatmentMotion;     // IVisualTreatment field178
    MotionEdgeMode edgeMode;    // supplied FixDiagonalMotionBlur setting
    bool enabled;              // MotionBlur setting && NIS motion permission
    // Last mover, type1, vtable24 returning true makes the bias base zero.
    bool cameraMoverSuppressesBias;
};
// Native counterpart of CaptureMotionControls after resolving the real owner.
// Only a type1 mover invokes OutsidePov; garage9 and NIS14 do not.
inline void ApplyMotionControls(MotionInputs& input,bool optionEnabled,bool nisPermission,
                                unsigned moverKind,bool outsidePov) {
    input.enabled=optionEnabled&&nisPermission;
    input.cameraMoverSuppressesBias=moverKind==1&&outsidePov;
}
// Main thread: pass &view.firstCameraMover and view.lastCameraMover. This
// queries the actual type1 mover and existing NIS permission. Call before
// CaptureMotionCamera: the mover callback may replace the view's camera.
void CaptureMotionControls(MotionInputs&, bool optionEnabled,
                           const void* ringSentinel, const void* lastMoverNode);
struct MotionOutput {
    Vector edges; // leftX, topY, rightX, bottomY, consumed by all eight UVs
    float bias;          // TreatmentParameters.blur.x
    float radialStrength; // TreatmentParameters.blur.y
    float speed;          // maximum angular/directional magnitude before transform
};

// Pure producer recovered from X360Stuff.asi 1003D570..1003DA2B. Camera motion
// is transformed as a four-vector with input w=0, normalized including output w,
// and never divided by w. No ASI code, fixed-address globals or renderer state.
MotionOutput CalculateMotionBlur(const MotionInputs&);

}  // namespace nfs::render::xbox360
