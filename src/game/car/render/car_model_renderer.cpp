#include "game/car/render/car_model_renderer.h"
#include "game/render/models/scene_model.h"
#include "game/render/scene/model_renderer.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::car {
// The compatibility entry borrows its caller's five physical argument cells.
struct __attribute__((may_alias)) CarModelRenderArguments {
    void* volatile view;
    void* volatile part;
    void* volatile transform;
    void* volatile lightContext;
    volatile unsigned flags;
};
static_assert(sizeof(CarModelRenderArguments) == 20);

void CarModelRenderer::RenderArguments(CarModelRenderArguments& arguments) {
    void* const part = arguments.part;
    if (part == nullptr) return;

    typedef unsigned AliasedWord __attribute__((may_alias));
    const unsigned taggedModel = *static_cast<volatile AliasedWord*>(part);
    const unsigned modelAddress = taggedModel & 0xfffffffcu;
    // 7387F3/738813: capture these cells only after reading the tagged slot.
    const unsigned flags = arguments.flags;
    void* const lightContext = arguments.lightContext;
    void* const transform = arguments.transform;
    void* const view = arguments.view;
    auto* const model = modelAddress != 0
        ? reinterpret_cast<render::SceneModel*>(modelAddress)
        : &render::SceneModel::DebugLodCube();
    render::ModelRenderer::PrepareVisibleElements(
        view, model, transform, lightContext, flags, nullptr);
}

void CarModelRenderer::RenderPart(void* view, void* part, void* transform,
                                  void* lightContext, unsigned flags) {
    CarModelRenderArguments arguments{view, part, transform, lightContext, flags};
    RenderArguments(arguments);
}

struct CarModelRendererEntries {
    __attribute__((used, noinline)) static void Render(CarModelRenderArguments& arguments) {
        CarModelRenderer::RenderArguments(arguments);
    }
};

// 0x7387E0 ignores incoming ECX and removes five stack cells. Its callers do
// not consume EAX; the model renderer likewise has no return-value contract.
__attribute__((naked, noinline)) void NFS_THISCALL CarRenderInfo_RenderPart(
        [[maybe_unused]] void* self, [[maybe_unused]] void* view,
        [[maybe_unused]] void* part, [[maybe_unused]] void* transform,
        [[maybe_unused]] void* lightContext, [[maybe_unused]] unsigned flags) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tcall %P0\n\t"
                 "lea 4(%%esp),%%esp\n\tret $20"
                 :: "i"(&CarModelRendererEntries::Render));
}
}  // namespace nfs::car

NFS_BIND_CODE(0x007387e0, nfs::car::CarRenderInfo_RenderPart);
NFS_DIAGNOSTIC_CODE(0x007387e0, nfs::car::CarRenderInfo_RenderPart);
