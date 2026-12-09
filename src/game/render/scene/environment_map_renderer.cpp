#if defined(__x86_64__)
#include "game/render/scene/environment_map_context.h"
#include "game/render/scene/environment_map_camera.h"
#include "game/render/scene/scene_view.h"
#include "game/math/precision_arithmetic.h"
namespace nfs::render {
void PlaceEnvironmentMapCameras(const float* focus, const float* eyeOffset, EnvironmentMapContext& context) {
    if (focus == nullptr)
        return;
    const float* camera = static_cast<const float*>(context.primary.camera);
    const float y = camera[17], z = camera[18], x = camera[16];
    float target[3], eye[3];
    static constinit float focusOffset[3]{0.0f, 0.0f, 0.95f};
    math::WithPrecision([&]<class Real>() {
        for (unsigned i = 0; i < 3; ++i)
            target[i] = math::StoreCalculation32(
                math::RoundCalculation<Real>(math::Calculation(focusOffset[i]) + focus[i]));
        const float position[] = {x, y, z};
        for (unsigned i = 0; i < 3; ++i)
            eye[i] = math::StoreCalculation32(
                math::RoundCalculation<Real>(math::Calculation(position[i]) + eyeOffset[i]));
    });
    EnvironmentMapCamera::Instance().Place(eye, target, context);
}
} // namespace nfs::render
#else
#include "game/world/original_data/world_object_slots.h"
#include "game/sim/interface_index_storage.h"
#include "game/render/scene/environment_map_renderer.h"
#include "game/render/scene/environment_map_camera.h"
#include "game/render/scene/scene_view.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

namespace nfs::math {
float* Subtract3IntoFirst(float* result, const float* left, const float* right);
}

namespace nfs::render {
namespace {

// The original camera-focus displacement is one three-float input vector.
constinit float environmentFocusOffset[3]{0.0f, 0.0f, 0.95f};

const float* FocusOffset() {
    // Keep these as memory operands, including the two zero components.
    return ::nfs::Opaque(static_cast<const float*>(environmentFocusOffset));
}

template <class T>
volatile T& At(void* base, unsigned offset) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(
        static_cast<unsigned char*>(base) + offset);
}

template <class T>
volatile T& Global(unsigned address) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(address);
}

using QueryObject = void* NFS_THISCALL(void* self);
using FindPlayer = void*(int index);

void* Query(void* object, unsigned slot) {
    void* const table = At<void*>(object, 0);
    return At<QueryObject*>(table, slot)(object);
}

}  // namespace

const float* EnvironmentMapRenderer::PlayerFocus() {
    if ((Global<unsigned char>(NFS_AT(bss_009B37A0)) & 1) == 0) {
        NFS_OBJ(bss_009B37A0) |= 1;
    }
    if (Global<unsigned>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerCountOffset)) == 0 ||
        *Global<void**>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerWordsOffset)) == nullptr) {
        return nullptr;
    }
    void* const player = ::nfs::CodeAt<FindPlayer>(0x00425200u)(1);
    void* const vehicle = Query(player, 4);
    void* const body = Query(vehicle, 0x54);
    if (body == nullptr) {
        return nullptr;
    }
    const float* const position = static_cast<const float*>(Query(body, 0x20));
    const long double negativeX = -static_cast<long double>(position[0]);
    const float positionY = position[1];
    unsigned positionZ;
    ::nfs::CopyWords(&positionZ, &position[2], 1);
    NFS_OBJ(bss_009B3790, .field_04) = negativeX;
    // The z component is copied as a word, including NaN payloads.
    Global<unsigned>(NFS_AT(bss_009B3790)) = positionZ;
    NFS_OBJ(bss_009B3790, .field_08) = positionY;
    float* const local = reinterpret_cast<float*>(NFS_AT(bss_009B3790));
    ::nfs::math::Subtract3IntoFirst(local, local, FocusOffset());
    return ::nfs::Opaque(local);
}

const float* EnvironmentMapRenderer::CarFocus() {
    const unsigned first = Global<unsigned>(NFS_AT(frontendRenderingCarRing));
    if (first == NFS_AT(frontendRenderingCarRing)) {
        return nullptr;
    }
    // Keep the native wrapping addition before testing for a missing position.
    return reinterpret_cast<const float*>(first + 0x320u);
}

const float* EnvironmentMapRenderer::SelectFocus() {
    auto* const view = ::nfs::OpaqueAt<SceneView>(NFS_AT(bss_00919650));
    const unsigned node = reinterpret_cast<unsigned>(view->firstCameraMover);
    const unsigned head = reinterpret_cast<unsigned>(&view->firstCameraMover);
    const float* focus = nullptr;
    if (node != head && node != 0 && node - 4u != 0) {
        void* const connection = reinterpret_cast<void*>(node - 4u);
        void* const object = Query(connection, 0x10);
        if (object != nullptr) {
            focus = reinterpret_cast<const float*>(
                reinterpret_cast<unsigned>(object) + 0x20u);
        } else {
            focus = PlayerFocus();
        }
    }
    return focus != nullptr ? focus : CarFocus();
}

void EnvironmentMapRenderer::UpdateCameras() {
    const float* const focus = SelectFocus();
    if (focus == nullptr) {
        return;
    }
    auto* const view = ::nfs::OpaqueAt<SceneView>(NFS_AT(bss_00919650));
    void* const camera = view->camera;
    const float cameraY = At<float>(camera, 0x44);
    const float cameraZ = At<float>(camera, 0x48);
    const float cameraX = At<float>(camera, 0x40);
    const float* const offset = FocusOffset();
    float target[3];
    target[0] = static_cast<long double>(offset[0]) + focus[0];
    target[1] = static_cast<long double>(offset[1]) + focus[1];
    target[2] = static_cast<long double>(offset[2]) + focus[2];
    float eye[3];
    eye[0] = static_cast<long double>(cameraX) + NFS_OBJ(bss_009B0AA0);
    eye[1] = static_cast<long double>(cameraY) + NFS_OBJ(bss_009B0AA4);
    eye[2] = static_cast<long double>(cameraZ) + NFS_OBJ(bss_009B0AA8, .field_00);
    EnvironmentMapCamera::Instance().Place(eye, target);
}

}  // namespace nfs::render

namespace nfs::world {
// 0x00756060: cdecl, no arguments, no consumed return value.
void UpdateEnvironmentMapCameras_756060() {
    ::nfs::render::EnvironmentMapRenderer::UpdateCameras();
}
}  // namespace nfs::world

NFS_BIND_CODE(0x00756060, nfs::world::UpdateEnvironmentMapCameras_756060);
NFS_DIAGNOSTIC_CODE(0x00756060, nfs::world::UpdateEnvironmentMapCameras_756060);

#endif
