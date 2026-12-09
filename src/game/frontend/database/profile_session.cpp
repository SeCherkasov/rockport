#include "game/race/status/race_publication.h"
#include "game/frontend/map/marker_record_bank.h"
#include "game/frontend/database/frontend_database.h"
#include "game/attrib/profiles/user_profile.h"
#include "game/frontend/legacy/feplayercardb.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "game/race/database/race_database.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void DefaultUnlockData();
}
namespace nfs::straight {
void NFS_THISCALL ClearRun_576bd0(void* self);
}

namespace nfs::frontend {
namespace {
template<class T> volatile T& Cell(unsigned address) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(address);
}
unsigned Address(const void* pointer) { return reinterpret_cast<unsigned>(pointer); }
}

void cFrontendDatabase::PublishSecondaryProfileFields() {
    const unsigned sourceProfile = Cell<unsigned>(Address(this) + 0x14u);
    const unsigned currentProfile = Cell<unsigned>(Address(this) + 0x10u);
    const unsigned source = sourceProfile + 0x80u;
    const unsigned destination = currentProfile + 0x94u;
    // Hold both bases through all five interleaved reads and publications.
    // They may overlap one another or the database's profile pointer cells.
    for (unsigned offset = 0; offset < 20u; offset += 4u) {
        const unsigned word = Cell<unsigned>(source + offset);
        Cell<unsigned>(destination + offset) = word;
    }
}

unsigned cFrontendDatabase::WriteProfileImage(void* buffer, unsigned size) {
    auto* const profile = static_cast<volatile cFrontendDatabase*>(this)->userProfile;
    return profile->WriteImage(buffer, size);
}

bool cFrontendDatabase::ReadProfileSlot(unsigned char* buffer, unsigned size, int slot) {
    const unsigned slotBits = static_cast<unsigned>(slot);
    const unsigned profileCell = Address(this) + offsetof(cFrontendDatabase, userProfile)
                               + slotBits * sizeof(userProfile);
    auto* const profile = Cell<attrib::UserProfile*>(profileCell);
    if (slot == 0) return profile->ReadImage(buffer, size, 1, 0);
    const bool loaded = profile->ReadImage(buffer, size, 0, slotBits);
    // This publication follows the nonzero-slot load even when it failed.
    PublishSecondaryProfileFields();
    return loaded;
}

void cFrontendDatabase::ResetCurrentSessionProfile() {
    auto* const initialProfile = Cell<attrib::UserProfile*>(Address(this) + 0x10u);
    attrib::UserProfile::Default(initialProfile, 0, 1);
    DefaultRaceSettings(this);
    const unsigned defaultCar = FEPlayerCarDB::DefaultCarKey();
    auto* const currentProfile = static_cast<volatile cFrontendDatabase*>(this)->userProfile;
    currentProfile->SetDefaultCar(defaultCar);
    Cell<unsigned char>(Address(this) + 4u) = 0;
    auto* const freshProfile = static_cast<volatile cFrontendDatabase*>(this)->userProfile;
    FEPlayerCarDB::Reset(&freshProfile->carDatabase);
}

void cFrontendDatabase::ClearSessionUnlockState() {
    const unsigned session = Cell<unsigned>(NFS_AT(bss_0091CB20));
    Cell<unsigned char>(session + 0x24u) = 0;
    DefaultUnlockData();
    const unsigned table = ::nfs::frontend::CareerMarkerRecordAddress();
    // Native clears 63 groups of three DWORDs before notifying the table.
    for (unsigned offset = 0; offset < 0x2f4u; offset += 12u) {
        Cell<unsigned>(table + offset) = 0;
        Cell<unsigned>(table + offset + 4u) = 0;
        Cell<unsigned>(table + offset + 8u) = 0;
    }
    straight::ClearRun_576bd0(reinterpret_cast<void*>(table));
}

void cFrontendDatabase::ResetSessionManagers() {
    auto* const raceDatabase = Cell<race::RaceDatabase*>(::nfs::race::PublishedRaceDatabase::Address());
    if (raceDatabase != nullptr) raceDatabase->ResetScores();
    auto* const gameplay = attrib::GameplayManager::Current();
    if (gameplay != nullptr) gameplay->Reset();
}

void NFS_THISCALL cFrontendDatabase::EndSession(cFrontendDatabase* self) {
    self->ResetCurrentSessionProfile();
    self->ClearSessionUnlockState();
    self->ResetSessionManagers();
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x005ab9c0, nfs::frontend::cFrontendDatabase::EndSession);
NFS_DIAGNOSTIC_CODE(0x005ab9c0, nfs::frontend::cFrontendDatabase::EndSession);
