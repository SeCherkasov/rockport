#pragma once

#include "platform/render/pipeline_state.h"
#include "platform/perf_capture.h"

#include <cstddef>
#include <cstdint>
#include <atomic>
#include <memory>
#include <span>
#include <vector>

namespace nfs::platform::render::gpu {

enum class Format { BGRA8, RGBA8, RGB565, ARGB1555, ARGB4444, A8, L8, RG16F, RGBA16F, R32F, RGBA32F, BC1, BC2, BC3, Depth16, Depth24Stencil8 };
enum class Primitive { Points, Lines, LineStrip, Triangles, TriangleStrip, TriangleFan };
enum class Stage { Vertex, Fragment };
struct Extent { unsigned width, height; };
struct Rect { int left, top, right, bottom; };
struct Viewport { unsigned x, y, width, height; float nearDepth, farDepth; };
struct ImageDesc {
    Extent size;
    Format format;
    unsigned levels = 1;
    unsigned layers = 1;
    unsigned samples = 1;
    bool target = false;
    bool opaqueAlpha = false;
    // Depth > 1 selects a sampled 3D image; layers remains 1. Upload's layer
    // argument then addresses one z slice of the selected mip level.
    unsigned depth = 1;
};
struct VertexAttribute {
    unsigned stream, offset, location, components;
    enum class Type { Float, Byte, Short, Half } type;
    bool normalized;
    bool bgra = false;
};
struct Binding { unsigned stage, slot; };
struct ShaderDesc {
    Stage stage;
    std::span<const std::uint32_t> code;
    unsigned uniformBytes = 4096;
};
class Image {
public:
    ImageDesc desc;
    explicit Image(const ImageDesc& description) : desc(description) {}
    virtual ~Image() = default;
};
class Buffer {
public:
    std::size_t size;
    explicit Buffer(std::size_t bytes) : size(bytes) {}
    virtual ~Buffer() = default;
};
class Shader {
public:
    Stage stage;
    explicit Shader(Stage value) : stage(value) {}
    virtual ~Shader() = default;
};
struct Surface { Image* image; unsigned level = 0, layer = 0; };
// Counts samples passing depth/stencil. Result never waits for GPU completion.
class OcclusionQuery {
public:
    virtual ~OcclusionQuery() = default;
    virtual bool Begin() = 0;
    virtual bool End() = 0;
    virtual int Result(unsigned& samples) = 0; // 0 ready, 1 pending, -1 error.
};

// Owned by the command producer until execution completes. Payload offsets name
// copied bytes, never caller stack storage. Only backend resource pointers enter.
enum class CommandOperation {
    Begin, End, Copy, Target, Viewport, Clear, ClearRectangles, Texture, Sampler,
    State, Layout, Stream, Index, Shaders, Uniforms, DrawIndexed, Draw, Upload, DeleteImage, DeleteBuffer, DeleteShader,
    StatePacket, StateDraw, StateDrawIndexed, PerfContext, PerfCheckpoint, DrawAuxiliaryColour
};
// Ordered state for one draw. Large upload bytes remain in the batch payload;
// compact records retain every setter, including validation and repeated writes.
struct DrawStateCommand {
    CommandOperation operation;
    unsigned arguments[3]{};
    void* objects[2]{};
    std::size_t offset=0,count=0;
};
struct DeviceCommand {
    CommandOperation operation;
    Surface surfaces[2]{};
    Buffer* buffer = nullptr;
    Shader* shaders[2]{};
    gpu::Viewport viewport{};
    Rect rectangles[2]{};
    unsigned arguments[5]{};
    int base = 0;
    float depth = 0;
    std::size_t offset = 0, count = 0;
};
struct CommandBatchResult {
    unsigned failures = 0, firstFailure = 0;
    bool ended = false;
    std::size_t imageUploadBytes = 0;
};

// Native GPU contract. No COM objects, D3D device tables, Windows graphics
// SDK records or effect-library objects cross this boundary.
class Device {
public:
    virtual ~Device() = default;
    // Ordered diagnostic metadata; it must not flush or change rendering state.
    virtual void SetPerfContext(const perf::FrameContext&, perf::Pass) {}
    virtual bool Initialize(void* window, Extent size, bool vsync) = 0;
    virtual bool Resize(Extent size, bool vsync) = 0;
    virtual bool BeginFrame() = 0;
    virtual bool EndFrame() = 0;
    virtual bool Present() = 0;
    virtual Surface BackBuffer() = 0;
    virtual std::unique_ptr<Image> CreateImage(const ImageDesc& description) = 0;
    virtual bool Upload(Image& image, unsigned level, unsigned layer, const void* bytes, unsigned pitch) = 0;
    virtual bool Readback(Surface surface, void* bytes, unsigned pitch) = 0;
    virtual bool Copy(Surface from, const Rect* source, Surface to, const Rect* destination, bool linear) = 0;
    virtual std::unique_ptr<Buffer> CreateBuffer(std::size_t size) = 0;
    // Opt in only when allocation/registration is CPU-only and may precede
    // queued state, draw, buffer upload and buffer/shader destruction commands.
    virtual bool CanCreateBufferAheadOfCommands() const { return false; }
    virtual bool Upload(Buffer& buffer, std::size_t offset, std::span<const std::byte> bytes) = 0;
    virtual std::unique_ptr<Shader> CreateShader(const ShaderDesc& description) = 0;
    virtual void SetTarget(Surface colour, Surface depth) = 0;
    virtual void SetViewport(const Viewport& viewport) = 0;
    virtual bool Clear(unsigned flags, unsigned colour, float depth, unsigned stencil) = 0;
    virtual bool ClearRectangles(std::span<const Rect> rectangles, unsigned flags, unsigned colour, float depth, unsigned stencil) = 0;
    virtual void SetTexture(unsigned stage, Image* image) = 0;
    // Producer-only query: true only when SetTexture would already do no work.
    // Implementations must use integer/pointer operations and preserve FP state.
    virtual bool IsTextureBindingCurrent(unsigned, Image*) const { return false; }
    virtual void SetSampler(unsigned stage, const SamplerDesc& sampler) = 0;
    virtual void SetPipelineState(const PipelineState& state) = 0;
    virtual void SetVertexLayout(std::span<const VertexAttribute> attributes) = 0;
    virtual void SetVertexStream(unsigned stream, Buffer* buffer, unsigned offset, unsigned stride) = 0;
    virtual void SetIndexBuffer(Buffer* buffer, bool wide) = 0;
    virtual void SetShaders(Shader* vertex, Shader* fragment) = 0;
    // One compact std140 material block per stage. Layout belongs to the shader.
    virtual void SetUniforms(Stage stage, std::span<const std::byte> bytes) = 0;
    virtual bool DrawIndexed(Primitive primitive, int base, unsigned first, unsigned indices) = 0;
    // Optional authored index bounds, before base is added. Zero vertices means
    // unknown; backends may retain the complete vertex-buffer snapshot.
    virtual bool DrawIndexedRange(Primitive primitive, int base, unsigned first, unsigned indices,
                                  unsigned minimumVertex, unsigned vertices) {
        return DrawIndexed(primitive,base,first,indices);
    }
    virtual bool Draw(Primitive primitive, unsigned first, unsigned vertices) = 0;
    // Optional scoped fullscreen draw to a second, same-size BGRA8 target.
    // The primary target remains bound; both outputs retain independent UNORM
    // writes. Unsupported backends keep the existing two-pass producer.
    virtual bool SupportsAuxiliaryColourTarget() const { return false; }
    virtual bool DrawWithAuxiliaryColourTarget(Surface, Primitive, unsigned, unsigned) { return false; }
    // Backends may specialize the whole batch so state setters are direct calls
    // inside one dispatch loop rather than virtual calls for every state word.
    virtual CommandBatchResult ExecuteCommands(std::span<const DeviceCommand> commands,
                                               std::span<const std::byte> payload,
                                               std::span<const DrawStateCommand> states = {});
    // Actual live allocation sizes when the backend exposes them; not adapter VRAM.
    virtual bool AllocationBytes(std::uint64_t& images, std::uint64_t& buffers) const { return false; }
    virtual const char* Name() const = 0;
    // Optional owned-payload submission for a void caller. False appends nothing.
    // This private void operation ignores an ordinary Upload=false, just like its
    // synchronous caller. Malformed packets and other queue failures remain errors.
    // The counter must have static lifetime and counts successful upload bytes.
    virtual bool SubmitImageUpload(Image&, unsigned, unsigned, const void*, unsigned,
                                   std::atomic<unsigned long long>&) { return false; }
    // One outstanding readback. Keep destination and source alive through Finish.
    // The default completes synchronously; Finish is still required on failure
    // of intervening work. No bytes may be inspected before successful Finish.
    virtual bool BeginReadback(Surface surface, void* bytes, unsigned pitch) { return Readback(surface,bytes,pitch); }
    virtual bool FinishReadback() { return true; }
    virtual std::unique_ptr<OcclusionQuery> CreateOcclusionQuery() { return {}; }

};

template<class Backend>
bool ApplyDrawState(Backend& backend,const DrawStateCommand& state,std::span<const std::byte> payload) {
    bool valid=true;
    const auto data=[&]<class T>() -> std::span<const T> {
        if(!state.count)return {};
        if(state.offset>payload.size() || state.count>(payload.size()-state.offset)/sizeof(T) ||
           reinterpret_cast<std::uintptr_t>(payload.data()+state.offset)%alignof(T)) {valid=false;return {};}
        return {reinterpret_cast<const T*>(payload.data()+state.offset),state.count};
    };
    const auto& a=state.arguments;
    using Op=CommandOperation;
    switch(state.operation) {
    case Op::Texture: backend.SetTexture(a[0],static_cast<Image*>(state.objects[0]));break;
    case Op::Sampler: { const auto v=data.template operator()<SamplerDesc>(); if(valid && v.size()==1)backend.SetSampler(a[0],v[0]);else valid=false;break; }
    case Op::State: { const auto v=data.template operator()<PipelineState>(); if(valid && v.size()==1)backend.SetPipelineState(v[0]);else valid=false;break; }
    case Op::Stream: backend.SetVertexStream(a[0],static_cast<Buffer*>(state.objects[0]),a[1],a[2]);break;
    case Op::Index: backend.SetIndexBuffer(static_cast<Buffer*>(state.objects[0]),a[0]);break;
    case Op::Shaders: backend.SetShaders(static_cast<Shader*>(state.objects[0]),static_cast<Shader*>(state.objects[1]));break;
    case Op::Layout: {const auto v=data.template operator()<VertexAttribute>();if(valid)backend.SetVertexLayout(v);break;}
    case Op::Uniforms: {const auto v=data.template operator()<std::byte>();if(valid)backend.SetUniforms(static_cast<Stage>(a[0]),v);break;}
    default:return false;
    }
    return valid;
}

template<class Backend>
CommandBatchResult ExecuteDeviceCommands(Backend& backend,
        std::span<const DeviceCommand> commands, std::span<const std::byte> payload,
        std::span<const DrawStateCommand> states = {}) {
    CommandBatchResult result;
    for (const auto& c : commands) {
        const auto& a = c.arguments;
        bool valid = true;
        const auto data = [&]<class T>() -> std::span<const T> {
            if (!c.count) return {};
            if (c.offset > payload.size() || c.count > (payload.size()-c.offset)/sizeof(T) ||
                reinterpret_cast<std::uintptr_t>(payload.data()+c.offset)%alignof(T)) {
                valid = false; return {};
            }
            return {reinterpret_cast<const T*>(payload.data()+c.offset), c.count};
        };
        const bool ok = [&] {
            using Op = CommandOperation;
            switch (c.operation) {
            case Op::PerfCheckpoint: perf::FlushWorker(); break;
            case Op::PerfContext: {
                const perf::FrameContext frame{std::uint64_t{a[0]} | (std::uint64_t{a[1]}<<32),
                    a[2],a[3],static_cast<std::uint32_t>(c.base)};
                perf::SetWorkerFrame(frame);
                backend.SetPerfContext(frame,static_cast<perf::Pass>(a[4]));break;
            }
            case Op::StatePacket: case Op::StateDraw: case Op::StateDrawIndexed: {
                if(c.offset>states.size() || c.count>states.size()-c.offset)return false;
                for(const auto& state:states.subspan(c.offset,c.count)) {
                    if(!ApplyDrawState(backend,state,payload)) {
                        if(!result.failures)result.firstFailure=static_cast<unsigned>(state.operation);
                        ++result.failures;
                    }
                }
                if(c.operation==Op::StateDrawIndexed)
                    return (a[4]?backend.DrawIndexedRange(static_cast<Primitive>(a[0]),c.base,a[1],a[2],a[3],a[4]):
                        backend.DrawIndexed(static_cast<Primitive>(a[0]),c.base,a[1],a[2])) && valid;
                if(c.operation==Op::StateDraw)
                    return backend.Draw(static_cast<Primitive>(a[0]),a[1],a[2]) && valid;
                break;
            }
            case Op::Begin: return backend.BeginFrame();
            case Op::End: result.ended = true; return backend.EndFrame();
            case Op::Copy: return backend.Copy(c.surfaces[0], a[0]?&c.rectangles[0]:nullptr,
                                               c.surfaces[1], a[1]?&c.rectangles[1]:nullptr, a[2]);
            case Op::Target: backend.SetTarget(c.surfaces[0],c.surfaces[1]); break;
            case Op::Viewport: backend.SetViewport(c.viewport); break;
            case Op::Clear: return backend.Clear(a[0],a[1],c.depth,a[2]);
            case Op::ClearRectangles: {
                const auto values = data.template operator()<Rect>();
                return valid && backend.ClearRectangles(values,a[0],a[1],c.depth,a[2]);
            }
            case Op::Texture: backend.SetTexture(a[0],c.surfaces[0].image); break;
            case Op::Sampler: { const auto v=data.template operator()<SamplerDesc>(); if(valid && v.size()==1)backend.SetSampler(a[0],v[0]);else valid=false;break; }
            case Op::State: { const auto v=data.template operator()<PipelineState>(); if(valid && v.size()==1)backend.SetPipelineState(v[0]);else valid=false;break; }
            case Op::Layout: {
                const auto values = data.template operator()<VertexAttribute>();
                if (valid) backend.SetVertexLayout(values);
                break;
            }
            case Op::Stream: backend.SetVertexStream(a[0],c.buffer,a[1],a[2]); break;
            case Op::Index: backend.SetIndexBuffer(c.buffer,a[0]); break;
            case Op::Shaders: backend.SetShaders(c.shaders[0],c.shaders[1]); break;
            case Op::Uniforms: {
                const auto values=data.template operator()<std::byte>();
                if(valid)backend.SetUniforms(static_cast<Stage>(a[0]),values);
                break;
            }
            case Op::DrawIndexed: return a[4]?
                backend.DrawIndexedRange(static_cast<Primitive>(a[0]),c.base,a[1],a[2],a[3],a[4]):
                backend.DrawIndexed(static_cast<Primitive>(a[0]),c.base,a[1],a[2]);
            case Op::Draw: return backend.Draw(static_cast<Primitive>(a[0]),a[1],a[2]);
            case Op::DrawAuxiliaryColour: return backend.DrawWithAuxiliaryColourTarget(
                c.surfaces[0],static_cast<Primitive>(a[0]),a[1],a[2]);
            case Op::Upload: {
                const auto values = data.template operator()<std::byte>();
                if (!valid) return false;
                if (c.surfaces[0].image) {
                    const auto& image = *c.surfaces[0].image;
                    if (c.buffer || image.desc.size.width != 256 || image.desc.size.height != 1 ||
                        image.desc.format != Format::BGRA8 || image.desc.levels != 1 ||
                        image.desc.layers != 1 || image.desc.samples != 1 || image.desc.depth != 1 ||
                        image.desc.target || a[0] || a[1] || a[2] != 1024 || values.size() != 1024)
                        return false;
                    // The private void producer discards the original synchronous result.
                    // Preserve that policy here without swallowing malformed packets or
                    // failures from any other command in the packet.
                    if (backend.Upload(*c.surfaces[0].image,a[0],a[1],values.data(),a[2]))
                        result.imageUploadBytes += values.size();
                    return true;
                }
                return c.buffer && backend.Upload(*c.buffer,a[0],values);
            }
            case Op::DeleteImage: delete c.surfaces[0].image; break;
            case Op::DeleteBuffer: delete c.buffer; break;
            case Op::DeleteShader: delete c.shaders[0]; break;
            default: return false;
            }
            return valid;
        }();
        if (!ok) {
            auto operation=c.operation;
            if(operation==CommandOperation::StateDraw)operation=CommandOperation::Draw;
            if(operation==CommandOperation::StateDrawIndexed)operation=CommandOperation::DrawIndexed;
            if (!result.failures) result.firstFailure = static_cast<unsigned>(operation);
            ++result.failures;
        }
    }
    return result;
}
inline CommandBatchResult Device::ExecuteCommands(std::span<const DeviceCommand> commands,
                                                 std::span<const std::byte> payload,
                                                 std::span<const DrawStateCommand> states) {
    return ExecuteDeviceCommands(*this,commands,payload,states);
}

std::unique_ptr<Device> CreateOpenGLDevice();
std::unique_ptr<Device> CreateVulkanDevice();
struct OpenGLCapabilities {
    unsigned vendorId = 0;
    // Exact texture sample-count bits for RGBA8 and D24S8, queried in a private context.
    unsigned colorSampleCounts = 1;
    unsigned depthSampleCounts = 1;
};
OpenGLCapabilities QueryOpenGLCapabilities();
struct VulkanCapabilities {
    unsigned maxAnisotropy = 1;
    // Sample-count bits: 1 | 2 | 4 | 8 | 16 | 32 | 64. BGRA8 and D24S8 only.
    unsigned colorSampleCounts = 1;
    unsigned depthSampleCounts = 1;
    unsigned vendorId = 0, deviceId = 0;
};
// Window-independent conservative intersection among eligible native devices.
VulkanCapabilities QueryVulkanCapabilities();
unsigned QueryVulkanMaxAnisotropy();
// Explicit normal-exit checkpoint: the game's ExitProcess bypasses C++ teardown.
void FlushVulkanPipelineCaches();
#ifndef _WIN32
// Terminal native-window cleanup after FlushVulkanPipelineCaches has drained
// the producer, while SDL's display connection is alive. No later submissions.
void FinishVulkanPresentation();
#endif

}  // namespace nfs::platform::render::gpu
