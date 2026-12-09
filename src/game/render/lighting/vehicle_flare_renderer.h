#pragma once
#if defined(__x86_64__)
#include "game/render/lighting/vehicle_flare_native.h"
#else
#pragma once

namespace nfs::render {

struct SceneView;

class VehicleFlareRenderer final {
public:
    static void Render(SceneView& view, int quiet, int stage);

private:
    struct RenderArguments;
    struct VehiclePose;
    friend struct VehicleFlareRendererEntries;
    static void RenderBorrowed(RenderArguments& arguments);
    static void RenderVehicle(RenderArguments& arguments, void* vehicle);
    static bool ViewerOwnsVehicle(SceneView& view, void* vehicle);
    static void UpdateHistory(void* info, VehiclePose& pose);
    static void RenderTrail(RenderArguments& arguments, void* info);
    static void RenderTrailSegment(RenderArguments& arguments, void* info,
                                   int historySlot, void* from, void* to);
};

}  // namespace nfs::render

#endif
