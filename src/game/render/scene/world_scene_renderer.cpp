#include "game/world/render/world_model_storage.h"
#include "game/world/original_data/world_object_slots.h"
#include "game/render/scene/scene_view_layout.h"
#include "game/render/scene/world_scene_renderer.h"

#include "core/hook.h"
#include "core/original.h"
#include "game/render/scene/scene_view.h"
#include "game/world/render/world_model.h"
#include "core/original_data/shared/objects.h"

namespace nfs::camera {
void* InvertRigidTransform_6bde60(void* result, const void* source);
}
namespace nfs::math {
void* eMulVector3(void* result, const void* matrix, const void* vector);
}
namespace nfs::render {
namespace {

template<class T> volatile T& Field(void* storage, unsigned offset) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(
        static_cast<unsigned char*>(storage) + offset);
}

using ComposeTransform = void(void* matrix, const void* rotation, const void* position);
using PointInsideBounds = int(const void* low, const void* high,
                              const void* point, int extent);
using DrawAnimationEffects = void(void* view, int flags);

bool CameraInsideModel(world::WorldModel& model, SceneView* view) {
    auto* const node = static_cast<unsigned char*>(model.spaceNode);
    const void* const rotation = node != nullptr
        ? node + 0x60 : reinterpret_cast<unsigned char*>(&model) + 0x40;
    const void* const position = node != nullptr
        ? node + 0x90 : reinterpret_cast<unsigned char*>(&model) + 0x70;
    alignas(16) float inverseTransform[16];
    // Vector transformation writes four floats although the bounds are 3D.
    float low[4];
    float high[4];
    float localEye[4];
    ::nfs::CodeAt<ComposeTransform>(0x00466a60u)(inverseTransform, rotation, position);
    camera::InvertRigidTransform_6bde60(inverseTransform, inverseTransform);
    void* const lowBuffer = low;
    void* const highBuffer = high;
    model.GetLocalBoundingBox(lowBuffer, highBuffer);
    math::eMulVector3(localEye, inverseTransform,
        static_cast<unsigned char*>(view->camera) + 0x40);
    return ::nfs::CodeAt<PointInsideBounds>(0x0045fde0u)(low, high, localEye, 0) != 0;
}

struct __attribute__((may_alias)) RenderWorldArguments {
    SceneView* volatile view;
    int volatile flags;
};
static_assert(sizeof(RenderWorldArguments) == 8);
static_assert(offsetof(RenderWorldArguments, flags) == 4);

}  // namespace

void WorldSceneRenderer::RenderArguments(SceneView* const volatile& view,
                                         const volatile int& flags) {
    const unsigned viewMode = ::nfs::render::SceneViewLayout::RequestedCameraMode();
    auto* const ring = &world::WorldModelRing();
    auto* model = static_cast<world::WorldModel*>(
        static_cast<const volatile containers::RingLinks&>(*ring).next);
    // Native captures the view after the view-mode query and first ring read.
    SceneView* const heldView = view;
    const bool mode3 = viewMode == 3;
    for (; model != static_cast<void*>(ring);
         model = static_cast<world::WorldModel*>(model->next)) {
        if (Field<unsigned char>(model, 0x28) == 0) continue;
        if (mode3 && Field<unsigned char>(model, 0x29) == 0) continue;
        if (Field<unsigned char>(model, 0x2a) != 0 &&
            CameraInsideModel(*model, heldView)) continue;
        // Calls can change aliased caller storage: capture the flag per call.
        model->Render(heldView, static_cast<unsigned>(flags));
    }
    ::nfs::CodeAt<DrawAnimationEffects>(0x0044b190u)(heldView, flags);
}

void WorldSceneRenderer::RenderModels(SceneView* view, int flags) {
    RenderArguments(view, flags);
}

struct WorldSceneRendererEntries {
    __attribute__((used, noinline)) static void Render(RenderWorldArguments& arguments) {
        WorldSceneRenderer::RenderArguments(arguments.view, arguments.flags);
    }
};

// Keep the caller's physical flag cell live across every world-model callback.
__attribute__((naked, noinline)) void RenderWorldModels_7538d0(
        [[maybe_unused]] SceneView* view, [[maybe_unused]] int flags) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tcall %P0\n\t"
                 "lea 4(%%esp),%%esp\n\tret"
                 :: "i"(&WorldSceneRendererEntries::Render));
}

}  // namespace nfs::render

NFS_BIND_CODE(0x007538d0, nfs::render::RenderWorldModels_7538d0);
NFS_DIAGNOSTIC_CODE(0x007538d0, nfs::render::RenderWorldModels_7538d0);
