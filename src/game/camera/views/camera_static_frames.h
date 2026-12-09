#pragma once

namespace nfs::camera {

struct CameraFrame;

// Storage and reset callbacks for static camera frames. Address suffixes
// distinguish original slots whose roles are not established.
struct CameraStaticFrames {
    static CameraFrame& PrimaryViewFrame();
    static CameraFrame& SecondaryViewFrame();
    static CameraFrame& ShadowViewFrame();

    static void __attribute__((force_align_arg_pointer)) ResetArray982D80();
    static CameraFrame* __attribute__((force_align_arg_pointer)) ResetFrame9877F0();
    static CameraFrame* __attribute__((force_align_arg_pointer)) ResetPrimaryViewFrame();
    static CameraFrame* __attribute__((force_align_arg_pointer)) ResetSecondaryViewFrame();
    static CameraFrame* __attribute__((force_align_arg_pointer)) ResetRearViewFrame();
    static CameraFrame* __attribute__((force_align_arg_pointer)) ResetFrame9880E0();
    static void __attribute__((force_align_arg_pointer)) ResetArray986F70();
};

}  // namespace nfs::camera
