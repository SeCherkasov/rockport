#pragma once
#include <cstddef>
#include "core/original.h"

namespace nfs::camera {

// Ground-clearance history shared by the camera mover's settling pass.
struct __attribute__((may_alias)) CameraGroundSettler {
    unsigned char unk_00[0x68];
    volatile float filteredDrop;
    volatile float previousDrop;
    volatile float previousAxis[3];
};
static_assert(offsetof(CameraGroundSettler, filteredDrop) == 0x68);
static_assert(offsetof(CameraGroundSettler, previousDrop) == 0x6c);
static_assert(offsetof(CameraGroundSettler, previousAxis) == 0x70);

struct __attribute__((may_alias)) CameraGroundArguments {
    float* volatile transform;
    const float* volatile point;
    const float* volatile planarMotion;
};

// One operation owns its inverse frame and projected eye; the original
// transform cell remains borrowed across the clearance callbacks.
class CameraGroundSettlement final {
public:
    CameraGroundSettlement(CameraGroundSettler&, CameraGroundArguments&);
    bool Settle();
private:
    void CaptureFrame();
    void RaiseEye();
    void FilterDrop();
    bool ProjectAndReaim();
    CameraGroundSettler& owner_;
    CameraGroundArguments& incoming_;
    float* matrix_;
    const float* point_;
    const float* planarMotion_;
    alignas(16) float frame_[16];
    float origin_;
    bool moved_ = false;
};

bool NFS_THISCALL SettleCameraAgainstGround(CameraGroundSettler*, float*,
                                           const float*, const float*);
} // namespace nfs::camera
