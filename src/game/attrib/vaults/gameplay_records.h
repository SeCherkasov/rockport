#pragma once

#include <cstddef>

namespace nfs::attrib {

enum class MilestonePhase : unsigned char {
    Inactive = 0,
    Available = 1,
    Tracking = 2,
    AtStake = 3,
    Reached = 4,
};

// These runtime records are also read through existing serialized field views.
struct __attribute__((may_alias)) MilestoneRecord {
    unsigned nameHash;
    unsigned collectionKey;
    MilestonePhase phase;
    unsigned char flags;
    unsigned short binNumber;
    unsigned thresholdBits;
    unsigned reachedValueBits;

    void Initialize();
    void Refresh(unsigned key);
    void LoadAttributes();
    void TrackEncoded(unsigned valueBits);
    void Reach(unsigned char reached);
    void Complete();
    bool IsTracking() const {
        return phase == MilestonePhase::Tracking || phase == MilestonePhase::AtStake;
    }
};

struct __attribute__((may_alias)) SpeedTrapRecord {
    unsigned short flags;
    unsigned short binNumber;
    unsigned collectionKey;
    unsigned unk_08;
    float thresholdSpeed;
    unsigned triggeredValueBits;

    void Initialize();
    void Refresh(unsigned key);
    void LoadAttributes();
    void NotifyTriggered(unsigned valueBits);
    void Trigger();
};

static_assert(sizeof(MilestoneRecord) == 0x14);
static_assert(sizeof(SpeedTrapRecord) == 0x14);
static_assert(offsetof(MilestoneRecord, collectionKey) == 4);
static_assert(offsetof(MilestoneRecord, phase) == 8);
static_assert(offsetof(MilestoneRecord, binNumber) == 0xa);
static_assert(offsetof(MilestoneRecord, thresholdBits) == 0xc);
static_assert(offsetof(MilestoneRecord, reachedValueBits) == 0x10);
static_assert(offsetof(SpeedTrapRecord, collectionKey) == 4);
static_assert(offsetof(SpeedTrapRecord, flags) == 0);
static_assert(offsetof(SpeedTrapRecord, binNumber) == 2);
static_assert(offsetof(SpeedTrapRecord, thresholdSpeed) == 0xc);
static_assert(offsetof(SpeedTrapRecord, triggeredValueBits) == 0x10);

}  // namespace nfs::attrib
