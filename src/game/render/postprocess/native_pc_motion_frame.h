#pragma once
#include "game/camera/views/camera_frame.h"
#include "game/render/postprocess/motion_blur_frame.h"
#include <array>
#include <bit>
#include <cstring>
namespace nfs::render {
struct NativePcMotionFrame {
    std::array<float,16> view;
    std::array<float,3> velocity;
    MotionBlurFrame frame{};
    void Capture(const camera::CameraFrame& camera,float previousTreatment,float strength,
                 bool permitted,unsigned dofDetail,bool pendingFlush) {
        std::memcpy(view.data(),&camera,64);
        std::memcpy(velocity.data(),reinterpret_cast<const unsigned char*>(&camera)+0x200,12);
        const float nearDepth=std::bit_cast<float>(unsigned(camera.unknownB4));
        const float farDepth=std::bit_cast<float>(unsigned(camera.unknownB8));
        const bool alternate=dofDetail!=0 && (nearDepth!=0 || farDepth!=0);
        frame={view.data(),velocity.data(),previousTreatment,strength,
            .02f,.01f,25.f,125.f,.65f,.00625f,pendingFlush,permitted,alternate};
    }
};
}
