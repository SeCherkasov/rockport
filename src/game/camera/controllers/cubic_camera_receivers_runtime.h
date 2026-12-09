#pragma once
#include "game/camera/controllers/cubiccameramover.h"
#include "game/camera/controllers/camera_receiver_records.h"
#include "game/camera/controllers/camera_influence.h"
#include "game/math/geometry/legacy_geometry.h"

namespace nfs::camera {
// Borrowed contexts and published state outlive every receiver operation.
struct CubicCameraReceiverRuntime {
    const volatile unsigned& clock;
    const volatile unsigned char& basisOverrideByte;
    const volatile int& basisOverride;
    const volatile float* defaultBasis;
    const volatile unsigned& defaultTurn;
    const volatile unsigned& rollOffset;
    const math::KeyedFloatTableView& blendGraph;
    const CameraEnclosureContext* enclosure;
    CameraNearbyPullContext* nearbyPull;
    void* context;
    bool (*linked)(void*, CubicCameraMover&);
    void (*flushAccumulation)(void*);
};
#if defined(__i386__)
CubicCameraReceiverRuntime OriginalCubicCameraReceiverRuntime(const CameraEnclosureContext&, CameraNearbyPullContext&);
#endif
}
