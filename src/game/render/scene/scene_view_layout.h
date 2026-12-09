#pragma once

namespace nfs::render {

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern volatile unsigned requestedCameraMode __asm__("requestedCameraMode");
#endif

[[gnu::always_inline]] inline volatile unsigned& RequestedCameraModeSlot() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return requestedCameraMode;
#else
    return *reinterpret_cast<volatile unsigned*>(0x00982b3cu);
#endif
}

// Selects the active player layout and publishes its viewport visibility.
class SceneViewLayout final {
public:
    static void Initialize();
    static void Update();
    // Requested by the camera mover, before applying the viewport override.
    static unsigned RequestedCameraMode();

private:
    static void SelectLayout();
    static void ApplyViewports();
    static void UpdateRearView();
};

}  // namespace nfs::render
