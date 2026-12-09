#pragma once

namespace nfs::camera {

// A frame tick is transported as its original DWORD, including its float bits.
class CameraFrameUpdater final {
public:
    static unsigned __attribute__((noipa, force_align_arg_pointer))
        UpdateAll(unsigned tickWord);
    static unsigned __attribute__((noipa, force_align_arg_pointer))
        UpdateBindings(unsigned tickWord);
};

} // namespace nfs::camera
