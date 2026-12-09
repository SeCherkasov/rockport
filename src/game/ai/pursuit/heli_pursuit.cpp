#if !defined(__x86_64__)
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/early_shared_numeric_operands.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/audio/speech/current_sound_ai.h"
#include "game/math/scalar/turn_units.h"
#include "game/sim/interface_index_storage.h"
#include "game/math/vectors/vector_constants.h"
#include "game/memory/pools/fast_memory.h"
#include "game/ai/pursuit/aiactionhelipursuit.h"
#include "game/ai/pursuit/heli_pursuit_interfaces.h"
#include "game/ai/goals/aiaction.h"
#include "game/stl/algorithms/sortedmap.h"
#include "game/math/legacy/rawmath.h"
#include "game/sim/random.h"
#include "game/sim/physics/collision_events.h"
#include "game/memory/legacy/memory.h"
#include "platform/runtime_cleanup.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/x87.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/runtime/original_data/objects.h"

namespace nfs::math { long double UMath_Normalize(float*); unsigned RandomBelow(unsigned); }
namespace nfs::ai {
namespace heli {
struct StraightFrame {
    // Native reuses the normalized heading scratch for the later away vector.
    float goal[3], direction[3], aim[3];
    volatile float dx, dy, dz, distance;
    bool close, atSelf;
    volatile float liftedY;
};
struct SkidFrame {
    float goal[3], facing[3], velocity[3], side[3], aim[3];
    volatile float dx, dy, dz, ahead, spread, across;
};
}
namespace {
constexpr float nearPursuitBand = 20.0f;

constexpr float farPursuitDistance = 300.0f;

using namespace heli;
template<class T> T& At(void* object, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(object) + offset);
}
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
bool RootBelow(float squared, const volatile float* limit);
bool RootDistance(float squared, volatile float* distance);
void AnnounceBackoff(void* speech);
void PublishSkidPoint(AIActionHeliPursuit*, const float*);
void* NormalizeHeadingAndReadPilot(AIActionHeliPursuit*, heli::StraightFrame&, const float*);
long double NormalizeFacingReach(AIActionHeliPursuit*, float*);
const float* NormalizeAwayAndReadVelocity(AIActionHeliPursuit*, heli::StraightFrame&);
void ReadSkidFacing(AIActionHeliPursuit*, heli::SkidFrame&);
void Publish(volatile float& destination, long double value) {
    asm volatile("fstps %0" : "=m"(destination) : "t"(value) : "st", "memory");
}
unsigned LoadFloatWord(const volatile float& source) {
    unsigned word;
    asm volatile("movl %1,%0" : "=r"(word) : "m"(source) : "memory");
    return word;
}
// Original predicates consume FCOMP status, including unordered values.
inline bool Below(long double value, const volatile float& limit) {
    unsigned char result;
    asm volatile("fcomps %[limit]\n\tfnstsw %%ax\n\ttestb $5,%%ah\n\tsetnp %[result]"
        : [result] "=qm"(result) : "t"(value), [limit] "m"(limit) : "eax", "st", "cc");
    return result != 0;
}
inline bool Above(long double value, const volatile float& limit) {
    unsigned char result;
    asm volatile("fcomps %[limit]\n\tfnstsw %%ax\n\ttestb $0x41,%%ah\n\tsete %[result]"
        : [result] "=qm"(result) : "t"(value), [limit] "m"(limit) : "eax", "st", "cc");
    return result != 0;
}
inline bool AtMost(long double value, const volatile float& limit) {
    unsigned char result;
    asm volatile("fcomps %[limit]\n\tfnstsw %%ax\n\ttestb $0x41,%%ah\n\tsetnp %[result]"
        : [result] "=qm"(result) : "t"(value), [limit] "m"(limit) : "eax", "st", "cc");
    return result != 0;
}
void* Session() {
    void* session = nullptr;
    if (Global<unsigned>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerCountOffset)) != 0)
        session = *static_cast<void**>(Global<void*>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerWordsOffset)));
    return Opaque(session);
}
}

void AIActionHeliPursuit::StraightLinePursuit() {
    heli::StraightFrame frame;
    ReadStraightTarget(frame);
    ChooseStraightAim(frame);
    FollowStraightAim(frame);
}

void AIActionHeliPursuit::ReadStraightTarget(heli::StraightFrame& frame) {
    auto& goal = frame.goal;
    auto& heading = frame.direction;
    auto& dx = frame.dx;
    auto& dy = frame.dy;
    auto& dz = frame.dz;
    auto& distance = frame.distance;
    auto& close = frame.close;
    void* const target = this->target;
    ::nfs::CopyWords(goal, TableOf<TargetTable>(target).position(target), 3);
    void* const mover = this->tracked;
    const float* const velocity = TableOf<TargetTable>(mover).velocity(mover);
    void* const pilot = NormalizeHeadingAndReadPilot(this, frame, velocity);
    close = false;
    // 0x00412812: mask 0x5 `jp` -- close only when strictly below.
    if (TableOf<PursuedTable>(pilot).close(pilot) &&
        Below(this->maneuverTime, NFS_OBJ(earlySharedFloatNegativeFive))) {
        close = true;
    }

    volatile float squared;
    Publish(squared, static_cast<long double>(dz) * dz + static_cast<long double>(dx) * dx +
        static_cast<long double>(dy) * dy);
    const bool near = RootDistance(squared, &distance);
    // 0x00412851 mask 0x5 `jp`, 0x00412866 and 0x0041288D mask 0x41 `jne`,
    // 0x004128AD mask 0x5 `jp`.
    if (near &&
        Above(distance, NFS_OBJ(earlySharedFloatFive)) &&
        Above((static_cast<long double>(heading[2]) * dz +
         static_cast<long double>(heading[0]) * dx) / distance, NFS_OBJ(sharedFloat0p707)) &&
        this->driver != nullptr && close &&
        Below(dy, NFS_OBJ(rdata_00890648))) {
        ::nfs::StoreWord(this, 0x64, 0x41000000u);
        this->mode = 2;
        StoreWord(swing, 0, LoadFloatWord(::nfs::math::vectorConstants.zeroVector[0]));
        StoreWord(swing, 4, LoadFloatWord(::nfs::math::vectorConstants.zeroVector[1]));
        StoreWord(swing, 8, LoadFloatWord(::nfs::math::vectorConstants.zeroVector[2]));
        asm volatile("" : : : "memory");
        void* const speech = Global<void*>(NFS_ADDR(::nfs::audio::CurrentSoundAI()));
        if (speech != nullptr && At<void*>(speech, 0xe0) != nullptr) {
            AnnounceBackoff(speech);
        }
    }
}

void AIActionHeliPursuit::ChooseStraightAim(heli::StraightFrame& frame) {
    auto& aim = frame.aim;
    auto& away = frame.direction;
    auto& distance = frame.distance;
    auto& close = frame.close;
    auto& atSelf = frame.atSelf;
    float* const place = position;
    float facing[3];
    void* const facer = this->tracked;
    TableOf<TargetTable>(facer).facing(facer, facing);
    long double reach = NormalizeFacingReach(this, facing) + NFS_OBJ(rdata_00890614, .field_00);
    // 0x00412954: mask 0x41 `jne` keeps the reach unless strictly above.
    if (Above(reach, NFS_OBJ(rdata_00890658, .field_00))) {
        reach = NFS_OBJ(rdata_00890658, .field_00);
    }
    if (close) {
        reach = reach * NFS_OBJ(sharedFloatThreeQuarters);
    }
    aim[0] = facing[0] * reach + place[0];
    aim[1] = facing[1] * reach + place[1];
    aim[2] = facing[2] * reach + place[2];
    // Read back from memory, rounded, as the original does.
    const volatile float* const aimed = aim;

    long double lift;
    // 0x0041299E mask 0x41 `jne`; 0x004129BB and 0x004129CE mask 0x41 `je`.
    if (Above(this->maneuverTime, NFS_OBJ(sharedFloatZero))) {
        lift = aimed[1] + static_cast<long double>(NFS_OBJ(earlySharedFloatTwo));
    } else if (!(Above(distance, NFS_OBJ(sharedFloat55))) &&
               !(Above(this->maneuverTime, NFS_OBJ(earlySharedFloatNegativeFive)))) {
        lift = aimed[1] + static_cast<long double>(NFS_OBJ(sharedFloat6));
    } else {
        lift = aimed[1] + static_cast<long double>(NFS_OBJ(sharedFloat12));
    }
    Publish(frame.liftedY, lift);
    const float* const velocity = NormalizeAwayAndReadVelocity(this, frame);
    long double dot = static_cast<long double>(away[2]) * velocity[2] +
                      static_cast<long double>(away[1]) * velocity[1] +
                      static_cast<long double>(away[0]) * velocity[0];
    // 0x00412A4E: mask 0x5 `jp` -- halved only when strictly below zero.
    if (Below(dot, NFS_OBJ(sharedFloatZero))) {
        dot = dot * NFS_OBJ(earlySharedFloatHalf, .half);
    }

    atSelf = false;
    long double band;
    // 0x00412A69 and 0x00412A80 mask 0x41 `jne`: strictly above.
    if (Above(distance, NFS_OBJ(earlySharedFloatFifteen))) {
        band = NFS_OBJ(rdata_00890614, .field_00);
        if (Above(distance, farPursuitDistance)) {
            band = NFS_OBJ(earlySharedFloatFifty);
        }
    } else {
        // 0x00412A9B mask 0x41 `jne`: the limit when strictly above.
        band = Above(distance, NFS_OBJ(rdata_00890604, .field_00))
                   ? static_cast<long double>(nearPursuitBand)
                   : static_cast<long double>(distance);
        // 0x00412AB8 and 0x00412ACB mask 0x5 `jp`: strictly below.
        if (Below(distance, NFS_OBJ(earlySharedFloatFive)) &&
            Below(this->trackedSpeed, NFS_OBJ(earlySharedFloatFifteen))) {
            atSelf = true;
        }
    }
    void* const throttle = this->driver;
    TableOf<DriverTable>(throttle).speed(throttle,
                                        static_cast<float>(band + dot));
}

void AIActionHeliPursuit::FollowStraightAim(heli::StraightFrame& frame) {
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
    ::nfs::CopyWords(&point, look, 3);
    void* const camera = this->camera;
    TableOf<CameraTable>(camera).point(camera, point);
    void* const last = this->driver;
    TableOf<DriverTable>(last).command(last, 7);
}

void AIActionHeliPursuit::SkidHitPursuit() {
    heli::SkidFrame frame;
    ReadSkidTarget(frame);
    ChooseSkidAim(frame);
    FollowSkidAim(frame);
    FinishSkidManeuver(frame);
}

void AIActionHeliPursuit::ReadSkidTarget(heli::SkidFrame& frame) {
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
    ::nfs::CopyWords(goal, TableOf<TargetTable>(target).position(target), 3);
    ReadSkidFacing(this, frame);
    void* const mover = this->tracked;
    ::nfs::CopyWords(velocity, TableOf<TargetTable>(mover).velocity(mover), 3);
    void* const sider = this->tracked;
    TableOf<TargetTable>(sider).side(sider, side);

    ahead = static_cast<long double>(facing[2]) * dz +
                           static_cast<long double>(dx) * facing[0] +
                           static_cast<long double>(facing[1]) * dy;
    spread = static_cast<long double>(dz) * dz +
                            static_cast<long double>(dx) * dx +
                            static_cast<long double>(dy) * dy;
    across = static_cast<long double>(side[2]) * dz +
                            static_cast<long double>(side[0]) * dx +
                            static_cast<long double>(side[1]) * dy;
}

void AIActionHeliPursuit::ChooseSkidAim(heli::SkidFrame& frame) {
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
        long double scale = NFS_OBJ(sharedFloat6);
        // 0x00412C50: mask 0x5 `jp` -- the other scale when strictly below.
        if (Below(across, NFS_OBJ(sharedFloatZero))) {
            scale = NFS_OBJ(sharedFloatNegative6);
        }
        swing[0] = side[0] * scale;
        swing[1] = side[1] * scale;
        swing[2] = side[2] * scale;
        // Read back from the fields, rounded, as the original does.
        const volatile float* const swung = swing;
        const long double ax = velocity[0] * static_cast<long double>(
                                                 NFS_OBJ(rdata_0089064C, .field_00)) +
                               swung[0];
        long double ay = velocity[1] * static_cast<long double>(
                                           NFS_OBJ(rdata_0089064C, .field_00)) +
                         swung[1];
        volatile float az = velocity[2] * static_cast<long double>(
                                              NFS_OBJ(rdata_0089064C, .field_00)) +
                            swung[2];
        ay = ay + NFS_OBJ(rdata_00891074);
        // 0x00412CC9: mask 0x5 `jp` -- lifted only when strictly below.
        if (Below(dy, NFS_OBJ(earlySharedFloatTwo))) {
            ay = ay + NFS_OBJ(rdata_00890604, .field_00);
        }
        aim[0] = ax + place[0];
        aim[1] = ay + place[1];
        aim[2] = az + place[2];
        const long double ez = static_cast<long double>(goal[2]) - aimed[2];
        const long double ex = static_cast<long double>(goal[0]) - aimed[0];
        // 0x00412D2F: mask 0x5 `jp` -- on only when strictly below.
        volatile float squared;
        Publish(squared, ex * ex + ez * ez);
        if (RootBelow(squared, &NFS_OBJ(earlySharedFloatFour, .four))) {
            long double size = across;
            // 0x00412D48: mask 0x5 `jp` skips the negation.
            if (Below(across, NFS_OBJ(sharedFloatZero))) {
                size = -size;
            }
            // 0x00412D57: mask 0x41 `jne` -- on only when strictly above.
            if (Above(size, NFS_OBJ(rdata_00891070))) {
                this->mode = 3;
                // 0x00412D75: mask 0x5 `jp` -- only when strictly below.
                if (Below(this->maneuverTime, NFS_OBJ(earlySharedFloatTwo))) {
                    ::nfs::StoreWord(this, 0x64, 0x40000000u);
                }
                void* const speech = Global<void*>(NFS_ADDR(::nfs::audio::CurrentSoundAI()));
                if (speech != nullptr) {
                    void* const voice = At<void*>(speech, 0xe0);
                    if (voice != nullptr) {
                        TableOf<VoiceTable>(voice).skid(voice);
                    }
                }
            }
        }
    } else {
        const long double lead = static_cast<long double>(velocity[0]) *
                                 NFS_OBJ(rdata_0089106C);
        const long double rise = static_cast<long double>(velocity[1]) *
                                 NFS_OBJ(rdata_0089106C);
        volatile float drop = static_cast<long double>(velocity[2]) *
                              NFS_OBJ(rdata_0089106C);
        volatile float wide = swing[0] * static_cast<long double>(
                                             NFS_OBJ(sharedFloatNegativeHalf)) +
                              lead;
        const long double high = swing[1] * static_cast<long double>(
                                                NFS_OBJ(sharedFloatNegativeHalf)) +
                                 rise;
        const long double deep = swing[2] * static_cast<long double>(
                                                NFS_OBJ(sharedFloatNegativeHalf)) +
                                 drop;
        aim[0] = wide + place[0];
        aim[1] = high + NFS_OBJ(sharedFloat0p4) + place[1];
        aim[2] = deep + place[2];
    }
}

void AIActionHeliPursuit::FollowSkidAim(heli::SkidFrame& frame) {
    auto& velocity = frame.velocity;
    auto& aim = frame.aim;
    PublishSkidPoint(this, velocity);
    void* const throttle = this->driver;
    TableOf<DriverTable>(throttle).speed(throttle, 100.0f);
    void* const tracked = this->tracked;
    float follow[3];
    ::nfs::CopyWords(follow, TableOf<TargetTable>(tracked).velocity(tracked), 3);
    void* const looker = this->camera;
    TableOf<CameraTable>(looker).velocity(looker, follow);
    void* const steer = this->driver;
    TableOf<DriverTable>(steer).destination(steer, aim);
    void* const last = this->driver;
    TableOf<DriverTable>(last).command(last, 7);
}

void AIActionHeliPursuit::FinishSkidManeuver(const heli::SkidFrame& frame) {
    const auto& goal = frame.goal; const auto& ahead = frame.ahead; const auto& spread = frame.spread;
    // 0x00412ED4: mask 0x41 `jne`; the limits by mask 0x41 `jne`, the
    // height by mask 0x5 `jp` (strictly lower).
    if (Above(ahead, NFS_OBJ(sharedFloatZero))) {
        if (Above(spread, NFS_OBJ(sharedFloat1600))) {
            this->maneuverTime = 0.0f;
        }
        if (Below(goal[1], this->position[1])) {
            this->maneuverTime = 0.0f;
        }
    } else if (Above(spread, NFS_OBJ(sharedFloat144))) {
        this->maneuverTime = 0.0f;
    }
    // 0x00412F17: mask 0x41 `jp` -- cleared at or below zero, ordered.
    if (AtMost(this->maneuverTime, NFS_OBJ(sharedFloatZero))) {
        this->mode = 0;
    }
}

namespace {
struct Lifecycle { AIActionHeliPursuit* action; void* const* owner; unsigned priority; volatile int credit; };
void UnwindBase(void* payload) {
    auto& state = *static_cast<Lifecycle*>(payload);
    if (state.credit == 0) {
        state.credit = -1;
        state.action->ReleaseBase();
    }
}
// Native420F9F..420FA9 establishes all three AddListener words before
// publishing target54. The cdecl packet remains live until ADD12.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void RegisterTarget(AIActionHeliPursuit* action, void* body) {
    asm volatile("pushl %[name]\n\tpushl %%edi\n\tleal 72(%%esi),%%eax\n\tpushl %%eax\n\t"
                 "movl %%edi,84(%%esi)\n\tcall %P[listen]\n\taddl $12,%%esp"
        : : "S"(action), "D"(body), [name] "i"(NFS_AT(helicopterPursuitActionConstants, 4)),
            [listen] "i"(&sim::CollisionEvents::AddListenerEntry)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}
void ConstructHeli(void* payload) {
    auto& state = *static_cast<Lifecycle*>(payload);
    AIAction::Initialize(state.action, reinterpret_cast<const unsigned*>(state.owner), state.priority);
    state.action->InitializeLayout();
    state.credit = 0;  // Native420F4C: one base credit, including AddListener.
    state.action->BindOwner(state.owner);
    state.credit = -1;
}
void DestroyHeli(void* payload) {
    auto& state = *static_cast<Lifecycle*>(payload);
    auto* action = state.action;
    action->table = NFS_AT(rdata_0089134C, 0xc);
    action->secondaryTable = NFS_AT(rdata_0089134C, 4);
    action->listenerTable = NFS_AT(rdata_0089134C);
    state.credit = 0;  // Native421074..421086, base survives listener release.
    CodeAt<void(void*)>(0x006f8180)(reinterpret_cast<unsigned char*>(action) + 0x48);
    state.credit = -1;
    action->ReleaseBase();
}
}
AIActionHeliPursuit* AIActionHeliPursuit::Construct(void* storage, void* const* owner, unsigned priority) {
    Lifecycle state{static_cast<AIActionHeliPursuit*>(storage), owner, priority, -1};
    platform::RunWithRuntimeCleanup(ConstructHeli, UnwindBase, &state);
    return state.action;
}
void AIActionHeliPursuit::InitializeLayout() {
    listenerTable = NFS_AT(sharedBaseCollisionListenerTable);
    table = NFS_AT(rdata_0089134C, 0xc);
    secondaryTable = NFS_AT(rdata_0089134C, 4);
    listenerTable = NFS_AT(rdata_0089134C);
    StoreWord(this, 0x60, 0); StoreWord(this, 0x64, 0); StoreWord(this, 0x68, 0);
    reported = 0;
    StoreWord(this, 0x70, 0);
    CopyWords(searchDestination, ::nfs::math::vectorConstants.zeroVector, 3);
    collisionCount = 0;
    StoreWord(this, 0xa0, 0);
    mode = 0;
}
void AIActionHeliPursuit::BindOwner(void* const* record) {
    auto holder = [&]() { return *reinterpret_cast<void* const volatile*>(record); };
    driver = stl::SortedFindValue8(At<void*>(holder(), 4), CodeAddress(0x00403700));
    rigidBody = stl::SortedFindValue8(At<void*>(holder(), 4), CodeAddress(0x004038e0));
    vehicle = stl::SortedFindValue8(At<void*>(holder(), 4), CodeAddress(0x004040e0));
    camera = stl::SortedFindValue8(At<void*>(holder(), 4), CodeAddress(0x00404060));
    void* const owner = holder();
    void* const body = TableOf<OwnerTable>(owner).body(owner);
    RegisterTarget(this, body);
}
void AIActionHeliPursuit::Destroy() {
    Lifecycle state{this, nullptr, 0, -1};
    platform::RunWithRuntimeCleanup(DestroyHeli, UnwindBase, &state);
}
void AIActionHeliPursuit::ReleaseBase() {
    reinterpret_cast<AIAction*>(this)->Destroy();
}

bool AIActionHeliPursuit::IsActiveCollisionParty(unsigned key) {
    using Lookup = void*(void*);
    void* const party = CodeAt<Lookup>(0x0041ad40)(reinterpret_cast<void*>(key));
    return party != nullptr && TableOf<CollisionPartyTable>(party).active(party) != 0;
}
void AIActionHeliPursuit::OnCollision(void* const& eventCell) {
    if (!(Above(maneuverTime, NFS_OBJ(sharedFloatZero)))) return;
    auto* const event = static_cast<Collision*>(*reinterpret_cast<void* const volatile*>(&eventCell));
    // SHL29/SAR29 sign-extends the three-bit kind; 5..7 remain negative.
    const int kind = static_cast<int>(event->kind << 29) >> 29;
    if (kind == 3) collisionCount = collisionCount + 2u;
    else if (kind == 1 && (IsActiveCollisionParty(event->first) || IsActiveCollisionParty(event->second)))
        collisionCount = collisionCount + 5u;
    if (static_cast<int>(collisionCount) > 20) StoreWord(this, 0x64, 0);
}
void AIActionHeliPursuit::RememberPerpPosition() {
    void* const session = Session();
    void* const owner = TableOf<SessionTable>(session).owner(session);
    void* const body = TableOf<OwnerTable>(owner).body(owner);
    unsigned point[3];
    CopyWords(point, TableOf<TargetTable>(body).position(body), 3);
    void* const sink = camera;
    TableOf<CameraTable>(sink).remember(sink, reinterpret_cast<const float*>(point));
    StoreWord(this, 0x68, LoadFloatWord(elapsed));
    reported = 1;
}
void AIActionHeliPursuit::Update(const float& step) {
    AdvanceTimers(step);
    CacheTrackedState();
    SelectPursuitMode();
    DispatchPursuit();
}
void AIActionHeliPursuit::AdvanceTimers(const float& step) {
    const volatile float& actual = step;
    const long double elapsedSum = static_cast<long double>(actual) + elapsed;
    const unsigned counter = collisionCount;
    Publish(elapsed, elapsedSum);
    Publish(maneuverTime, static_cast<long double>(maneuverTime) - actual);
    if (counter != 0) collisionCount = counter - 1;
}
void AIActionHeliPursuit::CacheTrackedState() {
    void* const session = Session();
    void* const owner = TableOf<SessionTable>(session).owner(session);
    void* const state = TableOf<OwnerTable>(owner).body(owner);
    tracked = state;
    CopyWords(position, TableOf<TargetTable>(state).position(state), 3);
    void* const cached = tracked;
    Publish(trackedSpeed, TableOf<TargetTable>(cached).speed(cached));
}
void AIActionHeliPursuit::SelectPursuitMode() {
    void* const source = driver;
    void* const probe = TableOf<DriverTable>(source).pursued(source);
    if (probe != nullptr && TableOf<TargetTable>(probe).searching(probe) == 0) {
        if (mode != 1) { SetNextSearchDestination(); mode = 1; }
    } else if (mode == 1) mode = 0;
}
void AIActionHeliPursuit::DispatchPursuit() {
    NFS_OBJ(data_0090D621, .field_00) = 0;
    const unsigned selected = mode;
    if (selected == 0) StraightLinePursuit();
    else if (selected == 1) SearchForPerp();
    else if (selected == 2 || selected == 3) {
        if (Global<unsigned char>(NFS_AT(data_008EB1F4)) == 0)
            NFS_OBJ(data_0090D621, .field_00) = 1;
        SkidHitPursuit();
    }
}

namespace {
// These offsets describe only our typed operation frames, never a copied
// native frame. Direction is deliberately reused, and liftedY is restored at
// the original later stage after the camera's follow callback.
static_assert(offsetof(StraightFrame, direction) == 12);
static_assert(offsetof(StraightFrame, aim) == 24);
static_assert(offsetof(StraightFrame, dx) == 36);
static_assert(offsetof(StraightFrame, dy) == 40);
static_assert(offsetof(StraightFrame, dz) == 44);
static_assert(offsetof(StraightFrame, distance) == 48);
static_assert(offsetof(StraightFrame, liftedY) == 56);
static_assert(offsetof(SkidFrame, facing) == 12);
static_assert(offsetof(SkidFrame, dx) == 60);
static_assert(offsetof(SkidFrame, dy) == 64);
static_assert(offsetof(SkidFrame, dz) == 68);

// Native4127B4..4127DA: source/destination pointers precede raw heading Z,
// and stay pending through normalized heading plus the first offset FSTP.
// Driver/table are captured before that FSTP and retained through dy/dz.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void* NormalizeHeadingAndReadPilot(AIActionHeliPursuit* action, StraightFrame& frame, const float* velocity) {
    void* pilot;
    asm volatile("movl (%%ebx),%%eax\n\tmovl 4(%%ebx),%%ecx\n\tmovl 8(%%ebx),%%edx\n\t"
                 "movl %%eax,12(%%edi)\n\tleal 12(%%edi),%%eax\n\tmovl %%ecx,16(%%edi)\n\t"
                 "pushl %%eax\n\tpushl %%eax\n\tmovl %%edx,20(%%edi)\n\tcall %P[normalize]\n\t"
                 "flds (%%edi)\n\tfsubs 132(%%esi)\n\tmovl 76(%%esi),%%ecx\n\tmovl (%%ecx),%%eax\n\t"
                 "fstps 36(%%edi)\n\taddl $8,%%esp\n\t"
                 "flds 4(%%edi)\n\tfsubs 136(%%esi)\n\tfstps 40(%%edi)\n\t"
                 "flds 8(%%edi)\n\tfsubs 140(%%esi)\n\tfstps 44(%%edi)\n\t"
                 "call *160(%%eax)\n\tmovl %%eax,%[pilot]"
        : [pilot] "=m"(pilot)
        : "S"(action), "D"(&frame), "b"(velocity), [normalize] "i"(&math::NormaliseIntoGated)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return pilot;
}
// Native41292E..412946: two pointers remain pending through the live wide
// speed product. Addition/clamping continues on wide ST0 after cleanup.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
long double NormalizeFacingReach(AIActionHeliPursuit* action, float* facing) {
    long double product;
    asm volatile("pushl %%edi\n\tpushl %%edi\n\tcall %P[normalize]\n\t"
                 "flds 160(%%esi)\n\tfmuls %[scale]\n\taddl $8,%%esp"
        : "=t"(product)
        : "S"(action), "D"(facing), [normalize] "i"(&math::NormaliseIntoGated),
          [scale] "m"(NFS_OBJ(sharedFloat0p4))
        : "eax", "ecx", "edx", "cc", "memory", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return product;
}
// Native4129F2..412A28: away pointer precedes zeroing aimY and both away
// publications. Its packet spans the distance FSTP and fresh tracked/table
// capture; velocity is called only after this same packet is removed.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
const float* NormalizeAwayAndReadVelocity(AIActionHeliPursuit* action, StraightFrame& frame) {
    const float* velocity;
    asm volatile("leal 12(%%edi),%%edx\n\tflds 24(%%edi)\n\tpushl %%edx\n\tfsubs (%%edi)\n\t"
                 "movl $0,28(%%edi)\n\tmovl $0,16(%%edi)\n\tfstps 12(%%edi)\n\t"
                 "flds 32(%%edi)\n\tfsubs 8(%%edi)\n\tfstps 20(%%edi)\n\tcall %P[normalize]\n\t"
                 "movl 128(%%esi),%%ecx\n\tfstps 48(%%edi)\n\tmovl (%%ecx),%%eax\n\t"
                 "addl $4,%%esp\n\tcall *36(%%eax)\n\tmovl %%eax,%[velocity]"
        : [velocity] "=m"(velocity)
        : "S"(action), "D"(&frame), [normalize] "i"(&math::UMath_Normalize)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return velocity;
}
// Native412B88..412B9B retains the facing pointer through dy/dz stores,
// using the tracked receiver/table captured before the first offset FSTP.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void ReadSkidFacing(AIActionHeliPursuit* action, SkidFrame& frame) {
    asm volatile("flds (%%edi)\n\tfsubs 132(%%esi)\n\tmovl 128(%%esi),%%ecx\n\t"
                 "movl (%%ecx),%%edx\n\tfstps 60(%%edi)\n\t"
                 "flds 4(%%edi)\n\tleal 12(%%edi),%%eax\n\tfsubs 136(%%esi)\n\tpushl %%eax\n\t"
                 "fstps 64(%%edi)\n\tflds 8(%%edi)\n\tfsubs 140(%%esi)\n\tfstps 68(%%edi)\n\t"
                 "call *52(%%edx)"
        : : "S"(action), "D"(&frame)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}
// Native4128F7..412914 keeps the range packet until after the fresh voice
// and table reads. The selected event is a separate RET4 word.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void AnnounceBackoff(void* speech) {
    asm volatile("pushl $2\n\tcall %P[random]\n\t"
                 "movl 224(%%esi),%%ecx\n\tmovl (%%ecx),%%edx\n\taddl $4,%%esp\n\t"
                 "negl %%eax\n\tsbbl %%eax,%%eax\n\tandl $-2,%%eax\n\taddl $4,%%eax\n\t"
                 "pushl %%eax\n\tcall *144(%%edx)"
        : : "S"(speech), [random] "i"(&math::RandomBelow)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}
// Native412E38 reserves the three-word by-value packet before the F32
// component stores. Retain it during every remaining addition and publication.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void PublishSkidPoint(AIActionHeliPursuit* action, const float* velocity) {
    float rounded[3];
    asm volatile("flds (%%edi)\n\tmovl 88(%%esi),%%ecx\n\tfadds 132(%%esi)\n\t"
                 "movl (%%ecx),%%eax\n\tsubl $12,%%esp\n\tmovl %%esp,%%edx\n\t"
                 "fstps %[x]\n\tmovl %[x],%%ebx\n\tflds 4(%%edi)\n\tmovl %%ebx,(%%edx)\n\t"
                 "fadds 136(%%esi)\n\tfstps %[y]\n\tmovl %[y],%%ebx\n\t"
                 "flds 8(%%edi)\n\tmovl %%ebx,4(%%edx)\n\tfadds 140(%%esi)\n\t"
                 "fstps %[z]\n\tmovl %[z],%%ebx\n\tmovl %%ebx,8(%%edx)\n\tcall *12(%%eax)"
        : [x] "=m"(rounded[0]), [y] "=m"(rounded[1]), [z] "=m"(rounded[2])
        : "S"(action), "D"(velocity)
        : "eax", "ebx", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}
// Search4130DB and skid412D1F retain the cdecl argument through FCOMP.
// The stable CFA also covers an exception while that word is pending.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
bool RootBelow(float squared, const volatile float* limit) {
    unsigned char below;
    asm volatile("pushl %[squared]\n\tcall %P[root]\n\t"
                 "fcomps (%%esi)\n\taddl $4,%%esp\n\tfnstsw %%ax\n\t"
                 "testb $5,%%ah\n\tsetnp %[below]"
        : [below] "=m"(below)
        : [squared] "m"(squared), [root] "i"(&math::SquareRootRaw), "S"(limit)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return below != 0;
}
// Straight412842 publishes F32, drops the argument, then compares wide ST0.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
bool RootDistance(float squared, volatile float* distance) {
    unsigned char below;
    asm volatile("pushl %[squared]\n\tcall %P[root]\n\t"
                 "fsts (%%esi)\n\taddl $4,%%esp\n\tfcomps %[limit]\n\tfnstsw %%ax\n\t"
                 "testb $5,%%ah\n\tsetnp %[below]"
        : [below] "=m"(below)
        : [squared] "m"(squared), [root] "i"(&math::SquareRootRaw),
          "S"(distance), [limit] "m"(NFS_OBJ(sharedFloat35))
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return below != 0;
}
// Native413026 pushes the destination BEFORE FCOS/FSIN and all component
// stores. The camera consumes that same RET4 packet at41306D. Zero products
// and the three publication/reload boundaries are intentionally retained.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void PublishSearchDestination(AIActionHeliPursuit* action, const float* place, float reach) {
    const unsigned zero = 0;
    asm volatile("flds 112(%%esi)\n\tfmuls %[turn]\n\t"
                 "leal 116(%%esi),%%eax\n\tmovl $0,4(%%eax)\n\tpushl %%eax\n\t"
                 "fld %%st(0)\n\tfcos\n\tfxch %%st(1)\n\tfsin\n\t"
                 "fld %%st(1)\n\tfmuls %[reach]\n\tfld %%st(1)\n\tfmuls %[zero]\n\t"
                 "fsubrp %%st,%%st(1)\n\tfstps (%%eax)\n\t"
                 "fxch %%st(1)\n\tfmuls %[zero]\n\tfxch %%st(1)\n\tfmuls %[reach]\n\t"
                 "faddp %%st,%%st(1)\n\tfstps 8(%%eax)\n\t"
                 "flds (%%edi)\n\tfadds (%%eax)\n\tfstps (%%eax)\n\t"
                 "flds 4(%%eax)\n\tfadds 4(%%edi)\n\tfstps 4(%%eax)\n\t"
                 "flds 8(%%eax)\n\tfadds 8(%%edi)\n\tfstps 8(%%eax)\n\t"
                 "movl 88(%%esi),%%ecx\n\tmovl (%%ecx),%%edx\n\tcall *40(%%edx)\n\t"
                 "flds 120(%%esi)\n\tfadds %[lift]\n\tfstps 120(%%esi)"
        : : "S"(action), "D"(place), [reach] "m"(reach), [zero] "m"(zero),
            [turn] "m"(::nfs::math::turnUnits.radiansPerTurn), [lift] "m"(NFS_OBJ(earlySharedFloatFive))
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}
}
void AIActionHeliPursuit::SetNextSearchDestination() {
    void* face = driver;
    void* const chased = TableOf<DriverTable>(face).pursued(face);
    if (chased == nullptr) return;
    const float* const place = TableOf<PursuedTable>(chased).position(chased);
    face = driver;
    void* const holder = At<void*>(TableOf<DriverTable>(face).holder(face), 0x1c);
    void* found = nullptr;
    if (holder != nullptr)
        found = stl::SortedFindValue8(At<void*>(holder, 4), CodeAddress(0x004037e0));
    void* const reached = Opaque(found);
    void* const carried = TableOf<ResolvedTable>(reached).resolve(reached);
    if (carried == nullptr) return;
    unsigned spanBits = At<unsigned>(At<void*>(carried, 8), 0xc0);
    asm volatile("" : "+r"(spanBits) : : "memory");
    const int drawn = static_cast<int>(sim::SimulationRandom::Shared().Next());
    asm volatile("" : "+r"(spanBits) : : "memory");
    const float span = __builtin_bit_cast(float, spanBits);
    volatile float reach;
    Publish(reach, (static_cast<long double>(drawn) *
        (static_cast<long double>(span) * NFS_OBJ(sharedFloat0p7))) *
        NFS_OBJ(sharedFixed16Unit) + static_cast<long double>(span) * NFS_OBJ(aiOneFifth, .value));
    // FCOM precedes FST; phase remains wide for the optional subtraction.
    asm volatile("flds %[phase]\n\tfadds %[increment]\n\tfcoms %[one]\n\t"
                 "fsts %[phase]\n\tfnstsw %%ax\n\ttestb $1,%%ah\n\tjne 1f\n\t"
                 "fsubs %[one]\n\tfstps %[phase]\n\tjmp 2f\n\t"
                 "1: fstp %%st(0)\n\t2:"
        : [phase] "+m"(searchPhase)
        : [increment] "m"(NFS_OBJ(earlySharedFloatOneEighth)), [one] "m"(NFS_OBJ(sharedUnitAndBaseInterface))
        : "eax", "cc", "memory", "st");
    PublishSearchDestination(this, place, reach);
}
void AIActionHeliPursuit::SearchForPerp() {
    void* const source = target;
    float point[3];
    CopyWords(point, TableOf<TargetTable>(source).position(source), 3);
    const long double alongZ = static_cast<long double>(point[2]) - searchDestination[2];
    const long double alongX = static_cast<long double>(point[0]) - searchDestination[0];
    volatile float squared;
    Publish(squared, alongX * alongX + alongZ * alongZ);
    if (RootBelow(squared, &NFS_OBJ(rdata_00890614, .field_00))) SetNextSearchDestination();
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
}

namespace {
struct Factory {
    const unsigned* ownerCell;
    void* allocation;
    void* result;
    volatile int credit;
};
void UnwindFactory(void* payload) {
    auto& state = *static_cast<Factory*>(payload);
    if (state.credit == 0) {
        state.credit = -1;
        ::nfs::memory::FastMem::ReleaseBlock(state.allocation, 0xa8);
    }
}
void CreateHeli(void* payload) {
    auto& state = *static_cast<Factory*>(payload);
    state.allocation = memory::PoolAlloc(0xa8, nullptr);
    state.credit = 0;  // Native42116C grants the raw allocation credit even for zero.
    if (state.allocation != nullptr) {
        const unsigned owner = *static_cast<const volatile unsigned*>(state.ownerCell);
        state.result = AIActionHeliPursuit::Construct(state.allocation,
            reinterpret_cast<void* const*>(owner), 0);
    }
    state.credit = -1;
}
}
void* AIActionHeliPursuit::Create(const unsigned& ownerWord) {
    Factory state{&ownerWord, nullptr, nullptr, -1};
    platform::RunWithRuntimeCleanup(CreateHeli, UnwindFactory, &state);
    return state.result;
}
void* AIActionHeliPursuit::Delete(const unsigned& flags) {
    Destroy();
    void* const storage = Opaque(static_cast<void*>(this));
    if ((*reinterpret_cast<const volatile unsigned char*>(&flags) & 1u) != 0 && storage != nullptr)
        memory::FastMemFree(memory::kFastMem, storage, 0xa8, nullptr);
    return this;
}

// Thin address fronts retain the original ECX, replies and stack cleanup.
void* NFS_THISCALL Construct_420ec0(void* self, void* const* owner, unsigned priority) {
    return AIActionHeliPursuit::Construct(self, owner, priority);
}
void NFS_THISCALL Destroy_421040(void* self) { static_cast<AIActionHeliPursuit*>(self)->Destroy(); }
void NFS_THISCALL Pursue_412770(void* self) { static_cast<AIActionHeliPursuit*>(self)->StraightLinePursuit(); }
void NFS_THISCALL SkidHit_412b40(void* self) { static_cast<AIActionHeliPursuit*>(self)->SkidHitPursuit(); }
void NFS_THISCALL AIActionHeliPursuit_SetNextPerpSearchDest(void* self) { static_cast<AIActionHeliPursuit*>(self)->SetNextSearchDestination(); }
void NFS_THISCALL AIActionHeliPursuit_SearchForPerp(void* self) { static_cast<AIActionHeliPursuit*>(self)->SearchForPerp(); }
void NFS_THISCALL Carry_427770(void* self) { static_cast<AIActionHeliPursuit*>(self)->RememberPerpPosition(); }
void NFS_THISCALL Begin_4277d0(void* self, unsigned) { static_cast<AIActionHeliPursuit*>(self)->RememberPerpPosition(); }
namespace {
void* CreateHeliArgument(const unsigned* ownerWord) { return AIActionHeliPursuit::Create(*ownerWord); }
void* DeleteHeliArgument(AIActionHeliPursuit* action, const unsigned* flags) { return action->Delete(*flags); }
void UpdateHeliArgument(AIActionHeliPursuit* action, const float* step) { action->Update(*step); }
void CollisionHeliArgument(void* listener, void* const* event) {
    reinterpret_cast<AIActionHeliPursuit*>(static_cast<unsigned char*>(listener) - 0x48)->OnCollision(*event);
}
}
__attribute__((naked)) void* CreateHeli_421140(unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 :: "i"(&CreateHeliArgument));
}
__attribute__((naked)) void* NFS_THISCALL DeleteHeli_421010(void*, unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\taddl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4" :: "i"(&DeleteHeliArgument));
}
__attribute__((naked)) void* NFS_THISCALL DeleteHeliFace_421000(void*, unsigned) {
    asm volatile("subl $8,%%ecx\n\tjmp %P0" :: "i"(&DeleteHeli_421010));
}
__attribute__((naked)) void NFS_THISCALL UpdateHeli_4277e0(void*, float) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\taddl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4" :: "i"(&UpdateHeliArgument));
}
__attribute__((naked)) void NFS_THISCALL Count_4210b0(void*, void*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\taddl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4" :: "i"(&CollisionHeliArgument));
}
// Native420FD0/420FF0 write AL alone; the ignored request only cleans RET4.
__attribute__((naked)) unsigned char NFS_THISCALL AcceptHeli_420fd0(void*, unsigned) {
    asm volatile("movb $1,%al\n\tret $4");
}
__attribute__((naked)) void NFS_THISCALL IgnoreHeli_420fe0(void*, unsigned) {
    asm volatile("ret $4");
}
__attribute__((naked)) unsigned char NFS_THISCALL ReadyHeli_420ff0(void*) {
    asm volatile("movb $1,%al\n\tret");
}
}  // namespace nfs::ai

NFS_BIND_CODE(0x00412770, nfs::ai::Pursue_412770);
NFS_DIAGNOSTIC_CODE(0x00412770, nfs::ai::Pursue_412770);
NFS_BIND_CODE(0x00412b40, nfs::ai::SkidHit_412b40);
NFS_DIAGNOSTIC_CODE(0x00412b40, nfs::ai::SkidHit_412b40);
NFS_BIND_CODE(0x00412f30, nfs::ai::AIActionHeliPursuit_SetNextPerpSearchDest);
NFS_DIAGNOSTIC_CODE(0x00412f30, nfs::ai::AIActionHeliPursuit_SetNextPerpSearchDest);
NFS_BIND_CODE(0x00413090, nfs::ai::AIActionHeliPursuit_SearchForPerp);
NFS_DIAGNOSTIC_CODE(0x00413090, nfs::ai::AIActionHeliPursuit_SearchForPerp);
NFS_BIND_CODE(0x00420ec0, nfs::ai::Construct_420ec0);
NFS_DIAGNOSTIC_CODE(0x00420ec0, nfs::ai::Construct_420ec0);
NFS_BIND_CODE(0x00421040, nfs::ai::Destroy_421040);
NFS_DIAGNOSTIC_CODE(0x00421040, nfs::ai::Destroy_421040);
NFS_BIND_CODE(0x004210b0, nfs::ai::Count_4210b0);
NFS_DIAGNOSTIC_CODE(0x004210b0, nfs::ai::Count_4210b0);
NFS_BIND_CODE(0x00427770, nfs::ai::Carry_427770);
NFS_DIAGNOSTIC_CODE(0x00427770, nfs::ai::Carry_427770);
NFS_BIND_CODE(0x004277d0, nfs::ai::Begin_4277d0);
NFS_DIAGNOSTIC_CODE(0x004277d0, nfs::ai::Begin_4277d0);
NFS_BIND_CODE(0x004277e0, nfs::ai::UpdateHeli_4277e0);
NFS_DIAGNOSTIC_CODE(0x004277e0, nfs::ai::UpdateHeli_4277e0);

NFS_BIND_CODE(0x00420fd0, nfs::ai::AcceptHeli_420fd0);
NFS_DIAGNOSTIC_CODE(0x00420fd0, nfs::ai::AcceptHeli_420fd0);
NFS_BIND_CODE(0x00420fe0, nfs::ai::IgnoreHeli_420fe0);
NFS_DIAGNOSTIC_CODE(0x00420fe0, nfs::ai::IgnoreHeli_420fe0);
NFS_BIND_CODE(0x00420ff0, nfs::ai::ReadyHeli_420ff0);
NFS_DIAGNOSTIC_CODE(0x00420ff0, nfs::ai::ReadyHeli_420ff0);

NFS_BIND_CODE(0x00421000, nfs::ai::DeleteHeliFace_421000);
NFS_DIAGNOSTIC_CODE(0x00421000, nfs::ai::DeleteHeliFace_421000);
NFS_BIND_CODE(0x00421010, nfs::ai::DeleteHeli_421010);
NFS_DIAGNOSTIC_CODE(0x00421010, nfs::ai::DeleteHeli_421010);
NFS_BIND_CODE(0x00421140, nfs::ai::CreateHeli_421140);
NFS_DIAGNOSTIC_CODE(0x00421140, nfs::ai::CreateHeli_421140);

#endif
