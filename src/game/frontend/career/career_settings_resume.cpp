#include "core/original_data/shared/text_tokens.h"
#include "game/runtime/flow/manager.h"
#include "game/race/status/race_publication.h"
#include "game/frontend/career/career_settings.h"
#include "game/frontend/manager/manager.h"
#include "game/frontend/database/frontend_database.h"
#include "game/race/database/race_database.h"
#include "core/hook.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs { unsigned HashString(const char* text); }
namespace nfs::str {
int Compare(const char* left, const char* right);
unsigned HashUpperUnsigned(const char* text);
}
namespace nfs::frontend {
bool NFS_THISCALL TestOrClaim_5dca70(void* self, unsigned key, unsigned mask);
namespace {
typedef unsigned Word __attribute__((may_alias));
template<class T> volatile T& Cell(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
unsigned Address(const volatile void* pointer) { return reinterpret_cast<unsigned>(pointer); }
volatile cFrontendDatabase* CurrentDatabase() {
    return reinterpret_cast<volatile cFrontendDatabase*>(Cell<Word>(NFS_AT(bss_0091CF90)));
}
race::RaceDatabase* CurrentRaces() {
    return reinterpret_cast<race::RaceDatabase*>(Cell<Word>(::nfs::race::PublishedRaceDatabase::Address()));
}
// These existing boundaries have no formal return or stack arguments.
using TearDownFn = void NFS_THISCALL(void* self);
}

void NFS_THISCALL CareerSettings::MarkVersionClaimed(CareerSettings* settings) {
    // Native OR updates the memory word and flags while leaving EAX intact.
    asm volatile("orl $0x4000, %0" : "+m"(settings->field_4) :: "cc");
}

bool CareerSettings::IsVersionClaimed(const char* version) {
    // The registry is held across hashing, lookup, and the claim test.
    race::RaceDatabase* const held = CurrentRaces();
    const unsigned hash = HashString(version);
    const auto* const entry = held->FindByEventHash(hash);
    const unsigned event = static_cast<unsigned>(entry->EventHash());
    return TestOrClaim_5dca70(held, event, 2);
}

void CareerSettings::SelectCareerRace(const char* name) {
    race::RaceDatabase* const held = CurrentRaces();
    const unsigned hash = HashString(name);
    auto* const entry = held->FindByEventHash(hash);
    auto* const selected = race::RaceDatabase::CreateCustomRace(CurrentRaces(), entry);
    CurrentRaces()->SelectCurrentRace(selected, 2);
    race::RaceDatabase::RetireCustomRace(CurrentRaces(), selected);
}

void CareerSettings::PublishCareerStartCar() {
    const unsigned key = str::HashUpperUnsigned(
        reinterpret_cast<const char*>(NFS_AT(rdata_008A1044)));
    const unsigned profile = Address(CurrentDatabase()->userProfile);
    Cell<Word>(profile + 0xa8u) = key;

    // The first store can alias the global or its selected-race index.
    volatile cFrontendDatabase* const database = CurrentDatabase();
    const unsigned index = database->field_18;
    // Keep native unsigned address arithmetic even for an unchecked index.
    const unsigned selectedCar = Address(database) +
        static_cast<unsigned>(offsetof(cFrontendDatabase, raceSettings)) +
        static_cast<unsigned>(offsetof(cFrontendDatabase::RaceSettingsRecord, field_10)) +
        index * static_cast<unsigned>(sizeof(cFrontendDatabase::RaceSettingsRecord));
    Cell<Word>(selectedCar) = key;
}

void CareerSettings::FinishCareerSelection() {
    if (Cell<Word>(NFS_AT(publishedGameFlow, 0x20)) == 3u) {
        CodeAt<TearDownFn>(0x006596e0u)(reinterpret_cast<void*>(NFS_AT(publishedGameFlow)));
    } else {
        CodeAt<TearDownFn>(0x00666fe0u)(reinterpret_cast<void*>(NFS_AT(publishedGameFlow)));
    }
}

void CareerSettings::MarkCareerTransition() {
    const unsigned frontEnd = Cell<Word>(NFS_AT(bss_0091CB20));
    Cell<unsigned char>(frontEnd + 0x2bu) = 1;
}

void NFS_THISCALL CareerSettings::ResumeCareer(CareerSettings* settings) {
    bool claimed = true;
    if (Cell<unsigned char>(NFS_AT(bss_00926126)) == 0) {
        claimed = IsVersionClaimed(reinterpret_cast<const char*>(NFS_AT(version16p2p1Token)));
    }

    bool wanted = false;
    if ((Cell<Word>(Address(settings) + 4u) & 0x4000u) == 0) {
        wanted = IsVersionClaimed(reinterpret_cast<const char*>(NFS_AT(rdata_0089DA50)));
    }

    if (Cell<unsigned char>(Address(settings) + 8u) == 0x10) {
        if (!claimed) {
            PublishCareerStartCar();
            const char* const name = CurrentRaces()->NextDDayRace();
            SelectCareerRace(name);
            if (str::Compare(name, reinterpret_cast<const char*>(NFS_AT(version16p1p0Token))) != 0) {
                MarkCareerTransition();
            }
        }
        FinishCareerSelection();
    } else if (wanted) {
        SelectCareerRace(reinterpret_cast<const char*>(NFS_AT(rdata_008A0490)));
        FinishCareerSelection();
        MarkCareerTransition();
    } else {
        FEManager::Current()->SetGarageType(2);
        volatile cFrontendDatabase* const database = CurrentDatabase();
        database->sessionMode = database->sessionMode & 0xfffffeffu;
    }

    volatile cFrontendDatabase* const database = CurrentDatabase();
    database->sessionMode = database->sessionMode | 1u;
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x0057f570, nfs::frontend::CareerSettings::ResumeCareer);
NFS_DIAGNOSTIC_CODE(0x0057f570, nfs::frontend::CareerSettings::ResumeCareer);

NFS_BIND_CODE(0x0056d7e0, nfs::frontend::CareerSettings::MarkVersionClaimed);
NFS_DIAGNOSTIC_CODE(0x0056d7e0, nfs::frontend::CareerSettings::MarkVersionClaimed);
