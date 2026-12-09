#include "game/frontend/legacy/feplayercardb.h"
#include "game/frontend/garage/player_car_database_records.h"
#include "game/frontend/legacy/rideinfo.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::str { unsigned HashUpperUnsigned(const char*); }

namespace nfs::frontend {
namespace {
using Pointer __attribute__((may_alias)) = void*;
static_assert(offsetof(PlayerCarRecord, wideIndex) == 0x10);

FEPlayerCarDB* HoldPrimaryDatabase() {
    auto* const context = *reinterpret_cast<Pointer const volatile*>(NFS_AT(bss_0091CF90));
    auto* const profile = *reinterpret_cast<Pointer const volatile*>(
        reinterpret_cast<unsigned>(context) + 0x10u);
    return reinterpret_cast<FEPlayerCarDB*>(reinterpret_cast<unsigned>(profile) + 0x414u);
}

void BuildLookupRide(FEPlayerCarDB* database, unsigned key, void* ride) {
    RideInfo::Initialize(reinterpret_cast<RideInfo*>(ride), 0xffffffffu, 0, 0, 0);
    // The original builds this ride before resolving the customization row.
    // Its side effects remain required even though the ride is not returned.
    FEPlayerCarDB::BuildRideForPlayer(database, key, 0, ride);
}

PlayerCarWideRow* ResolveCustomizationRow(FEPlayerCarDB* database, unsigned key) {
    auto* const record = FEPlayerCarDB::LookupRecord(database, key);
    // Native6EA66D zero-extends this BYTE into the whole outgoing index word.
    const unsigned index = static_cast<volatile PlayerCarRecord*>(record)->wideIndex;
    return FEPlayerCarDB::WideRowByIndex(database, static_cast<unsigned char>(index));
}
} // namespace

PlayerCarWideRow* FEPlayerCarDB::CustomizationForName(const char* name) {
    // Hold the database before hashing; all later callbacks use this owner.
    FEPlayerCarDB* const database = HoldPrimaryDatabase();
    const unsigned key = str::HashUpperUnsigned(name);
    alignas(4) unsigned char ride[0x310];
    BuildLookupRide(database, key, ride);
    // Keep the scratch ride alive through both lookups, as in the whole native
    // operation. There is no normal or unwind ride-destruction call here.
    return ResolveCustomizationRow(database, key);
}
} // namespace nfs::frontend

NFS_BIND_CODE(0x006ea620, nfs::frontend::FEPlayerCarDB::CustomizationForName);
NFS_DIAGNOSTIC_CODE(0x006ea620, nfs::frontend::FEPlayerCarDB::CustomizationForName);
