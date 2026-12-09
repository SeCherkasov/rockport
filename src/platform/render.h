#pragma once

#include "platform/render/math.h"
#include "platform/render/pipeline_state.h"

#include "platform/render/resources.h"
#include "platform/render/scene_inputs.h"

namespace nfs::platform::render {

enum class RenderStatus : long { Success = 0, InvalidArgument = -1, Failed = -2, Unsupported = -3, DeviceLost = -4, ResetRequired = -5 };

// Opaque rendering entry points for the existing 32-bit game records. The
// selected backend supplies the graphics API object; game records never need
// a graphics SDK header. Existing request records retain their binary layout.
void* NFS_PLATFORM_CALL CreateGraphicsApi();

// Device/frame/resource commands preserve the existing request record layouts.
long NFS_PLATFORM_CALL CreateDevice(void* api, unsigned adapter, const Presentation& presentation, void** out);
long NFS_PLATFORM_CALL ResetDevice(void* device, const Presentation& presentation);
long NFS_PLATFORM_CALL BeginFrame(void* device);
long NFS_PLATFORM_CALL EndFrame(void* device);
long Present(void* device);
long NFS_PLATFORM_CALL Clear(void* device, unsigned count, const void* rectangles,
                             unsigned flags, unsigned colour, float depth, unsigned stencil);
long NFS_PLATFORM_CALL ClearWords(void* device, unsigned count, const void* rectangles,
                                  unsigned flags, unsigned colour, unsigned depth,
                                  unsigned stencil);
long NFS_PLATFORM_CALL SetRenderTarget(void* device, unsigned index, void* surface);
long NFS_PLATFORM_CALL SetDepthSurface(void* device, void* surface);
long NFS_PLATFORM_CALL GetDepthSurface(void* device, void* out);
long NFS_PLATFORM_CALL SetViewport(void* device, const gpu::Viewport& viewport);
long NFS_PLATFORM_CALL GetBackBuffer(void* device, void** out);
long NFS_PLATFORM_CALL CreateVertexDeclaration(void* device, std::span<const VertexElement> elements, void** out);
long NFS_PLATFORM_CALL GetTextureSurface(void* texture, unsigned level, void* out);
long NFS_PLATFORM_CALL GetCubeSurface(void* texture, unsigned face, unsigned level, void* out);

long NFS_PLATFORM_CALL CreateImage(void* device, const gpu::ImageDesc& description, void** out);
long NFS_PLATFORM_CALL CreateSurface(void* device, const gpu::ImageDesc& description, void** out);
long NFS_PLATFORM_CALL CreateBuffer(void* device, unsigned bytes, bool wideIndices, void** out);

// State, draw and resource access.
unsigned NFS_PLATFORM_CALL ReleaseObject(void* object);
long NFS_PLATFORM_CALL DeviceCapabilities(void* device, DeviceFeatures* out);
unsigned NFS_PLATFORM_CALL AvailableTextureMemory(void* device);
long NFS_PLATFORM_CALL TestDevice(void* device);
gpu::PipelineState GetPipelineState(void* device);
long SetPipelineState(void* device, const gpu::PipelineState& state);
long SetPipelineProperty(void* device, gpu::PipelineProperty property, unsigned value);
long SetSamplerProperty(void* device, unsigned unit, gpu::SamplerProperty property, unsigned value);
long SetSurfaceTint(void* device, unsigned colour);
long SetSceneLighting(void* device, bool lighting, bool vertexColour, bool specular);
long ClearTextureProjection(void* device, unsigned unit);
enum class TextureProjection { Disabled, ProjectiveZ, Transform, Transform2D };
long SetTextureProjection(void* device, unsigned unit, TextureProjection projection);
long ResetSurfaceSampling(void* device, unsigned unit);
long NFS_PLATFORM_CALL SetVertexDeclaration(void* device, void* declaration);
long NFS_PLATFORM_CALL SetSurfaceVertexLayout(void* device, SurfaceVertexLayout layout);
long SetSceneMatrix(void* device, SceneMatrix kind, unsigned index, const void* matrix);
long SetSurfaceLighting(void* device, const SurfaceLighting& lighting);
long SetSceneLight(void* device, unsigned index, const SceneLight& light);
long EnableSceneLight(void* device, unsigned index, bool enable);
long NFS_PLATFORM_CALL SetFragmentTexture(void* device, unsigned stage, void* texture);
long NFS_PLATFORM_CALL SetStreamSource(void* device, unsigned stream, void* buffer, unsigned offset, unsigned stride);
long NFS_PLATFORM_CALL SetIndices(void* device, void* buffer);
long SubmitIndexed(void* device, gpu::Primitive primitive, int base, unsigned first, unsigned indexCount,
                   unsigned minimumVertex = 0, unsigned vertexCount = 0);
long SubmitVertices(void* device, gpu::Primitive primitive, unsigned vertexCount, const void* data, unsigned stride);
long SubmitExpandedParticleQuads(void* device, unsigned quadCount, const void* vertices);
long CopySurface(void* device, void* source, void* target);
long CreateOcclusionQuery(void* device, void** out);
long NFS_PLATFORM_CALL MapBuffer(void* buffer, unsigned offset, unsigned size, void** out, MapAccess access);
long NFS_PLATFORM_CALL UnlockBuffer(void* buffer);
long NFS_PLATFORM_CALL MapTexture(void* texture, unsigned level, void* out, MapAccess access);
long NFS_PLATFORM_CALL UnlockTexture(void* texture, unsigned level);
void NFS_PLATFORM_CALL SubmitTextureWrite(void* texture, unsigned level);
long NFS_PLATFORM_CALL MapCubeTexture(void* texture, unsigned face, unsigned level, void* out, MapAccess access);
long NFS_PLATFORM_CALL UnlockCubeTexture(void* texture, unsigned face, unsigned level);
long NFS_PLATFORM_CALL GetSurfaceInfo(void* surface, ImageInfo* out);
long NFS_PLATFORM_CALL GetTextureInfo(void* texture, unsigned level, ImageInfo* out);
long NFS_PLATFORM_CALL MapSurface(void* surface, void* out, MapAccess access);
long NFS_PLATFORM_CALL UnlockSurface(void* surface);
unsigned NFS_PLATFORM_CALL AdapterCount(void* api);
long NFS_PLATFORM_CALL QueryAdapter(void* api, unsigned adapter, AdapterInfo* out);
unsigned NFS_PLATFORM_CALL AdapterModeCount(void* api, unsigned adapter);
long NFS_PLATFORM_CALL EnumerateAdapterMode(void* api, unsigned adapter, unsigned mode, DisplayMode* out);
long NFS_PLATFORM_CALL AdapterCapabilities(void* api, unsigned adapter, DeviceFeatures* out);
unsigned NFS_PLATFORM_CALL SupportedSampleCounts(void* api, unsigned adapter, gpu::Format format);
bool NFS_PLATFORM_CALL SupportsFormat(void* api, unsigned adapter, gpu::Format format);

}  // namespace nfs::platform::render
