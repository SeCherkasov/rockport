#include "game/race/status/race_publication.h"
#include "game/attrib/keys/pursuit_stat_names.h"
#include "game/message/events/event_record_storage.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "game/attrib/vaults/gameplay_records.h"
#include "game/message/events/arena.h"
#include "game/race/parameters/race_parameters.h"
#include "game/race/status/race_status.h"

#include "core/hash.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/attrib/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::attrib {
namespace {
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
template<class Function> Function* VirtualMethod(void* object, unsigned offset) {
    return reinterpret_cast<Function**>(*static_cast<void***>(object))[offset / 4u];
}

// Only the live-pursuit fields used here are named. This prefix is not a
// replacement for RaceStatus's complete storage or constructor.
struct __attribute__((may_alias)) PursuitStatusView {
    unsigned char unk_00[0x1960];
    void* activity;
    unsigned unk_1964;
    race::RaceParameters* parameters;
    unsigned char unk_196c[0x10];
    unsigned char modeIsTwo;
};
static_assert(offsetof(PursuitStatusView, activity) == 0x1960);
static_assert(offsetof(PursuitStatusView, parameters) == 0x1968);
static_assert(offsetof(PursuitStatusView, modeIsTwo) == 0x197c);

struct AutoSaveConstruction {
    // The native unwind callback must see the pointer before it sees armed.
    void* volatile storage;
    volatile bool armed;
};
void ReleaseFailedAutoSave(void* payload) {
    auto& operation = *static_cast<AutoSaveConstruction*>(payload);
    if (operation.armed) {
        operation.armed = false;
        // Native funclet876210 retires this arena block; it never frees it.
        message::EventArena::Account(operation.storage);
    }
}
void ConstructAutoSave(void* payload) {
    auto& operation = *static_cast<AutoSaveConstruction*>(payload);
    operation.storage = message::EventArena::Allocate(8);
    operation.armed = true;
    if (operation.storage != nullptr) {
        // The arena reserves16 aligned bytes for this eight-byte request;
        // the existing EAutoSave constructor publishes its native size16.
        ::nfs::message::EventRecordStorage::InitializeHeader<
            ::nfs::message::QueuedEventHeader::AutoSave>(operation.storage);
    }
    operation.armed = false;
}

MilestoneRecord* NextLiveMilestone(unsigned cursor, unsigned end) {
    while (cursor < end) {
        auto* const entry = reinterpret_cast<MilestoneRecord*>(cursor);
        if (entry->IsTracking()) {
            return entry;
        }
        cursor += sizeof(MilestoneRecord);
    }
    return nullptr;
}

void PublishCost(const char* name, int value) {
    // Complete the native FILD/FST32 conversion before crossing another
    // C++ call boundary; pass the rounded bits without an extra FLD.
    unsigned roundedBits;
    asm volatile("fildl %1\n\tfstps %0"
        : "=m"(roundedBits) : "m"(value) : "st", "memory");
    GameplayManager::Current()->TrackValueEncoded(name, roundedBits);
}
}

void GameplayManager::NotifyPursuitEnded(int flag) {
    const unsigned base = reinterpret_cast<unsigned>(field_a8);
    MilestoneRecord* found = NextLiveMilestone(base,
        base + field_a4 * sizeof(MilestoneRecord));
    while (found != nullptr) {
        found->Reach(static_cast<unsigned char>(flag));
        // Notifications can change the table. Continue from the old cursor,
        // but use the newly published table to compute the end.
        const unsigned end = reinterpret_cast<unsigned>(field_a8) +
            field_a4 * sizeof(MilestoneRecord);
        found = NextLiveMilestone(reinterpret_cast<unsigned>(found) +
            sizeof(MilestoneRecord), end);
    }
    if (static_cast<unsigned char>(flag) == 0 ||
        Global<PursuitStatusView*>(::nfs::race::PublishedRaceStatus::Address())->activity != nullptr) {
        return;
    }
    AutoSaveConstruction operation{nullptr, false};
    platform::RunWithRuntimeCleanup(ConstructAutoSave, ReleaseFailedAutoSave,
                                    &operation);
}

void GameplayManager::UpdatePursuit() {
    const bool noSession =
        Global<PursuitStatusView*>(::nfs::race::PublishedRaceStatus::Address())->activity == nullptr;
    void* first = nullptr;
    void* second = nullptr;
    ReadPursuitInterfaces(&first, &second);
    bool touched = false;
    bool modeIsTwo = false;
    using Ask = int NFS_THISCALL(void*);
    if (first != nullptr) {
        PublishCost(::nfs::attrib::pursuit_stat_names::CostToStateInPursuit(),
            VirtualMethod<Ask>(first, 0xe0)(first));
        touched = true;
        modeIsTwo = VirtualMethod<Ask>(first, 0x114)(first) == 2;
    }
    Global<PursuitStatusView*>(::nfs::race::PublishedRaceStatus::Address())->modeIsTwo = modeIsTwo;
    if (second != nullptr) {
        PublishCost(::nfs::attrib::pursuit_stat_names::CostToState(),
            VirtualMethod<Ask>(second, 0x1c)(second));
        const unsigned carried = static_cast<unsigned>(
            VirtualMethod<Ask>(second, 0x44)(second));
        const unsigned pending = static_cast<unsigned>(
            VirtualMethod<Ask>(second, 0x40)(second));
        // Native ADD wraps before its signed FILD conversion.
        PublishCost(::nfs::attrib::pursuit_stat_names::BountyInPursuit(),
            static_cast<int>(carried + pending));
    }
    auto* parameters = Global<PursuitStatusView*>(::nfs::race::PublishedRaceStatus::Address())->parameters;
    const bool engaged = parameters != nullptr &&
        parameters->ReadFlag(0x1c650104u, 15u) != 0;
    field_2c9 = (noSession || engaged) && touched && modeIsTwo;
    bool activeElsewhere = false;
    if (!noSession && !engaged) {
        auto* const again = Global<PursuitStatusView*>(::nfs::race::PublishedRaceStatus::Address());
        if (again != nullptr && again->parameters != nullptr) {
            activeElsewhere =
                again->parameters->Read<unsigned char>(0x4393f69bu) != 0;
        }
    }
    field_2c8 = (noSession || engaged || activeElsewhere) && touched && !modeIsTwo;
    if (Global<unsigned char>(::nfs::race::PursuitFieldHashFlagAddress()) != 0) {
        const auto* const names = reinterpret_cast<const char* const*>(
            NFS_AT(data_008F5D4C));
        for (unsigned index = 0; index < 9; ++index) {
            HashString(names[index]);
        }
    }
}

}  // namespace nfs::attrib
