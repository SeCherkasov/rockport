#include "game/render/geometry/frame_arena.h"
#include "game/render/geometry/frame_arena_storage.h"
#include "game/render/lighting/light_context.h"
#include "game/render/scene/model_renderer.h"
#include "game/world/render/world_model_render_arguments.h"
#include "game/render/models/scene_model.h"

#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math {
void CopyMatrix4x4_444fe0(void*, const void*);
void* eMulVector(void*, const void*, const void*);
void NFS_THISCALL AdvanceBothPointsAlongDelta(void*, float);
}
namespace nfs::world {
namespace {
template<class T> T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
}
struct WorldModel::DrawFrame {
    WorldModel* model;
    const DrawArguments* arguments;
    void* attachment;
    void* blend[3];
    unsigned limit;
    volatile int stage = -1;
};
void WorldModel::ReleaseDraw(void* payload) {
    auto& frame = *static_cast<DrawFrame*>(payload);
    if (frame.stage < 0) return;
    frame.stage = -1;
    if (frame.blend[2] != nullptr)
        math::AdvanceBothPointsAlongDelta(frame.blend, -1.0f);
}
void WorldModel::RunDraw(void* payload) {
    auto& frame = *static_cast<DrawFrame*>(payload);
    void* const attachment = frame.arguments->attachment;
    frame.attachment = attachment;
    if (attachment != nullptr) {
        void* const item = frame.arguments->item;
        auto* const base = At<unsigned char*>(item, 0xc);
        frame.blend[0] = base + 0x20;
        frame.blend[1] = base + 0x30;
        frame.blend[2] = static_cast<unsigned char*>(attachment) + 0x70;
        math::AdvanceBothPointsAlongDelta(frame.blend, 1.0f);
    } else {
        frame.blend[0] = nullptr;
        frame.blend[1] = nullptr;
        frame.blend[2] = nullptr;
    }
    frame.limit = Global<unsigned volatile>(::nfs::render::FrameArenaLimitAddress());
    frame.stage = 0;
    EmitDraw(payload);
    // Retain the cleanup credit until the normal undo callback has returned.
    if (frame.blend[2] != nullptr)
        math::AdvanceBothPointsAlongDelta(frame.blend, -1.0f);
    frame.stage = -1;
}
void WorldModel::RenderItemArgument(const DrawArguments& arguments) {
    DrawFrame frame;
    frame.model = this;
    frame.arguments = &arguments;
    platform::RunWithRuntimeCleanup(RunDraw, ReleaseDraw, &frame);
}
void WorldModel::RenderItem(void* item, void* view, unsigned flags,
                            void* attachment, const void* matrix) {
    DrawArguments arguments{item, view, flags, attachment, matrix};
    RenderItemArgument(arguments);
}
void WorldModel::EmitDraw(void* payload) {
    auto& frame = *static_cast<DrawFrame*>(payload);
    auto* const self = frame.model;
    const auto& arguments = *frame.arguments;
    void* const attachment = frame.attachment;
    const unsigned cursor = Global<unsigned volatile>(::nfs::render::FrameArenaCursorAddress());
    const unsigned next = cursor + 0x40u;
    if (next >= frame.limit) {
        const unsigned missed = Global<unsigned>(::nfs::render::FrameArenaOverflowBytesAddress()) + 0x40u;
        Global<unsigned>(::nfs::render::FrameArenaOverflowFlagAddress()) = 1u;
        Global<unsigned>(::nfs::render::FrameArenaOverflowBytesAddress()) = missed;
        return;
    }
    Global<unsigned>(::nfs::render::FrameArenaCursorAddress()) = next;
    if (cursor == 0u) {
        return;
    }

    void* const command = reinterpret_cast<void*>(cursor);
    math::CopyMatrix4x4_444fe0(command, arguments.matrix);
    const unsigned flags = arguments.flags;
    if ((flags & 0x800u) != 0u) {
        At<float>(command, 0x28) = -At<float>(command, 0x28);
    }

    void* record = nullptr;
    if (self->renderLightContext != 0u) {
        record = render::FrameArena::AllocateBytes(0x130u);
        if (record == nullptr) {
            return;
        }

        void* const node = At<void*>(arguments.view, 0x40);
        float pivot[4];
        pivot[0] = At<float>(node, 0x40);
        pivot[1] = At<float>(node, 0x44);
        pivot[2] = At<float>(node, 0x48);
        pivot[3] = 1.0f;

        if (attachment != nullptr) {
            float placed[4];
            placed[0] = At<float>(attachment, 0x70);
            placed[1] = At<float>(attachment, 0x74);
            placed[2] = At<float>(attachment, 0x78);
            placed[3] = At<float>(attachment, 0x7c);
            math::eMulVector(placed, command, placed);

            float moved[16];
            math::CopyMatrix4x4_444fe0(moved, command);
            moved[12] = placed[0];
            moved[13] = placed[1];
            moved[14] = placed[2];
            moved[15] = placed[3];

            // The original 0x502810 light adjustment is a bare RET.
            auto& dynamicLights = render::DynamicLightRigs().scene;
            render::LightContext::Initialize(
                static_cast<render::LightContext*>(record),
                dynamicLights.View(), moved, node,
                pivot, arguments.view);
            dynamicLights.activeSlots = 0u;
        } else {
            render::LightContext::Initialize(
                static_cast<render::LightContext*>(record),
                &render::GetLightRigPreset(render::LightRigPresetId::World).rig, command, node,
                pivot, arguments.view);
        }
    }

    void* const material = reinterpret_cast<void*>(self->unknown80);
    if (material != nullptr) {
        const unsigned key = self->unknown84;
        static_cast<render::SceneModel*>(arguments.item)->ReplaceLightMaterial(key, material);
    }
    // The material callback may have changed either caller cell.
    void* const item = arguments.item;
    void* const view = arguments.view;
    ::nfs::render::ModelRenderer::PrepareVisibleElements(
        view,
        reinterpret_cast<::nfs::render::SceneModel*>(item),
        command,
        record,
        0,
        attachment);
}
}  // namespace nfs::world
