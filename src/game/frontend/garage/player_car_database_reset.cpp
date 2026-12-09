#include "game/attrib/database/current_database.h"
#include "game/car/render/preset_car_catalog.h"
#include "game/attrib/collections/collection_handle.h"
#include "game/frontend/legacy/feplayercardb.h"
#include "game/frontend/garage/player_car_database_records.h"
#include "game/attrib/database/attribute_entries.h"
#include "game/string/string.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"

namespace nfs::str { unsigned HashUpperUnsigned(const char*); }
namespace nfs::frontend {
namespace {
using Tick = void();
typedef unsigned __attribute__((may_alias)) Word;
constexpr unsigned CollectionClass = 0x4a97ec8fu;
constexpr unsigned WideRowsOffset = 0xfa0u;
constexpr unsigned CareerRowsOffset = 0x8728u;
static_assert(WideRowsOffset + offsetof(PlayerCarWideRow, index) == 0x1134);

unsigned Address(const void* base, unsigned offset) {
    return reinterpret_cast<unsigned>(base) + offset; // Native DWORD arithmetic.
}
void WriteWord(void* base, unsigned offset, unsigned value) {
    *reinterpret_cast<volatile Word*>(Address(base, offset)) = value;
}
unsigned char ReadByte(const void* base) {
    return *static_cast<const volatile unsigned char*>(base);
}
bool OwnsData(const attrib::CollectionHandle& handle) {
    return (ReadByte(&handle.flags) & 1u) != 0; // Native byte, not full flagsWORD.
}
const char* CareerStart() {
    return reinterpret_cast<const char*>(NFS_AT(rdata_008A1044));
}

// 0x00590DE2..0x00590E5C -- the first inlined predicate over the hash.
inline bool FirstAccepts(unsigned hash) {
    return hash == 0x02d642b8u || hash == 0x03d3401au || hash == 0x03d8a6d1u ||
           hash == 0x363a1feau || hash == 0x54653c71u || hash == 0x54655133u ||
           hash == 0x582f21d9u || hash == 0x634d1bd2u || hash == 0xe1075862u ||
           hash == 0xe115ead0u;
}

// 0x00590E0B..0x00590E89 -- the second, over its own copy of the same hash.
// The two ranges are runs of adjacent case labels MSVC folded.
inline bool SecondAccepts(unsigned hash) {
    return (hash >= 0x0000965fu && hash <= 0x00009666u) ||
           (hash >= 0x0013624eu && hash <= 0x00136253u) ||
           hash == 0x03a94520u || hash == 0x2cf370f0u || hash == 0x2cf385b2u ||
           hash == 0x34498eb2u || hash == 0xcb6aaf2fu;
}


struct DatabaseReset {
    FEPlayerCarDB* database;
    attrib::CollectionHandle handle;
    attrib::CollectionHandle referenced;
    volatile int state = -1;

    static volatile PlayerCarRecord& Published(PlayerCarRecord* record) { return *record; }
    PlayerCarRecord* Record(unsigned index) {
        return reinterpret_cast<PlayerCarRecord*>(Address(database, index * sizeof(PlayerCarRecord)));
    }
    static void Unwind(void* payload) {
        auto& reset = *static_cast<DatabaseReset*>(payload);
        while (reset.state >= 0) {
            const int credit = reset.state;
            reset.state = credit < 2 ? -1 : 1; // Own map8D49E8; disarm before action.
            if (credit == 0) attrib::HandleRelease(&reset.handle);
            else if (credit == 1) ::nfs::attrib::HandleRelease(reinterpret_cast<::nfs::attrib::CollectionHandle*>(&reset.handle));
            else if (credit == 2) attrib::HandleRelease(&reset.referenced);
            else ::nfs::attrib::HandleRelease(reinterpret_cast<::nfs::attrib::CollectionHandle*>(&reset.referenced));
        }
    }

    void ClearTables() {
        for (unsigned index = 0; index < 200; ++index) Published(Record(index)).key = 0xffffffffu;
        for (unsigned index = 0; index < 75; ++index) {
            auto* const row = reinterpret_cast<volatile PlayerCarWideRow*>(Address(
                database, WideRowsOffset + index * sizeof(PlayerCarWideRow)));
            row->index = 0xffu; // Native base+1134, the index field of row0 at FA0.
        }
        for (unsigned index = 0; index < 25; ++index) {
            auto* const row = reinterpret_cast<volatile PlayerCarCareerRow*>(Address(
                database, CareerRowsOffset + index * sizeof(PlayerCarCareerRow)));
            row->index = 0xffu;
        }
    }
    void SeedCareerStart() {
        PlayerCarRecord* const record = FEPlayerCarDB::CreatePresetCar(database, CareerStart());
        Published(record).key = 0x12345678u; // Native has no null test here.
        Published(record).mask = 0x000f0020u;
    }
    void RegisterPresets() {
        int length = __builtin_bit_cast(int, car::GetNumPresetCars());
        if (length <= 0) return;
        int index = 0;
        do {
            void* const preset = car::GetPresetCarAt(static_cast<unsigned>(index));
            const char* const name = reinterpret_cast<const char*>(Address(preset, 0x28));
            if (FirstAccepts(str::HashUpperUnsigned(name)) ||
                SecondAccepts(str::HashUpperUnsigned(name))) {
                PlayerCarRecord* const record = FEPlayerCarDB::CreatePresetCar(database, name);
                if (record != nullptr) Published(record).mask = 0x000f0008u;
            } else if (str::CompareNoCase(name, CareerStart()) == 0 ||
                       ReadByte(reinterpret_cast<const void*>(NFS_AT(bss_00926129))) != 0) {
                FEPlayerCarDB::CreatePresetCar(database, name);
            }
            CodeAt<Tick>(0x0066b910u)();
            ++index;
            length = __builtin_bit_cast(int, car::GetNumPresetCars());
        } while (index < length);
    }

    void FillFirstFreeRecord() {
        unsigned index = 0;
        for (; index < 200; ++index)
            if (Published(Record(index)).key == 0xffffffffu) break;
        if (index == 200) return;
        PlayerCarRecord* const record = Record(index);
        record->RefreshFlags();
        Published(record).key = index;
        if (Opaque(record) == nullptr) return;
        Published(record).unk_04 = attrib::HandleGetCollectionKey(&referenced);
        Published(record).unk_08 = attrib::HandleGetCollectionKey(&handle);
        record->RefreshFlags();
    }
    void PopulateReferencedCollection() {
        void* reference = attrib::GetValuePtr(&handle, 0x85885722u, 0);
        if (reference == nullptr) reference = attrib::DefaultValuePtr(0xc);
        referenced.InitializeFromRef(static_cast<attrib::CollectionRef*>(reference), 0, nullptr);
        const bool needsBase = static_cast<volatile attrib::CollectionHandle*>(&referenced)->base == 0;
        state = 2; // Native590F5E base read precedes state2 at590F62.
        if (needsBase) static_cast<volatile attrib::CollectionHandle*>(&referenced)->base =
            reinterpret_cast<unsigned>(attrib::DefaultValuePtr(0x5c));
        const unsigned base = static_cast<volatile attrib::CollectionHandle*>(&handle)->base;
        const char* const text = *reinterpret_cast<const char* const volatile*>(Address(
            reinterpret_cast<const void*>(base), 0x1c));
        state = 3; // Text pointer is held before the enabled-attribute callback.
        void* enabled = attrib::GetValuePtr(&handle, 0xf099b6acu, 0);
        if (enabled == nullptr) enabled = attrib::DefaultValuePtr(1);
        if ((ReadByte(enabled) != 0 ||
             ReadByte(reinterpret_cast<const void*>(NFS_AT(bss_00926127))) != 0) &&
            text != nullptr && ReadByte(text) != 0 && !OwnsData(handle)) {
            FillFirstFreeRecord();
        }
        CodeAt<Tick>(0x0066b910u)();
        state = 1;
        attrib::HandleRelease(&referenced);
    }
    void PopulateCollections() {
        void* const attributeDatabase = static_cast<attrib::Database* const volatile&>(::nfs::attrib::CurrentDatabase());
        void* const type = attrib::DatabaseFindClass(attributeDatabase, CollectionClass);
        unsigned key = attrib::ClassFirstCollectionKey(type);
        while (key != 0) {
            attrib::HandleInit(&handle, attrib::FindCollection(CollectionClass, key), 0, nullptr);
            const bool needsBase = static_cast<volatile attrib::CollectionHandle*>(&handle)->base == 0;
            state = 0; // Native590F0A read precedes state0 at590F0E.
            if (needsBase) static_cast<volatile attrib::CollectionHandle*>(&handle)->base =
                reinterpret_cast<unsigned>(attrib::DefaultValuePtr(0x50));
            const bool ownsData = OwnsData(handle);
            state = 1; // Native590F22 byte read precedes state1 at590F27.
            if (!ownsData) PopulateReferencedCollection();
            key = attrib::ClassNextCollectionKey(type, key);
            state = -1;
            attrib::HandleRelease(&handle);
        }
    }
    void ClearCounters() {
        WriteWord(database, 0x8ca0, 0);
        static_cast<volatile FEPlayerCarDB*>(database)->field_8ca4 = 0;
        static_cast<volatile FEPlayerCarDB*>(database)->field_8ca6 = 0;
        WriteWord(database, 0x8ca8, 0);
        WriteWord(database, 0x8cac, 0);
        WriteWord(database, 0x8cb8, 0);
        WriteWord(database, 0x8cb0, 0);
        WriteWord(database, 0x8cbc, 0);
        WriteWord(database, 0x8cb4, 0);
        WriteWord(database, 0x8cc0, 0);
        WriteWord(database, 0x8cc4, 0);
    }
    static void Reset(void* payload) {
        auto& reset = *static_cast<DatabaseReset*>(payload);
        reset.ClearTables();
        reset.SeedCareerStart();
        reset.RegisterPresets();
        reset.PopulateCollections();
        reset.ClearCounters();
    }
};
} // namespace

// Whole590D40..59109F: ordinary thiscall0/formal void; no physical EAX promise.
void NFS_THISCALL FEPlayerCarDB::Reset(FEPlayerCarDB* self) {
    DatabaseReset reset;
    reset.database = self;
    platform::RunWithRuntimeCleanup(DatabaseReset::Reset, DatabaseReset::Unwind, &reset);
}
} // namespace nfs::frontend

NFS_BIND_CODE(0x00590d40, nfs::frontend::FEPlayerCarDB::Reset);
NFS_DIAGNOSTIC_CODE(0x00590d40, nfs::frontend::FEPlayerCarDB::Reset);
