#include "game/math/native_exponent.h"
#if defined(__x86_64__)
#include "game/ai/goals/aiactionheadonram.h"
#include "game/ai/goals/head_on_ram_interfaces.h"
#include "game/ai/legacy/getspeedlimit.h"
#include "game/math/geometry/geometry_kernels.h"

#include <bit>
#include <cstdint>
#include <cstring>
#include <cmath>

namespace nfs::math {
Calculation UMath_Normalize(float*);
}

namespace nfs::ai {
namespace headram {
struct SeekFrame {
    TargetRecord* target;
    Point position;
    unsigned velocity[3];
    Point direction, right;
    const float* offset;
};
struct ClosingFrame {
    Point position, axes;
    unsigned scale;
    Point away;
};
struct RamFrame {
    Point steer, seek, unusedSeek;
    TargetRecord* target;
    const float* velocity;
};
} // namespace headram
namespace {
using namespace headram;
const float zeroVector[3]{};
void Copy3(void* destination, const void* source) {
    unsigned words[3];
    std::memcpy(words, source, sizeof words);
    std::memcpy(destination, words, sizeof words);
}
void* Body(void* mover) { return TableOf<MoverTable>(mover).body(mover); }
float* Data(Point& point) { return &point.x; }
template <class Real> double RoundSignificand(double value) {
    if constexpr (sizeof(Real) == sizeof(double))
        return value;
    if (!std::isfinite(value) || value == 0.0)
        return value;
    if (std::fabs(value) >= 0x1p-126 && std::fabs(value) <= 0x1.fffffep127)
        return static_cast<float>(value);
    int exponent;
    const double fraction = ::nfs::math::NativeFrexp(value, &exponent);
    return ::nfs::math::NativeLdexp(double{static_cast<float>(fraction)}, exponent);
}
double RampSum(float first, float second, double half) {
    const unsigned a = std::bit_cast<unsigned>(first), b = std::bit_cast<unsigned>(second);
    const bool nanA = (a & 0x7fffffffu) > 0x7f800000u;
    const bool nanB = (b & 0x7fffffffu) > 0x7f800000u;
    if (!nanA && !nanB)
        return half + double{second};
    // FLD quiets the first operand before FADD reads the second memory word.
    unsigned chosen = nanA ? a | 0x00400000u : b;
    if (nanA && nanB) {
        const unsigned fractionA = chosen & 0x7fffffu, fractionB = b & 0x7fffffu;
        if (fractionB > fractionA)
            chosen = b;
        else if (fractionB == fractionA)
            chosen &= b | 0x7fffffffu;
    }
    return std::bit_cast<float>(chosen | 0x00400000u);
}
} // namespace

// Original 0x0040A560; the negative branch returns the wide ramp, while the
// other branch compares against its explicit binary32 argument publication.
math::Calculation SignedRampWithCaps_40a560(float first, float second) {
    return math::WithPrecision([&]<class Real>() -> math::Calculation {
        const double ramp = RoundSignificand<Real>(RampSum(first, second, double{first} * 0.5));
        if (first < 0.0f)
            return double{4.4703f} > ramp ? double{4.4703f} : ramp;
        const float rounded = static_cast<float>(ramp);
        const double scaled = RoundSignificand<Real>(double{second} * double{1.2f});
        const double cap = double{11.17575f} > scaled ? double{11.17575f} : scaled;
        return cap < rounded ? cap : double{rounded};
    });
}

void AIActionHeadOnRam::SnapshotTargetMotion(headram::SeekFrame& frame) {
    void* const owner = vehicle;
    auto* const target =
        static_cast<headram::TargetRecord*>(headram::TableOf<headram::VehicleTable>(owner).target(owner));
    frame.target = target;
    Copy3(&frame.position, target->position);
    void* const mover = target->mover;
    const float* values = zeroVector;
    if (mover != nullptr) {
        void* const body = Body(mover);
        values = headram::TableOf<headram::BodyTable>(body).velocity(body);
    }
    Copy3(frame.velocity, values);
}
void AIActionHeadOnRam::ChooseDirection(headram::SeekFrame& frame) {
    void* const mover = frame.target->mover;
    bool useVelocity = false;
    if (mover != nullptr) {
        void* const body = Body(mover);
        useVelocity = !(headram::TableOf<headram::BodyTable>(body).directionSpeed(body) < 1.388889f);
    }
    Copy3(&frame.direction, useVelocity ? static_cast<const void*>(frame.velocity)
                                        : static_cast<const void*>(frame.target->direction));
}
void AIActionHeadOnRam::NormalizeBasis(headram::SeekFrame& frame) {
    math::UMath_Normalize(Data(frame.direction));
    frame.right = {frame.direction.z, 0.0f, -frame.direction.x};
    math::UMath_Normalize(Data(frame.right));
    void* const offsets = seekOffsets;
    frame.offset = headram::TableOf<headram::OffsetTable>(offsets).offset(offsets);
}
float* AIActionHeadOnRam::ProjectSeek(headram::SeekFrame& frame, float* const& output) {
    return math::WithPrecision([&]<class Real>() {
        unsigned words[3];
        Copy3(words, frame.offset);
        const float x = std::bit_cast<float>(words[0]);
        const float z = std::bit_cast<float>(words[2]);
        const Real first = Real{frame.right.x} * x + Real{z} * frame.direction.x;
        float* const result = output;
        result[0] = static_cast<float>(first + frame.position.x);
        result[1] =
            static_cast<float>((Real{frame.right.y} * x + Real{frame.direction.y} * z) + frame.position.y);
        result[2] =
            static_cast<float>((Real{frame.right.z} * x + Real{z} * frame.direction.z) + frame.position.z);
        return result;
    });
}
float* AIActionHeadOnRam::GetSeekPosition(float* const& output) {
    headram::SeekFrame frame;
    SnapshotTargetMotion(frame);
    ChooseDirection(frame);
    NormalizeBasis(frame);
    return ProjectSeek(frame, output);
}

void AIActionHeadOnRam::SnapshotRelativeState(headram::ClosingFrame& frame) {
    void* const source = rigidBody;
    const float* const position = headram::TableOf<headram::BodyTable>(source).position(source);
    unsigned words[3];
    Copy3(words, position);
    std::memcpy(&frame.position.x, words, 4);
    void* const again = rigidBody;
    std::memcpy(&frame.position.z, words + 2, 4);
    std::memcpy(&frame.position.y, words + 1, 4);
    float unused[3];
    headram::TableOf<headram::BodyTable>(again).facing(again, unused);
    void* const owner = vehicle;
    auto* const target =
        static_cast<headram::TargetRecord*>(headram::TableOf<headram::VehicleTable>(owner).target(owner));
    Copy3(words, target->direction);
    std::memcpy(&frame.axes.x, words, 4);
    std::memcpy(&frame.axes.z, words + 2, 4);
    void* const mover = target->mover;
    std::memcpy(&frame.axes.y, words + 1, 4);
    frame.scale = 0;
    if (mover != nullptr) {
        void* const body = Body(mover);
        const float scale =
            static_cast<float>(headram::TableOf<headram::BodyTable>(body).directionSpeed(body));
        frame.scale = std::bit_cast<unsigned>(scale);
    }
}
math::Calculation AIActionHeadOnRam::ProjectClosingSpeed(headram::ClosingFrame& frame,
                                                         const float* const& point) {
    return math::WithPrecision([&]<class Real>() -> math::Calculation {
        const float* const heldPoint = point;
        for (unsigned axis = 0; axis != 3; ++axis)
            Data(frame.away)[axis] = static_cast<float>(Real{heldPoint[axis]} - Data(frame.position)[axis]);
        const math::Calculation distance = math::UMath_Normalize(Data(frame.away));
        const Real zy = Real{frame.axes.z} * frame.away.z + Real{frame.axes.y} * frame.away.y;
        const Real dot = zy + Real{frame.away.x} * frame.axes.x;
        const float projected = static_cast<float>(dot * static_cast<Real>(distance));
        return SignedRampWithCaps_40a560(projected, std::bit_cast<float>(frame.scale));
    });
}
math::Calculation AIActionHeadOnRam::MeasureClosingSpeed(const float* const& point) {
    headram::ClosingFrame frame;
    SnapshotRelativeState(frame);
    return ProjectClosingSpeed(frame, point);
}
void AIActionHeadOnRam::UpdateClosingSpeed() {
    void* const probe = vehicle;
    if (!(headram::TableOf<headram::VehicleTable>(probe).stopGate(probe) <= 0.0f))
        return;
    float point[3];
    float* output = point;
    GetSeekPosition(output);
    const float* input = point;
    const math::Calculation distance = MeasureClosingSpeed(input);
    constexpr float cap = std::bit_cast<float>(0x41d6930cu);
    const float speed = cap < distance ? cap : static_cast<float>(distance);
    void* const sink = speedController;
    headram::TableOf<headram::SpeedTable>(sink).limit(sink, speed);
}

unsigned AIActionHeadOnRam::IsReady() {
    if (vehicle == nullptr || seekOffsets == nullptr || part == nullptr || rigidBody == nullptr)
        return 0;
    void* owner = vehicle;
    unsigned reply = headram::TableOf<headram::VehicleTable>(owner).active(owner);
    if (static_cast<unsigned char>(reply) == 0)
        return reply;
    owner = vehicle;
    reply = headram::TableOf<headram::VehicleTable>(owner).enabled(owner);
    if (static_cast<unsigned char>(reply) == 0)
        return reply;
    void* const offsets = seekOffsets;
    reply = headram::TableOf<headram::OffsetTable>(offsets).blocked(offsets);
    return (reply & 0xffffff00u) | (static_cast<unsigned char>(reply) == 0 ? 1u : 0u);
}
unsigned AIActionHeadOnRam::IsClear() {
    void* const owner = vehicle;
    auto* const record =
        static_cast<headram::TargetRecord*>(headram::TableOf<headram::VehicleTable>(owner).target(owner));
    return record->obstructed == 0 ? 1u : 0u;
}

void AIActionHeadOnRam::InitializeRamScratch(headram::RamFrame& frame) {
    frame.steer = {};
    frame.seek = {};
    float* output = Data(frame.unusedSeek);
    GetSeekPosition(output);
}
void AIActionHeadOnRam::ReadRamTarget(headram::RamFrame& frame) {
    void* const owner = vehicle;
    frame.target =
        static_cast<headram::TargetRecord*>(headram::TableOf<headram::VehicleTable>(owner).target(owner));
    void* const mover = frame.target->mover;
    frame.velocity = zeroVector;
    if (mover != nullptr) {
        void* const body = Body(mover);
        frame.velocity = headram::TableOf<headram::BodyTable>(body).velocity(body);
    }
}
void AIActionHeadOnRam::RunRamAndPublishSteer(headram::RamFrame& frame) {
    math::WithPrecision([&]<class Real>() {
        void* const heldBody = rigidBody;
        const float speed =
            static_cast<float>(headram::TableOf<headram::BodyTable>(heldBody).speed(heldBody));
        const float* const position = headram::TableOf<headram::BodyTable>(heldBody).position(heldBody);
        math::geometry::SphereSurfaceRay(Data(frame.seek), position, speed, frame.target->position,
                                         frame.velocity);
        frame.steer.x = static_cast<float>(Real{frame.steer.x} + frame.seek.x);
        void* const heldVehicle = vehicle;
        frame.steer.y = static_cast<float>(Real{frame.seek.y} + frame.steer.y);
        frame.steer.z = static_cast<float>(Real{frame.seek.z} + frame.steer.z);
        headram::TableOf<headram::VehicleTable>(heldVehicle)
            .speed(heldVehicle, std::bit_cast<float>(0x41de38e4u));
        void* const body = rigidBody;
        const float* const newPosition = headram::TableOf<headram::BodyTable>(body).position(body);
        const Real first = Real{frame.steer.x} + newPosition[0];
        void* const destination = vehicle;
        frame.steer.x = static_cast<float>(first);
        frame.steer.y = static_cast<float>(Real{frame.steer.y} + newPosition[1]);
        frame.steer.z = static_cast<float>(Real{frame.steer.z} + newPosition[2]);
        headram::TableOf<headram::VehicleTable>(destination).destination(destination, Data(frame.steer));
    });
}
unsigned AIActionHeadOnRam::Drive() {
    void* const owner = vehicle;
    return headram::TableOf<headram::VehicleTable>(owner).command(owner, 7);
}
unsigned AIActionHeadOnRam::UpdateRam() {
    headram::RamFrame frame;
    InitializeRamScratch(frame);
    ReadRamTarget(frame);
    RunRamAndPublishSteer(frame);
    return Drive();
}
} // namespace nfs::ai
#endif
