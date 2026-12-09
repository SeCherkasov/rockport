#include "game/render/scene/model_renderer.h"
#include "game/render/scene/model_render_arguments.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::render {
struct ModelRendererEntries {
    __attribute__((used, noinline)) static void Prepare(
            void* view, ModelRenderArguments& arguments) {
        ModelRenderer::PrepareArguments(view, arguments);
    }
};
// Preserve physical argument cells, including the in/out light context.
__attribute__((naked, noinline)) void NFS_THISCALL WalkElements_6da9b0(
        [[maybe_unused]] void* view, [[maybe_unused]] void* model,
        [[maybe_unused]] void* transform, [[maybe_unused]] void* lightContext,
        [[maybe_unused]] unsigned flags, [[maybe_unused]] void* attachment) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t"
                 "call %P0\n\tlea 8(%%esp),%%esp\n\tret $20"
                 :: "i"(&ModelRendererEntries::Prepare));
}
}
NFS_BIND_CODE(0x006da9b0, nfs::render::WalkElements_6da9b0);
NFS_DIAGNOSTIC_CODE(0x006da9b0, nfs::render::WalkElements_6da9b0);
