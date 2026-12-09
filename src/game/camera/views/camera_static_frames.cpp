#include "game/camera/views/camera_static_frames.h"
#include "game/camera/views/camera_frame.h"
#include "game/render/scene/environment_map_camera.h"
#include "game/render/scene/view_projection.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "game/render/original_data/objects.h"

namespace nfs::camera {
namespace {

using ShadowFrameArray = CameraFrame[3];
static_assert(sizeof(ShadowFrameArray) == 0x840);

alignas(16) constinit CameraFrame primaryViewFrame{};
alignas(16) constinit CameraFrame secondaryViewFrame{};
alignas(16) constinit ShadowFrameArray shadowFrames{};

ShadowFrameArray& ShadowFrames() {
    return shadowFrames;
}

}  // namespace

CameraFrame& CameraStaticFrames::PrimaryViewFrame() {
    return primaryViewFrame;
}

CameraFrame& CameraStaticFrames::SecondaryViewFrame() {
    return secondaryViewFrame;
}

CameraFrame& CameraStaticFrames::ShadowViewFrame() {
    return ShadowFrames()[0];
}

void CameraStaticFrames::ResetArray982D80() {
    for (auto& frame : ::nfs::render::EnvironmentMapCamera::Frames()) {
        CameraFrame::Initialize(&frame);
    }
}

CameraFrame* CameraStaticFrames::ResetFrame9877F0() {
    return CameraFrame::Initialize(::nfs::OpaqueAt<CameraFrame>(NFS_AT(bss_009877F0)));
}

CameraFrame* CameraStaticFrames::ResetPrimaryViewFrame() {
    return CameraFrame::Initialize(&PrimaryViewFrame());
}

CameraFrame* CameraStaticFrames::ResetSecondaryViewFrame() {
    return CameraFrame::Initialize(&SecondaryViewFrame());
}

CameraFrame* CameraStaticFrames::ResetRearViewFrame() {
    return CameraFrame::Initialize(::nfs::render::CameraPlatformState::RearViewFrame());
}

CameraFrame* CameraStaticFrames::ResetFrame9880E0() {
    return CameraFrame::Initialize(::nfs::OpaqueAt<CameraFrame>(NFS_AT(bss_009880E0)));
}

void CameraStaticFrames::ResetArray986F70() {
    for (auto& frame : ShadowFrames()) {
        CameraFrame::Initialize(&frame);
    }
}

}  // namespace nfs::camera

NFS_BIND_CODE(0x00888af0, nfs::camera::CameraStaticFrames::ResetArray982D80);
NFS_DIAGNOSTIC_CODE(0x00888af0, nfs::camera::CameraStaticFrames::ResetArray982D80);
NFS_BIND_CODE(0x00888be0, nfs::camera::CameraStaticFrames::ResetFrame9877F0);
NFS_DIAGNOSTIC_CODE(0x00888be0, nfs::camera::CameraStaticFrames::ResetFrame9877F0);
NFS_BIND_CODE(0x00888bf0, nfs::camera::CameraStaticFrames::ResetPrimaryViewFrame);
NFS_DIAGNOSTIC_CODE(0x00888bf0, nfs::camera::CameraStaticFrames::ResetPrimaryViewFrame);
NFS_BIND_CODE(0x00888c00, nfs::camera::CameraStaticFrames::ResetSecondaryViewFrame);
NFS_DIAGNOSTIC_CODE(0x00888c00, nfs::camera::CameraStaticFrames::ResetSecondaryViewFrame);
NFS_BIND_CODE(0x00888c10, nfs::camera::CameraStaticFrames::ResetRearViewFrame);
NFS_DIAGNOSTIC_CODE(0x00888c10, nfs::camera::CameraStaticFrames::ResetRearViewFrame);
NFS_BIND_CODE(0x00888c20, nfs::camera::CameraStaticFrames::ResetFrame9880E0);
NFS_DIAGNOSTIC_CODE(0x00888c20, nfs::camera::CameraStaticFrames::ResetFrame9880E0);
NFS_BIND_CODE(0x00888c30, nfs::camera::CameraStaticFrames::ResetArray986F70);
NFS_DIAGNOSTIC_CODE(0x00888c30, nfs::camera::CameraStaticFrames::ResetArray986F70);
