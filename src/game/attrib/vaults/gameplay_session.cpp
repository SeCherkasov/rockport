#include "game/race/status/race_publication.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "game/world/collision/collision_world_publication.h"
#include "game/race/parameters/custom_race.h"
#include "game/world/scenery/barrier_settings.h"
#include "game/world/collision/collision_world_state.h"

#include "core/original.h"
#include "game/attrib/vaults/gameplay_vault.h"
#include "game/race/icons/world_icon.h"
#include "game/race/database/race_database.h"
#include "game/race/status/race_status.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::message {
void* NFS_THISCALL InitId_5dd750(void*);
void* NFS_THISCALL Post_654af0(void*, unsigned);
}

namespace nfs::attrib {
namespace {
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
struct EnteringGameplayMessage {
    unsigned kind;
    unsigned unk_04;
    unsigned bytes;
    unsigned unk_0c;
};
static_assert(sizeof(EnteringGameplayMessage) == 0x10);

// The native timer entry accepts a float stack word, but does not load it
// until after testing active. Transport the encoded word without an FLD in
// this caller; the accepted EventTimer owner retains the arithmetic.
void UpdateTimerWord(race::EventTimer* timer, unsigned stepBits) {
    CodeAt<void NFS_THISCALL(void*, unsigned)>(0x005ddf50u)(timer, stepBits);
}
}

void GameplayManager::RestorePursuitBreakerIcons(int section) {
    for (unsigned index = 0; index < field_2bc; ++index) {
        auto* const icon = static_cast<race::WorldIcon*>(field_2c4[index]);
        if (icon->kind == 0xcu &&
            (section == -1 || section == icon->section || section == icon->alternate)) {
            *reinterpret_cast<unsigned char*>(&icon->flags) |= 1u;
        }
    }
}

unsigned char GameplayManager::GetHasPendingSMS() const {
    if (field_2ac == nullptr) {
        return 0;
    }
    return CanPlaySMS();
}

void GameplayManager::BeginGameplay() {
    for (unsigned index = 0; index < VaultCount(); ++index) {
        GameplayVault* const vault = VaultAtOffset(index * sizeof(GameplayVault));
        if (vault->image != nullptr) {
            vault->Activate();
        }
    }
    void* const custom = Global<race::RaceDatabase*>(::nfs::race::PublishedRaceDatabase::Address())->currentRace;
    if (custom != nullptr) {
        race::CustomRace::CreateRaceActivity(static_cast<race::CustomRace*>(custom));
    }
    RefreshEntryRefs();
    StartActivities();
    world::CollisionWorldState::AppendRegisteredWord(::nfs::world::CollisionWorld().root, CodeAddress(0x005eed60u));
    field_2c8 = 0;
    field_2c9 = 0;
    field_2ca = 0;
    field_2cb = 0;
    field_2cc = 0;
    field_2cd = 0;
    RefreshEngageTriggerIcons();
    RefreshSpeedTrapIcons();
    SpawnLoadedSectionIcons();
    if (custom == nullptr) {
        void* const barriers = Global<race::RaceStatus*>(::nfs::race::PublishedRaceStatus::Address())->binBarriers;
        if (barriers != nullptr) {
            world::BarrierScenerySettings::Apply(static_cast<CollectionHandle*>(barriers));
        }
    }
    EnteringGameplayMessage notification;
    void* const built = message::InitId_5dd750(&notification);
    message::Post_654af0(built, 0x20d60dbfu);
    field_110 = 0;
    field_118 = 1;
}

void GameplayManager::UpdateEncoded(unsigned stepBits) {
    volatile unsigned raceFrameWord = stepBits;
    Global<race::RaceStatus*>(::nfs::race::PublishedRaceStatus::Address())->UpdateFrame(raceFrameWord);
    UnspawnUselessCharacters();
    ServicePendingCharacters();
    UpdatePursuit();
    for (auto& timer : timers) {
        UpdateTimerWord(&timer, stepBits);
    }
    DeliverMessages();
    UpdateTriggers();
    UpdateIconVisibility();
}

}  // namespace nfs::attrib
