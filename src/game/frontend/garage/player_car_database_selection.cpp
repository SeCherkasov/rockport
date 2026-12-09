#include "game/net/accounts/persona_record_cache.h"
#include "game/frontend/garage/car_viewer.h"
#include "game/frontend/legacy/feplayercardb.h"
#include "game/frontend/garage/player_car_database_records.h"
#include "game/frontend/legacy/rideinfo.h"
#include "game/attrib/collections/collection_handle.h"
#include "game/attrib/database/attribute_entries.h"
#include "core/hook.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void* NFS_THISCALL RecordAt_56dbe0(void*, int);
void* NFS_THISCALL RecordAt_56ecf0(void*, int);
unsigned NFS_THISCALL NameHash_591160(void*);
}
namespace nfs::sweep13 { void* GetSingleton_796d30(); }

namespace nfs::frontend {
namespace {
template<class T> T Read(const void* object, unsigned offset) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<const volatile Aliased*>(
        reinterpret_cast<unsigned>(object) + offset);
}
template<class T> void Write(void* object, unsigned offset, T value) {
    typedef T Aliased __attribute__((may_alias));
    *reinterpret_cast<volatile Aliased*>(reinterpret_cast<unsigned>(object) + offset) = value;
}
void* CurrentContext() {
    return Read<void*>(reinterpret_cast<const void*>(NFS_AT(bss_0091CF90)), 0);
}
FEPlayerCarDB* PrimaryDatabase() {
    return reinterpret_cast<FEPlayerCarDB*>(
        reinterpret_cast<unsigned>(Read<void*>(CurrentContext(), 0x10)) + 0x414u);
}

struct DefaultCarQuery {
    attrib::CollectionHandle frontend;
    attrib::CollectionRef reference;
    attrib::CollectionHandle vehicle;
    volatile int state = -1;
    unsigned result = 0;

    static void Unwind(void* payload) {
        auto& query = *static_cast<DefaultCarQuery*>(payload);
        // Own FuncInfo8D4018/map8D4000: 2→1 vehicle,1→0 reference,0→−1 frontend.
        // Disarm each credit before invoking its exact native unwind action.
        while (query.state >= 0) {
            const int credit = query.state;
            query.state = credit - 1;
            using Destroy = void NFS_THISCALL(void*);
            if (credit == 2) ::nfs::attrib::HandleRelease(reinterpret_cast<::nfs::attrib::CollectionHandle*>(&query.vehicle));
            else if (credit == 1) CodeAt<Destroy>(0x004aa9a0u)(&query.reference);
            else ::nfs::attrib::HandleRelease(reinterpret_cast<::nfs::attrib::CollectionHandle*>(&query.frontend));
        }
    }

    unsigned ResolveVehicleCollection(FEPlayerCarDB*& database) {
        using BindFrontend = void* NFS_THISCALL(void*, unsigned, unsigned, unsigned);
        using BindVehicle = void* NFS_THISCALL(void*, void*, unsigned, unsigned);
        CodeAt<BindFrontend>(0x0051e1a0u)(&frontend, 0xeec2271au, 0, 0);
        state = 0;
        Write<unsigned>(&reference, 0, 0);
        Write<unsigned>(&reference, 4, 0);
        Write<unsigned>(&reference, 8, 0);
        const unsigned layout = Read<unsigned>(&frontend, 8);
        database = PrimaryDatabase(); // Held before reference assignment callbacks.
        state = 1;
        reference.AssignFrom(reinterpret_cast<const attrib::CollectionRef*>(layout + 0xcu));
        CodeAt<BindVehicle>(0x00564d80u)(&vehicle, &reference, 0, 0);
        state = 2;
        return ::nfs::attrib::HandleGetCollectionKey(&vehicle);
    }

    void FindFirstRecord(FEPlayerCarDB* database, unsigned collection) {
        for (unsigned index = 0; index < 200; ++index) {
            const auto* record = reinterpret_cast<const volatile PlayerCarRecord*>(
                reinterpret_cast<unsigned>(database) + index * sizeof(PlayerCarRecord));
            if (record->key != 0xffffffffu && record->unk_08 == collection) {
                result = record->key;
                return;
            }
        }
    }

    void ReleaseResolvedHandles() {
        state = 1;
        attrib::HandleRelease(&vehicle);
        const bool hasReference = Read<void*>(&reference, 8) != nullptr;
        state = 0; // Native reads the reference before disarming its credit.
        if (hasReference) {
            reference.Release();
        }
        state = -1;
        attrib::HandleRelease(&frontend);
    }

    static void Run(void* payload) {
        auto& query = *static_cast<DefaultCarQuery*>(payload);
        FEPlayerCarDB* database;
        const unsigned collection = query.ResolveVehicleCollection(database);
        query.FindFirstRecord(database, collection);
        query.ReleaseResolvedHandles();
    }
};

struct ShownCarChoice { bool keepCurrent; unsigned key; };
ShownCarChoice ChooseShownCar(FEPlayerCarDB* database, unsigned current) {
    using Filter = bool NFS_THISCALL(void*, unsigned);
    using Unlocked = bool(int, unsigned, int);
    unsigned chosen = 0xffffffffu;
    for (int index = 0; index < 200; ++index) {
        void* const car = RecordAt_56ecf0(database, index);
        if (Read<unsigned>(car, 0) == 0xffffffffu)
            continue;
        if (!CodeAt<Filter>(0x0056f180u)(car, 0xf000fu))
            continue;
        if (!CodeAt<Unlocked>(0x0058a9f0u)(7, Read<unsigned>(car, 0), 0))
            continue;
        if (Read<unsigned>(car, 0) == current)
            return {true, chosen};
        if (chosen == 0xffffffffu &&
            CodeAt<Filter>(0x0056f180u)(car, 0xf0001u) &&
            NameHash_591160(car) == 0x7a145139u)
            chosen = Read<unsigned>(car, 0);
    }
    return {false, chosen};
}

void PublishShownCar(FEPlayerCarDB* database, unsigned key) {
    void* const record = RecordAt_56dbe0(CurrentContext(), 0xb);
    alignas(4) unsigned char ride[0x310];
    Write<unsigned>(record, 0x10, key);
    RideInfo::Initialize(reinterpret_cast<RideInfo*>(ride), 0xffffffffu, 0, 0, 0);
    FEPlayerCarDB::BuildRideForPlayer(database, key, 0, ride);
    ::nfs::frontend::CarViewer::SetRideInfo(ride, 1, 0);
    ::nfs::net::PersonaRecordCache::PublishCarParameters(static_cast<::nfs::net::PersonaRecordCache::Storage*>(sweep13::GetSingleton_796d30()));
}
} // namespace

unsigned FEPlayerCarDB::DefaultCarKey() {
    DefaultCarQuery query;
    platform::RunWithRuntimeCleanup(DefaultCarQuery::Run, DefaultCarQuery::Unwind, &query);
    return query.result;
}

void FEPlayerCarDB::SelectShownCar() {
    void* const currentRecord = RecordAt_56dbe0(CurrentContext(), 0xb);
    FEPlayerCarDB* const database = PrimaryDatabase();
    // Native5132AA..5132B3 loads the fresh profile before reading this key.
    const unsigned current = Read<unsigned>(currentRecord, 0x10);
    const ShownCarChoice choice = ChooseShownCar(database, current);
    if (!choice.keepCurrent)
        PublishShownCar(database, choice.key);
}
} // namespace nfs::frontend

NFS_BIND_CODE(0x0057fb50, nfs::frontend::FEPlayerCarDB::DefaultCarKey);
NFS_DIAGNOSTIC_CODE(0x0057fb50, nfs::frontend::FEPlayerCarDB::DefaultCarKey);
NFS_BIND_CODE(0x00513290, nfs::frontend::FEPlayerCarDB::SelectShownCar);
NFS_DIAGNOSTIC_CODE(0x00513290, nfs::frontend::FEPlayerCarDB::SelectShownCar);
