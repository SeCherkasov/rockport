#include "render_fp_environment.h"
#include "platform/render.h"
#include "platform/window.h"
#include "platform/render/native.h"
#include "core/config.h"
#include "core/log.h"
#include "platform/render_backend.h"
#include "platform/framepacing.h"

namespace nfs::platform::render {

long NFS_PLATFORM_CALL CreateDevice(void* api, unsigned adapter, const Presentation& presentation,
                                    void** out) {
    long result;
    {
        detail::ScopedNativeFpEnvironment fp;
        if (!::nfs::platform::window::ApplyScreenMode(presentation.window, presentation.width,
                                                     presentation.height)) return -1;
        result = native::CreateDevice(api, adapter, presentation, out);
    }
    if (result >= 0) detail::ApplyDeviceFpMode();
    return result;
}

long NFS_PLATFORM_CALL ResetDevice(void* device, const Presentation& presentation) {
    detail::ScopedNativeFpEnvironment fp;
    if (!::nfs::platform::window::ApplyScreenMode(presentation.window, presentation.width,
                                                 presentation.height)) return -1;
    return native::ResetDevice(device, presentation);
}

long NFS_PLATFORM_CALL BeginFrame(void* device) {
    detail::ScopedNativeFpEnvironment fp;
    return native::BeginFrame(device);
}

long NFS_PLATFORM_CALL EndFrame(void* device) {
    detail::ScopedNativeFpEnvironment fp;
    return native::EndFrame(device);
}

long Present(void* device) {
    detail::ScopedNativeFpEnvironment fp;
    const long result = native::Present(device);
    if (result >= 0) PacePresentation();
    return result;
}

long NFS_PLATFORM_CALL Clear(void* device, unsigned count, const void* rectangles,
                             unsigned flags, unsigned colour, float depth,
                             unsigned stencil) {
    detail::ScopedNativeFpEnvironment fp;
    return native::Clear(device, count, rectangles, flags, colour, depth, stencil);
}

long NFS_PLATFORM_CALL ClearWords(void* device, unsigned count, const void* rectangles,
                                  unsigned flags, unsigned colour, unsigned depth,
                                  unsigned stencil) {
    detail::ScopedNativeFpEnvironment fp;
    return native::ClearWords(device, count, rectangles, flags, colour, depth, stencil);
}

long NFS_PLATFORM_CALL SetRenderTarget(void* device, unsigned index, void* surface) {
    detail::ScopedNativeFpEnvironment fp;
    return native::SetRenderTarget(device, index, surface);
}

long NFS_PLATFORM_CALL SetDepthSurface(void* device, void* surface) {
    detail::ScopedNativeFpEnvironment fp;
    return native::SetDepthSurface(device, surface);
}

long NFS_PLATFORM_CALL GetDepthSurface(void* device, void* out) {
    detail::ScopedNativeFpEnvironment fp;
    return native::GetDepthSurface(device, out);
}

long NFS_PLATFORM_CALL SetViewport(void* device, const gpu::Viewport& viewport) {
    detail::ScopedNativeFpEnvironment fp;
    return native::SetViewport(device, viewport);
}

long NFS_PLATFORM_CALL GetBackBuffer(void* device, void** out) {
    detail::ScopedNativeFpEnvironment fp;
    return native::GetBackBuffer(device, out);
}

long NFS_PLATFORM_CALL CreateImage(void* device, const gpu::ImageDesc& description, void** out) {
    detail::ScopedNativeFpEnvironment fp;
    return native::CreateImage(device, description, out);
}

long NFS_PLATFORM_CALL CreateSurface(void* device, const gpu::ImageDesc& description, void** out) {
    detail::ScopedNativeFpEnvironment fp;
    return native::CreateSurface(device, description, out);
}

long NFS_PLATFORM_CALL CreateBuffer(void* device, unsigned bytes, bool wideIndices, void** out) {
    detail::ScopedNativeFpEnvironment fp;
    return native::CreateBuffer(device, bytes, wideIndices, out);
}

long NFS_PLATFORM_CALL CreateVertexDeclaration(void* device, std::span<const VertexElement> elements, void** out) {
    detail::ScopedNativeFpEnvironment fp;
    return native::CreateVertexDeclaration(device, elements, out);
}

long NFS_PLATFORM_CALL GetTextureSurface(void* texture, unsigned level, void* out) {
    detail::ScopedNativeFpEnvironment fp;
    return native::GetTextureSurface(texture, level, out);
}

long NFS_PLATFORM_CALL GetCubeSurface(void* texture, unsigned face, unsigned level,
                                      void* out) {
    detail::ScopedNativeFpEnvironment fp;
    return native::GetCubeSurface(texture, face, level, out);
}

unsigned NFS_PLATFORM_CALL ReleaseObject(void* object) {
    detail::ScopedNativeFpEnvironment fp;
    return native::ReleaseObject(object);
}

long NFS_PLATFORM_CALL DeviceCapabilities(void* device, DeviceFeatures* out) {
    detail::ScopedNativeFpEnvironment fp;
    return native::DeviceCapabilities(device, out);
}

unsigned NFS_PLATFORM_CALL AvailableTextureMemory(void* device) {
    detail::ScopedNativeFpEnvironment fp;
    return native::AvailableTextureMemory(device);
}

long NFS_PLATFORM_CALL TestDevice(void* device) {
    detail::ScopedNativeFpEnvironment fp;
    return native::TestDevice(device);
}

gpu::PipelineState GetPipelineState(void* device) {
    return native::GetPipeline(device);
}
long SetPipelineState(void* device, const gpu::PipelineState& state) {
    if (native::IsPipelineStateNoOp(device, state)) return 0;
    detail::ScopedNativeFpEnvironment fp;
    return native::SetPipeline(device, state);
}
long SetPipelineProperty(void* device, gpu::PipelineProperty property, unsigned value) {
    if (native::SkipUnchangedPipelineProperty(device, property, value)) return 0;
    auto state = native::GetPipeline(device);
    gpu::Assign(state, property, value);
    return SetPipelineState(device, state);
}
long SetSamplerProperty(void* device, unsigned unit, gpu::SamplerProperty property, unsigned value) {
    if (unit >= 16) return -1;
    const unsigned slot = 16 + unit;
    auto sampler = native::GetSamplerDesc(device, slot);
    gpu::Assign(sampler, property, value);
    if (sampler == native::GetSamplerDesc(device, slot)) return 0;
    detail::ScopedNativeFpEnvironment fp;
    return native::SetSamplerDesc(device, slot, sampler);
}
long SetSurfaceTint(void* device, unsigned colour) {
    native::SetSurfaceTint(device, colour);
    return 0;
}
long SetSceneLighting(void* device, bool lighting, bool vertexColour, bool specular) {
    native::SetSceneLighting(device, lighting, vertexColour, specular);
    return 0;
}
long ClearTextureProjection(void* device, unsigned unit) {
    return SetTextureProjection(device, unit, TextureProjection::Disabled);
}
long SetTextureProjection(void* device, unsigned unit, TextureProjection projection) {
    return native::SetTextureProjection(device, unit, projection);
}
long ResetSurfaceSampling(void* device, unsigned unit) {
    return native::ResetSurfaceSampling(device, unit);
}

long NFS_PLATFORM_CALL SetVertexDeclaration(void* device, void* declaration) {
    detail::ScopedNativeFpEnvironment fp;
    return native::SetVertexDeclaration(device, declaration);
}

long NFS_PLATFORM_CALL SetSurfaceVertexLayout(void* device, SurfaceVertexLayout layout) {
    detail::ScopedNativeFpEnvironment fp;
    return native::SetSurfaceVertexLayout(device, layout);
}

long SetSceneMatrix(void* device, SceneMatrix kind, unsigned index, const void* matrix) {
    detail::ScopedNativeFpEnvironment fp;
    return native::SetSceneMatrix(device, kind, index, matrix);
}
long SetSurfaceLighting(void* device, const SurfaceLighting& lighting) {
    detail::ScopedNativeFpEnvironment fp;
    return native::SetSurfaceLighting(device, lighting);
}
long SetSceneLight(void* device, unsigned index, const SceneLight& light) {
    detail::ScopedNativeFpEnvironment fp;
    return native::SetSceneLight(device, index, light);
}
long EnableSceneLight(void* device, unsigned index, bool enable) {
    detail::ScopedNativeFpEnvironment fp;
    return native::EnableSceneLight(device, index, enable);
}

long NFS_PLATFORM_CALL SetFragmentTexture(void* device, unsigned stage, void* texture) {
    if (native::SkipUnchangedTexture(device, 16 + stage, texture)) return 0;
    detail::ScopedNativeFpEnvironment fp;
    return native::SetTexture(device, 16 + stage, texture);
}

long NFS_PLATFORM_CALL SetStreamSource(void* device, unsigned stream, void* buffer, unsigned offset, unsigned stride) {
    detail::ScopedNativeFpEnvironment fp;
    return native::SetStreamSource(device, stream, buffer, offset, stride);
}

long NFS_PLATFORM_CALL SetIndices(void* device, void* buffer) {
    detail::ScopedNativeFpEnvironment fp;
    return native::SetIndices(device, buffer);
}

long SubmitIndexed(void* device, gpu::Primitive primitive, int base, unsigned first, unsigned indexCount,
                   unsigned minimumVertex, unsigned vertexCount) {
    detail::ScopedNativeFpEnvironment fp;
    return native::SubmitIndexed(device, primitive, base, first, indexCount, minimumVertex, vertexCount);
}
long SubmitVertices(void* device, gpu::Primitive primitive, unsigned vertexCount, const void* data, unsigned stride) {
    detail::ScopedNativeFpEnvironment fp;
    return native::SubmitVertices(device, primitive, vertexCount, data, stride);
}

long SubmitExpandedParticleQuads(void* device, unsigned quadCount, const void* vertices) {
    detail::ScopedNativeFpEnvironment fp;
    return native::SubmitExpandedParticleQuads(device, quadCount, vertices);
}

long CopySurface(void* device, void* source, void* target) {
    detail::ScopedNativeFpEnvironment fp;
    return native::CopySurface(device, source, target);
}

long CreateOcclusionQuery(void* device, void** out) {
    detail::ScopedNativeFpEnvironment fp;
    return native::CreateOcclusionQuery(device, out);
}

long NFS_PLATFORM_CALL MapBuffer(void* buffer, unsigned offset, unsigned size, void** out, MapAccess access) {
    detail::ScopedNativeFpEnvironment fp;
    return native::MapBuffer(buffer, offset, size, out, access);
}

long NFS_PLATFORM_CALL UnlockBuffer(void* buffer) {
    detail::ScopedNativeFpEnvironment fp;
    return native::UnlockBuffer(buffer);
}

long NFS_PLATFORM_CALL MapTexture(void* texture, unsigned level, void* out, MapAccess access) {
    detail::ScopedNativeFpEnvironment fp;
    return native::MapTexture(texture, level, out, access);
}

long NFS_PLATFORM_CALL UnlockTexture(void* texture, unsigned level) {
    detail::ScopedNativeFpEnvironment fp;
    return native::UnlockTexture(texture, level);
}

void NFS_PLATFORM_CALL SubmitTextureWrite(void* texture, unsigned level) {
    detail::ScopedNativeFpEnvironment fp;
    native::SubmitTextureWrite(texture,level);
}

long NFS_PLATFORM_CALL MapCubeTexture(void* texture, unsigned face, unsigned level, void* out, MapAccess access) {
    detail::ScopedNativeFpEnvironment fp;
    return native::MapCubeTexture(texture, face, level, out, access);
}

long NFS_PLATFORM_CALL UnlockCubeTexture(void* texture, unsigned face, unsigned level) {
    detail::ScopedNativeFpEnvironment fp;
    return native::UnlockCubeTexture(texture, face, level);
}

long NFS_PLATFORM_CALL GetSurfaceInfo(void* surface, ImageInfo* out) {
    detail::ScopedNativeFpEnvironment fp;
    return native::GetSurfaceInfo(surface, out);
}

long NFS_PLATFORM_CALL GetTextureInfo(void* texture, unsigned level, ImageInfo* out) {
    detail::ScopedNativeFpEnvironment fp;
    return native::GetTextureInfo(texture, level, out);
}

long NFS_PLATFORM_CALL MapSurface(void* surface, void* out, MapAccess access) {
    detail::ScopedNativeFpEnvironment fp;
    return native::MapSurface(surface, out, access);
}

long NFS_PLATFORM_CALL UnlockSurface(void* surface) {
    detail::ScopedNativeFpEnvironment fp;
    return native::UnlockSurface(surface);
}

unsigned NFS_PLATFORM_CALL AdapterCount(void* api) {
    detail::ScopedNativeFpEnvironment fp;
    return native::AdapterCount(api);
}

long NFS_PLATFORM_CALL QueryAdapter(void* api, unsigned adapter, AdapterInfo* out) {
    detail::ScopedNativeFpEnvironment fp;
    return native::QueryAdapter(api, adapter, out);
}

unsigned NFS_PLATFORM_CALL AdapterModeCount(void* api, unsigned adapter) {
    detail::ScopedNativeFpEnvironment fp;
    return native::AdapterModeCount(api, adapter);
}

long NFS_PLATFORM_CALL EnumerateAdapterMode(void* api, unsigned adapter, unsigned mode, DisplayMode* out) {
    detail::ScopedNativeFpEnvironment fp;
    return native::EnumerateAdapterMode(api, adapter, mode, out);
}

long NFS_PLATFORM_CALL AdapterCapabilities(void* api, unsigned adapter, DeviceFeatures* out) {
    detail::ScopedNativeFpEnvironment fp;
    return native::AdapterCapabilities(api, adapter, out);
}

unsigned NFS_PLATFORM_CALL SupportedSampleCounts(void* api, unsigned adapter, gpu::Format format) {
    detail::ScopedNativeFpEnvironment fp;
    return native::SupportedSampleCounts(api, adapter, format);
}

bool NFS_PLATFORM_CALL SupportsFormat(void* api, unsigned adapter, gpu::Format format) {
    detail::ScopedNativeFpEnvironment fp;
    return native::SupportsFormat(api, adapter, format);
}


}  // namespace nfs::platform::render
