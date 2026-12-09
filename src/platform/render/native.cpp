#include "platform/window.h"
#include "platform/render/native.h"
#include "platform/render/native_uniform_bytes_equal.h"
#include "platform/render/scene_inputs.h"
#include "platform/render/resources.h"
#include "platform/render/materials.h"
#include "platform/render/material_assets.h"
#include "platform/win32/render_fp_environment.h"

#ifdef _WIN32
#include <windows.h>
#undef DeviceCapabilities
#else
#include <SDL2/SDL.h>
static unsigned long long GetTickCount64() { return SDL_GetTicks64(); }
#endif

#include <algorithm>
#include <array>
#include <atomic>
#include <bit>
#include <cstddef>
#include <cmath>
#include <cstring>
#include <cstdlib>
#include <fstream>
#include <list>
#include <memory_resource>
#include <optional>
#include <map>
#include <limits>
#include <memory>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "core/config.h"
#include "core/log.h"
#include "platform/render/assets.h"
#include "platform/render_gpu.h"
#include "platform/render/threaded_device.h"
#include "platform/runtime_cleanup.h"
#include "platform/perf_overlay.h"

namespace nfs::platform::render::native {
template<class Operation, class Cleanup>
void WithRuntimeCleanup(Operation operation, Cleanup cleanup) {
    struct Scope { Operation* operation; Cleanup* cleanup; } scope{&operation,&cleanup};
    ::nfs::platform::RunWithRuntimeCleanup(
        [](void* value) { (*static_cast<Scope*>(value)->operation)(); },
        [](void* value) { (*static_cast<Scope*>(value)->cleanup)(); }, &scope);
}
namespace {
constexpr long Invalid = static_cast<long>(RenderStatus::InvalidArgument);
constexpr long Failed = static_cast<long>(RenderStatus::Failed);
enum class Kind { Api, Device, Texture, Surface, Buffer, Declaration, SharedParameters, Material, OcclusionQuery };
std::atomic<unsigned long long> textureUploadBytes{0};
struct Object {
    Kind kind;
    unsigned refs = 1;
    explicit Object(Kind k) : kind(k) {}
    virtual ~Object() = default;
};
Object* Retain(Object* p) {
    if (p) ++p->refs;
    return p;
}
unsigned Release(Object* p) {
    if (!p) return 0;
    unsigned n = --p->refs;
    if (!n) delete p;
    return n;
}
struct Api : Object {
    std::vector<DisplayMode> modes;
    Api() : Object(Kind::Api) {
#ifdef _WIN32
        DEVMODEA mode{};
        mode.dmSize = sizeof(mode);
        for (unsigned i = 0; EnumDisplaySettingsA(nullptr, i, &mode); ++i) {
            if (mode.dmBitsPerPel == 32)
                modes.push_back({mode.dmPelsWidth, mode.dmPelsHeight, mode.dmDisplayFrequency});
        }
#else
        const int count = SDL_GetNumDisplayModes(0);
        for (int index = 0; index < count; ++index) {
            SDL_DisplayMode mode{};
            if (SDL_GetDisplayMode(0, index, &mode) == 0 && mode.w > 0 && mode.h > 0)
                modes.push_back({static_cast<unsigned>(mode.w), static_cast<unsigned>(mode.h),
                                 static_cast<unsigned>(std::max(mode.refresh_rate, 0))});
        }
#endif
    }
};
struct Texture;
struct Buffer;
struct Surface;
struct MaterialUniforms;
struct MaterialPassState;
struct MaterialInstance;
struct ShaderInputPlan {
    std::span<const assets::VertexInput> inputs;
    // Declarations have at most 32 attributes. Keep indices, not borrowed
    // pointers into the device's reallocatable attribute/semantic vectors.
    std::array<unsigned char,32> sources{};
    std::uint64_t revision = 0;
    bool valid = false;
    explicit ShaderInputPlan(std::span<const assets::VertexInput> value) : inputs(value) {}
};
using MaterialParameterIndices = std::unordered_map<std::string_view,std::size_t>;
struct NativeDevice : Object {
    std::shared_ptr<gpu::Device> gpu;
    void* window = nullptr;
    gpu::Extent presentationSize{};
    bool vsync = true;
    ScreenMode screenMode = ScreenMode::Windowed;
    gpu::Surface colour{}, depth{};
    gpu::PipelineState pipeline{};
    std::array<gpu::SamplerDesc, 32> samplers{};
    std::array<std::uint64_t, 32> samplerVersions{};
    std::uint64_t effectStateRevision = 0;
    bool pipelineForwarded = false;
    std::uint64_t pipelineInputEpoch=1, pipelineInputGeneration=1;
    bool pipelineInputOrderValid=true;
    void PipelineInputAssigned() {
        if (++pipelineInputEpoch==0) pipelineInputOrderValid=false;
    }
    void PipelineInputInvalidated() {
        if (++pipelineInputGeneration==0) pipelineInputOrderValid=false;
    }
    // The initial PipelineState has finite defaults. SetPipeline refreshes this
    // property whenever it replaces the CPU copy, including material restoration.
    bool pipelineHasNoNaNs = true;
    std::array<bool,32> samplersForwarded{};
    std::array<SceneTransform, 3> matrices;
    std::array<SceneTransform, 8> textureMatrices;
    SurfaceLighting material{};
    std::array<SceneLight, 8> lights{};
    std::array<bool, 8> lightEnabled{};
    std::array<Texture*, 32> textures{};
    std::array<Buffer*, 16> streams{};
    std::array<unsigned,16> streamOffsets{}, streamStrides{};
    Buffer* indices = nullptr;
    Surface* colourOwner = nullptr;
    Surface* depthOwner = nullptr;
    std::array<std::vector<float>, 2> uniformValues;
    MaterialPassState* activePass = nullptr;
    std::array<std::array<MaterialUniforms*,2>,3> immediateUniforms{};
    std::list<MaterialInstance*> materials;
    // Catalog descriptions and parameter names are immutable throughout the device lifetime.
    std::unordered_map<const assets::MaterialDesc*,MaterialParameterIndices> parameterIndices;
    std::array<std::uint64_t, 2> uniformSources{};
    std::array<std::uint64_t, 2> uniformGenerations{};
    std::uint64_t nextUniformSource = 1;
    std::array<bool, 2> uniformsForwarded{};
    std::uint64_t sceneRevision = 0;
    std::array<std::uint64_t,3> matrixSceneChanges{};
    std::uint64_t fullSceneChange = 0;
    bool sceneStampOrderValid = true;
    void ChangedScene(unsigned matrix = 3) {
        const auto revision = ++sceneRevision;
        // Once ordering wraps, retain the original full replay behavior.
        if (!revision) sceneStampOrderValid = false;
        if (matrix < matrixSceneChanges.size()) matrixSceneChanges[matrix] = revision;
        else fullSceneChange = revision;
    }
    unsigned textureFactor = 0, ambientColour = 0;
    bool lighting = true, vertexColour = true, specular = false;
    std::array<unsigned, 8> textureCoordinates{0,1,2,3,4,5,6,7};
    std::array<unsigned, 8> textureProjection{};
    std::vector<gpu::VertexAttribute> attributes, drawAttributes;
    std::uint64_t attributesRevision = 0, mappedAttributesRevision = 0;
    std::uint32_t cachedDeclarationIdentity = 0;
    SurfaceVertexLayout cachedLayout{};
    std::uint64_t cachedLayoutRevision = 0;
    bool cachedLayoutValid = false;
    gpu::Shader* mappedVertex = nullptr;
    bool mappedAttributesValid = false;
    // Vulkan resource/stream/uniform operations preserve layout state; OpenGL
    // stream/uniform failures can invalidate it. Mapping validity and delivery
    // are separate, and delivery does not certify GPU draw success.
    const bool cacheMappedLayout = ConfiguredRenderBackend() == RenderBackend::Vulkan;
    bool mappedLayoutForwarded = false;
    void ForwardVertexLayout(std::span<const gpu::VertexAttribute> layout, bool mapped = false) {
        mappedLayoutForwarded = false;
        gpu->SetVertexLayout(layout);
        // Cache ordinary layouts only; preserve the large-payload fallback.
        mappedLayoutForwarded = cacheMappedLayout && mapped && layout.size() <= 16;
    }
    std::vector<std::pair<unsigned, unsigned>> semantics;
    gpu::Viewport viewport{0, 0, 1, 1, 0, 1};
    bool transformed = false;
    std::unique_ptr<gpu::Image> gammaScene;
    bool xboxGammaReady = false;
    bool isolatedXboxPresentation = false;
    std::unique_ptr<gpu::Image> automaticDepth;
    std::unique_ptr<gpu::Image> multisampleBackBuffer;
    gpu::Format backBufferFormat = gpu::Format::BGRA8;
    gpu::Surface BackBuffer() {
        return multisampleBackBuffer ? gpu::Surface{multisampleBackBuffer.get()} : gpu->BackBuffer();
    }
    std::array<gpu::Shader*, 2> shaders{};
    std::array<std::vector<std::unique_ptr<gpu::Shader>>,3> shaderCache;
    std::array<bool,3> profileReady{};
    GraphicsProfile activeProfile = GraphicsProfile::PC;
    GraphicsProfile pendingProfile = GraphicsProfile::PC;
    GraphicsProfile failedProfile = GraphicsProfile::PC;
    bool profilePending = false, profileFailed = false, inFrame = false, imagePassActive = false;
    ProfilePreparationCallback profilePreparationCallback = nullptr;
    ProfileCommitCallback profileCommitCallback = nullptr;
    bool profileCallbackActive = false;
    ProfileLifecycleCallback profileLifecycleCallback = nullptr;
    void* profileLifecyclePayload = nullptr;
    bool profileLifecycleNotifying = false;
    std::map<const gpu::Shader*, ShaderInputPlan> shaderInputs;
    std::map<const gpu::Shader*, unsigned> reportedMissingInputs;
    std::unique_ptr<gpu::Buffer> upBuffer;
    std::unique_ptr<gpu::Buffer> quadIndices;
    std::vector<std::byte> quadUpload;
    void RegisterShaderInputs(const gpu::Shader* shader, std::span<const assets::VertexInput> inputs) {
        // A recreated shader may reuse an address from an older cache bank.
        shaderInputs.insert_or_assign(shader,ShaderInputPlan{inputs});
        if (mappedVertex == shader) mappedAttributesValid = false;
    }
    void ChangedAttributes() {
        cachedDeclarationIdentity = 0;
        if (++attributesRevision == 0) {
            mappedAttributesValid = false;
            for (auto& [shader,plan] : shaderInputs) plan.valid = false;
        }
    }
    unsigned long long statisticsStarted = GetTickCount64();
    unsigned long long presentedFrames = 0, drawCalls = 0, failedDraws = 0, failedPresents = 0;
    unsigned long long pipelineChecks = 0, pipelineSkips = 0;
    unsigned long long textureChecks = 0, textureSkips = 0;
    // perf_capture is loaded at process startup and has no runtime setter.
    const bool uniformCaptureEnabled = PerfCaptureEnabled();
    struct UniformStatistics {
        unsigned long long calls = 0, domainsFastHits = 0, domainsFastMisses = 0;
        unsigned long long sourceRevisionScans = 0, updatedSources = 0, copiedComponents = 0;
        unsigned long long denseMatrixSources = 0, denseMatrixTransposeSources = 0;
        unsigned long long sceneComponents = 0, sourceGenerationHits = 0;
        unsigned long long sceneRequestedComponents = 0, sceneSelectiveReplays = 0;
        // UploadUniforms includes material-state restoration as well as BindUniforms.
        unsigned long long uploadChecks = 0, gpuSetUniforms = 0, uploadBytes = 0;
        unsigned long long domainsInvalid = 0, domainsIncomplete = 0, controlWordReplays = 0;
    } uniformStatistics;
    ~NativeDevice();
    NativeDevice() : Object(Kind::Device) {
        for (auto& matrix : matrices)
            for (unsigned index=0;index<matrix.size();++index) matrix[index] = index%5==0 ? 1.f : 0.f;
        for (auto& matrix : textureMatrices)
            for (unsigned index=0;index<matrix.size();++index) matrix[index] = index%5==0 ? 1.f : 0.f;
        for (auto& sampler : samplers) {
            sampler.magFilter = gpu::Filter::Nearest;
            sampler.minFilter = gpu::Filter::Nearest;
        }
    }
};
struct NativeOcclusionQuery : Object {
    NativeDevice* device;
    std::unique_ptr<gpu::OcclusionQuery> query;
    NativeOcclusionQuery(NativeDevice* d,std::unique_ptr<gpu::OcclusionQuery> q)
        :Object(Kind::OcclusionQuery),device(d),query(std::move(q)) { Retain(d); }
    ~NativeOcclusionQuery() override { query.reset();Release(device); }
};
struct Texture : Object {
    NativeDevice* device;
    std::shared_ptr<gpu::Device> context;
    std::unique_ptr<gpu::Image> image;
    gpu::Format format;
    std::vector<std::vector<std::byte>> cpu;
    std::vector<bool> valid;
    std::vector<MapAccess> volumeAccess;
    Texture(NativeDevice* d, std::unique_ptr<gpu::Image> i, gpu::Format f)
        : Object(Kind::Texture), device(d), context(d->gpu), image(std::move(i)), format(f) {
        cpu.resize(image->desc.levels * image->desc.layers);
        valid.resize(cpu.size(), false);
        if (image->desc.depth > 1) volumeAccess.resize(image->desc.levels,MapAccess::Read);
    }
    ~Texture() = default;
};

struct Surface : Object {
    NativeDevice* device;
    std::shared_ptr<gpu::Device> context;
    Texture* texture;
    gpu::Surface gpu;
    gpu::Format format;
    Surface(NativeDevice* d, Texture* t, gpu::Surface s, gpu::Format f)
        : Object(Kind::Surface), device(d), context(d->gpu), texture(t), gpu(s), format(f) {
        Retain(t);
    }
    ~Surface() { Release(texture); }
};
struct Buffer : Object {
    NativeDevice* device;
    std::shared_ptr<gpu::Device> context;
    std::unique_ptr<gpu::Buffer> gpu;
    std::vector<std::byte> data;
    bool wide = false, readOnly = false;
    unsigned offset = 0, length = 0;
    Buffer(NativeDevice* d, unsigned n)
        : Object(Kind::Buffer), device(d), context(d->gpu), gpu(d->gpu->CreateBuffer(n)), data(n) {}
    ~Buffer() = default;
};
struct Declaration : Object {
    static std::uint32_t NextIdentity() {
        static std::atomic<std::uint32_t> sequence{0};
        auto previous = sequence.load(std::memory_order_relaxed);
        const auto exhausted = std::numeric_limits<std::uint32_t>::max();
        // Never reuse an identity, even after destruction or counter exhaustion.
        while (previous != exhausted) {
            if (sequence.compare_exchange_weak(previous, previous + 1,
                    std::memory_order_relaxed, std::memory_order_relaxed)) return previous + 1;
        }
        return 0;
    }
    const std::uint32_t identity = NextIdentity();
    std::vector<gpu::VertexAttribute> attributes;
    std::vector<std::pair<unsigned, unsigned>> semantics;
    Declaration() : Object(Kind::Declaration) {}
};
bool SameAttributes(std::span<const gpu::VertexAttribute> a,
                    std::span<const gpu::VertexAttribute> b) {
    return a.size() == b.size() && std::equal(a.begin(), a.end(), b.begin(),
        [](const gpu::VertexAttribute& x, const gpu::VertexAttribute& y) {
            return x.stream == y.stream && x.offset == y.offset && x.location == y.location &&
                   x.components == y.components && x.type == y.type &&
                   x.normalized == y.normalized && x.bgra == y.bgra;
        });
}
struct ParameterRevisionDomain {
    static constexpr std::uint32_t invalid = std::numeric_limits<std::uint32_t>::max();
    std::atomic<std::uint32_t> revision{0};
    void Changed() {
        auto previous=revision.load(std::memory_order_relaxed);
        // Saturation permanently falls back to the individual source revisions.
        while(previous!=invalid && !revision.compare_exchange_weak(previous,previous+1,
                std::memory_order_relaxed,std::memory_order_relaxed)) {}
    }
};
struct ParameterValue {
    explicit ParameterValue(std::pmr::memory_resource* storage) : bytes(storage) {}
    ParameterValue(ParameterValue&& other) noexcept
        : bytes(std::move(other.bytes)),revision(other.revision),domain(other.domain),texture(other.texture) {
        other.texture=nullptr;
    }
    ParameterValue(const ParameterValue&)=delete;
    std::pmr::vector<std::byte> bytes;
    std::uint64_t revision = 0;
    ParameterRevisionDomain* domain = nullptr;
    Texture* texture = nullptr;
    void Changed() {
        ++revision;
        if(domain)domain->Changed();
    }
    ~ParameterValue() { Release(texture); }
};
struct MaterialInstance;
struct MaterialParameterState {
    const assets::ParameterDesc* description;
    ParameterValue* value;
    MaterialInstance* owner = nullptr;
    GraphicsProfile profile = GraphicsProfile::PC;
    std::array<MaterialParameterState*,3> profileTargets{};
};
struct MaterialParameterBank {
    // All unshared parameter handles and uniform storage live until the bank
    // is destroyed. Shared values may outlive this instance and use the heap.
    std::pmr::monotonic_buffer_resource localStorage;
    std::vector<ParameterValue> localValues;
    ParameterRevisionDomain domain;
    MaterialParameterState* drawAmbient = nullptr;
    MaterialDrawParameters drawParameters;
    MaterialFrontendParameters frontendParameters;
    MaterialShadowParameters shadowParameters;
    XboxMaterialParameters xboxParameters;
    GrassMaterialHandles grassHandles;
    const assets::MaterialDesc* description = nullptr;
    std::vector<MaterialParameterState> parameters;
    const MaterialParameterIndices* indices = nullptr;
    MaterialParameterState* Find(std::string_view name) {
        if (!indices) return nullptr;
        const auto found = indices->find(name);
        return found == indices->end() ? nullptr : &parameters[found->second];
    }
};
struct SharedParameters : Object {
    std::array<ParameterRevisionDomain,3> domains;
    std::array<std::map<std::string_view, ParameterValue, std::less<>>,3> values;
    SharedParameters() : Object(Kind::SharedParameters) {}
};
enum class SceneInput {
    None, World, View, Projection, Viewport, MaterialDiffuse, MaterialAmbient,
    MaterialSpecular, MaterialEmissive, MaterialPower, AmbientColour, TextureFactor,
    LightPosition, LightDirection, LightDiffuse, LightAmbient, LightSpecular,
    LightAttenuation, LightCone, LightType, LightEnabled, TextureTransform,
    Transformed, Lighting, VertexColour, PointSize, TextureCoordinate, TextureTransformMode, TexturePresent
};
struct BoundUniform {
    const MaterialParameterState* parameter = nullptr;
    const std::byte* sceneSource = nullptr;
    SceneInput scene = SceneInput::None;
    unsigned sceneIndex = 0;
    unsigned source = 0, destination = 0;
    assets::ScalarKind kind = assets::ScalarKind::Float;
    unsigned defaultValue = 0;
};
struct UniformSource {
    // A 64-byte source has only indices 0..15. These private plan tags cannot
    // collide with an admitted scalar copy from such a source.
    static constexpr unsigned denseMatrix = ~0u;
    static constexpr unsigned transposedMatrix = denseMatrix - 1u;
    struct Copy {
        unsigned source, destination;
        assets::ScalarKind kind;
    };
    const ParameterValue* value;
    std::uint64_t revision = ~std::uint64_t{0};
    std::vector<Copy> copies;
    explicit UniformSource(const ParameterValue* source) : value(source) {}
};
struct MaterialUniforms {
    struct DomainSnapshot {
        const ParameterRevisionDomain* domain = nullptr;
        std::uint32_t revision = 0;
    };
    std::vector<float> values;
    std::vector<UniformSource> sources;
    std::array<DomainSnapshot,2> domains{};
    unsigned domainCount = 0;
    bool domainsComplete = true, domainsValid = false;
    std::vector<BoundUniform> scene;
    std::vector<unsigned> sceneSelectiveIndices;
    std::uint64_t sceneRevision = ~std::uint64_t{0};
    // World, view, projection, always-replayed light cones, other scene inputs.
    std::array<unsigned,5> sceneComponents{};
    bool selectiveScene = false;
    std::uint64_t serial = 0;
    std::uint64_t generation = 0;
#if defined(__x86_64__)
    NativeFpMode controlWord{};
#else
    unsigned short controlWord = 0;
#endif
    bool initialized = false;
};
struct BoundScalar {
    const std::byte* source = nullptr;
    unsigned value = 0;
};
struct BoundTexture {
    struct SamplerProperty { gpu::SamplerProperty property; BoundScalar source; };
    struct SamplerRange { unsigned offset, size; };
    unsigned slot;
    const ParameterValue* value;
    bool sampler;
    const ParameterValue* texture = nullptr;
    std::vector<SamplerProperty> properties;
    gpu::SamplerDesc constantSampler{};
    std::vector<SamplerRange> constantRanges{};
    bool constantProperties = false;
};
struct MaterialPassState {
    const assets::PassDesc* description;
    GraphicsProfile boundProfile = GraphicsProfile::PC;
    std::array<std::array<MaterialUniforms,2>,3> uniforms;
    std::array<std::vector<BoundTexture>,3> shaderTextures;
    std::array<bool,3> profilesPrepared{};
    struct PipelineOverride { gpu::PipelineProperty property; BoundScalar source; };
    struct SamplerOverride { unsigned slot; gpu::SamplerProperty property; BoundScalar source; };
    struct SceneOverride {
        BoundScalar source;
        std::byte* word = nullptr;
        bool* boolean = nullptr;
    };
    std::vector<PipelineOverride> pipeline;
    struct PipelineInputCache {
        struct DynamicInput { std::size_t index; const std::byte* source; };
        std::vector<unsigned> words;
        std::vector<DynamicInput> dynamic;
        const NativeDevice* owner=nullptr;
        std::uint64_t epoch=0, generation=0, serial=0;
        GraphicsProfile profile=GraphicsProfile::PC, bindingProfile=GraphicsProfile::PC;
        bool integerOnly=false, valid=false;
    } pipelineInputCache;
    std::vector<SamplerOverride> samplers;
    std::vector<SceneOverride> scene;
    std::vector<BoundTexture> textures;
    explicit MaterialPassState(const assets::PassDesc* desc) : description(desc) {}
};
struct MaterialTechniqueState {
    enum SceneOwnership : unsigned char {
        OwnTextureFactor = 1u << 0, OwnAmbientColour = 1u << 1,
        OwnLighting = 1u << 2, OwnVertexColour = 1u << 3,
        OwnSpecularEnabled = 1u << 4
    };
    NativeDevice* device;
    MaterialInstance* material;
    const assets::TechniqueDesc* description;
    std::array<std::vector<MaterialPassState>,3> passes;
    std::array<std::array<bool, gpu::PipelineWordCount>,3> ownedPipeline{};
    std::array<unsigned char,3> ownedScene{};
    std::array<bool,3> profilesPrepared{};
    MaterialTechniqueState(NativeDevice* owner, const assets::TechniqueDesc* desc,
                           MaterialInstance* owningMaterial = nullptr)
        : device(owner), material(owningMaterial), description(desc) {}
    auto& Passes(GraphicsProfile profile) { return passes[static_cast<unsigned>(profile)]; }
    const auto& Passes(GraphicsProfile profile) const { return passes[static_cast<unsigned>(profile)]; }
    const auto& OwnedPipeline(GraphicsProfile profile) const {
        return ownedPipeline[static_cast<unsigned>(profile)];
    }
};
struct MaterialInstance : Object {
    NativeDevice* device;
    std::list<MaterialInstance*>::iterator registration;
    SharedParameters* shared;
    const assets::MaterialDesc* description;
    bool profileExclusive = false;
    bool isolatedNativeProfile = false;
    bool xboxTreatmentGraph = false;
    GraphicsProfile restrictedProfile = GraphicsProfile::PC;
    bool retainsDevice;
    bool deferredTechniques = false;
    std::array<MaterialParameterBank,3> parameterBanks;
    std::vector<MaterialTechniqueState> techniques;
    MaterialTechniqueState* technique = nullptr;
    std::unique_ptr<MaterialTechniqueState> preparedShadow;
    std::unique_ptr<MaterialTechniqueState> preparedMirror;
    MaterialTechniqueState* profileTechnique = nullptr;
    MaterialTechniqueState* drawTechnique = nullptr;
    MaterialPassState* pass = nullptr;
    unsigned flags = 0;
    gpu::PipelineState savedPipeline{};
    std::array<gpu::SamplerDesc, 32> savedSamplers{};
    std::array<Texture*, 32> savedTextures{};
    std::array<gpu::Shader*, 2> savedShaders{};
    MaterialPassState* savedActivePass = nullptr;
    std::array<std::vector<float>, 2> savedUniforms;
    std::vector<gpu::VertexAttribute> savedAttributes;
    std::vector<std::pair<unsigned, unsigned>> savedSemantics;
    bool savedTransformed = false;
    std::array<SceneTransform, 3> savedMatrices;
    std::array<SceneTransform, 8> savedTextureMatrices;
    SurfaceLighting savedMaterial{};
    std::array<SceneLight, 8> savedLights{};
    std::array<bool, 8> savedLightEnabled{};
    unsigned savedTextureFactor = 0, savedAmbientColour = 0;
    bool savedLighting = true, savedVertexColour = true, savedSpecular = false;
    std::array<unsigned, 8> savedTextureCoordinates{}, savedTextureProjection{};
    MaterialInstance(NativeDevice* d, SharedParameters* s, const assets::MaterialDesc* desc,
                     bool retainDevice = true)
        : Object(Kind::Material), device(d), shared(s), description(desc), retainsDevice(retainDevice) {
        registration=d->materials.insert(d->materials.end(),this);
        if (retainsDevice) Retain(d);
        Retain(s);
    }
    ~MaterialInstance() {
        device->materials.erase(registration);
        for (auto* texture : savedTextures) Release(texture);
        Release(shared);
        if (retainsDevice) Release(device);
    }
};
NativeDevice::~NativeDevice() {
    if (profileLifecycleCallback) {
        // The owner releases its resources while the GPU and command queue are
        // still alive. Their existing destruction ordering completes prior uses.
        const auto callback=profileLifecycleCallback;
        auto* payload=profileLifecyclePayload;
        profileLifecycleCallback=nullptr;
        profileLifecyclePayload=nullptr;
        profileLifecycleNotifying=true;
        inFrame=imagePassActive=false;
        activePass=nullptr;
        WithRuntimeCleanup([&] { callback(payload,true); }, [&] { profileLifecycleNotifying=false; });
        if (std::any_of(materials.begin(),materials.end(),[](const auto* material) { return material->profileExclusive; }))
            LogError("Profile owner retained exclusive materials after device cleanup");
    }
    for (const auto& bank : immediateUniforms)
        for (auto* uniforms : bank) delete uniforms;
    for (auto* t : textures) Release(t);
    for (auto* b : streams) Release(b);
    Release(indices);
    Release(colourOwner);
    Release(depthOwner);
}
unsigned Word(std::span<const std::byte> bytes, unsigned component = 0) {
    unsigned value = 0;
    if (component < bytes.size() / sizeof(value))
        std::memcpy(&value, bytes.data() + component * sizeof(value), sizeof(value));
    return value;
}
float Float(unsigned value) { return std::bit_cast<float>(value); }
#if defined(__x86_64__)
NativeFpMode ControlWord() { return NativeFpMode::Capture().WithoutStatus(); }
#else
unsigned short ControlWord() {
    unsigned short word;
    asm volatile("fnstcw %0" : "=m"(word) : : "memory");
    return word;
}
#endif
unsigned Pitch(gpu::Format f, unsigned w) {
    switch (f) {
        case gpu::Format::BC1:
            return std::max((w + 3) / 4, 1u) * 8;
        case gpu::Format::BC2:
        case gpu::Format::BC3:
            return std::max((w + 3) / 4, 1u) * 16;
        case gpu::Format::A8:
        case gpu::Format::L8:
            return w;
        case gpu::Format::RGB565:
        case gpu::Format::ARGB1555:
        case gpu::Format::ARGB4444:
        case gpu::Format::Depth16:
            return w * 2;
        case gpu::Format::RGBA16F:
            return w * 8;
        case gpu::Format::RGBA32F:
            return w * 16;
        default:
            return w * 4;
    }
}
unsigned Rows(gpu::Format f, unsigned h) {
    return f == gpu::Format::BC1 || f == gpu::Format::BC2 || f == gpu::Format::BC3
               ? std::max((h + 3) / 4, 1u)
               : h;
}
long AllocateImage(NativeDevice* device, gpu::ImageDesc description, void** out, bool surface) {
    if (!out) return Invalid;
    *out = nullptr;
    if (!device || !description.size.width || !description.size.height || !description.depth ||
        (description.depth > 1 && (description.layers != 1 || surface)) ||
        (description.layers != 1 && description.layers != 6)) return Invalid;
    if (!description.levels) {
        description.levels = 1;
        for (unsigned size=std::max({description.size.width,description.size.height,description.depth});size>1;size>>=1)
            ++description.levels;
    }
    auto image = device->gpu->CreateImage(description);
    if (!image) return Failed;
    auto* texture = new Texture(device,std::move(image),description.format);
    if (surface) {
        *out = new Surface(device,texture,{texture->image.get()},description.format);
        Release(texture);
    } else *out=texture;
    return 0;
}
long Describe(gpu::Surface surface, ImageInfo* out) {
    if (!out || !surface.image) return Invalid;
    *out = {{std::max(surface.image->desc.size.width >> surface.level,1u),
             std::max(surface.image->desc.size.height >> surface.level,1u)},surface.image->desc.format};
    return 0;
}
bool VolumeLayout(Texture* texture, unsigned level, VolumeImageMapping& layout) {
    if (!texture || level >= texture->image->desc.levels || texture->image->desc.layers != 1) return false;
    const auto& desc=texture->image->desc;
    layout.rowPitch=Pitch(desc.format,std::max(desc.size.width>>level,1u));
    const auto rows=Rows(desc.format,std::max(desc.size.height>>level,1u));
    const std::uint64_t slice=std::uint64_t(layout.rowPitch)*rows;
    layout.depth=std::max(desc.depth>>level,1u);
    if (slice > std::numeric_limits<unsigned>::max() ||
        slice > std::numeric_limits<std::size_t>::max()/layout.depth) return false;
    layout.slicePitch=static_cast<unsigned>(slice);
    return true;
}
long MapImage(Texture* texture, unsigned face, unsigned level, void* out, MapAccess access) {
    if (!texture || !out || texture->image->desc.depth > 1 || face>=texture->image->desc.layers || level>=texture->image->desc.levels) return Invalid;
    const auto& desc = texture->image->desc;
    const auto width = std::max(desc.size.width>>level,1u),height=std::max(desc.size.height>>level,1u);
    const auto pitch = Pitch(desc.format,width),index=face*desc.levels+level;
    auto& data = texture->cpu[index];
    data.resize(pitch*Rows(desc.format,height));
    if (access != MapAccess::Write && !texture->valid[index]) {
        if (!texture->context->Readback({texture->image.get(),level,face},data.data(),pitch)) return Failed;
        texture->valid[index] = true;
    }
    *static_cast<ImageMapping*>(out) = {pitch,data.data()};
    return 0;
}
long Unlock(Texture* t, unsigned face, unsigned level) {
    if (!t || t->image->desc.depth > 1 || face >= t->image->desc.layers || level >= t->image->desc.levels) return Invalid;
    unsigned i = face * t->image->desc.levels + level;
    if (t->cpu[i].empty()) return Invalid;
    t->valid[i] = true;
    const bool uploaded = t->context->Upload(
        *t->image, level, face, t->cpu[i].data(),
        Pitch(t->image->desc.format, std::max(t->image->desc.size.width >> level, 1u)));
    if (uploaded) textureUploadBytes.fetch_add(t->cpu[i].size(), std::memory_order_relaxed);
    return uploaded ? 0 : Failed;
}
void Caps(DeviceFeatures* features) {
    *features = {};
    features->maxAnisotropy = ConfiguredRenderBackend() == RenderBackend::Vulkan
        ? gpu::QueryVulkanMaxAnisotropy() : 1;
    features->minAnisotropy = features->magAnisotropy = features->maxAnisotropy > 1;
}
unsigned SampleMask(gpu::Format format) {
    if (format != gpu::Format::BGRA8 && format != gpu::Format::Depth24Stencil8) return 1;
    if (ConfiguredRenderBackend() == RenderBackend::Vulkan) {
        const auto capabilities = gpu::QueryVulkanCapabilities();
        return capabilities.colorSampleCounts & capabilities.depthSampleCounts & 0x1fu;
    }
    const auto capabilities = gpu::QueryOpenGLCapabilities();
    return capabilities.colorSampleCounts & capabilities.depthSampleCounts & 0x1fu;
}
bool ValidSamples(const Presentation& presentation) {
    const auto count = presentation.samples;
    return count && count <= 16 && !(count & (count-1)) && (SampleMask(presentation.colourFormat) & count) &&
        (!presentation.depthEnabled || (SampleMask(presentation.depthFormat) & count));
}
bool PrepareBackBuffer(NativeDevice* device, const Presentation& presentation) {
    device->multisampleBackBuffer.reset();
    device->backBufferFormat = presentation.colourFormat;
    if (presentation.samples > 1) {
        device->multisampleBackBuffer = device->gpu->CreateImage({{presentation.width,presentation.height},
            presentation.colourFormat,1,1,presentation.samples,true,presentation.opaqueAlpha});
        if (!device->multisampleBackBuffer) return false;
    }
    device->colour = device->BackBuffer();
    LogInfo("Native backbuffer: %ux%u, samples=%u",presentation.width,presentation.height,presentation.samples);
    return device->colour.image != nullptr;
}
bool PrepareDepth(NativeDevice* device, const Presentation& presentation) {
    device->automaticDepth.reset();
    device->depth = {};
    if (!presentation.depthEnabled) return true;
    device->automaticDepth = device->gpu->CreateImage({{presentation.width,presentation.height},
        presentation.depthFormat,1,1,presentation.samples,true});
    if (!device->automaticDepth) return false;
    device->depth = {device->automaticDepth.get()};
    return true;
}
// The legacy startup retries requests but continues if every request fails.
// Stop before game code can consume null native devices, resources or effects.
[[noreturn]] void StopInitialization(void* window, const char* stage) {
    LogError("рендер %s: %s; запуск остановлен", BackendName(), stage);
#ifdef _WIN32
    MessageBoxA(static_cast<HWND>(window),
                "The selected renderer could not initialize. Check rockport.log "
                "for the failed loader, Vulkan/OpenGL operation, or device requirement.",
                "Rockport renderer initialization failed", MB_OK | MB_ICONERROR);
    LogShutdown();
    ExitProcess(EXIT_FAILURE);
#else
    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Rockport renderer initialization failed",
                            stage, static_cast<SDL_Window*>(window));
    LogShutdown();
    std::exit(EXIT_FAILURE);
#endif
}
}  // namespace

void* CreateApi() { return new Api; }
unsigned ReleaseObject(void* o) { return Release(static_cast<Object*>(o)); }
long CreateDevice(void*, unsigned adapter, const Presentation& presentation, void** out) {
    if (adapter || !out || !ValidSamples(presentation)) return Invalid;
    *out = nullptr;
    auto* device = new NativeDevice;
    device->gpu = device->cacheMappedLayout
        ? gpu::CreateThreadedDevice(gpu::CreateVulkanDevice(), true) : gpu::CreateOpenGLDevice();
    if (!device->gpu || !device->gpu->Initialize(presentation.window,
            {presentation.width,presentation.height},presentation.vsync)) {
        delete device;
        StopInitialization(presentation.window,"GPU device initialization failed");
    }
    if (!PrepareBackBuffer(device,presentation) || !PrepareDepth(device,presentation)) {
        delete device;
        StopInitialization(presentation.window,"GPU framebuffer creation failed");
    }
    device->viewport = {0,0,presentation.width,presentation.height,0,1};
    device->gpu->SetViewport(device->viewport);
    device->gpu->SetPipelineState(device->pipeline);
    device->pipelineForwarded = true;
    device->gpu->SetTarget(device->colour,device->depth);
    device->window = presentation.window;
    device->presentationSize = {presentation.width,presentation.height};
    device->vsync = presentation.vsync;
    device->screenMode = ConfiguredScreenMode();
    *out = device;
    return 0;
}
long ResetDevice(void* context, const Presentation& presentation) {
    auto* device = static_cast<NativeDevice*>(context);
    if (!device || !ValidSamples(presentation)) return Invalid;
    device->mappedLayoutForwarded = false;
    if (device->profileLifecycleCallback) {
        if (device->inFrame || device->activePass || device->imagePassActive || device->profileLifecycleNotifying)
            return Invalid;
        device->profileLifecycleNotifying=true;
        WithRuntimeCleanup([&] { device->profileLifecycleCallback(device->profileLifecyclePayload,false); },
                           [&] { device->profileLifecycleNotifying=false; });
    }
    ++device->effectStateRevision;
    device->PipelineInputInvalidated();
    device->pipelineForwarded = false;
    device->uniformsForwarded.fill(false);
    device->uniformSources.fill(0);
    device->samplersForwarded.fill(false);
    device->ChangedScene();
    if (!device->gpu->Resize({presentation.width,presentation.height},presentation.vsync)) return Failed;
    Release(device->colourOwner); device->colourOwner=nullptr;
    Release(device->depthOwner); device->depthOwner=nullptr;
    if (!PrepareBackBuffer(device,presentation) || !PrepareDepth(device,presentation)) return Failed;
    device->viewport = {0,0,presentation.width,presentation.height,0,1};
    device->gpu->SetViewport(device->viewport);
    device->gpu->SetTarget(device->colour,device->depth);
    device->presentationSize = {presentation.width,presentation.height};
    device->vsync = presentation.vsync;
    device->screenMode = ConfiguredScreenMode();
    return 0;
}
void SetPerfPass(void* d, perf::Pass pass) {
    if (!PerfCaptureEnabled()) return;
    auto* device = static_cast<NativeDevice*>(d);
    if (!device || !device->gpu) return;
    auto frame = perf::CurrentFrame();
    frame.profile = static_cast<unsigned>(device->activeProfile);
    device->gpu->SetPerfContext(frame, pass);
}
long BeginFrame(void* d) {
    auto* device=static_cast<NativeDevice*>(d);
    if (!device || device->inFrame || device->activePass || device->imagePassActive ||
        device->profileCallbackActive) return Invalid;
    device->isolatedXboxPresentation = false;
    device->mappedLayoutForwarded = false;
    const auto requested = ConfiguredGraphicsProfile();
    const auto rejectProfile = [&](GraphicsProfile profile) {
        LogWarn("Graphics profile %u preparation failed; keeping profile %u",
            static_cast<unsigned>(profile),static_cast<unsigned>(device->activeProfile));
        device->profilePending = false;
        device->failedProfile = profile;
        device->profileFailed = true;
        if (!SaveGraphicsProfile(device->activeProfile))
            LogWarn("Graphics profile request failed; cannot restore saved selection");
    };
    if (requested == device->activeProfile) {
        device->profileFailed = false;
        device->profilePending = false;
    }
    if (requested != device->activeProfile &&
        (!device->profileFailed || requested != device->failedProfile)) {
        if (RequestGraphicsProfile(d,requested) < 0) {
            rejectProfile(requested);
        }
    }
    if (device->screenMode != ConfiguredScreenMode() || device->vsync != VSyncEnabled()) {
        // A window-mode change preserves the rendering resolution, MSAA and all
        // game targets. Only the native presentation surface needs rebuilding.
        const auto previousMode = device->screenMode;
        const bool previousVSync = device->vsync;
        const bool backBufferBound = device->colour.image == device->gpu->BackBuffer().image;
        const auto size = device->presentationSize;
        if (!window::ApplyScreenMode(device->window, size.width, size.height)) return Failed;
        if (!device->gpu->Resize(size, VSyncEnabled())) {
            LogError("Presentation resize failed; restoring screen mode");
            if (!SaveScreenMode(previousMode) ||
                !SaveVSync(previousVSync) ||
                !window::ApplyScreenMode(device->window, size.width, size.height) ||
                !device->gpu->Resize(size, device->vsync)) return Failed;
        }
        if (backBufferBound) device->colour = device->BackBuffer();
        device->gpu->SetTarget(device->colour, device->depth);
        device->gpu->SetViewport(device->viewport);
        ++device->effectStateRevision;
        device->PipelineInputInvalidated();
        device->pipelineForwarded = false;
        device->samplersForwarded.fill(false);
        device->screenMode = ConfiguredScreenMode();
        device->vsync = VSyncEnabled();
    }
    if (device->profilePending && !device->activePass) {
        bool committed = true;
        if (device->profileCommitCallback) {
            device->profileCallbackActive = true;
            WithRuntimeCleanup([&] { committed = device->profileCommitCallback(d,device->pendingProfile); },
                               [&] { device->profileCallbackActive = false; });
        }
        if (!committed) rejectProfile(device->pendingProfile);
    }
    if (device->profilePending && !device->activePass) {
        const auto previous = static_cast<unsigned>(device->activeProfile);
        const auto next = static_cast<unsigned>(device->pendingProfile);
        for (auto*& shader : device->shaders) {
            const auto& old = device->shaderCache[previous];
            for (unsigned index=0;index<old.size();++index)
                if (shader && shader == old[index].get()) {
                    const auto& replacement = device->shaderCache[next];
                    shader = index < replacement.size() ? replacement[index].get() : nullptr;
                    break;
                }
        }
        device->PipelineInputInvalidated();
        device->activeProfile = device->pendingProfile;
        device->profilePending = device->profileFailed = false;
        device->mappedAttributesValid = false;
        device->uniformsForwarded.fill(false);
        device->uniformSources.fill(0);
        device->gpu->SetShaders(device->shaders[0],device->shaders[1]);
        LogInfo("Graphics profile committed: %u",next);
    }
    SetPerfPass(d, perf::Pass::Scene);
    device->inFrame = device->gpu->BeginFrame();
    return device->inFrame ? 0 : Failed;
}
namespace {
gpu::Shader* Shader(NativeDevice* device, unsigned index, gpu::Stage stage);
bool ApplyScreenCalibration(NativeDevice* d) {
    const bool console = d->activeProfile == GraphicsProfile::Xbox360 || d->isolatedXboxPresentation;
    const int gamma = ScreenGammaPercent();
    const int brightness = ScreenBrightnessPercent();
    // The neutral PC presentation needs neither a copy nor a fullscreen draw.
    if (!console && gamma == 100 && brightness == 100) return true;
    if (console && !d->xboxGammaReady) return false;
    const auto target = d->BackBuffer();
    if (!target.image) return false;
    const auto size = target.image->desc.size;
    if (!d->gammaScene || d->gammaScene->desc.size.width != size.width ||
        d->gammaScene->desc.size.height != size.height ||
        d->gammaScene->desc.format != target.image->desc.format) {
        auto desc = target.image->desc;
        desc.samples = 1; desc.levels = 1; desc.layers = 1; desc.target = true;
        d->gammaScene = d->gpu->CreateImage(desc);
    }
    auto* vertex = Shader(d,assets::GammaVertex(),gpu::Stage::Vertex);
    auto* fragment = Shader(d,assets::GammaFragment(),gpu::Stage::Fragment);
    if (!d->gammaScene || !vertex || !fragment ||
        !d->gpu->Copy(target, nullptr, {d->gammaScene.get()}, nullptr, false)) return false;
    auto& gpu = *d->gpu;
    gpu.SetTarget(target, {});
    gpu.SetViewport({0, 0, size.width, size.height, 0, 1});
    // Display calibration is a self-contained fullscreen pass.
    gpu::PipelineState gammaPipeline{};
    gammaPipeline.depth.test = gammaPipeline.depth.write = false;
    gammaPipeline.raster.cull = gpu::CullMode::None;
    gpu.SetPipelineState(gammaPipeline);
    gpu::SamplerDesc gammaSampler{};
    gammaSampler.addressU = gammaSampler.addressV = gpu::AddressMode::Clamp;
    gammaSampler.minFilter = gammaSampler.magFilter = gpu::Filter::Linear;
    gpu.SetSampler(16, gammaSampler);
    gpu.SetTexture(16, d->gammaScene.get());
    d->ForwardVertexLayout({});
    gpu.SetShaders(vertex,fragment);
    const std::array<float,4> calibration{
        100.0f / static_cast<float>(gamma),
        static_cast<float>(brightness) / 100.0f, console ? 1.0f : 0.0f, 0.0f};
    gpu.SetUniforms(gpu::Stage::Fragment,std::as_bytes(std::span(calibration)));
    const bool ok = gpu.Draw(gpu::Primitive::Triangles, 0, 3);
    if (!d->uniformValues[1].empty())
        gpu.SetUniforms(gpu::Stage::Fragment,std::as_bytes(std::span(d->uniformValues[1])));
    else d->uniformsForwarded[1] = false;
    gpu.SetShaders(d->shaders[0], d->shaders[1]);
    d->ForwardVertexLayout(d->attributes);
    gpu.SetTexture(16, d->textures[16] ? d->textures[16]->image.get() : nullptr);
    gpu.SetPipelineState(d->pipeline);
    gpu.SetSampler(16, d->samplers[16]);
    gpu.SetTarget(d->colour, d->depth);
    gpu.SetViewport(d->viewport);
    return ok;
}
}  // namespace
bool XboxGammaReady(void* device) {
    auto* d = static_cast<NativeDevice*>(device);
    return d && d->kind == Kind::Device && d->xboxGammaReady;
}
bool PrepareXboxGamma(void* device) {
    auto* d = static_cast<NativeDevice*>(device);
    if (!d || d->kind != Kind::Device || d->inFrame) return false;
    if (d->xboxGammaReady) return true;
    d->xboxGammaReady = Shader(d,assets::GammaVertex(),gpu::Stage::Vertex) &&
        Shader(d,assets::GammaFragment(),gpu::Stage::Fragment);
    return d->xboxGammaReady;
}
long EnableIsolatedXboxPresentationForFrame(void* device) {
    auto* d=static_cast<NativeDevice*>(device);
    if(!d || d->kind!=Kind::Device || !d->inFrame || d->activePass ||
       d->imagePassActive || !d->xboxGammaReady ||
       ConfiguredGraphicsProfile()!=GraphicsProfile::Xbox360) return Invalid;
    d->isolatedXboxPresentation=true;
    return 0;
}
long EndFrame(void* d) {
    auto* device = static_cast<NativeDevice*>(d);
    SetPerfPass(d, perf::Pass::Postprocess);
    if (!ApplyScreenCalibration(device)) return Failed;
    SetPerfPass(d, perf::Pass::Frontend);
    if (PerfOverlayEnabled()) {
        const auto target = device->BackBuffer();
        if (target.image) {
            perf::AllocationStats memory;
            memory.available = device->gpu->AllocationBytes(memory.images, memory.buffers);
            const auto size = target.image->desc.size;
            const auto& panel = perf::Frame(size.width, size.height, memory);
            // Bypass the facade's state cache and restore precisely what it tracks.
            device->gpu->SetTarget(target, {});
            device->gpu->SetViewport({0, 0, size.width, size.height, 0, 1});
            device->gpu->ClearRectangles({&panel.background, 1}, 1u, 0xff101820u, 1, 0);
            if (!panel.pixels.empty()) device->gpu->ClearRectangles(panel.pixels, 1u, 0xffe8f8f0u, 1, 0);
            device->gpu->SetTarget(device->colour, device->depth);
            device->gpu->SetViewport(device->viewport);
        }
    }
    device->inFrame = false;
    return device->gpu->EndFrame() ? 0 : Failed;
}
long Present(void* d) {
    auto* device = static_cast<NativeDevice*>(d);
    const bool resolved = !device->multisampleBackBuffer || device->gpu->Copy(
        device->BackBuffer(), nullptr, device->gpu->BackBuffer(), nullptr, false);
    const bool presented = resolved && device->gpu->Present();
    if (presented) ++device->presentedFrames;
    else ++device->failedPresents;
    const auto now = GetTickCount64();
    const auto elapsed = now - device->statisticsStarted;
    if (elapsed >= 5000) {
        const auto bytes = textureUploadBytes.exchange(0, std::memory_order_relaxed);
        LogInfo("native renderer %s: %.1f FPS, presented=%llu, draws=%llu, failedDraws=%llu, failedPresents=%llu, textureUploadBytes=%llu, intervalMs=%llu, pipelineChecks=%llu, pipelineSkips=%llu, textureChecks=%llu, textureSkips=%llu",
                BackendName(), 1000.0 * device->presentedFrames / elapsed,
                device->presentedFrames, device->drawCalls, device->failedDraws,
                device->failedPresents, bytes, static_cast<unsigned long long>(elapsed),
                device->pipelineChecks, device->pipelineSkips, device->textureChecks, device->textureSkips);
        if (device->uniformCaptureEnabled) {
            const auto& uniforms = device->uniformStatistics;
            LogInfo("native uniforms: intervalMs=%llu, bindCalls=%llu, domainsFastHits=%llu, domainsFastMisses=%llu, sourceRevisionScans=%llu, updatedSources=%llu, copiedComponents=%llu, sceneComponents=%llu, sceneRequestedComponents=%llu, sceneSelectiveReplays=%llu, sourceGenerationHits=%llu, uploadHelperChecks=%llu, uploadHelperGPUSetUniforms=%llu, uploadHelperBytes=%llu, domainsInvalid=%llu, domainsIncomplete=%llu, controlWordReplays=%llu, denseMatrixSources=%llu, denseMatrixTransposeSources=%llu",
                    static_cast<unsigned long long>(elapsed), uniforms.calls,
                    uniforms.domainsFastHits, uniforms.domainsFastMisses, uniforms.sourceRevisionScans,
                    uniforms.updatedSources, uniforms.copiedComponents, uniforms.sceneComponents,
                    uniforms.sceneRequestedComponents, uniforms.sceneSelectiveReplays,
                    uniforms.sourceGenerationHits, uniforms.uploadChecks, uniforms.gpuSetUniforms,
                    uniforms.uploadBytes, uniforms.domainsInvalid, uniforms.domainsIncomplete,
                    uniforms.controlWordReplays,uniforms.denseMatrixSources,uniforms.denseMatrixTransposeSources);
            device->uniformStatistics = {};
        }
        device->statisticsStarted = now;
        device->presentedFrames = device->drawCalls = device->failedDraws = device->failedPresents = 0;
        device->pipelineChecks = device->pipelineSkips = 0;
        device->textureChecks = device->textureSkips = 0;
    }
    return presented ? 0 : Failed;
}
long Clear(void* d, unsigned count, const void* rectangles, unsigned flags, unsigned colour, float depth,
           unsigned stencil) {
    if (count && !rectangles) return Invalid;
    auto& device = *static_cast<NativeDevice*>(d)->gpu;
    const bool cleared = count
        ? device.ClearRectangles({static_cast<const gpu::Rect*>(rectangles), count}, flags, colour, depth, stencil)
        : device.Clear(flags, colour, depth, stencil);
    return cleared ? 0 : Failed;
}
long ClearWords(void* d, unsigned c, const void* r, unsigned f, unsigned col, unsigned dep,
                unsigned s) {
    return Clear(d, c, r, f, col, Float(dep), s);
}
long SetRenderTarget(void* device, unsigned index, void* surface) {
    if (index) return Invalid;
    auto* d = static_cast<NativeDevice*>(device);
    Retain(static_cast<Surface*>(surface));
    Release(d->colourOwner);
    d->colourOwner = static_cast<Surface*>(surface);
    d->colour = surface ? static_cast<Surface*>(surface)->gpu : gpu::Surface{};
    d->gpu->SetTarget(d->colour, d->depth);
    if (surface) {
        // Selecting a render target resets the game viewport to its complete extent.
        const auto& desc = d->colour.image->desc;
        const gpu::Viewport viewport{0, 0, std::max(desc.size.width >> d->colour.level, 1u),
                                     std::max(desc.size.height >> d->colour.level, 1u), 0, 1};
        if (d->viewport.width != viewport.width || d->viewport.height != viewport.height)
            d->ChangedScene();
        d->viewport = viewport;
        d->gpu->SetViewport(d->viewport);
    }
    return 0;
}
long SetDepthSurface(void* device, void* surface) {
    auto* d = static_cast<NativeDevice*>(device);
    Retain(static_cast<Surface*>(surface));
    Release(d->depthOwner);
    d->depthOwner = static_cast<Surface*>(surface);
    d->depth = surface ? static_cast<Surface*>(surface)->gpu : gpu::Surface{};
    d->gpu->SetTarget(d->colour, d->depth);
    return 0;
}
long GetDepthSurface(void* device, void* out) {
    auto* d = static_cast<NativeDevice*>(device);
    if (!out) return Invalid;
    if (d->depthOwner) {
        *static_cast<void**>(out) = Retain(d->depthOwner);
        return 0;
    }
    *static_cast<void**>(out) = d->depth.image ? new Surface(d,nullptr,d->depth,d->depth.image->desc.format) : nullptr;
    return d->depth.image ? 0 : Failed;
}
long GetBackBuffer(void* device, void** out) {
    if (!out) return Invalid;
    auto* d = static_cast<NativeDevice*>(device);
    *static_cast<void**>(out) = new Surface(d, nullptr, d->BackBuffer(), d->backBufferFormat);
    return 0;
}
long SetViewport(void* d, const gpu::Viewport& viewport) {
    auto* device = static_cast<NativeDevice*>(d);
    if (device->viewport.width != viewport.width || device->viewport.height != viewport.height)
        device->ChangedScene();
    device->viewport = viewport;
    device->gpu->SetViewport(device->viewport);
    return 0;
}
long CreateImage(void* context, const gpu::ImageDesc& description, void** out) {
    return AllocateImage(static_cast<NativeDevice*>(context),description,out,false);
}
long CreateSurface(void* context, const gpu::ImageDesc& description, void** out) {
    return AllocateImage(static_cast<NativeDevice*>(context),description,out,true);
}
long CreateBuffer(void* context, unsigned bytes, bool wideIndices, void** out) {
    if (!out || !bytes) return Invalid;
    *out = nullptr;
    auto* buffer = new Buffer(static_cast<NativeDevice*>(context),bytes);
    if (!buffer->gpu) { delete buffer; return Failed; }
    buffer->wide = wideIndices;
    *out = buffer;
    return 0;
}
long MapBuffer(void* buffer, unsigned offset, unsigned n, void** out, MapAccess access) {
    auto* b = static_cast<Buffer*>(buffer);
    if (!n) n = b->data.size() - std::min<std::size_t>(offset, b->data.size());
    if (!out || offset>b->data.size() || n>b->data.size()-offset) return Invalid;
    b->offset = offset;
    b->length = n;
    b->readOnly = access == MapAccess::Read;
    *out = b->data.data() + offset;
    return 0;
}
long UnlockBuffer(void* buffer) {
    auto* b = static_cast<Buffer*>(buffer);
    return b->readOnly ||
                   b->context->Upload(*b->gpu, b->offset, {b->data.data() + b->offset, b->length})
               ? 0
               : Failed;
}
long GetTextureSurface(void* t, unsigned level, void* out) {
    if (!out) return Invalid;
    *static_cast<void**>(out) = nullptr;
    auto* tex = static_cast<Texture*>(t);
    if (!tex || !tex->image || tex->image->desc.depth > 1 || level >= tex->image->desc.levels) return Invalid;
    *static_cast<void**>(out) =
        new Surface(tex->device, tex, {tex->image.get(), level, 0}, tex->format);
    return 0;
}
long GetCubeSurface(void* t, unsigned face, unsigned level, void* out) {
    if (!out) return Invalid;
    *static_cast<void**>(out) = nullptr;
    auto* tex = static_cast<Texture*>(t);
    if (!tex || !tex->image || tex->image->desc.depth > 1 || face >= 6 || level >= tex->image->desc.levels) return Invalid;
    *static_cast<void**>(out) =
        new Surface(tex->device, tex, {tex->image.get(), level, face}, tex->format);
    return 0;
}
long MapTexture(void* t, unsigned l, void* out, MapAccess access) {
    return MapImage(static_cast<Texture*>(t),0,l,out,access);
}
long MapVolumeTexture(void* t, unsigned level, VolumeImageMapping* out, MapAccess access) {
    if (!out) return Invalid;
    *out={};
    auto* texture=static_cast<Texture*>(t);
    VolumeImageMapping layout;
    if (!texture || texture->image->desc.depth <= 1 ||
        static_cast<unsigned>(access)>static_cast<unsigned>(MapAccess::ReadWrite) ||
        !VolumeLayout(texture,level,layout)) return Invalid;
    // Sampled volumes have a CPU shadow. No 2D-surface readback may be used for
    // an unknown GPU volume, because that would lose the remaining z slices.
    if (access != MapAccess::Write && !texture->valid[level])
        return static_cast<long>(RenderStatus::Unsupported);
    auto& bytes=texture->cpu[level];
    bytes.resize(std::size_t(layout.slicePitch)*layout.depth);
    texture->volumeAccess[level]=access;
    layout.bits=bytes.data();
    *out=layout;
    return 0;
}
long UploadImage(void* t, unsigned level, const void* bytes, unsigned rowPitch, unsigned slicePitch) {
    detail::ScopedNativeFpEnvironment fp;
    auto* texture=static_cast<Texture*>(t);
    VolumeImageMapping layout;
    if (!bytes || !VolumeLayout(texture,level,layout) || texture->image->desc.samples != 1 ||
        rowPitch < layout.rowPitch) return Invalid;
    const auto rows=layout.slicePitch/layout.rowPitch;
    if (slicePitch < std::uint64_t(rowPitch)*rows ||
        std::uint64_t(slicePitch)*layout.depth > std::numeric_limits<std::size_t>::max()) return Invalid;
    auto& shadow=texture->cpu[level];
    shadow.resize(std::size_t(layout.slicePitch)*layout.depth);
    if (bytes != shadow.data() || rowPitch != layout.rowPitch || slicePitch != layout.slicePitch)
        for (unsigned slice=0;slice<layout.depth;++slice)
            for (unsigned row=0;row<rows;++row)
                std::memmove(shadow.data()+std::size_t(slice)*layout.slicePitch+row*layout.rowPitch,
                    static_cast<const std::byte*>(bytes)+std::size_t(slice)*slicePitch+std::size_t(row)*rowPitch,
                    layout.rowPitch);
    texture->valid[level]=false;
    for (unsigned slice=0;slice<layout.depth;++slice) {
        if (!texture->context->Upload(*texture->image,level,slice,
            shadow.data()+std::size_t(slice)*layout.slicePitch,layout.rowPitch)) return Failed;
        textureUploadBytes.fetch_add(layout.slicePitch,std::memory_order_relaxed);
    }
    texture->valid[level]=true;
    return 0;
}
long UnlockVolumeTexture(void* t, unsigned level) {
    auto* texture=static_cast<Texture*>(t);
    VolumeImageMapping layout;
    if (!texture || texture->image->desc.depth <= 1 || !VolumeLayout(texture,level,layout) ||
        texture->cpu[level].empty()) return Invalid;
    if (texture->volumeAccess[level]==MapAccess::Read) return 0;
    return UploadImage(texture,level,texture->cpu[level].data(),layout.rowPitch,layout.slicePitch);
}
long GetImageDescription(void* t, gpu::ImageDesc* out) {
    auto* texture=static_cast<Texture*>(t);
    if (!texture || !out) return Invalid;
    *out=texture->image->desc;
    return 0;
}
long UnlockTexture(void* t, unsigned l) { return Unlock(static_cast<Texture*>(t), 0, l); }
void SubmitTextureWrite(void* t, unsigned level) {
    auto* texture = static_cast<Texture*>(t);
    if (!texture || texture->image->desc.depth > 1 || !texture->image->desc.layers ||
        level >= texture->image->desc.levels ||
        texture->cpu[level].empty()) return;
    const auto pitch = Pitch(texture->image->desc.format,
                             std::max(texture->image->desc.size.width >> level,1u));
    texture->valid[level] = true;
    if (texture->context->SubmitImageUpload(*texture->image,level,0,
                              texture->cpu[level].data(),pitch,textureUploadBytes)) {
        return;
    }
    // Unsupported devices/layouts and foreign handles retain synchronous validation.
    (void)Unlock(texture,0,level);
}
long MapCubeTexture(void* t, unsigned f, unsigned l, void* out, MapAccess access) {
    return MapImage(static_cast<Texture*>(t),f,l,out,access);
}
long UnlockCubeTexture(void* t, unsigned f, unsigned l) {
    return Unlock(static_cast<Texture*>(t), f, l);
}
long GetSurfaceInfo(void* s, ImageInfo* out) {
    auto* x = static_cast<Surface*>(s);
    return Describe(x->gpu,out);
}
long GetSurfaceDescription(void* s, gpu::ImageDesc* out) {
    if (!s || !out) return Invalid;
    const auto* surface = static_cast<Surface*>(s);
    if (!surface->gpu.image) return Invalid;
    *out = surface->gpu.image->desc;
    return 0;
}
long GetTextureInfo(void* t, unsigned l, ImageInfo* out) {
    auto* x = static_cast<Texture*>(t);
    return Describe({x->image.get(),l,0},out);
}
long MapSurface(void* s, void* out, MapAccess access) {
    auto* x = static_cast<Surface*>(s);
    if (!x->texture) return Invalid;
    return MapImage(x->texture,x->gpu.layer,x->gpu.level,out,access);
}
long UnlockSurface(void* s) {
    auto* x = static_cast<Surface*>(s);
    if (!x->texture) return Invalid;
    return Unlock(x->texture, x->gpu.layer, x->gpu.level);
}
long CopySurface(void* device, void* source, void* target) {
    if (!device || !source || !target) return Invalid;
    auto* context = static_cast<NativeDevice*>(device);
    const auto* from = static_cast<Surface*>(source);
    auto* to = static_cast<Surface*>(target);
    if (to->texture) std::fill(to->texture->valid.begin(),to->texture->valid.end(),false);
    return context->gpu->Copy(from->gpu,nullptr,to->gpu,nullptr,false) ? 0 : Failed;
}
long DeviceCapabilities(void*, DeviceFeatures* out) {
    if (!out) return Invalid;
    Caps(out);
    return 0;
}
unsigned AvailableTextureMemory(void*) { return 0; }
long TestDevice(void*) { return 0; }
const gpu::PipelineState& GetPipeline(void* device) {
    return static_cast<NativeDevice*>(device)->pipeline;
}
static bool PipelineHasNoNaNs(const gpu::PipelineState& state) {
    // Equal object representations imply numeric equality except for NaNs.
    // Read their bits without executing FP operations outside the facade guard.
    constexpr std::size_t floats[] = {
        offsetof(gpu::PipelineState, raster) + offsetof(gpu::RasterState, pointSize),
        offsetof(gpu::PipelineState, raster) + offsetof(gpu::RasterState, slopeBias),
        offsetof(gpu::PipelineState, raster) + offsetof(gpu::RasterState, depthBias),
        offsetof(gpu::PipelineState, fragment) + offsetof(gpu::FragmentState, fogStart),
        offsetof(gpu::PipelineState, fragment) + offsetof(gpu::FragmentState, fogEnd),
        offsetof(gpu::PipelineState, fragment) + offsetof(gpu::FragmentState, fogDensity)
    };
    for (const auto offset : floats) {
        unsigned bits;
        std::memcpy(&bits, reinterpret_cast<const unsigned char*>(&state) + offset, sizeof(bits));
        if ((bits & 0x7fffffffu) > 0x7f800000u) return false;
    }
    return true;
}
bool IsPipelineStateNoOp(void* device, const gpu::PipelineState& state) {
    auto* d = static_cast<NativeDevice*>(device);
    ++d->pipelineChecks;
    if (!d->pipelineForwarded || !d->pipelineHasNoNaNs || state.blend.srgbWrite ||
        std::memcmp(&d->pipeline, &state, sizeof(state)) != 0) return false;
    ++d->pipelineSkips;
    return true;
}
bool SkipUnchangedPipelineProperty(void* device, gpu::PipelineProperty property, unsigned value) {
    auto* d = static_cast<NativeDevice*>(device);
    if (!d->pipelineForwarded || !d->pipelineHasNoNaNs || d->pipeline.blend.srgbWrite) return false;
    const bool same = gpu::VisitPipelineProperty(d->pipeline, property, [value](const auto& field) {
        using Field = std::remove_cvref_t<decltype(field)>;
        if constexpr (std::is_same_v<Field, float>) return std::bit_cast<unsigned>(field) == value;
        else return field == static_cast<Field>(value);
    });
    if (!same) return false;
    ++d->pipelineChecks;
    ++d->pipelineSkips;
    return true;
}

long SetPipeline(void* device, const gpu::PipelineState& pipeline) {
    auto* d = static_cast<NativeDevice*>(device);
    // The target's colour space can change without changing pipeline fields.
    if (d->pipelineForwarded && d->pipeline == pipeline && !pipeline.blend.srgbWrite) return 0;
    ++d->effectStateRevision;
    if (std::bit_cast<unsigned>(d->pipeline.raster.pointSize) != std::bit_cast<unsigned>(pipeline.raster.pointSize))
        d->ChangedScene();
    d->pipeline = pipeline;
    d->PipelineInputAssigned();
    d->pipelineHasNoNaNs = PipelineHasNoNaNs(d->pipeline);
    d->gpu->SetPipelineState(pipeline);
    d->pipelineForwarded = true;
    return 0;
}
// Only used after the integer-only material input cache proves an unchanged,
// forwarded, non-sRGB, non-NaN native object. Keep all six floating comparisons
// in declaration order; IPA must not specialize the identical-object call.
[[gnu::noinline, gnu::noipa]]
bool KnownPipelineFloatEquality(const gpu::PipelineState& left, const gpu::PipelineState& right) {
    return left.raster.pointSize == right.raster.pointSize &&
           left.raster.slopeBias == right.raster.slopeBias &&
           left.raster.depthBias == right.raster.depthBias &&
           left.fragment.fogStart == right.fragment.fogStart &&
           left.fragment.fogEnd == right.fragment.fogEnd &&
           left.fragment.fogDensity == right.fragment.fogDensity;
}
const gpu::SamplerDesc& GetSamplerDesc(void* device, unsigned slot) {
    static const gpu::SamplerDesc empty{};
    const auto* d = static_cast<const NativeDevice*>(device);
    return slot < d->samplers.size() ? d->samplers[slot] : empty;
}
long SetSamplerDesc(void* device, unsigned slot, const gpu::SamplerDesc& sampler) {
    auto* d = static_cast<NativeDevice*>(device);
    if (slot >= d->samplers.size()) return Invalid;
    if (d->samplersForwarded[slot] && d->samplers[slot] == sampler && !sampler.srgb) return 0;
    ++d->effectStateRevision;
    if (d->samplers[slot] != sampler) ++d->samplerVersions[slot];
    d->samplers[slot] = sampler;
    d->gpu->SetSampler(slot, sampler);
    d->samplersForwarded[slot] = true;
    return 0;
}
bool SkipUnchangedTexture(void* device, unsigned stage, void* texture) {
    auto* d = static_cast<NativeDevice*>(device);
    auto* t = static_cast<Texture*>(texture);
    ++d->textureChecks;
    if (stage >= d->textures.size() || d->textures[stage] != t ||
        !d->gpu->IsTextureBindingCurrent(stage, t ? t->image.get() : nullptr)) return false;
    // The original setter increments this even when both binding layers agree.
    ++d->effectStateRevision;
    ++d->textureSkips;
    return true;
}

long SetTexture(void* device, unsigned stage, void* texture) {
    auto* d = static_cast<NativeDevice*>(device);
    auto* t = static_cast<Texture*>(texture);
    unsigned index = stage;
    if (index >= 32) return Invalid;
    ++d->effectStateRevision;
    if (d->textures[index] != t) {
        d->ChangedScene();

        Retain(t);
        Release(d->textures[index]);
        d->textures[index] = t;
    }
    d->gpu->SetTexture(index, t ? t->image.get() : nullptr);
    return 0;
}
long SetStreamSource(void* device, unsigned stream, void* buffer, unsigned offset,
                     unsigned stride) {
    auto* d = static_cast<NativeDevice*>(device);
    if (stream >= 16) return Invalid;
    auto* b = static_cast<Buffer*>(buffer);
    if (d->streams[stream] != b) {
        Retain(b);
        Release(d->streams[stream]);
        d->streams[stream] = b;
    }
    d->gpu->SetVertexStream(stream, b ? b->gpu.get() : nullptr, offset, stride);
    d->streamOffsets[stream]=offset;
    d->streamStrides[stream]=stride;
    return 0;
}
long SetIndices(void* device, void* buffer) {
    auto* d = static_cast<NativeDevice*>(device);
    auto* b = static_cast<Buffer*>(buffer);
    if (d->indices != b) {
        Retain(b);
        Release(d->indices);
        d->indices = b;
    }
    d->gpu->SetIndexBuffer(b ? b->gpu.get() : nullptr, b && b->wide);
    return 0;
}
long CreateVertexDeclaration(void*, std::span<const VertexElement> elements, void** out) {
    if (!out || elements.empty() || elements.size()>32) return Invalid;
    *out = nullptr;
    auto declaration = std::make_unique<Declaration>();
    declaration->attributes.reserve(elements.size());
    declaration->semantics.reserve(elements.size());
    for (const auto& element : elements) {
        if (element.attribute.stream>=16 || !element.attribute.components || element.attribute.components>4) return Invalid;
        declaration->attributes.push_back(element.attribute);
        declaration->semantics.emplace_back(element.semantic,element.semanticIndex);
    }
    *out = declaration.release();
    return 0;
}
long SetVertexDeclaration(void* d, void* decl) {
    auto* p = static_cast<Declaration*>(decl);
    auto* device = static_cast<NativeDevice*>(d);
    // Declarations are immutable after creation. Keep forwarding the layout:
    // native input equality does not certify delivery of backend state.
    if (p && p->identity && device->cachedDeclarationIdentity == p->identity) {
        device->ForwardVertexLayout(device->attributes);
        return 0;
    }
    const bool transformed = p && !p->semantics.empty() && p->semantics[0].first == 9;
    const bool same = device->transformed == transformed && (p
        ? SameAttributes(device->attributes, p->attributes) &&
          device->semantics == p->semantics
        : device->attributes.empty() && device->semantics.empty());
    if (!same) {
        ++device->effectStateRevision;
        device->attributes = p ? p->attributes : std::vector<gpu::VertexAttribute>{};
        device->semantics = p ? p->semantics : std::vector<std::pair<unsigned, unsigned>>{};
        device->ChangedAttributes();
        device->ChangedScene();
        device->transformed = transformed;
    }
    device->cachedDeclarationIdentity = p ? p->identity : 0;
    device->ForwardVertexLayout(device->attributes);
    return 0;
}
namespace {
bool PrepareDraw(NativeDevice*);
}
long SubmitIndexed(void* d, gpu::Primitive primitive, int base, unsigned first, unsigned count,
                   unsigned minimumVertex, unsigned vertexCount) {
    auto* device = static_cast<NativeDevice*>(d);
    ++device->drawCalls;
    if (!PrepareDraw(device)) {
        ++device->failedDraws;
        return Failed;
    }
    const bool drawn = vertexCount?
        device->gpu->DrawIndexedRange(primitive,base,first,count,minimumVertex,vertexCount):
        device->gpu->DrawIndexed(primitive,base,first,count);
    if (!drawn) ++device->failedDraws;
    return drawn ? 0 : Failed;
}
long SubmitVertices(void* device, gpu::Primitive primitive, unsigned count, const void* data, unsigned stride) {
    if (!data || !stride || count>~0u/stride) return Invalid;
    auto* d = static_cast<NativeDevice*>(device);
    unsigned n = count*stride;
    if (!d->upBuffer || d->upBuffer->size < n) d->upBuffer = d->gpu->CreateBuffer(n);
    if (!d->upBuffer || !d->gpu->Upload(*d->upBuffer, 0, {static_cast<const std::byte*>(data), n}))
        return Failed;
    d->gpu->SetVertexStream(0, d->upBuffer.get(), 0, stride);
    ++d->drawCalls;
    if (!PrepareDraw(d)) {
        ++d->failedDraws;
        return Failed;
    }
    bool drawn = d->gpu->Draw(primitive,0,count);
    if (!drawn) ++d->failedDraws;
    SetStreamSource(d, 0, nullptr, 0, 0);
    return drawn ? 0 : Failed;
}
// The caller retains all six original corners and all their FP conversions.
// Only the owned upload copy is compacted. No float lvalue is read here.
long SubmitExpandedParticleQuads(void* device, unsigned quads, const void* data) {
    constexpr unsigned stride = 24, limit = 2048;
    if (!data || !quads || quads > limit) return Invalid;
    auto* d = static_cast<NativeDevice*>(device);
    const unsigned bytes = quads * 4u * stride;
    bool ready = false;
    {
        // The public render wrapper holds the same full-call FP guard as
        // SubmitVertices, including initialization and fallback.
        if (!d->quadIndices) {
            std::array<std::uint16_t, limit * 6> indices;
            for (unsigned i = 0; i < limit; ++i) {
                const unsigned base = i * 4;
                const unsigned pattern[] = {0, 1, 2, 0, 2, 3};
                for (unsigned j = 0; j < 6; ++j)
                    indices[i * 6 + j] = static_cast<std::uint16_t>(base + pattern[j]);
            }
            auto buffer = d->gpu->CreateBuffer(sizeof(indices));
            if (buffer && d->gpu->Upload(*buffer, 0,
                    {reinterpret_cast<const std::byte*>(indices.data()), sizeof(indices)}))
                d->quadIndices = std::move(buffer);
        }
        if (d->quadIndices) {
            d->quadUpload.resize(bytes);
            const auto* source = static_cast<const std::byte*>(data);
            for (unsigned i = 0; i < quads; ++i) {
                auto* target = d->quadUpload.data() + i * 4u * stride;
                const auto* quad = source + i * 6u * stride;
                std::memcpy(target, quad, 3u * stride);
                std::memcpy(target + 3u * stride, quad + 5u * stride, stride);
            }
            ready = true;
        }
    }
    // Initialization failure leaves the expanded input and all bindings intact.
    if (!ready) return SubmitVertices(device, gpu::Primitive::Triangles,
        quads * 6u, data, stride);
    if (!d->upBuffer || d->upBuffer->size < bytes)
        d->upBuffer = d->gpu->CreateBuffer(bytes);
    if (!d->upBuffer || !d->gpu->Upload(*d->upBuffer, 0, d->quadUpload))
        return Failed;
    d->gpu->SetVertexStream(0, d->upBuffer.get(), 0, stride);
    ++d->drawCalls;
    if (!PrepareDraw(d)) {
        ++d->failedDraws;
        return Failed;
    }
    // The immutable device-owned buffer outlives queued state and draws.
    // Restore the prior logical index binding after either draw result.
    d->gpu->SetIndexBuffer(d->quadIndices.get(), false);
    const bool drawn = d->gpu->DrawIndexedRange(gpu::Primitive::Triangles,
        0, 0, quads * 6u, 0, quads * 4u);
    d->gpu->SetIndexBuffer(d->indices ? d->indices->gpu.get() : nullptr,
        d->indices && d->indices->wide);
    if (!drawn) ++d->failedDraws;
    SetStreamSource(d, 0, nullptr, 0, 0);
    return drawn ? 0 : Failed;
}
long CreateOcclusionQuery(void* context, void** out) {
    if (out) *out = nullptr;
#if defined(__x86_64__)
    if(!context||!out)return Invalid;
    auto* device=static_cast<NativeDevice*>(context);
    auto query=device->gpu->CreateOcclusionQuery();
    if(!query)return static_cast<long>(RenderStatus::Unsupported);
    *out=new NativeOcclusionQuery(device,std::move(query));
    return 0;
#else
    (void)context;
    return static_cast<long>(RenderStatus::Unsupported);
#endif
}
long IssueOcclusionQuery(void* context,unsigned flags) {
    auto* object=static_cast<Object*>(context);
    if(!object||object->kind!=Kind::OcclusionQuery)return Invalid;
    auto& query=*static_cast<NativeOcclusionQuery*>(object)->query;
    return (flags==2?query.Begin():flags==1?query.End():false)?0:Failed;
}
long GetOcclusionQueryResult(void* context,unsigned* samples) {
    auto* object=static_cast<Object*>(context);
    if(!object||object->kind!=Kind::OcclusionQuery||!samples)return Invalid;
    return static_cast<NativeOcclusionQuery*>(object)->query->Result(*samples);
}
unsigned AdapterCount(void*) { return 1; }
long QueryAdapter(void*, unsigned adapter, AdapterInfo* out) {
    if (adapter || !out) return Invalid;
    *out = {};
    std::strcpy(out->description,"Rockport native renderer");
    if (ConfiguredRenderBackend() == RenderBackend::Vulkan) {
        const auto capabilities = gpu::QueryVulkanCapabilities();
        out->vendorId = capabilities.vendorId;
        out->deviceId = capabilities.deviceId;
    } else out->vendorId = gpu::QueryOpenGLCapabilities().vendorId;
    return 0;
}
unsigned AdapterModeCount(void* context, unsigned adapter) {
    return !adapter ? static_cast<Api*>(context)->modes.size() : 0;
}
long EnumerateAdapterMode(void* context, unsigned adapter, unsigned mode, DisplayMode* out) {
    auto* api = static_cast<Api*>(context);
    if (adapter || mode>=api->modes.size() || !out) return Invalid;
    *out = api->modes[mode];
    return 0;
}
long AdapterCapabilities(void*, unsigned adapter, DeviceFeatures* out) {
    if (adapter || !out) return Invalid;
    Caps(out);
    return 0;
}
unsigned SupportedSampleCounts(void*, unsigned adapter, gpu::Format format) {
    return adapter ? 0 : SampleMask(format);
}
bool SupportsFormat(void*, unsigned adapter, gpu::Format format) {
    return !adapter && static_cast<unsigned>(format)<=static_cast<unsigned>(gpu::Format::Depth24Stencil8);
}

namespace {
bool DelegatedTreatmentGraph(const MaterialInstance* material,GraphicsProfile profile) {
    if (profile!=GraphicsProfile::Xbox360 || material->profileExclusive) return false;
    return material->xboxTreatmentGraph;
}
bool MaterialProfileSupported(const MaterialInstance* material,GraphicsProfile profile) {
    if(material->isolatedNativeProfile)
        return ConfiguredGraphicsProfile()==material->restrictedProfile;
    return (!material->profileExclusive || material->restrictedProfile==profile) &&
           !DelegatedTreatmentGraph(material,profile);
}
GraphicsProfile ParameterProfile(const MaterialInstance* material) {
    return material->profileExclusive ? material->restrictedProfile : material->device->activeProfile;
}
GraphicsProfile DrawProfile(const MaterialInstance* material) {
    return material->isolatedNativeProfile?material->restrictedProfile:material->device->activeProfile;
}
gpu::Shader* MaterialGpuShader(MaterialInstance* material,unsigned index,gpu::Stage stage) {
    if(!material->isolatedNativeProfile)return Shader(material->device,index,stage);
    auto& bank=material->device->shaderCache[static_cast<unsigned>(material->restrictedProfile)];
    return index<bank.size()&&bank[index]&&bank[index]->stage==stage?bank[index].get():nullptr;
}
bool SameParameterShape(const assets::ParameterDesc& a,const assets::ParameterDesc& b) {
    return a.kind==b.kind && a.scalar==b.scalar && a.rows==b.rows &&
           a.columns==b.columns && a.elements==b.elements;
}
MaterialParameterState* Find(MaterialInstance* material,std::string_view name,GraphicsProfile profile) {
    auto& bank=material->parameterBanks[static_cast<unsigned>(profile)];
    return bank.Find(name);
}
MaterialParameterState* Find(MaterialInstance* material,std::string_view name) {
    return Find(material,name,ParameterProfile(material));
}
MaterialParameterState* ResolveParameterInBank(MaterialParameterBank& bank,
                                              const assets::ParameterDesc& description) {
    auto* target=bank.Find(description.name);
    if (target && SameParameterShape(description,*target->description)) return target;
    if (!description.semantic.empty()) {
        target=nullptr;
        for (auto& candidate : bank.parameters) {
            if (candidate.description->semantic!=description.semantic ||
                !SameParameterShape(description,*candidate.description)) continue;
            if (target) return nullptr; // Ambiguous semantic remaps are not aliases.
            target=&candidate;
        }
        return target;
    }
    return nullptr;
}
void PrepareGrassTechniqueHandles(MaterialInstance* material,MaterialParameterBank& bank) {
    if (material->techniques.size()!=material->description->techniques.size()) return;
    for (auto& technique : material->techniques) {
        const char* name=technique.description->name.data();
        if (!name) continue;
        auto* handle=reinterpret_cast<MaterialTechnique*>(&technique);
        if (!bank.grassHandles.grass && std::strcmp(name,"Grass")==0)
            bank.grassHandles.grass=handle;
        if (!bank.grassHandles.transition && std::strcmp(name,"GrassTransition")==0)
            bank.grassHandles.transition=handle;
        if (!bank.grassHandles.transitionNoNormalmap && std::strcmp(name,"GrassTransitionNoNormalmap")==0)
            bank.grassHandles.transitionNoNormalmap=handle;
    }
}
bool PrepareParameterBank(MaterialInstance* material,GraphicsProfile profile) {
    auto& bank=material->parameterBanks[static_cast<unsigned>(profile)];
    if (bank.description) return true;
    const auto* description=material->profileExclusive
        ? (profile==material->restrictedProfile ? material->description : nullptr)
        : (profile==GraphicsProfile::Xbox360 ? assets::PreparedXboxMaterialDesc(material->description)
                                           : material->description);
    if (!description) return false;
    bool localValues=false,sharedValues=false;
    bank.parameters.reserve(description->parameters.size());
    // Reserve the complete local range before publishing any pointers into it.
    bank.localValues.reserve(description->parameters.size());
    for (const auto& desc : description->parameters) {
        const bool shared=material->shared && desc.shared;
        ParameterValue* value;
        std::optional<ParameterValue> pending;
        if (shared) {
            auto& values=material->shared->values[static_cast<unsigned>(profile)];
            if (auto entry=values.find(desc.name);entry!=values.end()) {
                bank.parameters.push_back({&desc,&entry->second,material,profile});
                continue;
            }
            value=&pending.emplace(std::pmr::new_delete_resource());
            value->domain=&material->shared->domains[static_cast<unsigned>(profile)];
        } else {
            value=&bank.localValues.emplace_back(&bank.localStorage);
            localValues=true;
            value->domain=&bank.domain;
        }
        const auto count=std::max<std::size_t>(desc.defaults.size(),
            std::size_t(std::max(desc.rows,1u))*std::max(desc.columns,1u)*std::max(desc.elements,1u));
        value->bytes.resize(count*4);
        if (!desc.defaults.empty()) std::memcpy(value->bytes.data(),desc.defaults.data(),desc.defaults.size_bytes());
        if (profile!=GraphicsProfile::PC && !material->profileExclusive) {
            auto* source=Find(material,desc.name,GraphicsProfile::PC);
            if (source && source->value->revision && SameParameterShape(desc,*source->description)) {
                value->bytes=source->value->bytes;
                value->revision=source->value->revision;
                value->texture=source->value->texture;
                Retain(value->texture);
            }
        }
        if (shared) {
            auto& values=material->shared->values[static_cast<unsigned>(profile)];
            const auto [entry,inserted]=values.try_emplace(desc.name,std::move(*pending));
            value=&entry->second;
            sharedValues|=inserted;
        }
        bank.parameters.push_back({&desc,value,material,profile});
    }
    auto& indices=material->device->parameterIndices;
    auto layout=indices.find(description);
    if (layout==indices.end()) {
        MaterialParameterIndices names;
        names.reserve(description->parameters.size());
        for (std::size_t i=0;i<description->parameters.size();++i)
            names.try_emplace(description->parameters[i].name,i);
        layout=indices.emplace(description,std::move(names)).first;
    }
    bank.indices=&layout->second;
    bank.drawAmbient=bank.Find("AmbientColour");
    const auto handle=[&bank](std::string_view name) {
        return reinterpret_cast<MaterialParameter*>(bank.Find(name));
    };
    bank.drawParameters={handle("ShadowColour"),handle("MetallicScale"),handle("SpecularHotSpot"),
        handle("ColorWriteMode"),handle("BaseAddressU"),handle("BaseAddressV"),
        handle("IsParallexMapped"),handle("IS_PARALLEX_MAPPED")};
    const auto semanticHandle=[](MaterialParameter* handle,const char* semantic) {
        if (!handle) return static_cast<MaterialParameter*>(nullptr);
        const auto& value=reinterpret_cast<MaterialParameterState*>(handle)->description->semantic;
        return !value.empty() && std::strcmp(value.data(),semantic)==0 ? handle : nullptr;
    };
    bank.drawParameters.carShadowColour=semanticHandle(bank.drawParameters.shadowColour,"CARSHADOWCOLOUR");
    bank.drawParameters.localEyePosition=handle("LocalEyePos");
    bank.frontendParameters={handle("DiffuseColour"),handle("femaskmap"),handle("Brightness")};
    bank.shadowParameters={handle("ShadowMapBias"),handle("ShadowMapEnabled"),
        handle("ShadowMapScaleX"),handle("ShadowMapScaleY"),
        handle("ShadowMap"),handle("GrassShadowTexture"),
        handle("ShadowAlphaEnabled"),handle("ShadowAlphaMin"),
        handle("DiffuseMapWidth"),handle("DiffuseMapHeight"),
        handle("diffusemap"),handle("GrassDiffuseTexture")};
    bank.xboxParameters={handle("Brightness"),handle("MipMapBias"),handle("Fog_DistanceScale"),
        handle("Params"),handle("RVMWorldBrightness"),handle("DoCarShadowMap"),
        handle("Desaturation"),handle("CombinedBrightness"),
        {handle("Coeffs0"),handle("Coeffs1"),handle("Coeffs2"),handle("Coeffs3")},
        handle("VolumeMapTexture")};
    bank.xboxParameters.standardBrightness=semanticHandle(bank.xboxParameters.brightness,"STANDARD_BRIGHTNESS");
    bank.grassHandles.height=handle("GRASSHEIGHT");
    bank.grassHandles.opacityTexture=handle("GrassOpacityTexture");
    PrepareGrassTechniqueHandles(material,bank);
    // Serialized profile preparation completes immutable source/target plans.
    // A later bank fills its slot in existing sources before being published.
    for (unsigned targetProfile=0;targetProfile<material->parameterBanks.size();++targetProfile) {
        auto& target=material->parameterBanks[targetProfile];
        if (&target==&bank || !target.description) continue;
        for (auto& parameter : bank.parameters)
            parameter.profileTargets[targetProfile]=ResolveParameterInBank(target,*parameter.description);
    }
    for (auto& source : material->parameterBanks) {
        if (&source==&bank || !source.description) continue;
        for (auto& parameter : source.parameters)
            parameter.profileTargets[static_cast<unsigned>(profile)]=
                ResolveParameterInBank(bank,*parameter.description);
    }
    // Inherited bytes belong to the destination owner, not the source profile.
    if(localValues)bank.domain.Changed();
    if(sharedValues)material->shared->domains[static_cast<unsigned>(profile)].Changed();
    bank.description=description;
    return true;
}
MaterialParameterState* ResolveParameter(MaterialInstance* material,MaterialParameterState* parameter) {
    if (!material || !parameter || parameter->owner!=material) return nullptr;
    const auto profile=ParameterProfile(material);
    if (parameter->profile==profile) return parameter;
    return parameter->profileTargets[static_cast<unsigned>(profile)];
}
BoundScalar BindScalar(MaterialInstance* material,const assets::ScalarBinding& binding,GraphicsProfile profile) {
    const auto* parameter=Find(material,binding.parameter,profile);
    if (!parameter) return {nullptr,binding.value};
    const auto& bytes=parameter->value->bytes;
    // Banks publish fixed-size value storage. Setters mutate its bytes in place,
    // including shared aliases, without changing this prepared source address.
    return binding.component < bytes.size()/4
        ? BoundScalar{bytes.data()+binding.component*4,0} : BoundScalar{nullptr,0};
}
unsigned Scalar(const BoundScalar& binding) {
    unsigned value=binding.value;
    if (binding.source) std::memcpy(&value,binding.source,sizeof(value));
    return value;
}
float Numeric(unsigned value, assets::ScalarKind kind) {
    if (kind == assets::ScalarKind::Float) return Float(value);
    if (kind == assets::ScalarKind::Integer) return static_cast<int>(value);
    return value != 0;
}
std::array<float, 4> Colour(unsigned colour) {
    return {((colour >> 16) & 255) / 255.f, ((colour >> 8) & 255) / 255.f,
            (colour & 255) / 255.f, ((colour >> 24) & 255) / 255.f};
}
std::pair<SceneInput, unsigned> SceneName(std::string_view name) {
    static constexpr std::pair<std::string_view, SceneInput> names[] = {
        {"$world",SceneInput::World},{"$view",SceneInput::View},{"$projection",SceneInput::Projection},
        {"$viewport",SceneInput::Viewport},{"$materialDiffuse",SceneInput::MaterialDiffuse},
        {"$materialAmbient",SceneInput::MaterialAmbient},{"$materialSpecular",SceneInput::MaterialSpecular},
        {"$materialEmissive",SceneInput::MaterialEmissive},{"$materialPower",SceneInput::MaterialPower},
        {"$ambientColour",SceneInput::AmbientColour},{"$textureFactor",SceneInput::TextureFactor},
        {"$transformed",SceneInput::Transformed},{"$lighting",SceneInput::Lighting},
        {"$vertexColour",SceneInput::VertexColour},{"$pointSize",SceneInput::PointSize}
    };
    for (const auto& [candidate, source] : names)
        if (name == candidate) return {source,0};
    static constexpr std::pair<std::string_view, SceneInput> indexed[] = {
        {"$textureTransform",SceneInput::TextureTransform},
        {"$textureCoordinate",SceneInput::TextureCoordinate},
        {"$textureTransformMode",SceneInput::TextureTransformMode},{"$texturePresent",SceneInput::TexturePresent}
    };
    for (const auto& [prefix, source] : indexed)
        if (name.size() == prefix.size() + 1 && name.starts_with(prefix) &&
            name.back() >= '0' && name.back() < '8') return {source,unsigned(name.back()-'0')};
    if (name.starts_with("$light") && name.size() > 7 && name[6] >= '0' && name[6] < '8') {
        static constexpr std::pair<std::string_view, SceneInput> fields[] = {
            {"Position",SceneInput::LightPosition},{"Direction",SceneInput::LightDirection},
            {"Diffuse",SceneInput::LightDiffuse},{"Ambient",SceneInput::LightAmbient},
            {"Specular",SceneInput::LightSpecular},{"Attenuation",SceneInput::LightAttenuation},
            {"Cone",SceneInput::LightCone},{"Type",SceneInput::LightType},{"Enabled",SceneInput::LightEnabled}
        };
        for (const auto& [suffix, source] : fields)
            if (name.substr(7) == suffix) return {source,unsigned(name[6]-'0')};
    }
    return {SceneInput::None,0};
}
inline float UnsignedFloat(unsigned value) {
    return value <= static_cast<unsigned>(std::numeric_limits<int>::max())
        ? static_cast<float>(static_cast<int>(value)) : static_cast<float>(value);
}
[[gnu::always_inline]] inline float SceneComponent(NativeDevice* device, const BoundUniform& binding) {
    if (binding.sceneSource) {
        float value;
        std::memcpy(&value,binding.sceneSource,sizeof(value));
        return value;
    }
    const unsigned component = binding.source;
    const auto element = [&](const void* data, unsigned count) {
        float value = 0;
        if (component < count) std::memcpy(&value, static_cast<const std::byte*>(data) + component*4, 4);
        return value;
    };
    const auto transform = [&](unsigned index) { return element(device->matrices[index].data(),16); };
    auto& light = device->lights[binding.sceneIndex];
    switch (binding.scene) {
    case SceneInput::World: return transform(0);
    case SceneInput::View: return transform(1);
    case SceneInput::Projection: return transform(2);
    case SceneInput::TextureTransform: return element(device->textureMatrices[binding.sceneIndex].data(),16);
    case SceneInput::Viewport:
        return component == 0 ? device->viewport.width : component == 1 ? device->viewport.height : 0.f;
    case SceneInput::MaterialDiffuse: return element(&device->material.diffuse,4);
    case SceneInput::MaterialAmbient: return element(&device->material.ambient,4);
    case SceneInput::MaterialSpecular: return element(&device->material.specular,4);
    case SceneInput::MaterialEmissive: return element(&device->material.emissive,4);
    case SceneInput::MaterialPower: return device->material.power;
    case SceneInput::AmbientColour: return Colour(device->ambientColour)[component%4];
    case SceneInput::TextureFactor: return Colour(device->textureFactor)[component%4];
    case SceneInput::Transformed: return device->transformed;
    case SceneInput::Lighting: return !device->transformed && device->lighting;
    case SceneInput::VertexColour:
        return device->vertexColour && std::find(device->semantics.begin(),device->semantics.end(),
                                                 std::pair{10u,0u}) != device->semantics.end();
    case SceneInput::PointSize: return device->pipeline.raster.pointSize;
    case SceneInput::TexturePresent: return device->textures[16+binding.sceneIndex] != nullptr;
    case SceneInput::TextureCoordinate: return UnsignedFloat(device->textureCoordinates[binding.sceneIndex]);
    case SceneInput::TextureTransformMode: return UnsignedFloat(device->textureProjection[binding.sceneIndex]);
    case SceneInput::LightPosition:
        return element(light.position.data(),3);
    case SceneInput::LightDirection: return element(&light.direction,3);
    case SceneInput::LightDiffuse: return element(&light.diffuse,4);
    case SceneInput::LightAmbient: return element(&light.ambient,4);
    case SceneInput::LightSpecular: return element(&light.specular,4);
    case SceneInput::LightAttenuation:
        return component == 0 ? light.attenuation[0] : component == 1 ? light.attenuation[1] : component == 2 ? light.attenuation[2] : light.range;
    case SceneInput::LightCone:
        return component == 0 ? std::cos(light.innerAngle/2) : component == 1 ? std::cos(light.outerAngle/2) : component == 2 ? light.falloff : 0.f;
    case SceneInput::LightType: return UnsignedFloat(static_cast<unsigned>(light.kind));
    case SceneInput::LightEnabled: return device->lightEnabled[binding.sceneIndex];
    case SceneInput::None: return Numeric(binding.defaultValue,binding.kind);
    }
    return 0;
}
[[gnu::noinline]] void ReplayFullScene(NativeDevice* device, MaterialUniforms& uniforms) {
    for (const auto& copy : uniforms.scene)
        uniforms.values[copy.destination] = SceneComponent(device,copy);
}
const std::byte* SceneSource(NativeDevice* device, const BoundUniform& binding) {
    const unsigned component = binding.source;
    const auto element = [&](const void* data, unsigned count) -> const std::byte* {
        return component < count ? static_cast<const std::byte*>(data)+component*4 : nullptr;
    };
    const auto scalar = [](const float& value) { return reinterpret_cast<const std::byte*>(&value); };
    // Only inline device fields are retained. Values remain live across resets,
    // profile changes and material restoration; computed cases use SceneComponent.
    switch (binding.scene) {
    case SceneInput::World: return element(device->matrices[0].data(),16);
    case SceneInput::View: return element(device->matrices[1].data(),16);
    case SceneInput::Projection: return element(device->matrices[2].data(),16);
    case SceneInput::TextureTransform:
        return binding.sceneIndex < device->textureMatrices.size()
            ? element(device->textureMatrices[binding.sceneIndex].data(),16) : nullptr;
    case SceneInput::MaterialDiffuse: return element(device->material.diffuse.data(),4);
    case SceneInput::MaterialAmbient: return element(device->material.ambient.data(),4);
    case SceneInput::MaterialSpecular: return element(device->material.specular.data(),4);
    case SceneInput::MaterialEmissive: return element(device->material.emissive.data(),4);
    case SceneInput::MaterialPower: return scalar(device->material.power);
    case SceneInput::PointSize: return scalar(device->pipeline.raster.pointSize);
    default: break;
    }
    if (binding.sceneIndex >= device->lights.size()) return nullptr;
    const auto& light = device->lights[binding.sceneIndex];
    switch (binding.scene) {
    case SceneInput::LightPosition: return element(light.position.data(),3);
    case SceneInput::LightDirection: return element(light.direction.data(),3);
    case SceneInput::LightDiffuse: return element(light.diffuse.data(),4);
    case SceneInput::LightAmbient: return element(light.ambient.data(),4);
    case SceneInput::LightSpecular: return element(light.specular.data(),4);
    case SceneInput::LightAttenuation:
        return component < 3 ? element(light.attenuation.data(),3)
            : component == 3 ? scalar(light.range) : nullptr;
    default: return nullptr;
    }
}
bool DenseUniformMatrix(const UniformSource& source) {
    return source.copies.size() == 1 &&
        source.copies.front().source >= UniformSource::transposedMatrix &&
        source.copies.front().kind == assets::ScalarKind::Float &&
        source.value->bytes.size() == 16 * sizeof(float);
}
void ExpandUniformMatrix(UniformSource& source) {
    if (!DenseUniformMatrix(source)) return;
    const auto plan = source.copies.front();
    // Compression retained the original capacity, including on a retry.
    source.copies.resize(16);
    for (unsigned index = 0; index < 16; ++index) {
        const unsigned destination = plan.source == UniformSource::denseMatrix
            ? index : (index % 4) * 4 + index / 4;
        source.copies[index] = {index, plan.destination + destination, assets::ScalarKind::Float};
    }
}
void PrepareUniformMatrix(UniformSource& source) {
    if (source.value->bytes.size() != 16 * sizeof(float) || source.copies.size() != 16) return;
    const unsigned destination = source.copies.front().destination;
    if (destination > std::numeric_limits<unsigned>::max() - 15u) return;
    bool dense = true, transposed = true;
    for (unsigned index = 0; index < 16; ++index) {
        const auto& copy = source.copies[index];
        if (copy.kind != assets::ScalarKind::Float || copy.source != index) return;
        dense &= copy.destination == destination + index;
        transposed &= copy.destination == destination + (index % 4) * 4 + index / 4;
    }
    if (!dense && !transposed) return;
    source.copies.front().source = dense ? UniformSource::denseMatrix : UniformSource::transposedMatrix;
    source.copies.resize(1);
}
template <bool Transposed>
[[gnu::always_inline]] inline void ReplayUniformMatrix(const std::byte* source, float* destination) {
    for (unsigned index = 0; index < 16; ++index) {
        unsigned word;
        std::memcpy(&word,source + index * sizeof(word),sizeof(word));
        float value = Float(word);
        // Arithmetic conversion preserves sNaN quieting and exception status.
#if defined(__x86_64__)
        volatile double loaded = static_cast<double>(value);
        value = static_cast<float>(loaded);
#else
        asm volatile("" : "+t"(value));
#endif
        destination[Transposed ? (index % 4) * 4 + index / 4 : index] = value;
        // Publish this store before reading the next live source component.
        asm volatile("" ::: "memory");
    }
}
bool PrepareUniforms(NativeDevice* device, MaterialInstance* material, MaterialUniforms& uniforms,
                     const assets::Shader& shader, GraphicsProfile profile = GraphicsProfile::PC) {
    for (auto& source : uniforms.sources) ExpandUniformMatrix(source);
    uniforms.values.resize(shader.uniformComponents);
    uniforms.selectiveScene = !uniforms.initialized && uniforms.scene.empty() && uniforms.sources.empty();
    std::vector<bool> destinations(shader.uniformComponents);
    for (const auto& binding : shader.uniforms) {
        BoundUniform copy{};
        copy.parameter = material ? Find(material,binding.parameter,profile) : nullptr;
        std::tie(copy.scene,copy.sceneIndex) = SceneName(binding.parameter);
        copy.source = binding.sourceComponent;
        copy.destination = binding.destinationComponent;
        copy.kind = binding.kind;
        copy.defaultValue = binding.defaultValue;
        if (copy.destination >= uniforms.values.size()) return false;
        // Any overlap, including a parameter/default write, requires full replay.
        if (destinations[copy.destination]) uniforms.selectiveScene = false;
        destinations[copy.destination] = true;
        if (material && copy.scene==SceneInput::None &&
            (copy.parameter ? copy.source >= copy.parameter->value->bytes.size()/4 : !binding.parameter.empty())) {
            LogWarn("Material parameter binding missing or out of bounds: %.*s/%.*s",
                int(material->description->name.size()),material->description->name.data(),
                int(binding.parameter.size()),binding.parameter.data());
            return false;
        }
        if (copy.scene != SceneInput::None) {
            copy.sceneSource = SceneSource(device,copy);
            uniforms.scene.push_back(copy);
            const unsigned matrix = static_cast<unsigned>(copy.scene)-static_cast<unsigned>(SceneInput::World);
            if (matrix < 3 || copy.scene == SceneInput::LightCone)
                uniforms.sceneSelectiveIndices.push_back(static_cast<unsigned>(uniforms.scene.size()-1));
            ++uniforms.sceneComponents[matrix < 3 ? matrix : copy.scene == SceneInput::LightCone ? 3 : 4];
        } else if (copy.parameter) {
            const auto* value = copy.parameter->value;
            auto where = std::find_if(uniforms.sources.begin(),uniforms.sources.end(),
                                     [&](const auto& source){return source.value==value;});
            if (where == uniforms.sources.end()) {
                uniforms.sources.emplace_back(value);
                where = std::prev(uniforms.sources.end());
                const auto* domain=value->domain;
                bool known=false;
                for(unsigned index=0;index<uniforms.domainCount;++index)
                    known|=uniforms.domains[index].domain==domain;
                if(!domain)uniforms.domainsComplete=false;
                else if(!known) {
                    if(uniforms.domainCount<uniforms.domains.size())
                        uniforms.domains[uniforms.domainCount++].domain=domain;
                    else uniforms.domainsComplete=false;
                }
            }
            where->copies.push_back({copy.source,copy.destination,copy.kind});
        } else {
            uniforms.values[copy.destination] = Numeric(copy.defaultValue,copy.kind);
        }
    }
    for (auto& source : uniforms.sources) PrepareUniformMatrix(source);
    uniforms.initialized = true;
    return true;
}
void UploadUniforms(NativeDevice* device, gpu::Stage stage, std::span<const float> values) {
    const bool capture = device->uniformCaptureEnabled;
    if (capture) ++device->uniformStatistics.uploadChecks;
    const unsigned index = stage == gpu::Stage::Vertex ? 0 : 1;
    auto& previous = device->uniformValues[index];
    if (device->uniformsForwarded[index] && previous.size() == values.size() &&
        (values.empty() || uniform_equality::Equal(previous.data(),values.data(),values.size_bytes()))) return;
    previous.assign(values.begin(),values.end());
    if (!values.empty()) {
        device->gpu->SetUniforms(stage,std::as_bytes(values));
        if (capture) {
            ++device->uniformStatistics.gpuSetUniforms;
            device->uniformStatistics.uploadBytes += values.size_bytes();
        }
    }
    device->uniformsForwarded[index] = true;
    device->uniformSources[index] = 0;
}
void BindUniforms(NativeDevice* device, MaterialUniforms& uniforms, gpu::Stage stage) {
    const bool capture = device->uniformCaptureEnabled;
    if (capture) ++device->uniformStatistics.calls;
    if (!uniforms.serial) uniforms.serial = device->nextUniformSource++;
    const auto controlWord = ControlWord();
    const bool precisionChanged = uniforms.controlWord != controlWord;
    if (capture) {
        device->uniformStatistics.domainsInvalid += !uniforms.domainsValid;
        device->uniformStatistics.domainsIncomplete += !uniforms.domainsComplete;
        device->uniformStatistics.controlWordReplays += precisionChanged;
    }
    bool changed = uniforms.generation == 0;
    bool noSceneWrites = false;
    std::array<std::uint32_t,2> domainRevisions;
    bool sourcesUnchanged=!precisionChanged && uniforms.domainsValid && uniforms.domainsComplete;
    for(unsigned index=0;index<uniforms.domainCount;++index) {
        const auto& snapshot=uniforms.domains[index];
        const auto revision=snapshot.domain->revision.load(std::memory_order_relaxed);
        domainRevisions[index]=revision;
        sourcesUnchanged &= revision!=ParameterRevisionDomain::invalid && snapshot.revision==revision;
    }
    if (capture) {
        if (sourcesUnchanged) ++device->uniformStatistics.domainsFastHits;
        else {
            ++device->uniformStatistics.domainsFastMisses;
            device->uniformStatistics.sourceRevisionScans += uniforms.sources.size();
        }
    }
    if(!sourcesUnchanged)for (auto& source : uniforms.sources) {
        if (!precisionChanged && source.revision == source.value->revision) continue;
        const bool matrix = DenseUniformMatrix(source);
        if (capture) {
            ++device->uniformStatistics.updatedSources;
            device->uniformStatistics.copiedComponents += matrix ? 16 : source.copies.size();
            if (matrix) {
                ++device->uniformStatistics.denseMatrixSources;
                device->uniformStatistics.denseMatrixTransposeSources +=
                    source.copies.front().source == UniformSource::transposedMatrix;
            }
        }
        if (matrix) {
            const auto& copy = source.copies.front();
            auto* destination = uniforms.values.data() + copy.destination;
            if (copy.source == UniformSource::denseMatrix)
                ReplayUniformMatrix<false>(source.value->bytes.data(),destination);
            else ReplayUniformMatrix<true>(source.value->bytes.data(),destination);
        } else for (const auto& copy : source.copies) {
            unsigned word;
            std::memcpy(&word,source.value->bytes.data()+copy.source*sizeof(word),sizeof(word));
            uniforms.values[copy.destination] = Numeric(word,copy.kind);
        }
        source.revision = source.value->revision;
        changed = true;
    }
    if (precisionChanged || uniforms.sceneRevision != device->sceneRevision) {
        if (!uniforms.scene.empty()) {
            const auto watermark = uniforms.sceneRevision;
            const bool full = precisionChanged || !uniforms.generation || !uniforms.selectiveScene ||
                !device->sceneStampOrderValid || watermark > device->sceneRevision ||
                device->fullSceneChange > watermark;
            unsigned dirtyMatrices = 0;
            if (!full)
                for (unsigned matrix=0;matrix<3;++matrix)
                    if (device->matrixSceneChanges[matrix] > watermark) dirtyMatrices |= 1u << matrix;
            if (capture) {
                device->uniformStatistics.sceneRequestedComponents += uniforms.scene.size();
                if (!full && !uniforms.scene.empty()) ++device->uniformStatistics.sceneSelectiveReplays;
                auto count = uniforms.scene.size();
                if (!full) {
                    count = uniforms.sceneComponents[3];
                    for (unsigned matrix=0;matrix<3;++matrix)
                        if (dirtyMatrices & (1u << matrix)) count += uniforms.sceneComponents[matrix];
                }
                device->uniformStatistics.sceneComponents += count;
            }
            if (full) ReplayFullScene(device,uniforms);
            else {
                noSceneWrites = !changed;
                for (const auto index : uniforms.sceneSelectiveIndices) {
                    const auto& copy = uniforms.scene[index];
                    const unsigned matrix = static_cast<unsigned>(copy.scene)-static_cast<unsigned>(SceneInput::World);
                    // Cosine can publish errno even for unchanged nonfinite inputs.
                    if (copy.scene == SceneInput::LightCone || (matrix < 3 && (dirtyMatrices & (1u << matrix)))) {
                        uniforms.values[copy.destination] = SceneComponent(device,copy);
                        noSceneWrites = false;
                    }
                }
            }
        }
        uniforms.sceneRevision = device->sceneRevision;
        changed |= !uniforms.scene.empty();
    }
    uniforms.controlWord = controlWord;
    if(!sourcesUnchanged) {
        for(unsigned index=0;index<uniforms.domainCount;++index)
            uniforms.domains[index].revision=domainRevisions[index];
        uniforms.domainsValid=true;
    }
    const unsigned index = stage == gpu::Stage::Vertex ? 0 : 1;
    if (noSceneWrites && device->uniformsForwarded[index] &&
        device->uniformSources[index] == uniforms.serial &&
        device->uniformGenerations[index] == uniforms.generation) {
        if (changed) ++uniforms.generation;
        device->uniformGenerations[index] = uniforms.generation;
        if (capture) ++device->uniformStatistics.sourceGenerationHits;
        return;
    }
    if (changed) ++uniforms.generation;
    if (device->uniformsForwarded[index] && device->uniformSources[index] == uniforms.serial &&
        device->uniformGenerations[index] == uniforms.generation) {
        if (capture) ++device->uniformStatistics.sourceGenerationHits;
        return;
    }
    UploadUniforms(device,stage,uniforms.values);
    device->uniformSources[index] = uniforms.serial;
    device->uniformGenerations[index] = uniforms.generation;
}
gpu::Shader* Shader(NativeDevice* device, unsigned index, gpu::Stage stage) {
    auto& cache = device->shaderCache[static_cast<unsigned>(device->activeProfile)];
    if (index < cache.size() && cache[index]) return cache[index].get();
    const auto* variant = assets::ProfileShader(index,device->activeProfile);
    if (!variant) return nullptr;
    if (cache.size() <= index) cache.resize(static_cast<std::size_t>(index)+1);
    if (!cache[index]) {
        const auto& asset = *variant;
        cache[index] = device->gpu->CreateShader({stage,
            ConfiguredRenderBackend() == RenderBackend::Vulkan ? asset.vulkan : asset.opengl,
            std::max(16u, asset.uniformComponents * 4)});
        if (cache[index] && stage == gpu::Stage::Vertex)
            device->RegisterShaderInputs(cache[index].get(),asset.inputs);
    }
    return cache[index].get();
}
MaterialPassState::SceneOverride PrepareSceneOverride(NativeDevice* device,
        const assets::SceneBinding& binding, BoundScalar source) {
    MaterialPassState::SceneOverride prepared{source};
    const auto component = binding.component;
    const auto assign = [&](void* target, unsigned count) {
        if (component < count)
            prepared.word = static_cast<std::byte*>(target)+component*4;
    };
    const auto boolean = [&](bool& target) {
        prepared.boolean = &target;
    };
    using Property=assets::SceneProperty;
    if (binding.index >= 8 && binding.property != Property::World &&
        binding.property != Property::View && binding.property != Property::Projection) return prepared;
    auto& light = device->lights[std::min(binding.index,7u)];
    switch(binding.property) {
    case Property::World: assign(device->matrices[0].data(),16); break;
    case Property::View: assign(device->matrices[1].data(),16); break;
    case Property::Projection: assign(device->matrices[2].data(),16); break;
    case Property::TextureTransform: assign(device->textureMatrices[binding.index].data(),16); break;
    case Property::TextureFactor: assign(&device->textureFactor,1); break;
    case Property::AmbientColour: assign(&device->ambientColour,1); break;
    case Property::Lighting: boolean(device->lighting); break;
    case Property::VertexColour: boolean(device->vertexColour); break;
    case Property::SpecularEnabled: boolean(device->specular); break;
    case Property::TextureCoordinate: assign(&device->textureCoordinates[binding.index],1); break;
    case Property::TextureProjection: assign(&device->textureProjection[binding.index],1); break;
    case Property::MaterialDiffuse: assign(&device->material.diffuse,4); break;
    case Property::MaterialAmbient: assign(&device->material.ambient,4); break;
    case Property::MaterialSpecular: assign(&device->material.specular,4); break;
    case Property::MaterialEmissive: assign(&device->material.emissive,4); break;
    case Property::MaterialPower: assign(&device->material.power,1); break;
    case Property::LightType: assign(&light.kind,1); break;
    case Property::LightDiffuse: assign(&light.diffuse,4); break;
    case Property::LightSpecular: assign(&light.specular,4); break;
    case Property::LightAmbient: assign(&light.ambient,4); break;
    case Property::LightPosition: assign(&light.position,3); break;
    case Property::LightDirection: assign(&light.direction,3); break;
    case Property::LightRange: assign(&light.range,1); break;
    case Property::LightFalloff: assign(&light.falloff,1); break;
    case Property::LightAttenuation: assign(&light.attenuation[0],3); break;
    case Property::LightTheta: assign(&light.innerAngle,1); break;
    case Property::LightPhi: assign(&light.outerAngle,1); break;
    case Property::LightEnabled: boolean(device->lightEnabled[binding.index]); break;
    }
    return prepared;
}
void ApplyScene(NativeDevice* device, const MaterialPassState::SceneOverride& binding) {
    // Read every live source at its original ordered position, even when the
    // authored target was out of range. Targets are inline device-owned fields.
    const auto value = Scalar(binding.source);
    if (binding.boolean) {
        if (*binding.boolean != (value != 0)) {
            *binding.boolean = value != 0;
            device->ChangedScene();
        }
    } else if (binding.word && std::memcmp(binding.word,&value,4) != 0) {
        std::memcpy(binding.word,&value,4);
        device->ChangedScene();
    }
}
void BindTexture(MaterialInstance* material, const BoundTexture& binding) {
    const auto* value = binding.value;
    if (!value) return;
    if (!binding.sampler) {
        SetTexture(material->device,binding.slot,value->texture);
        return;
    }
    auto* texture = binding.texture;
    SetTexture(material->device,binding.slot,texture ? texture->texture : nullptr);
    auto sampler = GetSamplerDesc(material->device,binding.slot);
    if (binding.constantProperties) {
        for (const auto& range : binding.constantRanges) {
            auto* destination = reinterpret_cast<std::byte*>(&sampler) + range.offset;
            const auto* source = reinterpret_cast<const std::byte*>(&binding.constantSampler) + range.offset;
            // Keep the common contiguous address and filter fields as fixed-size copies.
            switch (range.size) {
            case 8:  std::memcpy(destination, source, 8); break;
            case 12: std::memcpy(destination, source, 12); break;
            case 16: std::memcpy(destination, source, 16); break;
            default: std::memcpy(destination, source, range.size); break;
            }
        }
    } else {
        for (const auto& property : binding.properties)
            gpu::Assign(sampler,property.property,Scalar(property.source));
    }
    SetSamplerDesc(material->device,binding.slot,sampler);
}
bool PrepareTextureBinding(MaterialInstance* material,const assets::TextureBinding& binding,
                           GraphicsProfile profile,std::vector<BoundTexture>& output) {
    auto* parameter=Find(material,binding.parameter,profile);
    if (!parameter) return false;
    BoundTexture prepared{binding.slot,parameter->value,binding.sampler,nullptr,{}};
    if (binding.sampler) {
        const auto& description=*parameter->description;
        auto* texture=Find(material,description.texture,profile);
        if (!texture) return false;
        prepared.texture=texture->value;
        prepared.properties.reserve(description.sampler.size());
        // Parameter banks are fixed after preparation. Retain their sources,
        // rather than texture objects or scalar values that change per draw.
        for (const auto& property : description.sampler)
            prepared.properties.push_back({property.property,BindScalar(material,property.value,profile)});
        // Only integer/bool constants can move to preparation. LodBias retains
        // the original per-bind floating assignment, including its FP effects.
        // Mixed/live lists retain every source read and write in authored order.
        static_assert(std::is_standard_layout_v<gpu::SamplerDesc> &&
                      std::is_trivially_copyable_v<gpu::SamplerDesc>);
        std::array<bool,sizeof(gpu::SamplerDesc)> written{};
        prepared.constantProperties = true;
        for (const auto& property : prepared.properties) {
            if (property.source.source) { prepared.constantProperties = false; break; }
            unsigned offset = 0, size = 0;
#define SAMPLER_RANGE(key, field) case gpu::SamplerProperty::key: \
            offset = offsetof(gpu::SamplerDesc,field); \
            size = sizeof(prepared.constantSampler.field); break
            switch (property.property) {
            SAMPLER_RANGE(AddressU,addressU); SAMPLER_RANGE(AddressV,addressV);
            SAMPLER_RANGE(AddressW,addressW); SAMPLER_RANGE(BorderColour,borderColour);
            SAMPLER_RANGE(MagFilter,magFilter); SAMPLER_RANGE(MinFilter,minFilter);
            SAMPLER_RANGE(MipFilter,mipFilter); SAMPLER_RANGE(MinimumLod,minimumLod);
            SAMPLER_RANGE(Anisotropy,anisotropy); SAMPLER_RANGE(Srgb,srgb);
            default: prepared.constantProperties = false; break;
            }
#undef SAMPLER_RANGE
            if (!prepared.constantProperties) break;
            gpu::Assign(prepared.constantSampler,property.property,property.source.value);
            std::fill_n(written.begin()+offset,size,true);
        }
        if (prepared.constantProperties) {
            // Copy only authored fields, never padding or inherited live state.
            // No source is live here, so duplicate integer writes collapse safely.
            for (unsigned offset = 0; offset < written.size();) {
                if (!written[offset]) { ++offset; continue; }
                const auto begin = offset;
                while (offset < written.size() && written[offset]) ++offset;
                prepared.constantRanges.push_back({begin,offset-begin});
            }
        }
    }
    output.push_back(std::move(prepared));
    return true;
}
const assets::Shader* MaterialShader(MaterialInstance* material, unsigned index, GraphicsProfile profile) {
    if (!material->profileExclusive) return assets::ProfileShader(index,profile);
    if (profile != material->restrictedProfile) return nullptr;
    // Exclusive descriptors directly own their authored shader IDs. Preparing
    // one is independent of the transaction gate for the complete profile.
    return assets::PreparedXboxShader(index);
}
bool PrepareProfilePass(MaterialInstance* material, MaterialPassState& pass, GraphicsProfile profile) {
    const auto bank = static_cast<unsigned>(profile);
    if (pass.profilesPrepared[bank]) return true;
    const unsigned shaders[] = {pass.description->vertexShader,pass.description->fragmentShader};
    for (unsigned shader : shaders)
        if (!MaterialShader(material,shader,profile)) return false;
    for (unsigned stage=0;stage<2;++stage) {
        const auto* variant=MaterialShader(material,shaders[stage],profile);
        if (!PrepareUniforms(material->device,material,pass.uniforms[bank][stage],*variant,profile)) return false;
        for (const auto& binding : variant->textures) {
            if (!PrepareTextureBinding(material,binding,profile,pass.shaderTextures[bank])) return false;
        }
    }
    pass.profilesPrepared[bank]=true;
    return true;
}
bool PrepareMaterialPass(MaterialInstance* material, MaterialPassState& pass, GraphicsProfile profile) {
    pass.pipelineInputCache.valid=false;
    pass.pipelineInputCache.integerOnly=false;
    const auto& desc = *pass.description;
    if (!PrepareProfilePass(material,pass,profile)) return false;
    const auto validScalar=[&](const assets::ScalarBinding& binding) {
        auto* parameter=Find(material,binding.parameter,profile);
        return binding.parameter.empty() || (parameter && binding.component<parameter->value->bytes.size()/4);
    };
    for (const auto& binding : desc.pipeline) if (!validScalar(binding.value)) return false;
    for (const auto& binding : desc.samplers) if (!validScalar(binding.value)) return false;
    for (const auto& binding : desc.scene) if (!validScalar(binding.value)) return false;
    for (std::size_t i=0;i<desc.pipeline.size();++i) {
        const auto& binding=desc.pipeline[i];
        // The next integer cull override replaces this field before publication.
        if (binding.property==gpu::PipelineProperty::Cull && i+1<desc.pipeline.size() &&
            desc.pipeline[i+1].property==gpu::PipelineProperty::Cull)
            continue;
        pass.pipeline.push_back({binding.property,BindScalar(material,binding.value,profile)});
    }
    for (const auto& binding : desc.samplers)
        pass.samplers.push_back({binding.slot,binding.property,BindScalar(material,binding.value,profile)});
    for (const auto& binding : desc.scene)
        pass.scene.push_back(PrepareSceneOverride(material->device,binding,
            BindScalar(material,binding.value,profile)));
    for (const auto& binding : desc.textures) {
        if (!PrepareTextureBinding(material,binding,profile,pass.textures)) return false;
    }
    auto& cache=pass.pipelineInputCache;
    cache.valid=false;
    cache.bindingProfile=profile;
    cache.integerOnly=!pass.pipeline.empty();
    gpu::PipelineState scratch{};
    for (const auto& binding : pass.pipeline) {
        const bool integer=gpu::VisitPipelineProperty(scratch,binding.property,[](const auto& field) {
            using Field=std::remove_cvref_t<decltype(field)>;
            return std::is_integral_v<Field> || std::is_enum_v<Field>;
        });
        cache.integerOnly=cache.integerOnly && integer;
    }
    cache.words.clear();
    cache.dynamic.clear();
    if (cache.integerOnly) {
        cache.words.reserve(pass.pipeline.size());
        for (std::size_t index=0;index<pass.pipeline.size();++index) {
            const auto& source=pass.pipeline[index].source;
            cache.words.push_back(source.value);
            if (source.source) cache.dynamic.push_back({index,source.source});
        }
    }
    return true;
}
const assets::TechniqueDesc* TechniqueDescription(MaterialInstance* material,
        const MaterialTechniqueState& technique, GraphicsProfile profile, bool authored = false) {
    const bool privatePhase = material->preparedShadow.get() == &technique ||
        material->preparedMirror.get() == &technique;
    return authored || privatePhase ? technique.description : material->profileExclusive
        ? (profile == material->restrictedProfile ? technique.description : nullptr)
        : assets::ProfileTechnique(technique.description,profile);
}
bool PrepareMaterialTechnique(MaterialInstance* material, MaterialTechniqueState& technique,
                              GraphicsProfile profile, bool authored = false) {
    const auto bank = static_cast<unsigned>(profile);
    if (technique.profilesPrepared[bank]) return true;
    if (!PrepareParameterBank(material,profile)) return false;
    const auto* description = TechniqueDescription(material,technique,profile,authored);
    if (!description) return false;
    // Build privately: failed preparation must not replace a live pass vector
    // or invalidate a previously published pass/technique handle.
    std::vector<MaterialPassState> prepared;
    prepared.reserve(description->passes.size());
    std::array<bool,gpu::PipelineWordCount> owned{};
    unsigned char ownedScene = 0;
    for (const auto& passDescription : description->passes) {
        MaterialPassState pass{&passDescription};
        if (!PrepareMaterialPass(material,pass,profile)) return false;
        for (const auto& binding : passDescription.pipeline) {
            const auto index = static_cast<unsigned>(binding.property);
            if (index < owned.size()) owned[index] = true;
        }
        for (const auto& binding : passDescription.scene) {
            switch (binding.property) {
            case assets::SceneProperty::TextureFactor: ownedScene |= MaterialTechniqueState::OwnTextureFactor; break;
            case assets::SceneProperty::AmbientColour: ownedScene |= MaterialTechniqueState::OwnAmbientColour; break;
            case assets::SceneProperty::Lighting: ownedScene |= MaterialTechniqueState::OwnLighting; break;
            case assets::SceneProperty::VertexColour: ownedScene |= MaterialTechniqueState::OwnVertexColour; break;
            case assets::SceneProperty::SpecularEnabled: ownedScene |= MaterialTechniqueState::OwnSpecularEnabled; break;
            default: break;
            }
        }
        prepared.push_back(std::move(pass));
    }
    technique.Passes(profile) = std::move(prepared);
    technique.ownedPipeline[bank] = owned;
    technique.ownedScene[bank] = ownedScene;
    technique.profilesPrepared[bank] = true;
    return true;
}
// ASI 100324b6 selects RenderLightAlphaTex for all owners that expose it,
// then falls back to ZPrePass. Bone has its own RenderLightSkinned selection.
// Cache the exact authored phase before activation without adding PC handles.
bool PrepareShadowTechnique(MaterialInstance* material, GraphicsProfile profile) {
    if (profile != GraphicsProfile::Xbox360 || material->preparedShadow) return true;
    const assets::TechniqueDesc* phase = nullptr;
    if (material->profileExclusive) {
        phase=assets::PreparedXboxExclusiveDepthTechnique(material->description);
        if (!phase) return true; // Only the catalog's explicit source owners participate.
    } else if (material->description->name == "worldbone") {
        const auto* source=assets::PreparedXboxMaterialDesc(material->description);
        if (!source) return false;
        for (const auto& technique:source->techniques)
            if (technique.name=="RenderLightSkinned") { phase=&technique; break; }
        if (!phase) return false;
    } else {
        phase=assets::PreparedXboxMaterialDepthTechnique(material->description);
        if (!phase) return true; // Inherited or source owner without this phase.
    }
    auto prepared=std::make_unique<MaterialTechniqueState>(material->device,phase,material);
    if (!material->deferredTechniques && !PrepareMaterialTechnique(material,*prepared,profile,true)) return false;
    material->preparedShadow=std::move(prepared);
    return true;
}

bool PrepareMirrorTechnique(MaterialInstance* material, GraphicsProfile profile) {
    if (profile != GraphicsProfile::Xbox360 || material->profileExclusive ||
        material->preparedMirror || material->description->name != "car") return true;
    // X360Stuff DrawRVM (0x100340D0) uses the authored car "rvm" phase.
    // Prepare it privately before activation; it has no retail technique handle.
    const auto* source = assets::PreparedXboxMaterialDesc(material->description);
    if (!source) return false;
    for (const auto& phase : source->techniques) {
        if (phase.name != "rvm") continue;
        auto prepared = std::make_unique<MaterialTechniqueState>(material->device, &phase, material);
        if (!material->deferredTechniques && !PrepareMaterialTechnique(material, *prepared, profile, true)) return false;
        material->preparedMirror = std::move(prepared);
        return true;
    }
    return false;
}

bool ApplyMaterialPass(MaterialInstance* material) {
    if (!material->pass) return false;
    auto* device = material->device;
    auto& pass = *material->pass;
    const auto drawProfile=DrawProfile(material);
    const auto bank = static_cast<unsigned>(drawProfile);
    if (!PrepareProfilePass(material,pass,drawProfile)) return false;
    pass.boundProfile=drawProfile;
    if (pass.description->overridesVertexLayout)
        ::nfs::platform::render::native::SetSurfaceVertexLayout(device,pass.description->vertexLayout);
    auto& cache=pass.pipelineInputCache;
    if (cache.integerOnly && !material->isolatedNativeProfile && cache.bindingProfile==device->activeProfile && cache.words.size()==pass.pipeline.size() &&
        device->pipelineInputOrderValid && device->pipelineForwarded &&
        device->pipelineHasNoNaNs && !device->pipeline.blend.srgbWrite) {
        const auto entryEpoch=device->pipelineInputEpoch;
        const auto entryGeneration=device->pipelineInputGeneration;
        const auto entryProfile=device->activeProfile;
        const auto serial=++cache.serial;
        bool same=cache.valid && cache.owner==device && cache.epoch==entryEpoch &&
            cache.generation==entryGeneration && cache.profile==entryProfile;
        // BindScalar targets and constants are immutable after publication. The
        // plan retains authored dynamic order; every live source is read once.
        for (const auto& input : cache.dynamic) {
            const auto word=Scalar({input.source,0});
            auto& previous=cache.words[input.index];
            if (previous!=word) {
                same=false;
                previous=word;
            }
        }
        if (same) {
            // The epoch and input proof already certifies every integer field.
            // Replay the original floating equality boundary without that scan.
            if (!KnownPipelineFloatEquality(device->pipeline,device->pipeline))
                SetPipeline(device,device->pipeline);
        } else {
            auto pipeline=device->pipeline;
            for (std::size_t index=0;index<pass.pipeline.size();++index)
                gpu::Assign(pipeline,pass.pipeline[index].property,cache.words[index]);
            SetPipeline(device,pipeline);
            // Do not certify an outer result over a reentrant native change.
            const bool stable=cache.serial==serial && device->pipelineInputGeneration==entryGeneration &&
                device->activeProfile==entryProfile && device->pipelineInputOrderValid &&
                (device->pipelineInputEpoch==entryEpoch || device->pipelineInputEpoch==entryEpoch+1) &&
                device->pipelineForwarded && !pipeline.blend.srgbWrite && device->pipelineHasNoNaNs &&
                std::memcmp(&device->pipeline,&pipeline,sizeof(pipeline))==0;
            if (stable) {
                cache.owner=device;
                cache.epoch=device->pipelineInputEpoch;
                cache.generation=entryGeneration;
                cache.profile=entryProfile;
                cache.valid=true;
            } else cache.valid=false;
        }
    } else {
        cache.valid=false;
        auto pipeline = device->pipeline;
        for (const auto& binding : pass.pipeline) gpu::Assign(pipeline,binding.property,Scalar(binding.source));
        SetPipeline(device,pipeline);
    }
    for (const auto& binding : pass.scene) ApplyScene(device,binding);
    for (const auto& binding : pass.samplers) {
        auto sampler = GetSamplerDesc(device,binding.slot);
        gpu::Assign(sampler,binding.property,Scalar(binding.source));
        SetSamplerDesc(device,binding.slot,sampler);
    }
    for (const auto& binding : pass.textures) BindTexture(material,binding);
    for (const auto& binding : pass.shaderTextures[bank]) BindTexture(material,binding);
    auto* vertex = MaterialGpuShader(material,pass.description->vertexShader,gpu::Stage::Vertex);
    auto* fragment = MaterialGpuShader(material,pass.description->fragmentShader,gpu::Stage::Fragment);
    if (!vertex || !fragment) return false;
    device->shaders = {vertex,fragment};
    device->activePass = &pass;
    BindUniforms(device,pass.uniforms[bank][0],gpu::Stage::Vertex);
    BindUniforms(device,pass.uniforms[bank][1],gpu::Stage::Fragment);
    device->gpu->SetShaders(vertex,fragment);
    return true;
}
bool DenseValueSource(const MaterialParameterState* parameter, const void* data, unsigned size) {
    const auto source = reinterpret_cast<std::uintptr_t>(data);
    const auto target = reinterpret_cast<std::uintptr_t>(parameter->value->bytes.data());
    return source == target || (source > target ? source-target : target-source) >= size;
}
bool SetValue(MaterialParameterState* parameter, const void* data, unsigned size) {
    if (!parameter || !data || size > parameter->value->bytes.size()) return false;
    if (size && std::memcmp(parameter->value->bytes.data(),data,size) != 0) {
        std::memcpy(parameter->value->bytes.data(),data,size);
        parameter->value->Changed();
    }
    return true;
}
} // namespace

const XboxMaterialParameters* XboxMaterialParameterHandles(Material* material) {
    if (!material) return nullptr;
    auto* instance=reinterpret_cast<MaterialInstance*>(material);
    return &instance->parameterBanks[static_cast<unsigned>(ParameterProfile(instance))].xboxParameters;
}
const GrassMaterialHandles* GrassMaterialParameterHandles(Material* material) {
    if (!material) return nullptr;
    auto* instance=reinterpret_cast<MaterialInstance*>(material);
    return &instance->parameterBanks[static_cast<unsigned>(ParameterProfile(instance))].grassHandles;
}

long RequestGraphicsProfile(void* context, GraphicsProfile profile) {
    if (!context || static_cast<unsigned>(profile) >= 3) return Invalid;
    detail::ScopedNativeFpEnvironment fp;
    auto* device = static_cast<NativeDevice*>(context);
    if (device->inFrame || device->activePass || device->imagePassActive ||
        device->profileCallbackActive || device->profileLifecycleNotifying) return Invalid;
    // A new request cancels any previously prepared, unpublished selection.
    device->profilePending = false;
    device->pendingProfile = profile;
    if (profile == GraphicsProfile::Xbox360 &&
        (!device->profilePreparationCallback || !device->profileCommitCallback)) return 1;
    if (device->profilePreparationCallback) {
        ProfilePreparation state = ProfilePreparation::Failed;
        device->profileCallbackActive = true;
        WithRuntimeCleanup([&] { state = device->profilePreparationCallback(context,profile); },
                           [&] { device->profileCallbackActive = false; });
        if (state == ProfilePreparation::Pending) return 1;
        if (state != ProfilePreparation::Ready) return Failed;
    }
    const auto bankIndex = static_cast<unsigned>(profile);
    if (!device->profileReady[bankIndex]) {
        const auto baseline = assets::Shaders();
        std::vector<int> stages(baseline.size(),-1);
        bool valid = true, missingShader = false;
        const auto use = [&](unsigned index,gpu::Stage stage) {
            const auto value = static_cast<int>(stage);
            if (!assets::ProfileShader(index,profile)) {
                LogWarn("Graphics profile %u unavailable: missing shader %u",bankIndex,index);
                missingShader=true;
                return;
            }
            if (index >= stages.size()) stages.resize(static_cast<std::size_t>(index)+1,-1);
            if (stages[index] >= 0 && stages[index] != value) valid=false;
            else stages[index]=value;
        };
        const auto catalog = profile == GraphicsProfile::Xbox360 ? assets::XboxMaterials() : assets::Materials();
        for (const auto& material : catalog)
            for (const auto& technique : material.techniques) {
                const auto* variant = profile == GraphicsProfile::Xbox360
                    ? &technique : assets::ProfileTechnique(&technique,profile);
                if (!variant) {
                    LogWarn("Graphics profile %u unavailable: missing technique %.*s/%.*s",
                        bankIndex,static_cast<int>(material.name.size()),material.name.data(),
                        static_cast<int>(technique.name.size()),technique.name.data());
                    return static_cast<long>(RenderStatus::Unsupported);
                }
                for (const auto& pass : variant->passes) {
                    use(pass.vertexShader,gpu::Stage::Vertex);
                    use(pass.fragmentShader,gpu::Stage::Fragment);
                }
            }
        if (profile==GraphicsProfile::Xbox360) {
            // Inherited PC effects remain live owners in Xbox, although their
            // descriptors are deliberately absent from the authored Xbox catalog.
            const auto owners=assets::Materials();
            const auto sources=assets::XboxMaterialSources();
            if (sources.size()!=owners.size()) return Invalid;
            for (unsigned owner=0;owner<owners.size();++owner) {
                if (sources[owner].origin!=assets::XboxMaterialOrigin::Inherited) continue;
                for (const auto& technique:owners[owner].techniques) {
                    if (assets::ProfileTechnique(&technique,profile)!=&technique) return Invalid;
                    for (const auto& pass:technique.passes) {
                        use(pass.vertexShader,gpu::Stage::Vertex);
                        use(pass.fragmentShader,gpu::Stage::Fragment);
                    }
                }
            }
        }
        use(assets::GammaVertex(),gpu::Stage::Vertex);
        use(assets::GammaFragment(),gpu::Stage::Fragment);
        use(assets::ImmediateVertex(),gpu::Stage::Vertex);
        use(assets::ImmediateFragment(),gpu::Stage::Fragment);
        if (missingShader) return static_cast<long>(RenderStatus::Unsupported);
        if (!valid) return Invalid;
        // Validate the entire variant before allocating any GPU object.
        for (unsigned index=0;index<stages.size();++index) {
            if (stages[index] < 0) continue;
            const auto* variant = assets::ProfileShader(index,profile);
            if (!variant || variant->uniformComponents > 1024 ||
                (ConfiguredRenderBackend()==RenderBackend::Vulkan ? variant->vulkan : variant->opengl).empty()) {
                LogWarn("Graphics profile %u unavailable: missing or incompatible shader %u",bankIndex,index);
                return static_cast<long>(RenderStatus::Unsupported);
            }
        }
        auto& bank = device->shaderCache[bankIndex];
        std::vector<std::unique_ptr<gpu::Shader>> prepared(stages.size());
        for (unsigned index=0;index<stages.size();++index) {
            if (stages[index] < 0 || (index < bank.size() && bank[index])) continue;
            const auto& variant = *assets::ProfileShader(index,profile);
            prepared[index] = device->gpu->CreateShader({static_cast<gpu::Stage>(stages[index]),
                ConfiguredRenderBackend()==RenderBackend::Vulkan ? variant.vulkan : variant.opengl,
                std::max(16u,variant.uniformComponents*4)});
            if (!prepared[index]) {
                LogWarn("Graphics profile %u preparation failed: shader %u",bankIndex,index);
                return Failed;
            }
        }
        bank.resize(stages.size());
        for (unsigned index=0;index<prepared.size();++index) {
            if (!prepared[index]) continue;
            bank[index]=std::move(prepared[index]);
            if (stages[index] == static_cast<int>(gpu::Stage::Vertex))
                device->RegisterShaderInputs(bank[index].get(),assets::ProfileShader(index,profile)->inputs);
        }
        device->profileReady[bankIndex]=true;
    }
    for (auto* material : device->materials) {
        if (material->profileExclusive && material->restrictedProfile != profile) continue;
        // The successful preparation callback owns this graph through HDR/VT,
        // never through an empty stock material pass or a generic missing route.
        if (DelegatedTreatmentGraph(material,profile)) continue;
        for (auto& technique : material->techniques)
            if (!PrepareMaterialTechnique(material,technique,profile)) return Failed;
        if (!PrepareShadowTechnique(material,profile) ||
            !PrepareMirrorTechnique(material,profile)) return Failed;
        // Full-profile publication retains its eager readiness contract even
        // for scene owners whose initial isolated draw plans were deferred.
        if (profile == GraphicsProfile::Xbox360)
            for (auto* phase : {material->preparedShadow.get(),material->preparedMirror.get()})
                if (phase && !PrepareMaterialTechnique(material,*phase,profile,true)) return Failed;
    }
    for (unsigned stage=0;stage<2;++stage) {
        auto*& uniforms=device->immediateUniforms[bankIndex][stage];
        if (uniforms) continue;
        const unsigned shader=stage==0 ? assets::ImmediateVertex() : assets::ImmediateFragment();
        uniforms=new MaterialUniforms;
        PrepareUniforms(device,nullptr,*uniforms,*assets::ProfileShader(shader,profile));
    }
    device->pendingProfile=profile;
    device->profilePending=true;
    return 0;
}
GraphicsProfile ActiveGraphicsProfile(void* context) {
    return context ? static_cast<NativeDevice*>(context)->activeProfile : GraphicsProfile::PC;
}
long SetGraphicsProfileCallbacks(void* context, ProfilePreparationCallback prepare,
                                 ProfileCommitCallback commit) {
    if (!context || (prepare == nullptr) != (commit == nullptr)) return Invalid;
    auto* device = static_cast<NativeDevice*>(context);
    if (device->inFrame || device->activePass || device->imagePassActive ||
        device->profileCallbackActive || device->profileLifecycleNotifying) return Invalid;
    if (prepare && device->profilePreparationCallback &&
        (prepare != device->profilePreparationCallback || commit != device->profileCommitCallback))
        return Invalid;
    device->profilePreparationCallback = prepare;
    device->profileCommitCallback = commit;
    if (!prepare) device->profilePending = false;
    return 0;
}
bool GraphicsProfileCoordinatorRegistered(void* context) {
    if (!context) return false;
    const auto* device=static_cast<const NativeDevice*>(context);
    return device->profilePreparationCallback && device->profileCommitCallback;
}
long SetProfileLifecycleCallback(void* context, ProfileLifecycleCallback callback, void* payload) {
    if (!context) return Invalid;
    auto* device=static_cast<NativeDevice*>(context);
    if (device->imagePassActive || device->profileLifecycleNotifying) return Invalid;
    if (callback && device->profileLifecycleCallback &&
        (callback!=device->profileLifecycleCallback || payload!=device->profileLifecyclePayload)) return Invalid;
    device->profileLifecycleCallback=callback;
    device->profileLifecyclePayload=callback ? payload : nullptr;
    return 0;
}
long PrepareImageResources(void* context, std::span<void* const> inputs,
                           ImagePassCallback callback, void* user) {
    if (!context || !callback) return Invalid;
    detail::ScopedNativeFpEnvironment fp;
    auto* device = static_cast<NativeDevice*>(context);
    if (device->inFrame || device->activePass || device->imagePassActive ||
        device->profileLifecycleNotifying) return Invalid;
    struct Hold {
        NativeDevice* device;
        std::vector<Object*> inputs;
        explicit Hold(NativeDevice* value) : device(value) { Retain(device); }
        void Cleanup() {
            if (!device) return;
            for (auto* input : inputs) Release(input);
            std::vector<Object*>().swap(inputs);
            device->imagePassActive = false;
            auto* held = device;
            device = nullptr;
            Release(held);
        }
        ~Hold() { Cleanup(); }
    } held(device);
    std::vector<gpu::Surface> resolved;
    resolved.reserve(inputs.size());
    held.inputs.reserve(inputs.size());
    for (auto* handle : inputs) {
        if (!handle) { resolved.push_back({}); continue; }
        auto* object = static_cast<Object*>(handle);
        gpu::Surface surface{};
        if (object->kind == Kind::Texture) {
            auto* texture = static_cast<Texture*>(object);
            if (texture->context != device->gpu) return Invalid;
            surface = {texture->image.get()};
        } else if (object->kind == Kind::Surface) {
            auto* nativeSurface = static_cast<Surface*>(object);
            if (nativeSurface->context != device->gpu) return Invalid;
            surface = nativeSurface->gpu;
        } else return Invalid;
        Retain(object);
        held.inputs.push_back(object);
        resolved.push_back(surface);
    }
    device->imagePassActive = true;
    long result = Failed;
    device->mappedLayoutForwarded = false;
    WithRuntimeCleanup([&] { result = callback(*device->gpu,resolved,user) ? 0 : Failed; }, [&] {
        device->mappedLayoutForwarded = false;
        std::vector<gpu::Surface>().swap(resolved);
        held.Cleanup();
    });
    return result;
}

long RunImagePass(void* context, std::span<void* const> inputs, ImagePassCallback callback, void* user) {
    if (!context || !callback) return Invalid;
    detail::ScopedNativeFpEnvironment fp;
    auto* device=static_cast<NativeDevice*>(context);
    if (!device->inFrame || device->activePass || device->imagePassActive) return Invalid;
    struct Restore {
        NativeDevice* device;
        std::vector<Object*> held;
        bool active=false;
        explicit Restore(NativeDevice* value) : device(value) { Retain(device); }
        void Cleanup() {
            if (!device) return;
            if (active) {
                auto& gpu=*device->gpu;
                // Raw passes may still sample the native target. Drop their
                // bindings before restoring that image as a render attachment.
                for (unsigned slot=0;slot<device->textures.size();++slot)
                    gpu.SetTexture(slot,nullptr);
                gpu.SetTarget(device->colour,device->depth);
                gpu.SetViewport(device->viewport);
                gpu.SetPipelineState(device->pipeline);
                for (unsigned slot=0;slot<device->textures.size();++slot) {
                    auto* texture=device->textures[slot];
                    gpu.SetTexture(slot,texture ? texture->image.get() : nullptr);
                    gpu.SetSampler(slot,device->samplers[slot]);
                }
                gpu.SetShaders(device->shaders[0],device->shaders[1]);
                device->ForwardVertexLayout(device->mappedAttributesValid ? device->drawAttributes : device->attributes);
                for (unsigned stream=0;stream<device->streams.size();++stream) {
                    auto* buffer=device->streams[stream];
                    gpu.SetVertexStream(stream,buffer ? buffer->gpu.get() : nullptr,
                        device->streamOffsets[stream],device->streamStrides[stream]);
                }
                gpu.SetIndexBuffer(device->indices ? device->indices->gpu.get() : nullptr,
                    device->indices && device->indices->wide);
                for (unsigned stage=0;stage<2;++stage)
                    gpu.SetUniforms(static_cast<gpu::Stage>(stage),std::as_bytes(std::span(device->uniformValues[stage])));
                // The native draw context was never changed. Force its next
                // forwarding pass to verify every state touched by raw GPU work.
                device->PipelineInputInvalidated();
                device->pipelineForwarded=false;
                device->samplersForwarded.fill(false);
                device->uniformsForwarded.fill(false);
                device->uniformSources.fill(0);
                device->mappedAttributesValid=false;
                ++device->effectStateRevision;
                device->imagePassActive=false;
            }
            for (auto* object : held) Release(object);
            std::vector<Object*>().swap(held);
            auto* retained = device;
            device = nullptr;
            Release(retained);
        }
        ~Restore() { Cleanup(); }
    } restore(device);
    std::vector<gpu::Surface> resolved;
    resolved.reserve(inputs.size());
    restore.held.reserve(inputs.size());
    for (auto* handle : inputs) {
        if (!handle) { resolved.push_back({}); continue; }
        auto* object=static_cast<Object*>(handle);
        Texture* texture=nullptr;
        gpu::Surface surface{};
        if (object->kind==Kind::Texture) {
            texture=static_cast<Texture*>(object);
            if (texture->context!=device->gpu) return Invalid;
            surface={texture->image.get()};
        } else if (object->kind==Kind::Surface) {
            auto* nativeSurface=static_cast<Surface*>(object);
            if (nativeSurface->context!=device->gpu) return Invalid;
            texture=nativeSurface->texture;
            surface=nativeSurface->gpu;
        } else return Invalid;
        restore.held.push_back(object);
        Retain(object);
        resolved.push_back(surface);
        // A raw pass may write any of its 2D targets. Volume inputs are sampled
        // only and cannot enter the backend's 2D surface write/readback path.
        if (texture && texture->image->desc.depth==1)
            std::fill(texture->valid.begin(),texture->valid.end(),false);
    }
    device->imagePassActive=restore.active=true;
    long result = Failed;
    device->mappedLayoutForwarded = false;
    WithRuntimeCleanup([&] { result = callback(*device->gpu,resolved,user) ? 0 : Failed; }, [&] {
        device->mappedLayoutForwarded = false;
        std::vector<gpu::Surface>().swap(resolved);
        restore.Cleanup();
    });
    return result;
}

void SetSurfaceTint(void* device, unsigned colour) {
    auto* d = static_cast<NativeDevice*>(device);
    if (d->textureFactor != colour) { d->textureFactor = colour; d->ChangedScene(); }
}
void SetAmbientColour(void* device, unsigned colour) {
    auto* d = static_cast<NativeDevice*>(device);
    if (d->ambientColour != colour) { d->ambientColour = colour; d->ChangedScene(); }
}
void SetSceneLighting(void* device, bool lighting, bool vertexColour, bool specular) {
    auto* d = static_cast<NativeDevice*>(device);
    if (d->lighting != lighting || d->vertexColour != vertexColour || d->specular != specular) {
        d->lighting = lighting; d->vertexColour = vertexColour; d->specular = specular; d->ChangedScene();
    }
}
void SetTextureCoordinates(void* device, unsigned stage, unsigned coordinates, unsigned projection) {
    auto* d = static_cast<NativeDevice*>(device);
    if (stage >= d->textureCoordinates.size()) return;
    if (d->textureCoordinates[stage] != coordinates || d->textureProjection[stage] != projection) {
        d->textureCoordinates[stage] = coordinates; d->textureProjection[stage] = projection; d->ChangedScene();
    }
}
long SetTextureProjection(void* context, unsigned unit, TextureProjection projection) {
    if (unit>=8) return Invalid;
    auto* device = static_cast<NativeDevice*>(context);
    SetTextureCoordinates(device,unit,device->textureCoordinates[unit],static_cast<unsigned>(projection));
    return 0;
}
long ResetSurfaceSampling(void* context, unsigned unit) {
    if (unit>=8) return Invalid;
    SetTextureCoordinates(context,unit,unit,static_cast<unsigned>(TextureProjection::Disabled));
    return 0;
}
long SetSceneMatrix(void* context, SceneMatrix kind, unsigned index, const void* matrix) {
    if (!matrix || (kind == SceneMatrix::Texture && index>=8)) return Invalid;
    auto* device = static_cast<NativeDevice*>(context);
    auto& target = kind == SceneMatrix::Texture ? device->textureMatrices[index]
        : device->matrices[static_cast<unsigned>(kind)];
    if (std::memcmp(target.data(),matrix,64) != 0) {
        std::memcpy(target.data(),matrix,64);
        device->ChangedScene(kind == SceneMatrix::Texture ? 3u : static_cast<unsigned>(kind));
    }
    return 0;
}
long SetSurfaceLighting(void* context, const SurfaceLighting& lighting) {
    auto* device = static_cast<NativeDevice*>(context);
    if (std::memcmp(&device->material,&lighting,sizeof(lighting)) != 0) {
        device->material = lighting;
        device->ChangedScene();
    }
    return 0;
}
long SetSceneLight(void* context, unsigned index, const SceneLight& light) {
    if (index>=8) return Invalid;
    auto* device = static_cast<NativeDevice*>(context);
    if (std::memcmp(&device->lights[index],&light,sizeof(light)) != 0) {
        device->lights[index] = light;
        device->ChangedScene();
    }
    return 0;
}
long EnableSceneLight(void* context, unsigned index, bool enabled) {
    if (index>=8) return Invalid;
    auto* device = static_cast<NativeDevice*>(context);
    if (device->lightEnabled[index] != enabled) {
        device->lightEnabled[index] = enabled;
        device->ChangedScene();
    }
    return 0;
}
long SetSurfaceVertexLayout(void* context, SurfaceVertexLayout layout) {
    auto* device = static_cast<NativeDevice*>(context);
    if (device->cachedLayoutValid && device->cachedLayout == layout &&
        device->cachedLayoutRevision == device->attributesRevision) {
        device->ForwardVertexLayout(device->attributes);
        return 0;
    }
    device->cachedLayoutValid = false;
    device->attributes.clear();
    device->semantics.clear();
    unsigned offset = 0;
    const auto append = [&](unsigned components, gpu::VertexAttribute::Type type,
                            bool normalized, bool bgra, unsigned semantic, unsigned index) {
        device->attributes.push_back({0,offset,static_cast<unsigned>(device->attributes.size()),
                                       components,type,normalized,bgra});
        device->semantics.emplace_back(semantic,index);
        offset += components*(type == gpu::VertexAttribute::Type::Float ? 4 : 1);
    };
    using Layout=SurfaceVertexLayout;
    device->transformed = layout == Layout::ScreenColourUv2;
    append(device->transformed ? 4 : 3,gpu::VertexAttribute::Type::Float,false,false,device->transformed ? 9 : 0,0);
    if (layout == Layout::PositionNormalColourUv2) append(3,gpu::VertexAttribute::Type::Float,false,false,3,0);
    append(4,gpu::VertexAttribute::Type::Byte,true,true,10,0);
    const unsigned coordinates = layout == Layout::PositionColourFourUv2 ? 4 :
                                 layout == Layout::PositionColourTwoUv2 ? 2 : 1;
    const unsigned components = layout == Layout::PositionColourUv3 ? 3 : layout == Layout::PositionColourUv4 ? 4 : 2;
    for (unsigned index=0;index<coordinates;++index) append(components,gpu::VertexAttribute::Type::Float,false,false,5,index);
    device->ChangedAttributes();
    device->ChangedScene();
    device->cachedLayout = layout;
    device->cachedLayoutRevision = device->attributesRevision;
    device->cachedLayoutValid = true;
    device->ForwardVertexLayout(device->attributes);
    return 0;
}
namespace {
bool PrepareDraw(NativeDevice* device) {
    auto* vertex = device->shaders[0];
    auto* fragment = device->shaders[1];
    if (!vertex) vertex = Shader(device,assets::ImmediateVertex(),gpu::Stage::Vertex);
    if (!fragment) fragment = Shader(device,assets::ImmediateFragment(),gpu::Stage::Fragment);
    if (!vertex || !fragment) return false;
    const bool remap = !device->mappedAttributesValid || device->mappedVertex != vertex ||
                       device->mappedAttributesRevision != device->attributesRevision;
    if (remap) {
        device->mappedLayoutForwarded = false;
        device->mappedAttributesValid = false;
        const auto found = device->shaderInputs.find(vertex);
        if (found == device->shaderInputs.end()) return false;
        auto& plan = found->second;
        const bool cacheable = plan.inputs.size() <= plan.sources.size() &&
            device->semantics.size() <= plan.sources.size();
        const bool reuse = cacheable && plan.valid && plan.revision == device->attributesRevision;
        if (!reuse) plan.valid = false;
        auto& layout = device->drawAttributes;
        layout.clear();
        for (std::size_t index=0;index<plan.inputs.size();++index) {
            const auto& input = plan.inputs[index];
            unsigned sourceIndex;
            if (reuse) {
                sourceIndex = plan.sources[index];
                if (sourceIndex == 255) continue;
            } else {
                auto source = std::find(device->semantics.begin(),device->semantics.end(),
                                        std::pair{input.usage,input.index});
                // A projected screen position and a world position share an authored
                // position input; the draw context determines its transformation.
                if (source == device->semantics.end() && input.usage == 0)
                    source = std::find(device->semantics.begin(),device->semantics.end(),std::pair{9u,input.index});
                if (source == device->semantics.end()) {
                    if (input.optional) {
                        if (cacheable) plan.sources[index] = 255;
                        continue;
                    }
                    const unsigned bit = 1u << input.location;
                    auto& reported = device->reportedMissingInputs[vertex];
                    if (!(reported & bit)) {
                        std::string_view owner = "none", technique = "none";
                        for (const auto* material : device->materials) {
                            if (!device->activePass || material->pass != device->activePass) continue;
                            owner = material->description->name;
                            if (material->drawTechnique) technique = material->drawTechnique->description->name;
                            break;
                        }
                        int shaderIndex = -1;
                        const auto& bank = device->shaderCache[static_cast<unsigned>(device->activeProfile)];
                        for (unsigned index=0;index<bank.size();++index)
                            if (bank[index].get() == vertex) { shaderIndex = static_cast<int>(index); break; }
                        LogError("Missing vertex attribute: semantic=%u index=%u location=%u material=%.*s technique=%.*s vertexShader=%d profile=%u",
                            input.usage,input.index,input.location,
                            static_cast<int>(owner.size()),owner.data(),
                            static_cast<int>(technique.size()),technique.data(),shaderIndex,
                            static_cast<unsigned>(device->activeProfile));
                        reported |= bit;
                    }
                    return false;
                }
                sourceIndex = static_cast<unsigned>(source-device->semantics.begin());
                if (cacheable) plan.sources[index] = static_cast<unsigned char>(sourceIndex);
            }
            auto attribute = device->attributes[sourceIndex];
            attribute.location = input.location;
            layout.push_back(attribute);
        }
        // Publish only a fully resolved mapping. Attributes themselves remain
        // live, including offsets/formats replaced under a new declaration.
        if (cacheable) { plan.revision = device->attributesRevision; plan.valid = true; }
        device->mappedVertex = vertex;
        device->mappedAttributesRevision = device->attributesRevision;
        device->mappedAttributesValid = true;
    }
    for (unsigned index=0;index<2;++index) {
        const auto stage = index == 0 ? gpu::Stage::Vertex : gpu::Stage::Fragment;
        if (device->activePass) {
            BindUniforms(device,device->activePass->uniforms[static_cast<unsigned>(device->activePass->boundProfile)][index],stage);
        } else if (!device->shaders[index]) {
            auto*& uniforms = device->immediateUniforms[static_cast<unsigned>(device->activeProfile)][index];
            if (!uniforms) {
                uniforms = new MaterialUniforms;
                const auto shader = index == 0 ? assets::ImmediateVertex() : assets::ImmediateFragment();
                const auto* variant=assets::ProfileShader(shader,device->activeProfile);
                if (!variant) return false;
                PrepareUniforms(device,nullptr,*uniforms,*variant);
            }
            BindUniforms(device,*uniforms,stage);
        }
    }
    if (!device->cacheMappedLayout || !device->mappedLayoutForwarded)
        device->ForwardVertexLayout(device->drawAttributes,true);
    device->gpu->SetShaders(vertex,fragment);
    return true;
}
} // namespace

} // namespace nfs::platform::render::native

namespace nfs::platform::render {
namespace {
native::MaterialInstance* Instance(Material* material) {
    return reinterpret_cast<native::MaterialInstance*>(material);
}
native::MaterialParameterState* Parameter(MaterialParameter* parameter) {
    return reinterpret_cast<native::MaterialParameterState*>(parameter);
}
native::MaterialTechniqueState* Technique(MaterialTechnique* technique) {
    return reinterpret_cast<native::MaterialTechniqueState*>(technique);
}
}
long CreateSharedMaterialParameters(SharedMaterialParameters** out) {
    if (!out) return native::Invalid;
    detail::ScopedNativeFpEnvironment fp;
    *out = reinterpret_cast<SharedMaterialParameters*>(new native::SharedParameters);
    return 0;
}
void ReleaseSharedMaterialParameters(SharedMaterialParameters* shared) {
    detail::ScopedNativeFpEnvironment fp;
    native::Release(reinterpret_cast<native::SharedParameters*>(shared));
}
void ReleaseMaterial(Material* material) {
    detail::ScopedNativeFpEnvironment fp;
    native::Release(Instance(material));
}
namespace {
long CreateMaterialFromCatalog(void* device, const char* name, SharedMaterialParameters* shared, Material** out,
                               std::span<const assets::MaterialDesc> catalog,
                               GraphicsProfile profile, bool exclusive, bool isolated = false,
                               bool deferred = false) {
    if (!out || !device || !name) return native::Invalid;
    *out = nullptr;
    detail::ScopedNativeFpEnvironment fp;
    const auto description = std::find_if(catalog.begin(),catalog.end(),
                                        [&](const auto& asset){ return asset.name == name; });
    if (description == catalog.end()) {
        LogError("Material not found: %s",name);
        return native::Failed;
    }
    auto material = std::make_unique<native::MaterialInstance>(
        static_cast<native::NativeDevice*>(device),
        reinterpret_cast<native::SharedParameters*>(shared),&*description,!exclusive||isolated);
    material->profileExclusive = exclusive;
    material->isolatedNativeProfile = isolated;
    material->restrictedProfile = profile;
    material->deferredTechniques = deferred;
    if (!exclusive) {
        // Ordinary materials come from Materials(); its owner/source index is
        // immutable and known before any parameter or technique preparation.
        const auto sources = assets::XboxMaterialSources();
        const auto index = static_cast<std::size_t>(description-catalog.begin());
        material->xboxTreatmentGraph = index < sources.size() &&
            sources[index].origin == assets::XboxMaterialOrigin::TreatmentGraph;
    }
    if (!native::PrepareParameterBank(material.get(),profile)) return native::Failed;
    if (deferred && !exclusive &&
        !native::DelegatedTreatmentGraph(material.get(),material->device->activeProfile) &&
        !native::PrepareParameterBank(material.get(),material->device->activeProfile)) return native::Failed;
    material->techniques.reserve(description->techniques.size());
    for (const auto& desc : description->techniques) {
        native::MaterialTechniqueState technique{material->device,&desc,material.get()};
        if (!deferred && (!native::PrepareMaterialTechnique(material.get(),technique,profile) ||
            (!exclusive && !native::DelegatedTreatmentGraph(material.get(),material->device->activeProfile) &&
             !native::PrepareMaterialTechnique(material.get(),technique,material->device->activeProfile))))
            return native::Failed;
        material->techniques.push_back(std::move(technique));
    }
    // The first parameter bank precedes technique construction. Publish its
    // borrowed handles only after the vector reaches its final stable layout.
    for (auto& bank : material->parameterBanks)
        native::PrepareGrassTechniqueHandles(material.get(),bank);
    if (!native::PrepareShadowTechnique(material.get(),exclusive ? profile : material->device->activeProfile) ||
        !native::PrepareMirrorTechnique(material.get(),exclusive ? profile : material->device->activeProfile)) return native::Failed;
    if (exclusive) {
        auto& bank = material->device->shaderCache[static_cast<unsigned>(profile)];
        std::map<unsigned,gpu::Stage> stages;
        for (const auto& technique : material->techniques)
            for (const auto& pass : technique.description->passes) {
                const auto use = [&](unsigned index,gpu::Stage stage) {
                    const auto [where,inserted] = stages.try_emplace(index,stage);
                    return inserted || where->second == stage;
                };
                if (!use(pass.vertexShader,gpu::Stage::Vertex) ||
                    !use(pass.fragmentShader,gpu::Stage::Fragment)) return native::Invalid;
            }
        if (material->preparedShadow)
            for (const auto& pass:material->preparedShadow->description->passes) {
                for (const auto [index,stage]: {std::pair{pass.vertexShader,gpu::Stage::Vertex},
                                               std::pair{pass.fragmentShader,gpu::Stage::Fragment}}) {
                    const auto [where,inserted]=stages.try_emplace(index,stage);
                    if (!inserted && where->second!=stage) return native::Invalid;
                }
            }
        std::map<unsigned,std::unique_ptr<gpu::Shader>> prepared;
        for (const auto& [index,stage] : stages) {
            if (index < bank.size() && bank[index]) {
                if (bank[index]->stage != stage) return native::Invalid;
                continue;
            }
            const auto* shader = native::MaterialShader(material.get(),index,profile);
            if (!shader || shader->uniformComponents > 1024) return static_cast<long>(RenderStatus::Unsupported);
            const auto code = ConfiguredRenderBackend() == RenderBackend::Vulkan ? shader->vulkan : shader->opengl;
            if (code.empty()) return static_cast<long>(RenderStatus::Unsupported);
            auto gpuShader = material->device->gpu->CreateShader({stage,code,std::max(16u,shader->uniformComponents*4)});
            if (!gpuShader) return native::Failed;
            prepared.emplace(index,std::move(gpuShader));
        }
        if (!stages.empty() && bank.size() <= stages.rbegin()->first)
            bank.resize(std::size_t(stages.rbegin()->first)+1);
        for (auto& [index,shader] : prepared) {
            if (shader->stage == gpu::Stage::Vertex)
                material->device->RegisterShaderInputs(shader.get(),native::MaterialShader(material.get(),index,profile)->inputs);
            bank[index]=std::move(shader);
        }
    }
    if (!material->techniques.empty()) material->technique = &material->techniques.front();
    *out = reinterpret_cast<Material*>(material.release());
    return 0;
}
} // namespace
long CreateMaterial(void* device, const char* name, SharedMaterialParameters* shared, Material** out) {
    return CreateMaterialFromCatalog(device,name,shared,out,assets::Materials(),GraphicsProfile::PC,false);
}
long CreateProfileMaterial(void* device, GraphicsProfile profile, const char* name,
                           SharedMaterialParameters* shared, Material** out) {
    if (out) *out = nullptr;
    if (!out || !device || !name) return native::Invalid;
    if (profile != GraphicsProfile::Xbox360) return static_cast<long>(RenderStatus::Unsupported);
    auto* context = static_cast<native::NativeDevice*>(device);
    if (context->inFrame || context->activePass || context->imagePassActive ||
        context->profileLifecycleNotifying || !context->profileLifecycleCallback) return native::Invalid;
    return CreateMaterialFromCatalog(device,name,shared,out,assets::XboxMaterials(),profile,true);
}
long CreateNativeXboxMaterial(void* device,const char* name,Material** out) {
    if(out)*out=nullptr;
    if(!device||!name||!out)return native::Invalid;
    const auto* context=static_cast<native::NativeDevice*>(device);
    if(context->inFrame||context->activePass||context->imagePassActive||context->profileLifecycleNotifying)return native::Invalid;
    return CreateMaterialFromCatalog(device,name,nullptr,out,assets::XboxMaterials(),GraphicsProfile::Xbox360,true,true);
}
long CreateNativeSceneMaterial(void* device, GraphicsProfile profile, const char* name, Material** out) {
    if (out) *out = nullptr;
    if (!device || !name || !out) return native::Invalid;
    if (profile != GraphicsProfile::PC && profile != GraphicsProfile::Xbox360)
        return static_cast<long>(RenderStatus::Unsupported);
    const auto* context = static_cast<native::NativeDevice*>(device);
    if (context->inFrame || context->activePass || context->imagePassActive ||
        context->profileLifecycleNotifying) return native::Invalid;
    const bool exclusive = profile == GraphicsProfile::Xbox360;
    return CreateMaterialFromCatalog(device,name,nullptr,out,
        exclusive ? assets::XboxMaterials() : assets::Materials(),profile,exclusive,exclusive,true);
}
long CopyCompatibleMaterialParameters(Material* source,Material* destination) {
    if(!source||!destination)return native::Invalid;
    auto* from=Instance(source);auto* to=Instance(destination);
    if(from->device!=to->device||from->device->inFrame)return native::Invalid;
    const auto& bank=from->parameterBanks[static_cast<unsigned>(native::ParameterProfile(from))];
    for(const auto& field:bank.parameters) {
        auto* target=native::Find(to,field.description->name,native::ParameterProfile(to));
        if(!target||!native::SameParameterShape(*field.description,*target->description))continue;
        if(field.description->kind==assets::ParameterKind::Texture) {
            if(MaterialSetTexture(destination,reinterpret_cast<MaterialParameter*>(target),field.value->texture)<0)return native::Failed;
        } else if(target->value->bytes.size()==field.value->bytes.size()) {
            if(!native::SetValue(target,field.value->bytes.data(),field.value->bytes.size()))return native::Failed;
        }
    }
    return 0;
}
unsigned ParameterCount(Material* material) {
    if (!material) return 0;
    const auto* instance=Instance(material);
    const auto profile=instance->profileExclusive ? instance->restrictedProfile : GraphicsProfile::PC;
    return instance->parameterBanks[static_cast<unsigned>(profile)].parameters.size();
}
MaterialParameter* ParameterAt(Material* material, unsigned index) {
    if (!material || index >= ParameterCount(material)) return nullptr;
    auto* instance=Instance(material);
    const auto profile=instance->profileExclusive ? instance->restrictedProfile : GraphicsProfile::PC;
    return reinterpret_cast<MaterialParameter*>(&instance->parameterBanks[static_cast<unsigned>(profile)].parameters[index]);
}
MaterialParameter* FindMaterialParameter(Material* material, const char* name) {
    return material && name ? reinterpret_cast<MaterialParameter*>(native::Find(Instance(material),name)) : nullptr;
}
MaterialParameter* MaterialDrawAmbientParameter(Material* material) {
    if (!material) return nullptr;
    auto* instance=Instance(material);
    return reinterpret_cast<MaterialParameter*>(instance->parameterBanks[
        static_cast<unsigned>(native::ParameterProfile(instance))].drawAmbient);
}
const MaterialDrawParameters* MaterialDrawParameterHandles(Material* material) {
    if (!material) return nullptr;
    auto* instance=Instance(material);
    return &instance->parameterBanks[
        static_cast<unsigned>(native::ParameterProfile(instance))].drawParameters;
}
const MaterialFrontendParameters* MaterialFrontendParameterHandles(Material* material) {
    if (!material) return nullptr;
    auto* instance=Instance(material);
    return &instance->parameterBanks[
        static_cast<unsigned>(native::ParameterProfile(instance))].frontendParameters;
}
const MaterialShadowParameters* MaterialShadowParameterHandles(Material* material) {
    if (!material) return nullptr;
    auto* instance=Instance(material);
    return &instance->parameterBanks[
        static_cast<unsigned>(native::ParameterProfile(instance))].shadowParameters;
}
const char* ParameterName(MaterialParameter* parameter) {
    return parameter ? Parameter(parameter)->description->name.data() : nullptr;
}
const char* ParameterSemantic(MaterialParameter* parameter) {
    if (!parameter || Parameter(parameter)->description->semantic.empty()) return nullptr;
    return Parameter(parameter)->description->semantic.data();
}
unsigned TechniqueCount(Material* material) { return material ? Instance(material)->techniques.size() : 0; }
MaterialTechnique* TechniqueAt(Material* material, unsigned index) {
    if (!material || index >= Instance(material)->techniques.size()) return nullptr;
    return reinterpret_cast<MaterialTechnique*>(&Instance(material)->techniques[index]);
}
const char* TechniqueName(MaterialTechnique* technique) {
    return technique ? Technique(technique)->description->name.data() : nullptr;
}
unsigned TechniquePassCount(MaterialTechnique* technique) {
    if (!technique) return 0;
    const auto* state=Technique(technique);
    // Exclusive owners are prepared before profile activation. Their metadata
    // queries address the restricted bank; rendering still requires that bank
    // to be active. Ordinary handles continue to query the active device bank.
    const auto profile=state->material ? native::ParameterProfile(state->material)
                                       : state->device->activeProfile;
    if (!state->material || !state->material->deferredTechniques) return state->Passes(profile).size();
    const auto* description = native::TechniqueDescription(state->material,*state,profile);
    return description ? description->passes.size() : 0;
}
int TechniqueQuality(MaterialTechnique* technique) {
    return technique ? Technique(technique)->description->quality : 0;
}
int TechniqueShadowQuality(MaterialTechnique* technique) {
    return technique ? Technique(technique)->description->shadowQuality : 0;
}
long SelectTechnique(Material* material, MaterialTechnique* technique) {
    if (!material || !technique) return native::Invalid;
    auto* instance = Instance(material);
    for (auto& candidate : instance->techniques)
        if (&candidate == Technique(technique)) { instance->technique=&candidate; return 0; }
    return native::Invalid;
}
long SelectPreparedProfileTechnique(Material* material, const char* name) {
    if (!material) return native::Invalid;
    auto* instance=Instance(material);
    if (!name) { instance->profileTechnique=nullptr; return 0; }
    if (instance->device->activeProfile != GraphicsProfile::Xbox360)
        return static_cast<long>(RenderStatus::Unsupported);
    for (auto* prepared : {instance->preparedShadow.get(), instance->preparedMirror.get()}) {
        if (!prepared || prepared->description->name != name) continue;
        instance->profileTechnique = prepared;
        return 0;
    }
    return static_cast<long>(RenderStatus::Unsupported);
}
long SelectPreparedProfileDepthTechnique(Material* material, bool depth) {
    if (!material) return native::Invalid;
    auto* instance=Instance(material);
    instance->profileTechnique=nullptr;
    if (!depth || instance->device->activeProfile!=GraphicsProfile::Xbox360) return 0;
    if (instance->preparedShadow) instance->profileTechnique=instance->preparedShadow.get();
    return 0;
}

long ValidateMaterialTechnique(Material* material, MaterialTechnique* technique) {
    if (!material || !technique) return native::Invalid;
    detail::ScopedNativeFpEnvironment fp;
    auto* instance = Instance(material);
    if (!native::MaterialProfileSupported(instance,instance->device->activeProfile))
        return static_cast<long>(RenderStatus::Unsupported);
    for (auto& candidate : instance->techniques)
        if (&candidate == Technique(technique)) {
            if (!instance->deferredTechniques) {
                for (const auto& pass : candidate.Passes(native::DrawProfile(instance))) {
                    if (!native::MaterialGpuShader(instance,pass.description->vertexShader,gpu::Stage::Vertex) ||
                        !native::MaterialGpuShader(instance,pass.description->fragmentShader,gpu::Stage::Fragment))
                        return native::Failed;
                }
                return 0;
            }
            const auto* description = native::TechniqueDescription(instance,candidate,native::DrawProfile(instance));
            if (!description) return static_cast<long>(RenderStatus::Unsupported);
            for (const auto& pass : description->passes) {
                if (!native::MaterialGpuShader(instance,pass.vertexShader,gpu::Stage::Vertex) ||
                    !native::MaterialGpuShader(instance,pass.fragmentShader,gpu::Stage::Fragment))
                    return native::Failed;
            }
            return 0;
        }
    return native::Invalid;
}
long MaterialSetInt(Material* material, MaterialParameter* parameter, unsigned value) {
    return native::SetValue(native::ResolveParameter(Instance(material),Parameter(parameter)),&value,4) ? 0 : native::Invalid;
}
long MaterialSetIntArray(Material* material, MaterialParameter* parameter, const void* values, unsigned count) {
    if (count > ~0u/4) return native::Invalid;
    return native::SetValue(native::ResolveParameter(Instance(material),Parameter(parameter)),values,count*4) ? 0 : native::Invalid;
}
long MaterialSetFloat(Material* material, MaterialParameter* parameter, float value) {
    return native::SetValue(native::ResolveParameter(Instance(material),Parameter(parameter)),&value,4) ? 0 : native::Invalid;
}
long MaterialSetFloatWords(Material* material, MaterialParameter* parameter, unsigned value) {
    const auto number = native::Float(value);
    return native::SetValue(native::ResolveParameter(Instance(material),Parameter(parameter)),&number,4) ? 0 : native::Invalid;
}
long MaterialSetVector(Material* material, MaterialParameter* parameter, const void* value) {
    auto* destination = native::ResolveParameter(Instance(material),Parameter(parameter));
    return destination && native::SetValue(destination,value,
        std::min<std::size_t>(16,destination->value->bytes.size())) ? 0 : native::Invalid;
}
long MaterialSetVectorArray(Material* material, MaterialParameter* parameter, const void* values, unsigned count) {
    if (!parameter || (!values && count)) return native::Invalid;
    auto* destination = native::ResolveParameter(Instance(material),Parameter(parameter));
    if (!destination) return native::Invalid;
    const unsigned columns = std::max(destination->description->columns,1u);
    if (count > destination->value->bytes.size()/4/columns) return native::Invalid;
    if (columns == 4 && native::DenseValueSource(destination,values,count*16))
        return native::SetValue(destination,values,count*16) ? 0 : native::Invalid;
    bool changed = false;
    for (unsigned index=0;index<count;++index) {
        auto* target = destination->value->bytes.data()+index*columns*4;
        const auto* source = static_cast<const std::byte*>(values)+index*16;
        changed |= std::memcmp(target,source,columns*4) != 0;
        std::memcpy(target,source,columns*4);
    }
    if (changed) destination->value->Changed();
    return 0;
}
long MaterialSetMatrix(Material* material, MaterialParameter* parameter, const void* matrix) {
    return MaterialSetMatrixArray(material,parameter,matrix,1);
}
long MaterialSetMatrixArray(Material* material, MaterialParameter* parameter, const void* matrices, unsigned count) {
    if (!parameter || !matrices) return native::Invalid;
    auto* destination = native::ResolveParameter(Instance(material),Parameter(parameter));
    if (!destination) return native::Invalid;
    const unsigned rows=destination->description->rows,columns=destination->description->columns;
    if (rows == 4 && columns == 4 && count == 1) {
        auto& value = *destination->value;
        constexpr unsigned matrixBytes = 16 * sizeof(float);
        if (value.bytes.size() < matrixBytes) return native::Invalid;
        if (native::DenseValueSource(destination, matrices, matrixBytes)) {
            if (std::memcmp(value.bytes.data(), matrices, matrixBytes) != 0) {
                std::memcpy(value.bytes.data(), matrices, matrixBytes);
                value.Changed();
            }
            return 0;
        }
    }
    if (!rows || !columns || count > destination->value->bytes.size()/4/rows/columns) return native::Invalid;
    if (rows == 4 && columns == 4 && native::DenseValueSource(destination,matrices,count*64))
        return native::SetValue(destination,matrices,count*64) ? 0 : native::Invalid;
    bool changed = false;
    for (unsigned index=0;index<count;++index)
        for (unsigned row=0;row<rows;++row) {
            auto* target = destination->value->bytes.data()+(index*rows+row)*columns*4;
            const auto* source = static_cast<const std::byte*>(matrices)+(index*16+row*4)*4;
            changed |= std::memcmp(target,source,columns*4) != 0;
            std::memcpy(target,source,columns*4);
        }
    if (changed) destination->value->Changed();
    return 0;
}
long MaterialSetTexture(Material* material, MaterialParameter* parameter, void* texture) {
    if (!parameter) return native::Invalid;
    auto* destination=native::ResolveParameter(Instance(material),Parameter(parameter));
    auto* value = destination ? destination->value : nullptr;
    auto* image = static_cast<native::Texture*>(texture);
    if (destination && value->texture == image) return 0;
    detail::ScopedNativeFpEnvironment fp;
    if (!destination) return native::Invalid;
    if (value->texture != image) {
        native::Retain(image);
        native::Release(value->texture);
        value->texture = image;
        value->Changed();
    }
    return 0;
}
long BeginMaterial(Material* material, unsigned* passes, unsigned flags) {
    if (!material || !passes || !Instance(material)->technique) return native::Invalid;
    detail::ScopedNativeFpEnvironment fp;
    auto* instance = Instance(material);
    auto* device = instance->device;
    if (!native::MaterialProfileSupported(instance,device->activeProfile)) {
        *passes = 0;
        return static_cast<long>(RenderStatus::Unsupported);
    }
    const auto drawProfile=native::DrawProfile(instance);
    instance->drawTechnique = drawProfile == GraphicsProfile::Xbox360 && instance->profileTechnique
        ? instance->profileTechnique : instance->technique;
    if (instance->deferredTechniques &&
        !native::PrepareMaterialTechnique(instance,*instance->drawTechnique,drawProfile)) {
        *passes = 0;
        return native::Failed;
    }
    *passes = instance->drawTechnique->Passes(drawProfile).size();
    instance->flags = flags;
    if (flags & 1) return 0;
    instance->savedPipeline = device->pipeline;
    instance->savedSamplers = device->samplers;
    instance->savedShaders = device->shaders;
    instance->savedActivePass = device->activePass;
    instance->savedUniforms = device->uniformValues;
    instance->savedAttributes = device->attributes;
    instance->savedSemantics = device->semantics;
    instance->savedTransformed = device->transformed;
    instance->savedMatrices = device->matrices;
    instance->savedTextureMatrices = device->textureMatrices;
    instance->savedMaterial = device->material;
    instance->savedLights = device->lights;
    instance->savedLightEnabled = device->lightEnabled;
    instance->savedTextureFactor = device->textureFactor;
    instance->savedAmbientColour = device->ambientColour;
    instance->savedLighting = device->lighting;
    instance->savedVertexColour = device->vertexColour;
    instance->savedSpecular = device->specular;
    instance->savedTextureCoordinates = device->textureCoordinates;
    instance->savedTextureProjection = device->textureProjection;
    for (unsigned index=0;index<device->textures.size();++index) {
        native::Release(instance->savedTextures[index]);
        instance->savedTextures[index] = static_cast<native::Texture*>(native::Retain(device->textures[index]));
    }
    return 0;
}
long BeginMaterialPass(Material* material, unsigned index) {
    if (material && !native::MaterialProfileSupported(Instance(material),Instance(material)->device->activeProfile))
        return static_cast<long>(RenderStatus::Unsupported);
    if (!material || !Instance(material)->technique ||
        !Instance(material)->drawTechnique || index >= Instance(material)->drawTechnique->Passes(native::DrawProfile(Instance(material))).size()) return native::Invalid;
    detail::ScopedNativeFpEnvironment fp;
    auto* instance = Instance(material);
    instance->pass = &instance->drawTechnique->Passes(native::DrawProfile(instance))[index];
    return native::ApplyMaterialPass(instance) ? 0 : native::Failed;
}
long CommitMaterial(Material* material) {
    if (!material) return native::Invalid;
    if (!native::MaterialProfileSupported(Instance(material),Instance(material)->device->activeProfile))
        return static_cast<long>(RenderStatus::Unsupported);
    detail::ScopedNativeFpEnvironment fp;
    return native::ApplyMaterialPass(Instance(material)) ? 0 : native::Failed;
}
long EndMaterialPass(Material* material) {
    if (!material) return native::Invalid;
    if (Instance(material)->profileExclusive && !Instance(material)->isolatedNativeProfile &&
        Instance(material)->device->activeProfile != Instance(material)->restrictedProfile)
        return static_cast<long>(RenderStatus::Unsupported);
    auto* instance = Instance(material);
    if (instance->device->activePass == instance->pass) instance->device->activePass = nullptr;
    instance->pass = nullptr;
    return 0;
}
long EndMaterial(Material* material) {
    if (!material) return native::Invalid;
    detail::ScopedNativeFpEnvironment fp;
    auto* instance = Instance(material);
    auto* device = instance->device;
    if (instance->profileExclusive && !instance->isolatedNativeProfile && device->activeProfile != instance->restrictedProfile)
        return static_cast<long>(RenderStatus::Unsupported);
    if (instance->flags & 1) { instance->pass=nullptr; instance->profileTechnique=nullptr; return 0; }
    auto words = gpu::PipelineWords(device->pipeline);
    const auto saved = gpu::PipelineWords(instance->savedPipeline);
    for (unsigned index=0;index<words.size();++index)
        if (instance->drawTechnique->OwnedPipeline(native::DrawProfile(instance))[index]) words[index]=saved[index];
    auto pipeline = device->pipeline;
    gpu::ReadPipelineWords(pipeline,words);
    native::SetPipeline(device,pipeline);
    for (unsigned index=0;index<device->textures.size();++index) {
        native::SetSamplerDesc(device,index,instance->savedSamplers[index]);
        native::SetTexture(device,index,instance->savedTextures[index]);
        native::Release(instance->savedTextures[index]);
        instance->savedTextures[index] = nullptr;
    }
    const bool attributesChanged = device->semantics != instance->savedSemantics ||
        device->transformed != instance->savedTransformed ||
        !native::SameAttributes(device->attributes,instance->savedAttributes);
    if (attributesChanged) {
        device->attributes = instance->savedAttributes;
        device->semantics = instance->savedSemantics;
        device->transformed = instance->savedTransformed;
        device->ChangedAttributes();
    }
    device->matrices = instance->savedMatrices;
    device->textureMatrices = instance->savedTextureMatrices;
    device->material = instance->savedMaterial;
    device->lights = instance->savedLights;
    device->lightEnabled = instance->savedLightEnabled;
    const auto ownedScene = instance->drawTechnique->ownedScene[static_cast<unsigned>(native::DrawProfile(instance))];
    // These inputs originated as individually owned pipeline properties. External
    // writes to fields absent from the technique must survive its scope.
    if (ownedScene & native::MaterialTechniqueState::OwnTextureFactor) device->textureFactor = instance->savedTextureFactor;
    if (ownedScene & native::MaterialTechniqueState::OwnAmbientColour) device->ambientColour = instance->savedAmbientColour;
    if (ownedScene & native::MaterialTechniqueState::OwnLighting) device->lighting = instance->savedLighting;
    if (ownedScene & native::MaterialTechniqueState::OwnVertexColour) device->vertexColour = instance->savedVertexColour;
    if (ownedScene & native::MaterialTechniqueState::OwnSpecularEnabled) device->specular = instance->savedSpecular;
    device->textureCoordinates = instance->savedTextureCoordinates;
    device->textureProjection = instance->savedTextureProjection;
    device->ChangedScene();
    native::UploadUniforms(device,gpu::Stage::Vertex,instance->savedUniforms[0]);
    native::UploadUniforms(device,gpu::Stage::Fragment,instance->savedUniforms[1]);
    device->shaders = instance->savedShaders;
    device->activePass = instance->savedActivePass;
    device->gpu->SetShaders(device->shaders[0],device->shaders[1]);
    instance->pass = nullptr;
    instance->profileTechnique = nullptr;
    return 0;
}
void InvalidateMaterial(Material* material) {
    if (!material) return;
    auto* instance = Instance(material);
    if (instance->device->activePass == instance->pass) instance->device->activePass = nullptr;
    instance->pass = nullptr;
}
} // namespace nfs::platform::render

namespace nfs::platform::render::native {
long CreateProfileMaterial(void* device, GraphicsProfile profile, const char* name,
                           SharedMaterialParameters* shared, Material** out) {
    return ::nfs::platform::render::CreateProfileMaterial(device,profile,name,shared,out);
}
} // namespace nfs::platform::render::native
