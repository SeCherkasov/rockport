#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/early_shared_numeric_operands.h"
#include "game/runtime/flow/manager.h"
#include "game/sim/cinematic_storage.h"
#include "game/car/original_data/objects.h"
#include "game/render/scene/render_frame_stamp.h"
#include "game/render/geometry/frame_arena_storage.h"
#include "game/anim/channels/door_fade_storage.h"
#include "game/render/scene/frame_matrices.h"
#include "game/render/scene/scene_view_layout.h"
#include "game/math/matrices/matrix.h"
#include "game/math/vectors/vector_transform.h"
#include "game/array/element_lifetime.h"
#include "game/car/render/car_view_renderer.h"
#include "game/car/render/car_render_info_construction.h"
#include "game/car/render/door_transform_banks.h"
#include "game/car/render/car_render_texture_bindings.h"
#include "game/render/geometry/frame_arena.h"
#include "game/render/lighting/directional_lights.h"
#include "game/render/scene/model_renderer.h"
#include "game/car/render/car_model_renderer.h"
#include "game/render/models/scene_model.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/field.h"
#include "core/hook.h"
#include "game/render/scene/scene_view.h"
#include "game/render/scene/view_projection.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/x87.h"
#include "core/original_data/shared/objects.h"
#include "game/world/effects/car_effect_resources.h"
#include "game/world/original_data/objects.h"
#include "game/world/render/matrix_multiply.h"

namespace nfs::car {
float DotTransformed_738440(const void* matrix, void* actor);
using DotTransformed_738440Fn = float(const void* matrix, void* actor);
}  // namespace nfs::car

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::camera {
int GreatestOf3(int first, int second, int third);
}  // namespace nfs::camera
namespace nfs::math {
void CopyMatrix4x4_444fe0(void* destination, const void* source);
void InvertAffine(void* result, const void* source);
}  // namespace nfs::math
namespace nfs::str {
unsigned Hash(const char* text);
}  // namespace nfs::str

namespace nfs::car {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

struct __attribute__((may_alias)) ArenaPublicationWord {
    unsigned value;
};

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

// Words of the local matrices and vectors: the original moves some of them
// as integers and loads others onto the register stack, so every access
// goes through a byte copy rather than a typed lvalue.
template <class T>
T Load(const void* base, unsigned offset) {
    T value;
    __builtin_memcpy(&value, static_cast<const unsigned char*>(base) + offset,
                     sizeof value);
    return value;
}

template <class T>
void Store(void* base, unsigned offset, T value) {
    ::nfs::StoreWord(base, offset, value);
}

long double Wide(float value) {
    return value;
}

}  // namespace

using ViewCopyMatrixFn = void(void* result, const void* source);
using ViewRotateFn = void* (void* result, const void* source,
                                  int angle);

// Part of 0x0074E160 (inline there, four times per wheel set): copy the
// wheel's matrix into `camera`, turn it about X by `angle` with the
// translation cleared to (0,0,0,1) and put the translation words back
// (e.g. 0x0074F4EF..0x0074F581).
[[gnu::always_inline]] inline void* TiltWheelFrame(unsigned char* camera,
                                                const void* source,
                                                int angle) {
    ::nfs::Named<ViewCopyMatrixFn>(&::nfs::math::CopyMatrix4x4_444fe0)(camera, source);
    const unsigned x = Load<unsigned>(camera, 0x30);
    const unsigned y = Load<unsigned>(camera, 0x34);
    const unsigned z = Load<unsigned>(camera, 0x38);
    Store<unsigned>(camera, 0x30, 0u);
    Store<unsigned>(camera, 0x34, 0u);
    Store<unsigned>(camera, 0x38, 0u);
    Store<unsigned>(camera, 0x3c, 0x3f800000u);
    ::nfs::CodeAt<ViewRotateFn>(0x006bdbb0u)(camera, camera, angle);
    Store<unsigned>(camera, 0x30, x);
    Store<unsigned>(camera, 0x34, y);
    Store<unsigned>(camera, 0x38, z);
    return camera;
}

using ViewManagerFn = void*();
using ViewGarageFn = int NFS_THISCALL(void* manager);
using ViewPlainFn = void NFS_THISCALL(void* self);
using ViewGreatestFn = int(int force, int low, int high);
using ViewInvertFn = void(void* result, const void* source);
using ViewDistanceFn = long double(const void* a, const void* b);
using ViewInsideFn = int(const void* low, const void* high,
                                 const void* point, unsigned margin);
using ViewComposeFn = void(void* result, unsigned rows,
                                   const void* translation);
using ViewIdentityFn = void* (void* matrix);
using ViewCullFn = void NFS_THISCALL(void* culler, const void* eye,
                                             int steer);
using ViewShadowFn = void NFS_THISCALL(void* self, void* view,
                                               const void* position,
                                               unsigned scale,
                                               void* localWorld,
                                               void* worldLocal,
                                               void* biasedIdentity);
using ViewDamageFn = void NFS_THISCALL(void* damage, void* matrix);
using ViewPartMatrixFn = void* NFS_THISCALL(void* damage, int part);
using ViewPartHiddenFn = bool NFS_THISCALL(void* damage, int part);
using ViewQuatFromFn = void NFS_THISCALL(void* quat,
                                                 const void* matrix);
using ViewSlerpFn = void NFS_THISCALL(void* from, void* result,
                                              const void* to,
                                              unsigned amount);
using ViewCopy4Fn = void NFS_THISCALL(void* self, const void* source);
using ViewScaleFn = void(void* result, const void* source,
                                 unsigned scale);
using ViewScaleAddFn = void(void* result, const void* base,
                                    const void* direction, float scale);
using ViewQuatToMatrixFn = void NFS_THISCALL(void* quat,
                                                     void* matrix);
using ViewHashFn = unsigned(const char* text);
using ViewPartParamFn = int NFS_THISCALL(void* part, unsigned key,
                                                 int fallback);
using ViewExtraOffsetFn = const void* NFS_THISCALL(void* attrib);

struct __attribute__((may_alias)) CarViewArguments {
    render::SceneView* volatile view;
    const void* volatile worldPosition;
    const void* volatile bodyMatrix;
    void* volatile tireMatrices;
    void* volatile brakeMatrices;
    volatile unsigned unused18;
    volatile unsigned extraFlags;
    volatile unsigned unused20;
    volatile int mirrored;
    volatile unsigned shadowScale;
    volatile unsigned unused2c;
    volatile unsigned unused30;
};
static_assert(sizeof(CarViewArguments) == 48);
static_assert(offsetof(CarViewArguments, extraFlags) == 0x18);
static_assert(offsetof(CarViewArguments, mirrored) == 0x20);
static_assert(offsetof(CarViewArguments, shadowScale) == 0x24);

// All arena allocations are borrowed until the render frame ends. A failed
// stage culls or skips its draw; it does not release frame-arena storage.
struct CarViewFrame {
    explicit CarViewFrame(volatile CarViewArguments& value) : incoming(value) {}
    volatile CarViewArguments& incoming;
    render::SceneView* view;
    alignas(16) unsigned char position[12];
    alignas(16) unsigned char cameraEye[16];
    alignas(16) unsigned char localEye[16];
    alignas(16) unsigned char inverseWorld[64];
    alignas(16) unsigned char scratchMatrix[64];
    alignas(16) unsigned char baseLight[0x130];
    void* light;
    unsigned char* worldMatrix;
    unsigned char* lightingMatrix;
    unsigned char* biasedWorld;
    unsigned char* biasedIdentity;
    int inFrontEnd;
    unsigned bodyEnvironment;
    unsigned tireEnvironment;
    int bodyLod;
    int tireLod;
    unsigned bodyFlags;
    unsigned char* ride;
    void* skin;
    void* spoilerSkin;
    void* roofSkin;
    void* tint;
    alignas(16) unsigned char pivot[256];
    alignas(16) unsigned char axle[256];
    alignas(16) unsigned char brakePivot[256];
    alignas(16) unsigned char turned[64];
    alignas(16) unsigned char chain[64];
    int frontTilt;
    int rearTilt;
    int visible[4];
    unsigned char* tireLight;

    void SubmitModel(render::SceneModel* model, void* matrix, void* lights, unsigned flags) {
        view = incoming.view;
        render::ModelRenderer::PrepareVisibleElements(view, model, matrix, lights, flags, nullptr);
    }
    void SubmitPart(void* modelSlot, void* matrix, void* lights, unsigned flags) {
        view = incoming.view;
        CarModelRenderer::RenderPart(view, modelSlot, matrix, lights, flags);
    }
};

CarViewRenderer::Preparation CarViewRenderer::PrepareView(CarViewFrame& frame) {
    auto* const bytes = reinterpret_cast<unsigned char*>(&record_);
    // 0x0074E160..0x0074E229: position, pixel size, early cull.
    const void* const position = frame.incoming.worldPosition;
    Store<unsigned>(frame.position, 0x0, Load<unsigned>(position, 0x0));
    Store<unsigned>(frame.position, 0x4, Load<unsigned>(position, 0x4));
    Store<unsigned>(frame.position, 0x8, Load<unsigned>(position, 0x8));
    frame.view = frame.incoming.view;
    void* const traffic = record_.carType;
    if (traffic != nullptr && At<int>(traffic, 0x94) == 1) {
        ++static_cast<::nfs::render::SceneView*>(frame.view)->unknown50;
    }
    auto* const sceneView = static_cast<::nfs::render::SceneView*>(frame.view);
    int pixel = sceneView->ProjectedSphereSize(
        reinterpret_cast<const float*>(frame.position), Load<float>(bytes, 0x17a8));
    if (static_cast<::nfs::render::SceneView*>(frame.view)->index == 0xf) {
        auto* const mainView = reinterpret_cast<::nfs::render::SceneView*>(
            NFS_AT(bss_00919650));
        pixel = mainView->ProjectedSphereSize(
            reinterpret_cast<const float*>(frame.position), Load<float>(bytes, 0x17a8));
    }
    if (::nfs::render::SceneViewLayout::RequestedCameraMode() == 3 &&
        Global<int>(NFS_AT(publishedGameFlow, __builtin_offsetof(::nfs::game::GameFlowManager, state))) != 3) {
        pixel = ::nfs::math::IntegerConversion::ToInt32(
            static_cast<long double>(pixel) * NFS_OBJ(rdata_008B2EE4, .field_04));
    }
    if (pixel < static_cast<int>(static_cast<::nfs::render::SceneView*>(frame.view)->minimumPixelSize)) {
        const int kind = static_cast<::nfs::render::SceneView*>(frame.view)->index;
        if (kind != 0xf && kind != 0x10) {
            return Preparation::Culled;
        }
    }
    if (Global<int>(NFS_AT(data_00903320)) == 0) {
        return Preparation::Suppressed;
    }
    unsigned char* const camera = static_cast<unsigned char*>(static_cast<::nfs::render::SceneView*>(frame.view)->camera);
    int isTraffic;
    if (record_.carType != nullptr) {
        isTraffic = At<int>(record_.carType, 0x94) == 2;
    } else {
        isTraffic = 0;
    }

    // 0x0074E261..0x0074E29F: the light context out of the frame heap.
    {
        unsigned char* const cursor = Global<unsigned char*>(::nfs::render::FrameArenaCursorAddress());
        unsigned char* const next = cursor + 0x130;
        if (next < Global<unsigned char*>(::nfs::render::FrameArenaLimitAddress())) {
            Global<unsigned char*>(::nfs::render::FrameArenaCursorAddress()) = next;
            frame.light = cursor;
        } else {
            // Publish overflow before changing its byte count (74E280..74E28A).
            Global<volatile ArenaPublicationWord>(::nfs::render::FrameArenaOverflowFlagAddress()).value = 1;
            auto& overflowBytes =
                Global<volatile ArenaPublicationWord>(::nfs::render::FrameArenaOverflowBytesAddress());
            overflowBytes.value = overflowBytes.value + 0x130u;
            frame.light = nullptr;
        }
    }
    frame.worldMatrix = static_cast<unsigned char*>(
        ::nfs::render::FrameArena::AllocateMatrices(1));
    frame.lightingMatrix = static_cast<unsigned char*>(
        ::nfs::render::FrameArena::AllocateMatrices(1));
    frame.biasedWorld = static_cast<unsigned char*>(
        ::nfs::render::FrameArena::AllocateMatrices(1));
    frame.biasedIdentity = static_cast<unsigned char*>(
        ::nfs::render::FrameArena::AllocateMatrices(1));
    if (frame.light == nullptr || frame.worldMatrix == nullptr || frame.biasedWorld == nullptr ||
        frame.biasedIdentity == nullptr) {
        return Preparation::Culled;
    }
    ::nfs::Named<ViewCopyMatrixFn>(&::nfs::math::CopyMatrix4x4_444fe0)(frame.worldMatrix,
                                                         frame.incoming.bodyMatrix);
    ::nfs::world::eMulMatrix(
        frame.worldMatrix, &::nfs::world::CarEffectResources::EmitterMatrix(), frame.worldMatrix);
    Store<unsigned>(frame.worldMatrix, 0x30, Load<unsigned>(frame.position, 0x0));
    Store<unsigned>(frame.worldMatrix, 0x34, Load<unsigned>(frame.position, 0x4));
    Store<unsigned>(frame.worldMatrix, 0x38, Load<unsigned>(frame.position, 0x8));
    Store<unsigned>(frame.worldMatrix, 0x3c, 0x3f800000u);
    frame.view = frame.incoming.view; // 74E339, after world-matrix callbacks.
    if (frame.view->ClassifyBounds(bytes + 0x90, bytes + 0xa0,
                                   frame.worldMatrix) == 0) {
        return Preparation::Culled;
    }

    // 0x0074E353..0x0074E499: eye, lights.
    unsigned char* const eye = camera + 0x40;
    Store<unsigned>(frame.cameraEye, 0x0, Load<unsigned>(eye, 0x0));
    Store<unsigned>(frame.cameraEye, 0x4, Load<unsigned>(eye, 0x4));
    Store<unsigned>(frame.cameraEye, 0x8, Load<unsigned>(eye, 0x8));
    frame.inFrontEnd = Global<int>(NFS_AT(publishedGameFlow, __builtin_offsetof(::nfs::game::GameFlowManager, state))) == 3;
    Store<unsigned>(frame.cameraEye, 0xc, 0x3f800000u);
    if (Global<int>(NFS_AT(bss_009B0940)) != 0) {
        Global<int>(NFS_AT(bss_00916008)) = 1;
    }
    ::nfs::Named<ViewCopyMatrixFn>(&::nfs::math::CopyMatrix4x4_444fe0)(frame.lightingMatrix,
                                                         frame.incoming.bodyMatrix);
    Store<unsigned>(frame.lightingMatrix, 0x30, Load<unsigned>(frame.position, 0x0));
    Store<unsigned>(frame.lightingMatrix, 0x34, Load<unsigned>(frame.position, 0x4));
    Store<unsigned>(frame.lightingMatrix, 0x38, Load<unsigned>(frame.position, 0x8));
    Store<unsigned>(frame.lightingMatrix, 0x3c, 0x3f800000u);
    reinterpret_cast<::nfs::render::LightContext*>(frame.baseLight)->Reset();
    void* const manager = ::nfs::CodeAt<ViewManagerFn>(0x00516e10u)();
    using ::nfs::render::LightRigPresetId;
    LightRigPresetId preset;
    switch (::nfs::CodeAt<ViewGarageFn>(0x00516e20u)(manager)) {
    case 2:
        preset = LightRigPresetId::Garage2;
        break;
    case 3:
        preset = LightRigPresetId::Garage3;
        break;
    case 4:
        preset = LightRigPresetId::Garage4;
        break;
    case 5:
        preset = LightRigPresetId::Garage5;
        break;
    default:
        preset = LightRigPresetId::GarageDefault;
        break;
    }
    if (Global<int>(NFS_AT(publishedGameFlow, __builtin_offsetof(::nfs::game::GameFlowManager, state))) == 6) {
        preset = LightRigPresetId::World;
    }
    frame.view = frame.incoming.view; // 74E437.
    ::nfs::render::DirectionalLights::Build(
        reinterpret_cast<::nfs::render::LightContext*>(frame.baseLight),
        ::nfs::render::GetLightRigPreset(preset).rig,
        reinterpret_cast<const float*>(frame.position), nullptr,
        reinterpret_cast<const void*>(NFS_AT(bss_00987FC0)), frame.view);
    ::nfs::render::LightContext::Clone(
                    *reinterpret_cast<::nfs::render::LightContext*>(frame.light), frame.lightingMatrix,
                    reinterpret_cast<const void*>(NFS_AT(bss_00987FC0)),
                    reinterpret_cast<const float*>(frame.cameraEye),
                    *reinterpret_cast<::nfs::render::LightContext*>(frame.baseLight));
    At<unsigned>(bytes, 0x100) = ::nfs::render::RenderFrameStamp();
    if (Global<int>(NFS_AT(bss_009B0940)) != 0) {
        Global<int>(NFS_AT(bss_00916008)) = 0;
    }
    ::nfs::render::UpdateCarRenderLightTextures(
        reinterpret_cast<::nfs::render::CarRenderTextureBindings*>(&record_));

    // 0x0074E4A0..0x0074E5B1: environment flag and the two LODs.
    frame.bodyEnvironment = 0;
    frame.tireEnvironment = 0;
    if (Global<int>(NFS_AT(data_008F9334)) == 0 ||
        static_cast<long double>(pixel) < NFS_OBJ(rdata_008B2EE4, .field_00)) {
        frame.bodyEnvironment = 1;
        frame.tireEnvironment = 1;
    }
    int step = 0;
    {
        float first;
        const float* table;
        if (isTraffic != 0) {
            frame.incoming.extraFlags = 0x80000;
            first = NFS_OBJ(carRenderReachAndLodThreshold, .value);
            table = ::nfs::OpaqueAt<const float>(NFS_AT(rdata_008B2ED0));
        } else if (record_.firstModelColumn == 2) {
            first = NFS_OBJ(carRenderReachAndLodThreshold, .value);
            table = ::nfs::OpaqueAt<const float>(NFS_AT(rdata_008B2ED0));
        } else {
            first = NFS_OBJ(sharedFloat120);
            table = ::nfs::OpaqueAt<const float>(NFS_AT(rdata_008B2EBC));
        }
        volatile float pixelSize = static_cast<float>(pixel);
        if (static_cast<long double>(pixel) < first) {
            do {
                ++step;
            } while (pixelSize < table[step]);
        }
    }
    const int lowest = record_.firstModelColumn;
    const int highest = record_.lastModelColumn;
    frame.bodyLod = lowest + step < highest ? lowest + step : highest;
    frame.tireLod = lowest + step < highest ? lowest + step : highest;
    if (Global<int>(NFS_AT(data_00903384)) != -1) {
        frame.bodyLod = ::nfs::Named<ViewGreatestFn>(&::nfs::camera::GreatestOf3)(
            Global<int>(NFS_AT(data_00903384)), lowest, highest);
    }
    if (Global<int>(NFS_AT(data_00903388)) != -1) {
        frame.tireLod = ::nfs::Named<ViewGreatestFn>(&::nfs::camera::GreatestOf3)(
            Global<int>(NFS_AT(data_00903388)), lowest, highest);
    }
    if (frame.bodyLod == -1 && frame.tireLod == -1) {
        return Preparation::Culled;
    }

    // 0x0074E5B7..0x0074E5F5: flags from the ride's vehicle entry.
    frame.ride = static_cast<unsigned char*>(record_.ride);
    if (frame.ride != nullptr &&
        At<int>(Global<unsigned char*>(NFS_AT(bss_009B09D8)) +
                    At<int>(frame.ride, 0x0) * 0xd0,
                0x94) != 0) {
        // 74E5D9..F5: capture the scene pointer before publishing the
        // actual flags cell; the second publication uses the held flags.
        const unsigned flags = frame.incoming.extraFlags | 0x800u;
        void* const scene = Global<void*>(::nfs::sim::CinematicDirectorAddress());
        frame.incoming.extraFlags = flags;
        if (scene != nullptr) {
            frame.incoming.extraFlags = flags | 0x80000u;
        }
    }

    // 0x0074E5F8..0x0074E6CA: camera inside the car, flashing.
    ::nfs::Named<ViewInvertFn>(&::nfs::math::InvertAffine)(frame.inverseWorld, frame.worldMatrix);
    ::nfs::math::eMulVector3(frame.localEye, frame.inverseWorld, eye);
    volatile float distance =
        ::nfs::CodeAt<ViewDistanceFn>(0x0045f340u)(eye,
                                                            frame.worldMatrix + 0x30);
    if (frame.bodyLod == 0 && distance < NFS_OBJ(earlySharedFloatFour, .four) &&
        (frame.view = frame.incoming.view)->index == 1 && Global<void*>(::nfs::sim::CinematicDirectorAddress()) == nullptr) {
        Store<float>(frame.localEye, 0x8,
                     Load<float>(frame.localEye, 0x8) + NFS_OBJ(sharedGeneralHalf));
        if (::nfs::CodeAt<ViewInsideFn>(0x0045fde0u)(
                bytes + 0x90, bytes + 0xa0, frame.localEye, 0u) != 0) {
            return Preparation::Culled;
        }
        Store<float>(frame.localEye, 0x8,
                     Load<float>(frame.localEye, 0x8) - NFS_OBJ(sharedGeneralHalf));
    }
    if (At<unsigned char>(bytes, 0x17c0) == 1 &&
        At<float>(bytes, 0x17c4) > NFS_OBJ(sharedFloatZero)) {
        return Preparation::Suppressed;
    }

    // 0x0074E6D0..0x0074E7A0: the biased world matrices.
    ::nfs::Named<ViewCopyMatrixFn>(&::nfs::math::CopyMatrix4x4_444fe0)(frame.biasedWorld, frame.worldMatrix);
    ::nfs::CodeAt<ViewComposeFn>(0x00466a60u)(frame.biasedIdentity,
        reinterpret_cast<unsigned>(::nfs::render::DefaultWorldTransform()), frame.position);
    void* const inis = Global<void*>(::nfs::sim::CinematicDirectorAddress());
    if (inis != nullptr) {
        Slot<ViewPlainFn>(inis, 0x3c)(inis);
    }
    if (frame.incoming.mirrored == 0) {
        Store<float>(frame.biasedWorld, 0x38,
                     Load<float>(frame.biasedWorld, 0x38) + NFS_OBJ(earlySharedFloat0p01));
        volatile float bias =
            (Wide(distance) - NFS_OBJ(earlySharedFloat0p1)) / distance;
        if (frame.inFrontEnd != 0) {
            float value = bias;
            unsigned bits;
            __builtin_memcpy(&bits, &value, sizeof bits);
            frame.view = frame.incoming.view; // 74E73C.
            render::ViewProjection::BiasPlacementForDepth(
                frame.view, frame.biasedWorld, bits);
        }
        {
            float value = bias;
            unsigned bits;
            __builtin_memcpy(&bits, &value, sizeof bits);
            frame.view = frame.incoming.view; // 74E74B, after the first bias callback.
            render::ViewProjection::BiasPlacementForDepth(
                frame.view, frame.biasedIdentity, bits);
        }
        ::nfs::CodeAt<ViewIdentityFn>(0x004450c0u)(frame.scratchMatrix);
        Store<float>(frame.scratchMatrix, 0x30, -Load<float>(frame.position, 0x0));
        Store<float>(frame.scratchMatrix, 0x34, -Load<float>(frame.position, 0x4));
        Store<float>(frame.scratchMatrix, 0x38, -Load<float>(frame.position, 0x8));
        ::nfs::world::eMulMatrix(
            frame.biasedIdentity, frame.scratchMatrix, frame.biasedIdentity);
    }

    // 0x0074E7A3..0x0074E7FA: steering for the part culler.
    {
        const int right = At<unsigned short>(bytes, 0x1180);
        const int left = At<unsigned short>(bytes, 0x1182);
        const int rightSize = static_cast<unsigned short>(
            right > 0x8000 ? -right : right);
        const int leftSize = static_cast<unsigned short>(
            left > 0x8000 ? -left : left);
        const int steer = rightSize > leftSize ? right : left;
        ::nfs::CodeAt<ViewCullFn>(0x007422d0u)(bytes + 0x1640, frame.localEye,
                                                       steer);
    }

    // 0x0074E7FF..0x0074E8B9: shadow, flags, damage pose.
    if (Global<int>(NFS_AT(data_00903328)) != 0 && frame.incoming.mirrored == 0) {
        frame.view = frame.incoming.view; // 74E80F, held through shadow and damage callbacks.
        if (frame.view->index == 1) {
            ::nfs::CodeAt<ViewShadowFn>(0x00743ea0u)(
                &record_, frame.view, frame.position, frame.incoming.shadowScale,
                frame.worldMatrix, frame.inverseWorld, frame.biasedIdentity);
        }
    } else {
        frame.view = frame.incoming.view; // 74E840, no shadow callback on this path.
    }
    if (Global<int>(NFS_AT(publishedGameFlow, __builtin_offsetof(::nfs::game::GameFlowManager, state))) == 6 && static_cast<::nfs::render::SceneView*>(frame.view)->index != 3) {
        frame.bodyFlags = 0x8000;
    } else {
        frame.bodyFlags = 0;
    }
    {
        const int kind = static_cast<::nfs::render::SceneView*>(frame.view)->index;
        void* const damage = record_.auxiliary;
        if ((kind == 1 || kind == 2) &&
            NFS_OBJ(bss_00925970) > NFS_OBJ(sharedFloatZero)) {
            if (damage != nullptr) {
                Slot<ViewDamageFn>(damage, 0xc)(damage, frame.biasedWorld);
            }
        } else if (damage != nullptr) {
            Slot<ViewDamageFn>(damage, 0x10)(damage, frame.biasedWorld);
        }
    }
    if (record_.carType != nullptr &&
        At<int>(record_.carType, 0x94) == 1) {
        ++static_cast<::nfs::render::SceneView*>(frame.view)->unknown4c;
    }

    return Preparation::Ready;
}

void CarViewRenderer::SubmitBodyModels(CarViewFrame& frame) {
    auto* const bytes = reinterpret_cast<unsigned char*>(&record_);
    // 0x0074E8BC..0x0074ECA8: materials and the 76 body model slots.
    frame.skin = record_.paintMaterial;
    frame.spoilerSkin =
        At<void*>(bytes, 0xec) != nullptr ? At<void*>(bytes, 0xec) : frame.skin;
    frame.roofSkin =
        At<void*>(bytes, 0xf0) != nullptr ? At<void*>(bytes, 0xf0) : frame.skin;
    frame.tint = record_.rimMaterial;
    for (int model = 0; model < 0x4c; ++model) {
        void* const final = ::nfs::render::FrameArena::AllocateBytes(0x40);
        if (final == nullptr) {
            continue;
        }
        ::nfs::math::CopyMatrixInto(final, frame.biasedWorld);
        unsigned* const slot = reinterpret_cast<unsigned*>(
            bytes + 0xb84 + model * 20 + frame.bodyLod * 4);
        const unsigned word = *slot;
        void* material = frame.skin;
        if ((word & ~3u) == 0 || (word & 1u) != 0) {
            continue;
        }
        int draw;
        switch (model) {
        case 24: case 34: case 44: case 62:
        case 66: case 67: case 68: case 69:
            continue;
        case 33: case 42: {
            // 0x0074E96A: the mirror, never in a reflection. The barrier
            // keeps GCC from splitting the loop on the flag.
            if (::nfs::Opaque(frame.incoming.mirrored) != 0) {
                continue;
            }
            void* const mirror = reinterpret_cast<void*>(word & ~3u);
            reinterpret_cast<::nfs::render::SceneModel*>(mirror)->ReplaceLightMaterial(0xd6d6080au, record_.paintMaterial);
            frame.SubmitModel(
                reinterpret_cast<::nfs::render::SceneModel*>(mirror),
                frame.biasedWorld,
                frame.light,
                frame.bodyFlags | frame.bodyEnvironment | frame.incoming.extraFlags);
            continue;
        }
        default:
            break;
        }
        // 0x0074E9BB..0x0074EC75: the ride's visibility byte per slot.
        frame.ride = static_cast<unsigned char*>(record_.ride);
        draw = static_cast<signed char>(frame.ride[0x274 + model]);
        switch (model) {
        case 1: case 17: case 18: case 19: case 20:
        case 25: case 26: case 27: case 35: case 36: case 37:
            if (Global<unsigned char>(NFS_AT(data_00903310)) == 0) {
                continue;
            }
            break;
        default:
            break;
        }
        switch (model) {
        case 13: case 14: case 21: case 22: {
            // 0x0074EAB0: doors swing on the police car only.
            if (At<int>(frame.ride, 0x0) != 0x33) {
                break;
            }
            int door = 0;
            if (model == 0x15) {
                door = 0;
            } else if (model == 0xd) {
                door = 1;
            } else if (model == 0xe) {
                door = 2;
            } else if (model == 0x16) {
                door = 3;
            }
            // One copy of the swing code for all four doors, as the
            // original has it (GCC would clone it per door).
            door = ::nfs::Opaque(door);
            const unsigned char* const swingAt =
                ::nfs::Opaque(reinterpret_cast<const unsigned char*>(
                    ::nfs::anim::DoorFadeChannelsOutput())) + door * 4;
            const float amount = Load<float>(swingAt, 0x0);
            if (amount == 0.0f) {
                ::nfs::world::eMulMatrix(
                    final,
                    ClosedDoorTransforms().Matrix(door),
                    frame.biasedWorld);
            } else if (Load<unsigned>(swingAt, 0x0) == 0x3f800000u) {
                ::nfs::world::eMulMatrix(
                    final,
                    OpenDoorTransforms().Matrix(door),
                    frame.biasedWorld);
            } else {
                // 0x0074EB5B..0x0074EC47: blend closed and open.
                alignas(16) unsigned char open[16];
                alignas(16) unsigned char closed[16];
                alignas(16) unsigned char blend[16];
                alignas(16) unsigned char hinge[16];
                alignas(16) unsigned char swing[64];
                const auto& openTransforms = OpenDoorTransforms();
                const auto& closedTransforms = ClosedDoorTransforms();
                ::nfs::CodeAt<ViewQuatFromFn>(0x00732280u)(
                    open, openTransforms.Matrix(door));
                ::nfs::CodeAt<ViewQuatFromFn>(0x00732280u)(
                    closed,
                    closedTransforms.Matrix(door));
                ::nfs::CodeAt<ViewSlerpFn>(0x00463a20u)(
                    closed, blend, open,
                    Load<unsigned>(swingAt, 0x0));
                ::nfs::CodeAt<ViewCopy4Fn>(0x00466980u)(
                    hinge,
                    openTransforms.Translation(door));
                ::nfs::CodeAt<ViewScaleFn>(0x0045c8f0u)(
                    hinge, hinge, Load<unsigned>(swingAt, 0x0));
                ::nfs::CodeAt<ViewScaleAddFn>(0x0045f680u)(
                    hinge, hinge,
                    closedTransforms.Translation(door),
                    NFS_OBJ(sharedUnitAndBaseInterface, .unity) -
                        Load<float>(swingAt, 0x0));
                ::nfs::CodeAt<ViewQuatToMatrixFn>(0x00466af0u)(
                    blend, swing);
                ::nfs::CodeAt<ViewCopy4Fn>(0x00444fa0u)(swing + 0x30,
                                                                hinge);
                ::nfs::world::eMulMatrix(
                    final, swing, frame.biasedWorld);
            }
            break;
        }
        case 63:
            // 0x0074EA07: the hood takes its own skin when one is set.
            if (At<void*>(bytes, 0xf8) != nullptr) {
                material = At<void*>(bytes, 0xdc);
            }
            draw &= 1;
            break;
        case 43:
            // 0x0074EC4F: the driver.
            draw &= 1;
            if (Global<int>(NFS_AT(publishedGameFlow, __builtin_offsetof(::nfs::game::GameFlowManager, state))) == 3) {
                draw = 0;
            }
            if (At<int>(frame.ride, 0x0) == 0x33) {
                draw &= Global<int>(NFS_AT(bss_009B0920));
            } else {
                draw &= Global<int>(NFS_AT(data_0090330C));
            }
            break;
        default:
            draw &= 1;
            break;
        }
        if (draw == 0) {
            continue;
        }
        // 0x0074EA26..0x0074EC9B: skin, tint, draw with the damage pose.
        reinterpret_cast<::nfs::render::SceneModel*>(*slot & ~3u)->ReplaceLightMaterial(0xd6d6080au, material);
        reinterpret_cast<::nfs::render::SceneModel*>(*slot & ~3u)->ReplaceLightMaterial(0x471a1dcau, frame.tint);
        void* const damage = record_.auxiliary;
        if (damage != nullptr && model != 0x2b) {
            if (model > 0x17) {
                continue;
            }
            void* const part = Slot<ViewPartMatrixFn>(damage, 0x18)(
                damage, model);
            ::nfs::math::CopyMatrixInto(final, part);
            void* const again = record_.auxiliary;
            if (Slot<ViewPartHiddenFn>(again, 0x1c)(again, model)) {
                continue;
            }
        }
        frame.SubmitPart(
            slot,
            final,
            frame.light,
            frame.bodyFlags | frame.bodyEnvironment | frame.incoming.extraFlags);
    }

}

void CarViewRenderer::SubmitAccessories(CarViewFrame& frame) {
    auto* const bytes = reinterpret_cast<unsigned char*>(&record_);
    // 0x0074ECAE..0x0074ED82: license plates along the marker list.
    frame.ride = static_cast<unsigned char*>(record_.ride);
    if (frame.bodyLod <= At<int>(frame.ride, 0x18) || frame.incoming.mirrored != 0) {
        ::nfs::CodeAt<ViewIdentityFn>(0x00466f20u)(frame.scratchMatrix);
        ::nfs::CodeAt<ViewRotateFn>(0x006bdc60u)(frame.scratchMatrix, frame.scratchMatrix, 0x4000);
        void* node = At<void*>(bytes, 0x234);
        if (node != bytes + 0x234) {
            do {
                unsigned char* const marker = At<unsigned char*>(node, 0x10);
                void* const plate =
                    ::nfs::render::FrameArena::AllocateMatrices(1);
                if (plate != nullptr) {
                    ::nfs::world::eMulMatrix(
                        plate, frame.scratchMatrix, marker + 0x10);
                    ::nfs::world::eMulMatrix(
                        plate, plate, frame.biasedWorld);
                    void* const model = reinterpret_cast<void*>(
                        At<unsigned>(bytes, 0x10e8 + record_.firstModelColumn * 4) &
                        ~3u);
                    if (model != nullptr) {
                        frame.SubmitModel(
                            reinterpret_cast<::nfs::render::SceneModel*>(model),
                            plate,
                            frame.light,
                            frame.bodyFlags | frame.bodyEnvironment | frame.incoming.extraFlags);
                    }
                }
                node = *static_cast<void**>(node);
            } while (node != bytes + 0x234);
        }
    }

    // 0x0074ED84..0x0074EE81: the spoiler, on its marker when one is set.
    if (frame.bodyLod <= At<int>(record_.ride, 0x30)) {
        void* const placed = ::nfs::render::FrameArena::AllocateMatrices(1);
        if (placed != nullptr) {
            unsigned char* const part =
                At<unsigned char*>(record_.ride, 0xf8);
            if (part != nullptr &&
                ::nfs::CodeAt<ViewPartParamFn>(0x00747ac0u)(
                    part,
                    ::nfs::Named<ViewHashFn>(&::nfs::str::Hash)(
                        reinterpret_cast<const char*>(NFS_AT(rdata_008B4D84, 0x4))),
                    0) != 0 &&
                At<void*>(bytes, 0x1288) != nullptr) {
                ::nfs::StoreWord(bytes, 0x1284,
                                 static_cast<void*>(At<void*>(bytes, 0x1288)));
            }
            unsigned char* const marker = At<unsigned char*>(bytes, 0x1284);
            if (marker != nullptr && part != nullptr &&
                static_cast<signed char>(part[5] >> 5) >= 1) {
                void* const model = reinterpret_cast<void*>(
                    At<unsigned>(bytes, 0xef4 + frame.bodyLod * 4) & ~3u);
                if (model != nullptr) {
                    ::nfs::world::eMulMatrix(
                        placed, marker + 0x10, frame.biasedWorld);
                    reinterpret_cast<::nfs::render::SceneModel*>(model)->ReplaceLightMaterial(0xd6d6080au, frame.spoilerSkin);
                    frame.SubmitModel(
                        reinterpret_cast<::nfs::render::SceneModel*>(model),
                        placed,
                        frame.light,
                        frame.bodyEnvironment | frame.incoming.extraFlags);
                }
            } else {
                void* const model = reinterpret_cast<void*>(
                    At<unsigned>(bytes, 0xef4 + frame.bodyLod * 4) & ~3u);
                if (model != nullptr) {
                    reinterpret_cast<::nfs::render::SceneModel*>(model)->ReplaceLightMaterial(0xd6d6080au, frame.spoilerSkin);
                    frame.SubmitModel(
                        reinterpret_cast<::nfs::render::SceneModel*>(model),
                        frame.biasedWorld,
                        frame.light,
                        frame.bodyEnvironment | frame.incoming.extraFlags);
                }
            }
        }
    }

    // 0x0074EE86..0x0074EF45: the roof scoop, same shape.
    if (frame.bodyLod <= At<int>(record_.ride, 0x34)) {
        void* const placed = ::nfs::render::FrameArena::AllocateMatrices(1);
        if (placed != nullptr) {
            unsigned char* const marker = At<unsigned char*>(bytes, 0x128c);
            if (marker != nullptr) {
                ::nfs::world::eMulMatrix(
                    placed, marker + 0x10, frame.biasedWorld);
                void* const model = reinterpret_cast<void*>(
                    At<unsigned>(bytes, 0x105c + frame.bodyLod * 4) & ~3u);
                if (model != nullptr) {
                    reinterpret_cast<::nfs::render::SceneModel*>(model)->ReplaceLightMaterial(0xd6d6080au, frame.roofSkin);
                    frame.SubmitModel(
                        reinterpret_cast<::nfs::render::SceneModel*>(model),
                        placed,
                        frame.light,
                        frame.bodyFlags | frame.bodyEnvironment | frame.incoming.extraFlags);
                }
            } else {
                void* const model = reinterpret_cast<void*>(
                    At<unsigned>(bytes, 0x105c + frame.bodyLod * 4) & ~3u);
                if (model != nullptr) {
                    reinterpret_cast<::nfs::render::SceneModel*>(model)->ReplaceLightMaterial(0xd6d6080au, frame.roofSkin);
                    frame.SubmitModel(
                        reinterpret_cast<::nfs::render::SceneModel*>(model),
                        frame.biasedWorld,
                        frame.light,
                        frame.bodyFlags | frame.bodyEnvironment | frame.incoming.extraFlags);
                }
            }
        }
    }

}

void CarViewRenderer::PrepareWheelFrames(CarViewFrame& frame) {
    auto* const bytes = reinterpret_cast<unsigned char*>(&record_);
    // 0x0074EF4A..0x0074F2A7: per-wheel wheel pivot, axle and brake wheel pivot.
    ::nfs::array::ForEachStridedElement(frame.pivot, 0x40, 4,
                                                      ::nfs::array::LeaveElementUninitialized);
    ::nfs::array::ForEachStridedElement(frame.axle, 0x40, 4,
                                                      ::nfs::array::LeaveElementUninitialized);
    ::nfs::array::ForEachStridedElement(frame.brakePivot, 0x40, 4,
                                                      ::nfs::array::LeaveElementUninitialized);
    const float scale = NFS_OBJ(data_00903314);
    const float markerRear = record_.rearRadius;
    const float markerFront = record_.frontRadius;
    long double pushFront = NFS_OBJ(sharedFloatZero);
    long double pushRear = NFS_OBJ(sharedFloatZero);
    frame.frontTilt = 0;
    frame.rearTilt = 0;
    if (frame.bodyLod <= 1) {
        unsigned char* const tuning = At<unsigned char*>(bytes, 0x17b4);
        frame.frontTilt = ::nfs::math::IntegerConversion::ToInt32(
                         Wide(NFS_OBJ(rdata_008B4D84, .field_00)) *
                         At<float>(tuning, 0xf0)) /
                     360;
        pushFront = Wide(At<float>(tuning, 0xf0)) * NFS_OBJ(earlySharedFloat0p03);
        frame.rearTilt = ::nfs::math::IntegerConversion::ToInt32(
                        Wide(NFS_OBJ(rdata_008B4D84, .field_00)) *
                        At<float>(tuning, 0xf8)) /
                    360;
        pushRear = Wide(At<float>(tuning, 0xf8)) * NFS_OBJ(earlySharedFloat0p03);
    }
    unsigned char* const brakeSet = static_cast<unsigned char*>(frame.incoming.brakeMatrices);
    unsigned char* const tireSet = static_cast<unsigned char*>(frame.incoming.tireMatrices);
    for (int wheel = 0; wheel < 4; ++wheel) {
        const unsigned offset = wheel * 0x40;
        unsigned char* const p = frame.pivot + offset;
        unsigned char* const a = frame.axle + offset;
        unsigned char* const b = frame.brakePivot + offset;
        const float yOffset = At<float>(bytes, 0x110 + wheel * 4);
        const float wheelSize = At<float>(bytes, 0x130 + wheel * 4);
        const unsigned radius = At<unsigned>(bytes, 0x140 + wheel * 4);
        volatile float pivotY = Wide(wheelSize) *
                                At<float>(bytes, 0x120 + (wheel >= 2) * 4) *
                                scale;
        const float marker = offset < 0x80 ? markerFront : markerRear;
        for (unsigned i = 0; i < 0x40; i += 4) {
            const unsigned one = (i % 0x14) == 0 ? 0x3f800000u : 0u;
            Store<unsigned>(p, i, one);
            Store<unsigned>(a, i, one);
            Store<unsigned>(b, i, one);
        }
        Store<float>(p, 0x14, wheelSize);
        // Native 74F10D..74F118 loads and stores this radius through x87;
        // the separate radius at p+0 remains the original raw word.
        asm volatile("flds %1\n\tfstps %0"
                     : "=m"(*reinterpret_cast<float*>(p + 0x28))
                     : "m"(radius)
                     : "st", "memory");
        Store<float>(p, 0x34, -Wide(pivotY));
        Store<unsigned>(p, 0x0, radius);
        if (yOffset < NFS_OBJ(sharedFloatZero)) {
            Store<float>(a, 0x34, -(Wide(pivotY) + yOffset));
        } else {
            Store<float>(a, 0x34, -(Wide(yOffset) - pivotY));
        }
        if (!(marker == 0.0f)) {
            Store<float>(b, 0x34, Wide(marker) * wheelSize + -Wide(pivotY));
        }
        Store<float>(a, 0x38, Load<float>(a, 0x38) -
                                  (offset < 0x80 ? pushFront : pushRear));
        Store<unsigned>(tireSet,
                        offset + 0x34, 0u);
        Store<unsigned>(brakeSet,
                        offset + 0x34, 0u);
    }

    frame.visible[0] = 0;
    frame.visible[1] = 0;
    frame.visible[2] = 0;
    frame.visible[3] = 0;
    frame.tireLight = nullptr;

}

void CarViewRenderer::SubmitTires(CarViewFrame& frame) {
    auto* const bytes = reinterpret_cast<unsigned char*>(&record_);
    bool selectedView = false;
    // 0x0074F2AD..0x0074FCA7: the four tires.
    frame.ride = static_cast<unsigned char*>(record_.ride);
    if (At<int>(frame.ride, 0x0) != 4 && frame.ride[0x2b6] != 0 &&
        frame.bodyLod <= At<int>(frame.ride, 0x28)) {
        unsigned char* const tires = static_cast<unsigned char*>(
            ::nfs::render::FrameArena::AllocateMatrices(4));
        const unsigned offBits = Load<unsigned>(
            ::nfs::CodeAt<ViewExtraOffsetFn>(0x007329f0u)(bytes + 0x17ac),
            0x0);
        float off;
        __builtin_memcpy(&off, &offBits, sizeof off);
        unsigned char* extraTire = nullptr;
        if (!(off == 0.0f)) {
            extraTire = static_cast<unsigned char*>(
                ::nfs::render::FrameArena::AllocateMatrices(2));
        }
        frame.tireLight = static_cast<unsigned char*>(
            ::nfs::render::FrameArena::AllocateBytes(0x4c0));
        if (tires != nullptr && frame.tireLight != nullptr) {
            frame.visible[0] = At<unsigned char>(bytes, 0x1658);
            frame.visible[1] = At<unsigned char>(bytes, 0x1678);
            frame.visible[2] = At<unsigned char>(bytes, 0x1698);
            frame.visible[3] = At<unsigned char>(bytes, 0x16b8);
            int tireStep = At<int>(frame.ride, 0x28);
            if (frame.tireLod <= tireStep) {
                tireStep = frame.tireLod;
            }
            void** const front =
                reinterpret_cast<void**>(bytes + 0x10ac + tireStep * 4);
            void** rear = reinterpret_cast<void**>(bytes + 0x10c0 + tireStep * 4);
            void* const rim = At<void*>(bytes, 0xe4);
            if (front != nullptr && rim != nullptr) {
                reinterpret_cast<::nfs::render::SceneModel*>(reinterpret_cast<void*>(
                        reinterpret_cast<unsigned>(*front) & ~3u))->ReplaceLightMaterial(0x22719fa9u, rim);
                reinterpret_cast<::nfs::render::SceneModel*>(reinterpret_cast<void*>(
                        reinterpret_cast<unsigned>(*front) & ~3u))->ReplaceLightMaterial(0xfd102a92u, rim);
                reinterpret_cast<::nfs::render::SceneModel*>(reinterpret_cast<void*>(
                        reinterpret_cast<unsigned>(*front) & ~3u))->ReplaceLightMaterial(0x12049251u, rim);
            }
            // 0x0074F40B: the rear test repeats the front model's rims.
            if (rear != nullptr && rim != nullptr) {
                reinterpret_cast<::nfs::render::SceneModel*>(reinterpret_cast<void*>(
                        reinterpret_cast<unsigned>(*front) & ~3u))->ReplaceLightMaterial(0x22719fa9u, rim);
                reinterpret_cast<::nfs::render::SceneModel*>(reinterpret_cast<void*>(
                        reinterpret_cast<unsigned>(*front) & ~3u))->ReplaceLightMaterial(0xfd102a92u, rim);
                reinterpret_cast<::nfs::render::SceneModel*>(reinterpret_cast<void*>(
                        reinterpret_cast<unsigned>(*front) & ~3u))->ReplaceLightMaterial(0x12049251u, rim);
            }
            unsigned flip = NFS_AT(bss_009B3600);
            unsigned mirror = 0;
            if (record_.signedLayout != 0) {
                flip = NFS_AT(bss_009B0BF0);
                mirror = 0x40000;
            }
            alignas(16) unsigned char wobble[64];
            if (At<unsigned char>(bytes, 0x17cc) != 0 ||
                At<unsigned char>(bytes, 0x17cd) != 0 ||
                At<unsigned char>(bytes, 0x17ce) != 0 ||
                At<unsigned char>(bytes, 0x17cf) != 0) {
                ::nfs::CodeAt<ViewIdentityFn>(0x004450c0u)(wobble);
                ::nfs::CodeAt<ViewRotateFn>(0x006bdbb0u)(
                    wobble, wobble, 0x4fa);
            }

            // 0x0074F4D3..0x0074F665: front left.
            if (frame.visible[0] != 0) {
                const unsigned char* const tireSet = static_cast<unsigned char*>(frame.incoming.tireMatrices);
                const void* start = tireSet;
                if (static_cast<unsigned short>(frame.frontTilt) != 0) {
                    start = TiltWheelFrame(frame.turned, tireSet, frame.frontTilt);
                }
                ::nfs::world::eMulMatrix(
                    frame.chain, frame.pivot, reinterpret_cast<const void*>(flip));
                if (At<unsigned char>(bytes, 0x17cc) != 0) {
                    ::nfs::world::eMulMatrix(
                        frame.chain, frame.chain, wobble);
                }
                ::nfs::world::eMulMatrix(
                    frame.chain, frame.chain, start);
                ::nfs::world::eMulMatrix(
                    frame.chain, frame.chain, frame.axle);
                ::nfs::world::eMulMatrix(
                    tires, frame.chain, frame.biasedWorld);
                frame.view = frame.incoming.view; // 74F60B, before Clone.
                selectedView = true;
                ::nfs::render::LightContext::Clone(
                    *reinterpret_cast<::nfs::render::LightContext*>(frame.tireLight), tires,
                    reinterpret_cast<const void*>(NFS_AT(bss_00987FC0)),
                    reinterpret_cast<const float*>(frame.cameraEye),
                    *reinterpret_cast<::nfs::render::LightContext*>(frame.baseLight));
                ::nfs::car::CarModelRenderer::RenderPart(
                    frame.view, front, tires, frame.tireLight,
                    frame.bodyFlags | mirror | frame.tireEnvironment | frame.incoming.extraFlags);
            } else {
                frame.view = frame.incoming.view; // 74F667.
                selectedView = true;
            }

            // 0x0074F66A..0x0074F807: front right.
            if (frame.visible[1] != 0) {
                const unsigned char* const tireSet = static_cast<unsigned char*>(frame.incoming.tireMatrices);
                const void* start = tireSet + 0x40;
                if (static_cast<unsigned short>(frame.frontTilt) != 0) {
                    start = TiltWheelFrame(frame.turned, tireSet + 0x40, -frame.frontTilt);
                }
                if (At<unsigned char>(bytes, 0x17cd) != 0) {
                    ::nfs::world::eMulMatrix(
                        frame.chain, frame.pivot + 0x40, wobble);
                } else {
                    ::nfs::math::CopyMatrixInto(
                        frame.chain, frame.pivot + 0x40);
                }
                ::nfs::world::eMulMatrix(
                    frame.chain, frame.chain, start);
                ::nfs::world::eMulMatrix(
                    frame.chain, frame.chain, frame.axle + 0x40);
                ::nfs::world::eMulMatrix(
                    tires + 0x40, frame.chain, frame.biasedWorld);
                ::nfs::render::LightContext::Clone(
                    *reinterpret_cast<::nfs::render::LightContext*>(frame.tireLight + 0x130), tires + 0x40,
                    reinterpret_cast<const void*>(NFS_AT(bss_00987FC0)),
                    reinterpret_cast<const float*>(frame.cameraEye),
                    *reinterpret_cast<::nfs::render::LightContext*>(frame.baseLight));
                ::nfs::car::CarModelRenderer::RenderPart(
                    frame.view, front, tires + 0x40, frame.tireLight + 0x130,
                    frame.bodyFlags | frame.tireEnvironment | frame.incoming.extraFlags);
            }

            // 0x0074F80C..0x0074FA49: rear right, maybe one LOD lower, and
            // the extra rear tire beside it.
            if (frame.visible[2] != 0) {
                const unsigned char* const tireSet = static_cast<unsigned char*>(frame.incoming.tireMatrices);
                const void* start = tireSet + 0x80;
                if (static_cast<unsigned short>(frame.rearTilt) != 0) {
                    start = TiltWheelFrame(frame.turned, tireSet + 0x80, -frame.rearTilt);
                }
                if (At<unsigned char>(bytes, 0x17ce) != 0) {
                    ::nfs::world::eMulMatrix(
                        frame.chain, frame.pivot + 0x80, wobble);
                } else {
                    ::nfs::math::CopyMatrixInto(
                        frame.chain, frame.pivot + 0x80);
                }
                ::nfs::world::eMulMatrix(
                    frame.chain, frame.chain, start);
                ::nfs::world::eMulMatrix(
                    frame.chain, frame.chain, frame.axle + 0x80);
                ::nfs::world::eMulMatrix(
                    tires + 0x80, frame.chain, frame.biasedWorld);
                ::nfs::render::LightContext::Clone(
                    *reinterpret_cast<::nfs::render::LightContext*>(frame.tireLight + 0x260), tires + 0x80,
                    reinterpret_cast<const void*>(NFS_AT(bss_00987FC0)),
                    reinterpret_cast<const float*>(frame.cameraEye),
                    *reinterpret_cast<::nfs::render::LightContext*>(frame.baseLight));
                if (frame.inFrontEnd == 0 && Global<void*>(::nfs::sim::CinematicDirectorAddress()) == nullptr &&
                    tireStep == record_.firstModelColumn &&
                    ::nfs::Named<::nfs::car::DotTransformed_738440Fn>(&::nfs::car::DotTransformed_738440)(
                        tires + 0x80, frame.view) < NFS_OBJ(bss_009B0994, .field_00) &&
                    record_.firstModelColumn + 1 <= record_.lastModelColumn) {
                    void** const lower = reinterpret_cast<void**>(
                        bytes + 0x10c4 + record_.firstModelColumn * 4);
                    if (lower != nullptr) {
                        rear = lower;
                    }
                }
                const unsigned flags = frame.bodyFlags | frame.tireEnvironment | frame.incoming.extraFlags;
                ::nfs::car::CarModelRenderer::RenderPart(
                    frame.view, rear, tires + 0x80, frame.tireLight + 0x260,
                    flags);
                if (extraTire != nullptr) {
                    Store<float>(frame.chain, 0x30, Load<float>(frame.chain, 0x30) + off);
                    ::nfs::world::eMulMatrix(
                        extraTire, frame.chain, frame.biasedWorld);
                    ::nfs::car::CarModelRenderer::RenderPart(
                        frame.view, rear, extraTire, frame.tireLight + 0x260,
                        flags);
                }
            }
            rear = reinterpret_cast<void**>(bytes + 0x10c0 + tireStep * 4);

            // 0x0074FA5D..0x0074FCA2: rear left.
            if (frame.visible[3] != 0) {
                const unsigned char* const tireSet = static_cast<unsigned char*>(frame.incoming.tireMatrices);
                const void* start = tireSet + 0xc0;
                if (static_cast<unsigned short>(frame.rearTilt) != 0) {
                    start = TiltWheelFrame(frame.turned, tireSet + 0xc0, frame.rearTilt);
                }
                ::nfs::world::eMulMatrix(
                    frame.chain, frame.pivot + 0xc0, reinterpret_cast<const void*>(flip));
                if (At<unsigned char>(bytes, 0x17cf) != 0) {
                    ::nfs::world::eMulMatrix(
                        frame.chain, frame.chain, wobble);
                }
                ::nfs::world::eMulMatrix(
                    frame.chain, frame.chain, start);
                ::nfs::world::eMulMatrix(
                    frame.chain, frame.chain, frame.axle + 0xc0);
                ::nfs::world::eMulMatrix(
                    tires + 0xc0, frame.chain, frame.biasedWorld);
                ::nfs::render::LightContext::Clone(
                    *reinterpret_cast<::nfs::render::LightContext*>(frame.tireLight + 0x390), tires + 0xc0,
                    reinterpret_cast<const void*>(NFS_AT(bss_00987FC0)),
                    reinterpret_cast<const float*>(frame.cameraEye),
                    *reinterpret_cast<::nfs::render::LightContext*>(frame.baseLight));
                if (frame.inFrontEnd == 0 && Global<void*>(::nfs::sim::CinematicDirectorAddress()) == nullptr &&
                    tireStep == record_.firstModelColumn &&
                    ::nfs::Named<::nfs::car::DotTransformed_738440Fn>(&::nfs::car::DotTransformed_738440)(
                        tires + 0xc0, frame.view) < NFS_OBJ(bss_009B0994, .field_00) &&
                    record_.firstModelColumn + 1 <= record_.lastModelColumn) {
                    void** const lower = reinterpret_cast<void**>(
                        bytes + 0x10c4 + record_.firstModelColumn * 4);
                    if (lower != nullptr) {
                        rear = lower;
                    }
                }
                const unsigned flags = frame.bodyFlags | mirror | frame.tireEnvironment | frame.incoming.extraFlags;
                ::nfs::car::CarModelRenderer::RenderPart(
                    frame.view, rear, tires + 0xc0, frame.tireLight + 0x390, flags);
                if (extraTire != nullptr) {
                    Store<float>(frame.chain, 0x30, Load<float>(frame.chain, 0x30) + off);
                    ::nfs::world::eMulMatrix(
                        extraTire + 0x40, frame.chain, frame.biasedWorld);
                    ::nfs::car::CarModelRenderer::RenderPart(
                        frame.view, rear, extraTire + 0x40, frame.tireLight + 0x390,
                        flags);
                }
            }
        }
    }

    if (!selectedView) frame.view = frame.incoming.view; // 74FCA9.
}

void CarViewRenderer::SubmitBrakes(CarViewFrame& frame) {
    auto* const bytes = reinterpret_cast<unsigned char*>(&record_);
    // 0x0074FCAC..0x0074FDDD: brakes, their models and caliper paint.
    if (frame.bodyLod > At<int>(record_.ride, 0x2c)) {
        return;
    }
    if ((At<unsigned>(bytes, 0xd64 + record_.firstModelColumn * 4) & ~3u) == 0) {
        return;
    }
    const int brakeRearRight = At<unsigned char>(bytes, 0x1718);
    const int brakeFrontRight = At<unsigned char>(bytes, 0x16f8);
    const int brakeFrontLeft = At<unsigned char>(bytes, 0x16d8);
    const int brakeRearLeft = At<unsigned char>(bytes, 0x1738);
    if ((brakeRearLeft | brakeRearRight | brakeFrontRight | brakeFrontLeft) ==
        0) {
        return;
    }
    unsigned char* const brakes = static_cast<unsigned char*>(
        ::nfs::render::FrameArena::AllocateMatrices(4));
    unsigned char* const brakeLight = static_cast<unsigned char*>(
        ::nfs::render::FrameArena::AllocateBytes(0x4c0));
    if (brakes == nullptr || brakeLight == nullptr) {
        return;
    }
    void* const caliper = At<void*>(bytes, 0xe8);
    void* frontBrake = nullptr;
    if ((At<unsigned>(bytes, 0xd64 + frame.bodyLod * 4) & ~3u) != 0) {
        frontBrake = reinterpret_cast<void*>(
            At<unsigned>(bytes, 0xd64 + frame.bodyLod * 4) & ~3u);
        if (caliper != nullptr) {
            reinterpret_cast<::nfs::render::SceneModel*>(frontBrake)->ReplaceLightMaterial(0xd6640dffu, caliper);
            reinterpret_cast<::nfs::render::SceneModel*>(frontBrake)->ReplaceLightMaterial(0xa3186e2bu, caliper);
        }
    }
    void* rearBrake = nullptr;
    if ((At<unsigned>(bytes, 0xe2c + frame.bodyLod * 4) & ~3u) != 0) {
        rearBrake = reinterpret_cast<void*>(
            At<unsigned>(bytes, 0xe2c + frame.bodyLod * 4) & ~3u);
        if (caliper != nullptr) {
            reinterpret_cast<::nfs::render::SceneModel*>(rearBrake)->ReplaceLightMaterial(0xd6640dffu, caliper);
            reinterpret_cast<::nfs::render::SceneModel*>(rearBrake)->ReplaceLightMaterial(0xa3186e2bu, caliper);
        }
    }
    alignas(16) unsigned char flipY[64];
    ::nfs::CodeAt<ViewIdentityFn>(0x00466f20u)(flipY);
    Store<unsigned>(flipY, 0x0, 0x3f800000u);
    Store<unsigned>(flipY, 0x14, 0xbf800000u);
    Store<unsigned>(flipY, 0x28, 0x3f800000u);

    // 0x0074FE1A..0x0074FFD1: front left brake, mirrored.
    if (brakeFrontLeft != 0) {
        const unsigned char* const brakeSet = static_cast<unsigned char*>(frame.incoming.brakeMatrices);
        const void* start = brakeSet;
        if (static_cast<unsigned short>(frame.frontTilt) != 0) {
            start = TiltWheelFrame(frame.turned, brakeSet, frame.frontTilt);
        }
        ::nfs::world::eMulMatrix(
            frame.scratchMatrix, frame.brakePivot, flipY);
        ::nfs::world::eMulMatrix(frame.scratchMatrix, frame.scratchMatrix, start);
        ::nfs::world::eMulMatrix(frame.scratchMatrix, frame.scratchMatrix, frame.axle);
        ::nfs::world::eMulMatrix(brakes, frame.scratchMatrix,
                                                            frame.biasedWorld);
        if (frame.visible[0] != 0 && Global<int>(NFS_AT(publishedGameFlow, __builtin_offsetof(::nfs::game::GameFlowManager, state))) == 6) {
            if (frontBrake != nullptr) {
                reinterpret_cast<::nfs::render::SceneModel*>(frontBrake)->AttachReplacementTextureTable(bytes + 0xb54, 2);
                ::nfs::render::ModelRenderer::PrepareVisibleElements(
                    frame.view,
                    reinterpret_cast<::nfs::render::SceneModel*>(frontBrake),
                    brakes,
                    frame.tireLight,
                    frame.bodyFlags | frame.incoming.extraFlags | 0x40000,
                    nullptr);
            }
        } else if (frontBrake != nullptr) {
            reinterpret_cast<::nfs::render::SceneModel*>(frontBrake)->AttachReplacementTextureTable(bytes + 0xb54, 2);
            ::nfs::render::LightContext::Clone(
                    *reinterpret_cast<::nfs::render::LightContext*>(brakeLight), brakes,
                    reinterpret_cast<const void*>(NFS_AT(bss_00987FC0)),
                    reinterpret_cast<const float*>(frame.cameraEye),
                    *reinterpret_cast<::nfs::render::LightContext*>(frame.baseLight));
            ::nfs::render::ModelRenderer::PrepareVisibleElements(
                frame.view,
                reinterpret_cast<::nfs::render::SceneModel*>(frontBrake),
                brakes,
                brakeLight,
                frame.bodyFlags | frame.incoming.extraFlags | 0x40000,
                nullptr);
        }
    }

    // 0x0074FFD6..0x00750181: front right brake.
    if (brakeFrontRight != 0) {
        const unsigned char* const brakeSet = static_cast<unsigned char*>(frame.incoming.brakeMatrices);
        const void* start = brakeSet + 0x40;
        if (static_cast<unsigned short>(frame.frontTilt) != 0) {
            start = TiltWheelFrame(frame.turned, brakeSet + 0x40, -frame.frontTilt);
        }
        ::nfs::world::eMulMatrix(
            frame.scratchMatrix, frame.brakePivot + 0x40, start);
        ::nfs::world::eMulMatrix(frame.scratchMatrix, frame.scratchMatrix,
                                                            frame.axle + 0x40);
        ::nfs::world::eMulMatrix(brakes + 0x40,
                                                            frame.scratchMatrix, frame.biasedWorld);
        if (frame.visible[1] != 0 && Global<int>(NFS_AT(publishedGameFlow, __builtin_offsetof(::nfs::game::GameFlowManager, state))) == 6) {
            if (frontBrake != nullptr) {
                reinterpret_cast<::nfs::render::SceneModel*>(frontBrake)->AttachReplacementTextureTable(bytes + 0xb6c, 2);
                ::nfs::render::ModelRenderer::PrepareVisibleElements(
                    frame.view,
                    reinterpret_cast<::nfs::render::SceneModel*>(frontBrake),
                    brakes + 0x40,
                    frame.tireLight + 0x130,
                    frame.bodyFlags | frame.incoming.extraFlags,
                    nullptr);
            }
        } else if (frontBrake != nullptr) {
            reinterpret_cast<::nfs::render::SceneModel*>(frontBrake)->AttachReplacementTextureTable(bytes + 0xb6c, 2);
            ::nfs::render::LightContext::Clone(
                    *reinterpret_cast<::nfs::render::LightContext*>(brakeLight + 0x130), brakes + 0x40,
                    reinterpret_cast<const void*>(NFS_AT(bss_00987FC0)),
                    reinterpret_cast<const float*>(frame.cameraEye),
                    *reinterpret_cast<::nfs::render::LightContext*>(frame.baseLight));
            ::nfs::render::ModelRenderer::PrepareVisibleElements(
                frame.view,
                reinterpret_cast<::nfs::render::SceneModel*>(frontBrake),
                brakes + 0x40,
                brakeLight + 0x130,
                frame.bodyFlags | frame.incoming.extraFlags,
                nullptr);
        }
    }

    // 0x00750186..0x0075033B: rear right brake.
    if (brakeRearRight != 0) {
        const unsigned char* const brakeSet = static_cast<unsigned char*>(frame.incoming.brakeMatrices);
        const void* start = brakeSet + 0x80;
        if (static_cast<unsigned short>(frame.rearTilt) != 0) {
            start = TiltWheelFrame(frame.turned, brakeSet + 0x80, -frame.rearTilt);
        }
        ::nfs::world::eMulMatrix(
            frame.scratchMatrix, frame.brakePivot + 0x80, start);
        ::nfs::world::eMulMatrix(frame.scratchMatrix, frame.scratchMatrix,
                                                            frame.axle + 0x80);
        ::nfs::world::eMulMatrix(brakes + 0x80,
                                                            frame.scratchMatrix, frame.biasedWorld);
        if (frame.visible[2] != 0 && Global<int>(NFS_AT(publishedGameFlow, __builtin_offsetof(::nfs::game::GameFlowManager, state))) == 6) {
            if (rearBrake != nullptr) {
                reinterpret_cast<::nfs::render::SceneModel*>(rearBrake)->AttachReplacementTextureTable(bytes + 0xb6c, 2);
                ::nfs::render::ModelRenderer::PrepareVisibleElements(
                    frame.view,
                    reinterpret_cast<::nfs::render::SceneModel*>(rearBrake),
                    brakes + 0x80,
                    frame.tireLight + 0x260,
                    frame.bodyFlags | frame.incoming.extraFlags,
                    nullptr);
            }
        } else if (rearBrake != nullptr) {
            reinterpret_cast<::nfs::render::SceneModel*>(rearBrake)->AttachReplacementTextureTable(bytes + 0xb6c, 2);
            ::nfs::render::LightContext::Clone(
                    *reinterpret_cast<::nfs::render::LightContext*>(brakeLight + 0x260), brakes + 0x80,
                    reinterpret_cast<const void*>(NFS_AT(bss_00987FC0)),
                    reinterpret_cast<const float*>(frame.cameraEye),
                    *reinterpret_cast<::nfs::render::LightContext*>(frame.baseLight));
            ::nfs::render::ModelRenderer::PrepareVisibleElements(
                frame.view,
                reinterpret_cast<::nfs::render::SceneModel*>(rearBrake),
                brakes + 0x80,
                brakeLight + 0x260,
                frame.bodyFlags | frame.incoming.extraFlags,
                nullptr);
        }
    }

    // 0x00750340..0x0075051A: rear left brake, mirrored.
    if (brakeRearLeft == 0) {
        return;
    }
    {
        const unsigned char* const brakeSet = static_cast<unsigned char*>(frame.incoming.brakeMatrices);
        const void* start = brakeSet + 0xc0;
        if (static_cast<unsigned short>(frame.rearTilt) != 0) {
            start = TiltWheelFrame(frame.turned, brakeSet + 0xc0, frame.rearTilt);
        }
        ::nfs::world::eMulMatrix(
            frame.scratchMatrix, frame.brakePivot + 0xc0, flipY);
        ::nfs::world::eMulMatrix(frame.scratchMatrix, frame.scratchMatrix, start);
        ::nfs::world::eMulMatrix(frame.scratchMatrix, frame.scratchMatrix,
                                                            frame.axle + 0xc0);
        ::nfs::world::eMulMatrix(brakes + 0xc0,
                                                            frame.scratchMatrix, frame.biasedWorld);
        if (frame.visible[3] != 0 && Global<int>(NFS_AT(publishedGameFlow, __builtin_offsetof(::nfs::game::GameFlowManager, state))) == 6) {
            if (rearBrake == nullptr) {
                return;
            }
            reinterpret_cast<::nfs::render::SceneModel*>(rearBrake)->AttachReplacementTextureTable(bytes + 0xb54, 2);
            ::nfs::render::ModelRenderer::PrepareVisibleElements(
                frame.view,
                reinterpret_cast<::nfs::render::SceneModel*>(rearBrake),
                brakes + 0xc0,
                frame.tireLight + 0x390,
                frame.bodyFlags | frame.incoming.extraFlags | 0x40000,
                nullptr);
            return;
        }
        if (rearBrake == nullptr) {
            return;
        }
        reinterpret_cast<::nfs::render::SceneModel*>(rearBrake)->AttachReplacementTextureTable(bytes + 0xb54, 2);
        ::nfs::render::LightContext::Clone(
                    *reinterpret_cast<::nfs::render::LightContext*>(brakeLight + 0x390), brakes + 0xc0,
                    reinterpret_cast<const void*>(NFS_AT(bss_00987FC0)),
                    reinterpret_cast<const float*>(frame.cameraEye),
                    *reinterpret_cast<::nfs::render::LightContext*>(frame.baseLight));
        ::nfs::render::ModelRenderer::PrepareVisibleElements(
            frame.view,
            reinterpret_cast<::nfs::render::SceneModel*>(rearBrake),
            brakes + 0xc0,
            brakeLight + 0x390,
            frame.bodyFlags | frame.incoming.extraFlags | 0x40000,
            nullptr);
    }
}

bool CarViewRenderer::Render(volatile CarViewArguments& incoming) {
    CarViewFrame frame(incoming);
    switch (PrepareView(frame)) {
    case Preparation::Culled: return false;
    case Preparation::Suppressed: return true;
    case Preparation::Ready: break;
    }
    SubmitBodyModels(frame);
    SubmitAccessories(frame);
    PrepareWheelFrames(frame);
    SubmitTires(frame);
    SubmitBrakes(frame);
    return true;
}

namespace {
__attribute__((noipa)) bool RenderIncoming(CarRenderInfoConstruction* owner,
                                         volatile CarViewArguments* incoming) {
    // The native ESI owner is held; it is never an alias of an argument cell.
    asm volatile("" : "+r"(owner) : : "memory");
    CarViewRenderer renderer(*owner);
    return renderer.Render(*incoming);
}
}

// Keep the real twelve-word packet: flags are published back into it and
// selected view/matrix words are read again after the corresponding callbacks.
__attribute__((naked, noipa)) bool NFS_THISCALL RenderCarView(
    CarRenderInfoConstruction*, render::SceneView*, const void*, const void*,
    void*, void*, unsigned, unsigned, unsigned, int, unsigned, unsigned, unsigned) {
    asm volatile(
        "pushl %%ebp; .cfi_def_cfa_offset 8; .cfi_offset %%ebp,-8;"
        "movl %%esp,%%ebp; .cfi_def_cfa_register %%ebp;"
        "leal 8(%%ebp),%%eax; pushl %%eax; pushl %%ecx;"
        "call %P[render]; addl $8,%%esp; leave;"
        ".cfi_restore %%ebp; .cfi_def_cfa %%esp,4; ret $48"
        : : [render] "i"(&RenderIncoming) : "memory");
}
int CarViewRenderer::SetDriverModelMask(int mask) {
    using MaskWord = int __attribute__((may_alias));
    *reinterpret_cast<volatile MaskWord*>(NFS_AT(data_0090330C)) = mask;
    return mask;
}

} // namespace nfs::car
NFS_BIND_CODE(0x0074e160, nfs::car::RenderCarView);
NFS_DIAGNOSTIC_CODE(0x0074e160, nfs::car::RenderCarView);

NFS_BIND_CODE(0x00737490, nfs::car::CarViewRenderer::SetDriverModelMask);
NFS_DIAGNOSTIC_CODE(0x00737490, nfs::car::CarViewRenderer::SetDriverModelMask);
