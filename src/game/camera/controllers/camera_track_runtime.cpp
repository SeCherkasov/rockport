#include "game/camera/controllers/camera_track_runtime.h"
#if defined(__i386__)
#include "core/original_data/shared/objects.h"
#include "game/camera/controllers/ice_manager_storage.h"
#include "game/sim/cinematic_storage.h"
#include "game/time/published_clock_ticks.h"
#include "game/camera/controllers/camera_track_point.h"
namespace nfs::camera {
namespace {
template<unsigned Slot> math::Calculation Distance(void*, void* owner) {
    using Reply = math::Calculation NFS_THISCALL(void*);
    auto* const table = *static_cast<Reply***>(owner);
    return table[Slot / 4](owner);
}
void* DistanceOwner(void*, void* world) {
    using Reply = void* NFS_THISCALL(void*);
    auto* const table = *static_cast<Reply***>(world);
    return table[0x48 / 4](world);
}
class ViewServices final : public CameraTrackViewServices {
public:
    const void* CinematicWorld() override {
        return *reinterpret_cast<void* const volatile*>(sim::CinematicDirectorAddress());
    }
    const void* View(const void* world) override { return DistanceOwner(nullptr, const_cast<void*>(world)); }
    bool Ready(const void* view) override {
        using Reply = unsigned char NFS_THISCALL(const void*);
        return (*static_cast<Reply* const* const*>(view))[3](view) != 0;
    }
    const float* Matrix(const void* view) override {
        using Reply = const float* NFS_THISCALL(const void*);
        return (*static_cast<Reply* const* const*>(view))[12](view);
    }
};
}
CameraTrackRuntime OriginalCameraTrackRuntime() {
    return {reinterpret_cast<void*>(NFS_AT(iceManagerStorage)),
        reinterpret_cast<const volatile unsigned char*>(NFS_AT(iceManagerStorage, 0x78)),
        reinterpret_cast<const volatile int*>(NFS_AT(publishedWallClockTicks)),
        reinterpret_cast<const volatile int*>(NFS_AT(publishedWorldClockTicks)),
        reinterpret_cast<void* const volatile*>(sim::CinematicDirectorAddress()),
        DistanceOwner, Distance<0x28>, Distance<0x20>, Distance<0x24>};
}
CameraTrackViewServices& OriginalCameraTrackViewServices() { static ViewServices services; return services; }
} // namespace nfs::camera
#endif
