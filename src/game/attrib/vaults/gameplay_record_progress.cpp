#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/race/status/race_publication.h"
#include "game/lua/bindings/racer_rewards.h"
#include "game/lua/bindings/script_career_race.h"
#include "game/attrib/vaults/gameplay_records.h"
#include "game/race/database/race_database.h"

#include "core/original.h"
#include "game/attrib/collections/collection_handle.h"
#include "game/attrib/instances/default_value.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "game/message/events/arena.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"

namespace nfs::sweep09 {
}
namespace nfs::message {
unsigned* MNotifyMilestoneReached__GetKind(unsigned*);
void* NFS_THISCALL Post_654af0(void*, unsigned);
void* NFS_THISCALL Construct_641c20(void*, void*);
}

namespace nfs::attrib {
namespace {
struct MilestoneReachedMessage {
    unsigned kind;
    unsigned unk_04;
    unsigned bytes;
    unsigned thresholdSpeed;
    unsigned milestone;
    unsigned valueBits;
};
static_assert(sizeof(MilestoneReachedMessage) == 0x18);

void RefreshBin(void* database, unsigned number) {
    if (auto* const bin = static_cast<race::RaceDatabase*>(database)->FindBin(number)) {
        bin->RefreshProgress();
    }
}

bool ThresholdReached(const MilestoneRecord& record, unsigned valueBits) {
    unsigned short comparison;
    const unsigned char flags = record.flags;
    // No float load is allowed before the state2 guard. Keep the subtraction
    // and optional sign change wide until the original FCOMP against zero.
    asm volatile(
        "flds %[threshold]\n\tfsubs %[value]\n\t"
        "testb $1, %[flags]\n\tjnz 1f\n\t"
        "fmuls %[direction]\n1:\n\t"
        "fcomps %[zero]\n\tfnstsw %%ax"
        : "=a"(comparison)
        : [threshold] "m"(record.thresholdBits), [value] "m"(valueBits),
          [flags] "q"(flags),
          [direction] "m"(*reinterpret_cast<const float*>(NFS_AT(earlySharedFloatNegativeOne))),
          [zero] "m"(*reinterpret_cast<const float*>(NFS_AT(sharedFloatZero)))
        : "st", "cc", "memory");
    const unsigned order = comparison & 0x4100u;
    return order == 0x0100u || order == 0x4000u;
}

struct AtStakeNotification {
    MilestoneRecord* record;
    void* volatile event;
    volatile bool armed;
};

void RetireFailedNotification(void* payload) {
    auto& notification = *static_cast<AtStakeNotification*>(payload);
    if (notification.armed) {
        notification.armed = false;
        message::EventArena::Account(notification.event);
    }
}

void ReportAtStake(void* payload) {
    auto& notification = *static_cast<AtStakeNotification*>(payload);
    notification.event = message::EventArena::Allocate(0xc);
    notification.armed = true;
    if (notification.event != nullptr) {
        message::Construct_641c20(notification.event, notification.record);
    }
    notification.record->phase = MilestonePhase::AtStake;
    // Native state0 owns the event through the final state publication, but
    // accounts it only on failure. Successful construction stays in the arena.
    notification.armed = false;
}

struct ReachedNotification {
    MilestoneRecord* record;
    unsigned key;
    unsigned valueBits;
    CollectionHandle milestone;
    CollectionHandle challenge;
    volatile bool milestoneArmed;
    volatile bool challengeArmed;
};

void ReleaseMilestone(void* payload) {
    auto& notification = *static_cast<ReachedNotification*>(payload);
    if (notification.milestoneArmed) {
        notification.milestoneArmed = false;
        notification.milestone.Release();
    }
}

void ReleaseChallenge(void* payload) {
    auto& notification = *static_cast<ReachedNotification*>(payload);
    if (notification.challengeArmed) {
        notification.challengeArmed = false;
        notification.challenge.Release();
    }
}

void ReleaseFailedReachedNotification(void* payload) {
    auto& notification = *static_cast<ReachedNotification*>(payload);
    if (notification.challengeArmed) {
        platform::RunWithRuntimeCleanup(ReleaseChallenge, ReleaseMilestone, payload);
    }
    ReleaseMilestone(payload);
}

void ReportReached(void* payload) {
    auto& notification = *static_cast<ReachedNotification*>(payload);
    notification.milestone.BindByKey(0xe4c3d904u, notification.key, 8);
    const unsigned milestone = *reinterpret_cast<const unsigned*>(
        notification.milestone.base);
    notification.milestoneArmed = true;
    unsigned kind;
    message::MNotifyMilestoneReached__GetKind(&kind);
    MilestoneReachedMessage messageData{
        kind, 0, 0x18, 0, milestone, notification.valueBits};
    message::Post_654af0(&messageData, 0x20d60dbfu);

    auto& record = *notification.record;
    notification.challenge.BindByKey(0x5cea9d46u, record.collectionKey, 8);
    const unsigned binNumber = record.binNumber;
    void* const database = *reinterpret_cast<void**>(::nfs::race::PublishedRaceDatabase::Address());
    notification.challengeArmed = true;
    RefreshBin(database, binNumber);
    const void* bounty = notification.challenge.ValuePointer(0x8e1904c7u, 0);
    if (bounty == nullptr) {
        bounty = DefaultValuePtr(4);
    }
    lua::RacerRewards::AwardPlayerBounty(*static_cast<const unsigned*>(bounty));
    lua::ScriptCareerRace::NotifyChallengeCompleted();
    ReleaseChallenge(payload);
    ReleaseMilestone(payload);
}
}

void MilestoneRecord::TrackEncoded(unsigned valueBits) {
    if (phase != MilestonePhase::Tracking || !ThresholdReached(*this, valueBits)) {
        return;
    }
    AtStakeNotification notification{this, nullptr, false};
    platform::RunWithRuntimeCleanup(ReportAtStake, RetireFailedNotification,
                                    &notification);
}

void MilestoneRecord::Reach(unsigned char reached) {
    if (phase != MilestonePhase::AtStake) {
        return;
    }
    if (reached == 0) {
        phase = MilestonePhase::Tracking;
        return;
    }
    const unsigned key = nameHash;
    stl::TreeNode<stl::Node24::Value>* node;
    GameplayManager::Current()->Tree98().Find<stl::Node24>(&node, &key);
    // A missing key still reads the sentinel, matching the native contract.
    unsigned value = node->value.rest[1];
    if ((flags & 2u) != 0) {
        value = thresholdBits;
    }
    reachedValueBits = value;
    phase = MilestonePhase::Reached;
    ReachedNotification notification;
    notification.record = this;
    notification.key = key;
    notification.valueBits = value;
    notification.milestoneArmed = false;
    notification.challengeArmed = false;
    platform::RunWithRuntimeCleanup(ReportReached, ReleaseFailedReachedNotification,
                                    &notification);
}

void MilestoneRecord::Complete() {
    if (phase == MilestonePhase::Available) {
        phase = MilestonePhase::Tracking;
    }
    if (IsTracking()) {
        const unsigned value = thresholdBits;
        flags |= 2u;
        TrackEncoded(value);
        Reach(1);
    }
}

void SpeedTrapRecord::NotifyTriggered(unsigned valueBits) {
    if ((static_cast<unsigned char>(flags) & 1u) == 0) {
        return;
    }
    const unsigned heldFlags = flags;
    if ((heldFlags & 2u) == 0) {
        return;
    }
    flags = static_cast<unsigned short>((heldFlags & 0xfffdu) | 4u);
    triggeredValueBits = valueBits;
    const unsigned number = binNumber;
    void* const database = *reinterpret_cast<void**>(::nfs::race::PublishedRaceDatabase::Address());
    RefreshBin(database, number);
    GameplayManager::Current()->RefreshSpeedTrapIcons();
}

void SpeedTrapRecord::Trigger() {
    auto& flagByte = *reinterpret_cast<unsigned char*>(&flags);
    if ((flagByte & 1u) == 0) {
        flagByte |= 1u;
    }
    if ((flagByte & 2u) != 0) {
        NotifyTriggered(__builtin_bit_cast(unsigned, thresholdSpeed));
    }
}

}  // namespace nfs::attrib
