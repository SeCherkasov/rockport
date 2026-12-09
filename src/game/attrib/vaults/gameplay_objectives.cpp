#include "game/attrib/vaults/gameplay_manager.h"
#include "game/attrib/vaults/gameplay_records.h"

namespace nfs::attrib {
namespace {
constexpr unsigned kRecordBytes = 0x14;
template<class Record> Record* RecordAt(unsigned base, unsigned index) {
    return reinterpret_cast<Record*>(base + index * kRecordBytes);
}
unsigned Address(const void* pointer) { return reinterpret_cast<unsigned>(pointer); }
unsigned short BinAt(unsigned cursor, unsigned offset) {
    return *reinterpret_cast<volatile unsigned short*>(cursor + offset);
}
} // namespace

MilestoneRecord* GameplayManager::GetMilestone(unsigned index) const {
    return RecordAt<MilestoneRecord>(Address(
        static_cast<const volatile GameplayManager*>(this)->field_a8), index);
}
SpeedTrapRecord* GameplayManager::GetSpeedTrap(unsigned index) const {
    return RecordAt<SpeedTrapRecord>(Address(
        static_cast<const volatile GameplayManager*>(this)->field_b0), index);
}

MilestoneRecord* GameplayManager::NextMilestone(MilestoneRecord* cursor,
        unsigned char trackingOnly, unsigned bin) const {
    const auto* const manager = static_cast<const volatile GameplayManager*>(this);
    const unsigned count = manager->field_a4;
    const unsigned base = Address(manager->field_a8);
    const unsigned end = base + count * kRecordBytes;
    unsigned at = Address(cursor);
    for (;;) {
        at += kRecordBytes;
        if (at >= end) return nullptr;
        if (trackingOnly != 0) {
            const auto phase = static_cast<volatile MilestoneRecord*>(
                reinterpret_cast<MilestoneRecord*>(at))->phase;
            if (phase != MilestonePhase::Tracking && phase != MilestonePhase::AtStake)
                continue;
        }
        if (bin == 0 || BinAt(at, 0xa) == bin)
            return reinterpret_cast<MilestoneRecord*>(at);
    }
}
SpeedTrapRecord* GameplayManager::NextSpeedTrap(SpeedTrapRecord* cursor,
        unsigned char enabledOnly, unsigned bin) const {
    const auto* const manager = static_cast<const volatile GameplayManager*>(this);
    const unsigned count = manager->field_ac;
    const unsigned base = Address(manager->field_b0);
    const unsigned end = base + count * kRecordBytes;
    unsigned at = Address(cursor);
    for (;;) {
        at += kRecordBytes;
        if (at >= end) return nullptr;
        if (enabledOnly != 0) {
            const unsigned char flags = *reinterpret_cast<volatile unsigned char*>(at);
            if (((flags >> 1) & 1u) == 0) continue;
        }
        if (bin == 0 || BinAt(at, 2) == bin)
            return reinterpret_cast<SpeedTrapRecord*>(at);
    }
}
MilestoneRecord* GameplayManager::FirstMilestone(unsigned char trackingOnly,
        unsigned bin) const {
    const unsigned base = Address(static_cast<const volatile GameplayManager*>(this)->field_a8);
    return NextMilestone(reinterpret_cast<MilestoneRecord*>(base - kRecordBytes),
                         trackingOnly, bin);
}
SpeedTrapRecord* GameplayManager::FirstSpeedTrap(unsigned char enabledOnly,
        unsigned bin) const {
    const unsigned base = Address(static_cast<const volatile GameplayManager*>(this)->field_b0);
    return NextSpeedTrap(reinterpret_cast<SpeedTrapRecord*>(base - kRecordBytes),
                         enabledOnly, bin);
}

// Native initially reads base before count; after a publication it reads count
// before base. The cursor remains held if the publication aliases either word.
// The first failed search returns zero; a later exhausted search leaves its
// advanced cursor in EAX. Keep that opaque reply for the raw entry.
unsigned GameplayManager::BeginMilestoneTracking(unsigned bin) {
    auto* const manager = static_cast<volatile GameplayManager*>(this);
    const unsigned base = Address(manager->field_a8);
    const unsigned count = manager->field_a4;
    unsigned at = base - kRecordBytes;
    unsigned end = base + count * kRecordBytes;
    for (;;) {
        at += kRecordBytes;
        if (at >= end) return 0;
        if (bin == 0 || BinAt(at, 0xa) == bin) break;
    }
    if (at == 0) return 0;
    for (;;) {
        auto* const record = reinterpret_cast<volatile MilestoneRecord*>(at);
        if (record->phase == MilestonePhase::Available)
            record->phase = MilestonePhase::Tracking;
        const unsigned freshCount = manager->field_a4;
        const unsigned freshBase = Address(manager->field_a8);
        end = freshBase + freshCount * kRecordBytes;
        for (;;) {
            at += kRecordBytes;
            if (at >= end) return at;
            if (bin == 0 || BinAt(at, 0xa) == bin) break;
        }
        if (at == 0) return 0;
    }
}
unsigned GameplayManager::EnableSpeedTraps(unsigned bin) {
    auto* const manager = static_cast<volatile GameplayManager*>(this);
    const unsigned base = Address(manager->field_b0);
    const unsigned count = manager->field_ac;
    unsigned at = base - kRecordBytes;
    unsigned end = base + count * kRecordBytes;
    for (;;) {
        at += kRecordBytes;
        if (at >= end) return 0;
        if (bin == 0 || BinAt(at, 2) == bin) break;
    }
    if (at == 0) return 0;
    for (;;) {
        auto* const flags = reinterpret_cast<volatile unsigned char*>(at);
        *flags = static_cast<unsigned char>(*flags | 3u);
        const unsigned freshCount = manager->field_ac;
        const unsigned freshBase = Address(manager->field_b0);
        end = freshBase + freshCount * kRecordBytes;
        for (;;) {
            at += kRecordBytes;
            if (at >= end) return at;
            if (bin == 0 || BinAt(at, 2) == bin) break;
        }
        if (at == 0) return 0;
    }
}
} // namespace nfs::attrib
