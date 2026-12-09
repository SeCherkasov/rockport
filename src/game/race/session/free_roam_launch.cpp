#include "game/race/status/race_publication.h"
#include "game/race/session/session_race_settings.h"
#include "game/race/parameters/custom_race.h"
#include "game/race/database/race_database.h"
#include "game/frontend/legacy/rideinfo.h"
#include "game/frontend/legacy/driverinfo.h"
#include "game/frontend/database/frontend_database.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// 0x005A3590, 497 bytes; sole caller 0x00735B60 ignores the void reply.
// The native frame aligns its 0x310/0x360 racer scratch blocks to sixteen.
// Named settings publication precedes overlapping indexed choice writes;
// both loops reread the signed limit after each iteration.

namespace nfs::race {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

signed char FreeRoamKind(const SessionRaceSettings& settings, unsigned index) {
    return *reinterpret_cast<const signed char*>(
        reinterpret_cast<const unsigned char*>(&settings) + 0x34u + index);
}

}  // namespace

// Keep the source handle across publication and record callbacks; contexts
// used by the later stages are deliberately looked up again where observed.
void SessionRaceSettings::LaunchFreeRoam() {
    void* ctx = NFS_OBJ(bss_0091CF90, .field_00);
    void* const handle = reinterpret_cast<::nfs::race::RaceDatabase*>(Global<void*>(::nfs::race::PublishedRaceDatabase::Address()))->FindByEventHash(__builtin_bit_cast(unsigned, At<void*>(ctx, 0x18c)));

    ctx = NFS_OBJ(bss_0091CF90, .field_00);
    const int limit = PublishFreeRoamSettings(ctx);
    BuildFreeRoamEntries(limit);
    CreateAndSelectFreeRoamRace(handle);
}

int SessionRaceSettings::PublishFreeRoamSettings(void* ctx) {
    auto& settings = Current();
    settings.unk_44 = 1u;
    settings.trackCode = 0x7d0u;
    settings.unk_4 = At<unsigned char>(ctx, 0x191);
    settings.unk_8 = 1u;
    settings.unk_c = 0x3f000000u;
    settings.unk_14 = 0u;
    settings.unk_18 = 0u;

    if (At<unsigned>(ctx, 0x168) == 1u) {
        settings.lapCount = At<unsigned char>(ctx, 0x190);
    } else {
        settings.lapCount = 1u;
    }

    settings.unk_24 = 1u;
    settings.unk_28 = 0u;
    settings.unk_36 = 1u;
    settings.unk_5c = 0u;
    settings.unk_54 = 0u;
    settings.unk_34 = 1u;
    settings.unk_50 =
        (At<unsigned char>(ctx, 0x192) != 0u) ? 9u : 0u;
    settings.unk_35 = 2u;
    settings.unk_64 = 0x3f800000u;
    settings.unk_68 = 0x3f800000u;
    settings.unk_78 = 0u;

    int limit = 0;
    int index = 0;
    do {
        StoreStartupEntryIndex(static_cast<unsigned>(index),
                               At<signed char>(ctx, 0x0c + static_cast<unsigned>(index)));
        limit = __builtin_bit_cast(int, static_cast<volatile SessionRaceSettings&>(settings).unk_24);
        ++index;
    } while (index < limit);
    return limit;
}

void SessionRaceSettings::BuildFreeRoamEntries(int limit) {
    auto& settings = Current();
    if (limit > 0) {
        alignas(16) unsigned char small[0x310];
        alignas(16) unsigned char entry[0x360];

        int slot = 0;
        do {
            frontend::RideInfo::Initialize(
                reinterpret_cast<frontend::RideInfo*>(small), ~0u, 0, 0u, 0u);
            frontend::cFrontendDatabase::BuildRideForPlayerContext(
                static_cast<frontend::cFrontendDatabase*>(NFS_OBJ(bss_0091CF90, .field_00)), slot, small);

            const int kind = FreeRoamKind(settings, static_cast<unsigned>(slot));
            frontend::DriverInfo::Build(
                reinterpret_cast<frontend::DriverInfo*>(entry), slot, 1, small,
                reinterpret_cast<const char*>(NFS_AT(rdata_008A2744)), -2, 0u, kind);

            limit = __builtin_bit_cast(int, settings.unk_24);
            ++slot;
        } while (slot < limit);
    }
}

void SessionRaceSettings::CreateAndSelectFreeRoamRace(void* handle) {
    void* const session = ::nfs::race::RaceDatabase::CreateCustomRace(reinterpret_cast<::nfs::race::RaceDatabase*>(Global<void*>(::nfs::race::PublishedRaceDatabase::Address())), reinterpret_cast<::nfs::race::RaceParameters*>(handle));

    static_cast<::nfs::race::CustomRace*>(session)->SetOpponentCount(0u);
    CustomRace::SetCopsEnabled(static_cast<CustomRace*>(session), 0u);
    ::nfs::race::CustomRace::SetTrafficDensity(
        static_cast<::nfs::race::CustomRace*>(session), 0);

    void* const settled = NFS_OBJ(bss_0091CF90, .field_00);
    unsigned pick = 1u;
    if (At<unsigned>(settled, 0x168) == 1u) {
        pick = At<unsigned char>(settled, 0x190);
    }
    CustomRace::SetLapCount(static_cast<CustomRace*>(session), pick);

    static_cast<::nfs::race::CustomRace*>(session)->SetReversed(
        (At<unsigned char>(NFS_OBJ(bss_0091CF90, .field_00), 0x191) != 0u) ? 1u : 0u);

    reinterpret_cast<::nfs::race::RaceDatabase*>(Global<void*>(::nfs::race::PublishedRaceDatabase::Address()))->SelectCurrentRace(reinterpret_cast<::nfs::race::RaceParameters*>(session), 1);
    ::nfs::race::RaceDatabase::RetireCustomRace(reinterpret_cast<::nfs::race::RaceDatabase*>(Global<void*>(::nfs::race::PublishedRaceDatabase::Address())), session);
}

}  // namespace nfs::race

NFS_BIND_CODE(0x005a3590, nfs::race::SessionRaceSettings::LaunchFreeRoam);
NFS_DIAGNOSTIC_CODE(0x005a3590, nfs::race::SessionRaceSettings::LaunchFreeRoam);
