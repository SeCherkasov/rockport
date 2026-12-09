#pragma once
#include <array>
#include "core/config.h"
#include "platform/render.h"
#include "platform/render_backend.h"
#include "platform/render/materials.h"
#include "platform/perf_capture.h"
namespace nfs::platform::render::native {
// Borrowed handles belong to the selected material bank; values remain live.
struct XboxMaterialParameters {
    MaterialParameter* brightness = nullptr;
    MaterialParameter* mipMapBias = nullptr;
    MaterialParameter* fogDistanceScale = nullptr;
    MaterialParameter* params = nullptr;
    MaterialParameter* rvmWorldBrightness = nullptr;
    MaterialParameter* doCarShadowMap = nullptr;
    MaterialParameter* desaturation = nullptr;
    MaterialParameter* combinedBrightness = nullptr;
    std::array<MaterialParameter*,4> coefficients{};
    MaterialParameter* volumeMapTexture = nullptr;
    MaterialParameter* standardBrightness = nullptr;
};
const XboxMaterialParameters* XboxMaterialParameterHandles(Material* material);
// Immutable lookup results owned by the selected parameter bank. Technique
// handles retain authored vector order; texture availability remains live.
struct GrassMaterialHandles {
    MaterialParameter* height = nullptr;
    MaterialParameter* opacityTexture = nullptr;
    MaterialTechnique* grass = nullptr;
    MaterialTechnique* transition = nullptr;
    MaterialTechnique* transitionNoNormalmap = nullptr;
};
const GrassMaterialHandles* GrassMaterialParameterHandles(Material* material);
// Ordered diagnostic marker; uses normal queue capacity/FP boundaries and does
// not explicitly flush draws, close rendering scopes or submit GPU commands.
void SetPerfPass(void* device, perf::Pass pass);
// Preparation is producer-only and requires a closed frame. Publication occurs
// at the next BeginFrame; missing/incompatible variants preserve the active bank.
// Positive1 means pending asynchronous preparation, not failure or publication.
long RequestGraphicsProfile(void* device, GraphicsProfile profile);
GraphicsProfile ActiveGraphicsProfile(void* device);
// Closed-frame preparation of the gamma shader pair required by Xbox.
bool PrepareXboxGamma(void* device);
bool XboxGammaReady(void* device);
// Marks only a successfully recorded native Xbox HDR/VT frame for the final
// console gamma pass. Reset by BeginFrame; does not publish profile readiness.
long EnableIsolatedXboxPresentationForFrame(void* device);
long CreateProfileMaterial(void* device, GraphicsProfile profile, const char* name,
                           SharedMaterialParameters* shared, Material** out);
enum class ProfilePreparation : unsigned { Ready, Pending, Failed };
using ProfilePreparationCallback = ProfilePreparation (*)(void* device, GraphicsProfile profile);
// A failed commit must leave all producer state at the previous profile.
using ProfileCommitCallback = bool (*)(void* device, GraphicsProfile profile);
// One game profile coordinator, registered before BeginFrame. Callbacks run
// only on the closed-frame boundary; they must not begin a frame or recurse
// into RequestGraphicsProfile. Null callbacks unregister the coordinator.
long SetGraphicsProfileCallbacks(void* device, ProfilePreparationCallback, ProfileCommitCallback);
// The shader catalog alone cannot prepare or commit game-side producers.
bool GraphicsProfileCoordinatorRegistered(void* device);
using ProfileLifecycleCallback = void (*)(void* payload,bool destroy);
// One profile owner; null callback unregisters before explicit owner deletion.
// Notifications precede GPU resize (false) and destruction (true). Cleanup must
// only release its owned native handles through ReleaseObject/ReleaseMaterial; all other
// native/device calls and retaining the native device handle are forbidden.
long SetProfileLifecycleCallback(void* device, ProfileLifecycleCallback callback, void* payload);
// Borrowed GPU references and resolved surfaces are valid only during callback.
// The callback records a pass; it must not retain these references or call native
// facade/material/frame APIs. Resource ownership stays with the native handles.
// A separate profile resource owner may retain the device pointer only while
// registered for lifecycle cleanup; borrowed input images must never escape.
using ImagePassCallback = bool (*)(gpu::Device&,std::span<const gpu::Surface>,void* user);
long RunImagePass(void* device, std::span<void* const> inputs, ImagePassCallback callback, void* user);
// Closed-frame resource preparation only: create/upload images, shaders and
// buffers, or inspect resolved inputs. No draw/frame/state/native facade calls.
// Input surfaces are borrowed as in RunImagePass. Retaining the GPU device is
// permitted only for the registered lifecycle owner described above.
long PrepareImageResources(void* device, std::span<void* const> inputs,
                           ImagePassCallback callback, void* user);
const gpu::PipelineState& GetPipeline(void* device);
// Integer-only proof that SetPipeline would return without forwarding state.
bool IsPipelineStateNoOp(void* device, const gpu::PipelineState& state);
bool SkipUnchangedPipelineProperty(void* device, gpu::PipelineProperty property, unsigned value);
long SetPipeline(void* device, const gpu::PipelineState& state);
const gpu::SamplerDesc& GetSamplerDesc(void* device, unsigned slot);
long SetSamplerDesc(void* device, unsigned slot, const gpu::SamplerDesc& sampler);
void SetSurfaceTint(void* device, unsigned colour);
void SetSceneLighting(void* device, bool lighting, bool vertexColour, bool specular);
long SetTextureProjection(void* device, unsigned unit, TextureProjection projection);
long ResetSurfaceSampling(void* device, unsigned unit);
void* CreateApi();
long CreateDevice(void* api, unsigned adapter, const Presentation& presentation, void** out);
long ResetDevice(void* device, const Presentation& presentation);
long BeginFrame(void* device);
long EndFrame(void* device);
long Present(void* device);
long Clear(void* device, unsigned count, const void* rectangles, unsigned flags, unsigned colour,
           float depth, unsigned stencil);
long ClearWords(void* device, unsigned count, const void* rectangles, unsigned flags,
                unsigned colour, unsigned depth, unsigned stencil);
long SetRenderTarget(void* device, unsigned index, void* surface);
long SetDepthSurface(void* device, void* surface);
long GetDepthSurface(void* device, void* out);
long SetViewport(void* device, const gpu::Viewport& viewport);
long GetBackBuffer(void* device, void** out);
long CreateImage(void* device, const gpu::ImageDesc& description, void** out);
long CreateSurface(void* device, const gpu::ImageDesc& description, void** out);
long CreateBuffer(void* device, unsigned bytes, bool wideIndices, void** out);
long CreateVertexDeclaration(void* device, std::span<const VertexElement> elements, void** out);
long GetTextureSurface(void* texture, unsigned level, void* out);
long GetCubeSurface(void* texture, unsigned face, unsigned level, void* out);
unsigned ReleaseObject(void* object);
long DeviceCapabilities(void* device, DeviceFeatures* out);
unsigned AvailableTextureMemory(void* device);
long TestDevice(void* device);
long SetVertexDeclaration(void* device, void* declaration);
long SetSurfaceVertexLayout(void* device, SurfaceVertexLayout layout);
long SetSceneMatrix(void* device, SceneMatrix kind, unsigned index, const void* matrix);
long SetSurfaceLighting(void* device, const SurfaceLighting& lighting);
long SetSceneLight(void* device, unsigned index, const SceneLight& light);
long EnableSceneLight(void* device, unsigned index, bool enable);
long SetTexture(void* device, unsigned stage, void* texture);
bool SkipUnchangedTexture(void* device, unsigned stage, void* texture);
long SetStreamSource(void* device, unsigned stream, void* buffer, unsigned offset, unsigned stride);
long SetIndices(void* device, void* buffer);
long SubmitIndexed(void* device, gpu::Primitive primitive, int base, unsigned first, unsigned indexCount,
                   unsigned minimumVertex = 0, unsigned vertexCount = 0);
long SubmitVertices(void* device, gpu::Primitive primitive, unsigned vertexCount, const void* data, unsigned stride);
// Xbox particle quads: six expanded 24-byte corners, immutable 0/1/2/0/2/3 order.
long SubmitExpandedParticleQuads(void* device, unsigned quadCount, const void* vertices);
long CopySurface(void* device, void* source, void* target);
long CreateOcclusionQuery(void* device, void** out);
long IssueOcclusionQuery(void* query,unsigned flags);
long GetOcclusionQueryResult(void* query,unsigned* samples);
long MapBuffer(void* buffer, unsigned offset, unsigned size, void** out, MapAccess access);
long UnlockBuffer(void* buffer);
long MapTexture(void* texture, unsigned level, void* out, MapAccess access);
struct VolumeImageMapping {
    unsigned rowPitch = 0, slicePitch = 0, depth = 0;
    void* bits = nullptr;
};
long MapVolumeTexture(void* texture, unsigned level, VolumeImageMapping* out, MapAccess access);
long UnlockVolumeTexture(void* texture, unsigned level);
// Uploads one complete mip: a volume's XYZ data, or layer zero of a 2D image.
long UploadImage(void* texture, unsigned level, const void* bytes, unsigned rowPitch, unsigned slicePitch);
long GetImageDescription(void* texture, gpu::ImageDesc* out);
long UnlockTexture(void* texture, unsigned level);
void SubmitTextureWrite(void* texture, unsigned level);
long MapCubeTexture(void* texture, unsigned face, unsigned level, void* out, MapAccess access);
long UnlockCubeTexture(void* texture, unsigned face, unsigned level);
long GetSurfaceInfo(void* surface, ImageInfo* out);
long GetSurfaceDescription(void* surface, gpu::ImageDesc* out);
long GetTextureInfo(void* texture, unsigned level, ImageInfo* out);
long MapSurface(void* surface, void* out, MapAccess access);
long UnlockSurface(void* surface);
unsigned AdapterCount(void* api);
long QueryAdapter(void* api, unsigned adapter, AdapterInfo* out);
unsigned AdapterModeCount(void* api, unsigned adapter);
long EnumerateAdapterMode(void* api, unsigned adapter, unsigned mode, DisplayMode* out);
long AdapterCapabilities(void* api, unsigned adapter, DeviceFeatures* out);
unsigned SupportedSampleCounts(void* api, unsigned adapter, gpu::Format format);
bool SupportsFormat(void* api, unsigned adapter, gpu::Format format);

}  // namespace nfs::platform::render::native
