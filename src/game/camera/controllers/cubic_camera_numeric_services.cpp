#if defined(__i386__)
#include "game/camera/controllers/cubic_camera_numeric_runtime.h"
#include "game/camera/controllers/cubic_camera_receivers_runtime.h"
#include "game/camera/controllers/camera_blend_graph.h"
#include "game/camera/original_data/camera_mover_slots.h"
#include "game/camera/original_data/objects.h"
#include "game/time/published_clock_ticks.h"
#include "game/race/session/session_race_settings.h"
#include "game/render/postprocess/accumulation_buffer.h"
#include "core/original_data/shared/objects.h"

namespace nfs::camera {
namespace {
template<class T> const volatile T& Global(unsigned address) {
    return *reinterpret_cast<const volatile T*>(address);
}
bool OriginalLinked(void*, CubicCameraMover& owner) {
    using Method = bool NFS_THISCALL(void*);
    auto* const table = *reinterpret_cast<Method***>(&owner);
    return table[9](&owner);
}
void OriginalFlush(void*) { render::AccumulationBuffer::RequestFlush(); }
}
CubicCameraCurveTables OriginalCubicCameraCurveTables() {
    return {reinterpret_cast<const float*>(NFS_AT(data_008EDE38, 0x1c)),
        reinterpret_cast<const float*>(NFS_AT(data_008EE02C, 0xa0))};
}
CubicCameraReceiverRuntime OriginalCubicCameraReceiverRuntime(
    const CameraEnclosureContext& enclosure, CameraNearbyPullContext& nearby) {
    auto& graph = *reinterpret_cast<const math::KeyedFloatTableView*>(BlendGraph());
    return {Global<unsigned>(NFS_AT(publishedWorldClockTicks)),
        static_cast<volatile race::SessionRaceSettings&>(race::SessionRaceSettings::Current()).unk_42,
        Global<int>(NFS_AT(cubicCameraDefaultBasisOverride)),
        reinterpret_cast<const volatile float*>(NFS_AT(data_008EE120)),
        Global<unsigned>(NFS_AT(cubicCameraDefaultTurnWord)),
        Global<unsigned>(NFS_AT(bss_0091112C)), graph, &enclosure, &nearby,
        nullptr, &OriginalLinked, &OriginalFlush};
}
}
#endif
