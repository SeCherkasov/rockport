#pragma once

namespace nfs::camera {

struct CameraAI_Director;

// Registry operations retain the native vector's callback-sensitive bounds.
class CameraRegistry {
public:
    static CameraAI_Director* FindBySlot(int slot);
    static void* QueryAction(int slot);
    static CameraAI_Director* FindForTarget(int key);
    static CameraAI_Director* FindForTargetIncoming(
        const volatile int& actualKey, volatile unsigned& actualDirector);
    static CameraAI_Director* FindForTargetEntry(int key);
    static void StartMatchingVehicle(void* const volatile& actualVehicle);
    // Owns the list storage and a temporary owning snapshot.
    static void Shutdown();
};

__attribute__((noipa, optimize("no-optimize-sibling-calls")))
void StartCameraDirectorsForVehicle(void* vehicle);
void ShutDownRegistry_486060();

} // namespace nfs::camera
