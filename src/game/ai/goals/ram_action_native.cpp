#if defined(__x86_64__)
#include "game/ai/goals/aiactionram.h"
#include "game/ai/goals/ram_action_interfaces.h"
#include "game/ai/goals/ram_action_services.h"
#include "game/ai/control/performance_limiter.h"
#include "game/ai/steering/flock_steering.h"
#include "game/math/geometry/geometry_kernels.h"
#include "game/math/legacy/rawmath.h"
#include "game/math/legacy/lengthof.h"
#include "core/hash.h"
#include <bit>
#include <cstdint>
#include <cstring>

namespace nfs::math {
Calculation UMath_Normalize(float*);
}
namespace nfs::ai {
namespace {
using namespace ram;
using math::Calculation;
const float zeroVector[3] = {};
unsigned Bits(float value) { return std::bit_cast<unsigned>(value); }
float Float(unsigned value) { return std::bit_cast<float>(value); }
void Copy3(void* destination, const void* source) {
    unsigned words[3];
    std::memcpy(words, source, sizeof words);
    std::memcpy(destination, words, sizeof words);
}
void* Body(void* mover) { return TableOf<MoverTable>(mover).body(mover); }
void* Find(AIActionRam& action, void* registry, RamInterface kind) {
    return action.services->find(action.services->context, registry, kind);
}
const void* Attribute(AIActionRam& action, void* instance, unsigned key) {
    return action.services->attributeOrDefault(action.services->context, instance, key);
}
const float* Velocity(TargetRecord& target) {
    void* const mover = target.mover;
    if (mover == nullptr)
        return zeroVector;
    void* const body = Body(mover);
    return TableOf<BodyTable>(body).velocity(body);
}
template <class Real> Real Root(float square) { return static_cast<Real>(math::SquareRootRaw(square)); }
template <class Real> float ZyxSquare(const float* value) {
    return static_cast<float>((Real(value[2]) * value[2] + Real(value[1]) * value[1]) +
                              Real(value[0]) * value[0]);
}

struct TargetSpeedTable {
    void* unknown00[29];
    WideScalar* maximum;
    Calculation NFS_THISCALL (*rate)(void*, unsigned goalWord);
};

// Original 0x004135F0: preserve each intermediate binary32 publication.
template <class Real> float* Seek(AIActionRam& action, float* const& output, unsigned& detour) {
    void* vehicle = action.vehicle;
    auto* target = static_cast<TargetRecord*>(TableOf<VehicleTable>(vehicle).target(vehicle));
    float base[3], motion[3], own[3], forward[3], right[3];
    Copy3(base, target->position);
    Copy3(motion, Velocity(*target));
    void* body = action.rigidBody;
    Copy3(own, TableOf<BodyTable>(body).position(body));
    void* const mover = target->mover;
    bool moving = false;
    if (mover != nullptr) {
        body = Body(mover);
        moving = !(TableOf<BodyTable>(body).directionSpeed(body) < 1.388889f);
    }
    Copy3(forward, moving ? motion : target->direction);
    math::UMath_Normalize(forward);
    right[0] = forward[2];
    right[1] = 0.0f;
    right[2] = -forward[0];
    math::UMath_Normalize(right);
    void* const offsets = action.seekOffsets;
    float offsetWords[3];
    Copy3(offsetWords, TableOf<OffsetTable>(offsets).offset(offsets));
    float apart[3], offset[3], aim[3];
    for (int axis = 0; axis != 3; ++axis)
        apart[axis] = static_cast<float>(Real(base[axis]) - own[axis]);
    const float alongZ = static_cast<float>(Real(offsetWords[2]) * forward[2]);
    offset[0] = static_cast<float>(Real(right[0]) * offsetWords[0] + Real(offsetWords[2]) * forward[0]);
    offset[1] = static_cast<float>(Real(right[1]) * offsetWords[0] + Real(forward[1]) * offsetWords[2]);
    offset[2] = static_cast<float>(Real(right[2]) * offsetWords[0] + alongZ);
    for (int axis = 0; axis != 3; ++axis)
        aim[axis] = static_cast<float>(Real(apart[axis]) + offset[axis]);
    const float offsetSpan = static_cast<float>(
        Root<Real>(static_cast<float>(Real(offset[0]) * offset[0] + Real(offset[2]) * offset[2])));
    const float apartSpan = static_cast<float>(
        Root<Real>(static_cast<float>(Real(apart[0]) * apart[0] + Real(apart[2]) * apart[2])));
    const float aimSpan =
        static_cast<float>(Root<Real>(static_cast<float>(Real(aim[2]) * aim[2] + Real(aim[0]) * aim[0])));
    const float clearance = static_cast<float>(Real(offsetSpan < apartSpan ? offsetSpan : apartSpan) - 0.2f);
    bool choose = (detour & 0xffu) != 0 && !(clearance <= 0.1f);
    float left[3];
    if (choose) {
        detour = Bits(-apart[2]);
        float roots[2];
        choose = math::geometry::IntersectCircle(-apart[0], Float(detour), offset[0], offset[2], 0.0f, 0.0f,
                                                 clearance, roots + 1, roots);
    }
    if (choose) {
        float arc[3]{Float(detour), 0.0f, apart[0]}, other[3];
        detour = Bits(static_cast<float>(Real(offsetSpan) * 2.1f));
        const Real scale = Real(Float(detour)) / static_cast<Real>(math::LengthOf_410180(arc));
        arc[0] = static_cast<float>(Real(arc[0]) * scale);
        arc[1] = static_cast<float>(Real(arc[1]) * scale);
        const Real arcZ = scale * arc[2];
        left[0] = static_cast<float>(Real(arc[0]) + apart[0]);
        left[1] = static_cast<float>(Real(arc[1]) + apart[1]);
        left[2] = static_cast<float>(arcZ + apart[2]);
        other[0] = static_cast<float>(Real(apart[0]) - arc[0]);
        other[1] = static_cast<float>(Real(apart[1]) - arc[1]);
        other[2] = static_cast<float>(Real(apart[2]) - arcZ);
        const Real leftScale = Real(aimSpan) / static_cast<Real>(math::LengthOf_410180(left));
        for (int axis = 0; axis != 3; ++axis)
            left[axis] = static_cast<float>(Real(left[axis]) * leftScale);
        const Real rightScale = Real(aimSpan) / static_cast<Real>(math::LengthOf_410180(other));
        for (int axis = 0; axis != 3; ++axis)
            other[axis] = static_cast<float>(Real(other[axis]) * rightScale);
        detour = Bits(static_cast<float>(math::geometry::Distance3DRaw(left, aim, true)));
        if (math::geometry::Distance3DRaw(other, aim, true) < Float(detour))
            Copy3(left, other);
    }
    float* const result = output;
    const float* const delta = choose ? left : offset;
    for (int axis = 0; axis != 3; ++axis)
        result[axis] = static_cast<float>(Real(base[axis]) + delta[axis]);
    return result;
}

// 0x00413AB0 retains the point argument cell as its rounded lead scratch.
template <class Real> float* Steering(AIActionRam& action, float* const& output, const float*& point) {
    float position[3], own[3], scratch[3];
    void* body = action.rigidBody;
    Copy3(position, TableOf<BodyTable>(body).position(body));
    body = action.rigidBody;
    TableOf<BodyTable>(body).facing(body, scratch);
    body = action.rigidBody;
    Copy3(own, TableOf<BodyTable>(body).velocity(body));
    void* const vehicle = action.vehicle;
    auto* target = static_cast<TargetRecord*>(TableOf<VehicleTable>(vehicle).target(vehicle));
    float targetVelocity[3];
    Copy3(targetVelocity, Velocity(*target));
    // The unused first root still precedes the point snapshot.
    (void)Root<Real>(
        static_cast<float>((Real(own[1]) * own[1] + Real(own[2]) * own[2]) + Real(own[0]) * own[0]));
    const Real wideSpeed = Root<Real>(static_cast<float>(
        (Real(targetVelocity[1]) * targetVelocity[1] + Real(targetVelocity[2]) * targetVelocity[2]) +
        Real(targetVelocity[0]) * targetVelocity[0]));
    const float speed = static_cast<float>(wideSpeed);
    float aim[3];
    Copy3(aim, point);
    Real aimZ = aim[2];
    if (wideSpeed > 0.01f) {
        const Real dx = Real(point[0]) - position[0];
        const Real dy = Real(point[1]) - position[1];
        const float dz = static_cast<float>(Real(point[2]) - position[2]);
        const Real inverse = Real{1.0f} / speed;
        const Real dot =
            (Real(targetVelocity[1]) * dy + Real(dz) * targetVelocity[2]) + dx * targetVelocity[0];
        const float lead = static_cast<float>(((dot * inverse) * inverse) * 0.7f);
        point = reinterpret_cast<const float*>(static_cast<std::uintptr_t>(Bits(lead)));
        const float ledX = static_cast<float>(Real(lead) * targetVelocity[0] + dx);
        const Real ledY = Real(targetVelocity[1]) * lead + dy;
        const Real ledZ = Real(targetVelocity[2]) * lead + dz;
        aim[0] = static_cast<float>(Real(ledX) + position[0]);
        aim[1] = static_cast<float>(Real(position[1]) + ledY);
        aimZ = Real(position[2]) + ledZ;
    }
    const Real sumX = Real(targetVelocity[0]) + aim[0];
    const Real sumY = Real(targetVelocity[1]) + aim[1];
    const float sumZ = static_cast<float>(Real(targetVelocity[2]) + aimZ);
    float* const result = output;
    result[0] = static_cast<float>(sumX - position[0]);
    result[1] = static_cast<float>(sumY - position[1]);
    result[2] = static_cast<float>(Real(sumZ) - position[2]);
    return result;
}

template <class Real>
void ConstrainPull(AIActionRam& action, float* seek, float* separation, unsigned weight) {
    const float base = static_cast<float>((Real{1.0f} - Float(weight)) * 4.0f);
    const float radius = static_cast<float>(Real(base) + 1.5f);
    void* const vehicle = action.vehicle;
    void* const ring = TableOf<VehicleTable>(vehicle).ring(vehicle);
    auto* const owner = static_cast<RegistryOwner*>(action.speedController);
    void* const capsule = Find(action, owner->registry, RamInterface::Capsule);
    FlockSteering::AccumulateSeparation(separation, capsule, ring, Bits(base), Bits(radius));
    const float dot = static_cast<float>((Real(separation[2]) * seek[2] + Real(seek[1]) * separation[1]) +
                                         Real(separation[0]) * seek[0]);
    const float square = ZyxSquare<Real>(seek);
    const Real backwards = -(Real(dot) / Root<Real>(square));
    Real seekZ = seek[2];
    if (backwards > 0.0001f) {
        const float amount = static_cast<float>((Real{15.277779f} - backwards) * 0.06545454f);
        const Real blend = amount > 0.0f ? amount < 1.0f ? Real(amount) : Real{1.0f} : Real{0.0f};
        const Real length = (Real(separation[2]) * separation[2] + Real(separation[1]) * separation[1]) +
                            Real(separation[0]) * separation[0];
        const Real projection = Real(dot) / length;
        const Real x = Real(separation[0]) * projection;
        const float y = static_cast<float>(Real(separation[1]) * projection);
        const float z = static_cast<float>(Real(separation[2]) * projection);
        const float dx = static_cast<float>(Real(seek[0]) - x);
        const float dy = static_cast<float>(Real(seek[1]) - y);
        const float dz = static_cast<float>(Real(seek[2]) - z);
        const Real scaledX = x * blend;
        seek[1] = static_cast<float>(Real(y) * blend);
        seek[2] = static_cast<float>(Real(z) * blend);
        seek[0] = static_cast<float>(Real(dx) + scaledX);
        seek[1] = static_cast<float>(Real(dy) + seek[1]);
        seekZ = Real(dz) + seek[2];
    }
    seek[0] = static_cast<float>(Real(separation[0]) + seek[0]);
    seek[1] = static_cast<float>(Real(seek[1]) + separation[1]);
    seek[2] = static_cast<float>(Real(separation[2]) + seekZ);
}
} // namespace

float* AIActionRam::GetSeekPosition(float* const& output, unsigned& detour) {
    return math::WithPrecision([&]<class Real>() { return Seek<Real>(*this, output, detour); });
}
float* AIActionRam::UpdateSeek(float* const& output, const float*& point, const unsigned&) {
    return math::WithPrecision([&]<class Real>() { return Steering<Real>(*this, output, point); });
}
unsigned AIActionRam::BrakeAtTarget() {
    void* sink = controls;
    TableOf<ControlsTable>(sink).throttle(sink, 0);
    sink = controls;
    TableOf<ControlsTable>(sink).brake(sink, 0x3f800000u);
    sink = controls;
    TableOf<ControlsTable>(sink).release(sink, 0);
    sink = controls;
    TableOf<ControlsTable>(sink).gear(sink, 0);
    sink = controls;
    TableOf<ControlsTable>(sink).handbrake(sink, 0x3f800000u);
    sink = controls;
    return TableOf<ControlsTable>(sink).steer(sink, 0);
}

// StartRam 4135B0 publishes the physical speed before its first update.
void AIActionRam::InitializeSpeedLimit() {
    void* const probe = vehicle;
    if (TableOf<VehicleTable>(probe).stopGate(probe) <= 0) {
        void* const sink = speedController;
        TableOf<SpeedTable>(sink).limit(sink, 0x41d6930c);
    }
    void* const sink = speedController;
    limitedSpeed = static_cast<float>(TableOf<SpeedTable>(sink).current(sink));
}

// Original entry 0x00427C40, through final speed/destination/control calls.
unsigned AIActionRam::Update(const unsigned& elapsedWord) {
    return math::WithPrecision([&]<class Real>() -> unsigned {
        const unsigned hash = HashString("AIGoalPullOver");
        void* vehicleNow = vehicle;
        const bool pull =
            *static_cast<const unsigned*>(TableOf<VehicleTable>(vehicleNow).goal(vehicleNow)) == hash;
        unsigned pullWord = pull ? 1u : 0u;
        float point[3], steer[3], seek[3], separation[3]{};
        float* output = point;
        GetSeekPosition(output, pullWord);
        output = steer;
        const float* borrowedPoint = point;
        UpdateSeek(output, borrowedPoint, pullWord);
        Copy3(seek, steer);
        unsigned weight = 0;
        if (pull) {
            vehicleNow = vehicle;
            auto* target = static_cast<TargetRecord*>(TableOf<VehicleTable>(vehicleNow).target(vehicleNow));
            auto* mover = static_cast<RegistryOwner*>(target->mover);
            if (mover != nullptr) {
                if (void* found = Find(*this, mover->registry, RamInterface::PullAttributes)) {
                    void* instance = TableOf<PullAttributeTable>(found).instance(found);
                    weight = *static_cast<const unsigned*>(Attribute(*this, instance, 0x594e1492u));
                }
            }
            vehicleNow = vehicle;
            if (TableOf<VehicleTable>(vehicleNow).driver(vehicleNow) != nullptr) {
                vehicleNow = vehicle;
                void* driver = TableOf<VehicleTable>(vehicleNow).driver(vehicleNow);
                if (static_cast<unsigned char>(TableOf<DriverTable>(driver).boosted(driver)) != 0)
                    weight = 0x3f800000u;
            }
            ConstrainPull<Real>(*this, seek, separation, weight);
        }
        float speed = static_cast<float>(Root<Real>(ZyxSquare<Real>(seek)));
        vehicleNow = vehicle;
        void* driver = TableOf<VehicleTable>(vehicleNow).driver(vehicleNow);
        auto* target = static_cast<TargetRecord*>(TableOf<DriverTable>(driver).vehicle(driver));
        auto* mover = static_cast<RegistryOwner*>(target->mover);
        void* held = mover == nullptr ? nullptr : Find(*this, mover->registry, RamInterface::SpeedControl);
        if (held != nullptr) {
            void* controller = speedController;
            const float goal = static_cast<float>(TableOf<SpeedTable>(controller).current(controller));
            vehicleNow = vehicle;
            void* attributes = TableOf<VehicleTable>(vehicleNow).attributes(vehicleNow);
            const void* cell = Attribute(*this, attributes, 0xec57e16bu);
            float gain;
            std::memcpy(&gain, cell, 4);
            vehicleNow = vehicle;
            attributes = TableOf<VehicleTable>(vehicleNow).attributes(vehicleNow);
            cell = Attribute(*this, attributes, 0xcc320329u);
            float rate;
            std::memcpy(&rate, cell, 4);
            vehicleNow = vehicle;
            attributes = TableOf<VehicleTable>(vehicleNow).attributes(vehicleNow);
            const void* collection = static_cast<AttributeView*>(attributes)->collection;
            float ceiling = static_cast<float>(Real(static_cast<const float*>(collection)[2]) * 0.2777778f);
            vehicleNow = vehicle;
            driver = TableOf<VehicleTable>(vehicleNow).driver(vehicleNow);
            if (static_cast<unsigned char>(TableOf<DriverTable>(driver).boosted(driver)) != 0) {
                gain = static_cast<float>(Real(gain) * 1.2f);
                rate = static_cast<float>(Real(rate) * 1.5f);
                ceiling = static_cast<float>(Real(ceiling) * 1.1f);
            }
            const Real maximum = static_cast<Real>(TableOf<TargetSpeedTable>(held).maximum(held)) * gain;
            if (!(Real(ceiling) < maximum))
                ceiling = static_cast<float>(maximum);
            const Real response =
                static_cast<Real>(TableOf<TargetSpeedTable>(held).rate(held, Bits(goal))) * rate;
            const float change = static_cast<float>(response);
            PerformanceLimiter::Update(
                reinterpret_cast<PerformanceLimiter*>(const_cast<float*>(&limitedSpeed)), Bits(goal),
                Bits(ceiling), Bits(change), elapsedWord);
            if (!(Real(speed) < limitedSpeed))
                speed = limitedSpeed;
        }
        if (pull) {
            const Real distance = Root<Real>(ZyxSquare<Real>(steer));
            const Real threshold = (Real{1.0f} - Float(weight)) * 0.05555556f + 0.1388889f;
            if (threshold > distance)
                return BrakeAtTarget();
        }
        vehicleNow = vehicle;
        TableOf<VehicleTable>(vehicleNow).speed(vehicleNow, Bits(speed));
        void* body = rigidBody;
        const float* position = TableOf<BodyTable>(body).position(body);
        vehicleNow = vehicle;
        for (int axis = 0; axis != 3; ++axis)
            seek[axis] = static_cast<float>(Real(seek[axis]) + position[axis]);
        TableOf<VehicleTable>(vehicleNow).destination(vehicleNow, seek);
        vehicleNow = vehicle;
        TableOf<VehicleTable>(vehicleNow).command(vehicleNow, 7);
        void* sink = controls;
        return TableOf<ControlsTable>(sink).steer(sink, 0);
    });
}
} // namespace nfs::ai
#endif
