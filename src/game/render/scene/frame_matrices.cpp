#include "platform/render/scene_inputs.h"
#include "platform/render/materials.h"
#include "game/render/device/render_state.h"
#include "game/render/lighting/sky_lighting_state.h"
#include "game/render/scene/frame_counters.h"
#include "game/render/scene/frame_matrices.h"
#include "game/render/scene/scene_view.h"
#include "game/render/shaders/shader_types.h"
#include "platform/render.h"
#include "platform/render/native.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::camera {
void* InvertRigidTransform_6bde60(void* result, const void* source);
}
namespace nfs::render {
void* NFS_STDCALL MatrixMultiply_7e7d5e(void* out, const void* first, const void* second);
void* NFS_STDCALL Vec4Transform_7e7d64(void* out, const void* vector, const void* matrix);
}

namespace nfs::render {
alignas(16) constinit float defaultWorldTransform[kDefaultWorldTransformElements]{};
static_assert(sizeof(defaultWorldTransform) == 0x40);

struct __attribute__((may_alias)) FrameMatricesArguments {
    const void* volatile transform;
    int volatile viewIndex;
};
static_assert(sizeof(FrameMatricesArguments) == 8);
static_assert(offsetof(FrameMatricesArguments, viewIndex) == 4);

namespace {
template<class T> volatile T& At(void* base, unsigned offset) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(static_cast<unsigned char*>(base) + offset);
}
template<class T> volatile T& Global(unsigned address) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(address);
}

struct alignas(16) Matrix { unsigned words[16]; };
struct alignas(16) Vector { unsigned words[4]; };
struct Workspace {
    Matrix worldView;
    Matrix worldViewProjection;
    Matrix inverseWorld;
    Matrix shadowTransform;
    Vector eyePosition;
    Vector localEyePosition;
    Vector localLightDirection;
};

enum class Parameter : unsigned {
    LocalEyePosition = 56,
    LocalLightDirection = 57,
    ShadowTransform = 78,
    LocalWorld = 97,
    WorldView = 100,
    WorldViewProjection = 101,
};

void* CurrentShader() { return Global<void*>(NFS_AT(bss_00982C80)); }
void* ShaderEffect(void* shader) { return At<void*>(shader, offsetof(ShaderBase, material)); }
void* Handle(void* shader, Parameter parameter) {
    void* const parameters = At<void*>(shader, offsetof(ShaderBase, params));
    return At<void*>(parameters, static_cast<unsigned>(parameter) * sizeof(ShaderParam) +
                                offsetof(ShaderParam, handle));
}
bool UsesDeviceTransforms(void* shader) {
    return At<unsigned char>(shader, offsetof(ShaderBase, usesShaderProgram)) == 0;
}
void PublishDeviceMatrix(platform::render::SceneMatrix kind, const void* matrix) {
    void* const device = Global<void*>(NFS_AT(bss_00982BDC));
    ::nfs::platform::render::SetSceneMatrix(device, kind, 0, matrix);
}
void PublishShaderMatrix(Parameter parameter, const void* matrix) {
    void* const shader = CurrentShader();
    void* const effect = ShaderEffect(shader);
    void* const handle = Handle(shader, parameter);
    ::nfs::platform::render::MaterialSetMatrix(static_cast<::nfs::platform::render::Material*>(effect),static_cast<::nfs::platform::render::MaterialParameter*>(handle), matrix);
}
void PublishShaderVector(Parameter parameter, const void* vector) {
    void* const shader = CurrentShader();
    void* const effect = ShaderEffect(shader);
    void* handle = Handle(shader, parameter);
    if (parameter == Parameter::LocalEyePosition) {
        const auto* prepared = platform::render::MaterialDrawParameterHandles(
            static_cast<platform::render::Material*>(effect));
        if (prepared && prepared->localEyePosition) handle = prepared->localEyePosition;
    }
    ::nfs::platform::render::MaterialSetVector(static_cast<::nfs::platform::render::Material*>(effect),static_cast<::nfs::platform::render::MaterialParameter*>(handle), vector);
}

void PublishCameraVectors(SceneView& view, const void* transform, Workspace& work) {
    void* const shader = CurrentShader();
    const bool eye = Handle(shader, Parameter::LocalEyePosition) != nullptr;
    const bool light = Handle(shader, Parameter::LocalLightDirection) != nullptr;
    if (!eye && !light) return;

    void* const camera = view.camera;
    work.eyePosition.words[0] = At<unsigned>(camera, 0x40);
    work.eyePosition.words[1] = At<unsigned>(camera, 0x44);
    work.eyePosition.words[2] = At<unsigned>(camera, 0x48);
    work.eyePosition.words[3] = 0x3f800000;
    camera::InvertRigidTransform_6bde60(&work.inverseWorld, transform);
    Vec4Transform_7e7d64(&work.localEyePosition, &work.eyePosition, &work.inverseWorld);
    if (eye) PublishShaderVector(Parameter::LocalEyePosition, &work.localEyePosition);
    if (light) {
        auto* const source =
            reinterpret_cast<unsigned char*>(ReadVolatileSkyLightingState()) + 0x180;
        Vec4Transform_7e7d64(&work.localLightDirection, source, &work.inverseWorld);
        // The existing numeric provider permits the original in-place alias.
        ::nfs::CodeAt<void(void*, const void*)>(0x0045f490)(
            &work.localLightDirection, &work.localLightDirection);
        PublishShaderVector(Parameter::LocalLightDirection, &work.localLightDirection);
    }
}

void PublishShadowTransform(const void* transform, Workspace& work) {
    switch (At<unsigned>(CurrentShader(), 4)) {
        // Xbox grass and normal-mapped cars consume the same SHADOWTRANSFORM
        // as their registry owners (006c8000), but have separate format IDs.
        case 25: case 26: case 28:
            if (platform::render::native::ActiveGraphicsProfile(
                    Global<void*>(NFS_AT(bss_00982BDC))) != GraphicsProfile::Xbox360 ||
                !Handle(CurrentShader(), Parameter::ShadowTransform)) break;
            [[fallthrough]];
        case 0: case 1: case 3: case 4: case 5: case 0x12: {
            auto* const matrices = Global<unsigned char*>(NFS_AT(bss_00919C70));
            MatrixMultiply_7e7d5e(&work.shadowTransform, transform, matrices + 0x40);
            PublishShaderMatrix(Parameter::ShadowTransform, &work.shadowTransform);
            break;
        }
        default: break;
    }
}
}

void FrameMatrices::PublishArguments(FrameMatricesArguments& arguments) {
    const void* const transform = arguments.transform;
    const int viewIndex = arguments.viewIndex;
    // The view array contains 24 records. Retain the existing caller guard.
    if (static_cast<unsigned>(viewIndex) >= SceneViewRegistry::Count || transform == nullptr) return;
    void* const toggle = RenderState::BindingCache().primaryPass;
    const bool alternate = toggle != nullptr && At<unsigned char>(toggle, 0x50) != 0;
    ++FrameCounters::Current().transformRequests;
    if (transform == DefaultWorldTransform()) ++FrameCounters::Current().defaultTransformRequests;

    void* shader = CurrentShader();
    if (transform == Global<const void*>(NFS_AT(bss_00988554)) &&
        shader == Global<void*>(NFS_AT(bss_00988550)) &&
        viewIndex == Global<int>(NFS_AT(data_008FAE9C))) return;

    auto& view = SceneViewRegistry::Data()[viewIndex];
    auto* const matrices = static_cast<unsigned char*>(view.platform);
    auto* const projection = matrices + (alternate ? 0xc0 : 0x40);
    auto* const viewProjection = matrices + (alternate ? 0x100 : 0x80);
    const bool changedView = viewIndex != Global<int>(NFS_AT(data_008FAE9C));
    if ((changedView || shader != Global<void*>(NFS_AT(bss_00988550))) &&
        UsesDeviceTransforms(shader)) {
        PublishDeviceMatrix(platform::render::SceneMatrix::View, matrices);
        PublishDeviceMatrix(platform::render::SceneMatrix::Projection, projection);
        shader = CurrentShader();
    }
    if (changedView) {
        const unsigned changes = FrameCounters::Current().viewChanges + 1u;
        Global<int>(NFS_AT(data_008FAE9C)) = arguments.viewIndex;
        FrameCounters::Current().viewChanges = changes;
    }
    ++FrameCounters::Current().transformChanges;
    void* const worldView = Handle(shader, Parameter::WorldView);
    Global<void*>(NFS_AT(bss_00988550)) = shader;
    Global<const void*>(NFS_AT(bss_00988554)) = transform;

    Workspace work;
    if (worldView != nullptr) {
        MatrixMultiply_7e7d5e(&work.worldView, transform, matrices);
        PublishShaderMatrix(Parameter::WorldView, &work.worldView);
        shader = CurrentShader();
    }
    void* const localWorld = Handle(shader, Parameter::LocalWorld);
    if (localWorld != nullptr) {
        ::nfs::platform::render::MaterialSetMatrix(static_cast<::nfs::platform::render::Material*>(ShaderEffect(shader)),static_cast<::nfs::platform::render::MaterialParameter*>(localWorld), transform);
        shader = CurrentShader();
    }
    if (UsesDeviceTransforms(shader)) {
        PublishDeviceMatrix(platform::render::SceneMatrix::World, transform);
        shader = CurrentShader();
    }
    if (!UsesDeviceTransforms(shader)) {
        MatrixMultiply_7e7d5e(&work.worldViewProjection, transform, viewProjection);
        PublishShaderMatrix(Parameter::WorldViewProjection, &work.worldViewProjection);
    }
    PublishCameraVectors(view, transform, work);
    PublishShadowTransform(transform, work);
}

void FrameMatrices::Invalidate() {
    Global<void*>(NFS_AT(bss_00988550)) = nullptr;
    Global<const void*>(NFS_AT(bss_00988554)) = nullptr;
    Global<int>(NFS_AT(data_008FAE9C)) = -1;
}

void FrameMatrices::Publish(const void* transform, int viewIndex) {
    FrameMatricesArguments arguments{transform, viewIndex};
    PublishArguments(arguments);
}

struct FrameMatricesEntries {
    static void Publish(FrameMatricesArguments* arguments) {
        FrameMatrices::PublishArguments(*arguments);
    }
};

// Borrow the two original cells: device callbacks precede the final index read.
__attribute__((naked)) void PublishFrameMatrices_6c8000(void*, int) {
    asm volatile("lea 4(%%esp),%%eax; push %%eax; call %P0; add $4,%%esp; ret"
                 :: "i"(&FrameMatricesEntries::Publish));
}
}  // namespace nfs::render

NFS_BIND_CODE(0x006c8000, nfs::render::PublishFrameMatrices_6c8000);
NFS_DIAGNOSTIC_CODE(0x006c8000, nfs::render::PublishFrameMatrices_6c8000);
