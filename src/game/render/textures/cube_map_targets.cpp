#include "game/render/scene/frame_render_flags.h"
#include "game/render/textures/cube_map_targets.h"
#include "game/render/device/render_settings_policy.h"
#include "platform/render.h"
#include "game/render/textures/target_formats.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::render {
constinit CubeMapTargetSlots CubeMapTargets::slots_{};
constinit void* CubeMapTargets::samplingSnapshot_{};

namespace {
constexpr unsigned FaceCount = CubeMapTargetSlots::FaceCount;

template<class T> volatile T& Global(unsigned address) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(address);
}

volatile CubeMapTargetSlots& LiveSlots() { return CubeMapTargets::Slots(); }
void* Device() { return Global<void*>(NFS_AT(bss_00982BDC)); }
}  // namespace

void CubeMapTargets::ReleaseSamplingSnapshot() {
    if (samplingSnapshot_) platform::render::ReleaseObject(samplingSnapshot_);
    samplingSnapshot_ = nullptr;
}

bool CubeMapTargets::PrepareSamplingSnapshot() {
    using namespace ::nfs::platform::render;
    if (!Slots().renderTexture) return false;
    ImageInfo source{};
    if (GetTextureInfo(Slots().renderTexture, 0, &source) < 0) return false;
    if (samplingSnapshot_) {
        ImageInfo existing{};
        if (GetTextureInfo(samplingSnapshot_, 0, &existing) < 0 ||
            existing.size.width != source.size.width || existing.size.height != source.size.height ||
            existing.format != source.format) ReleaseSamplingSnapshot();
    }
    if (!samplingSnapshot_ && CreateImage(Device(),
            {source.size, source.format, 1, FaceCount, 1, true}, &samplingSnapshot_) < 0)
        return false;
    // Reading a cube while rendering any of its faces is attachment feedback.
    // Preserve its pre-update dynamic contents, without substituting a static
    // frontend cube or dropping the source mod's rear-face car submissions.
    for (unsigned face = 0; face != FaceCount; ++face) {
        void* target = nullptr;
        if (GetCubeSurface(samplingSnapshot_, face, 0, &target) < 0) return false;
        const long result = CopySurface(Device(), Slots().faceSurfaces[face], target);
        ReleaseObject(target);
        if (result < 0) return false;
    }
    return true;
}

void CubeMapTargets::ResetSlots() {
    ReleaseSamplingSnapshot();
    LiveSlots().renderTexture = nullptr;
    for (unsigned face = 0; face != FaceCount; ++face) {
        if (LiveSlots().faceSurfaces[face] != nullptr)
            LiveSlots().faceSurfaces[face] = nullptr;
        if (LiveSlots().depthSurfaces[face] != nullptr)
            LiveSlots().depthSurfaces[face] = nullptr;
    }
}

long CubeMapTargets::AllocateTextures(unsigned edge, unsigned managedEdge) {
    using namespace ::nfs::platform::render;
    auto format = TargetFormats().environment;
    void* device = Device();
    long result = CreateImage(device, {{static_cast<unsigned>(managedEdge), static_cast<unsigned>(managedEdge)}, format, static_cast<unsigned>(1), 6, 1, false}, &Slots().managedTexture);
    if (result != 0) return result;
    // The first creation may replace the device or change the format.
    format = TargetFormats().environment;
    device = Device();
    return CreateImage(device, {{static_cast<unsigned>(edge), static_cast<unsigned>(edge)}, format, static_cast<unsigned>(1), 6, 1, true}, &Slots().renderTexture);
}

long CubeMapTargets::AttachFaces(unsigned edge) {
    using namespace ::nfs::platform::render;
    long result = 0;
    for (unsigned face = 0; face != FaceCount; ++face) {
        void* const cube = LiveSlots().renderTexture;
        result = GetCubeSurface(cube, face, 0, &Slots().faceSurfaces[face]);
        // A failed face is skipped; the last face result controls completion.
        if (result != 0) continue;
        ReleaseObject(LiveSlots().renderTexture);
        void* const device = Device();
        const auto format = TargetFormats().environmentDepth;
        result = CreateSurface(device, {{edge, edge}, format, 1, 1, 1, true}, &Slots().depthSurfaces[face]);
        if (result != 0) break;
    }
    return result;
}

unsigned CubeMapTargets::DisableAndRelease() {
    using namespace ::nfs::platform::render;
    ReleaseSamplingSnapshot();
    // Hold the cube before disabling the feature, as at 0x006BD5A3.
    void* const cube = LiveSlots().renderTexture;
    Global<unsigned char>(NFS_AT(data_008F945B)) = 0;
    Global<unsigned>(NFS_AT(data_009017B8)) = 0;
    RenderSettingsPolicy::CarEnvironmentMapLimit() = 0;
    if (cube != nullptr) {
        ReleaseObject(cube);
        LiveSlots().renderTexture = nullptr;
    }
    unsigned result = 0;
    for (unsigned face = 0; face != FaceCount; ++face) {
        // Face surfaces are forgotten without a release in this protocol.
        if (LiveSlots().faceSurfaces[face] != nullptr)
            LiveSlots().faceSurfaces[face] = nullptr;
        void* const depth = LiveSlots().depthSurfaces[face];
        result = reinterpret_cast<unsigned>(depth);
        if (depth != nullptr) {
            result = ReleaseObject(depth);
            LiveSlots().depthSurfaces[face] = nullptr;
        }
    }
    return result;
}

unsigned CubeMapTargets::Create() {
    ResetSlots();
    const bool enabled = Global<unsigned char>(NFS_AT(data_008F945B)) != 0;
    LiveSlots().managedTexture = nullptr;
    unsigned result = FaceCount * sizeof(void*);
    if (enabled) {
        const bool detailed = Global<unsigned>(NFS_AT(data_009017B8)) != 0;
        const unsigned managedEdge = Global<unsigned>(NFS_AT(data_008F8FF4));
        const unsigned edge = detailed ? managedEdge : 0x10u;
        long status = AllocateTextures(edge, managedEdge);
        if (status == 0) status = AttachFaces(edge);
        if (status != 0) return DisableAndRelease();
        result = 0;
    }
    ::nfs::render::frame_render_flags::EnvironmentViewsNeedClear() = 1;
    return result;
}

// Native cdecl0 entry preserves EAX on disabled, completed and failed paths.
unsigned CreateCubeTargets_6bd4b0() { return CubeMapTargets::Create(); }
}  // namespace nfs::render

NFS_BIND_CODE(0x006bd4b0, nfs::render::CreateCubeTargets_6bd4b0);
NFS_DIAGNOSTIC_CODE(0x006bd4b0, nfs::render::CreateCubeTargets_6bd4b0);
