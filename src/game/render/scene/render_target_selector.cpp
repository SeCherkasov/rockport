#include "platform/render_gpu.h"
#include "game/render/textures/surface_binding.h"
#include "game/render/scene/render_target_selector.h"
#include "game/render/passes/effect_draw_queue.h"
#include "game/render/lighting/xbox360_environment.h"
#include "platform/render.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::render {

struct __attribute__((may_alias)) RenderTargetSelector::SelectArguments {
    void* volatile view;
    volatile int clear;
};

namespace {

template <class T>
volatile T& At(void* base, unsigned offset = 0) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
volatile T& Global(unsigned address) { return At<T>(reinterpret_cast<void*>(address)); }

void* Device() { return Global<void*>(NFS_AT(bss_00982BDC)); }

}  // namespace

void RenderTargetSelector::Clear(void* view) {
    const int index = static_cast<volatile SurfaceBinding*>(view)->index;
    unsigned flags = 7;
    if ((index >= 5 && index <= 10) || index == 1 || index == 3) flags = 3;
    else if (index == 2) flags = 1;
    // ASI10038da9..10038e03 replaces both retail clear-colour immediates
    // (006bd411/006bd439) with transparent black. Dynamic environment draws
    // preserve alpha except for bloom sources; opaque black tags the entire
    // reflection as emissive before any geometry is drawn.
    const unsigned colour = xbox360_environment::ActiveGraphicsProfile() == GraphicsProfile::Xbox360
        ? 0u : 0xff000000u;
    ::nfs::platform::render::Clear(Device(), 0, nullptr, flags, colour, 1.0f, 0);
}

long RenderTargetSelector::SelectBorrowed(SelectArguments& arguments) {
    static_assert(sizeof(SelectArguments) == 8);
    EffectDrawQueue::SortAndFlush();
    auto* const view = static_cast<SurfaceBinding*>(arguments.view);
    volatile SurfaceBinding& binding = *view;
    void* const colour = binding.colour;
    ::nfs::platform::render::SetRenderTarget(Device(), 0, colour);
    void* const depth = binding.depth;
    ::nfs::platform::render::SetDepthSurface(Device(), depth);
    if (arguments.clear != 0) Clear(view);
    const unsigned width = static_cast<unsigned>(binding.width);
    const unsigned height = static_cast<unsigned>(binding.height);
    ::nfs::platform::render::gpu::Viewport viewport{0, 0, width, height, 0.0f, 1.0f};
    const long result = ::nfs::platform::render::SetViewport(Device(), viewport);
    Global<void*>(NFS_AT(bss_00982A20)) = view;
    Global<unsigned>(NFS_AT(bss_00982C80)) = 0;
    return result;
}

long RenderTargetSelector::SelectIndexedBorrowed(SelectArguments& arguments) {
    const unsigned index = reinterpret_cast<unsigned>(arguments.view);
    arguments.view = SurfaceBindings::AddressFromRawIndex(index);
    return SelectBorrowed(arguments);
}

long RenderTargetSelector::Select(void* view, int clear) {
    SelectArguments arguments{view, clear};
    return SelectBorrowed(arguments);
}

long RenderTargetSelector::SelectByIndex(unsigned index, int clear) {
    SelectArguments arguments{reinterpret_cast<void*>(index), clear};
    return SelectIndexedBorrowed(arguments);
}

struct RenderTargetSelectorEntries {
    static __attribute__((noinline, used)) long Select(void* arguments) {
        return RenderTargetSelector::SelectBorrowed(
            *static_cast<RenderTargetSelector::SelectArguments*>(arguments));
    }
    static __attribute__((noinline, used)) long SelectByIndex(void* arguments) {
        return RenderTargetSelector::SelectIndexedBorrowed(
            *static_cast<RenderTargetSelector::SelectArguments*>(arguments));
    }
};

__attribute__((naked, noinline)) long SelectTarget_6bd3b0(
        [[maybe_unused]] void* view, [[maybe_unused]] int clear) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tcall %P0\n\t"
                 "lea 4(%%esp),%%esp\n\tret"
                 :: "i"(&RenderTargetSelectorEntries::Select));
}

__attribute__((naked, noinline)) long SelectTargetNumber_6cef80(
        [[maybe_unused]] unsigned index, [[maybe_unused]] int clear) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tcall %P0\n\t"
                 "lea 4(%%esp),%%esp\n\tret"
                 :: "i"(&RenderTargetSelectorEntries::SelectByIndex));
}

}  // namespace nfs::render

NFS_BIND_CODE(0x006bd3b0, nfs::render::SelectTarget_6bd3b0);
NFS_DIAGNOSTIC_CODE(0x006bd3b0, nfs::render::SelectTarget_6bd3b0);
NFS_BIND_CODE(0x006cef80, nfs::render::SelectTargetNumber_6cef80);
NFS_DIAGNOSTIC_CODE(0x006cef80, nfs::render::SelectTargetNumber_6cef80);
