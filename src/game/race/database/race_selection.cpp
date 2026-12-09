#include "game/race/database/race_database.h"
#include "game/race/parameters/custom_race.h"

#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::race {
namespace {
long double SelectionScalar(const RaceParameters* race) {
    race->Refresh();
    const auto* const source = static_cast<const float*>(
        race->Attribute(0x9dff3c3du, 0, sizeof(float)));
    long double value;
    asm volatile("flds %1" : "=t"(value) : "m"(*source) : "memory");
    return value;
}
bool CanPublishScalar(long double value) {
    unsigned short status;
    const float& zero = *reinterpret_cast<const float*>(NFS_AT(sharedFloatZero));
    asm volatile("fcomps %2\n\tfnstsw %%ax"
        : "=a"(status) : "t"(value), "m"(zero) : "st", "memory");
    return (status & 0x0100u) == 0;
}
void PublishScalar(long double value) {
    unsigned bits;
    asm volatile("fstps %0" : "=m"(bits) : "t"(value) : "st", "memory");
    CodeAt<void(unsigned)>(0x007696b0u)(bits);
}
}

void RaceDatabase::RemoveCustomRace(void* race) {
    if (race != nullptr) {
        using Delete = void* NFS_THISCALL(void*, unsigned);
        auto* const* const vtable = *reinterpret_cast<Delete***>(race);
        vtable[2](race, 1);
    }
    unsigned index = 0;
    for (; index < 4; ++index) {
        if (CustomSlot(index) == race) { break; }
    }
    if (index == 4) { return; }
    unsigned count = customRaceCount;
    if (index < count - 1u) {
        CustomSlot(index) = CustomSlot(count - 1u);
    }
    --count;
    customRaceCount = count;
    CustomSlot(count) = nullptr;
}

void RaceDatabase::RetireCustomRace(RaceDatabase* database, void* race) {
    if (race == nullptr) { return; }
    if (race == database->currentRace) {
        static_cast<CustomRace*>(race)->owned = 1;
        return;
    }
    database->RemoveCustomRace(race);
}

void RaceDatabase::ClearCurrentRace() {
    auto& fields = *static_cast<volatile RaceDatabase*>(this);
    RaceParameters* const race = fields.currentRace;
    if (race != nullptr &&
        reinterpret_cast<volatile CustomRace*>(race)->owned != 0) {
        RemoveCustomRace(race);
    }
    // Removal can reenter selection. Retire the held race first, then clear
    // the current cells in the same order for selection and full unload.
    fields.currentRace = nullptr;
    fields.currentRaceMode = 0;
}

void RaceDatabase::SelectCurrentRace(RaceParameters* race, int mode) {
    if (currentRace != nullptr) {
        ClearCurrentRace();
    }
    currentRace = race;
    currentRaceMode = mode;
    if (race == nullptr || mode != 2) { return; }
    if (!CanPublishScalar(SelectionScalar(race))) { return; }
    // The native reader is invoked twice, and only the second result rounds
    // to float for the sink. Attribute callbacks can change it in between.
    PublishScalar(SelectionScalar(race));
}
}  // namespace nfs::race
