#if defined(__x86_64__)
#include "game/render/scene/view_projection.h"
#include "game/render/scene/scene_view.h"
#include "game/render/scene/projection_scale.h"
#include "game/camera/views/camera_frame.h"
#include "game/math/native_transcendentals.h"
#include "game/math/transforms/transform.h"
#include "game/math/scalar/sine.h"
#include "game/math/scalar/integer_conversion.h"
#include "platform/render/math.h"
#include <bit>
#include <cmath>
#include <cfenv>
#include <limits>
#include <cstring>
namespace nfs::render {
namespace {
struct alignas(16) CameraPlatformStorage {
    camera::CameraFrame rearViewFrame;
    ViewProjectionPrefix projections[SceneViewRegistry::Count];
    float savedDeviceViewMatrix[16];
};
constinit CameraPlatformStorage cameraPlatform{};
template <class T> volatile T& Field(void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(base) + offset);
}
template <class Real> float Narrow(Real value) {
    volatile float result = value;
    return result;
}
// These decimal literals are first published to binary64 by the i686
// compiler. Their nearest binary64 lies below the decimal value; preserve
// that publication under upward rounding without extended arithmetic.
double DecimalBelow(double value) {
    return std::fegetround() == FE_UPWARD ? std::nextafter(value, std::numeric_limits<double>::infinity())
                                          : value;
}
void Identity(ProjectionMatrix& matrix) {
    for (unsigned i = 0; i < 16; ++i)
        matrix.elements[i] = i % 5 == 0 ? 1.0f : 0.0f;
}
// X360Stuff 1002DCE0 replacement, with the actual target and backbuffer extents.
template <class Real>
void XboxProjection(ProjectionMatrix& matrix, void* source, int mode, const ProjectionEnvironment& env) {
    const bool valid = env.targetWidth > 0 && env.targetHeight > 0;
    const Real width = valid ? env.targetWidth : 640.0, height = valid ? env.targetHeight : 480.0;
    const Real inverseAspect = height / width;
    Real horizontal = 1;
    math::Calculation horizontalAngle = 1, verticalAngle = inverseAspect;
    Real nearPlane = Field<float>(source, 0xbc), farPlane = Field<float>(source, 0xc0);
    const unsigned angle = Field<unsigned short>(source, 0xc4);
    if (mode == 1 || mode == 2 || mode == 4 || mode == 5 || mode == 17) {
        const Real aspect = Narrow(Real(env.screenWidth ? env.screenWidth : 640) /
                                   Real(env.screenHeight ? env.screenHeight : 480));
        const Real screenAspect = env.backbufferWidth > 0 && env.backbufferHeight > 0
                                      ? Real(env.backbufferWidth) / env.backbufferHeight
                                      : aspect;
        const Real correction = inverseAspect * screenAspect;
        if (Narrow(aspect) >= Real(16) / Real(9)) {
            horizontal = Real(Real(16.0 / 9.0) / aspect);
            horizontalAngle = Real(1.478855 - Real(Real(angle * .0000207410888671875) - .037758));
            verticalAngle = Real(correction * .8449875);
        } else {
            horizontal = Real(Real(4.0 / 3.0) / aspect);
            horizontalAngle = DecimalBelow(1.015);
            verticalAngle = Real(correction * .837375);
        }
        if (mode == 1)
            farPlane = 15000;
    } else if (mode == 15 || mode == 16) {
        horizontal = width / height;
        verticalAngle = 1;
    }
    if (mode == 3 || mode == 20) {
        nearPlane = .75;
        farPlane = 400;
        if (mode == 3)
            verticalAngle = DecimalBelow(.42);
    } else if (mode >= 18 && mode <= 23)
        farPlane = 100;
    float radians = float(angle) * .0000958738019107841f;
    // The decimal coefficient is just above its binary32 value. Its product
    // with a packed integer is exactly binary32 only for powers of two;
    // preserve the upward publication at those endpoints.
    if (angle != 0 && (angle & (angle - 1)) == 0 && std::fegetround() == FE_UPWARD)
        radians = std::nextafter(radians, std::numeric_limits<float>::infinity());
    const Real halfAngle = Real(radians) * Real(.5);
    const float h = std::tan(float(halfAngle * horizontalAngle));
    const float v = std::tan(float(halfAngle * verticalAngle));
    const float ih = 1.0f / h, iv = -1.0f / v;
    Identity(matrix);
    matrix.elements[0] = float(ih * horizontal);
    matrix.elements[5] = iv;
    matrix.elements[10] = float(farPlane / (farPlane - nearPlane));
    matrix.elements[11] = 1;
    matrix.elements[14] = float(-(farPlane / (farPlane - nearPlane) * nearPlane));
    matrix.elements[15] = 0;
}
} // namespace
camera::CameraFrame* CameraPlatformState::RearViewFrame() { return &cameraPlatform.rearViewFrame; }
ViewProjectionPrefix* CameraPlatformState::ProjectionForView(unsigned index) {
    return cameraPlatform.projections + index;
}
float* CameraPlatformState::SavedDeviceViewMatrix() { return cameraPlatform.savedDeviceViewMatrix; }
// 6CF400: the same projection, products, plane normalization and offset publication.
void ViewProjection::Configure(ViewProjectionPrefix& storage, SceneView& view,
                               const ProjectionConfiguration& config, const ProjectionEnvironment& env) {
    void* const source = view.camera;
    if (!source) {
        Identity(storage.view);
        Identity(storage.projection);
        return;
    }
    static_cast<const math::Matrix4*>(source)->CopyTo(*reinterpret_cast<math::Matrix4*>(&storage.view));
    const int mode = view.index;
    float nearPlane = Field<float>(source, 0xbc), farPlane = mode == 1 ? 0.0f : Field<float>(source, 0xc0);
    if (config.nearOverride != 0)
        nearPlane = config.nearOverride;
    if (config.farOverride != 0)
        farPlane = config.farOverride;
    math::WithPrecision([&]<class Real>() {
        if (env.xbox360)
            XboxProjection<Real>(storage.projection, source, mode, env);
        else {
            const bool scaled = mode == 1 || mode == 4;
            const Real aspect = Narrow(Real(env.screenWidth ? env.screenWidth : 640) /
                                       Real(env.screenHeight ? env.screenHeight : 480));
            const float horizontal =
                scaled ? Narrow((Real(1) / (aspect / (Real(4) / Real(3)))) / 1.047485948) : 1.0f;
            const float angleFactor = scaled ? Narrow(.43434) : .5f, vertical = scaled ? Narrow(1.21) : 1.0f;
            float spread = mode == 3 ? Narrow(.4) : 1.0f;
            if (mode == 1 || mode == 4 || mode == 2 || mode == 5)
                spread = Narrow(Real(spread) * Real(1.15f));
            if (mode == 8 || mode == 9)
                spread = std::bit_cast<float>(0x3f19a956u);
            const int first = Field<unsigned short>(source, 0xc4);
            const int half = math::IntegerConversion::ToInt32(Real(first) * Real(.5f));
            const float sine = Narrow(math::SineOfPackedAngle(static_cast<unsigned short>(half)));
            const Real cosine = Real(math::CosineOfPackedAngle(static_cast<unsigned>(half)));
            const Real slope = Real(sine) / cosine;
            const int second = Field<unsigned short>(source, 0xc4);
            const float upright = Narrow(Real(horizontal) / slope);
            const int widened = math::IntegerConversion::ToInt32((Real(second) * spread) * angleFactor);
            const float otherSine = Narrow(math::SineOfPackedAngle(static_cast<unsigned short>(widened)));
            const Real otherCosine = Real(math::CosineOfPackedAngle(static_cast<unsigned>(widened)));
            const Real across = Real(otherSine) / otherCosine;
            Identity(storage.projection);
            storage.projection.elements[0] = upright;
            storage.projection.elements[11] = 1;
            storage.projection.elements[15] = 0;
            const Real flat = Real(vertical) / across;
            const Real depth = Real(farPlane) / (Real(farPlane) - nearPlane);
            storage.projection.elements[5] = Narrow(-flat);
            storage.projection.elements[10] = Narrow(depth);
            storage.projection.elements[14] = Narrow(-(depth * nearPlane));
        }
        view.projectionScale =
            Narrow(HalfWidthOverTangent(Field<unsigned short>(source, 0xc4), env.screenWidth));
    });
    storage.view.elements[3] = 0;
    storage.view.elements[7] = 0;
    storage.view.elements[11] = 0;
    platform::render::MatrixMultiply(&storage.viewProjection, &storage.view, &storage.projection);
    if (config.extractFrustum) {
        ExtractFrustumPlanes(storage);
        BuildOffsetProjection(storage);
    }
}
void ViewProjection::ExtractFrustumPlanes(ViewProjectionPrefix& storage) {
    math::WithPrecision([&]<class Real>() {
        for (unsigned index = 0; index < 6; ++index) {
            auto& plane = storage.planes[index].coefficients;
            const unsigned column = index < 4 ? index / 2 : 2;
            for (unsigned c = 0; c < 4; ++c) {
                if (index == 4) {
                    const unsigned bits =
                        std::bit_cast<unsigned>(float(storage.viewProjection.elements[c * 4 + 2]));
                    plane[c] = std::bit_cast<float>(bits);
                } else {
                    const Real fourth = storage.viewProjection.elements[c * 4 + 3];
                    const float selected = storage.viewProjection.elements[c * 4 + column];
                    plane[c] = Narrow(index % 2 == 0 ? fourth + selected : fourth - selected);
                }
            }
            const Real length = Real(nfs::SquareRoot((Real(plane[0]) * plane[0] + Real(plane[1]) * plane[1]) +
                                                     Real(plane[2]) * plane[2]));
            const Real inverse = Real(1) / length;
            for (unsigned c = 0; c < 4; ++c)
                plane[c] = Narrow(inverse * plane[c]);
        }
    });
}
void ViewProjection::BuildOffsetProjection(ViewProjectionPrefix& storage) {
    reinterpret_cast<const math::Matrix4*>(&storage.projection)
        ->CopyTo(*reinterpret_cast<math::Matrix4*>(&storage.offsetProjection));
    math::WithPrecision([&]<class Real>() {
        storage.offsetProjection.elements[10] =
            Narrow(Real(std::bit_cast<float>(0xb80bcf65u)) + storage.offsetProjection.elements[10]);
    });
    platform::render::MatrixMultiply(&storage.offsetViewProjection, &storage.view, &storage.offsetProjection);
}
void ViewProjection::BiasPlacementForDepth(SceneView* view, void* placement, unsigned scaleBits) {
    void* centre = view->camera;
    if (!centre)
        return;
    math::WithPrecision([&]<class Real>() {
        const float scale = std::bit_cast<float>(scaleBits);
        float matrix[16]{};
        matrix[0] = matrix[5] = matrix[10] = scale;
        const float offsetZ = Narrow(Real(Field<float>(placement, 0x38)) - Field<float>(centre, 0x48));
        const float scaledX =
            Narrow((Real(Field<float>(placement, 0x30)) - Field<float>(centre, 0x40)) * scale);
        const float scaledY =
            Narrow((Real(Field<float>(placement, 0x34)) - Field<float>(centre, 0x44)) * scale);
        const Real scaledZ = Real(offsetZ) * scale;
        Field<unsigned>(placement, 0x30) = 0;
        Field<unsigned>(placement, 0x34) = 0;
        Field<unsigned>(placement, 0x38) = 0;
        const float movedZ = Narrow(scaledZ + Field<float>(centre, 0x48));
        matrix[12] = Narrow(Real(scaledX) + Field<float>(centre, 0x40));
        matrix[13] = Narrow(Real(scaledY) + Field<float>(centre, 0x44));
        matrix[14] = movedZ;
        matrix[15] = 1;
        Field<float>(placement, 0x3c) = 1;
        platform::render::MatrixMultiply(placement, placement, matrix);
    });
}
} // namespace nfs::render
#endif
