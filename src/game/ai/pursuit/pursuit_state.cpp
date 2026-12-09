#include "game/ai/original_data/objects.h"
#include "game/ai/pursuit/aipursuit.h"
#include <bit>

#include "core/original.h"
#include "game/ai/pursuit/roadblock_decision.h"
#include "core/original_data/shared/objects.h"

namespace nfs::sweep06 {
long double Distance_4100a0(const float* from, const float* to);
}

namespace nfs::ai {
namespace {
using RoadblockMode = unsigned char NFS_THISCALL(void*);
using RoadblockLeader = void* NFS_THISCALL(void*);
using MinimumDelay = const float* NFS_THISCALL(void*);

// Borrowed virtual and record prefixes, not allocation-size declarations.
struct RoadblockRosterTable {
    void* unknown00[10];
    RoadblockMode* mode;
    void* unknown2c[69];
    RoadblockLeader* leader;
};
struct __attribute__((may_alias)) RoadblockRoster {
    RoadblockRosterTable* volatile table;
};
struct __attribute__((may_alias)) RoadblockAttributes {
    unsigned char unknown00[0x5c];
    unsigned volatile fixedChanceBits;
    unsigned char unknown60[8];
    float volatile distanceScale;
    unsigned char unknown6c[0x54];
    unsigned volatile maximumDistanceBits;
};
struct __attribute__((may_alias)) RoadblockLeaderRecord {
    unsigned char unknown00[8];
    RoadblockAttributes* volatile attributes;
};
struct __attribute__((may_alias)) RoadblockTarget {
    unsigned char unknown00[0x10];
    float position[3];
};
static_assert(offsetof(RoadblockRosterTable, mode) == 0x28);
static_assert(offsetof(RoadblockRosterTable, leader) == 0x140);
static_assert(offsetof(RoadblockLeaderRecord, attributes) == 8);
static_assert(offsetof(RoadblockAttributes, fixedChanceBits) == 0x5c);
static_assert(offsetof(RoadblockAttributes, distanceScale) == 0x68);
static_assert(offsetof(RoadblockAttributes, maximumDistanceBits) == 0xc0);
static_assert(offsetof(RoadblockTarget, position) == 0x10);

}  // namespace

void* AIPursuit::SelectRoadblockLeader() {
    return ai::SelectRoadblockLeader({
        primaryRoadblockGate, secondaryRoadblockGate, pendingAttachment, roadblockRequestDelay,
        roadblockElapsedTime, this,
        [](void* self) { return static_cast<AIPursuit*>(self)->GetSupportAttributes(); },
        [](void* support) { return CodeAt<MinimumDelay>(0x004036e0)(support); },
        [](void* self) {
            auto* roster = reinterpret_cast<RoadblockRoster*>(&static_cast<AIPursuit*>(self)->field_48);
            return roster->table->leader(roster);
        }
    });
}

unsigned AIPursuit::ComputeRoadblockChance(void* leaderObject, unsigned char mode) {
    auto* const leader = static_cast<RoadblockLeaderRecord*>(leaderObject);
    if (mode == 1) return leader->attributes->fixedChanceBits;

    RoadblockAttributes* const initialAttributes = leader->attributes;
    asm volatile("" ::: "memory"); // Native419579 captures the target before the range word.
    auto* const currentTarget = static_cast<RoadblockTarget*>(target);
    asm volatile("" ::: "memory");
    const unsigned fullBits = initialAttributes->maximumDistanceBits;
    const long double distance = sweep06::Distance_4100a0(lastKnownLocation, currentTarget->position);
    RoadblockAttributes* const freshAttributes = leader->attributes;
    return RoadblockDistanceChance(distance, std::bit_cast<float>(fullBits), freshAttributes->distanceScale);
}

int AIPursuit::RequestRoadblock() {
    unsigned savedEcx = reinterpret_cast<unsigned>(&field_48);
    return RequestRoadblockArgument(savedEcx);
}

int AIPursuit::RequestRoadblockArgument(unsigned& savedEcx) {
    const RoadblockDecisionQueries queries{
        this,
        [](void* self) { return static_cast<AIPursuit*>(self)->SelectRoadblockLeader(); },
        [](void* self) -> void* {
            return reinterpret_cast<RoadblockRoster*>(&static_cast<AIPursuit*>(self)->field_48)->table;
        },
        [](void* self, void* table) {
            return static_cast<RoadblockRosterTable*>(table)->mode(&static_cast<AIPursuit*>(self)->field_48);
        },
        [](void* self, void* leader, unsigned char mode) {
            return static_cast<AIPursuit*>(self)->ComputeRoadblockChance(leader, mode);
        }
    };
    return RequestRoadblockDecision(queries, roadblockRequestDelay, roadblockChanceReady, savedEcx);
}

int AIPursuit::IsAttemptingToReacquire() const {
    if (groundSupportEnabled != 0) return 0;
    if (primaryRoadblockGate != 0) return 0;
    if (secondaryRoadblockGate != 0) return 0;
    return 1;
}

unsigned AIPursuit::FindActiveContingent(unsigned& end, unsigned& weight) const {
    unsigned cursor = reinterpret_cast<unsigned>(contingent.first);
    asm volatile("" ::: "memory");
    const unsigned capturedEnd = reinterpret_cast<unsigned>(contingent.last);
    end = capturedEnd;
    while (cursor != capturedEnd) {
        weight = reinterpret_cast<const volatile PursuitContingentPair*>(cursor)->weight;
        if (weight != 0) return (cursor & 0xffffff00u) | 1u;
        cursor += 8u;
    }
    return cursor & 0xffffff00u;
}

bool AIPursuit::ContingentHasActiveCops() const {
    unsigned end;
    unsigned weight;
    return static_cast<unsigned char>(FindActiveContingent(end, weight)) != 0;
}

void AIPursuit::EndPursuitEnteringSafehouse() {
    pursuitEndReason = 4;
    safehouseEntryBlendBits = 0x3f800000u;
    safehouseEntryRequested = 1;
}

long double AIPursuit::GetCooldownTimeRequired() const {
    long double result;
    asm volatile("flds %1\n\tfsubs %2" : "=t"(result)
                 : "m"(cooldownTime),
                   "m"(*reinterpret_cast<const volatile float*>(NFS_AT(aiPursuitSeven)))
                 : "memory");
    return result;
}

unsigned* AIPursuit::GetMostRecentDestroyedVehicleType(unsigned* output) const {
    unsigned* const volatile argument = output;
    unsigned key;
    return WriteDestroyedVehicleType(argument, key);
}

unsigned* AIPursuit::WriteDestroyedVehicleType(unsigned* const volatile& output,
                                               unsigned& key) const {
    key = destroyedVehicleNameKey;
    asm volatile("" ::: "memory"); // Native433bc0 reads the key before the real output cell.
    unsigned* const destination = output;
    *destination = key;
    return destination;
}
}  // namespace nfs::ai
