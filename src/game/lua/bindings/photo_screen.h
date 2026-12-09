#pragma once

namespace nfs::lua {
// Publishes the photo screen's request payload before queueing its package.
class ScriptPhotoScreen final {
public:
    static void OpenPhoto();
    static void ShowSpeedTrap(float speed, unsigned reward);
private:
    static void Queue(unsigned mode, unsigned controller);
};
} // namespace nfs::lua
