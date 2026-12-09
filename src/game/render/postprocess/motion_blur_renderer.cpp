#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/render/postprocess/motion_blur_permission.h"
#include "game/render/postprocess/motion_blur_renderer.h"
#include "game/render/shaders/shader_texture_state.h"
#include "game/render/postprocess/accumulation_buffer.h"
#include "game/render/passes/fullscreen_pass_renderer.h"
#include "game/render/passes/panel_pass_renderer.h"
#include "game/math/scalar/integer_conversion.h"
#include "platform/render.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/x87.h"
#include "game/runtime/original_data/objects.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include <cstddef>

namespace nfs::math {
void NormaliseFourIntoThree(float* result, const float* source);
}

namespace nfs::render {
void* NFS_STDCALL Vec4Transform_7e7d64(void* out, const void* vector, const void* matrix);

// Callback-visible scratch cells are reused at the same boundaries as 0x6DBB20.
struct MotionBlurRenderer::Workspace {
    unsigned unknown00;
    float level;
    float low;
    unsigned selection;
    float corners[4];
    unsigned vectors[4];
    float direction[4];
};

namespace {

template <class T>
volatile T& At(void* base, unsigned offset = 0) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
volatile T& Global(unsigned address) { return At<T>(reinterpret_cast<void*>(address)); }

long double Wide(float value) { return value; }

float Narrow(long double value) {
    float result;
    asm volatile("fstps %0" : "=m"(result) : "t"(value) : "st", "memory");
    return result;
}

float Constant(unsigned address) { return Global<float>(address); }
double DoubleConstant(unsigned address) { return Global<double>(address); }

}  // namespace

// 0x00725550/60/70 all access the same packed word.
void AccumulationBuffer::RequestFlush() { Global<unsigned>(NFS_AT(bss_009A3ABC)) = 1u; }
void AccumulationBuffer::CompleteFlush() { Global<unsigned>(NFS_AT(bss_009A3ABC)) = 0u; }
unsigned AccumulationBuffer::PendingFlush() { return Global<unsigned>(NFS_AT(bss_009A3ABC)); }

void* MotionBlurRenderer::UpdateStrength() {
    const unsigned accumulation = AccumulationBuffer::PendingFlush();
    long double target = Wide(Global<float>(NFS_AT(bss_00982C74))) *
                         Constant(NFS_AT(sharedFloat0p2));
    if (accumulation != 0 || NISMotionBlurPermission() == 0)
        target = Constant(NFS_AT(sharedFloatZero));

    void* const scene = Global<void*>(NFS_AT(bss_00919650) + 0x40u);
    if (__builtin_fabsl(Wide(Global<float>(NFS_AT(bss_00982C6C))) - target) >
        Constant(NFS_AT(sharedUnsignedByteNormalizationScale))) {
        if (Global<float>(NFS_AT(bss_00982C6C)) < target)
            Global<float>(NFS_AT(bss_00982C6C)) = Narrow(
                Wide(Constant(NFS_AT(data_008F9B20))) + Global<float>(NFS_AT(bss_00982C6C)));
        else
            Global<float>(NFS_AT(bss_00982C6C)) = Narrow(
                Wide(Global<float>(NFS_AT(bss_00982C6C))) - Constant(NFS_AT(data_008F9B24)));
    }
    return scene;
}

void MotionBlurRenderer::BuildCorners(Workspace& work, void* scene) {
    for (unsigned i = 0; i != 3; ++i)
        At<unsigned>(work.direction, i * 4u) = At<unsigned>(scene, 0x200u + i * 4u);
    At<unsigned>(work.direction, 12) = 0;

    const long double x = At<float>(scene, 0x200);
    const long double y = At<float>(scene, 0x204);
    const long double z = At<float>(scene, 0x208);
    At<float>(&work, 4) = Narrow(::nfs::SquareRoot(x * x + y * y + z * z));
    Vec4Transform_7e7d64(work.direction, work.direction, scene);

    if (At<float>(&work, 4) > Constant(NFS_AT(sharedFloat1eMinus5))) {
        ::nfs::math::NormaliseFourIntoThree(reinterpret_cast<float*>(work.vectors), work.direction);
        At<float>(work.corners, 0) = Narrow(Wide(At<float>(work.vectors, 8)) + At<float>(work.vectors, 0));
        At<float>(work.corners, 4) = Narrow(Wide(At<float>(work.vectors, 4)) + At<float>(work.vectors, 8));
        At<float>(work.corners, 8) = Narrow(Wide(At<float>(work.vectors, 0)) - At<float>(work.vectors, 8));
        At<float>(work.corners, 12) = Narrow(Wide(At<float>(work.vectors, 4)) - At<float>(work.vectors, 8));
    } else {
        for (unsigned i = 0; i != 4; ++i) At<unsigned>(work.corners, i * 4u) = 0;
    }
}

bool MotionBlurRenderer::ResolveLevel(Workspace& work) {
    At<unsigned>(&work, 8) = Global<unsigned>(NFS_AT(data_008F9B10));
    At<unsigned>(&work, 12) = Global<unsigned>(NFS_AT(data_008F9B14));
    // Native test AH,0x41 / JNP rejects <=, but allows unordered values.
    if (At<float>(&work, 4) <= At<float>(&work, 8)) return false;

    const long double ratio = At<float>(&work, 4) >= At<float>(&work, 12)
        ? Wide(Constant(NFS_AT(sharedUnitAndBaseInterface)))
        : (Wide(At<float>(&work, 4)) - At<float>(&work, 8)) /
          (Wide(At<float>(&work, 12)) - At<float>(&work, 8));
    const long double raised = ratio + Wide(Global<float>(NFS_AT(bss_00982C6C))) *
                                      DoubleConstant(NFS_AT(rdata_008AFED0));
    At<float>(&work, 4) = Narrow(raised);
    // The comparison uses the extended sum, not its narrowed scratch copy.
    if (raised > Global<float>(NFS_AT(data_008F9B18)))
        At<unsigned>(&work, 4) = Global<unsigned>(NFS_AT(data_008F9B18));
    return !(At<float>(&work, 4) < Constant(NFS_AT(sharedUnsignedByteNormalizationScale)));
}

void MotionBlurRenderer::FilterScene(Workspace& work) {
    const long double scale =
        (Wide(Global<float>(NFS_AT(bss_00982C6C))) * Constant(NFS_AT(sharedGeneralHalf)) +
         Constant(NFS_AT(sharedUnitAndBaseInterface))) * At<float>(&work, 4) * Constant(NFS_AT(data_008F9B1C));
    void* const target = Global<void*>(shader_texture_state::SurfaceAddress());
    void* const device = Global<void*>(NFS_AT(bss_00982BDC));
    void* const source = Global<void*>(NFS_AT(bss_00982A28));
    At<unsigned>(&work, 12) = ~0u;
    for (unsigned i = 0; i != 3; ++i)
        At<float>(work.corners, i * 4u) = Narrow(Wide(At<float>(work.corners, i * 4u)) *
            scale * Constant(NFS_AT(sharedFloat1p1)));
    At<float>(work.corners, 12) = Narrow(scale * Wide(At<float>(work.corners, 12)) *
                                       Constant(NFS_AT(sharedFloat1p1)));
    ::nfs::platform::render::CopySurface(device, source, target);
    for (unsigned i = 0; i != 4; ++i) At<unsigned>(work.vectors, i * 4u) = 0x3e800000u;

    void* const firstTexture = Global<void*>(shader_texture_state::TextureAddress());
    void* const firstTarget = Global<void*>(shader_texture_state::SurfaceAddress(1));
    FullscreenPassRenderer::RenderFourTaps(firstTarget, firstTexture, 4, work.vectors, work.corners);
    for (unsigned i = 0; i != 4; ++i)
        At<float>(work.corners, i * 4u) = Narrow(Wide(At<float>(work.corners, i * 4u)) *
            DoubleConstant(NFS_AT(rdata_00897A40)));
    void* const secondTexture = Global<void*>(shader_texture_state::TextureAddress(1));
    void* const secondTarget = Global<void*>(shader_texture_state::SurfaceAddress());
    FullscreenPassRenderer::RenderFourTaps(secondTarget, secondTexture, 4, work.vectors, work.corners);
}

void MotionBlurRenderer::Compose(Workspace& work) {
    if (At<float>(&work, 4) > Constant(NFS_AT(sharedUnitAndBaseInterface)))
        At<float>(&work, 4) = 1.0f;
    const unsigned channel = static_cast<unsigned>(::nfs::math::IntegerConversion::ToInt32(
        Wide(At<float>(&work, 4)) * Constant(NFS_AT(sharedUnsignedByteMaximum))));
    unsigned packed = channel;
    for (unsigned i = 0; i != 3; ++i) packed = (packed << 8) | channel;
    ::nfs::platform::render::SetPipelineProperty(Global<void*>(NFS_AT(bss_00982BDC)), ::nfs::platform::render::gpu::PipelineProperty::BlendColour, packed);
    const bool alternate = Global<unsigned char>(NFS_AT(bss_00982B24)) != 0;
    PanelPassRenderer::Render(Global<void*>(NFS_AT(bss_00982A28)), 1,
        reinterpret_cast<void*>(shader_texture_state::TextureAddress()), &work.selection, 1,
        alternate ? 8 : 0xe, alternate ? 7 : 0xf, -1);
}

void MotionBlurRenderer::Render() {
    static_assert(offsetof(Workspace, level) == 4);
    static_assert(offsetof(Workspace, selection) == 12);
    static_assert(offsetof(Workspace, corners) == 16);
    static_assert(offsetof(Workspace, vectors) == 32);
    static_assert(offsetof(Workspace, direction) == 48);
    static_assert(sizeof(Workspace) == 64);
    alignas(16) Workspace work;
    void* const scene = UpdateStrength();
    BuildCorners(work, scene);
    if (!ResolveLevel(work)) return;
    FilterScene(work);
    Compose(work);
}

}  // namespace nfs::render

namespace nfs::frontend {
void Step_6dbb20() { ::nfs::render::MotionBlurRenderer::Render(); }
}
NFS_BIND_CODE(0x006dbb20, nfs::frontend::Step_6dbb20);
NFS_DIAGNOSTIC_CODE(0x006dbb20, nfs::frontend::Step_6dbb20);

NFS_BIND_CODE(0x00725550, nfs::render::AccumulationBuffer::RequestFlush);
NFS_DIAGNOSTIC_CODE(0x00725550, nfs::render::AccumulationBuffer::RequestFlush);
NFS_BIND_CODE(0x00725560, nfs::render::AccumulationBuffer::CompleteFlush);
NFS_DIAGNOSTIC_CODE(0x00725560, nfs::render::AccumulationBuffer::CompleteFlush);
NFS_BIND_CODE(0x00725570, nfs::render::AccumulationBuffer::PendingFlush);
NFS_DIAGNOSTIC_CODE(0x00725570, nfs::render::AccumulationBuffer::PendingFlush);
