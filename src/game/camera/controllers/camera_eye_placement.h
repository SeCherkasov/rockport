#pragma once
#include "game/camera/controllers/cameramover.h"

namespace nfs::camera {

struct __attribute__((may_alias)) CameraEyeArguments {
    float* volatile transform;
    const float* volatile target;
};
static_assert(sizeof(CameraEyeArguments) == 8);

// One placement owns the inverse frame, collision samples and projected
// offset. The original transform cell stays borrowed through world queries.
class CameraEyePlacement final {
public:
    CameraEyePlacement(CameraMover&, CameraEyeArguments&);
    unsigned char Place();
private:
    void SeedCandidate();
    void RefreshCollider();
    void DisplaceEye();
    void ConstrainHeight();
    bool ProjectAndReaim();
    float* Eye() { return inverse_ + 12; }

    CameraMover& mover_;
    CameraEyeArguments& incoming_;
    const float* target_;
    float* transform_;
    alignas(16) float inverse_[16];
    float candidate_[3];
    float displacement_[4];
    float normalOrOffset_[3];
    float worldPoint_[3];
    alignas(16) float localTarget_[4];
    world::WWorldPos surface_;
    unsigned char displaced_;
    bool inTunnel_;
};

// Native470FE0: original two-word packet, partial AL result, RET8.
unsigned char NFS_THISCALL PlaceCameraEye(CameraMover*, float*, const float*);
} // namespace nfs::camera
