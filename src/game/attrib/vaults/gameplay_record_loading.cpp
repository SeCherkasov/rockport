#include "game/attrib/vaults/gameplay_manager.h"
#include "game/attrib/vaults/gameplay_records.h"

namespace nfs::attrib {
namespace {

// Each read/store pair must complete before the next source word is read:
// saved records may overlap the destination or the manager's table headers.
struct __attribute__((may_alias)) RecordWords {
    unsigned words[5];
};
static_assert(sizeof(RecordWords) == sizeof(MilestoneRecord));
static_assert(sizeof(RecordWords) == sizeof(SpeedTrapRecord));

template <class Record>
void LoadMatchingRecords(GameplayManager* manager, const Record* source,
                         unsigned count, unsigned GameplayManager::*heldCount,
                         unsigned char* GameplayManager::*heldTable) {
    if (count == 0) {
        return;
    }
    unsigned from = reinterpret_cast<unsigned>(source);
    do {
        const unsigned held = manager->*heldCount;
        if (held != 0) {
            const auto* const input =
                reinterpret_cast<const volatile RecordWords*>(from);
            const unsigned key = input->words[1];
            unsigned to = reinterpret_cast<unsigned>(manager->*heldTable);
            for (unsigned index = 0; index < held; ++index) {
                auto* const record = reinterpret_cast<volatile RecordWords*>(to);
                if (record->words[1] == key) {
                    record->words[0] = input->words[0];
                    record->words[1] = input->words[1];
                    record->words[2] = input->words[2];
                    record->words[3] = input->words[3];
                    record->words[4] = input->words[4];
                    break;
                }
                to += sizeof(Record);
            }
        }
        from += sizeof(Record);
    } while (--count != 0);
}

}  // namespace

void GameplayManager::LoadMilestones(GameplayManager* manager,
                                     const MilestoneRecord* source,
                                     unsigned count) {
    LoadMatchingRecords(manager, source, count, &GameplayManager::field_a4,
                        &GameplayManager::field_a8);
}

void GameplayManager::LoadSpeedTraps(GameplayManager* manager,
                                     const SpeedTrapRecord* source,
                                     unsigned count) {
    LoadMatchingRecords(manager, source, count, &GameplayManager::field_ac,
                        &GameplayManager::field_b0);
}

}  // namespace nfs::attrib
