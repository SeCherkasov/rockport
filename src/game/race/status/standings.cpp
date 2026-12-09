#include "game/attrib/vaults/gameplay_vault.h"
#include "game/race/status/race_status.h"
#include "game/race/parameters/race_parameters.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "game/attrib/instances/attrib.h"

#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::race {
namespace {

// Loading either pending vault can replace the manager or the later pending
// pointer. The caller reloads the second pointer after the first callback.
void ReloadStandingsVault(attrib::GameplayVault* pending) {
    void* const loader = ::nfs::attrib::GameplayManager::Current();
    static_cast<attrib::GameplayManager*>(loader)->LoadVault(
        pending);
}

}  // namespace

// 0x005FDE80 sorts pointers, never the binary racer records (stride 0x194).
// The original private list has sixteen seats and no count guard; no new bound is added.
struct RaceStatus::StandingsOrder {
    RacerInfo* records[16];
};

void RaceStatus::CaptureStandingsOrder(StandingsOrder& order) {
    const int count = racerCount;
    if (count > 0) {
        RacerInfo* record = racers;
        for (int index = 0; index < count; ++index) {
            order.records[index] = record;
            ++record;
        }
    }
}

unsigned char RaceStatus::ReadStandingsMode() {
    auto* const race = static_cast<RaceParameters*>(parameters);
    if (const PackedRaceRecord* const shortcut = race->record) {
        return static_cast<unsigned char>((shortcut->flags >> 9) & 1u);
    }

    attrib::GameplayVault* const first = race->firstPending;
    if (first != nullptr && first->image == nullptr) { ReloadStandingsVault(first); }
    attrib::GameplayVault* const second = race->secondPending;
    if (second != nullptr && second->image == nullptr) { ReloadStandingsVault(second); }

    const void* value = attrib::GetValuePtr(race->attributes, 0x5ec1880fu, 0);
    if (value == nullptr) { value = attrib::DefaultValuePtr(1); }
    return *static_cast<const unsigned char*>(value);
}

void RaceStatus::OrderStandings(StandingsOrder& order,
                                const unsigned char byProgress) {
    for (int outer = racerCount - 1; outer > 0; --outer) {
        for (int inner = 0; inner < outer; ++inner) {
            RacerInfo* const first = order.records[inner];
            RacerInfo* const second = order.records[outer];

            bool exchange;
            if (byProgress != 0 &&
                first->standingsMetric + second->standingsMetric > 1.0f) {
                exchange = first->standingsMetric < second->standingsMetric;
            } else {
                exchange = first->Precedes(second);
            }

            if (exchange) {
                order.records[outer] = first;
                order.records[inner] = second;
            }
        }
    }
}

void RaceStatus::PublishStandingsPlaces(const StandingsOrder& order) {
    int missing = 0;
    if (racerCount > 0) {
        int place = 1;
        int index = 0;
        do {
            RacerInfo* const record = order.records[index];
            record->position = place;
            if (record->driver == nullptr) {
                record->driverPosition = 0;
                ++missing;
            } else {
                record->driverPosition = place - missing;
            }
            ++place;
            ++index;
        } while (index < racerCount);
    }
}

// Thiscall, no stack arguments, semantic void result. The flag is held across
// comparisons. The x87 sum stays wide; NaN uses Precedes and never swaps through
// the metric branch (native tests 005FDF5D/005FDF68). No float helper boundary.
void RaceStatus::SortStandings() {
    StandingsOrder order;
    CaptureStandingsOrder(order);
    const unsigned char byProgress = ReadStandingsMode();
    OrderStandings(order, byProgress);
    PublishStandingsPlaces(order);
}

}  // namespace nfs::race
