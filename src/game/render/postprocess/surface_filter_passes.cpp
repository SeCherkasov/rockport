#if defined(__i386__)
#include "game/render/postprocess/surface_filter_passes.h"
#include "game/render/textures/postprocess_targets.h"
#include "game/render/shaders/shader_texture_state.h"
#include "game/render/textures/road_reflection_targets.h"
#include "game/render/postprocess/surface_filter_kernels.h"
#include "platform/render.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include <bit>

namespace nfs::render {
namespace {

template <class T>
volatile T& Global(unsigned address) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(address);
}

unsigned ReducedTextureSlotAddress(unsigned index) {
    return reinterpret_cast<unsigned>(&PostprocessTargets::ReducedTextures()[index]);
}

unsigned ReducedSurfaceSlotAddress(unsigned index) {
    return reinterpret_cast<unsigned>(&PostprocessTargets::ReducedSurfaces()[index]);
}

void SetColourMask(unsigned value) {
    void* const device = Global<void*>(NFS_AT(bss_00982BDC));
    ::nfs::platform::render::SetPipelineProperty(device, ::nfs::platform::render::gpu::PipelineProperty::ColourMask, value);
}

}  // namespace

void SurfaceFilterPasses::CopyBackbuffer(void* target) {
    void* const device = Global<void*>(NFS_AT(bss_00982BDC));
    void* const source = Global<void*>(NFS_AT(bss_00982A28));
    ::nfs::platform::render::CopySurface(device, source, target);
}

void SurfaceFilterPasses::Filter(unsigned target, unsigned texture,
        const FullscreenTap* taps, int count, int mode) {
    void* const source = Global<void*>(texture);
    void* const destination = Global<void*>(target);
    FullscreenPassRenderer::RenderTaps(destination, source, count, taps, mode);
}

void SurfaceFilterPasses::ResolveScene() {
    if (Global<int>(NFS_AT(data_00901828)) == 0 &&
        Global<unsigned char>(NFS_AT(bss_00982B2A)) == 0 &&
        Global<int>(NFS_AT(data_009017D0)) == 0) {
        CopyBackbuffer(PostprocessTargets::ReadReducedSurface(0));
        Filter(ReducedSurfaceSlotAddress(2), ReducedTextureSlotAddress(0),
               &SurfaceFilterKernels::Copy(), 1, 3);
        Global<int>(NFS_AT(bss_00982C60)) = -1;
    } else {
        CopyBackbuffer(Global<void*>(shader_texture_state::SurfaceAddress()));
        const bool grade = Global<int>(NFS_AT(data_00901828)) != 0;
        Global<int>(NFS_AT(bss_00982C60)) = 0;
        if (grade || Global<unsigned char>(NFS_AT(bss_00982B26)) != 0) {
            SetColourMask(0xf);
            // The state/filter callbacks can change either selection flag.
            if (Global<int>(NFS_AT(data_00901828)) != 0)
                Filter(ReducedSurfaceSlotAddress(0), shader_texture_state::TextureAddress(),
                       SurfaceFilterKernels::HalfPixelGrid(), 4, 2);
            if (Global<unsigned char>(NFS_AT(bss_00982B26)) != 0)
                Filter(ReducedSurfaceSlotAddress(2), shader_texture_state::TextureAddress(),
                       SurfaceFilterKernels::HalfPixelGrid(), 4, 3);
        }
    }
    SetColourMask(7);
}

void SurfaceFilterPasses::FilterPair() {
    auto& reflection = RoadReflectionTargets::Slots();
    Filter(reinterpret_cast<unsigned>(&reflection.secondarySurface),
           reinterpret_cast<unsigned>(&reflection.primaryTexture),
           SurfaceFilterKernels::HorizontalBlur(), 4, 0);
    Filter(reinterpret_cast<unsigned>(&reflection.primarySurface),
           reinterpret_cast<unsigned>(&reflection.secondaryTexture),
           SurfaceFilterKernels::VerticalBlur(), 4, 0);
}

void SurfaceFilterPasses::FilterRepeatedly() {
    int index = 0;
    while (index < Global<int>(NFS_AT(data_008F9474))) {
        Filter(ReducedSurfaceSlotAddress(1), ReducedTextureSlotAddress(0),
               SurfaceFilterKernels::HorizontalBlur(), 4, 0);
        Filter(ReducedSurfaceSlotAddress(0), ReducedTextureSlotAddress(1),
               SurfaceFilterKernels::VerticalBlur(), 4, 0);
        ++index;
    }
}

void ResolveSurface_6dbec0() { SurfaceFilterPasses::ResolveScene(); }
void SubmitPair_6d4960() { SurfaceFilterPasses::FilterPair(); }
void SubmitPairRepeatedly_6dbfe0() { SurfaceFilterPasses::FilterRepeatedly(); }

}  // namespace nfs::render

NFS_BIND_CODE(0x006dbec0, nfs::render::ResolveSurface_6dbec0);
NFS_DIAGNOSTIC_CODE(0x006dbec0, nfs::render::ResolveSurface_6dbec0);
NFS_BIND_CODE(0x006d4960, nfs::render::SubmitPair_6d4960);
NFS_DIAGNOSTIC_CODE(0x006d4960, nfs::render::SubmitPair_6d4960);
NFS_BIND_CODE(0x006dbfe0, nfs::render::SubmitPairRepeatedly_6dbfe0);
NFS_DIAGNOSTIC_CODE(0x006dbfe0, nfs::render::SubmitPairRepeatedly_6dbfe0);

#endif
