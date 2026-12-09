#pragma once

namespace nfs::render {
// SelectLayout6CFAD0 publishes standing requested mode before selecting the
// next one. PC's surface uses applied mode; CubemapRVM100340D0 uses requested.
class NativeRearViewLayout {
public:
    void Select(bool wanted) {
        applied_=requested_;
        requested_=wanted?2u:1u;
    }
    unsigned RequestedCameraMode() const {return requested_;}
    bool SurfaceEnabled() const {return applied_==2;}
    bool CubeEnabled() const {return requested_==2;}
private:
    unsigned requested_=1,applied_=1;
};
}
