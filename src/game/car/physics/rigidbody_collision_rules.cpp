#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/race/status/race_publication.h"
#include "game/race/session/session_race_settings.h"
#include "game/car/physics/rigidbody_geometry.h"

#include "game/car/physics/rigidbody.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math { float AbsoluteValue(float); }

namespace nfs::car {
namespace {
using QueryOwner = void* NFS_THISCALL(void*);
using GetKind = int NFS_THISCALL(void*);
struct __attribute__((may_alias)) OwnerTable {
    unsigned unknown_00;
    QueryOwner* query;
};
struct __attribute__((may_alias)) KindTable {
    unsigned unknown_00;
    GetKind* kind;
};
struct __attribute__((may_alias)) RaceCollisionRecord {
    unsigned char unknown_00[0x24];
    float progress;
    int segment;
};
struct __attribute__((may_alias)) CollisionSession {
    unsigned char unknown_00[0x143];
    unsigned char raceCollisionEnabled;
};
static_assert(offsetof(OwnerTable, query) == 4);
static_assert(offsetof(KindTable, kind) == 4);
static_assert(offsetof(RaceCollisionRecord, progress) == 0x24);
static_assert(offsetof(RaceCollisionRecord, segment) == 0x28);
static_assert(offsetof(CollisionSession, raceCollisionEnabled) == 0x143);
using FindRacer = RaceCollisionRecord* NFS_THISCALL(void*, void*);

void* Simable(RigidBody& body) {
    void* const part = reinterpret_cast<unsigned char*>(&body) + 0x48;
    const auto* const table =
        *static_cast<const volatile OwnerTable* const volatile*>(part);
    return table->query(part);
}
const volatile RigidBodyState* CurrentState(RigidBody& body) {
    RigidBodyState** const holder = static_cast<volatile RigidBody&>(body).state;
    return *static_cast<RigidBodyState* const volatile*>(holder);
}
}

bool BodyCollisionRules::CanCollide(RigidBody& body, RigidBody& other) {
    void* const owner = Simable(other);
    const auto* const table =
        *static_cast<const volatile KindTable* const volatile*>(owner);
    if (table->kind(owner) == 1) {
        const volatile auto& settings = race::SessionRaceSettings::Current();
        if (static_cast<int>(settings.unk_50) > 0)
            return true;
        const auto* const session = reinterpret_cast<const volatile CollisionSession*>(
            *reinterpret_cast<void* volatile*>(NFS_AT(bss_0091CF90)));
        if (session->raceCollisionEnabled == 0) return false;
        void* const status = *reinterpret_cast<void* volatile*>(::nfs::race::PublishedRaceStatus::Address());
        void* const mineOwner = Simable(body);
        const volatile RaceCollisionRecord* const mine =
            CodeAt<FindRacer>(0x005e8b20u)(status, mineOwner);
        if (mine != nullptr) {
            const volatile RaceCollisionRecord* const theirs = CodeAt<FindRacer>(0x005e8b20u)(
                *reinterpret_cast<void* volatile*>(::nfs::race::PublishedRaceStatus::Address()), owner);
            if (theirs != nullptr) {
                const auto* const scale = reinterpret_cast<const volatile float*>(NFS_AT(earlySharedFloat0p01));
                const long double near = static_cast<long double>(mine->progress) * *scale + mine->segment;
                const long double far = static_cast<long double>(theirs->progress) * *scale + theirs->segment;
                volatile float gap = near - far;
                if (Named<decltype(math::AbsoluteValue)>(&math::AbsoluteValue)(gap) >
                    *reinterpret_cast<const volatile float*>(NFS_AT(sharedGeneralHalf))) return false;
            }
        }
    }
    if (static_cast<const volatile RigidBody&>(body).field_170 == 0) return false;
    if ((CurrentState(body)->participationFlags & 1u) == 0) return true;
    return (CurrentState(other)->participationFlags & 1u) == 0;
}
}  // namespace nfs::car
