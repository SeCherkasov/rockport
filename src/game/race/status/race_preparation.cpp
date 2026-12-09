#include "game/race/status/race_publication.h"
#include "core/hook.h"
#include "game/race/status/race_status.h"
#include "game/race/database/race_database.h"
#include "game/race/database/race_bin.h"
#include "game/race/parameters/race_parameters.h"
#include "game/race/activities/gameplay_activity.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "game/attrib/vaults/gameplay_vault.h"
#include "game/world/scenery/barrier_settings.h"
#include "game/sim/clock.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::race {
namespace {
using RawWord = unsigned __attribute__((may_alias));
RaceDatabase* Database() {
    return *reinterpret_cast<RaceDatabase* const volatile*>(::nfs::race::PublishedRaceDatabase::Address());
}
}

void RaceStatus::ClearProgressGrids() {
    auto& fields = *static_cast<volatile RaceStatus*>(this);
    for (auto& word : fields.resetGridWords) word = 0;
    for (auto& word : fields.resetMatrixWords) word = 0;
}
void RaceStatus::RestartRaceTimer() {
    auto& fields = *static_cast<volatile RaceStatus*>(this);
    auto* const race = static_cast<RaceParameters*>(fields.parameters);
    // Native 5FFDB3 rounds the parameter result before stopping the timer.
    volatile float measured = race != nullptr ? race->StartTime() : 0.0f;
    const long double stopped = masterTimer.Elapsed();
    const unsigned measuredBits = *reinterpret_cast<volatile RawWord*>(&measured);
    // This publication is intentional even though measured replaces it below.
    fields.masterTimer.accumulated = static_cast<float>(stopped);
    fields.masterTimer.running = 0;
    // Native 5FFDF2 copies the rounded word without another x87 load.
    *reinterpret_cast<volatile RawWord*>(&fields.masterTimer.accumulated) = measuredBits;
    fields.masterTimer.startedAt = sim::SimulationClock::ElapsedSeconds();
}
void NFS_THISCALL RaceStatus::RequestBinEntry(RaceStatus* race) {
    static_cast<volatile RaceStatus*>(race)->binEntryPending = 1;
}

void NFS_THISCALL RaceStatus::EnterSuddenDeath(RaceStatus* race) {
    static_assert(offsetof(RaceStatus, unk_1988) == 0x1988);
    static_cast<volatile RaceStatus*>(race)->unk_1988 = 1;
}

void RaceStatus::ResetRaceProgress() {
    ClearProgressGrids();
    RestartRaceTimer();
    auto& fields = *static_cast<volatile RaceStatus*>(this);
    fields.bonusTime = 0;
    fields.taskTime = 0;
    fields.unk_1989 = 0;
    fields.unk_1988 = 0;
    fields.unk_198c = 0;
}

void RaceStatus::RefreshBinVault(RaceBin* bin) {
    auto& fields = *static_cast<volatile RaceStatus*>(this);
    if (bin == nullptr) return;
    world::BarrierScenerySettings::Apply(&bin->attributes);
    // The scenery callback may replace the bin; its vault is read afterwards.
    auto* const fresh = static_cast<volatile RaceBin*>(fields.binBarriers);
    auto* const vault = fresh->vault;
    if (vault != nullptr && static_cast<volatile attrib::GameplayVault*>(vault)->image == nullptr)
        attrib::GameplayManager::Current()->LoadVault(vault);
}
void RaceStatus::StartBinActivity() {
    auto& fields = *static_cast<volatile RaceStatus*>(this);
    auto* const bin = static_cast<RaceBin*>(fields.binBarriers);
    if (bin == nullptr) return;
    // 602C38 captures the manager before resolving the collection key.
    auto* const manager = attrib::GameplayManager::Current();
    const unsigned key = bin->attributes.Key();
    auto* const activity = reinterpret_cast<GameplayActivity*>(manager->LookupEntry(key));
    if (static_cast<volatile GameplayActivity*>(activity)->running == 0)
        activity->Start();
}
void RaceStatus::EnterBin(const volatile unsigned& number) {
    auto& fields = *static_cast<volatile RaceStatus*>(this);
    ResetRoads(this);
    // The true incoming number is consumed only after all road callbacks.
    const unsigned requested = number;
    auto* const database = Database();
    auto* const selected = database->FindBin(requested);
    fields.binBarriers = selected;
    RefreshBinVault(selected);
    auto* const manager = attrib::GameplayManager::Current();
    if (static_cast<volatile attrib::GameplayManager*>(manager)->field_118 == 0) return;
    // Accepted provider is stdcall(1); native ECX is not consumed.
    GameplayActivity::StartMarkedActivities(1);
    StartBinActivity();
    attrib::GameplayManager::RefreshEngageTriggerIcons();
    attrib::GameplayManager::Current()->RefreshSpeedTrapIcons();
}
} // namespace nfs::race

NFS_BIND_CODE(0x005dbd70, nfs::race::RaceStatus::RequestBinEntry);
NFS_DIAGNOSTIC_CODE(0x005dbd70, nfs::race::RaceStatus::RequestBinEntry);

NFS_BIND_CODE(0x00604030, nfs::race::RaceStatus::EnterSuddenDeath);
NFS_DIAGNOSTIC_CODE(0x00604030, nfs::race::RaceStatus::EnterSuddenDeath);
