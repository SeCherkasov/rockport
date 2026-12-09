#if defined(__i386__)
#include "game/runtime/flow/manager.h"
#include "game/world/scenery/visible_section_directory.h"
#include "game/world/legacy/visiblesectionmanager.h"
#include "game/render/scene/frame_matrices.h"
#include "game/render/lighting/light_flare_renderer.h"
#include "game/render/lighting/world_flare_renderer.h"
#include "game/render/scene/scene_view.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::render {


// The compatibility entry borrows these two caller cells. FindTable may run
// before kind is first read; the view pointer has already been captured then.
struct __attribute__((may_alias)) WorldFlareRenderer::RendererArgs {
    SceneView* volatile view;
    int volatile kind;
};

namespace {

template <class T>
volatile T& Field(void* base, unsigned offset) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(
        static_cast<unsigned char*>(base) + offset);
}

template <class T>
volatile T& Global(unsigned address) {
    return Field<T>(reinterpret_cast<void*>(address), 0);
}


}  // namespace

void WorldFlareRenderer::Render(SceneView& view, int kind) {
    RendererArgs arguments{&view, kind};
    RenderArguments(arguments);
}

void WorldFlareRenderer::RenderArguments(RendererArgs& arguments) {
    static_assert(sizeof(RendererArgs) == 8);
    static_assert(sizeof(short) == 2);
    if (Global<unsigned>(NFS_AT(data_008F2918)) == 0) return;
    if (Global<int>(NFS_AT(publishedGameFlow,
            __builtin_offsetof(::nfs::game::GameFlowManager, state))) != 6) return;

    SceneView* const view = arguments.view;
    void* const camera = view->camera;
    void* const position = reinterpret_cast<void*>(
        reinterpret_cast<unsigned>(camera) + 0x40u);
    void* const table = ::nfs::world::FindVisibleSectionRegion(
        &::nfs::world::VisibleSectionManager::Shared(), static_cast<const float*>(position));
    if (table == nullptr || Field<short>(table, 0x10) <= 0) return;

    // Native 0x505ED6 captures the second physical cell only on this path.
    const int kind = arguments.kind;
    RenderVisibleGroups(*view, table, kind);
}

void WorldFlareRenderer::RenderVisibleGroups(SceneView& view, void* table, int kind) {
    unsigned identifierOffset = 0x12;
    int index = 0;
    for (;;) {
        const int identifier = Field<short>(table, identifierOffset);
        const unsigned holderAddress = world::VisibleSectionManager::Shared().SectionSlotAddress(
            static_cast<unsigned>(identifier));
        void* const holder = Global<void*>(holderAddress);
        if (holder != nullptr) {
            void* const group = Field<void*>(holder, 8);
            if (group != nullptr && static_cast<::nfs::render::SceneView*>(&view)->ClassifyBounds(static_cast<unsigned char*>(group) + 0x30, static_cast<unsigned char*>(group) + 0x40, nullptr) != 0) {
                DrawGroup(view, group, kind);
            }
        }
        identifierOffset += 2;
        // Classification and drawing callbacks may change the signed count.
        const int count = Field<short>(table, 0x10);
        ++index;
        if (index >= count) return;
    }
}

void WorldFlareRenderer::DrawGroup(SceneView& view, void* group, int kind) {
    void* const head = static_cast<unsigned char*>(group) + 0x58;
    void* link = Field<void*>(head, 0);
    while (link != head) {
        LightFlareRenderer::Render(view, link,
            DefaultWorldTransform(),
            1.0f, 0, kind, 0.0f, 0, 1.0f);
        link = Field<void*>(link, 0);
    }
}

struct WorldFlareRendererEntries {
    __attribute__((used, noinline)) static void Render(void* arguments) {
        WorldFlareRenderer::RenderArguments(
            *static_cast<WorldFlareRenderer::RendererArgs*>(arguments));
    }
};

// Native 0x505E80: cdecl with two caller cells and a bare return.
__attribute__((naked, noinline)) void eRenderWorldLightFlares(
        [[maybe_unused]] void* view, [[maybe_unused]] int kind) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tcall %P0\n\t"
                 "lea 4(%%esp),%%esp\n\tret"
                 :: "i"(&WorldFlareRendererEntries::Render));
}

}  // namespace nfs::render

NFS_BIND_CODE(0x00505e80, nfs::render::eRenderWorldLightFlares);
NFS_DIAGNOSTIC_CODE(0x00505e80, nfs::render::eRenderWorldLightFlares);

#endif
