#include "game/camera/original_data/camera_mover_slots.h"
#include "game/camera/controllers/camera_blend_graph.h"

#include "core/hook.h"
#include "core/original.h"
#include "game/camera/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::camera {

constinit CameraBlendGraph cameraBlendGraph{};

namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

void InitializeCameraBlendGraph() {
    auto* const graph = static_cast<volatile CameraBlendGraph*>(BlendGraph());
    graph->points = reinterpret_cast<const float*>(NFS_AT(data_008EE02C));
    graph->count = 2;
}

// 0x00884F10, 10 bytes. The 16-bit word 0x009111E4 = 0x0BBB. Cdecl.
void Initialise_884f10() {
    Global<unsigned short>(NFS_AT(cubicCameraDefaultTurnWord)) = 0x0bbbu;
}

// 0x00884F20, 10 bytes. The 16-bit word 0x009111EC = 0x038E. Cdecl.
void Initialise_884f20() {
    Global<unsigned short>(NFS_AT(bss_009111EC)) = 0x038eu;
}

// 0x00884F30, 10 bytes. The 16-bit word 0x0091112C = 0x0666. Cdecl.
void Initialise_884f30() {
    Global<unsigned short>(NFS_AT(bss_0091112C)) = 0x0666u;
}

}  // namespace nfs::camera

NFS_DIAGNOSTIC_CODE(0x00884ee0, nfs::camera::InitializeCameraBlendGraph);
NFS_BIND_CODE(0x00884f10, nfs::camera::Initialise_884f10);
NFS_DIAGNOSTIC_CODE(0x00884f10, nfs::camera::Initialise_884f10);
NFS_BIND_CODE(0x00884f20, nfs::camera::Initialise_884f20);
NFS_DIAGNOSTIC_CODE(0x00884f20, nfs::camera::Initialise_884f20);
NFS_BIND_CODE(0x00884f30, nfs::camera::Initialise_884f30);
NFS_DIAGNOSTIC_CODE(0x00884f30, nfs::camera::Initialise_884f30);
