#pragma once

namespace nfs::render {

// Chooses the scene focus and positions the environment-map cameras.
class EnvironmentMapRenderer final {
public:
    static void UpdateCameras();

private:
    static const float* SelectFocus();
    static const float* PlayerFocus();
    static const float* CarFocus();
};

}  // namespace nfs::render
