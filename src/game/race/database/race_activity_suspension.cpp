#include "game/race/status/race_publication.h"
#include "game/race/database/race_database.h"
#include "game/race/activities/gameplay_activity.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::file {
void NFS_THISCALL PublishNamedRecord_5f6ba0(void* object, int finish);
}
namespace nfs::race {
namespace {
RaceDatabase* CurrentBinDatabase() {
    return *reinterpret_cast<RaceDatabase* volatile*>(::nfs::race::PublishedRaceDatabase::Address());
}
GameplayActivity* FindBinActivity(RaceBin& bin) {
    // Native 5F780E holds the manager before the collection-key callback.
    auto* const manager = ::nfs::attrib::GameplayManager::Current();
    const unsigned key = bin.attributes.Key();
    return reinterpret_cast<GameplayActivity*>(manager->LookupEntry(key));
}
void SuspendRunningBin(RaceBin& bin) {
    GameplayActivity* const activity = FindBinActivity(bin);
    if (activity == nullptr ||
        static_cast<volatile GameplayActivity*>(activity)->running == 0) return;
    // Publish can modify the registry/database; suspend the captured activity.
    file::PublishNamedRecord_5f6ba0(activity, 0);
    activity->Suspend();
}
}  // namespace

void RaceDatabase::SuspendActiveBinActivities() {
    RaceDatabase* database = CurrentBinDatabase();
    unsigned count = static_cast<volatile RaceDatabase*>(database)->binCount;
    unsigned index = 0;
    unsigned byteOffset = 0;
    while (index < count) {
        RaceBin* const base = static_cast<volatile RaceDatabase*>(database)->bins;
        const unsigned address = reinterpret_cast<unsigned>(base) + byteOffset;
        // Native ADD/JE tests the wrapped element address, not the array base.
        if (address != 0) SuspendRunningBin(*reinterpret_cast<RaceBin*>(address));
        database = CurrentBinDatabase();
        count = static_cast<volatile RaceDatabase*>(database)->binCount;
        ++index;
        byteOffset += sizeof(RaceBin);
    }
}

// 0x005F77F0: cdecl without formal arguments, bare RET, no EH credit.
void SuspendActive_5f77f0() {
    RaceDatabase::SuspendActiveBinActivities();
}
}  // namespace nfs::race
NFS_BIND_CODE(0x005f77f0, nfs::race::SuspendActive_5f77f0);
NFS_DIAGNOSTIC_CODE(0x005f77f0, nfs::race::SuspendActive_5f77f0);
