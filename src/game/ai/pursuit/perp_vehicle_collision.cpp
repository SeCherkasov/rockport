#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/early_shared_numeric_operands.h"
#include "game/race/status/race_publication.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "game/ai/pursuit/perp_vehicle_collision.h"
#include "game/sim/registered_interface.h"
#include "game/ai/targets/target.h"
#include "game/attrib/database/attribute_entries.h"
#include "game/math/legacy/lengthof.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/math/scalar/interval.h"
#include "game/race/infractions/infraction_tracker.h"
#include "game/sim/clock.h"
#include "platform/runtime_cleanup.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/ai/original_data/manager_publication.h"

namespace nfs::ai {
void NFS_THISCALL IncValue_5edb50(void*, const char*);
void NFS_THISCALL Aquire_423860(void*, void*);
}
namespace nfs::stl { void* NFS_THISCALL SortedFindValue8(void*, unsigned); }

namespace nfs::ai {
using namespace perp_collision;

struct AIPerpVehicle::Collision {
    // Native4299CE's ESP-relative cells, including the provider-visible union.
    unsigned char unk_00[0x12];
    unsigned char same;
    unsigned char blame;
    Car* car;
    AIPerpVehicle* owner;
    volatile float now;
    int amount;
    volatile float when;
    union { float distance; int scale; void* suspect; unsigned word; } query;
    attrib::CollectionHandle attributes;

    volatile PerpCollisionArguments* arguments;
    Record* record;
    Peer* peer;
    Party* initialParty;
    Party* smackableParty;
    int kind;
    unsigned earlyAnswer;
    bool zeroTime;
    bool attributesActive;
};

namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
void* VehiclePart(AIPerpVehicle& owner) {
    return reinterpret_cast<unsigned char*>(&owner) + 0x4c;
}
void* HeatPart(AIPerpVehicle& owner) { return &owner.field_758; }
// Native429DB4 publishes the eventual Acquire word before the target callback.
// Keep an EBP-based CFA while that pending word temporarily changes ESP.
__attribute__((noinline, optimize("no-omit-frame-pointer")))
void AcquireCollisionTarget(void* suspect, Peer* other) {
    asm volatile("movl %[suspect],%%ecx\n\tmovl (%%ecx),%%eax\n\t"
                 "pushl %[other]\n\tcall *%c[targetSlot](%%eax)\n\t"
                 "movl %%eax,%%ecx\n\tcall %P[acquire]"
                 : : [suspect] "r"(suspect), [other] "r"(other),
                     [targetSlot] "i"(offsetof(SuspectTable, target)),
                     [acquire] "i"(&Aquire_423860)
                 : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)",
                   "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}
bool Reportable(Car* car) {
    if (car == nullptr || car->table->enabled(car) == 0 || car->table->reporting(car) == 0)
        return false;
    unsigned char below;
    asm volatile("fcomps %[limit]\n\tfnstsw %%ax\n\ttestb $5,%%ah\n\tsetnp %[below]"
                 : [below] "=qm"(below)
                 : "t"(car->table->speed(car)), [limit] "m"(Scalar(NFS_AT(earlySharedFloatTwentyFive)))
                 : "eax", "st", "cc", "memory");
    return below != 0;
}
bool Recent(const volatile float& now, const volatile float& when) {
    unsigned char recent;
    asm volatile("flds %[now]\n\tfsubs %[when]\n\tfcomps %[limit]\n\t"
                 "fnstsw %%ax\n\ttestb $0x41,%%ah\n\tsetnp %[recent]"
                 : [recent] "=qm"(recent)
                 : [now] "m"(now), [when] "m"(when),
                   [limit] "m"(Scalar(NFS_AT(earlySharedFloatTwo)))
                 : "eax", "st", "cc", "memory");
    return recent != 0;
}
}

bool AIPerpVehicle::ReadCollision(Collision& collision) {
    collision.now = Rounded(sim::SimulationClock::ElapsedSeconds());
    auto* const mine = static_cast<Peer*>(Current(base.base.field_34));
    collision.peer = collision.arguments->other.peer;
    collision.same = mine == nullptr ? collision.peer == nullptr :
        collision.peer != nullptr && Current(mine->identity) == Current(collision.peer->identity);
    collision.initialParty = collision.arguments->party;
    collision.kind = collision.initialParty->table->kind(collision.initialParty);
    if (collision.same != 0) {
        const unsigned word = Raw(collision.now);
        asm volatile("movl %1,%0" : "=m"(collision.when) : "r"(word) : "memory");
    } else {
        collision.when = Rounded(collision.peer->table->lastCollision(collision.peer));
    }
    // Native429A3A loads this pointer only after the time callback.
    collision.record = collision.arguments->first.record;
    collision.amount = 0;
    collision.blame = 0;
    collision.zeroTime = false;
    if (collision.kind != 2) return false;
    const unsigned owner = Current(collision.initialParty->owner);
    if ((owner == Current(collision.record->firstOwner) &&
         (Current(collision.record->flags) & 8) != 0) ||
        (owner == Current(collision.record->secondOwner) &&
         (Current(collision.record->flags) & 0x20) != 0)) {
        collision.earlyAnswer = owner;
        return true;
    }
    return false;
}

void AIPerpVehicle::HandleSmackableCollision(Collision& collision) {
    using Bind = attrib::CollectionHandle* NFS_THISCALL(attrib::CollectionHandle*, const void*);
    Party* const party = collision.arguments->party;
    collision.smackableParty = party;
    const void* const source = party->table->collection(party);
    CodeAt<Bind>(0x00407cc0u)(&collision.attributes, source);
    collision.attributesActive = true;
    platform::RunWithRuntimeCleanup(ReportSmackableCollision, ReleaseCollisionAttributes, &collision);
}
void AIPerpVehicle::ReleaseCollisionAttributes(void* payload) {
    auto& collision = *static_cast<Collision*>(payload);
    if (collision.attributesActive) {
        collision.attributesActive = false;
        attrib::HandleRelease(&collision.attributes);
    }
}
void AIPerpVehicle::ReportSmackableCollision(void* payload) {
    auto& collision = *static_cast<Collision*>(payload);
    const void* value = attrib::GetValuePtr(&collision.attributes, 0x6db7d192u, 0);
    if (value == nullptr) value = attrib::DefaultValuePtr(4);
    collision.amount = *static_cast<const int*>(value);
    Party* const party = collision.smackableParty;
    void* const driver = party->table->driver(party);
    if (driver != nullptr && Callbacks<DriverTable>(driver).player(driver) != 0 &&
        collision.same != 0 && Reportable(collision.car))
        race::InfractionTracker::Current()->Report(0x20);
    auto& owner = *collision.owner;
    void* const brain = Current(owner.base.base.field_34);
    void* const pursuit = Callbacks<BrainTable>(brain).pursuit(brain);
    if (pursuit != nullptr) Callbacks<PursuitTable>(pursuit).reset(pursuit, 0);
    void* const siren = Current(owner.base.base.field_dc);
    if (siren != nullptr) Callbacks<SirenTable>(siren).reset(siren, 0);
    // Native429B8A disarms cleanup before invoking the release itself.
    collision.attributesActive = false;
    attrib::HandleRelease(&collision.attributes);
}

void AIPerpVehicle::ReadCollisionFacing(Collision& collision) {
    static_assert(offsetof(Collision, same) == 0x12);
    static_assert(offsetof(Collision, car) == 0x14);
    static_assert(offsetof(Collision, now) == 0x1c);
    static_assert(offsetof(Collision, query) == 0x28);
    static_assert(offsetof(Collision, attributes) == 0x2c);
    static_assert(sizeof(attrib::CollectionHandle) == 0x14);
    auto& far = *reinterpret_cast<volatile unsigned char*>(&collision.arguments->first.firstWord);
    // The comparison consumes the wide length after FST (not FSTP).
    asm volatile("fsts %[distance]\n\tfcomps %[limit]\n\tfnstsw %%ax\n\t"
                 "testb $0x41,%%ah\n\tsete %[far]"
                 : [distance] "=m"(collision.query.distance), [far] "=m"(far)
                 : "t"(math::LengthOf_410180(collision.record->impulse)),
                   [limit] "m"(Scalar(NFS_AT(earlySharedFloatFour)))
                 : "eax", "st", "cc", "memory");
    if (collision.same == 0) return;
    // The peer argument is reread here, after the length callback.
    Peer* const peer = collision.arguments->other.peer;
    const unsigned peerOwner = static_cast<unsigned>(peer->table->owner(peer));
    const bool front = peerOwner == Current(collision.record->firstOwner);
    const float* const first = front ? collision.record->firstMotion : collision.record->secondMotion;
    const float* const second = front ? collision.record->secondMotion : collision.record->firstMotion;
    const float& sign = Scalar(front ? NFS_AT(sharedUnitAndBaseInterface) : NFS_AT(earlySharedFloatNegativeOne));
    const float* const normal = collision.record->normal;
    // Native429C01..45: Z+Y+X for both products, then unordered clears blame.
    asm volatile("flds %[sign]\n\tflds 8(%[normal])\n\tfmuls 8(%[first])\n\t"
                 "flds 4(%[normal])\n\tfmuls 4(%[first])\n\tfaddp %%st,%%st(1)\n\t"
                 "flds (%[first])\n\tfmuls (%[normal])\n\tfaddp %%st,%%st(1)\n\t"
                 "fmul %%st(1),%%st\n\tfmuls %[negative]\n\t"
                 "flds 8(%[normal])\n\tfmuls 8(%[second])\n\t"
                 "flds 4(%[normal])\n\tfmuls 4(%[second])\n\tfaddp %%st,%%st(1)\n\t"
                 "flds (%[normal])\n\tfmuls (%[second])\n\tfaddp %%st,%%st(1)\n\t"
                 "fmul %%st(2),%%st\n\tfcompp\n\tfnstsw %%ax\n\tfstp %%st(0)\n\t"
                 "testb $5,%%ah\n\tsetnp %[blame]"
                 : [blame] "=qm"(collision.blame)
                 : [normal] "r"(normal), [first] "r"(first), [second] "r"(second),
                   [sign] "m"(sign), [negative] "m"(Scalar(NFS_AT(earlySharedFloatNegativeOne)))
                 : "eax", "st", "st(1)", "st(2)", "st(3)", "cc", "memory");
}

void AIPerpVehicle::HandleCopCollision(Collision& collision) {
    Party* const party = collision.arguments->party;
    void* const perp = stl::SortedFindValue8(Current(party->interfaces), CodeAddress(0x004040e0u));
    void* const cop = stl::SortedFindValue8(Current(party->interfaces), CodeAddress(0x004038e0u));
    if (cop == nullptr) return;
    const auto far = [&]() { return *reinterpret_cast<volatile unsigned char*>(
        &collision.arguments->first.firstWord) != 0; };
    if (Callbacks<CopTable>(cop).collisionKnown(cop) == 0 && collision.same != 0 && far()) {
        Callbacks<CopTable>(cop).collided(cop, 1);
        if (collision.car != nullptr) {
            collision.car->table->hitPerp(collision.car, perp);
            if (collision.car->table->reporting(collision.car) != 0 && collision.blame != 0)
                race::InfractionTracker::Current()->Report(8);
        }
    }
    if (Callbacks<PerpTable>(perp).immune(perp) != 0) return;
    if (collision.blame != 0 || collision.same == 0) {
        const int scale = collision.blame != 0 ? 40 : 10;
        const unsigned distance = Raw(collision.query.distance);
        long double weighted;
        // The same query word becomes the integer scale only after the ramp.
        asm volatile("movl %[scale],%[cell]\n\tfimull %[cell]"
                     : "=t"(weighted), [cell] "=m"(collision.query.scale)
                     : "0"(math::InverseLerp_401ae0(__builtin_bit_cast(float, distance), 4.0f, 30.0f)),
                       [scale] "r"(scale) : "memory");
        const unsigned whole = static_cast<unsigned>(math::IntegerConversion::ToInt32(weighted));
        const int heat = static_cast<int>(whole * 50u);
        collision.amount = heat > 50 ? heat : 50;
    }
    if (collision.same == 0 || Callbacks<CopTable>(cop).engaged(cop) != 0) return;
    Party* const suspectParty = collision.arguments->party;
    if (reinterpret_cast<sim::RegisteredInterface*>(suspectParty)->FindAndPublish(
            sim::RegisteredInterface::Kind::VehicleAI, &collision.query.suspect) == 0) return;
    void* const suspect = collision.query.suspect;
    auto* const target = static_cast<TargetState*>(Callbacks<SuspectTable>(suspect).target(suspect));
    if (Current(target->done) != 0) return;
    void* const vehicle = VehiclePart(*this);
    void* const state = Callbacks<VehicleTable>(vehicle).state(vehicle);
    const int kind = Callbacks<StateTable>(state).kind(state);
    if (kind != 0 && kind != 6) {
        void* const gate = NFS_OBJ(copManagerPursuitFace);
        if (gate == nullptr || Callbacks<GateTable>(gate).permits(gate) == 0) return;
    }
    if (collision.blame != 0) {
        // Native429DAE captures other before the second target callback.
        Peer* const other = collision.arguments->other.peer;
        AcquireCollisionTarget(suspect, other);
    }
}

void AIPerpVehicle::RecordInsuranceClaim(Collision& collision) {
    if (*reinterpret_cast<volatile unsigned char*>(&collision.arguments->first.firstWord) == 0 ||
        collision.blame == 0) return;
    Party* const party = collision.arguments->party;
    // Native429DE3 passes the actual incoming first word, not a zero local.
    void** const claim = const_cast<void**>(&collision.arguments->first.claim);
    if (reinterpret_cast<sim::RegisteredInterface*>(party)->FindAndPublish(
            sim::RegisteredInterface::Kind::TrafficAI, claim) == 0) return;
    const unsigned now = Raw(collision.now);
    asm volatile("movl %1,%0" : "=m"(lastInsuranceClaim) : "r"(now) : "memory");
    IncValue_5edb50(static_cast<void*>(::nfs::attrib::GameplayManager::Current()),
                    reinterpret_cast<const char*>(NFS_AT(rdata_00891680)));
    if (collision.car != nullptr) collision.car->table->insuranceClaim(collision.car);
    void* const race = Global<void*>(::nfs::race::PublishedRaceStatus::Address());
    if (race != nullptr) {
        using Info = ClaimInfo* NFS_THISCALL(void*, void*);
        ClaimInfo* const info = CodeAt<Info>(0x005e8b20u)(race, collision.arguments->other.peer);
        if (info != nullptr) ++Current(info->claims);
    }
    if (Reportable(collision.car)) race::InfractionTracker::Current()->Report(0x10);
}

void AIPerpVehicle::HandleVehicleCollision(Collision& collision) {
    ReadCollisionFacing(collision);
    HandleCopCollision(collision);
    RecordInsuranceClaim(collision);
    collision.zeroTime = collision.blame == 0;
}

unsigned AIPerpVehicle::PublishCollision(Collision& collision, bool recent) {
    if (recent && (collision.kind == 1 || collision.kind == 2) &&
        collision.amount != 0 && collision.car != nullptr) {
        void* const heat = HeatPart(*this);
        Callbacks<HeatTable>(heat).add(heat, static_cast<unsigned>(collision.amount));
    }
    // The stale-event branch retains its initial party in EBP. Every recent
    // branch reloads it before replacing the actual incoming other word.
    Party* const party = recent ? collision.arguments->party : collision.initialParty;
    collision.arguments->other.timeWord = collision.zeroTime ? 0 : Raw(collision.when);
    const unsigned when = collision.arguments->other.timeWord;
    PartyTable* const table = party->table;
    const unsigned owner = Current(collisionNoticeOwner);
    return table->notice(party, owner, when);
}

unsigned AIPerpVehicle::OnCausedCollision(volatile PerpCollisionArguments& arguments) {
    Collision collision;
    collision.arguments = &arguments;
    collision.owner = this;
    if (ReadCollision(collision)) return collision.earlyAnswer;
    const bool recent = Recent(collision.now, collision.when);
    if (recent) {
        void* const vehicle = VehiclePart(*this);
        collision.car = static_cast<Car*>(Callbacks<VehicleTable>(vehicle).car(vehicle));
        if (collision.kind == 2) HandleSmackableCollision(collision);
        else if (collision.kind == 1) HandleVehicleCollision(collision);
    }
    return PublishCollision(collision, recent);
}
}  // namespace nfs::ai
