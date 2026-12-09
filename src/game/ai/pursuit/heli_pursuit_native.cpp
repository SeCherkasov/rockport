#if defined(__x86_64__)
#include "game/ai/pursuit/aiactionhelipursuit.h"
#include "game/ai/pursuit/heli_pursuit_interfaces.h"
#include "game/ai/pursuit/heli_pursuit_services.h"
#include "game/math/legacy/rawmath.h"
#include "game/math/native_transcendentals.h"
#include "game/math/vectors/vector_normalization.h"
#include "game/math/scalar/turn_units.h"
#include "game/sim/random.h"
#include <bit>
#include <cstring>
namespace nfs::math {
Calculation UMath_Normalize(float*);
unsigned RandomBelow(unsigned);
} // namespace nfs::math
namespace nfs::ai {
namespace heli {
struct StraightFrame {
    float goal[3], direction[3], aim[3];
    volatile float dx, dy, dz, distance;
    bool close, atSelf;
    volatile float liftedY;
};
struct SkidFrame {
    float goal[3], facing[3], velocity[3], side[3], aim[3];
    volatile float dx, dy, dz, ahead, spread, across;
};
} // namespace heli
namespace {
using namespace heli;
const float zeroVector[3]{};
constexpr float nearPursuitBand = 20.0f, farPursuitDistance = 300.0f;
void CopyWords(void* destination, const void* source, unsigned count) {
    std::memcpy(destination, source, count * 4u);
}
void StoreWord(void* destination, unsigned offset, unsigned word) {
    std::memcpy(static_cast<unsigned char*>(destination) + offset, &word, 4);
}
unsigned LoadFloatWord(const volatile float& source) {
    return *reinterpret_cast<const volatile unsigned __attribute__((may_alias))*>(&source);
}
template <class Real> void Publish(volatile float& destination, Real value) {
    destination = static_cast<float>(value);
}
template <class Real> bool Below(Real first, float second) { return first < second; }
template <class Real> bool Above(Real first, float second) { return first > second; }
template <class Real> bool AtMost(Real first, float second) { return first <= second; }
bool RootBelow(float squared, float limit) {
    return math::WithPrecision([&]<class Real> { return Real(math::SquareRootRaw(squared)) < limit; });
}
bool RootDistance(float squared, volatile float* distance) {
    return math::WithPrecision([&]<class Real> {
        const Real root = static_cast<Real>(math::SquareRootRaw(squared));
        *distance = static_cast<float>(root);
        return root < 35.0f;
    });
}
void AnnounceBackoff(heli::Speech* speech) {
    const unsigned drawn = math::RandomBelow(2);
    void* const voice = speech->voice;
    TableOf<VoiceTable>(voice).event(voice, drawn == 0 ? 4 : 2);
}
void* NormalizeHeadingAndReadPilot(AIActionHeliPursuit* action, StraightFrame& frame, const float* velocity) {
    CopyWords(frame.direction, velocity, 3);
    math::NormaliseIntoGated(frame.direction, frame.direction);
    return math::WithPrecision([&]<class Real> {
        const Real dx = Real(frame.goal[0]) - action->position[0];
        void* const driver = action->driver;
        const DriverTable& table = TableOf<DriverTable>(driver);
        frame.dx = static_cast<float>(dx);
        frame.dy = static_cast<float>(Real(frame.goal[1]) - action->position[1]);
        frame.dz = static_cast<float>(Real(frame.goal[2]) - action->position[2]);
        return table.pursued(driver);
    });
}
math::Calculation NormalizeFacingReach(AIActionHeliPursuit* action, float* facing) {
    math::NormaliseIntoGated(facing, facing);
    return math::WithPrecision(
        [&]<class Real>() -> math::Calculation { return Real(action->trackedSpeed) * 0.4f; });
}
const float* NormalizeAwayAndReadVelocity(AIActionHeliPursuit* action, StraightFrame& frame) {
    math::WithPrecision([&]<class Real> {
        const Real x = Real(frame.aim[0]) - frame.goal[0];
        frame.aim[1] = 0.0f;
        frame.direction[1] = 0.0f;
        frame.direction[0] = static_cast<float>(x);
        frame.direction[2] = static_cast<float>(Real(frame.aim[2]) - frame.goal[2]);
    });
    const math::Calculation distance = math::UMath_Normalize(frame.direction);
    void* const tracked = action->tracked;
    frame.distance = static_cast<float>(distance);
    return TableOf<TargetTable>(tracked).velocity(tracked);
}
void ReadSkidFacing(AIActionHeliPursuit* action, SkidFrame& frame) {
    math::WithPrecision([&]<class Real> {
        const Real x = Real(frame.goal[0]) - action->position[0];
        void* const tracked = action->tracked;
        const TargetTable& table = TableOf<TargetTable>(tracked);
        frame.dx = static_cast<float>(x);
        frame.dy = static_cast<float>(Real(frame.goal[1]) - action->position[1]);
        frame.dz = static_cast<float>(Real(frame.goal[2]) - action->position[2]);
        table.facing(tracked, frame.facing);
    });
}
void PublishSkidPoint(AIActionHeliPursuit* action, const float* velocity) {
    math::WithPrecision([&]<class Real> {
        const Real x = Real(velocity[0]) + action->position[0];
        void* const camera = action->camera;
        const CameraTable& table = TableOf<CameraTable>(camera);
        Point point{static_cast<float>(x), static_cast<float>(Real(velocity[1]) + action->position[1]),
                    static_cast<float>(Real(velocity[2]) + action->position[2])};
        table.point(camera, point);
    });
}
} // namespace

void AIActionHeliPursuit::StraightLinePursuit() {
    math::WithPrecision([&]<class Real> {
        heli::StraightFrame frame;
        ReadStraightTarget(frame);
        ChooseStraightAim(frame);
        FollowStraightAim(frame);
    });
}

void AIActionHeliPursuit::ReadStraightTarget(heli::StraightFrame& frame) {
    math::WithPrecision([&]<class Real> {
        auto& goal = frame.goal;
        auto& heading = frame.direction;
        auto& dx = frame.dx;
        auto& dy = frame.dy;
        auto& dz = frame.dz;
        auto& distance = frame.distance;
        auto& close = frame.close;
        void* const target = this->target;
        CopyWords(goal, TableOf<TargetTable>(target).position(target), 3);
        void* const mover = this->tracked;
        const float* const velocity = TableOf<TargetTable>(mover).velocity(mover);
        void* const pilot = NormalizeHeadingAndReadPilot(this, frame, velocity);
        close = false;
        // 0x00412812: mask 0x5 `jp` -- close only when strictly below.
        if (TableOf<PursuedTable>(pilot).close(pilot) && Below(this->maneuverTime, -5.0f)) {
            close = true;
        }

        volatile float squared;
        Publish(squared,
                static_cast<Real>(dz) * dz + static_cast<Real>(dx) * dx + static_cast<Real>(dy) * dy);
        const bool near = RootDistance(squared, &distance);
        // 0x00412851 mask 0x5 `jp`, 0x00412866 and 0x0041288D mask 0x41 `jne`,
        // 0x004128AD mask 0x5 `jp`.
        if (near && Above(distance, 5.0f) &&
            Above((static_cast<Real>(heading[2]) * dz + static_cast<Real>(heading[0]) * dx) / distance,
                  0.707f) &&
            this->driver != nullptr && close && Below(dy, 13.0f)) {
            maneuverTime = 8.0f;
            this->mode = 2;
            StoreWord(swing, 0, LoadFloatWord(zeroVector[0]));
            StoreWord(swing, 4, LoadFloatWord(zeroVector[1]));
            StoreWord(swing, 8, LoadFloatWord(zeroVector[2]));

            void* const speech = *services->speech;
            if (speech != nullptr && static_cast<heli::Speech*>(speech)->voice != nullptr) {
                AnnounceBackoff(static_cast<heli::Speech*>(speech));
            }
        }
    });
}

void AIActionHeliPursuit::ChooseStraightAim(heli::StraightFrame& frame) {
    math::WithPrecision([&]<class Real> {
        auto& aim = frame.aim;
        auto& away = frame.direction;
        auto& distance = frame.distance;
        auto& close = frame.close;
        auto& atSelf = frame.atSelf;
        float* const place = position;
        float facing[3];
        void* const facer = this->tracked;
        TableOf<TargetTable>(facer).facing(facer, facing);
        Real reach = NormalizeFacingReach(this, facing) + 30.0f;
        // 0x00412954: mask 0x41 `jne` keeps the reach unless strictly above.
        if (Above(reach, 45.0f)) {
            reach = 45.0f;
        }
        if (close) {
            reach = reach * 0.75f;
        }
        aim[0] = facing[0] * reach + place[0];
        aim[1] = facing[1] * reach + place[1];
        aim[2] = facing[2] * reach + place[2];
        // Read back from memory, rounded, as the original does.
        const volatile float* const aimed = aim;

        Real lift;
        // 0x0041299E mask 0x41 `jne`; 0x004129BB and 0x004129CE mask 0x41 `je`.
        if (Above(this->maneuverTime, 0.0f)) {
            lift = aimed[1] + static_cast<Real>(2.0f);
        } else if (!(Above(distance, 55.0f)) && !(Above(this->maneuverTime, -5.0f))) {
            lift = aimed[1] + static_cast<Real>(6.0f);
        } else {
            lift = aimed[1] + static_cast<Real>(12.0f);
        }
        Publish(frame.liftedY, lift);
        const float* const velocity = NormalizeAwayAndReadVelocity(this, frame);
        Real dot = static_cast<Real>(away[2]) * velocity[2] + static_cast<Real>(away[1]) * velocity[1] +
                   static_cast<Real>(away[0]) * velocity[0];
        // 0x00412A4E: mask 0x5 `jp` -- halved only when strictly below zero.
        if (Below(dot, 0.0f)) {
            dot = dot * 0.5f;
        }

        atSelf = false;
        Real band;
        // 0x00412A69 and 0x00412A80 mask 0x41 `jne`: strictly above.
        if (Above(distance, 15.0f)) {
            band = 30.0f;
            if (Above(distance, farPursuitDistance)) {
                band = 50.0f;
            }
        } else {
            // 0x00412A9B mask 0x41 `jne`: the limit when strictly above.
            band = Above(distance, 3.0f) ? static_cast<Real>(nearPursuitBand) : static_cast<Real>(distance);
            // 0x00412AB8 and 0x00412ACB mask 0x5 `jp`: strictly below.
            if (Below(distance, 5.0f) && Below(this->trackedSpeed, 15.0f)) {
                atSelf = true;
            }
        }
        void* const throttle = this->driver;
        TableOf<DriverTable>(throttle).speed(throttle, static_cast<float>(band + dot));
    });
}

void AIActionHeliPursuit::FollowStraightAim(heli::StraightFrame& frame) {
    math::WithPrecision([&]<class Real> {
        auto& aim = frame.aim;
        auto& atSelf = frame.atSelf;
        float* const place = position;
        // The camera's table is read before the target's velocity is asked.
        const CameraTable* const table = &TableOf<CameraTable>(this->camera);
        void* const tracked = this->tracked;
        const float* const where = TableOf<TargetTable>(tracked).velocity(tracked);
        table->velocity(this->camera, where);
        // Native412AF9 restores the rounded lifted Y only after camera follow.
        StoreWord(aim, 4, LoadFloatWord(frame.liftedY));
        void* const steer = this->driver;
        TableOf<DriverTable>(steer).destination(steer, aim);
        const float* const look = atSelf ? place : aim;
        Point point;
        CopyWords(&point, look, 3);
        void* const camera = this->camera;
        TableOf<CameraTable>(camera).point(camera, point);
        void* const last = this->driver;
        TableOf<DriverTable>(last).command(last, 7);
    });
}

void AIActionHeliPursuit::SkidHitPursuit() {
    math::WithPrecision([&]<class Real> {
        heli::SkidFrame frame;
        ReadSkidTarget(frame);
        ChooseSkidAim(frame);
        FollowSkidAim(frame);
        FinishSkidManeuver(frame);
    });
}

void AIActionHeliPursuit::ReadSkidTarget(heli::SkidFrame& frame) {
    math::WithPrecision([&]<class Real> {
        auto& goal = frame.goal;
        auto& facing = frame.facing;
        auto& velocity = frame.velocity;
        auto& side = frame.side;
        auto& dx = frame.dx;
        auto& dy = frame.dy;
        auto& dz = frame.dz;
        auto& ahead = frame.ahead;
        auto& spread = frame.spread;
        auto& across = frame.across;
        void* const target = this->target;
        CopyWords(goal, TableOf<TargetTable>(target).position(target), 3);
        ReadSkidFacing(this, frame);
        void* const mover = this->tracked;
        CopyWords(velocity, TableOf<TargetTable>(mover).velocity(mover), 3);
        void* const sider = this->tracked;
        TableOf<TargetTable>(sider).side(sider, side);

        ahead = static_cast<Real>(facing[2]) * dz + static_cast<Real>(dx) * facing[0] +
                static_cast<Real>(facing[1]) * dy;
        spread = static_cast<Real>(dz) * dz + static_cast<Real>(dx) * dx + static_cast<Real>(dy) * dy;
        across = static_cast<Real>(side[2]) * dz + static_cast<Real>(side[0]) * dx +
                 static_cast<Real>(side[1]) * dy;
    });
}

void AIActionHeliPursuit::ChooseSkidAim(heli::SkidFrame& frame) {
    math::WithPrecision([&]<class Real> {
        auto& goal = frame.goal;
        auto& velocity = frame.velocity;
        auto& side = frame.side;
        auto& aim = frame.aim;
        auto& dy = frame.dy;
        auto& across = frame.across;
        float* const place = position;
        float* const swing = this->swing;
        const volatile float* const aimed = aim;
        if (this->mode == 2) {
            Real scale = 6.0f;
            // 0x00412C50: mask 0x5 `jp` -- the other scale when strictly below.
            if (Below(across, 0.0f)) {
                scale = -6.0f;
            }
            swing[0] = side[0] * scale;
            swing[1] = side[1] * scale;
            swing[2] = side[2] * scale;
            // Read back from the fields, rounded, as the original does.
            const volatile float* const swung = swing;
            const Real ax = velocity[0] * static_cast<Real>(0.23f) + swung[0];
            Real ay = velocity[1] * static_cast<Real>(0.23f) + swung[1];
            volatile float az = velocity[2] * static_cast<Real>(0.23f) + swung[2];
            ay = ay + 1.8f;
            // 0x00412CC9: mask 0x5 `jp` -- lifted only when strictly below.
            if (Below(dy, 2.0f)) {
                ay = ay + 3.0f;
            }
            aim[0] = ax + place[0];
            aim[1] = ay + place[1];
            aim[2] = az + place[2];
            const Real ez = static_cast<Real>(goal[2]) - aimed[2];
            const Real ex = static_cast<Real>(goal[0]) - aimed[0];
            // 0x00412D2F: mask 0x5 `jp` -- on only when strictly below.
            volatile float squared;
            Publish(squared, ex * ex + ez * ez);
            if (RootBelow(squared, 4.0f)) {
                Real size = across;
                // 0x00412D48: mask 0x5 `jp` skips the negation.
                if (Below(across, 0.0f)) {
                    size = -size;
                }
                // 0x00412D57: mask 0x41 `jne` -- on only when strictly above.
                if (Above(size, 1.9f)) {
                    this->mode = 3;
                    // 0x00412D75: mask 0x5 `jp` -- only when strictly below.
                    if (Below(this->maneuverTime, 2.0f)) {
                        maneuverTime = 2.0f;
                    }
                    void* const speech = *services->speech;
                    if (speech != nullptr) {
                        void* const voice = static_cast<heli::Speech*>(speech)->voice;
                        if (voice != nullptr) {
                            TableOf<VoiceTable>(voice).skid(voice);
                        }
                    }
                }
            }
        } else {
            const Real lead = static_cast<Real>(velocity[0]) * 0.092f;
            const Real rise = static_cast<Real>(velocity[1]) * 0.092f;
            volatile float drop = static_cast<Real>(velocity[2]) * 0.092f;
            volatile float wide = swing[0] * static_cast<Real>(-0.5f) + lead;
            const Real high = swing[1] * static_cast<Real>(-0.5f) + rise;
            const Real deep = swing[2] * static_cast<Real>(-0.5f) + drop;
            aim[0] = wide + place[0];
            aim[1] = high + 0.4f + place[1];
            aim[2] = deep + place[2];
        }
    });
}

void AIActionHeliPursuit::FollowSkidAim(heli::SkidFrame& frame) {
    math::WithPrecision([&]<class Real> {
        auto& velocity = frame.velocity;
        auto& aim = frame.aim;
        PublishSkidPoint(this, velocity);
        void* const throttle = this->driver;
        TableOf<DriverTable>(throttle).speed(throttle, 100.0f);
        void* const tracked = this->tracked;
        float follow[3];
        CopyWords(follow, TableOf<TargetTable>(tracked).velocity(tracked), 3);
        void* const looker = this->camera;
        TableOf<CameraTable>(looker).velocity(looker, follow);
        void* const steer = this->driver;
        TableOf<DriverTable>(steer).destination(steer, aim);
        void* const last = this->driver;
        TableOf<DriverTable>(last).command(last, 7);
    });
}

void AIActionHeliPursuit::FinishSkidManeuver(const heli::SkidFrame& frame) {
    math::WithPrecision([&]<class Real> {
        const auto& goal = frame.goal;
        const auto& ahead = frame.ahead;
        const auto& spread = frame.spread;
        // 0x00412ED4: mask 0x41 `jne`; the limits by mask 0x41 `jne`, the
        // height by mask 0x5 `jp` (strictly lower).
        if (Above(ahead, 0.0f)) {
            if (Above(spread, 1600.0f)) {
                this->maneuverTime = 0.0f;
            }
            if (Below(goal[1], this->position[1])) {
                this->maneuverTime = 0.0f;
            }
        } else if (Above(spread, 144.0f)) {
            this->maneuverTime = 0.0f;
        }
        // 0x00412F17: mask 0x41 `jp` -- cleared at or below zero, ordered.
        if (AtMost(this->maneuverTime, 0.0f)) {
            this->mode = 0;
        }
    });
}

void AIActionHeliPursuit::OnCollision(void* const& eventCell) {
    math::WithPrecision([&]<class Real> {
        if (!(Above(maneuverTime, 0.0f)))
            return;
        auto* const event = static_cast<Collision*>(*reinterpret_cast<void* const volatile*>(&eventCell));
        // SHL29/SAR29 sign-extends the three-bit kind; 5..7 remain negative.
        const int kind = static_cast<int>(event->kind << 29) >> 29;
        if (kind == 3)
            collisionCount = collisionCount + 2u;
        else if (kind == 1 && (IsActiveCollisionParty(event->first) || IsActiveCollisionParty(event->second)))
            collisionCount = collisionCount + 5u;
        if (static_cast<int>(collisionCount) > 20)
            maneuverTime = 0.0f;
    });
}

void AIActionHeliPursuit::RememberPerpPosition() {
    math::WithPrecision([&]<class Real> {
        void* const session = services->session(services->context);
        void* const owner = TableOf<SessionTable>(session).owner(session);
        void* const body = TableOf<OwnerTable>(owner).body(owner);
        unsigned point[3];
        CopyWords(point, TableOf<TargetTable>(body).position(body), 3);
        void* const sink = camera;
        TableOf<CameraTable>(sink).remember(sink, reinterpret_cast<const float*>(point));
        CopyWords(const_cast<float*>(&lastReportedTime), const_cast<const float*>(&elapsed), 1);
        reported = 1;
    });
}

void AIActionHeliPursuit::Update(const float& step) {
    math::WithPrecision([&]<class Real> {
        AdvanceTimers(step);
        CacheTrackedState();
        SelectPursuitMode();
        DispatchPursuit();
    });
}

void AIActionHeliPursuit::AdvanceTimers(const float& step) {
    math::WithPrecision([&]<class Real> {
        const volatile float& actual = step;
        const Real elapsedSum = static_cast<Real>(actual) + elapsed;
        const unsigned counter = collisionCount;
        Publish(elapsed, elapsedSum);
        Publish(maneuverTime, static_cast<Real>(maneuverTime) - actual);
        if (counter != 0)
            collisionCount = counter - 1;
    });
}

void AIActionHeliPursuit::CacheTrackedState() {
    math::WithPrecision([&]<class Real> {
        void* const session = services->session(services->context);
        void* const owner = TableOf<SessionTable>(session).owner(session);
        void* const state = TableOf<OwnerTable>(owner).body(owner);
        tracked = state;
        CopyWords(position, TableOf<TargetTable>(state).position(state), 3);
        void* const cached = tracked;
        Publish(trackedSpeed, TableOf<TargetTable>(cached).speed(cached));
    });
}

void AIActionHeliPursuit::SelectPursuitMode() {
    math::WithPrecision([&]<class Real> {
        void* const source = driver;
        void* const probe = TableOf<DriverTable>(source).pursued(source);
        if (probe != nullptr && TableOf<TargetTable>(probe).searching(probe) == 0) {
            if (mode != 1) {
                SetNextSearchDestination();
                mode = 1;
            }
        } else if (mode == 1)
            mode = 0;
    });
}

void AIActionHeliPursuit::SearchForPerp() {
    math::WithPrecision([&]<class Real> {
        void* const source = target;
        float point[3];
        CopyWords(point, TableOf<TargetTable>(source).position(source), 3);
        const Real alongZ = static_cast<Real>(point[2]) - searchDestination[2];
        const Real alongX = static_cast<Real>(point[0]) - searchDestination[0];
        volatile float squared;
        Publish(squared, alongX * alongX + alongZ * alongZ);
        if (RootBelow(squared, 30.0f))
            SetNextSearchDestination();
        void* face = driver;
        TableOf<DriverTable>(face).speed(face, 70.0f);
        void* const sourceAgain = target;
        unsigned carried[3];
        CopyWords(carried, TableOf<TargetTable>(sourceAgain).velocity(sourceAgain), 3);
        face = camera;
        TableOf<CameraTable>(face).velocity(face, reinterpret_cast<const float*>(carried));
        face = driver;
        TableOf<DriverTable>(face).destination(face, searchDestination);
        Point byValue;
        CopyWords(&byValue, searchDestination, 3);
        face = camera;
        TableOf<CameraTable>(face).point(face, byValue);
        face = driver;
        TableOf<DriverTable>(face).command(face, 7);
    });
}

bool AIActionHeliPursuit::IsActiveCollisionParty(unsigned key) {
    void* const party = services->resolveCollisionParty(services->context, key);
    return party != nullptr && heli::TableOf<heli::CollisionPartyTable>(party).active(party) != 0;
}
void AIActionHeliPursuit::DispatchPursuit() {
    *services->skidActive = 0;
    const unsigned selected = mode;
    if (selected == 0)
        StraightLinePursuit();
    else if (selected == 1)
        SearchForPerp();
    else if (selected == 2 || selected == 3) {
        if (*services->skidDisabled == 0)
            *services->skidActive = 1;
        SkidHitPursuit();
    }
}
void AIActionHeliPursuit::SetNextSearchDestination() {
    void* face = driver;
    void* const chased = heli::TableOf<heli::DriverTable>(face).pursued(face);
    if (chased == nullptr)
        return;
    const float* const place = heli::TableOf<heli::PursuedTable>(chased).position(chased);
    face = driver;
    auto* const holder =
        static_cast<heli::DriverHolder*>(heli::TableOf<heli::DriverTable>(face).holder(face));
    auto* const owner = static_cast<heli::RegistryOwner*>(holder->owner);
    void* const found =
        owner == nullptr ? nullptr : services->pullAttributes(services->context, owner->registry);
    void* const carried = heli::TableOf<heli::ResolvedTable>(found).resolve(found);
    if (carried == nullptr)
        return;
    const void* const collection = static_cast<heli::AttributeInstance*>(carried)->collection;
    unsigned spanBits;
    std::memcpy(&spanBits, static_cast<const unsigned char*>(collection) + 0xc0, 4);
    const int drawn = static_cast<int>(sim::SimulationRandom::Shared().Next());
    const float span = std::bit_cast<float>(spanBits);
    math::WithPrecision([&]<class Real> {
        // FILD32 loads the integer exactly before its first rounded multiply.
        const Real scale = Real(span) * 0.7f;
        const Real product = static_cast<Real>(double(drawn) * double(scale));
        const float reach = static_cast<float>((product * 0.000015258789f) + Real(span) * 0.2f);
        const Real phase = Real(searchPhase) + 0.125f;
        searchPhase = static_cast<float>(phase);
        if (phase >= 1.0f)
            searchPhase = static_cast<float>(phase - 1.0f);
        const Real angle = Real(searchPhase) * math::turnUnits.radiansPerTurn;
        const double cosine = nfs::Cosine(angle), sine = nfs::Sine(angle);
        searchDestination[1] = 0.0f;
        searchDestination[0] = static_cast<float>(Real(cosine * reach) - Real(sine * 0.0f));
        searchDestination[2] = static_cast<float>(Real(cosine * 0.0f) + Real(sine * reach));
        for (unsigned axis = 0; axis < 3; ++axis)
            searchDestination[axis] = static_cast<float>(Real(place[axis]) + searchDestination[axis]);
        void* const sink = camera;
        heli::TableOf<heli::CameraTable>(sink).destination(sink, searchDestination);
        searchDestination[1] = static_cast<float>(Real(searchDestination[1]) + 5.0f);
    });
}
} // namespace nfs::ai
#endif
