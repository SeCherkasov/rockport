#pragma once

namespace nfs::camera {
struct CameraActionSource;

// Action factories stop at the first matching source, including an unready one.
// The registry and request key may change during each virtual query.
class CameraActionSourceRegistry {
public:
    static __attribute__((noipa)) CameraActionSource* FindReady(void* parameters);
};
} // namespace nfs::camera
