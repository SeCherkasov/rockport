#if defined(__x86_64__)
#include "game/render/scene/environment_map_camera.h"
#include "game/render/scene/environment_map_context.h"
#include "game/render/scene/scene_view.h"
#include "game/math/matrices/matrix.h"
#include "game/math/vectors/vector_transform.h"
#include "game/math/precision_arithmetic.h"
#include "platform/render/math.h"
#include <bit>
#include <cstring>
namespace nfs::render {
namespace {
struct EnvironmentStorage {
    EnvironmentMapCamera camera{};
    EnvironmentMapCamera::FrameBank frames{};
};
EnvironmentStorage environmentStorage;
void SquareOff(float* matrix) {
    matrix[3] = matrix[7] = matrix[11] = matrix[12] = matrix[13] = matrix[14] = 0;
    matrix[15] = 1;
}
} // namespace
EnvironmentMapCamera& EnvironmentMapCamera::Instance() { return environmentStorage.camera; }
EnvironmentMapCamera::FrameBank& EnvironmentMapCamera::Frames() { return environmentStorage.frames; }
void* EnvironmentMapCamera::BindViews(std::span<SceneView> allViews, std::span<void* const> surfaces) {
    void* shared = allViews[1].unknown68;
    constexpr unsigned offsets[] = {1, 3, 4, 5, 0, 2};
    for (unsigned face = 0; face < 6; ++face) {
        auto& view = allViews[18 + offsets[face]];
        view.camera = &environmentStorage.frames[face];
        view.unknown60 = surfaces[face];
        view.enabled = 1;
        view.unknown68 = shared;
        environmentStorage.camera.views[face] = &view;
    }
    return shared;
}
void EnvironmentMapCamera::Place(const float* eye, const float* target, EnvironmentMapContext& context) {
    float fixed[16], given[16], work[16], basis[16], mirror[16];
    const float origin[3] = {0, 0, 0}, axis[3] = {1, 0, 0};
    math::BuildLookAtMatrix(fixed, origin, axis, context.up);
    SquareOff(fixed);
    math::BuildLookAtMatrix(given, eye, target, context.up);
    SquareOff(given);
    std::memcpy(context.publishedOrientation, given, 64);
    platform::render::MatrixTranspose(work, fixed);
    platform::render::MatrixMultiply(work, given, work);
    SquareOff(work);
    platform::render::MatrixTranspose(work, work);
    const unsigned pace = context.pace, tick = context.tick, remainder = tick % context.divisors[pace];
    const unsigned firstWord = context.firstProjectionWord, secondWord = context.secondProjectionWord;
    const unsigned* pattern = context.patterns + 6 * (remainder + 6 * pace - 6);
    for (unsigned face = 0; face < 6; ++face) {
        auto* view = views[face];
        if (view == nullptr)
            continue;
        const unsigned enabled = pattern[face];
        auto* owner = static_cast<camera::CameraFrame*>(view->camera);
        view->enabled = enabled != 0;
        if (owner == nullptr)
            continue;
        std::memcpy(basis, context.primary.camera, 64);
        basis[12] = basis[13] = basis[14] = 0;
        basis[15] = 1;
        for (unsigned i = 0; i < 16; ++i)
            mirror[i] = i % 5 == 0 ? 1 : 0;
        mirror[5] = -1;
        int kind;
        std::memcpy(&kind, view->unknown60, 4);
        if (kind < 5 || kind > 10)
            std::memset(basis, 0, 64);
        else {
            math::eRotateY(basis, basis, 0x8000);
            platform::render::MatrixMultiply(basis, basis, mirror);
            switch (kind) {
            case 5:
                math::eRotateY(basis, basis, 0x4000);
                break;
            case 6:
                math::eRotateY(basis, basis, 0xc000);
                break;
            case 7:
            case 8:
            case 9:
                math::eRotateY(basis, basis, 0x8000);
                if (kind != 9)
                    math::eRotateX(basis, basis, kind == 7 ? 0xc000 : 0x4000);
                break;
            default:
                break;
            }
        }
        unsigned step = 0;
        math::WithPrecision([&]<class Real>() {
            for (unsigned component = 0; component < 3; ++component) {
                const auto round = [](math::Calculation v) { return math::RoundCalculation<Real>(v); };
                const auto z = round(math::Calculation(basis[8 + component]) * target[2]);
                const auto y = round(math::Calculation(basis[4 + component]) * target[1]);
                const auto zy = round(z + y);
                const auto x = round(math::Calculation(basis[component]) * target[0]);
                if (component == 2)
                    step = context.placementStep;
                basis[12 + component] = math::StoreCalculation32(-round(zy + x));
            }
        });
        const volatile unsigned stepWord = step;
        camera::PublishCameraFrame(*owner, basis, stepWord, context.publication);
        if (context.publication.gate == 0) {
            owner->unknown2B0 = 0;
            if (context.publication.gate == 0)
                owner->unknownB4 = 0;
        }
        owner->projectionBC = std::bit_cast<float>(firstWord);
        owner->projectionC0 = std::bit_cast<float>(secondWord);
        if (context.publication.gate == 0)
            owner->projectionAngle = context.projectionAngle;
    }
}
} // namespace nfs::render
#else
#include "core/original_data/shared/view_state_publication_gate.h"
#include "game/camera/views/camera_frame.h"
#include "game/render/scene/render_frame_stamp.h"
#include "game/math/matrices/matrix.h"
#include "game/render/scene/environment_map_camera.h"
#include "game/render/scene/scene_view.h"
#include "game/render/textures/surface_binding.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/location.h"
#include "game/frontend/original_data/objects.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math {
void CopyMatrix4x4_444fe0(void* destination, const void* source);
}
namespace nfs::sweep06 {
void* Relay_45ed30(void* out, const void* in);
}

namespace nfs::render {
void* NFS_STDCALL MatrixMultiply_7e7d5e(void* out, const void* first,
                                     const void* second);

// Borrowed physical cells: callbacks precede the first reads and each face
// reloads target from its original cell after the rotation callbacks.
struct __attribute__((may_alias)) EnvironmentMapCameraArguments {
    const float* volatile eye;
    const float* volatile target;
};
static_assert(sizeof(EnvironmentMapCameraArguments) == 8);

namespace {

struct EnvironmentMapStorage {
    EnvironmentMapCamera camera;
    alignas(16) EnvironmentMapCamera::FrameBank frames;
};
static_assert(offsetof(EnvironmentMapStorage, camera) == 0x00);
static_assert(offsetof(EnvironmentMapStorage, frames) == 0x20);
static_assert(sizeof(EnvironmentMapStorage) == 0x10a0);

constinit EnvironmentMapStorage environmentMap{};

EnvironmentMapStorage& EnvironmentMapState() {
    return environmentMap;
}

template <class T>
volatile T& Field(void* base, unsigned offset) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(
        static_cast<unsigned char*>(base) + offset);
}

template <class T>
volatile T& Global(unsigned address) {
    return Field<T>(reinterpret_cast<void*>(address), 0);
}

unsigned short& CameraProjectionWord() {
    static constinit unsigned short word{};
    return word;
}

struct __attribute__((may_alias)) Matrix {
    float elements[16];
};
static_assert(sizeof(Matrix) == 0x40);

// Callbacks receive matrix addresses. Keep their storage alive across both
// placement phases and reuse the same face/mirror storage for all six views.
struct PlacementWorkspace {
    Matrix fixed;
    Matrix given;
    Matrix work;
    Matrix basis;
    Matrix mirror;
    float origin[4];
    float axis[4];
};

// Both turn functions are cdecl with three cells; their last cell carries the
// original 16-bit angle. Placement is thiscall with two cells and ret8.
using Turn = void*(float* answer, const float* source, int angle);
using PlaceCamera = void NFS_THISCALL(void* self, const float* matrix,
                                     unsigned value);

void SquareOff(Matrix& matrix) {
    Field<unsigned>(&matrix, 0x0c) = 0;
    Field<unsigned>(&matrix, 0x1c) = 0;
    Field<unsigned>(&matrix, 0x2c) = 0;
    Field<unsigned>(&matrix, 0x30) = 0;
    Field<unsigned>(&matrix, 0x34) = 0;
    Field<unsigned>(&matrix, 0x38) = 0;
    Field<unsigned>(&matrix, 0x3c) = 0x3f800000u;
}

constexpr auto kEnvironmentUpAxis = NFS_COPY_LOCATION(
    data_00901748, offsetof(copy::Data_00901748, field_18));

void PublishOrientation(EnvironmentMapCameraArguments& arguments,
                        PlacementWorkspace& workspace) {
    const float* const up = reinterpret_cast<const float*>(kEnvironmentUpAxis.Address());
    Matrix& fixed = workspace.fixed;
    Matrix& given = workspace.given;
    Matrix& work = workspace.work;
    float* const origin = workspace.origin;
    float* const axis = workspace.axis;
    origin[0] = 0.0f;
    origin[1] = 0.0f;
    origin[2] = 0.0f;
    axis[0] = 1.0f;
    axis[1] = 0.0f;
    axis[2] = 0.0f;
    ::nfs::math::BuildLookAtMatrix(&fixed, origin, axis, up);

    // Native 0x6DA3C5 captures target, then eye, before squaring off fixed.
    const float* const target = arguments.target;
    const float* const eye = arguments.eye;
    SquareOff(fixed);
    ::nfs::math::BuildLookAtMatrix(&given, eye, target, up);
    SquareOff(given);
    ::nfs::math::CopyMatrix4x4_444fe0(
        reinterpret_cast<void*>(NFS_AT(bss_00987FC0)), &given);
    ::nfs::sweep06::Relay_45ed30(&work, &fixed);
    MatrixMultiply_7e7d5e(&work, &given, &work);
    SquareOff(work);
    // The result is not subsequently read, but the callback still runs.
    ::nfs::sweep06::Relay_45ed30(&work, &work);
}

void RotateFace(Matrix& basis, Matrix& mirror, SceneView& view) {
    void* const source = Global<void*>(NFS_AT(bss_00919650,
        __builtin_offsetof(::nfs::copy::Bss_00919650, field_40)));
    void* const kind = view.unknown60;
    ::nfs::CopyWords(&basis, source, 16);
    Field<unsigned>(&basis, 0x30) = 0;
    Field<unsigned>(&basis, 0x34) = 0;
    Field<unsigned>(&basis, 0x38) = 0;
    Field<unsigned>(&basis, 0x3c) = 0x3f800000u;

    for (unsigned index = 0; index != 16; ++index) {
        // The negative diagonal entry is published last, as in the native.
        if (index == 5) continue;
        Field<unsigned>(&mirror, index * 4) =
            index == 0 || index == 10 || index == 15 ? 0x3f800000u : 0;
    }
    Field<unsigned>(&mirror, 0x14) = 0xbf800000u;

    const int face = Field<int>(kind, 0);
    if (face < 5 || face > 10) {
        ::nfs::ZeroWordsBlock(&basis, 16);
        return;
    }
    ::nfs::CodeAt<Turn>(0x006bdc60u)(basis.elements, basis.elements, 0x8000);
    MatrixMultiply_7e7d5e(&basis, &basis, &mirror);
    switch (face) {
    case 5:
        ::nfs::CodeAt<Turn>(0x006bdc60u)(basis.elements, basis.elements, 0x4000);
        break;
    case 6:
        ::nfs::CodeAt<Turn>(0x006bdc60u)(basis.elements, basis.elements, 0xc000);
        break;
    case 7:
    case 8:
    case 9:
        ::nfs::CodeAt<Turn>(0x006bdc60u)(basis.elements, basis.elements, 0x8000);
        if (face != 9) {
            ::nfs::CodeAt<Turn>(0x006bdbb0u)(
                basis.elements, basis.elements, face == 7 ? 0xc000 : 0x4000);
        }
        break;
    case 10:
        break;
    }
}

void PlaceAtTarget(Matrix& basis, void* owner,
                   EnvironmentMapCameraArguments& arguments) {
    const float* const target = arguments.target;
    unsigned value = 0;
    for (unsigned component = 0; component != 3; ++component) {
        const long double matrixZ = Field<float>(&basis, (8 + component) * 4);
        const long double z = matrixZ * Field<float>(const_cast<float*>(target), 8);
        const long double matrixY = Field<float>(&basis, (4 + component) * 4);
        const long double y = matrixY * Field<float>(const_cast<float*>(target), 4);
        const long double zy = z + y;
        const long double matrixX = Field<float>(&basis, component * 4);
        const long double x = matrixX * Field<float>(const_cast<float*>(target), 0);
        // Native 0x6DA85C reads the placement word before the final sum/sink.
        if (component == 2) value = Global<unsigned>(NFS_AT(bss_009259BC));
        // Preserve FCHS before the DWORD rounding, including directed modes.
        asm volatile("fchs\n\tfstps %0"
                     : "=m"(Field<float>(&basis, (12 + component) * 4))
                     : "t"(zy + x)
                     : "st", "memory");
    }
    ::nfs::CodeAt<PlaceCamera>(0x004700d0u)(owner, basis.elements, value);
}

void PublishCameraProperties(void* owner, unsigned firstWord, unsigned secondWord) {
    if (Global<int>(NFS_AT(viewStatePublicationGate)) == 0) {
        Field<int>(owner, 0x2b0) = 0;
        if (Global<int>(NFS_AT(viewStatePublicationGate)) == 0) {
            Field<int>(owner, 0xb4) = 0;
        }
    }
    Field<unsigned>(owner, 0xbc) = firstWord;
    Field<unsigned>(owner, 0xc0) = secondWord;
    if (Global<int>(NFS_AT(viewStatePublicationGate)) == 0) {
        Field<unsigned short>(owner, 0xc4) =
            static_cast<volatile unsigned short&>(CameraProjectionWord());
    }
}

}  // namespace

EnvironmentMapCamera& EnvironmentMapCamera::Instance() {
    return *::nfs::Opaque(&EnvironmentMapState().camera);
}

EnvironmentMapCamera::FrameBank& EnvironmentMapCamera::Frames() {
    return EnvironmentMapState().frames;
}

// 006CEFA0: publish each view after its camera, surface and shared state.
// EAX retains the primary view's shared pointer after the sixth publication.
void* EnvironmentMapCamera::BindViews() {
    void* const shared = SceneViewRegistry::Primary().unknown68;
    constexpr unsigned faceViewOffsets[kFaceCount] = {1, 3, 4, 5, 0, 2};
    SceneView* const allViews = SceneViewRegistry::Data();
    auto& state = EnvironmentMapState();
    for (unsigned face = 0; face != kFaceCount; ++face) {
        SceneView& view = allViews[SceneViewRegistry::FirstCubeFace + faceViewOffsets[face]];
        view.camera = &state.frames[face];
        view.unknown60 = &SurfaceBindings::At(5 + face);
        view.enabled = 1;
        view.unknown68 = shared;
        state.camera.views[face] = &view;
    }
    return shared;
}

void EnvironmentMapCamera::Place(const float* eye, const float* target) {
    EnvironmentMapCameraArguments arguments{eye, target};
    PlaceArguments(arguments);
}

void EnvironmentMapCamera::PlaceArguments(EnvironmentMapCameraArguments& arguments) {
    PlacementWorkspace workspace;
    PublishOrientation(arguments, workspace);
    const unsigned pace = Global<unsigned>(NFS_AT(data_009017B8));
    const unsigned tick = ::nfs::render::RenderFrameStamp();
    const unsigned* const divisors = ::nfs::OpaqueAt<const unsigned>(NFS_AT(data_008F9018));
    const unsigned rest = tick % Field<unsigned>(const_cast<unsigned*>(divisors), pace * 4);
    const unsigned firstWord = Global<unsigned>(NFS_AT(data_008F9010));
    const unsigned secondWord = Global<unsigned>(NFS_AT(data_008F9014));
    const unsigned char* const table = ::nfs::OpaqueAt<const unsigned char>(
        NFS_AT(data_008F9018, 0x10));
    const unsigned char* const pattern = table + 24u * (rest + 6u * pace - 6u);

    for (unsigned face = 0; face != kFaceCount; ++face) {
        SceneView* const view = views[face];
        if (view == nullptr) continue;
        const unsigned enabled = Field<unsigned>(
            const_cast<unsigned char*>(pattern), face * 4);
        void* const owner = view->camera;
        Field<unsigned char>(view, 8) = enabled != 0;
        if (owner == nullptr) continue;

        RotateFace(workspace.basis, workspace.mirror, *view);
        PlaceAtTarget(workspace.basis, owner, arguments);
        PublishCameraProperties(owner, firstWord, secondWord);
    }
}

struct EnvironmentMapCameraEntries {
    __attribute__((used, noinline)) static void Place(
            EnvironmentMapCamera* self, EnvironmentMapCameraArguments* arguments) {
        self->PlaceArguments(*arguments);
    }
};
}  // namespace nfs::render

namespace nfs::math {
// Native thiscall: ECX self, two borrowed caller cells, ret8.
__attribute__((naked, noinline)) void NFS_THISCALL Step_6da350(
        [[maybe_unused]] void* self, [[maybe_unused]] const float* eye,
        [[maybe_unused]] const float* target) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t"
                 "call %P0\n\tlea 8(%%esp),%%esp\n\tret $8"
                 :: "i"(&::nfs::render::EnvironmentMapCameraEntries::Place));
}
}  // namespace nfs::math

namespace nfs::render {
void InitializeEnvironmentMapProjection() {
    CameraProjectionWord() = 0x4000u;
}

// Native 0x6BD610: cdecl, no cells, address returned in EAX.
unsigned GetEnvironmentMap_6bd610() {
    return reinterpret_cast<unsigned>(&::nfs::render::EnvironmentMapCamera::Instance());
}
}  // namespace nfs::render

NFS_BIND_CODE(0x00888b20, nfs::render::InitializeEnvironmentMapProjection);
NFS_DIAGNOSTIC_CODE(0x00888b20, nfs::render::InitializeEnvironmentMapProjection);
NFS_BIND_CODE(0x006da350, nfs::math::Step_6da350);
NFS_DIAGNOSTIC_CODE(0x006da350, nfs::math::Step_6da350);
NFS_BIND_CODE(0x006cefa0, nfs::render::EnvironmentMapCamera::BindViews);
NFS_DIAGNOSTIC_CODE(0x006cefa0, nfs::render::EnvironmentMapCamera::BindViews);
NFS_BIND_CODE(0x006bd610, nfs::render::GetEnvironmentMap_6bd610);
NFS_DIAGNOSTIC_CODE(0x006bd610, nfs::render::GetEnvironmentMap_6bd610);

#endif
