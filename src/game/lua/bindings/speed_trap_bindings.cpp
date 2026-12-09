#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/sim/interface_index_storage.h"
#include "game/race/status/race_publication.h"
#include "game/lua/bindings/speed_trap_bindings.h"
#include "game/lua/bindings/script_career_race.h"
#include "game/lua/bindings/photo_screen.h"
#include "game/lua/bindings/binding_event_messages.h"
#include "game/attrib/database/attribute_entries.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "game/attrib/vaults/gameplay_records.h"
#include "game/race/parameters/race_parameters.h"
#include "game/race/status/race_status.h"
#include "game/sim/interface_registry.h"
#include "core/opaque.h"
#include "game/lua/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include <cstddef>

namespace nfs::race {
void* NFS_THISCALL FindRecordByPairValue_5e8b20(void*, const void*);
}
namespace nfs::attrib {
float NFS_THISCALL GSpeedTrap_GetBounty(const void*);
void* DefaultValuePtr(unsigned);
}
namespace nfs::math {
template<unsigned Count, unsigned Values, unsigned Tags, unsigned Source>
void NFS_THISCALL FillCountedSlot(void*, unsigned, float);
}
namespace nfs::message { void* NFS_THISCALL Post_654af0(void*, unsigned); }
namespace nfs::frontend { unsigned FindOrFallback(unsigned); }
namespace nfs::str { int Format(char*, const char*, ...); unsigned Hash(const char*); }

namespace nfs::lua {
namespace {
struct __attribute__((may_alias)) GameplayInstance {
    unsigned unk_00;
    attrib::CollectionHandle attributes;
};
static_assert(offsetof(GameplayInstance, attributes) == 4);
struct __attribute__((may_alias)) RacerReference {
    unsigned unk_00[2];
    unsigned volatile handle;
};
static_assert(offsetof(RacerReference, handle) == 8);
struct __attribute__((may_alias)) PlayerList {
    unsigned unk_00;
    void** volatile first;
    unsigned unk_08;
    int volatile count;
};
static_assert(offsetof(PlayerList, first) == 4);
static_assert(offsetof(PlayerList, count) == 12);
struct Object;
using ObjectQuery = void* NFS_THISCALL(Object*);
using ObjectTest = unsigned NFS_THISCALL(Object*);
using PostText = void NFS_THISCALL(Object*, const char*, unsigned, unsigned,
                                 unsigned, unsigned, unsigned);
struct ObjectTable {
    unsigned unk_00;
    ObjectQuery* volatile object;
    unsigned unk_08[6];
    ObjectQuery* volatile owner;
    unsigned unk_24[31];
    ObjectTest* volatile suppressed;
};
struct __attribute__((may_alias)) Object {
    ObjectTable* volatile table;
    sim::InterfaceRegistry* volatile interfaces;
};
static_assert(offsetof(ObjectTable, object) == 4);
static_assert(offsetof(ObjectTable, owner) == 0x20);
static_assert(offsetof(ObjectTable, suppressed) == 0xa0);
static_assert(offsetof(Object, interfaces) == 4);
struct MessageSinkTable { unsigned unk_00; PostText* volatile post; };
struct __attribute__((may_alias)) MessageSink { MessageSinkTable* volatile table; };
struct __attribute__((may_alias)) DisplaySettings {
    unsigned char unk_00[0x3b];
    unsigned char volatile metric;
};
struct __attribute__((may_alias)) Hud {
    unsigned unk_00[4];
    DisplaySettings* volatile settings;
};
static_assert(offsetof(Hud, settings) == 0x10);
static_assert(offsetof(DisplaySettings, metric) == 0x3b);

race::RaceStatus* CurrentRace() {
    return *reinterpret_cast<race::RaceStatus* volatile*>(::nfs::race::PublishedRaceStatus::Address());
}
attrib::GameplayManager* Manager() {
    return ::nfs::attrib::GameplayManager::Current();
}
unsigned Collection(void* instance) {
    return attrib::HandleGetCollectionKey(&static_cast<GameplayInstance*>(instance)->attributes);
}
attrib::SpeedTrapRecord* FirstTrap() {
    return Manager()->FirstSpeedTrap(1, 0);
}
attrib::SpeedTrapRecord* NextTrap(attrib::SpeedTrapRecord* record) {
    return Manager()->NextSpeedTrap(record, 1, 0);
}

// Native keeps the original subject/speed and racer handle before collection
// resolution, then uses the fresh incoming speed after delivery and tracking.
void DeliverTriggered(void* subject, unsigned racerHandle, unsigned speed) {
    unsigned payload[3];
    payload[2] = speed;
    payload[1] = racerHandle;
    ScriptSpeedTrap::StoreCollection(&payload[0], subject);
    unsigned storage[7];
    void* const built = BindingEventMessages::SpeedTrap(storage, payload[0], payload[1], payload[2]);
    message::Post_654af0(built, 0x20d60dbfu);
}

void RecordRaceResult(GameplayInstance* definition, volatile unsigned* arguments,
                      unsigned scaled) {
    auto* const parameters = static_cast<race::RaceParameters*>(
        static_cast<volatile race::RaceStatus*>(CurrentRace())->parameters);
    // Native5DCC70 is the already-proven attributes word at parameters+8.
    auto* const gameplay = static_cast<volatile race::RaceParameters*>(parameters)->attributes;
    unsigned index = 0;
    while (index < attrib::ValueCount<0x822179d1u>(gameplay)) {
        void* record = attrib::GetValuePtr(gameplay, 0x822179d1u, index);
        if (record == nullptr) record = attrib::DefaultValuePtr(4);
        const unsigned entryKey = *static_cast<volatile unsigned*>(record);
        const unsigned definitionKey = attrib::HandleGetCollectionKey(&definition->attributes);
        if (entryKey == definitionKey) {
            void* const racer = reinterpret_cast<void*>(arguments[2]);
            void* const info = race::FindRecordByPairValue_5e8b20(CurrentRace(), racer);
            if (info != nullptr)
                math::FillCountedSlot<0x74, 0x78, 0xb8, 0x10>(info, index,
                    __builtin_bit_cast(float, scaled));
        }
        ++index;
    }
}

void ShowNotification(volatile unsigned* arguments) {
    auto* const racer = reinterpret_cast<Object*>(arguments[2]);
    ObjectTable* const racerTable = racer->table;
    auto* const holder = static_cast<Object*>(racerTable->owner(racer));
    if (holder == nullptr) return;
    ObjectTable* const holderTable = holder->table;
    auto* const owner = static_cast<Object*>(holderTable->owner(holder));
    auto* const sink = static_cast<MessageSink*>(owner->interfaces->Find(CodeAddress(0x005650b0u)));
    if (sink == nullptr) return;

    auto* const hud = *reinterpret_cast<Hud* volatile*>(NFS_AT(bss_0091CF90));
    const float speed = __builtin_bit_cast(float, arguments[3]);
    DisplaySettings* const settings = hud->settings;
    unsigned unit;
    long double displayed;
    if (settings->metric == 0) {
        displayed = static_cast<long double>(speed) *
            *reinterpret_cast<const volatile float*>(NFS_AT(sharedMilesPerHourPerMetrePerSecond));
        unit = 0x8569ab44u;
    } else {
        displayed = static_cast<long double>(speed) *
            *reinterpret_cast<const volatile float*>(NFS_AT(sharedKilometresPerHourPerMetrePerSecond));
        unit = 0x8569a25fu;
    }
    volatile float rounded = displayed;
    arguments[2] = __builtin_bit_cast(unsigned, static_cast<float>(rounded));
    const char* const unitText = reinterpret_cast<const char*>(frontend::FindOrFallback(unit));
    // The localization callback can see the original racer cell reused above.
    const float freshDisplay = __builtin_bit_cast(float, arguments[2]);
    char text[0x40];
    str::Format(text, reinterpret_cast<const char*>(NFS_AT(rdata_008A412C)),
        static_cast<double>(freshDisplay), unitText);
    MessageSinkTable* const table = sink->table;
    const unsigned icon = str::Hash(reinterpret_cast<const char*>(NFS_AT(rdata_008A4114)));
    table->post(reinterpret_cast<Object*>(sink), text, 0, 0x8ab83edbu, icon, 0x609f6b15u, 3);
}
} // namespace

void* NFS_THISCALL ScriptSpeedTrap::StoreCollection(unsigned* output, void* instance) {
    const unsigned collection = instance == nullptr ? 0 : Collection(instance);
    *static_cast<volatile unsigned*>(output) = collection;
    return output;
}

bool __attribute__((noipa)) ScriptSpeedTrap::IsActiveIncoming(const volatile unsigned* arguments) {
    if (static_cast<volatile race::RaceStatus*>(CurrentRace())->racePhase == 1) return false;
    auto& players = *reinterpret_cast<PlayerList*>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerIndexOffset));
    Object* object = nullptr;
    if (players.count != 0) {
        auto* const player = static_cast<Object*>(players.first[0]);
        if (player != nullptr) {
            ObjectTable* const table = player->table;
            object = static_cast<Object*>(table->object(player));
        }
    }
    if (object != nullptr) {
        auto* const ai = static_cast<Object*>(object->interfaces->Find(CodeAddress(0x00403700u)));
        if (ai != nullptr) {
            ObjectTable* const table = ai->table;
            if (table->suppressed(ai) != 0) return false;
        }
    }
    void* const trap = reinterpret_cast<void*>(arguments[0]);
    if (trap == nullptr) return false;
    const unsigned wanted = Collection(trap);
    for (auto* record = FirstTrap(); record != nullptr; record = NextTrap(record)) {
        if (static_cast<volatile attrib::SpeedTrapRecord*>(record)->collectionKey == wanted)
            return true;
    }
    return false;
}

void __attribute__((noipa)) ScriptSpeedTrap::NotifyIncoming(volatile unsigned* arguments) {
    void* const subject = reinterpret_cast<void*>(arguments[0]);
    const unsigned rawSpeed = arguments[3];
    auto* const racer = reinterpret_cast<RacerReference*>(arguments[2]);
    const unsigned racerHandle = racer->handle;
    DeliverTriggered(subject, racerHandle, rawSpeed);
    Manager()->TrackValueEncoded(reinterpret_cast<const char*>(NFS_AT(rdata_008A4138)), rawSpeed);

    const float speed = __builtin_bit_cast(float, arguments[3]);
    const long double scaledWide = static_cast<long double>(speed) *
        *reinterpret_cast<const volatile float*>(NFS_AT(rdata_008A0294));
    // Both native F32 publications derive from the same still-wide result.
    volatile float scaled;
    asm volatile("fsts %[local]\n\tfstps %[incoming]"
        : [local] "=m"(scaled), [incoming] "=m"(arguments[3])
        : "t"(scaledWide) : "st", "memory");
    auto* record = FirstTrap();
    auto* const definition = reinterpret_cast<GameplayInstance*>(arguments[1]);
    const unsigned wanted = attrib::HandleGetCollectionKey(&definition->attributes);
    for (; record != nullptr; record = NextTrap(record)) {
        if (static_cast<volatile attrib::SpeedTrapRecord*>(record)->collectionKey == wanted) {
            record->NotifyTriggered(arguments[3]);
            break;
        }
    }
    race::RaceStatus* const status = CurrentRace();
    if (status == nullptr) return;
    if (static_cast<volatile race::RaceStatus*>(status)->racePhase == 0) {
        volatile float bounty = attrib::GSpeedTrap_GetBounty(record);
        ScriptPhotoScreen::ShowSpeedTrap(__builtin_bit_cast(float, rawSpeed),
            __builtin_bit_cast(unsigned, static_cast<float>(bounty)));
        ScriptCareerRace::NotifyChallengeCompleted();
        return;
    }
    auto* const parameters = static_cast<race::RaceParameters*>(
        static_cast<volatile race::RaceStatus*>(status)->parameters);
    if (parameters != nullptr && parameters->RaceType() == 5)
        RecordRaceResult(definition, arguments,
            __builtin_bit_cast(unsigned, static_cast<float>(scaled)));
    ShowNotification(arguments);
}
} // namespace nfs::lua
