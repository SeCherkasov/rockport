#include "game/math/matrices/matrix.h"
#include "game/render/scene/frame_matrices.h"
#include "game/render/scene/scene_view.h"
#include "game/render/lighting/light_context.h"
#include "game/render/lighting/sun_resources.h"
#include "game/render/geometry/frame_arena.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math { void CopyMatrix4x4_444fe0(void*, const void*); }
namespace nfs::world { void* eMulMatrix(void*, const void*, const void*); }
namespace nfs::render {
namespace {
template<class T> volatile const T& At(const void* base, unsigned offset) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<const volatile Aliased*>(
        static_cast<const unsigned char*>(base) + offset);
}
template<class T> volatile const T& Global(unsigned address) {
    return At<T>(reinterpret_cast<const void*>(address), 0);
}
long double Wide(float value) { return value; }
}

void SceneView::PrepareLighting() {
    // Capture the camera before clearing the previous frame's borrowed context.
    const void* const source = camera;
    lighting = nullptr;
    if (source == nullptr) return;
    LightContext* const block = FrameArena::AllocateViewContext();
    lighting = block;
    if (block == nullptr) return;

    // ds:0x00899C88 is 10.0f, ds:0x00899C8C is 4.0f.
    const long double back = Wide(NFS_OBJ(rdata_00899C88));
    volatile float placedStorage[4];
    float* const placed = const_cast<float*>(placedStorage);
    placedStorage[3] = 1.0f;
    placedStorage[0] = static_cast<float>(Wide(At<float>(source, 0x40)) -
                                   Wide(At<float>(source, 0x08)) * back);
    placedStorage[1] = static_cast<float>(Wide(At<float>(source, 0x44)) -
                                   Wide(At<float>(source, 0x18)) * back);
    placedStorage[2] = static_cast<float>((Wide(At<float>(source, 0x48)) -
                                    Wide(At<float>(source, 0x28)) * back) +
                                   Wide(NFS_OBJ(rdata_00899C8C)));

    LightContext::Initialize(block,
        &GetLightRigPreset(LightRigPresetId::Default).rig,
        DefaultWorldTransform(),
        reinterpret_cast<const void*>(NFS_AT(bss_00987FC0)), placed, this);

    float toward[3];
    toward[0] = 0.0f;
    toward[1] = 0.0f;
    toward[2] = 0.0f;
    float up[3];
    up[0] = 0.0f;
    up[1] = 0.0f;
    up[2] = 1.0f;

    float view[16];
    ::nfs::math::BuildLookAtMatrix(
        view, SunResources::Position(), toward, up);

    // Written out one store at a time on purpose: a loop or an aggregate
    // initialiser turns into memset at -O3, and the original makes
    // no call there.
    float identity[16];
    identity[0] = 1.0f;
    identity[1] = 0.0f;
    identity[2] = 0.0f;
    identity[3] = 0.0f;
    identity[4] = 0.0f;
    identity[5] = 1.0f;
    identity[6] = 0.0f;
    identity[7] = 0.0f;
    identity[8] = 0.0f;
    identity[9] = 0.0f;
    identity[10] = 1.0f;
    identity[11] = 0.0f;
    identity[12] = 0.0f;
    identity[13] = 0.0f;
    identity[14] = 0.0f;
    identity[15] = 1.0f;

    world::eMulMatrix(view, identity, view);

    math::CopyMatrix4x4_444fe0(
        const_cast<unsigned*>(lighting->viewWords), view);
}

void NFS_THISCALL AllocateViewNode_5029f0(void* self) {
    static_cast<SceneView*>(self)->PrepareLighting();
}
}  // namespace nfs::render
NFS_BIND_CODE(0x005029f0, nfs::render::AllocateViewNode_5029f0);
NFS_DIAGNOSTIC_CODE(0x005029f0, nfs::render::AllocateViewNode_5029f0);
