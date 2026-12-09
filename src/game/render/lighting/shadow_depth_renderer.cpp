#include "game/render/lighting/xbox360_shadow.h"
#include "platform/render/materials.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/memory/pools/fast_memory.h"
#include "game/stl/original_data/low_rdata.h"
#include "game/math/geometry/bounds3.h"
#include "game/render/device/render_pass_publication.h"
#include "game/math/transforms/transform.h"
#include "game/render/lighting/sky_lighting_state.h"
#include "game/render/lighting/xbox360_environment.h"
#include "game/world/render/view_listener_registry.h"
#include "game/render/shaders/shader_registry.h"
#include "game/memory/legacy/memory.h"
#include "game/render/scene/frustum.h"
#include "game/render/geometry/mesh_buffers.h"
#include "game/render/shaders/alpha_state.h"
#include "game/world/scenery/scenery_renderer.h"
#include "game/render/lighting/shadow_depth_records.h"
#include "game/render/lighting/shadow_depth_renderer.h"
#include "game/render/lighting/shadow_render_tuning.h"
#include "game/render/lighting/shadow_view_setup.h"
#include "game/render/scene/render_target_selector.h"
#include "game/render/passes/effect_draw_queue.h"
#include "game/render/scene/world_scene_renderer.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/frontend/widescreen.h"
#include "platform/render.h"
#include "platform/fixed_task_pool.h"
#include "platform/runtime_cleanup.h"
#include "platform/win32/render_fp_environment.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/opaque.h"
#include "game/runtime/original_data/objects.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include "game/render/scene/scene_view.h"
#include "game/render/shaders/shader_types.h"
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <limits>
#include <optional>
#include <xmmintrin.h>

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
void CopyMatrix4x4_444fe0(void* destination, const void* source);
void NormaliseThree(float* result, const float* source);
}  // namespace nfs::math
namespace nfs::straight { void* NFS_THISCALL ClearSixVectors_6c8b60(void* self); }

namespace nfs::render {
void* NFS_STDCALL MatrixMultiply_7e7d5e(void* out, const void* first, const void* second);
void* NFS_STDCALL MatrixOrthoLH_7e7d82(void* out, unsigned width, unsigned height, unsigned near_z, unsigned far_z);
void* NFS_STDCALL Vec3Normalize_7e7d9a(void* out, const void* vector);
void* NFS_STDCALL Vec3TransformCoordArray_7e7d94(void* out, unsigned out_stride, const void* vectors, unsigned stride, const void* matrix, unsigned count);
void* NFS_STDCALL Vec3TransformNormal_7e7da0(void* out, const void* vector, const void* matrix);
}  // namespace nfs::render
namespace nfs::stl {
void NFS_THISCALL Reserve12_6e3bc0(void* vector, unsigned count);
}  // namespace nfs::stl

namespace nfs::render {
namespace {

constexpr unsigned kParallelShadowPointMinimum = 1024;
constexpr unsigned kShadowPointBytes = 12;
struct alignas(4) ShadowPointEnvironment {
    std::array<unsigned char,28> bytes;
};
static_assert(sizeof(ShadowPointEnvironment) == 28);

struct ShadowPointTransform {
    unsigned char* points;
    const void* basis;
    unsigned count;
    unsigned jobs = 0;
    struct Flags {
        unsigned short x87 = 0;
        unsigned mxcsr = 0;
    };
    std::array<Flags,platform::kMaxComputeParticipants> flags{};
    std::optional<platform::render::detail::ScopedNativeFpEnvironment> environment{};
    bool completed = false;
};

void TransformShadowPointJob(void* payload, unsigned job) {
    auto& transform = *static_cast<ShadowPointTransform*>(payload);
    // The final logical point stays on the owner so its actual last FSTP,
    // rather than a synthesized status word, determines arithmetic C1.
    const unsigned work = transform.count-1;
    const unsigned width = work/transform.jobs;
    const unsigned remainder = work%transform.jobs;
    const unsigned first = width*job+(job < remainder ? job : remainder);
    const unsigned last = first+width+(job < remainder ? 1u : 0u);
    auto* const points = transform.points+first*kShadowPointBytes;
    unsigned mxcsr;
    asm volatile("stmxcsr %0" : "=m"(mxcsr));
    mxcsr &= ~0x3fu;
    asm volatile("fnclex; ldmxcsr %0" : : "m"(mxcsr) : "memory");
    ::nfs::render::Vec3TransformCoordArray_7e7d94(
        points,kShadowPointBytes,points,kShadowPointBytes,transform.basis,last-first);
    auto& flags = transform.flags[job];
    asm volatile("fnstsw %0; stmxcsr %1"
        : "=m"(flags.x87), "=m"(flags.mxcsr) : : "memory");
}

void RunShadowPointTransform(void* payload) {
    auto& transform = *static_cast<ShadowPointTransform*>(payload);
    // Cover first-use pool construction and group release too. Neither failed
    // admission nor native unwind may expose host FP side effects to math.
    transform.environment.emplace();
    platform::ComputeTaskGroup group;
    transform.completed = group.WithGroup([&] {
        if (!group) return false;
        transform.jobs = group.ParticipantCount();
        return group.Submit(transform.jobs,TransformShadowPointJob,&transform) && group.Wait();
    });
    transform.environment.reset();
}

void CleanupShadowPointTransform(void* payload) {
    static_cast<ShadowPointTransform*>(payload)->environment.reset();
}

bool TryParallelShadowPoints(unsigned char* points, const void* basis, unsigned count) {
    if (count < kParallelShadowPointMinimum || points == nullptr || basis == nullptr ||
        count > std::numeric_limits<std::uintptr_t>::max()/kShadowPointBytes) return false;
    const auto first = reinterpret_cast<std::uintptr_t>(points);
    const auto matrix = reinterpret_cast<std::uintptr_t>(basis);
    const auto bytes = static_cast<std::uintptr_t>(count)*kShadowPointBytes;
    if (first > std::numeric_limits<std::uintptr_t>::max()-bytes ||
        matrix > std::numeric_limits<std::uintptr_t>::max()-64 ||
        (first < matrix+64 && matrix < first+bytes)) return false;

    // FNSTENV also masks CW; restore it immediately. Clobbers spill any live
    // x87 values before the snapshot, just as at the existing native boundary.
    ShadowPointEnvironment environment;
    unsigned mxcsr;
    asm volatile("fnstenv %0; fldenv %0; stmxcsr %1"
        : "=m"(environment), "=m"(mxcsr) : : "memory",
          "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    unsigned short control, tags;
    std::memcpy(&control,environment.bytes.data(),sizeof(control));
    std::memcpy(&tags,environment.bytes.data()+8,sizeof(tags));
    if ((control & 0x3fu) != 0x3fu || (mxcsr & 0x1f80u) != 0x1f80u || tags != 0xffffu)
        return false;

    ShadowPointTransform transform{points,basis,count};
    platform::RunWithRuntimeCleanup(
        RunShadowPointTransform,CleanupShadowPointTransform,&transform);
    if (!transform.completed) return false;

    unsigned short raised = 0;
    unsigned raisedMxcsr = 0;
    for (const auto& flags : transform.flags) {
        raised |= flags.x87 & 0x3fu;
        raisedMxcsr |= flags.mxcsr & 0x3fu;
    }
    // Run and the outer guard have restored the owner. Reapply only sticky
    // arithmetic exceptions; no FP comparisons occur in the array provider.
    asm volatile("fnstenv %0; fldenv %0; stmxcsr %1"
        : "=m"(environment), "=m"(mxcsr) : : "memory",
          "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    unsigned short status;
    std::memcpy(&status,environment.bytes.data()+4,sizeof(status));
    status |= raised;
    std::memcpy(environment.bytes.data()+4,&status,sizeof(status));
    mxcsr |= raisedMxcsr;
    asm volatile("fldenv %0; ldmxcsr %1"
        : : "m"(environment), "m"(mxcsr) : "memory",
          "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    auto* const tail = points+(count-1)*kShadowPointBytes;
    ::nfs::render::Vec3TransformCoordArray_7e7d94(
        tail,kShadowPointBytes,tail,kShadowPointBytes,basis,1);
    return true;
}

alignas(16) constinit Frustum lightFrustum{};

Frustum& LightFrustum() {
    return lightFrustum;
}

using ShadowCameraPoint = float[3];
static_assert(sizeof(ShadowCameraPoint) == 0x0c);
static_assert(sizeof(math::Matrix4) == 0x40);

struct ShadowCameraStorage {
    alignas(16) ShadowCameraPoint eye;
    alignas(16) ShadowCameraPoint target;
    alignas(16) math::Matrix4 projection;
};
constinit ShadowCameraStorage shadowCamera{};

__attribute__((target("sse"))) void NormalizeXboxShadowDirection(
        float* direction, const float* source) {
    // Xbox360ShadowAngle=1, MinimumShadowAngleHeight=0.7 in the supplied
    // 4.2 INI. ASI100399cf..100399f1 hooks only 006e455a to 1002e8c0.
    // Scalar SSE normalization, fmaxf on Z, then the original normalization.
    const __m128 x = _mm_set_ss(source[0]);
    const __m128 y = _mm_set_ss(source[1]);
    const __m128 z = _mm_set_ss(source[2]);
    const __m128 length = _mm_sqrt_ss(_mm_add_ss(
        _mm_add_ss(_mm_mul_ss(y, y), _mm_mul_ss(x, x)), _mm_mul_ss(z, z)));
    float adjusted[3];
    if (_mm_cvtss_f32(length) != 0.0f) {
        const __m128 reciprocal = _mm_div_ss(_mm_set_ss(1.0f), length);
        adjusted[0] = _mm_cvtss_f32(_mm_mul_ss(reciprocal, x));
        adjusted[1] = _mm_cvtss_f32(_mm_mul_ss(reciprocal, y));
        adjusted[2] = std::fmax(0.7f, _mm_cvtss_f32(_mm_mul_ss(reciprocal, z)));
    } else {
        adjusted[0] = 1.0f;
        adjusted[1] = 0.0f;
        adjusted[2] = 0.7f;
    }
    ::nfs::math::NormaliseThree(direction, adjusted);
}

ShadowCameraPoint& ShadowCameraEye() {
    return shadowCamera.eye;
}

ShadowCameraPoint& ShadowCameraTarget() {
    return shadowCamera.target;
}

math::Matrix4& ShadowCameraProjection() {
    return shadowCamera.projection;
}

// 006C8720: capture all three x87 inputs before an overlapping output.
float* ReadShadowCameraEye(float* result) {
    const auto& eye = ShadowCameraEye();
    asm volatile("flds %[y]\n\t"
                 "flds %[z]\n\t"
                 "flds %[x]\n\t"
                 "fstps %[outX]\n\t"
                 "fxch %%st(1)\n\t"
                 "fstps %[outY]\n\t"
                 "fstps %[outZ]"
                 : [outX] "=m"(result[0]), [outY] "=m"(result[1]), [outZ] "=m"(result[2])
                 : [x] "m"(eye[0]), [y] "m"(eye[1]), [z] "m"(eye[2])
                 : "st", "st(1)", "st(2)");
    return result;
}

template<class T> volatile T& Cell(T& value) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(&value);
}

template <class T>
volatile T& At(void* base, unsigned offset) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
volatile T& Global(unsigned address) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(address);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(At<void*>(object, 0), offset);
}

inline long double Wide(float value) { return value; }

// Every `fstp DWORD PTR` of the original is a rounding; a named float is not
// one at -O3.
inline float Narrow(long double value) {
    float result;
    asm volatile("fstps %0" : "=m"(result) : "t"(value) : "st", "memory");
    return result;
}

// The three pointers of an MSVC vector; the allocator word is never read.
struct __attribute__((may_alias)) PointVector {
    void* allocator;
    unsigned char* volatile first;
    unsigned char* volatile last;
    unsigned char* volatile end;
};
static_assert(sizeof(PointVector) == 0x10);

struct __attribute__((may_alias)) Point3 {
    float volatile x, y, z;
};
struct __attribute__((may_alias)) LightBounds {
    Point3 minimum, maximum;
};
static_assert(sizeof(Point3) == 12);
static_assert(sizeof(LightBounds) == 24);

// ID3DXEffect::SetInt (+0x68) on the effect at +0x48 of the renderer held at
// 0x0093DE78, with the handle at +0x18C of its +0x44.

inline void SetShadowInt(int value) {
    void* const holder = ShaderRegistry::ReadVolatile(0);
    void* const handle = At<void*>(At<void*>(holder, 0x44u), 0x18cu);
    void* const effect = At<void*>(holder, __builtin_offsetof(ShaderBase, material));
    ::nfs::platform::render::MaterialSetInt(static_cast<::nfs::platform::render::Material*>(effect),static_cast<::nfs::platform::render::MaterialParameter*>(handle), value);
}

// The light projection, built twice into the shared shadow camera matrix: a
// perspective from the field of view at +0xC4 of the camera, the aspect of
// the viewport record and the two scale words given, then turned into a
// frustum by 0x006C8CD0 over the local buffer. Returns the frustum.
using SineFn = long double(int angle);
using CosineFn = long double(int angle);

inline void* BuildProjection(void* camera, void* frustum,
                                   unsigned aspectScale,
                                   unsigned angleScale) {
    // WidescreenFix 0x006E4652/0x006E47E4 replaces H/W with 1,
    // retaining each shadow camera's own aspect and angle multipliers.
    const float aspect = Global<float>(aspectScale);
    const int fov = At<unsigned short>(camera, 0xc4u);
    const int across = ::nfs::math::IntegerConversion::ToInt32(
        static_cast<long double>(fov) * Global<float>(angleScale) *
        Cell(NFS_OBJ(sharedGeneralHalf)));
    const float sineAcross =
        Narrow(::nfs::CodeAt<SineFn>(0x0045db30u)(across));
    const long double tangentAcross =
        Wide(sineAcross) / ::nfs::CodeAt<CosineFn>(0x0045dbf0u)(across);
    const float scaleX = Narrow(
        Wide(::nfs::frontend::widescreen::HorizontalProjectionScale()) /
        tangentAcross);
    const int fovAgain = At<unsigned short>(camera, 0xc4u);
    const int down = ::nfs::math::IntegerConversion::ToInt32(
        static_cast<long double>(fovAgain) * aspect *
        Cell(NFS_OBJ(sharedGeneralHalf)));
    const float sineDown =
        Narrow(::nfs::CodeAt<SineFn>(0x0045db30u)(down));
    const long double tangentDown =
        Wide(sineDown) / ::nfs::CodeAt<CosineFn>(0x0045dbf0u)(down);

    auto& projection = ShadowCameraProjection();
    auto& rows = projection.rows;
    Cell(rows[0][1]) = 0.0f;
    Cell(rows[0][2]) = 0.0f;
    Cell(rows[0][3]) = 0.0f;
    Cell(rows[1][0]) = 0.0f;
    Cell(rows[1][2]) = 0.0f;
    Cell(rows[1][3]) = 0.0f;
    Cell(rows[2][0]) = 0.0f;
    Cell(rows[2][1]) = 0.0f;
    Cell(rows[3][0]) = 0.0f;
    Cell(rows[3][1]) = 0.0f;
    Cell(rows[0][0]) = scaleX;
    Cell(rows[2][3]) = 1.0f;
    Cell(rows[3][3]) = 0.0f;
    // 1 / tangent stays wide into the negation; far / (far - near) is kept
    // on the register stack for the second product.
    const long double scaleY =
        Wide(Cell(NFS_OBJ(sharedUnitAndBaseInterface, .unity))) / tangentDown;
    const long double depth =
        Wide(Cell(NFS_OBJ(data_00901AB0))) /
        (Wide(Cell(NFS_OBJ(data_00901AB0))) - Cell(NFS_OBJ(data_00901AAC)));
    Cell(rows[1][1]) = Narrow(-scaleY);
    Cell(rows[2][2]) = Narrow(depth);
    Cell(rows[3][2]) =
        Narrow(-(Wide(Cell(NFS_OBJ(data_00901AAC))) * depth));
    return static_cast<Frustum*>(frustum)->Build(::nfs::Opaque(&projection));
}

using LookAtFn = void(void* result, const void* eye, const void* target, const void* up);
using PublishFn = void NFS_THISCALL(void* self, const void* frame, unsigned step);
using TidyFn = void NFS_THISCALL(void* self);
using PushFn = void NFS_THISCALL(void* vector, const void* value);
using TranslationFn = void* NFS_STDCALL(void* out, float x, float y, float z);
// Four IEEE-754 argument words; nearZ is pushed raw after Translation.
using PerspectiveFn = void* NFS_STDCALL(void* out, unsigned width, unsigned height,
                                      unsigned nearZ, unsigned farZ);
using OwnerFn = void* NFS_THISCALL(void* self);
using FindFn = void*(unsigned key);
using RenderFn = void NFS_THISCALL(void* self, void* view, unsigned zero);

void ReleasePoints(PointVector& points) {
    unsigned char* const first = points.first;
    if (first != nullptr) {
        const int capacity = static_cast<int>(points.end - first) / 12;
        ::nfs::memory::FastMemFree(
            ::nfs::OpaqueAt<::nfs::memory::FastMem>(NFS_AT(fastMemoryPool)), first,
            static_cast<unsigned>(capacity) * 12u,
            reinterpret_cast<const char*>(NFS_AT(stlPoolTag)));
    }
}

}  // namespace

struct __attribute__((may_alias)) ShadowDepthRenderer::RenderArguments {
    SceneView* volatile view;
    void* volatile culling;
    int volatile index;
    int volatile unused;
};

struct ShadowDepthRenderer::PointSpan {
    unsigned char* first;
    unsigned char* last;
};

// Only the callback-visible native working frame is modelled. The names
// describe successive uses of the same bytes: Direction/Points,
// Up/Origin, Corner/Centre, and ViewCopy/Identity deliberately overlap.
// The allocator word at Points+0 is never initialised by the native body.
struct ShadowDepthRenderer::Workspace {
    enum Slot : unsigned {
        Widest = 0x14, Tallest = 0x18, Deepest = 0x1c,
        Up = 0x20, Origin = Up,
        Forward = 0x34,
        Direction = 0x40, Points = Direction,
        NearPlane = 0x50,
        Right = 0x54,
        Corner = 0x60, Centre = Corner,
        Upward = 0x7c,
        Basis = 0x88,
        Bounds = 0xc8,
        AxisSwap = 0xe0,
        ViewCopy = 0x120, Identity = ViewCopy,
        TextureAdjustment = 0x160,
        LightDirection = 0x1a0,
        LightViewProjection = 0x1b0,
        Perspective = 0x1f0,
        Orthographic = 0x230,
        Translation = 0x270,
        Textured = 0x2b0,
        LookAt = 0x2f0,
        Frustum = 0x338
    };
    alignas(16) unsigned char bytes[0x410];
    SceneView* initialView;

    template<class T> T& At(Slot slot) {
        typedef T Aliased __attribute__((may_alias));
        return *reinterpret_cast<Aliased*>(bytes + slot);
    }
    auto& Vector(Slot slot) { return At<float[3]>(slot); }
    auto& Matrix(Slot slot) { return At<float[16]>(slot); }
    auto& Words(Slot slot) { return At<unsigned[16]>(slot); }
    volatile float& Float(Slot slot) { return Cell(At<float>(slot)); }
    PointVector& PointStorage() { return At<PointVector>(Points); }
};

struct ShadowDepthRenderer::DepthPass {
    RenderArguments& arguments;
    SceneView& record;
    Workspace& work;
};

void ShadowDepthRenderer::PrepareLightCamera(RenderArguments& arguments, SceneView& record, int index, Workspace& work) {
    // 0x006E451A..0x006E4632: eye, target and the look-at frame.
    SceneView* const view = arguments.view;
    work.initialView = view;
    void* const camera = view->camera;
    const long double eyeX = At<float>(camera, 0x40u);
    const long double eyeY = At<float>(camera, 0x44u);
    const unsigned eyeZ = At<unsigned>(camera, 0x48u);
    void* const recordView = record.camera;
    auto& eye = ShadowCameraEye();
    Cell(eye[0]) = Narrow(eyeX);
    Cell(eye[1]) = Narrow(eyeY);
    At<unsigned>(eye, 8) = eyeZ;
    auto& direction = work.Vector(Workspace::Direction);
    const auto* const sky = reinterpret_cast<const unsigned char*>(ReadVolatileSkyLightingState());
    const auto* const sourceDirection = reinterpret_cast<const float*>(sky + 0x180u);
    if (xbox360_environment::ActiveGraphicsProfile() == GraphicsProfile::Xbox360) {
        NormalizeXboxShadowDirection(direction, sourceDirection);
    } else {
        ::nfs::math::NormaliseThree(direction, sourceDirection);
    }
    const long double reachX = Wide(direction[0]) * Cell(NFS_OBJ(data_008FAEB8));
    const float reachY = Narrow(Wide(direction[1]) * Cell(NFS_OBJ(data_008FAEB8)));
    const float reachZ = Narrow(Wide(direction[2]) * Cell(NFS_OBJ(data_008FAEB8)));
    auto& lightDirection = work.Vector(Workspace::LightDirection);
    ::nfs::CopyWords(lightDirection, direction, 3);
    auto& up = work.Vector(Workspace::Up);
    up[0] = 0.0f; up[1] = 0.0f; up[2] = 1.0f;
    auto& target = ShadowCameraTarget();
    Cell(target[2]) = Narrow(Wide(reachZ) + Cell(eye[2]));
    Cell(target[0]) = Narrow(reachX + Cell(eye[0]));
    Cell(target[1]) = Narrow(Wide(reachY) + Cell(eye[1]));
    auto& frame = work.Matrix(Workspace::LookAt);
    ::nfs::CodeAt<LookAtFn>(0x006cf0a0u)(
        frame, ::nfs::Opaque(&target[0]), ::nfs::Opaque(&eye[0]), up);
    ::nfs::CodeAt<PublishFn>(0x004700d0u)(recordView, frame,
                                                Global<unsigned>(NFS_AT(bss_00925970)));
    ShadowViewSetup::Prepare(index);
    ::nfs::CodeAt<TidyFn>(0x006e2a40u)(::nfs::OpaqueAt(NFS_AT(bss_00988050)));
    ::nfs::CodeAt<TidyFn>(0x006e2a40u)(::nfs::Opaque(&SecondaryShadowRecords()));

}

void ShadowDepthRenderer::PrepareFrusta(RenderArguments& arguments, Workspace& work) {
    // 0x006E4649..0x006E4932: the two frustums (scales 0x00901AB8/0x00901AB4
    // and 0x00901AA8/0x00901AA4), 0x36 words each.
    SceneView* const heldView = work.initialView;
    void* const camera = heldView->camera;
    auto& frustum = work.At<unsigned[0x36]>(Workspace::Frustum);
    void* const firstFrustum = BuildProjection(camera, frustum,
        NFS_AT(data_00901AB8), NFS_AT(data_00901AB4));
    SceneView* const nextView = arguments.view;
    ::nfs::CopyWords(&LightFrustum(), firstFrustum, sizeof(Frustum) / sizeof(unsigned));
    Cell(NFS_OBJ(bss_00982D04)) = reinterpret_cast<unsigned>(nextView->platform);
    ::nfs::CopyWords(&Frustum::SharedWorld(),
                     BuildProjection(camera, frustum,
                                     NFS_AT(data_00901AA8), NFS_AT(data_00901AA4)),
                     sizeof(Frustum) / sizeof(unsigned));
    ::nfs::render::AlphaState::SetBlend(0u, 5u, 2u);
    auto& viewCopy = work.Matrix(Workspace::ViewCopy);
    ::nfs::math::CopyMatrix4x4_444fe0(viewCopy,
                                                   arguments.view->platform);
    Global<int>(NFS_AT(bss_00982D08)) = 0;

}

void ShadowDepthRenderer::CollectPoints(Workspace& work) {
    // 0x006E49C9..0x006E4A9C: the points. Room for eight per box and eight
    // more, then the first frustum's corners (+0x78 of its copy), then the
    // corners of every box: bit 0 picks x from +0x00 or +0x0C, bit 1 y from
    // +0x04 or +0x10, bit 2 z from +0x08 or +0x14.
    auto& points = work.PointStorage();
    unsigned char* const boxesFirst = Global<unsigned char*>(NFS_AT(bss_00988050, __builtin_offsetof(::nfs::copy::Bss_00988050, field_04)));
    const int boxes =
        boxesFirst == nullptr
            ? 0
            : static_cast<int>(Global<unsigned char*>(NFS_AT(bss_00988050, 0x8)) -
                               boxesFirst) / 24;
    ::nfs::stl::Reserve12_6e3bc0(
        &points, static_cast<unsigned>(boxes * 8 + 8));
    for (const auto& corner : LightFrustum().corners) {
        ::nfs::CodeAt<PushFn>(0x006e4370u)(&points, corner);
    }
    unsigned char* box = Global<unsigned char*>(NFS_AT(bss_00988050, __builtin_offsetof(::nfs::copy::Bss_00988050, field_04)));
    if (box != Global<unsigned char*>(NFS_AT(bss_00988050, 0x8))) {
        do {
            unsigned char* const current = box;
            box += 0x18;
            for (unsigned bits = 0; bits < 8; ++bits) {
                const float z = (bits & 4u) != 0 ? At<float>(current, 0x8u)
                                                 : At<float>(current, 0x14u);
                const float y = (bits & 2u) != 0 ? At<float>(current, 0x4u)
                                                 : At<float>(current, 0x10u);
                const float x = (bits & 1u) != 0 ? At<float>(current, 0x0u)
                                                 : At<float>(current, 0xcu);
                auto& point = work.Vector(Workspace::Corner);
                point[0] = x;
                point[1] = y;
                point[2] = z;
                ::nfs::CodeAt<PushFn>(0x006e4370u)(&points, point);
            }
        } while (box != Global<unsigned char*>(NFS_AT(bss_00988050, 0x8)));
    }

}

ShadowDepthRenderer::PointSpan ShadowDepthRenderer::BuildLightBasis(RenderArguments& arguments, Workspace& work) {
    // 0x006E4A9E..0x006E4B39: the near plane, the light direction in view
    // space, and the right vector: direction x (0x00890968, 0x00890968,
    // 0x00890DA8), each difference rounded once.
    void* const viewMatrix = arguments.view->platform;
    const float nearZ =
        Narrow(Wide(Cell(NFS_OBJ(data_00901AA0))) + Cell(NFS_OBJ(earlySharedFloat0p1)));
    work.At<float>(Workspace::NearPlane) = nearZ;
    auto& forward = work.Vector(Workspace::Forward);
    auto& lightDirection = work.Vector(Workspace::LightDirection);
    ::nfs::render::Vec3TransformNormal_7e7da0(forward, lightDirection,
                                               viewMatrix);
    ::nfs::render::Vec3Normalize_7e7d9a(forward, forward);
    const float zero = Cell(NFS_OBJ(sharedFloatZero));
    const float one = Cell(NFS_OBJ(earlySharedFloatNegativeOne));
    auto& right = work.Vector(Workspace::Right);
    right[0] = Narrow(Wide(forward[1]) * one - Wide(forward[2]) * zero);
    right[1] = Narrow(Wide(forward[2]) * zero - Wide(forward[0]) * one);
    right[2] = Narrow(Wide(forward[0]) * zero - Wide(forward[1]) * zero);
    ::nfs::render::Vec3Normalize_7e7d9a(right, right);

    // 0x006E4B3E..0x006E4BA6: up = forward x right.
    auto& upward = work.Vector(Workspace::Upward);
    upward[0] = Narrow(Wide(right[2]) * forward[1] -
                       Wide(forward[2]) * right[1]);
    upward[1] = Narrow(Wide(forward[2]) * right[0] -
                       Wide(right[2]) * forward[0]);
    upward[2] = Narrow(Wide(right[1]) * forward[0] -
                       Wide(forward[1]) * right[0]);
    ::nfs::render::Vec3Normalize_7e7d9a(upward, upward);

    // 0x006E4BAB..0x006E4CB1: the basis as columns, the points moved.
    const unsigned forwardX = At<unsigned>(forward, 0);
    const unsigned forwardY = At<unsigned>(forward, sizeof(float));
    const unsigned forwardZ = At<unsigned>(forward, 2 * sizeof(float));
    Global<unsigned>(NFS_AT(bss_00988000)) = forwardX;
    Global<unsigned>(NFS_AT(bss_00988004)) = forwardY;
    Global<unsigned>(NFS_AT(bss_00988008)) = forwardZ;
    auto& points = work.PointStorage();
    unsigned char* const first = points.first;
    unsigned char* const last = points.last;
    auto& basis = work.Matrix(Workspace::Basis);
    ::nfs::CopyWords(basis, right, 1);
    ::nfs::CopyWords(basis + 1, forward, 1);
    ::nfs::CopyWords(basis + 2, upward, 1);
    basis[3] = 0.0f;
    ::nfs::CopyWords(basis + 4, right + 1, 1);
    ::nfs::CopyWords(basis + 5, forward + 1, 1);
    ::nfs::CopyWords(basis + 6, upward + 1, 1);
    basis[7] = 0.0f;
    ::nfs::CopyWords(basis + 8, right + 2, 1);
    ::nfs::CopyWords(basis + 9, forward + 2, 1);
    ::nfs::CopyWords(basis + 10, upward + 2, 1);
    basis[11] = 0.0f;
    basis[12] = 0.0f;
    basis[13] = 0.0f;
    basis[14] = 0.0f;
    basis[15] = 1.0f;
    const int count =
        first == nullptr ? 0 : static_cast<int>(last - first) / 12;
    if (!TryParallelShadowPoints(first,basis,static_cast<unsigned>(count)))
        ::nfs::render::Vec3TransformCoordArray_7e7d94(
            first, 0xcu, first, 0xcu, basis, static_cast<unsigned>(count));

    return {first, last};
}

void ShadowDepthRenderer::FitLightProjection(PointSpan span, Workspace& work) {
    auto& points = work.PointStorage();
    auto& basis = work.Matrix(Workspace::Basis);
    unsigned char* const first = span.first;
    unsigned char* const last = span.last;
    // 0x006E4CB6..0x006E4D76: the box and the origin. x and y are summed
    // and rounded before the halving, z is not; x keeps its offset
    // (0x009885C0) wide, y (0x009885BC) is rounded, and the depth origin is
    // the low z less the near plane.
    auto& bounds = work.At<LightBounds>(Workspace::Bounds);
    reinterpret_cast<::nfs::math::Bounds3*>(&bounds)->FitPointRange(&points);
    volatile float& widest = work.Float(Workspace::Widest);
    volatile float& tallest = work.Float(Workspace::Tallest);
    volatile float& deepest = work.Float(Workspace::Deepest);
    tallest = 0.0f;
    deepest = 0.0f;
    const float half = Cell(NFS_OBJ(sharedGeneralHalf));
    const float sumY = Narrow(Wide(bounds.maximum.y) + bounds.minimum.y);
    const float sumX = Narrow(Wide(bounds.maximum.x) + bounds.minimum.x);
    const float centreX = Narrow(Wide(sumX) * half);
    const float centreY = Narrow(Wide(sumY) * half);
    auto& centre = work.Vector(Workspace::Centre);
    centre[0] = centreX;
    centre[1] = centreY;
    centre[2] = Narrow((Wide(bounds.maximum.z) + bounds.minimum.z) * half);
    widest = 0.0f;
    auto& origin = work.Vector(Workspace::Origin);
    origin[0] = centreX;
    origin[1] = centreY;
    const long double originX = Wide(centreX) + Cell(NFS_OBJ(bss_009885C0));
    const float originY =
        Narrow(Wide(centreY) + Cell(NFS_OBJ(bss_009885BC)));
    const float originZ = Narrow(Wide(bounds.minimum.z) - work.Float(Workspace::NearPlane));
    origin[1] = originY;
    origin[2] = originZ;

    // 0x006E4D80..0x006E4E05: for every point ahead of the origin the
    // widest |x/z| and |y/z| and the farthest z. `test ah,0x41; jne` leaves
    // on "not above"; `test ah,5; jnp` keeps the old word only on "below";
    // `fld deepest; fcomp z; test ah,0x41; je` keeps it only on "above".
    for (unsigned char* point = first; point != last; point += 0xc) {
        const auto& position = *reinterpret_cast<Point3*>(point);
        const long double z = Wide(position.z) - originZ;
        const long double y = Wide(position.y) - originY;
        const float x = Narrow(Wide(position.x) - originX);
        work.Float(Workspace::Corner) = x;
        if (!(z > Cell(NFS_OBJ(sharedFloatZero)))) {
            continue;
        }
        const long double inverse = Wide(Cell(NFS_OBJ(sharedUnitAndBaseInterface, .unity))) / z;
        const long double slopeX = Wide(x) * inverse;
        if (!(__builtin_fabsl(slopeX) < widest)) {
            widest = Narrow(__builtin_fabsl(slopeX));
        }
        const long double slopeY = y * inverse;
        if (!(__builtin_fabsl(slopeY) < tallest)) {
            tallest = Narrow(__builtin_fabsl(slopeY));
        }
        if (!(deepest > z)) {
            deepest = Narrow(z);
        }
    }

    // 0x006E4E0B..0x006E4E79: back to the origin, then a perspective as wide
    // as the widest slope at the near plane.
    auto& toOrigin = work.Matrix(Workspace::Translation);
    ::nfs::CodeAt<TranslationFn>(0x007e7d8eu)(
        toOrigin, Narrow(-originX), Narrow(-Wide(originY)),
        Narrow(-Wide(originZ)));
    const float farZ = Narrow(Wide(deepest) * Cell(NFS_OBJ(data_00901A9C)));
    const unsigned nearWord = At<unsigned>(work.bytes, Workspace::NearPlane);
    const long double height =
        Wide(tallest) * work.Float(Workspace::NearPlane) * Cell(NFS_OBJ(data_00901A98));
    const float heightWord = Narrow(height + height);
    const long double width =
        Wide(widest) * work.Float(Workspace::NearPlane) * Cell(NFS_OBJ(data_00901A94));
    const float widthWord = Narrow(width + width);
    auto& projection = work.Matrix(Workspace::Perspective);
    ::nfs::CodeAt<PerspectiveFn>(0x007e7d88u)(
        projection, __builtin_bit_cast(unsigned, widthWord),
        __builtin_bit_cast(unsigned, heightWord), nearWord,
        __builtin_bit_cast(unsigned, farZ));
    ::nfs::render::MatrixMultiply_7e7d5e(basis, basis, toOrigin);
    ::nfs::render::MatrixMultiply_7e7d5e(basis, basis, projection);

}

void ShadowDepthRenderer::ComposeProjection(RenderArguments& arguments, Workspace& work) {
    auto& basis = work.Matrix(Workspace::Basis);
    // 0x006E4EAE..0x006E4FCB: the orthographic term (0x00901A84..0x00901A90)
    // under a fixed swap of y and z, then the view in front of it all.
    const unsigned farZ = Cell(NFS_OBJ(data_00901A90));
    const unsigned nearZ = Cell(NFS_OBJ(data_00901A8C));
    const unsigned height = Cell(NFS_OBJ(data_00901A88));
    const unsigned width = Cell(NFS_OBJ(data_00901A84));
    auto& swap = work.Words(Workspace::AxisSwap);
    const unsigned swapWords[16] = {
        0x3f800000u, 0u, 0u,          0u, 0u, 0u,          0xbf800000u,
        0u,          0u, 0x3f800000u, 0u, 0u, 0u,          0xbf000000u,
        0x3fc00000u, 0x3f800000u};
    ::nfs::CopyWords(swap, swapWords, 16);
    auto& ortho = work.Matrix(Workspace::Orthographic);
    ::nfs::render::MatrixOrthoLH_7e7d82(ortho, width, height, nearZ, farZ);
    ::nfs::render::MatrixMultiply_7e7d5e(swap, swap, ortho);
    ::nfs::render::MatrixMultiply_7e7d5e(basis, basis, swap);
    auto& lightViewProjection = work.Matrix(Workspace::LightViewProjection);
    ::nfs::render::MatrixMultiply_7e7d5e(
        lightViewProjection, arguments.view->platform, basis);

}

void ShadowDepthRenderer::PublishMatrices(SceneView& record, Workspace& work) {
    auto& lightViewProjection = work.Matrix(Workspace::LightViewProjection);
    // 0x006E4FD0..0x006E50C3: the record's matrices -- +0x40 takes the
    // product, +0x80 = +0x00 x +0x40, then +0x00 is reset to identity and
    // the product taken again.
    unsigned char* matrices = static_cast<unsigned char*>(record.platform);
    ::nfs::CopyWords(matrices + 0x40, lightViewProjection, 0x10u);
    ::nfs::render::MatrixMultiply_7e7d5e(matrices + 0x80, matrices,
                                                 matrices + 0x40);
    matrices = static_cast<unsigned char*>(record.platform);
    auto& identity = work.Words(Workspace::Identity);
    const unsigned identityWords[16] = {0x3f800000u, 0u, 0u, 0u, 0u, 0x3f800000u,
                             0u,          0u, 0u, 0u, 0x3f800000u, 0u,
                             0u,          0u, 0u, 0x3f800000u};
    ::nfs::CopyWords(identity, identityWords, 16);
    ::nfs::CopyWords(matrices, identity, 0x10u);
    ::nfs::render::MatrixMultiply_7e7d5e(matrices + 0x80, matrices,
                                                 matrices + 0x40);

}

void ShadowDepthRenderer::RenderWorld(SceneView& record) {
    // 0x006E50C8..0x006E514C: the pass (0 with 0x00982C08 set, 15 without)
    // and the world.
    Global<int>(NFS_AT(bss_00982B38)) = 1;
    SetShadowInt(Global<int>(NFS_AT(bss_00982C08)) != 0 ? 0 : 0xf);
    LiveRenderPass().tintMode = 1;
    ::nfs::render::WorldSceneRenderer::RenderModels(&record, 0);
    EffectDrawQueue::SortAndFlush();

}

void ShadowDepthRenderer::RenderScenery(RenderArguments& arguments, SceneView& record) {
    // 0x006E5152..0x006E51BC: the scenery, with 0x2000 or 0x200 when
    // 0x008FAECC is set (the count at 0x00901830 one or more), else the word
    // at 0x00982B9C with 0x100.
    const int scenery = Global<int>(NFS_AT(data_00901830));
    if (scenery > 0) {
        const bool alternateLod = shadow_tuning::DetailedSceneryMeshesEnabled();
        void* const culling = arguments.culling;
        unsigned request;
        if (alternateLod) {
            request = scenery == 1 ? 0u : 0x200u; // ImproveShadowLOD, 0x006E5174.
        } else {
            request = Cell(NFS_OBJ(bss_00982B9C)) | 0x100u;
        }
        ::nfs::world::SceneryRenderer::Render(
            *static_cast<::nfs::world::GrandSceneryCullInfo*>(culling), record, request);
        EffectDrawQueue::SortAndFlush();
    }

}

void ShadowDepthRenderer::RenderVehicles(RenderArguments& arguments, SceneView& record) {
    // 0x006E51C2..0x006E5328: the cars. The view's first listed object
    // (the link at +0x44, the object 4 below it) names the car through its
    // slot +0x10 (+0x94 of the answer, remembered at 0x00901940); that car
    // is drawn first, then every other car whose +0x28 is at least 2.
    const int vehiclesEnabled = Global<int>(NFS_AT(data_00903320));
    Global<int>(NFS_AT(data_00903328)) = 1;
    if (vehiclesEnabled != 0) {
        if (Global<int>(NFS_AT(bss_00982C08)) != 0) {
            SetShadowInt(1);
        }
        SceneView* const view = arguments.view;
        unsigned char* const head = reinterpret_cast<unsigned char*>(view) + 0x44;
        unsigned char* const link = static_cast<unsigned char*>(view->firstCameraMover);
        void* chosen = nullptr;
        if (link != head && link != nullptr &&
            reinterpret_cast<unsigned>(link) - 4u != 0u) {
            void* const object = link - 4;
            void* const owner = Slot<OwnerFn>(object, 0x10u)(object);
            void* found;
            if (owner != nullptr) {
                found = ::nfs::CodeAt<FindFn>(0x00744d40u)(
                    At<unsigned>(owner, 0x94u));
                Cell(NFS_OBJ(data_00901940)) = At<unsigned>(owner, 0x94u);
            } else {
                found = ::nfs::CodeAt<FindFn>(0x00744d40u)(
                    Cell(NFS_OBJ(data_00901940)));
            }
            chosen = found;
            if (chosen != nullptr) {
                Slot<RenderFn>(chosen, 0xcu)(chosen, &record, 0u);
                EffectDrawQueue::SortAndFlush();
            }
        }
        const volatile auto& listeners = ::nfs::world::RenderViewListeners().descriptor;
        unsigned base = reinterpret_cast<unsigned>(listeners.data);
        unsigned entry = base;
        unsigned count = static_cast<unsigned>(listeners.count);
        while (entry != base + count * 4u) {
            void* const car = Global<void*>(entry);
            if (car != nullptr && car != chosen && At<int>(car, 0x28u) >= 2) {
                Slot<RenderFn>(car, 0xcu)(car, &record, 0u);
                base = reinterpret_cast<unsigned>(listeners.data);
            }
            count = static_cast<unsigned>(listeners.count);
            entry += 4u;
        }
        EffectDrawQueue::SortAndFlush();
    }

}

void ShadowDepthRenderer::PublishTextureTransform(SceneView& record, Workspace& work) {
    auto& lightViewProjection = work.Matrix(Workspace::LightViewProjection);
    // 0x006E5332..0x006E544A: the flush, the meshes with 0x008FAECC set, and
    // the texture adjustment (half a texel, 0x3F002000) into +0x40.
    Global<int>(NFS_AT(data_00903328)) = 1;
    ::nfs::render::EffectDrawQueue::DrawPending();
    const bool meshesEnabled = shadow_tuning::DetailedSceneryMeshesEnabled();
    ::nfs::render::EffectDrawQueue::ResetBatchMarker();
    if (meshesEnabled) {
        ::nfs::render::MeshBufferList::Draw(
            *static_cast<::nfs::render::MeshBufferLink*>(Cell(NFS_OBJ(bss_00982D10))), record);
    }
    auto& adjust = work.Words(Workspace::TextureAdjustment);
    const unsigned adjustmentWords[16] = {0x3f000000u, 0u, 0u, 0u, 0u, 0xbf000000u,
                           0u,          0u, 0u, 0u, 0x3f800000u, 0u,
                           0x3f002000u, 0x3f002000u, 0u, 0x3f800000u};
    ::nfs::CopyWords(adjust, adjustmentWords, 16);
    auto& textured = work.Matrix(Workspace::Textured);
    ::nfs::render::MatrixMultiply_7e7d5e(textured,
                                                 lightViewProjection, adjust);
    auto* const matrices = static_cast<unsigned char*>(record.platform);
    ::nfs::CopyWords(matrices + 0x40, textured, 0x10u);
    ::nfs::render::MatrixMultiply_7e7d5e(matrices + 0x80, matrices,
                                                 matrices + 0x40);

}

void ShadowDepthRenderer::ClosePass() {
    // 0x006E544F..0x006E54DB: the points go back to gFastMem, the pass is
    // closed (7) and the busy byte cleared.
    Global<int>(NFS_AT(bss_00982B38)) = 0;
    SetShadowInt(7);
    Global<unsigned char>(NFS_AT(bss_00982D01)) = 0;
    LiveRenderPass().tintMode = 2;
}

void ShadowDepthRenderer::RunDepthPass(void* payload) {
    auto& pass = *static_cast<DepthPass*>(payload);
    auto& arguments = pass.arguments;
    auto& record = pass.record;
    auto& work = pass.work;
    CollectPoints(work);
    const PointSpan span = BuildLightBasis(arguments, work);
    FitLightProjection(span, work);
    ComposeProjection(arguments, work);
    PublishMatrices(record, work);
    RenderWorld(record);
    RenderScenery(arguments, record);
    RenderVehicles(arguments, record);
    PublishTextureTransform(record, work);
    xbox360_shadow::EndDepthPass(true);
}

void ShadowDepthRenderer::ReleaseDepthPoints(void* payload) {
    auto& pass = *static_cast<DepthPass*>(payload);
    xbox360_shadow::EndDepthPass(false);
    ReleasePoints(pass.work.PointStorage());
}

void ShadowDepthRenderer::RenderBorrowed(RenderArguments& arguments) {
    static_assert(sizeof(RenderArguments) == 16);
    const int selectTarget = Global<int>(NFS_AT(bss_00982C08));
    const int index = arguments.index;
    auto& record = *SceneViewRegistry::Get(SceneViewRegistry::FirstShadow +
                                           static_cast<unsigned>(index));
    Global<int>(NFS_AT(bss_00982CFC)) = index;
    Global<unsigned char>(NFS_AT(bss_00982D01)) = 1;
    xbox360_shadow::PrepareDepthTarget();
    if (selectTarget != 0) RenderTargetSelector::Select(record.unknown60, 1);

    Workspace work;
    PrepareLightCamera(arguments, record, index, work);
    PrepareFrusta(arguments, work);
    auto& points = work.PointStorage();
    points.first = nullptr;
    points.last = nullptr;
    points.end = nullptr;
    // 6E49CD..6E49E0 activates native cleanup after vector initialisation.
    // The shared boundary deactivates it before the normal explicit free
    // (6E5455); native unwind frees only the points, without closing the pass.
    DepthPass pass{arguments, record, work};
    xbox360_shadow::BeginDepthPass();
    ::nfs::platform::RunWithRuntimeCleanup(
        RunDepthPass, ReleaseDepthPoints, &pass);
    ClosePass();
}

void ShadowDepthRenderer::Render(SceneView& view, void* culling, int index, int unused) {
    RenderArguments arguments{&view, culling, index, unused};
    RenderBorrowed(arguments);
}

struct ShadowDepthRendererEntry {
    static __attribute__((noinline, used)) void Render(void* arguments) {
        ShadowDepthRenderer::RenderBorrowed(
            *static_cast<ShadowDepthRenderer::RenderArguments*>(arguments));
    }
};

// 6E44C0: cdecl, four physical words (the fourth is not read), bare RET.
// Borrow the original cells so callbacks can affect the later view/cull reads.
__attribute__((naked, noinline)) void RenderShadowDepth_6e44c0(
        [[maybe_unused]] void* view, [[maybe_unused]] void* culling,
        [[maybe_unused]] int index, [[maybe_unused]] int unused) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tcall %P0\n\t"
                 "lea 4(%%esp),%%esp\n\tret"
                 :: "i"(&ShadowDepthRendererEntry::Render));
}

namespace {

void* ClearShadowFrustumVectors() {
    return straight::ClearSixVectors_6c8b60(&LightFrustum());
}

}  // namespace

}  // namespace nfs::render

NFS_BIND_CODE(0x006c8720, nfs::render::ReadShadowCameraEye);
NFS_DIAGNOSTIC_CODE(0x006c8720, nfs::render::ReadShadowCameraEye);

NFS_BIND_CODE(0x006e44c0, nfs::render::RenderShadowDepth_6e44c0);
NFS_DIAGNOSTIC_CODE(0x006e44c0, nfs::render::RenderShadowDepth_6e44c0);

NFS_BIND_CODE(0x00888e50, nfs::render::ClearShadowFrustumVectors);
NFS_DIAGNOSTIC_CODE(0x00888e50, nfs::render::ClearShadowFrustumVectors);
