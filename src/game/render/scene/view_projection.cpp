#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/render/scene/view_projection.h"
#include "game/render/scene/scene_view.h"
#include "game/camera/views/camera_frame.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/frontend/widescreen.h"
#include "game/render/lighting/xbox360_environment.h"
#include "game/render/textures/surface_binding.h"
#include "game/world/render/matrix_multiply.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/x87.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include <cmath>

namespace nfs::math {
void CopyMatrix4x4_444fe0(void* destination, const void* source);
}
namespace nfs::render {
void* NFS_STDCALL MatrixMultiply_7e7d5e(void* out, const void* first,
                                     const void* second);

// Five physical caller cells. The two override cells become native scratch
// after their overrides have been consumed; the fourth cell stays unread.
struct __attribute__((may_alias)) ViewProjectionArguments {
    SceneView* volatile view;
    float volatile nearOverride;
    float volatile farOverride;
    unsigned volatile unread;
    unsigned volatile extractFrustum;
};
static_assert(sizeof(ViewProjectionArguments) == 20);

namespace {
struct alignas(16) CameraPlatformStorage {
    camera::CameraFrame rearViewFrame;
    ViewProjectionPrefix projections[SceneViewRegistry::Count];
    float savedDeviceViewMatrix[16];
};

static_assert(offsetof(CameraPlatformStorage, projections) == 0x2c0);
static_assert(offsetof(CameraPlatformStorage, savedDeviceViewMatrix) == 0x29c0);
static_assert(sizeof(CameraPlatformStorage) == 0x2a00);

constinit CameraPlatformStorage cameraPlatform{};

template <class T>
volatile T& Field(void* base, unsigned offset) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(
        static_cast<unsigned char*>(base) + offset);
}

inline long double Wide(float value) { return value; }
inline float Narrow(long double value) {
    volatile float slot = static_cast<float>(value);
    return slot;
}
inline float Constant(unsigned address) {
    return Field<float>(reinterpret_cast<void*>(address), 0);
}

// CopyMatrix retains its mixed raw-word/x87 copy. Trigonometric answers stay
// extended until the explicit single-precision sinks below.
using CopyMatrix = void(void*, const void*);
using Sine = long double(int);
using Cosine = long double(int);
using ProjectionScale = long double(int);
using Multiply = void* NFS_STDCALL(void*, const void*, const void*);

void WriteIdentity(ProjectionMatrix& matrix) {
    for (unsigned index = 0; index != 16; ++index) {
        Field<unsigned>(&matrix, index * 4) =
            index % 5 == 0 ? 0x3f800000u : 0u;
    }
}

void BuildXbox360Projection(ProjectionMatrix& matrix, SceneView& view,
                            void* source, int mode) {
    // X360Stuff 4.2 projection replacement 0x1002DCE0, installed at
    // 0x006E73B8/0x006D79C1. ScalingMode=1 uses separate tangent angles.
    const auto* target = static_cast<const SurfaceBinding*>(view.unknown60);
    const bool validTarget = target && target->width > 0 && target->height > 0;
    const double width = validTarget ? target->width : 640.0;
    const double height = validTarget ? target->height : 480.0;
    const double inverseAspect = height / width;
    double horizontal = 1.0;
    double horizontalAngle = 1.0;
    double verticalAngle = inverseAspect;
    double nearPlane = Field<float>(source, 0xbc);
    double farPlane = Field<float>(source, 0xc0);
    const unsigned angle = Field<unsigned short>(source, 0xc4);
    if (mode == 1 || mode == 2 || mode == 4 || mode == 5 || mode == 17) {
        const double aspect = ::nfs::frontend::widescreen::Aspect();
        const auto& backbuffer = SurfaceBindings::Backbuffer();
        const double screenAspect = backbuffer.width > 0 && backbuffer.height > 0
            ? static_cast<double>(backbuffer.width) / backbuffer.height : aspect;
        const double targetCorrection = inverseAspect * screenAspect;
        if (::nfs::frontend::widescreen::Aspect() >= 16.0f / 9.0f) {
            horizontal = (16.0 / 9.0) / aspect;
            horizontalAngle = 1.478855 - (angle * 0.0000207410888671875 - 0.037758);
            verticalAngle = targetCorrection * 0.8449875;
        } else {
            horizontal = (4.0 / 3.0) / aspect;
            horizontalAngle = 1.015;
            verticalAngle = targetCorrection * 0.837375;
        }
        if (mode == 1) farPlane = 15000.0;
    } else if (mode == 15 || mode == 16) {
        horizontal = width / height;
        verticalAngle = 1.0;
    }
    // Rear cubemap face20 and the dedicated rear view3 share the longer
    // range. Other cubemap faces use EnvMapFarPlane=100 (0x1002E2FD..E36B).
    if (mode == 3 || mode == 20) {
        nearPlane = 0.75;
        farPlane = 400.0;
        if (mode == 3) verticalAngle = 0.42;
    } else if (mode >= 18 && mode <= 23) {
        farPlane = 100.0;
    }
    const float radians = static_cast<float>(angle) * 0.0000958738019107841f;
    const double halfAngle = static_cast<double>(radians) * 0.5;
    const float horizontalTangent = std::tan(static_cast<float>(halfAngle * horizontalAngle));
    const float verticalTangent = std::tan(static_cast<float>(halfAngle * verticalAngle));
    const float inverseHorizontal = 1.0f / horizontalTangent;
    const float inverseVertical = -1.0f / verticalTangent;
    WriteIdentity(matrix);
    matrix.elements[0] = static_cast<float>(inverseHorizontal * horizontal);
    matrix.elements[5] = inverseVertical;
    matrix.elements[10] = static_cast<float>(farPlane / (farPlane - nearPlane));
    matrix.elements[11] = 1.0f;
    matrix.elements[14] = static_cast<float>(-(farPlane / (farPlane - nearPlane) * nearPlane));
    matrix.elements[15] = 0.0f;
}

void BuildProjectionMatrix(ViewProjectionPrefix& storage, void* source,
                           int mode, float nearPlane, float farPlane,
                           ViewProjectionArguments& arguments) {
    if (xbox360_environment::ActiveGraphicsProfile() == GraphicsProfile::Xbox360) {
        // The ASI replacement reads only its view argument (0x1002DD00,
        // 0x1002E274); explicit PC near/far stack overrides are not consumed.
        BuildXbox360Projection(storage.projection, *arguments.view, source, mode);
    } else {
    // WidescreenFix Hor+, Scaling=1. Reflection/headlight views use their
    // own factors; the rear-view mirror retains its vertical field of view.
    const bool scaledView = mode == 1 || mode == 4;
    const float horizontal = scaledView
        ? ::nfs::frontend::widescreen::HorizontalProjectionScale() : 1.0f;
    const float angleFactor = scaledView ? 0.43434f : 0.5f;
    const float vertical = scaledView ? 1.21f : 1.0f;
    float spread = mode == 3 ? 0.4f : 1.0f;
    if (mode == 1 || mode == 4 || mode == 2 || mode == 5) {
        spread = Narrow(Wide(spread) * Constant(NFS_AT(rdata_008AF994)));
    }
    if (mode == 8 || mode == 9) {
        spread = __builtin_bit_cast(float, 0x3f19a956u);
    }
    arguments.nearOverride = spread;

    const int firstAngle = Field<unsigned short>(source, 0xc4);
    Field<unsigned>(&arguments, 8) = static_cast<unsigned>(firstAngle);
    const int half = ::nfs::math::IntegerConversion::ToInt32(
        Wide(static_cast<int>(firstAngle)) * Constant(NFS_AT(sharedGeneralHalf)));
    const float sineOfHalf = Narrow(::nfs::CodeAt<Sine>(0x0045db30u)(half));
    arguments.farOverride = sineOfHalf;
    const long double cosineOfHalf = ::nfs::CodeAt<Cosine>(0x0045dbf0u)(half);
    const long double slope = Wide(arguments.farOverride) / cosineOfHalf;

    // Native 0x6CF55B re-reads the angle after cosine, before narrowing upright.
    const int secondAngle = Field<unsigned short>(source, 0xc4);
    Field<unsigned>(&arguments, 8) = static_cast<unsigned>(secondAngle);
    const float upright = Narrow(Wide(horizontal) / slope);
    const int widened = ::nfs::math::IntegerConversion::ToInt32(
        Wide(static_cast<int>(secondAngle)) * arguments.nearOverride * angleFactor);
    const float sineOfWidened = Narrow(::nfs::CodeAt<Sine>(0x0045db30u)(widened));
    arguments.nearOverride = sineOfWidened;
    const long double cosineOfWidened =
        ::nfs::CodeAt<Cosine>(0x0045dbf0u)(widened);
    const long double across = Wide(arguments.nearOverride) / cosineOfWidened;

    WriteIdentity(storage.projection);
    Field<unsigned>(&storage.projection, 0) = __builtin_bit_cast(unsigned, upright);
    Field<unsigned>(&storage, 0x6c) = 0x3f800000u;
    Field<unsigned>(&storage, 0x7c) = 0;
    const long double flat = Wide(vertical) / across;
    const long double depth = Wide(farPlane) / (Wide(farPlane) - nearPlane);
    Field<float>(&storage, 0x54) = static_cast<float>(-flat);
    // Native fst stores binary32 depth but retains extended depth for near*z.
    volatile float depthSlot = static_cast<float>(depth);
    Field<float>(&storage, 0x68) = depthSlot;
    Field<float>(&storage, 0x78) = static_cast<float>(-(depth * nearPlane));
    }

    const int finalAngle = Field<unsigned short>(source, 0xc4);
    const long double scale = ::nfs::CodeAt<ProjectionScale>(0x006be9f0u)(finalAngle);
    SceneView* const finalView = arguments.view;
    finalView->projectionScale = static_cast<float>(scale);

    Field<unsigned>(&storage, 0x0c) = 0;
    Field<unsigned>(&storage, 0x1c) = 0;
    Field<unsigned>(&storage, 0x2c) = 0;
    ::nfs::Named<Multiply>(&::nfs::render::MatrixMultiply_7e7d5e)(
        &storage.viewProjection, &storage.view, &storage.projection);
}

void NormalizePlane(FrustumPlane& plane) {
    const long double length = ::nfs::SquareRoot(
        (Wide(plane.coefficients[0]) * plane.coefficients[0] +
         Wide(plane.coefficients[1]) * plane.coefficients[1]) +
         Wide(plane.coefficients[2]) * plane.coefficients[2]);
    const long double inverse = Wide(Constant(NFS_AT(sharedUnitAndBaseInterface))) / length;
    for (unsigned component = 0; component != 4; ++component) {
        plane.coefficients[component] =
            static_cast<float>(inverse * plane.coefficients[component]);
    }
}

void ExtractPlane(ViewProjectionPrefix& storage, unsigned index) {
    // Order: column3 +/- column0, column3 +/- column1, column2,
    // then column3 - column2. Near plane uses raw words, not x87 copies.
    const unsigned column = index < 4 ? index / 2 : 2;
    for (unsigned component = 0; component != 4; ++component) {
        const unsigned offset = component * 0x10;
        if (index == 4) {
            Field<unsigned>(&storage.planes[index], component * 4) =
                Field<unsigned>(&storage.viewProjection, offset + 8);
        } else {
            const long double fourth =
                Wide(Field<float>(&storage.viewProjection, offset + 0xc));
            const float selected =
                Field<float>(&storage.viewProjection, offset + column * 4);
            storage.planes[index].coefficients[component] = index % 2 == 0
                ? fourth + selected : fourth - selected;
        }
    }
}
}  // namespace

camera::CameraFrame* CameraPlatformState::RearViewFrame() {
    return &cameraPlatform.rearViewFrame;
}

ViewProjectionPrefix* CameraPlatformState::ProjectionForView(unsigned index) {
    const auto base = reinterpret_cast<unsigned>(cameraPlatform.projections);
    // The native entry computes the address with 32-bit arithmetic and
    // leaves bounds to the caller. SceneView constructs exactly 24 slots.
    return reinterpret_cast<ViewProjectionPrefix*>(base + index * sizeof(ViewProjectionPrefix));
}

float* CameraPlatformState::SavedDeviceViewMatrix() {
    return cameraPlatform.savedDeviceViewMatrix;
}

void ViewProjection::Configure(ViewProjectionPrefix& storage, SceneView& view,
                               const ProjectionConfiguration& configuration) {
    ViewProjectionArguments arguments{&view, configuration.nearOverride,
        configuration.farOverride, 0, configuration.extractFrustum ? 1u : 0u};
    ConfigureArguments(storage, arguments);
}

void ViewProjection::ConfigureArguments(ViewProjectionPrefix& storage,
                                        ViewProjectionArguments& arguments) {
    SceneView* const view = arguments.view;
    Field<unsigned>(reinterpret_cast<void*>(NFS_AT(data_008F9210)), 0) = 0xb80bcf65u;
    void* const source = view->camera;
    if (source == nullptr) {
        WriteIdentity(storage.view);
        WriteIdentity(storage.projection);
        return;
    }
    ::nfs::Named<CopyMatrix>(&::nfs::math::CopyMatrix4x4_444fe0)(
        &storage.view, source);
    const int mode = view->index;
    float nearPlane = Field<float>(source, 0xbc);
    // Native mode1 without far override reads an unwritten local. Retain the
    // accepted zero fallback from frustumplanes.cpp rather than inventing it.
    float farPlane = 0.0f;
    if (mode != 1) farPlane = Field<float>(source, 0xc0);
    if (arguments.nearOverride != 0.0) nearPlane = arguments.nearOverride;
    if (arguments.farOverride != 0.0) farPlane = arguments.farOverride;
    BuildProjectionMatrix(storage, source, mode, nearPlane, farPlane, arguments);
    if (Field<unsigned char>(&arguments, 16) == 0) return;
    ExtractFrustumPlanes(storage);
    BuildOffsetProjection(storage);
}

void NFS_THISCALL ViewProjection::BiasPlacementForDepth(
        SceneView* view, void* placement, unsigned scaleBits) {
    void* const centre = view->camera;
    if (centre == nullptr)
        return;

    const float scale = __builtin_bit_cast(float, scaleBits);
    alignas(16) float matrix[16]{};
    __builtin_memcpy(&matrix[0], &scaleBits, sizeof scaleBits);
    __builtin_memcpy(&matrix[5], &scaleBits, sizeof scaleBits);
    __builtin_memcpy(&matrix[10], &scaleBits, sizeof scaleBits);

    // The native depth bias narrows the Z difference before multiplication.
    // X and Y first narrow the product (0x00502903–0x00502929).
    const volatile float offsetZ =
        Field<float>(placement, 0x38) - Field<float>(centre, 0x48);
    const volatile float scaledX =
        (Field<float>(placement, 0x30) - Field<float>(centre, 0x40)) * scale;
    const volatile float scaledY =
        (Field<float>(placement, 0x34) - Field<float>(centre, 0x44)) * scale;
    const float scaledZ = offsetZ * scale;

    Field<unsigned>(placement, 0x30) = 0u;
    Field<unsigned>(placement, 0x34) = 0u;
    Field<unsigned>(placement, 0x38) = 0u;
    const volatile float movedZ = scaledZ + Field<float>(centre, 0x48);
    matrix[12] = scaledX + Field<float>(centre, 0x40);
    matrix[13] = scaledY + Field<float>(centre, 0x44);
    matrix[14] = movedZ;
    matrix[15] = 1.0f;
    Field<float>(placement, 0x3c) = 1.0f;
    world::eMulMatrix(placement, placement, matrix);
}

void ViewProjection::ExtractFrustumPlanes(ViewProjectionPrefix& storage) {
    for (unsigned index = 0; index != 6; ++index) {
        ExtractPlane(storage, index);
        NormalizePlane(storage.planes[index]);
    }
}

void ViewProjection::BuildOffsetProjection(ViewProjectionPrefix& storage) {
    ::nfs::Named<CopyMatrix>(&::nfs::math::CopyMatrix4x4_444fe0)(
        &storage.offsetProjection, &storage.projection);
    Field<float>(&storage, 0xe8) =
        Wide(Constant(NFS_AT(data_008F9210))) + Field<float>(&storage, 0xe8);
    ::nfs::Named<Multiply>(&::nfs::render::MatrixMultiply_7e7d5e)(
        &storage.offsetViewProjection, &storage.view, &storage.offsetProjection);
}

struct ViewProjectionEntries {
    __attribute__((used, noinline)) static void Configure(
            ViewProjectionPrefix* storage, ViewProjectionArguments* arguments) {
        ViewProjection::ConfigureArguments(*storage, *arguments);
    }
};
}  // namespace nfs::render

namespace nfs::math {
// Native thiscall: ECX storage, five original cells, ret20. Borrow the cells so
// source callbacks can affect the final setup and walkPlanes reads.
__attribute__((naked, noinline)) void NFS_THISCALL Sub_6cf400(
        [[maybe_unused]] void* self, [[maybe_unused]] void* setup,
        [[maybe_unused]] float nearOverride, [[maybe_unused]] float farOverride,
        [[maybe_unused]] unsigned unread, [[maybe_unused]] unsigned char walkPlanes) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t"
                 "call %P0\n\tlea 8(%%esp),%%esp\n\tret $20"
                 :: "i"(&::nfs::render::ViewProjectionEntries::Configure));
}
}  // namespace nfs::math

NFS_BIND_CODE(0x006be9e0, nfs::render::CameraPlatformState::ProjectionForView);
NFS_DIAGNOSTIC_CODE(0x006be9e0, nfs::render::CameraPlatformState::ProjectionForView);
NFS_BIND_CODE(0x006cf400, nfs::math::Sub_6cf400);
NFS_DIAGNOSTIC_CODE(0x006cf400, nfs::math::Sub_6cf400);
NFS_BIND_CODE(0x005028a0, nfs::render::ViewProjection::BiasPlacementForDepth);
NFS_DIAGNOSTIC_CODE(0x005028a0, nfs::render::ViewProjection::BiasPlacementForDepth);
