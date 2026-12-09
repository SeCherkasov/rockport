#include "platform/render_gpu.h"
#include "core/log.h"
#include "render_fp_environment.h"

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#else
#include <SDL2/SDL.h>
#endif
#include <GL/glcorearb.h>

#include <algorithm>
#include <array>
#include <bit>
#include <cstdio>
#include <cstring>
#include <limits>
#include <map>
#include <memory>
#include <string>
#include <utility>
#include <unordered_set>
#include <vector>

namespace nfs::platform::render::gpu {
namespace {

// All GL calls are resolved from the context's ICD. No graphics compatibility
// runtime or foreign object layout is involved in this implementation.
struct GL {
#define GL_PROC(name, type) type name = nullptr
    GL_PROC(GetError, PFNGLGETERRORPROC);
    GL_PROC(GenQueries, PFNGLGENQUERIESPROC);
    GL_PROC(DeleteQueries, PFNGLDELETEQUERIESPROC);
    GL_PROC(BeginQuery, PFNGLBEGINQUERYPROC);
    GL_PROC(EndQuery, PFNGLENDQUERYPROC);
    GL_PROC(GetQueryObjectuiv, PFNGLGETQUERYOBJECTUIVPROC);
    GL_PROC(GetIntegerv, PFNGLGETINTEGERVPROC);
    GL_PROC(GetFloatv, PFNGLGETFLOATVPROC);
    GL_PROC(GetInternalformativ, PFNGLGETINTERNALFORMATIVPROC);
    GL_PROC(GetTexLevelParameteriv, PFNGLGETTEXLEVELPARAMETERIVPROC);
    GL_PROC(GetStringi, PFNGLGETSTRINGIPROC);
    GL_PROC(GetString, PFNGLGETSTRINGPROC);
    GL_PROC(Enable, PFNGLENABLEPROC);
    GL_PROC(Disable, PFNGLDISABLEPROC);
    GL_PROC(ClipControl, PFNGLCLIPCONTROLPROC);
    GL_PROC(Viewport, PFNGLVIEWPORTPROC);
    GL_PROC(Scissor, PFNGLSCISSORPROC);
    GL_PROC(DepthRange, PFNGLDEPTHRANGEPROC);
    GL_PROC(DepthMask, PFNGLDEPTHMASKPROC);
    GL_PROC(DepthFunc, PFNGLDEPTHFUNCPROC);
    GL_PROC(ColorMask, PFNGLCOLORMASKPROC);
    GL_PROC(BlendFuncSeparate, PFNGLBLENDFUNCSEPARATEPROC);
    GL_PROC(BlendEquationSeparate, PFNGLBLENDEQUATIONSEPARATEPROC);
    GL_PROC(BlendColor, PFNGLBLENDCOLORPROC);
    GL_PROC(CullFace, PFNGLCULLFACEPROC);
    GL_PROC(FrontFace, PFNGLFRONTFACEPROC);
    GL_PROC(PolygonMode, PFNGLPOLYGONMODEPROC);
    GL_PROC(PolygonOffset, PFNGLPOLYGONOFFSETPROC);
    GL_PROC(StencilFuncSeparate, PFNGLSTENCILFUNCSEPARATEPROC);
    GL_PROC(StencilOpSeparate, PFNGLSTENCILOPSEPARATEPROC);
    GL_PROC(StencilMask, PFNGLSTENCILMASKPROC);
    GL_PROC(PointSize, PFNGLPOINTSIZEPROC);
    GL_PROC(SampleMaski, PFNGLSAMPLEMASKIPROC);
    GL_PROC(ClearColor, PFNGLCLEARCOLORPROC);
    GL_PROC(ClearDepth, PFNGLCLEARDEPTHPROC);
    GL_PROC(ClearStencil, PFNGLCLEARSTENCILPROC);
    GL_PROC(Clear, PFNGLCLEARPROC);
    GL_PROC(Flush, PFNGLFLUSHPROC);
    GL_PROC(GenTextures, PFNGLGENTEXTURESPROC);
    GL_PROC(DeleteTextures, PFNGLDELETETEXTURESPROC);
    GL_PROC(BindTexture, PFNGLBINDTEXTUREPROC);
    GL_PROC(ActiveTexture, PFNGLACTIVETEXTUREPROC);
    GL_PROC(TexStorage3D, PFNGLTEXSTORAGE3DPROC);
    GL_PROC(TexSubImage3D, PFNGLTEXSUBIMAGE3DPROC);
    GL_PROC(CompressedTexSubImage3D, PFNGLCOMPRESSEDTEXSUBIMAGE3DPROC);
    GL_PROC(TexStorage2D, PFNGLTEXSTORAGE2DPROC);
    GL_PROC(TextureView, PFNGLTEXTUREVIEWPROC);
    GL_PROC(TexStorage2DMultisample, PFNGLTEXSTORAGE2DMULTISAMPLEPROC);
    GL_PROC(TexSubImage2D, PFNGLTEXSUBIMAGE2DPROC);
    GL_PROC(CompressedTexSubImage2D, PFNGLCOMPRESSEDTEXSUBIMAGE2DPROC);
    GL_PROC(TexParameteri, PFNGLTEXPARAMETERIPROC);
    GL_PROC(PixelStorei, PFNGLPIXELSTOREIPROC);
    GL_PROC(GetTexImage, PFNGLGETTEXIMAGEPROC);
    GL_PROC(GetCompressedTexImage, PFNGLGETCOMPRESSEDTEXIMAGEPROC);
    GL_PROC(GenSamplers, PFNGLGENSAMPLERSPROC);
    GL_PROC(DeleteSamplers, PFNGLDELETESAMPLERSPROC);
    GL_PROC(BindSampler, PFNGLBINDSAMPLERPROC);
    GL_PROC(SamplerParameteri, PFNGLSAMPLERPARAMETERIPROC);
    GL_PROC(SamplerParameterf, PFNGLSAMPLERPARAMETERFPROC);
    GL_PROC(SamplerParameterfv, PFNGLSAMPLERPARAMETERFVPROC);
    GL_PROC(GenBuffers, PFNGLGENBUFFERSPROC);
    GL_PROC(DeleteBuffers, PFNGLDELETEBUFFERSPROC);
    GL_PROC(BindBuffer, PFNGLBINDBUFFERPROC);
    GL_PROC(BufferData, PFNGLBUFFERDATAPROC);
    GL_PROC(BufferSubData, PFNGLBUFFERSUBDATAPROC);
    GL_PROC(BindBufferBase, PFNGLBINDBUFFERBASEPROC);
    GL_PROC(GenVertexArrays, PFNGLGENVERTEXARRAYSPROC);
    GL_PROC(DeleteVertexArrays, PFNGLDELETEVERTEXARRAYSPROC);
    GL_PROC(BindVertexArray, PFNGLBINDVERTEXARRAYPROC);
    GL_PROC(EnableVertexAttribArray, PFNGLENABLEVERTEXATTRIBARRAYPROC);
    GL_PROC(DisableVertexAttribArray, PFNGLDISABLEVERTEXATTRIBARRAYPROC);
    GL_PROC(VertexAttribPointer, PFNGLVERTEXATTRIBPOINTERPROC);
    GL_PROC(GenFramebuffers, PFNGLGENFRAMEBUFFERSPROC);
    GL_PROC(DeleteFramebuffers, PFNGLDELETEFRAMEBUFFERSPROC);
    GL_PROC(BindFramebuffer, PFNGLBINDFRAMEBUFFERPROC);
    GL_PROC(FramebufferTexture2D, PFNGLFRAMEBUFFERTEXTURE2DPROC);
    GL_PROC(CheckFramebufferStatus, PFNGLCHECKFRAMEBUFFERSTATUSPROC);
    GL_PROC(DrawBuffer, PFNGLDRAWBUFFERPROC);
    GL_PROC(ReadBuffer, PFNGLREADBUFFERPROC);
    GL_PROC(BlitFramebuffer, PFNGLBLITFRAMEBUFFERPROC);
    GL_PROC(CreateShader, PFNGLCREATESHADERPROC);
    GL_PROC(DeleteShader, PFNGLDELETESHADERPROC);
    GL_PROC(ShaderBinary, PFNGLSHADERBINARYPROC);
    GL_PROC(SpecializeShader, PFNGLSPECIALIZESHADERPROC);
    GL_PROC(GetShaderiv, PFNGLGETSHADERIVPROC);
    GL_PROC(GetShaderInfoLog, PFNGLGETSHADERINFOLOGPROC);
    GL_PROC(CreateProgram, PFNGLCREATEPROGRAMPROC);
    GL_PROC(DeleteProgram, PFNGLDELETEPROGRAMPROC);
    GL_PROC(AttachShader, PFNGLATTACHSHADERPROC);
    GL_PROC(LinkProgram, PFNGLLINKPROGRAMPROC);
    GL_PROC(GetProgramiv, PFNGLGETPROGRAMIVPROC);
    GL_PROC(GetProgramInfoLog, PFNGLGETPROGRAMINFOLOGPROC);
    GL_PROC(UseProgram, PFNGLUSEPROGRAMPROC);
    GL_PROC(DrawArrays, PFNGLDRAWARRAYSPROC);
    GL_PROC(DrawElementsBaseVertex, PFNGLDRAWELEMENTSBASEVERTEXPROC);
#undef GL_PROC
};

void Diagnostic(const char* message) {
#ifdef _WIN32
    OutputDebugStringA(message);
    OutputDebugStringA("\n");
#endif
    std::fprintf(stderr, "OpenGL: %s\n", message);
}

struct Context {
#ifdef _WIN32
    HMODULE library = nullptr;
    HWND window = nullptr;
    HDC dc = nullptr;
    HGLRC context = nullptr;
    using CreateContextFn = HGLRC(WINAPI*)(HDC);
    using DeleteContextFn = BOOL(WINAPI*)(HGLRC);
    using MakeCurrentFn = BOOL(WINAPI*)(HDC, HGLRC);
    using GetCurrentContextFn = HGLRC(WINAPI*)();
    using GetCurrentDCFn = HDC(WINAPI*)();
    using GetProcFn = PROC(WINAPI*)(LPCSTR);
    CreateContextFn create = nullptr;
    DeleteContextFn destroy = nullptr;
    MakeCurrentFn make = nullptr;
    GetCurrentContextFn getCurrentContext = nullptr;
    GetCurrentDCFn getCurrentDC = nullptr;
    GetProcFn getProc = nullptr;
    using SwapIntervalFn = BOOL(WINAPI*)(int);
    SwapIntervalFn swapInterval = nullptr;
#else
    SDL_Window* window = nullptr;
    SDL_GLContext context = nullptr;
#endif
    GL gl;
    std::unordered_set<const void*> images, buffers, shaders;

    ~Context() {
#ifdef _WIN32
        if (context) {
            make(nullptr, nullptr);
            destroy(context);
        }
        if (dc) ReleaseDC(window, dc);
        if (library) FreeLibrary(library);
#else
        if (context) SDL_GL_DeleteContext(context);
#endif
    }
    bool Current() const {
#ifdef _WIN32
        if (!context || !make || !getCurrentContext || !getCurrentDC) return false;
        // WGL's current context/DC are thread-local; switching threads or an
        // external context still performs the original binding operation.
        if (getCurrentContext() == context && getCurrentDC() == dc) return true;
        return make(dc, context);
#else
        if (!window || !context) return false;
        if (SDL_GL_GetCurrentContext() == context && SDL_GL_GetCurrentWindow() == window) return true;
        return SDL_GL_MakeCurrent(window, context) == 0;
#endif
    }
#ifdef _WIN32
    PROC Resolve(const char* name) const {
        PROC address = getProc(name);
        const auto value = reinterpret_cast<std::uintptr_t>(address);
        if (!address || value <= 3 || value == ~std::uintptr_t(0))
            address = reinterpret_cast<PROC>(GetProcAddress(library, name));
        return address;
    }
#else
    void* Resolve(const char* name) const { return SDL_GL_GetProcAddress(name); }
#endif
    bool Good(const char* operation) {
        const GLenum error = gl.GetError();
        if (!error) return true;
        char message[160];
        std::snprintf(message, sizeof(message), "%s failed: GL error 0x%x", operation, error);
        Diagnostic(message);
        while (gl.GetError()) {}
        return false;
    }
    bool Has(const char* extension) const {
        GLint count = 0;
        gl.GetIntegerv(GL_NUM_EXTENSIONS, &count);
        for (GLint index = 0; index < count; ++index) {
            const auto* name = gl.GetStringi(GL_EXTENSIONS, index);
            if (name && std::strcmp(reinterpret_cast<const char*>(name), extension) == 0)
                return true;
        }
        return false;
    }
};

// Both the capability probe and the device use the same context requirements.
bool CreateContext(Context& ctx, void* window) {
#ifdef _WIN32
    ctx.library = LoadLibraryA("opengl32.dll");
    if (!ctx.library) return false;
    ctx.create = reinterpret_cast<Context::CreateContextFn>(GetProcAddress(ctx.library, "wglCreateContext"));
    ctx.destroy = reinterpret_cast<Context::DeleteContextFn>(GetProcAddress(ctx.library, "wglDeleteContext"));
    ctx.make = reinterpret_cast<Context::MakeCurrentFn>(GetProcAddress(ctx.library, "wglMakeCurrent"));
    ctx.getCurrentContext = reinterpret_cast<Context::GetCurrentContextFn>(GetProcAddress(ctx.library, "wglGetCurrentContext"));
    ctx.getCurrentDC = reinterpret_cast<Context::GetCurrentDCFn>(GetProcAddress(ctx.library, "wglGetCurrentDC"));
    ctx.getProc = reinterpret_cast<Context::GetProcFn>(GetProcAddress(ctx.library, "wglGetProcAddress"));
    if (!ctx.create || !ctx.destroy || !ctx.make || !ctx.getProc || !ctx.getCurrentContext || !ctx.getCurrentDC) {
        Diagnostic("Required WGL context entry point is unavailable");
        return false;
    }
    ctx.window = static_cast<HWND>(window);
    ctx.dc = GetDC(ctx.window);
    if (!ctx.dc) return false;
    PIXELFORMATDESCRIPTOR format{};
    format.nSize = sizeof(format);
    format.nVersion = 1;
    format.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
    format.iPixelType = PFD_TYPE_RGBA;
    format.cColorBits = 32;
    format.cDepthBits = 24;
    format.cStencilBits = 8;
    const int currentFormat = GetPixelFormat(ctx.dc);
    if (!currentFormat) {
        const int chosen = ChoosePixelFormat(ctx.dc, &format);
        if (!chosen || !SetPixelFormat(ctx.dc, chosen, &format)) return false;
    } else {
        if (!DescribePixelFormat(ctx.dc, currentFormat, sizeof(format), &format) ||
            (format.dwFlags & (PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER)) !=
                (PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER)) return false;
    }
    ctx.context = ctx.create(ctx.dc);
    if (!ctx.Current()) return false;
    using CreateAttributesFn = HGLRC(WINAPI*)(HDC, HGLRC, const int*);
    auto createAttributes = reinterpret_cast<CreateAttributesFn>(ctx.Resolve("wglCreateContextAttribsARB"));
    if (!createAttributes) { Diagnostic("WGL_ARB_create_context is unavailable"); return false; }
    // WGL_CONTEXT_MAJOR_VERSION_ARB / MINOR / PROFILE_MASK / CORE_PROFILE_BIT.
    const int attributes[] = {0x2091, 4, 0x2092, 6, 0x9126, 1, 0};
    HGLRC modern = createAttributes(ctx.dc, nullptr, attributes);
    if (!modern) { Diagnostic("OpenGL 4.6 core context creation failed"); return false; }
    ctx.make(nullptr, nullptr);
    ctx.destroy(ctx.context);
    ctx.context = modern;
    if (!ctx.Current()) return false;
#else
    ctx.window = static_cast<SDL_Window*>(window);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 4);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 6);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    ctx.context = SDL_GL_CreateContext(ctx.window);
    if (!ctx.context || !ctx.Current()) { Diagnostic(SDL_GetError()); return false; }
#endif
    return true;
}

unsigned SampleCounts(PFNGLGETINTERNALFORMATIVPROC query, GLenum format) {
    GLint count = 0;
    query(GL_TEXTURE_2D_MULTISAMPLE, format, GL_NUM_SAMPLE_COUNTS, 1, &count);
    if (count <= 0 || count > 64) return 1;
    std::array<GLint, 64> samples{};
    query(GL_TEXTURE_2D_MULTISAMPLE, format, GL_SAMPLES, count, samples.data());
    unsigned mask = 1;
    for (int i = 0; i < count; ++i)
        if (samples[i] > 1 && samples[i] <= 16 && !(samples[i] & (samples[i] - 1)))
            mask |= static_cast<unsigned>(samples[i]);
    return mask;
}

struct FormatInfo {
    GLenum internal, external, type;
    unsigned bytes;
    unsigned block;
    bool depth;
};
constexpr GLenum kBC1 = 0x83f1, kBC2 = 0x83f2, kBC3 = 0x83f3;
constexpr GLenum kAnisotropy = 0x84fe, kMaxAnisotropy = 0x84ff;
FormatInfo Describe(Format format) {
    switch (format) {
        case Format::BGRA8: return {GL_RGBA8, GL_BGRA, GL_UNSIGNED_BYTE, 4, 0, false};
        case Format::RGBA8: return {GL_RGBA8, GL_RGBA, GL_UNSIGNED_BYTE, 4, 0, false};
        case Format::RGB565: return {GL_RGB565, GL_RGB, GL_UNSIGNED_SHORT_5_6_5, 2, 0, false};
        case Format::ARGB1555: return {GL_RGB5_A1, GL_BGRA, GL_UNSIGNED_SHORT_1_5_5_5_REV, 2, 0, false};
        case Format::ARGB4444: return {GL_RGBA4, GL_BGRA, GL_UNSIGNED_SHORT_4_4_4_4_REV, 2, 0, false};
        case Format::A8: return {GL_R8, GL_RED, GL_UNSIGNED_BYTE, 1, 0, false};
        case Format::L8: return {GL_R8, GL_RED, GL_UNSIGNED_BYTE, 1, 0, false};
        case Format::RG16F: return {GL_RG16F, GL_RG, GL_HALF_FLOAT, 4, 0, false};
        case Format::RGBA16F: return {GL_RGBA16F, GL_RGBA, GL_HALF_FLOAT, 8, 0, false};
        case Format::R32F: return {GL_R32F, GL_RED, GL_FLOAT, 4, 0, false};
        case Format::RGBA32F: return {GL_RGBA32F, GL_RGBA, GL_FLOAT, 16, 0, false};
        case Format::BC1: return {kBC1, 0, 0, 0, 8, false};
        case Format::BC2: return {kBC2, 0, 0, 0, 16, false};
        case Format::BC3: return {kBC3, 0, 0, 0, 16, false};
        case Format::Depth16: return {GL_DEPTH_COMPONENT16, GL_DEPTH_COMPONENT, GL_UNSIGNED_SHORT, 2, 0, true};
        case Format::Depth24Stencil8: return {GL_DEPTH24_STENCIL8, GL_DEPTH_STENCIL, GL_UNSIGNED_INT_24_8, 4, 0, true};
    }
    return {};
}
Extent LevelSize(const ImageDesc& desc, unsigned level) {
    return {std::max(1u, desc.size.width >> level), std::max(1u, desc.size.height >> level)};
}
GLenum PrimitiveMode(Primitive primitive) {
    switch (primitive) {
        case Primitive::Points: return GL_POINTS;
        case Primitive::Lines: return GL_LINES;
        case Primitive::LineStrip: return GL_LINE_STRIP;
        case Primitive::Triangles: return GL_TRIANGLES;
        case Primitive::TriangleStrip: return GL_TRIANGLE_STRIP;
        case Primitive::TriangleFan: return GL_TRIANGLE_FAN;
    }
    return GL_TRIANGLES;
}
GLenum ApiCompare(gpu::Compare value) {
    static constexpr GLenum modes[] = {GL_NEVER,GL_LESS,GL_EQUAL,GL_LEQUAL,GL_GREATER,GL_NOTEQUAL,GL_GEQUAL,GL_ALWAYS};
    return modes[static_cast<unsigned>(value)];
}
GLenum ApiBlend(BlendFactor value) {
    static constexpr GLenum modes[] = {GL_ZERO,GL_ONE,GL_SRC_COLOR,GL_ONE_MINUS_SRC_COLOR,GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA,GL_DST_ALPHA,GL_ONE_MINUS_DST_ALPHA,GL_DST_COLOR,GL_ONE_MINUS_DST_COLOR,GL_SRC_ALPHA_SATURATE,GL_CONSTANT_COLOR,GL_ONE_MINUS_CONSTANT_COLOR};
    return modes[static_cast<unsigned>(value)];
}
GLenum ApiBlendOperation(gpu::BlendOperation value) {
    static constexpr GLenum modes[] = {GL_FUNC_ADD,GL_FUNC_SUBTRACT,GL_FUNC_REVERSE_SUBTRACT,GL_MIN,GL_MAX};
    return modes[static_cast<unsigned>(value)];
}
GLenum ApiStencil(StencilOperation value) {
    static constexpr GLenum modes[] = {GL_KEEP,GL_ZERO,GL_REPLACE,GL_INCR,GL_DECR,GL_INVERT,GL_INCR_WRAP,GL_DECR_WRAP};
    return modes[static_cast<unsigned>(value)];
}
GLenum ApiAddress(AddressMode value) {
    static constexpr GLenum modes[] = {GL_REPEAT,GL_MIRRORED_REPEAT,GL_CLAMP_TO_EDGE,GL_CLAMP_TO_BORDER};
    return modes[static_cast<unsigned>(value)];
}

class GLImage final : public Image {
public:
    std::shared_ptr<Context> owner;
    GLuint id = 0, srgb = 0;
    GLenum target;
    GLImage(std::shared_ptr<Context> ctx, const ImageDesc& desc)
        : Image(desc), owner(std::move(ctx)),
          target(desc.samples > 1 ? GL_TEXTURE_2D_MULTISAMPLE :
                 desc.depth > 1 ? GL_TEXTURE_3D : desc.layers == 6 ? GL_TEXTURE_CUBE_MAP : GL_TEXTURE_2D) { owner->images.insert(this); }
    ~GLImage() override {
        owner->images.erase(this);
        if (owner->Current()) {
            if (srgb) owner->gl.DeleteTextures(1, &srgb);
            if (id) owner->gl.DeleteTextures(1, &id);
        }
    }
    GLuint SrgbView() {
        if (srgb) return srgb;
        GLenum format = 0;
        switch (desc.format) {
            case Format::BGRA8: case Format::RGBA8: format = GL_SRGB8_ALPHA8; break;
            case Format::BC1: format = 0x8c4d; break;
            case Format::BC2: format = 0x8c4e; break;
            case Format::BC3: format = 0x8c4f; break;
            default: return 0;
        }
        owner->gl.GenTextures(1, &srgb);
        owner->gl.TextureView(srgb, target, id, format, 0, desc.levels, 0, desc.layers);
        if(desc.opaqueAlpha){owner->gl.BindTexture(target,srgb);owner->gl.TexParameteri(target,GL_TEXTURE_SWIZZLE_A,GL_ONE);}
        if (!owner->Good("sRGB texture view")) {
            owner->gl.DeleteTextures(1, &srgb);
            srgb = 0;
        }
        return srgb;
    }
    GLenum Face(unsigned layer) const {
        return target == GL_TEXTURE_CUBE_MAP ? GL_TEXTURE_CUBE_MAP_POSITIVE_X + layer : target;
    }
};
class GLBuffer final : public Buffer {
public:
    std::shared_ptr<Context> owner;
    GLuint id = 0;
    GLBuffer(std::shared_ptr<Context> ctx, std::size_t size) : Buffer(size), owner(std::move(ctx)) { owner->buffers.insert(this); }
    ~GLBuffer() override { owner->buffers.erase(this); if (id && owner->Current()) owner->gl.DeleteBuffers(1, &id); }
};
class GLShader final : public Shader {
public:
    std::shared_ptr<Context> owner;
    GLuint id = 0;
    std::uint64_t serial;
    GLShader(std::shared_ptr<Context> ctx, Stage stage, std::uint64_t serial)
        : Shader(stage), owner(std::move(ctx)), serial(serial) { owner->shaders.insert(this); }
    ~GLShader() override { owner->shaders.erase(this); if (id && owner->Current()) owner->gl.DeleteShader(id); }
};

class GLOcclusionQuery final : public OcclusionQuery {
    std::shared_ptr<Context> owner;
    GLuint id=0;
    bool active=false,issued=false;
public:
    GLOcclusionQuery(std::shared_ptr<Context> context,GLuint name):owner(std::move(context)),id(name) {}
    ~GLOcclusionQuery() override { if(owner->Current()) {if(active)owner->gl.EndQuery(GL_SAMPLES_PASSED);owner->gl.DeleteQueries(1,&id);} }
    bool Begin() override {
        if(active||!owner->Current())return false;
        owner->gl.BeginQuery(GL_SAMPLES_PASSED,id);active=true;issued=false;
        return owner->Good("begin sun occlusion");
    }
    bool End() override {
        if(!active||!owner->Current())return false;
        owner->gl.EndQuery(GL_SAMPLES_PASSED);active=false;issued=true;
        return owner->Good("end sun occlusion");
    }
    int Result(unsigned& samples) override {
        if(!issued)return 1;
        if(!owner->Current())return -1;
        GLuint ready=0;owner->gl.GetQueryObjectuiv(id,GL_QUERY_RESULT_AVAILABLE,&ready);
        if(!ready)return 1;
        owner->gl.GetQueryObjectuiv(id,GL_QUERY_RESULT,&samples);
        return owner->Good("read sun occlusion")?0:-1;
    }
};
class OpenGLDevice final : public Device {
    std::shared_ptr<Context> context_ = std::make_shared<Context>();
    std::string name_="OpenGL 4.6 (native)";
    std::unique_ptr<GLImage> backBuffer_;
    Surface colour_{}, depth_{};
    GLuint framebuffer_ = 0, readFramebuffer_ = 0, copyFramebuffer_ = 0, vertexArray_ = 0;
    std::array<GLuint, 2> constants_{};
    struct ConstantData {
        std::array<std::byte, 4096> bytes{};
        std::size_t begin = 0, end = 0;
    };
    std::array<ConstantData, 2> constantData_{};
    GLuint renderParametersBuffer_ = 0;
    std::array<std::array<float, 4>, 4> renderParameters_{};
    std::array<GLuint, 32> samplers_{};
    std::array<bool, 32> shadowSamplers_{};
    std::array<GLImage*, 32> textures_{};
    std::array<bool,32> samplerUnsupported_{};
    std::array<SamplerDesc,32> samplerStates_{};
    PipelineState pipeline_{};
    bool pipelineValid_=true,pipelineInitialized_=false;
    std::array<bool, 16> attributes_{};
    std::array<GLBuffer*, 16> streams_{};
    std::array<unsigned, 16> offsets_{}, strides_{};
    std::vector<VertexAttribute> layout_;
    GLBuffer* indices_ = nullptr;
    bool wideIndices_ = false;
    GLShader* vertex_ = nullptr;
    GLShader* fragment_ = nullptr;
    std::map<std::pair<std::uint64_t, std::uint64_t>, GLuint> programs_;
    std::uint64_t nextShader_ = 1;
    bool targetValid_ = false, layoutValid_ = true, samplerValid_ = true;
    bool inFrame_ = false, initialized_ = false, compression_ = false, anisotropy_ = false;
    float maxAnisotropy_ = 1;

    GL& Api() { return context_->gl; }
    bool Current() { return initialized_ && context_->Current(); }
    void Toggle(GLenum state, bool enabled) { if (enabled) Api().Enable(state); else Api().Disable(state); }
    GLImage* ImageOf(Image* image) {
        return context_->images.contains(image) ? static_cast<GLImage*>(image) : nullptr;
    }
    GLBuffer* BufferOf(Buffer* buffer) {
        return context_->buffers.contains(buffer) ? static_cast<GLBuffer*>(buffer) : nullptr;
    }
    GLShader* ShaderOf(Shader* shader) {
        return context_->shaders.contains(shader) ? static_cast<GLShader*>(shader) : nullptr;
    }
    bool Valid(Surface surface) {
        auto* image = ImageOf(surface.image);
        return image && image->desc.depth == 1 && surface.level < image->desc.levels && surface.layer < image->desc.layers;
    }
    void Attach(GLenum binding, GLenum attachment, Surface surface) {
        auto* image = ImageOf(surface.image);
        GLuint id = image ? image->id : 0;
        if (image && attachment == GL_COLOR_ATTACHMENT0 && binding == GL_FRAMEBUFFER && pipeline_.blend.srgbWrite)
            id = image->SrgbView();
        Api().FramebufferTexture2D(binding, attachment, image ? image->Face(surface.layer) : GL_TEXTURE_2D,
                                  id, surface.level);
    }
    bool FramebufferComplete(GLenum binding) {
        return Api().CheckFramebufferStatus(binding) == GL_FRAMEBUFFER_COMPLETE;
    }
    bool SurfaceFramebuffer(GLuint framebuffer, GLenum binding, Surface surface) {
        if (!Valid(surface)) return false;
        const bool depth = Describe(surface.image->desc.format).depth;
        Api().BindFramebuffer(binding, framebuffer);
        Attach(binding, GL_COLOR_ATTACHMENT0, depth ? Surface{} : surface);
        Attach(binding, GL_DEPTH_STENCIL_ATTACHMENT, {});
        if (depth) Attach(binding, surface.image->desc.format == Format::Depth24Stencil8 ?
                          GL_DEPTH_STENCIL_ATTACHMENT : GL_DEPTH_ATTACHMENT, surface);
        if (binding == GL_READ_FRAMEBUFFER) Api().ReadBuffer(depth ? GL_NONE : GL_COLOR_ATTACHMENT0);
        else Api().DrawBuffer(depth ? GL_NONE : GL_COLOR_ATTACHMENT0);
        return FramebufferComplete(binding);
    }
    bool BindTarget() {
        Api().BindFramebuffer(GL_FRAMEBUFFER, framebuffer_);
        Attach(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, colour_);
        Attach(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, {});
        if (depth_.image) Attach(GL_FRAMEBUFFER, depth_.image->desc.format == Format::Depth24Stencil8 ?
                                GL_DEPTH_STENCIL_ATTACHMENT : GL_DEPTH_ATTACHMENT, depth_);
        Api().DrawBuffer(colour_.image ? GL_COLOR_ATTACHMENT0 : GL_NONE);
        Api().ReadBuffer(colour_.image ? GL_COLOR_ATTACHMENT0 : GL_NONE);
        targetValid_ = (!colour_.image || Valid(colour_)) && (!depth_.image || Valid(depth_)) &&
            FramebufferComplete(GL_FRAMEBUFFER);
        return targetValid_;
    }
    unsigned SamplerIndex(unsigned stage) const { return stage<32?stage:32; }
    void UpdateShadowSampler(unsigned index) {
        if (index < 16 || index >= 32) return;
        const unsigned bit = 1u << (index - 16);
        unsigned depth = std::bit_cast<unsigned>(renderParameters_[3][2]);
        unsigned filters = std::bit_cast<unsigned>(renderParameters_[3][3]);
        const auto* image = ImageOf(textures_[index]);
        depth = (depth & ~bit) | (image && Describe(image->desc.format).depth ? bit : 0u);
        filters = (filters & ~(bit | (bit << 16))) |
                  (samplerStates_[index].magFilter != Filter::Nearest ? bit : 0u) |
                  (samplerStates_[index].minFilter != Filter::Nearest ? bit << 16 : 0u);
        if (depth == std::bit_cast<unsigned>(renderParameters_[3][2]) &&
            filters == std::bit_cast<unsigned>(renderParameters_[3][3])) return;
        renderParameters_[3][2] = std::bit_cast<float>(depth);
        renderParameters_[3][3] = std::bit_cast<float>(filters);
        Api().BindBuffer(GL_UNIFORM_BUFFER, renderParametersBuffer_);
        Api().BufferSubData(GL_UNIFORM_BUFFER, 3 * sizeof(renderParameters_[0]),
                            sizeof(renderParameters_[3]), renderParameters_[3].data());
    }
    bool Prepare() {
        if (!Current() || !targetValid_ || !layoutValid_ || !samplerValid_ ||
            std::any_of(samplerUnsupported_.begin(),samplerUnsupported_.end(),[](bool value){return value;}) || !pipelineValid_ ||
            !ShaderOf(vertex_) || !ShaderOf(fragment_) || !inFrame_ ||
            (colour_.image && !Valid(colour_)) || (depth_.image && !Valid(depth_))) return false;
        for (const auto& attribute : layout_) {
            if (!BufferOf(streams_[attribute.stream]) || !strides_[attribute.stream]) return false;
        }
        const auto key = std::pair(vertex_->serial, fragment_->serial);
        auto found = programs_.find(key);
        if (found == programs_.end()) {
            const GLuint program = Api().CreateProgram();
            Api().AttachShader(program, vertex_->id);
            Api().AttachShader(program, fragment_->id);
            Api().LinkProgram(program);
            GLint linked = GL_FALSE;
            Api().GetProgramiv(program, GL_LINK_STATUS, &linked);
            if (!linked) {
                char log[4096]{};
                Api().GetProgramInfoLog(program, sizeof(log), nullptr, log);
                Diagnostic(log);
                Api().DeleteProgram(program);
                return false;
            }
            found = programs_.emplace(key, program).first;
        }
        Api().UseProgram(found->second);
        Api().BindFramebuffer(GL_FRAMEBUFFER, framebuffer_);
        Api().BindVertexArray(vertexArray_);
        for (const auto& attribute : layout_) {
            const auto* buffer = streams_[attribute.stream];
            GLenum type = GL_FLOAT;
            switch (attribute.type) {
                case VertexAttribute::Type::Float: type = GL_FLOAT; break;
                case VertexAttribute::Type::Byte: type = GL_UNSIGNED_BYTE; break;
                case VertexAttribute::Type::Short: type = GL_SHORT; break;
                case VertexAttribute::Type::Half: type = GL_HALF_FLOAT; break;
            }
            const std::uintptr_t offset = static_cast<std::uintptr_t>(offsets_[attribute.stream]) + attribute.offset;
            Api().BindBuffer(GL_ARRAY_BUFFER, buffer->id);
            // GL_BGRA is accepted by the pointer API, not AttribFormat.
            Api().VertexAttribPointer(attribute.location, attribute.bgra ? GL_BGRA : attribute.components,
                                      type, attribute.normalized, strides_[attribute.stream],
                                      reinterpret_cast<void*>(offset));
        }
        return context_->Good("draw preparation");
    }
    void ApplyBlend() {
        const auto& b=pipeline_.blend;
        const auto source=ApiBlend(b.source),destination=ApiBlend(b.destination);
        Api().BlendFuncSeparate(source,destination,b.separateAlpha?ApiBlend(b.alphaSource):source,b.separateAlpha?ApiBlend(b.alphaDestination):destination);
        const auto operation=ApiBlendOperation(b.operation);
        Api().BlendEquationSeparate(operation,b.separateAlpha?ApiBlendOperation(b.alphaOperation):operation);
    }
    void ApplyStencil() {
        const auto& s=pipeline_.stencil;
        Api().StencilFuncSeparate(GL_FRONT_AND_BACK,ApiCompare(s.front.compare),s.reference,s.readMask);
        Api().StencilOpSeparate(GL_FRONT_AND_BACK,ApiStencil(s.front.fail),ApiStencil(s.front.depthFail),ApiStencil(s.front.pass));
        if(s.twoSided) {
            Api().StencilFuncSeparate(GL_BACK,ApiCompare(s.back.compare),s.reference,s.readMask);
            Api().StencilOpSeparate(GL_BACK,ApiStencil(s.back.fail),ApiStencil(s.back.depthFail),ApiStencil(s.back.pass));
        }
        Api().StencilMask(s.writeMask);
    }
    void UniformUpload(unsigned binding, const void* values, std::size_t bytes) {
        if (!Current() || binding>=constants_.size() || bytes>4096) {
            layoutValid_ = false;
            return;
        }
        auto& cached = constantData_[binding];
        const std::size_t offset = 0, end = bytes;
        // Track only one contiguous known range; disjoint writes may upload
        // again, but never make an unknown byte eligible for the fast path.
        if (bytes && offset >= cached.begin && end <= cached.end &&
            std::memcmp(cached.bytes.data() + offset, values, bytes) == 0)
            return;
        Api().BindBuffer(GL_UNIFORM_BUFFER, constants_[binding]);
        Api().BufferSubData(GL_UNIFORM_BUFFER, offset, bytes, values);
        if (!context_->Good("constant upload")) {
            cached.begin = cached.end = 0;
            layoutValid_ = false;
            return;
        }
        if (bytes) {
            std::memcpy(cached.bytes.data() + offset, values, bytes);
            if (offset > cached.end || end < cached.begin) {
                cached.begin = offset;
                cached.end = end;
            } else {
                cached.begin = std::min(cached.begin, offset);
                cached.end = std::max(cached.end, end);
            }
        }
    }
public:
    ~OpenGLDevice() override {
        if (!Current()) return;
        for (const auto& entry : programs_) Api().DeleteProgram(entry.second);
        Api().DeleteSamplers(samplers_.size(), samplers_.data());
        Api().DeleteBuffers(constants_.size(), constants_.data());
        Api().DeleteBuffers(1, &renderParametersBuffer_);
        const GLuint framebuffers[] = {framebuffer_, readFramebuffer_, copyFramebuffer_};
        Api().DeleteFramebuffers(3, framebuffers);
        Api().DeleteVertexArrays(1, &vertexArray_);
        backBuffer_.reset();
    }
    const char* Name() const override { return name_.c_str(); }
    bool Initialize(void* window, Extent size, bool vsync) override;
    bool Resize(Extent size, bool vsync) override;
    bool BeginFrame() override {
        if (!Current() || inFrame_) return false;
        inFrame_ = BindTarget();
        return inFrame_ && context_->Good("begin frame");
    }
    bool EndFrame() override {
        if (!Current() || !inFrame_) return false;
        inFrame_ = false;
        Api().Flush();
        return context_->Good("end frame");
    }
    bool Present() override;
    Surface BackBuffer() override { return {backBuffer_.get()}; }
    std::unique_ptr<OcclusionQuery> CreateOcclusionQuery() override {
        if(!Current())return {};
        GLuint id=0;Api().GenQueries(1,&id);
        return id?std::make_unique<GLOcclusionQuery>(context_,id):nullptr;
    }
    std::unique_ptr<Image> CreateImage(const ImageDesc& description) override;
    bool Upload(Image& image, unsigned level, unsigned layer, const void* bytes, unsigned pitch) override;
    bool Readback(Surface surface, void* bytes, unsigned pitch) override;
    bool Copy(Surface from, const Rect* source, Surface to, const Rect* destination, bool linear) override;
    std::unique_ptr<Buffer> CreateBuffer(std::size_t size) override {
        if (!Current() || !size || size > static_cast<std::size_t>(std::numeric_limits<GLsizeiptr>::max())) return {};
        auto buffer = std::make_unique<GLBuffer>(context_, size);
        Api().GenBuffers(1, &buffer->id);
        Api().BindBuffer(GL_COPY_WRITE_BUFFER, buffer->id);
        Api().BufferData(GL_COPY_WRITE_BUFFER, size, nullptr, GL_DYNAMIC_DRAW);
        if (!buffer->id || !context_->Good("create buffer")) return {};
        return buffer;
    }
    bool Upload(Buffer& buffer, std::size_t offset, std::span<const std::byte> bytes) override {
        auto* native = BufferOf(&buffer);
        if (!Current() || !native || offset > buffer.size || bytes.size() > buffer.size - offset) return false;
        Api().BindBuffer(GL_COPY_WRITE_BUFFER, native->id);
        Api().BufferSubData(GL_COPY_WRITE_BUFFER, offset, bytes.size(), bytes.data());
        return context_->Good("upload buffer");
    }
    std::unique_ptr<Shader> CreateShader(const ShaderDesc& description) override;
    void SetTarget(Surface colour, Surface depth) override {
        if (!Current()) { targetValid_ = false; return; }
        if ((!colour.image && !depth.image) || (colour.image && (!Valid(colour) || Describe(colour.image->desc.format).depth)) ||
            (depth.image && (!Valid(depth) || !Describe(depth.image->desc.format).depth))) {
            targetValid_ = false;
            return;
        }
        colour_ = colour;
        depth_ = depth;
        BindTarget();
        targetValid_ = targetValid_ && context_->Good("set target");
    }
    void SetViewport(const Viewport& viewport) override {
        if (!Current()) return;
        Api().Viewport(viewport.x, viewport.y, viewport.width, viewport.height);
        Api().DepthRange(viewport.nearDepth, viewport.farDepth);
        renderParameters_[3][0] = viewport.width ? 1.f / viewport.width : 0.f;
        renderParameters_[3][1] = viewport.height ? -1.f / viewport.height : 0.f;
        Api().BindBuffer(GL_UNIFORM_BUFFER, renderParametersBuffer_);
        Api().BufferSubData(GL_UNIFORM_BUFFER, 3 * sizeof(renderParameters_[0]),
                            sizeof(renderParameters_[3]), renderParameters_[3].data());
        if (!context_->Good("viewport")) targetValid_ = false;
    }
    bool Clear(unsigned flags, unsigned colour, float depth, unsigned stencil) override;
    bool ClearRectangles(std::span<const Rect> rectangles, unsigned flags, unsigned colour, float depth, unsigned stencil) override;
    void SetTexture(unsigned stage, Image* image) override;
    void SetSampler(unsigned stage, const SamplerDesc& sampler) override;
    void SetPipelineState(const PipelineState& state) override;
    void SetVertexLayout(std::span<const VertexAttribute> attributes) override;
    void SetVertexStream(unsigned stream, Buffer* buffer, unsigned offset, unsigned stride) override {
        if (!Current() || stream >= streams_.size()) { layoutValid_ = false; return; }
        auto* native = BufferOf(buffer);
        if (buffer && (!native || offset > buffer->size)) { layoutValid_ = false; return; }
        streams_[stream] = native;
        offsets_[stream] = offset;
        strides_[stream] = stride;
        Api().BindVertexArray(vertexArray_);
        // The complete per-attribute format is bound in Prepare(), including BGRA colour inputs.
    }
    void SetIndexBuffer(Buffer* buffer, bool wide) override {
        if (!Current()) return;
        indices_ = BufferOf(buffer);
        wideIndices_ = wide;
        Api().BindVertexArray(vertexArray_);
        Api().BindBuffer(GL_ELEMENT_ARRAY_BUFFER, indices_ ? indices_->id : 0);
    }
    void SetShaders(Shader* vertex, Shader* fragment) override {
        vertex_ = ShaderOf(vertex);
        fragment_ = ShaderOf(fragment);
        if (vertex_ && vertex_->stage != Stage::Vertex) vertex_ = nullptr;
        if (fragment_ && fragment_->stage != Stage::Fragment) fragment_ = nullptr;
    }
    void SetUniforms(Stage stage, std::span<const std::byte> bytes) override {
        UniformUpload(static_cast<unsigned>(stage),bytes.data(),bytes.size());
    }
    bool DrawIndexed(Primitive primitive, int base, unsigned first, unsigned count) override {
        const unsigned elementSize = wideIndices_ ? 4 : 2;
        if (!BufferOf(indices_) || first > indices_->size / elementSize || count > indices_->size / elementSize - first ||
            count > static_cast<unsigned>(std::numeric_limits<GLsizei>::max()) || !Prepare()) return false;
        Api().DrawElementsBaseVertex(PrimitiveMode(primitive), count, wideIndices_ ? GL_UNSIGNED_INT : GL_UNSIGNED_SHORT,
                                    reinterpret_cast<void*>(static_cast<std::uintptr_t>(first) * elementSize), base);
        return context_->Good("indexed draw");
    }
    bool Draw(Primitive primitive, unsigned first, unsigned count) override {
        if (first > static_cast<unsigned>(std::numeric_limits<GLint>::max()) ||
            count > static_cast<unsigned>(std::numeric_limits<GLsizei>::max()) || !Prepare()) return false;
        for (const auto& attribute : layout_) {
            const auto* buffer = streams_[attribute.stream];
            const unsigned componentSize = attribute.type == VertexAttribute::Type::Byte ? 1 :
                                           attribute.type == VertexAttribute::Type::Float ? 4 : 2;
            const std::uint64_t end = static_cast<std::uint64_t>(offsets_[attribute.stream]) + attribute.offset +
                                     (static_cast<std::uint64_t>(first) + (count ? count - 1 : 0)) * strides_[attribute.stream] +
                                     attribute.components * componentSize;
            if (count && end > buffer->size) return false;
        }
        Api().DrawArrays(PrimitiveMode(primitive), first, count);
        return context_->Good("draw");
    }
};

bool OpenGLDevice::Initialize(void* window, Extent size, bool vsync) {
    if (initialized_ || !window || !size.width || !size.height) return false;
    auto& ctx = *context_;
    if (!CreateContext(ctx, window)) return false;
#define LOAD(name) \
    ctx.gl.name = reinterpret_cast<decltype(ctx.gl.name)>(ctx.Resolve("gl" #name)); \
    if (!ctx.gl.name) { Diagnostic("Missing entry point gl" #name); return false; }
    LOAD(GetError);
    LOAD(GenQueries);LOAD(DeleteQueries);LOAD(BeginQuery);LOAD(EndQuery);LOAD(GetQueryObjectuiv);
    LOAD(GetIntegerv);
    LOAD(GetFloatv);
    LOAD(GetInternalformativ);
    LOAD(GetTexLevelParameteriv);
    LOAD(GetStringi);
    LOAD(GetString);
    LOAD(Enable);
    LOAD(Disable);
    LOAD(ClipControl);
    LOAD(Viewport);
    LOAD(Scissor);
    LOAD(DepthRange);
    LOAD(DepthMask);
    LOAD(DepthFunc);
    LOAD(ColorMask);
    LOAD(BlendFuncSeparate);
    LOAD(BlendEquationSeparate);
    LOAD(BlendColor);
    LOAD(CullFace);
    LOAD(FrontFace);
    LOAD(PolygonMode);
    LOAD(PolygonOffset);
    LOAD(StencilFuncSeparate);
    LOAD(StencilOpSeparate);
    LOAD(StencilMask);
    LOAD(PointSize);
    LOAD(SampleMaski);
    LOAD(ClearColor);
    LOAD(ClearDepth);
    LOAD(ClearStencil);
    LOAD(Clear);
    LOAD(Flush);
    LOAD(GenTextures);
    LOAD(DeleteTextures);
    LOAD(BindTexture);
    LOAD(ActiveTexture);
    LOAD(TexStorage3D);
    LOAD(TexSubImage3D);
    LOAD(CompressedTexSubImage3D);
    LOAD(TexStorage2D);
    LOAD(TextureView);
    LOAD(TexStorage2DMultisample);
    LOAD(TexSubImage2D);
    LOAD(CompressedTexSubImage2D);
    LOAD(TexParameteri);
    LOAD(PixelStorei);
    LOAD(GetTexImage);
    LOAD(GetCompressedTexImage);
    LOAD(GenSamplers);
    LOAD(DeleteSamplers);
    LOAD(BindSampler);
    LOAD(SamplerParameteri);
    LOAD(SamplerParameterf);
    LOAD(SamplerParameterfv);
    LOAD(GenBuffers);
    LOAD(DeleteBuffers);
    LOAD(BindBuffer);
    LOAD(BufferData);
    LOAD(BufferSubData);
    LOAD(BindBufferBase);
    LOAD(GenVertexArrays);
    LOAD(DeleteVertexArrays);
    LOAD(BindVertexArray);
    LOAD(EnableVertexAttribArray);
    LOAD(DisableVertexAttribArray);
    LOAD(VertexAttribPointer);
    LOAD(GenFramebuffers);
    LOAD(DeleteFramebuffers);
    LOAD(BindFramebuffer);
    LOAD(FramebufferTexture2D);
    LOAD(CheckFramebufferStatus);
    LOAD(DrawBuffer);
    LOAD(ReadBuffer);
    LOAD(BlitFramebuffer);
    LOAD(CreateShader);
    LOAD(DeleteShader);
    LOAD(ShaderBinary);
    LOAD(SpecializeShader);
    LOAD(GetShaderiv);
    LOAD(GetShaderInfoLog);
    LOAD(CreateProgram);
    LOAD(DeleteProgram);
    LOAD(AttachShader);
    LOAD(LinkProgram);
    LOAD(GetProgramiv);
    LOAD(GetProgramInfoLog);
    LOAD(UseProgram);
    LOAD(DrawArrays);
    LOAD(DrawElementsBaseVertex);
#undef LOAD
#ifdef _WIN32
    ctx.swapInterval = reinterpret_cast<Context::SwapIntervalFn>(ctx.Resolve("wglSwapIntervalEXT"));
#endif
    GLint major = 0, minor = 0, textureUnits = 0, blocks = 0;
    Api().GetIntegerv(GL_MAJOR_VERSION, &major);
    Api().GetIntegerv(GL_MINOR_VERSION, &minor);
    Api().GetIntegerv(GL_MAX_COMBINED_TEXTURE_IMAGE_UNITS, &textureUnits);
    Api().GetIntegerv(GL_MAX_UNIFORM_BUFFER_BINDINGS, &blocks);
    if (major < 4 || (major == 4 && minor < 6) || textureUnits < 38 || blocks < 39) return false;
    GLint binaryCount = 0;
    Api().GetIntegerv(GL_NUM_SHADER_BINARY_FORMATS, &binaryCount);
    if (binaryCount <= 0 || binaryCount > 256) return false;
    std::vector<GLint> formats(binaryCount);
    Api().GetIntegerv(GL_SHADER_BINARY_FORMATS, formats.data());
    if (std::find(formats.begin(), formats.end(), GL_SHADER_BINARY_FORMAT_SPIR_V) == formats.end()) return false;
    compression_ = ctx.Has("GL_EXT_texture_compression_s3tc") || ctx.Has("GL_S3_s3tc");
    anisotropy_ = ctx.Has("GL_EXT_texture_filter_anisotropic") || ctx.Has("GL_ARB_texture_filter_anisotropic");
    if (anisotropy_) Api().GetFloatv(kMaxAnisotropy, &maxAnisotropy_);
    const auto* renderer=Api().GetString(GL_RENDERER);
    if(renderer){name_+=": ";name_+=reinterpret_cast<const char*>(renderer);Diagnostic(name_.c_str());}
    Api().ClipControl(GL_UPPER_LEFT, GL_ZERO_TO_ONE);
    Api().GenVertexArrays(1, &vertexArray_);
    Api().BindVertexArray(vertexArray_);
    Api().GenFramebuffers(1, &framebuffer_);
    Api().GenFramebuffers(1, &readFramebuffer_);
    Api().GenFramebuffers(1, &copyFramebuffer_);
    Api().GenBuffers(constants_.size(), constants_.data());
    const std::array<std::byte, 4096> zeros{};
    for (unsigned binding = 0; binding < constants_.size(); ++binding) {
        // A recreated UBO requires its first upload even when it contains zero.
        constantData_[binding].begin = constantData_[binding].end = 0;
        Api().BindBuffer(GL_UNIFORM_BUFFER, constants_[binding]);
        Api().BufferData(GL_UNIFORM_BUFFER, zeros.size(), zeros.data(), GL_DYNAMIC_DRAW);
        Api().BindBufferBase(GL_UNIFORM_BUFFER, binding, constants_[binding]);
    }
    renderParameters_[0][2] = static_cast<float>(Compare::Always);
    renderParameters_[2][1] = renderParameters_[2][2] = 1;
    Api().GenBuffers(1, &renderParametersBuffer_);
    Api().BindBuffer(GL_UNIFORM_BUFFER, renderParametersBuffer_);
    Api().BufferData(GL_UNIFORM_BUFFER, sizeof(renderParameters_), renderParameters_.data(), GL_DYNAMIC_DRAW);
    Api().BindBufferBase(GL_UNIFORM_BUFFER, 38, renderParametersBuffer_);
    Api().GenSamplers(samplers_.size(), samplers_.data());
    shadowSamplers_.fill(false);
    for (unsigned index = 0; index < samplers_.size(); ++index) {
        samplerStates_[index]=SamplerDesc{};
        Api().SamplerParameteri(samplers_[index], GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        Api().SamplerParameteri(samplers_[index], GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        Api().BindSampler(6 + index, samplers_[index]);
    }
    initialized_ = true;
    pipeline_=PipelineState{};
    Api().Enable(GL_DEPTH_TEST);
    Api().DepthMask(GL_TRUE);
    Api().DepthFunc(GL_LEQUAL);
    Api().Enable(GL_CULL_FACE);
    Api().FrontFace(GL_CCW);
    Api().CullFace(GL_BACK);
    if (!ctx.Good("initialize") || !Resize(size, vsync)) return false;
    return true;
}

bool OpenGLDevice::Resize(Extent size, bool vsync) {
    if (!Current() || inFrame_ || !size.width || !size.height) return false;
#ifdef _WIN32
    if (context_->swapInterval) {
        if (!context_->swapInterval(vsync ? 1 : 0)) return false;
    } else if (vsync) {
        Diagnostic("WGL_EXT_swap_control is unavailable; vsync cannot be honored");
        return false;
    }
#else
    if (SDL_GL_SetSwapInterval(vsync ? 1 : 0) != 0 && vsync) { Diagnostic(SDL_GetError()); return false; }
#endif
    // Window mode changes keep the render size and existing surface handles.
    if (!backBuffer_ || backBuffer_->desc.size.width != size.width ||
        backBuffer_->desc.size.height != size.height) {
        auto replacement = CreateImage({size, Format::BGRA8, 1, 1, 1, true});
        if (!replacement) return false;
        const bool bound = colour_.image == backBuffer_.get() || !colour_.image;
        backBuffer_.reset(static_cast<GLImage*>(replacement.release()));
        if (bound) colour_ = {backBuffer_.get()};
    }
    // The runtime recreates size-dependent depth resources after resize.
    depth_ = {};
    SetViewport({0, 0, size.width, size.height, 0, 1});
    return BindTarget() && context_->Good("resize");
}

bool OpenGLDevice::Present() {
    if (!Current() || inFrame_ || !backBuffer_) return false;
    if (!SurfaceFramebuffer(readFramebuffer_, GL_READ_FRAMEBUFFER, {backBuffer_.get()})) return false;
    Api().BindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);
    Api().DrawBuffer(GL_BACK);
    Api().Disable(GL_SCISSOR_TEST);
    const auto size = backBuffer_->desc.size;
    int clientWidth = 0, clientHeight = 0;
#ifdef _WIN32
    RECT client{};
    if (!GetClientRect(context_->window, &client)) return false;
    clientWidth = client.right; clientHeight = client.bottom;
#else
    SDL_GL_GetDrawableSize(context_->window, &clientWidth, &clientHeight);
#endif
    if (clientWidth <= 0 || clientHeight <= 0) return false;
    // Texture row zero is the game's top edge under upper-left clip control;
    // the window-system framebuffer still presents physical row zero at bottom.
    bool copied;
    {
        Api().BlitFramebuffer(0, 0, size.width, size.height, 0, clientHeight, clientWidth, 0,
                              GL_COLOR_BUFFER_BIT, GL_NEAREST);
        copied = context_->Good("present blit");
    }
    BindTarget();
    Toggle(GL_SCISSOR_TEST, pipeline_.raster.scissor != 0);
    bool swapped = false;
    if (copied) {
#ifdef _WIN32
        swapped = SwapBuffers(context_->dc);
#else
        SDL_GL_SwapWindow(context_->window);
        swapped = true; // SDL exposes swap errors through context creation, not this void operation.
#endif
    }
    return copied && swapped;
}

std::unique_ptr<Image> OpenGLDevice::CreateImage(const ImageDesc& description) {
    if (!Current() || !description.size.width || !description.size.height || !description.depth || !description.levels ||
        description.levels > 32 || (description.layers != 1 && description.layers != 6) ||
        !description.samples || (description.layers == 6 && description.size.width != description.size.height)) return {};
    const auto format = Describe(description.format);
    if (description.depth > 1 && (description.layers != 1 || description.samples != 1 || description.target || format.depth)) return {};
    unsigned maxLevels = 1;
    for (unsigned edge = std::max({description.size.width, description.size.height, description.depth}); edge > 1; edge >>= 1) ++maxLevels;
    if (description.levels > maxLevels || (format.block && (!compression_ || description.target)) ||
        (description.samples > 1 && (description.layers != 1 || description.levels != 1 || format.block))) return {};
    GLint maxSize = 0, maxSamples = 0;
    Api().GetIntegerv(description.depth > 1 ? GL_MAX_3D_TEXTURE_SIZE : description.layers == 6 ? GL_MAX_CUBE_MAP_TEXTURE_SIZE : GL_MAX_TEXTURE_SIZE, &maxSize);
    Api().GetIntegerv(GL_MAX_SAMPLES, &maxSamples);
    if (description.size.width > static_cast<unsigned>(maxSize) || description.size.height > static_cast<unsigned>(maxSize) ||
        description.depth > static_cast<unsigned>(maxSize) || description.samples > static_cast<unsigned>(maxSamples)) return {};
    if (description.samples > 1 &&
        !(SampleCounts(Api().GetInternalformativ, format.internal) & description.samples)) return {};
    auto image = std::make_unique<GLImage>(context_, description);
    Api().GenTextures(1, &image->id);
    Api().ActiveTexture(GL_TEXTURE0);
    Api().BindTexture(image->target, image->id);
    if (description.samples > 1) {
        Api().TexStorage2DMultisample(image->target, description.samples, format.internal,
                                    description.size.width, description.size.height, GL_TRUE);
        GLint actualSamples = 0;
        Api().GetTexLevelParameteriv(image->target, 0, GL_TEXTURE_SAMPLES, &actualSamples);
        if (!context_->Good("multisample image") || actualSamples != static_cast<int>(description.samples)) return {};
        static unsigned reportedFormats = 0;
        const unsigned bit = format.depth ? 2u : 1u;
        if (!(reportedFormats & bit)) {
            reportedFormats |= bit;
            LogInfo("OpenGL MSAA attachment: format=0x%x, %ux%u, requested=%u, GL_TEXTURE_SAMPLES=%d",
                    format.internal, description.size.width, description.size.height, description.samples, actualSamples);
        }
    } else {
        if (description.depth > 1)
            Api().TexStorage3D(image->target, description.levels, format.internal,
                               description.size.width, description.size.height, description.depth);
        else Api().TexStorage2D(image->target, description.levels, format.internal,
                               description.size.width, description.size.height);
        Api().TexParameteri(image->target, GL_TEXTURE_MAX_LEVEL, description.levels - 1);
        if (description.format == Format::A8 || description.format == Format::L8) {
            const bool alpha = description.format == Format::A8;
            Api().TexParameteri(image->target, GL_TEXTURE_SWIZZLE_R, alpha ? GL_ONE : GL_RED);
            Api().TexParameteri(image->target, GL_TEXTURE_SWIZZLE_G, alpha ? GL_ONE : GL_RED);
            Api().TexParameteri(image->target, GL_TEXTURE_SWIZZLE_B, alpha ? GL_ONE : GL_RED);
            Api().TexParameteri(image->target, GL_TEXTURE_SWIZZLE_A, alpha ? GL_RED : GL_ONE);
        }
    }
    if(description.opaqueAlpha && description.samples==1)Api().TexParameteri(image->target,GL_TEXTURE_SWIZZLE_A,GL_ONE);
    if (!image->id || !context_->Good("create image")) return {};
    return image;
}

bool OpenGLDevice::Upload(Image& resource, unsigned level, unsigned layer, const void* bytes, unsigned pitch) {
    auto* image = ImageOf(&resource);
    if (!Current() || !image || !bytes || (level >= image->desc.levels || layer >= (image->desc.depth > 1 ? std::max(image->desc.depth >> level,1u) : image->desc.layers)) || image->desc.samples != 1) return false;
    const auto size = LevelSize(image->desc, level);
    const auto format = Describe(image->desc.format);
    const unsigned rows = format.block ? (size.height + 3) / 4 : size.height;
    const unsigned rowSize = format.block ? ((size.width + 3) / 4) * format.block : size.width * format.bytes;
    if (pitch < rowSize) return false;
    const auto packedSize = static_cast<std::size_t>(rowSize) * rows;
    if (packedSize > static_cast<std::size_t>(std::numeric_limits<GLsizei>::max())) return false;
    std::vector<std::byte> packed;
    if (pitch != rowSize) {
        packed.resize(packedSize);
        for (unsigned row = 0; row < rows; ++row)
            std::memcpy(packed.data() + row * rowSize, static_cast<const std::byte*>(bytes) + static_cast<std::size_t>(row) * pitch, rowSize);
        bytes = packed.data();
    }
    Api().ActiveTexture(GL_TEXTURE0);
    Api().BindTexture(image->target, image->id);
    Api().PixelStorei(GL_UNPACK_ALIGNMENT, 1);
    Api().PixelStorei(GL_UNPACK_ROW_LENGTH, 0);
    if (image->desc.depth > 1) {
        if (format.block) Api().CompressedTexSubImage3D(image->target,level,0,0,layer,size.width,size.height,1,format.internal,packedSize,bytes);
        else Api().TexSubImage3D(image->target,level,0,0,layer,size.width,size.height,1,format.external,format.type,bytes);
    } else if (format.block) Api().CompressedTexSubImage2D(image->Face(layer), level, 0, 0, size.width, size.height,
                                                   format.internal, packedSize, bytes);
    else Api().TexSubImage2D(image->Face(layer), level, 0, 0, size.width, size.height, format.external, format.type, bytes);
    return context_->Good("upload image");
}

bool OpenGLDevice::Readback(Surface surface, void* bytes, unsigned pitch) {
    auto* image = ImageOf(surface.image);
    if (!Current() || !image || !bytes || !Valid(surface)) return false;
    if (image->desc.samples > 1) {
        ImageDesc single = image->desc;
        single.samples = 1;
        auto resolved = CreateImage(single);
        return resolved && Copy(surface, nullptr, {resolved.get()}, nullptr, false) &&
               Readback({resolved.get()}, bytes, pitch);
    }
    const auto size = LevelSize(image->desc, surface.level);
    const auto format = Describe(image->desc.format);
    const unsigned rows = format.block ? (size.height + 3) / 4 : size.height;
    const unsigned rowSize = format.block ? ((size.width + 3) / 4) * format.block : size.width * format.bytes;
    if (pitch < rowSize) return false;
    std::vector<std::byte> packed(static_cast<std::size_t>(rowSize) * rows);
    Api().ActiveTexture(GL_TEXTURE0);
    Api().BindTexture(image->target, image->id);
    Api().PixelStorei(GL_PACK_ALIGNMENT, 1);
    Api().PixelStorei(GL_PACK_ROW_LENGTH, 0);
    if (format.block) Api().GetCompressedTexImage(image->Face(surface.layer), surface.level, packed.data());
    else Api().GetTexImage(image->Face(surface.layer), surface.level, format.external, format.type, packed.data());
    if (!context_->Good("readback image")) return false;
    for (unsigned row = 0; row < rows; ++row)
        std::memcpy(static_cast<std::byte*>(bytes) + static_cast<std::size_t>(row) * pitch, packed.data() + row * rowSize, rowSize);
    return true;
}

bool OpenGLDevice::Copy(Surface from, const Rect* source, Surface to, const Rect* destination, bool linear) {
    if (!Current() || !Valid(from) || !Valid(to) ||
        (from.image == to.image && from.level == to.level && from.layer == to.layer)) return false;
    const auto firstFormat = Describe(from.image->desc.format), secondFormat = Describe(to.image->desc.format);
    if (firstFormat.block || secondFormat.block || firstFormat.depth != secondFormat.depth) return false;
    const auto a = LevelSize(from.image->desc, from.level), b = LevelSize(to.image->desc, to.level);
    const Rect sourceRect = source ? *source : Rect{0, 0, static_cast<int>(a.width), static_cast<int>(a.height)};
    const Rect targetRect = destination ? *destination : Rect{0, 0, static_cast<int>(b.width), static_cast<int>(b.height)};
    const auto validRect = [](Rect r, Extent extent) {
        return r.left >= 0 && r.top >= 0 && r.right > r.left && r.bottom > r.top &&
               r.right <= static_cast<int>(extent.width) && r.bottom <= static_cast<int>(extent.height);
    };
    if (!validRect(sourceRect, a) || !validRect(targetRect, b)) return false;
    const bool multisample = from.image->desc.samples > 1 || to.image->desc.samples > 1;
    if ((firstFormat.depth || multisample) && (linear ||
        sourceRect.right - sourceRect.left != targetRect.right - targetRect.left ||
        sourceRect.bottom - sourceRect.top != targetRect.bottom - targetRect.top)) return false;
    if ((firstFormat.depth && from.image->desc.format != to.image->desc.format) ||
        (from.image->desc.samples != to.image->desc.samples && to.image->desc.samples != 1)) return false;
    if (!SurfaceFramebuffer(readFramebuffer_, GL_READ_FRAMEBUFFER, from) ||
        !SurfaceFramebuffer(copyFramebuffer_, GL_DRAW_FRAMEBUFFER, to)) { BindTarget(); return false; }
    Api().Disable(GL_SCISSOR_TEST);
    // OpenGL4.6 section18.3.1 permits matching depth/stencil MSAA-to-single
    // blits. Preserve that native resolve contract; unlike Vulkan SAMPLE_ZERO,
    // the depth/stencil resolve is implementation-dependent.
    GLbitfield mask = firstFormat.depth ? GL_DEPTH_BUFFER_BIT : GL_COLOR_BUFFER_BIT;
    if (from.image->desc.format == Format::Depth24Stencil8) mask |= GL_STENCIL_BUFFER_BIT;
    Api().BlitFramebuffer(sourceRect.left, sourceRect.top, sourceRect.right, sourceRect.bottom,
                          targetRect.left, targetRect.top, targetRect.right, targetRect.bottom,
                          mask, linear ? GL_LINEAR : GL_NEAREST);
    const bool copied = context_->Good("copy surface");
    BindTarget();
    Toggle(GL_SCISSOR_TEST, pipeline_.raster.scissor != 0);
    return copied;
}

std::unique_ptr<Shader> OpenGLDevice::CreateShader(const ShaderDesc& description) {
    if (!Current() || description.code.empty() || description.code[0] != 0x07230203 ||
        description.code.size_bytes() > static_cast<std::size_t>(std::numeric_limits<GLsizei>::max())) return {};
    auto shader = std::make_unique<GLShader>(context_, description.stage, nextShader_++);
    shader->id = Api().CreateShader(description.stage == Stage::Vertex ? GL_VERTEX_SHADER : GL_FRAGMENT_SHADER);
    Api().ShaderBinary(1, &shader->id, GL_SHADER_BINARY_FORMAT_SPIR_V, description.code.data(), description.code.size_bytes());
    Api().SpecializeShader(shader->id, "main", 0, nullptr, nullptr);
    GLint compiled = GL_FALSE;
    Api().GetShaderiv(shader->id, GL_COMPILE_STATUS, &compiled);
    if (!compiled) {
        char log[4096]{};
        Api().GetShaderInfoLog(shader->id, sizeof(log), nullptr, log);
        Diagnostic(log);
        return {};
    }
    if (!context_->Good("SPIR-V specialization")) return {};
    return shader;
}

bool OpenGLDevice::Clear(unsigned flags, unsigned colour, float depth, unsigned stencil) {
    return ClearRectangles({}, flags, colour, depth, stencil);
}

bool OpenGLDevice::ClearRectangles(std::span<const Rect> rectangles, unsigned flags, unsigned colour, float depth, unsigned stencil) {
    if (!Current() || !targetValid_ || (flags & ~7u) ||
        (colour_.image && !Valid(colour_)) || (depth_.image && !Valid(depth_))) return false;
    if ((flags & 1u) && !colour_.image) return false;
    if ((flags & 6u) && !depth_.image) return false;
    if ((flags & 4u) && depth_.image->desc.format != Format::Depth24Stencil8) return false;
    const Surface target = colour_.image ? colour_ : depth_;
    if (!target.image) return false;
    const auto size = LevelSize(target.image->desc, target.level);
    for (const Rect rect : rectangles) {
        if (rect.left < 0 || rect.top < 0 || rect.right < rect.left || rect.bottom < rect.top ||
            rect.right > static_cast<int>(size.width) || rect.bottom > static_cast<int>(size.height)) return false;
    }
    GLint scissorEnabled = 0, scissorBox[4]{};
    Api().GetIntegerv(GL_SCISSOR_TEST, &scissorEnabled);
    Api().GetIntegerv(GL_SCISSOR_BOX, scissorBox);
    Api().BindFramebuffer(GL_FRAMEBUFFER, framebuffer_);
    Toggle(GL_SCISSOR_TEST, !rectangles.empty());
    Api().ColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    Api().DepthMask(GL_TRUE);
    Api().StencilMask(0xffffffffu);
    Api().ClearColor(((colour >> 16) & 255) / 255.f, ((colour >> 8) & 255) / 255.f,
                     (colour & 255) / 255.f, ((colour >> 24) & 255) / 255.f);
    Api().ClearDepth(depth);
    Api().ClearStencil(stencil);
    GLbitfield mask = 0;
    if (flags & 1u) mask |= GL_COLOR_BUFFER_BIT;
    if (flags & 2u) mask |= GL_DEPTH_BUFFER_BIT;
    if (flags & 4u) mask |= GL_STENCIL_BUFFER_BIT;
    if (rectangles.empty()) Api().Clear(mask);
    else for (const Rect rect : rectangles) {
        if (rect.right == rect.left || rect.bottom == rect.top) continue;
        // Upper-left clip control stores the game's top edge in texture row zero.
        Api().Scissor(rect.left, rect.top, rect.right - rect.left, rect.bottom - rect.top);
        Api().Clear(mask);
    }
    const bool cleared = context_->Good("clear");
    const unsigned channels = pipeline_.blend.colourMask;
    Api().ColorMask(channels & 1u, channels & 2u, channels & 4u, channels & 8u);
    Api().DepthMask(pipeline_.depth.write != 0);
    Api().StencilMask(pipeline_.stencil.writeMask);
    Api().Scissor(scissorBox[0], scissorBox[1], scissorBox[2], scissorBox[3]);
    Toggle(GL_SCISSOR_TEST, scissorEnabled != 0);
    return cleared;
}

void OpenGLDevice::SetTexture(unsigned stage, Image* resource) {
    const unsigned index = SamplerIndex(stage);
    if (!Current() || index == samplers_.size()) { samplerValid_ = false; return; }
    auto* image = ImageOf(resource);
    if (resource && (!image || image->desc.samples > 1)) { samplerValid_ = false; return; }
    const unsigned binding = 6 + index;
    Api().ActiveTexture(GL_TEXTURE0 + binding);
    Api().BindTexture(GL_TEXTURE_2D, 0);
    Api().BindTexture(GL_TEXTURE_CUBE_MAP, 0);
    Api().BindTexture(GL_TEXTURE_3D, 0);
    textures_[index] = image;
    UpdateShadowSampler(index);
    const GLuint id = image ? (samplerStates_[index].srgb ? image->SrgbView() : image->id) : 0;
    samplerUnsupported_[index] = image && !id;
    if (image) Api().BindTexture(image->target, id);
    Api().BindSampler(binding, samplers_[index]);
    // Reapply filtering only when crossing between raw colour and shadow depth.
    const bool shadow = index >= 16 && image && Describe(image->desc.format).depth;
    if (shadow != shadowSamplers_[index]) SetSampler(stage, samplerStates_[index]);
    if (!context_->Good("bind texture")) samplerValid_ = false;
}

void OpenGLDevice::SetSampler(unsigned stage, const SamplerDesc& sampler) {
    const unsigned index=SamplerIndex(stage);
    if(!Current() || index>=samplers_.size()){samplerValid_=false;return;}
    samplerStates_[index]=sampler;
    samplerUnsupported_[index]=!ValidSampler(sampler);
    if(samplerUnsupported_[index])return;
    const auto id=samplers_[index];
    Api().SamplerParameteri(id,GL_TEXTURE_WRAP_S,ApiAddress(sampler.addressU));
    Api().SamplerParameteri(id,GL_TEXTURE_WRAP_T,ApiAddress(sampler.addressV));
    Api().SamplerParameteri(id,GL_TEXTURE_WRAP_R,ApiAddress(sampler.addressW));
    const auto c=sampler.borderColour;
    const float colour[]={((c>>16)&255)/255.f,((c>>8)&255)/255.f,(c&255)/255.f,((c>>24)&255)/255.f};
    Api().SamplerParameterfv(id,GL_TEXTURE_BORDER_COLOR,colour);
    const auto* image=ImageOf(textures_[index]);
    const bool shadow=index>=16 && image && Describe(image->desc.format).depth;
    shadowSamplers_[index]=shadow;
    const bool point=shadow || sampler.minFilter==Filter::Nearest;
    GLenum minimum=point?GL_NEAREST:GL_LINEAR;
    if(sampler.mipFilter==MipFilter::Nearest)minimum=point?GL_NEAREST_MIPMAP_NEAREST:GL_LINEAR_MIPMAP_NEAREST;
    if(sampler.mipFilter==MipFilter::Linear)minimum=point?GL_NEAREST_MIPMAP_LINEAR:GL_LINEAR_MIPMAP_LINEAR;
    Api().SamplerParameteri(id,GL_TEXTURE_MAG_FILTER,shadow || sampler.magFilter==Filter::Nearest?GL_NEAREST:GL_LINEAR);
    Api().SamplerParameteri(id,GL_TEXTURE_MIN_FILTER,minimum);
    const bool anisotropic=sampler.magFilter==Filter::Anisotropic || sampler.minFilter==Filter::Anisotropic;
    if(anisotropy_)Api().SamplerParameterf(id,kAnisotropy,!shadow && anisotropic?std::clamp(static_cast<float>(sampler.anisotropy),1.f,maxAnisotropy_):1.f);
    else if(anisotropic || sampler.anisotropy>1)samplerUnsupported_[index]=true;
    Api().SamplerParameterf(id,GL_TEXTURE_LOD_BIAS,sampler.lodBias);
    Api().SamplerParameterf(id,GL_TEXTURE_MIN_LOD,static_cast<float>(sampler.minimumLod));
    UpdateShadowSampler(index);
    const bool unsupported=samplerUnsupported_[index];
    SetTexture(stage,textures_[index]);
    samplerUnsupported_[index]|=unsupported || !context_->Good("sampler descriptor");
}

void OpenGLDevice::SetPipelineState(const PipelineState& state) {
    if(!Current())return;
    const auto previous=pipeline_;pipeline_=state;
    pipelineValid_=ValidPipeline(state) && !state.raster.pointScale && !state.raster.scissor && !state.raster.clipPlanes;
    if(!pipelineValid_)return;
    const bool initial=!pipelineInitialized_;pipelineInitialized_=true;
    const auto& r=state.raster;
    if(initial || previous.raster!=r) {
        Api().PolygonMode(GL_FRONT_AND_BACK,r.fill==FillMode::Points?GL_POINT:r.fill==FillMode::Wireframe?GL_LINE:GL_FILL);
        Toggle(GL_CULL_FACE,r.cull!=CullMode::None);Api().FrontFace(r.cull==CullMode::Clockwise?GL_CCW:GL_CW);Api().CullFace(GL_BACK);
        Toggle(GL_DITHER,r.dither);Toggle(GL_MULTISAMPLE,r.multisample);Toggle(GL_PROGRAM_POINT_SIZE,r.pointSprites);
        Toggle(GL_DEPTH_CLAMP,r.depthClamp);
        Toggle(GL_SAMPLE_MASK,r.sampleMask!=~0u);Api().SampleMaski(0,r.sampleMask);Api().PointSize(r.pointSize);
        Toggle(GL_POLYGON_OFFSET_FILL,r.slopeBias!=0 || r.depthBias!=0);Api().PolygonOffset(r.slopeBias,r.depthBias*16777216.f);
    }
    if(initial || previous.depth!=state.depth) {Toggle(GL_DEPTH_TEST,state.depth.test);Api().DepthMask(state.depth.write);Api().DepthFunc(ApiCompare(state.depth.compare));}
    if(initial || previous.stencil!=state.stencil) {Toggle(GL_STENCIL_TEST,state.stencil.enabled);ApplyStencil();}
    if(initial || previous.blend!=state.blend) {
        const auto& b=state.blend;Toggle(GL_BLEND,b.enabled);ApplyBlend();
        Api().ColorMask(b.colourMask&1u,b.colourMask&2u,b.colourMask&4u,b.colourMask&8u);
        const auto c=b.constantColour;Api().BlendColor(((c>>16)&255)/255.f,((c>>8)&255)/255.f,(c&255)/255.f,((c>>24)&255)/255.f);
        Toggle(GL_FRAMEBUFFER_SRGB,b.srgbWrite);
        if(b.srgbWrite && colour_.image && !ImageOf(colour_.image)->SrgbView())pipelineValid_=false;
        else BindTarget();
    }
    if(initial || previous.fragment!=state.fragment) {
        const auto& p=state.fragment;
        renderParameters_[0]={static_cast<float>(p.alphaTest),static_cast<float>(p.alphaReference&255u),static_cast<float>(p.alphaCompare),static_cast<float>(p.fogEnabled)};
        const auto c=p.fogColour;renderParameters_[1]={((c>>16)&255)/255.f,((c>>8)&255)/255.f,(c&255)/255.f,((c>>24)&255)/255.f};
        renderParameters_[2]={p.fogStart,p.fogEnd,p.fogDensity,static_cast<float>(p.fogMode)};
        Api().BindBuffer(GL_UNIFORM_BUFFER,renderParametersBuffer_);Api().BufferSubData(GL_UNIFORM_BUFFER,0,3*sizeof(renderParameters_[0]),renderParameters_.data());
    }
    pipelineValid_&=context_->Good("pipeline descriptor");
}

void OpenGLDevice::SetVertexLayout(std::span<const VertexAttribute> attributes) {
    if (!Current()) { layoutValid_ = false; return; }
    layoutValid_ = true;
    layout_.assign(attributes.begin(), attributes.end());
    Api().BindVertexArray(vertexArray_);
    for (unsigned location = 0; location < attributes_.size(); ++location) {
        if (attributes_[location]) Api().DisableVertexAttribArray(location);
        attributes_[location] = false;
    }
    for (const auto& attribute : attributes) {
        if (attribute.location >= attributes_.size() || attribute.stream >= streams_.size() ||
            !attribute.components || attribute.components > 4 || attributes_[attribute.location] ||
            (attribute.bgra && (attribute.components != 4 || !attribute.normalized ||
                                attribute.type != VertexAttribute::Type::Byte))) {
            layoutValid_ = false;
            continue;
        }
        attributes_[attribute.location] = true;
        Api().EnableVertexAttribArray(attribute.location);
    }
    layoutValid_ = layoutValid_ && context_->Good("vertex layout");
}

}  // namespace

OpenGLCapabilities QueryOpenGLCapabilities() {
    static const OpenGLCapabilities capabilities = [] {
        detail::ScopedNativeFpEnvironment floatingPoint;
        OpenGLCapabilities result;
        const auto readVendor = [](Context& context) {
            auto get = reinterpret_cast<PFNGLGETSTRINGPROC>(context.Resolve("glGetString"));
            const char* vendor = get ? reinterpret_cast<const char*>(get(GL_VENDOR)) : nullptr;
            if (!vendor) return 0u;
            if (std::strstr(vendor, "NVIDIA")) return 0x10deu;
            if (std::strstr(vendor, "ATI") || std::strstr(vendor, "AMD")) return 0x1002u;
            if (std::strstr(vendor, "Intel")) return 0x8086u;
            return 0u; // Unknown or software renderer; never impersonate a GPU.
        };
#ifdef _WIN32
        // A private DC avoids permanently assigning a pixel format to the game window.
        HWND window = CreateWindowExA(0, "STATIC", "Rockport GL capabilities", WS_POPUP,
                                      0, 0, 1, 1, nullptr, nullptr, GetModuleHandleA(nullptr), nullptr);
        if (!window) return result;
        {
            auto context = std::make_unique<Context>();
            // Resolve current-context functions before CreateContext changes the binding.
            HMODULE library = LoadLibraryA("opengl32.dll");
            auto current = library ? reinterpret_cast<Context::GetCurrentContextFn>(GetProcAddress(library, "wglGetCurrentContext")) : nullptr;
            auto currentDC = library ? reinterpret_cast<Context::GetCurrentDCFn>(GetProcAddress(library, "wglGetCurrentDC")) : nullptr;
            auto make = library ? reinterpret_cast<Context::MakeCurrentFn>(GetProcAddress(library, "wglMakeCurrent")) : nullptr;
            HGLRC previous = current ? current() : nullptr;
            HDC previousDC = currentDC ? currentDC() : nullptr;
            if (CreateContext(*context, window)) {
                result.vendorId = readVendor(*context);
                auto query = reinterpret_cast<PFNGLGETINTERNALFORMATIVPROC>(context->Resolve("glGetInternalformativ"));
                auto error = reinterpret_cast<PFNGLGETERRORPROC>(context->Resolve("glGetError"));
                if (query && error) {
                    result.colorSampleCounts = SampleCounts(query, GL_RGBA8);
                    result.depthSampleCounts = SampleCounts(query, GL_DEPTH24_STENCIL8);
                    if (error() != GL_NO_ERROR) result = {};
                }
            }
            context.reset();
            if (make) make(previousDC, previous);
            if (library) FreeLibrary(library);
        }
        DestroyWindow(window);
#else
        const bool initializeVideo = !(SDL_WasInit(SDL_INIT_VIDEO) & SDL_INIT_VIDEO);
        if (initializeVideo && SDL_InitSubSystem(SDL_INIT_VIDEO) != 0) return result;
        SDL_Window* previousWindow = SDL_GL_GetCurrentWindow();
        SDL_GLContext previous = SDL_GL_GetCurrentContext();
        const SDL_GLattr attributes[] = {SDL_GL_CONTEXT_MAJOR_VERSION, SDL_GL_CONTEXT_MINOR_VERSION,
                                          SDL_GL_CONTEXT_PROFILE_MASK};
        int saved[3]{};
        for (unsigned i = 0; i < 3; ++i) SDL_GL_GetAttribute(attributes[i], &saved[i]);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 4);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 6);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
        SDL_Window* window = SDL_CreateWindow("Rockport GL capabilities", SDL_WINDOWPOS_UNDEFINED,
                                               SDL_WINDOWPOS_UNDEFINED, 1, 1, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
        if (window) {
            {
                Context context;
                if (CreateContext(context, window)) {
                    result.vendorId = readVendor(context);
                    auto query = reinterpret_cast<PFNGLGETINTERNALFORMATIVPROC>(context.Resolve("glGetInternalformativ"));
                    auto error = reinterpret_cast<PFNGLGETERRORPROC>(context.Resolve("glGetError"));
                    if (query && error) {
                        result.colorSampleCounts = SampleCounts(query, GL_RGBA8);
                        result.depthSampleCounts = SampleCounts(query, GL_DEPTH24_STENCIL8);
                        if (error() != GL_NO_ERROR) result = {};
                    }
                }
            }
            SDL_DestroyWindow(window);
        }
        SDL_GL_MakeCurrent(previousWindow, previous);
        for (unsigned i = 0; i < 3; ++i) SDL_GL_SetAttribute(attributes[i], saved[i]);
        if (initializeVideo) SDL_QuitSubSystem(SDL_INIT_VIDEO);
#endif
        LogInfo("OpenGL capabilities: color samples=0x%x, depth samples=0x%x",
                result.colorSampleCounts, result.depthSampleCounts);
        return result;
    }();
    return capabilities;
}

std::unique_ptr<Device> CreateOpenGLDevice() {
    return std::make_unique<OpenGLDevice>();
}

}  // namespace nfs::platform::render::gpu
