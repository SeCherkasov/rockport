#include "game/render/postprocess/xbox360_motion.h"
#include "game/render/postprocess/xbox360_renderer.h"

#include <bit>
#include <cmath>
#include <cstring>
#include <cstdint>

namespace nfs::render::xbox360 {
namespace {
constexpr float FloatBits(std::uint32_t bits) { return std::bit_cast<float>(bits); }

float Magnitude3(const Vector& vector) {
    return std::sqrt((vector.y * vector.y + vector.x * vector.x) +
                     vector.z * vector.z);
}

Vector TransformMotion(const MotionCamera& camera, const Vector& motion) {
    const auto& m = camera.viewRows;
    // D3DXVec4Transform imported at ASI IAT100401B8. The camera's native
    // rows are unchanged by this port; do not substitute column multiplication
    // or the GPU matrix conversion used for shader constant buffers.
    return {
        ((motion.x * m[0] + motion.y * m[4]) + motion.z * m[8]) + 0.0f * m[12],
        ((motion.x * m[1] + motion.y * m[5]) + motion.z * m[9]) + 0.0f * m[13],
        ((motion.x * m[2] + motion.y * m[6]) + motion.z * m[10]) + 0.0f * m[14],
        ((motion.x * m[3] + motion.y * m[7]) + motion.z * m[11]) + 0.0f * m[15]
    };
}
}  // namespace

bool CaptureMotionCamera(const camera::CameraFrame* frame, MotionCamera& output) {
    if (frame == nullptr) return false;
    const auto* const bytes = reinterpret_cast<const unsigned char*>(frame);
    MotionCamera captured{};
    std::memcpy(captured.viewRows.data(), bytes, sizeof(captured.viewRows));
    std::memcpy(&captured.previousForward, bytes + 0x130, 3 * sizeof(float));
    std::memcpy(&captured.currentForward, bytes + 0x50, 3 * sizeof(float));
    std::memcpy(&captured.velocity, bytes + 0x200, 3 * sizeof(float));
    output = captured;
    return true;
}

bool BuildTreatmentQuad(const QuadInputs& input, std::array<FullscreenVertex,4>& vertices) {
    // X360Stuff.asi RVA3c750, matching PDB DrawVisualTreatmentQuad.
    // Original fan TL/TR/BR/BL is reordered to the GPU owner's triangle strip.
    if(input.renderWidth==0 || input.renderHeight==0 || input.viewHeight==0) return false;
    const float pixelU=1.0f/static_cast<float>(input.renderWidth);
    const float pixelV=1.0f/static_cast<float>(input.renderHeight);
    const float top=input.secondView ? 0.5f : 0.0f;
    const float bottom=static_cast<float>(input.viewHeight)/static_cast<float>(input.renderHeight)+top;
    for(unsigned corner=0;corner<4;++corner) {
        const bool right=(corner&1u)!=0;
        const bool lower=(corner&2u)!=0;
        const float u=right ? 1.0f : 0.0f;
        const float v=lower ? bottom : top;
        auto& vertex=vertices[corner];
        vertex.position={right ? 1.0f-pixelU : -1.0f-pixelU,
            1.0f-2.0f*v+pixelV,1.0f,1.0f};
        const float dx=right ? input.motion.z : input.motion.x;
        const float dy=lower ? input.motion.w : input.motion.y;
        for(unsigned sample=0;sample<8;++sample)
            vertex.coordinates[sample]={u-static_cast<float>(sample)*dx,
                v-static_cast<float>(sample)*dy,0,0};
    }
    return true;
}

MotionOutput CalculateMotionBlur(const MotionInputs& input) {
    Vector motion{};
    float speed = 0.0f;
    float envelope = 0.0f;
    if (input.enabled) {
        const Vector angular{
            (input.camera.previousForward.x - input.camera.currentForward.x) * input.angularStrength,
            (input.camera.previousForward.y - input.camera.currentForward.y) * input.angularStrength,
            (input.camera.previousForward.z - input.camera.currentForward.z) * input.angularStrength, 0};
        const Vector directional{
            input.camera.velocity.x * input.directionalStrength,
            input.camera.velocity.y * input.directionalStrength,
            input.camera.velocity.z * input.directionalStrength, 0};
        const float angularSpeed = Magnitude3(angular);
        const float directionalSpeed = Magnitude3(directional);
        speed = angularSpeed > directionalSpeed ? angularSpeed : directionalSpeed;
        speed = speed > 0.0f ? speed : 0.0f;
        motion = TransformMotion(input.camera, {
            angular.x + directional.x, angular.y + directional.y,
            angular.z + directional.z, 0});
        if (speed != 0.0f) {
            const float length = std::sqrt(
                (motion.w * motion.w + motion.z * motion.z) +
                (motion.y * motion.y + motion.x * motion.x));
            const float reciprocal = length != 0.0f ? 1.0f / length : 0.0f;
            motion.x *= reciprocal;
            motion.y *= reciprocal;
            motion.z *= reciprocal;
        }
        // ASI1003D7BA: 15, 1/110 (rounded float), 125, 0.65.
        if (speed > 15.0f) {
            envelope = (speed - 15.0f) * FloatBits(0x3c14f209u);
            if (speed >= 125.0f || envelope > FloatBits(0x3f266666u))
                envelope = FloatBits(0x3f266666u);
        }
    }

    const float aspectScale = input.renderAspect * FloatBits(0x3f100000u); // 0.5625
    const float divisor = aspectScale > 1.0f ? aspectScale : 1.0f;
    const float x = motion.x / divisor;
    const float y = motion.y;
    const float z = motion.z;
    Vector edges;
    switch (input.edgeMode) {
    case MotionEdgeMode::FixDiagonal:
        edges = {-(x + z), -(y + z), -(x - z), -(y - z)};
        break;
    case MotionEdgeMode::RemoveReversal:
        edges = {x + z, y + z, x - z, y - z};
        break;
    default:
        edges = {x - z, y - z, x + z, y + z};
        break;
    }
    // ASI1003D8C6..D8F4: field178*0.0046875 +0.0075, then speed envelope.
    const float scale = (input.treatmentMotion * FloatBits(0x3b99999au) +
                         FloatBits(0x3bf5c290u)) * envelope;
    edges.x *= scale;
    edges.y *= scale;
    edges.z *= scale;
    edges.w *= scale;
    float radial = speed * FloatBits(0x3ca3d70au); // 0.02
    radial = radial < 0.0f ? 0.0f : (radial < 1.0f ? radial : 1.0f);
    return {edges,
        (input.cameraMoverSuppressesBias ? 0.0f : 1.0f) +
            input.treatmentMotion * FloatBits(0x3dcccccdu), // 0.1
        input.treatmentMotion * radial, speed};
}
}  // namespace nfs::render::xbox360
