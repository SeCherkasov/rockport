#include "game/race/status/race_publication.h"
#include "game/lua/bindings/race_start_positions.h"
#include "game/race/status/race_status.h"
#include "game/race/racers/racer_info.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::lua {
namespace {
race::RaceStatus* CurrentRace() {
    return *reinterpret_cast<race::RaceStatus* volatile*>(::nfs::race::PublishedRaceStatus::Address());
}

race::RacerInfo* RacerAt(unsigned index) {
    const unsigned address = reinterpret_cast<unsigned>(CurrentRace()) +
        offsetof(race::RaceStatus, racers) + index * sizeof(race::RacerInfo);
    return reinterpret_cast<race::RacerInfo*>(address);
}

bool HasRacer(unsigned index) {
    return __builtin_bit_cast(int, index) <
        static_cast<volatile race::RaceStatus*>(CurrentRace())->racerCount;
}
} // namespace

void RaceStartPositions::Capture() {
    for (unsigned index = 0; HasRacer(index); ++index)
        RacerAt(index)->SaveStartPosition();
}

void RaceStartPositions::ResetPlacementController() {
    void* const controller = *reinterpret_cast<void* volatile*>(NFS_AT(bss_0092C674));
    if (controller == nullptr) return;
    using Reset = void NFS_THISCALL(void*, int);
    void* const table = *static_cast<void* volatile*>(controller);
    auto reset = *reinterpret_cast<Reset* volatile*>(reinterpret_cast<unsigned>(table) + 4u);
    reset(controller, 0);
}

void RaceStartPositions::RestoreRacer(race::RacerInfo* racer) {
    // Keep this record across placement callbacks even if the current race changes.
    racer->PublishPlacement();
    racer->ResetForRace();
}

void RaceStartPositions::Restore() {
    ResetPlacementController();
    for (unsigned index = 0; HasRacer(index); ++index)
        RestoreRacer(RacerAt(index));
}
} // namespace nfs::lua
