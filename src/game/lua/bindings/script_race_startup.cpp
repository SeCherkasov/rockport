#include "core/original_data/shared/text_tokens.h"
#include "game/race/events/race_restart_storage.h"
#include "game/race/status/race_publication.h"
#include "game/message/events/event_record_storage.h"
#include "game/world/scenery/scenery_group_registry.h"
#include "game/lua/bindings/script_race_startup.h"
#include "game/audio/effects/audio_system.h"
#include "game/race/status/race_status.h"
#include "game/race/parameters/race_parameters.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "game/attrib/database/attribute_entries.h"
#include "game/message/events/arena.h"
#include "game/string/string.h"
#include "platform/runtime_cleanup.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

#include <cstddef>

namespace nfs { unsigned HashStringLower(const char*); }
namespace nfs::ai { void* ClearField74_41ace0(); }
namespace nfs::frontend { bool ScreenIsUp_569bb0(); }
namespace nfs::attrib {
void* NFS_THISCALL GRaceStatus_SetRaceActivity(void*, void*);
}
namespace nfs::race { void* NFS_THISCALL RecordAt_5dbed0(void*, unsigned); }
namespace nfs::stl {
void* FindPairByKey_5d51f0(const void*, const void*, unsigned);
void* NFS_THISCALL SortedFindValue8(void*, unsigned);
}
namespace nfs::init { void* NFS_THISCALL Construct_621e80(void*, unsigned); }

namespace nfs::lua {
namespace {
using RawWord = unsigned __attribute__((may_alias));
using RawInt = int __attribute__((may_alias));
using RawFloat = float __attribute__((may_alias));
struct __attribute__((may_alias)) StartupState {
    unsigned char unk00[0x1968];
    race::RaceParameters* volatile parameters;
    unsigned char unk196c[0x454c - 0x196c];
    volatile unsigned lapCount;
    volatile unsigned nameHash;
};
struct RacerControls;
struct __attribute__((may_alias)) RacerPair {
    unsigned key;
    RacerControls* volatile controls;
};
struct __attribute__((may_alias)) RacerPairs {
    unsigned unk00;
    RacerPair* volatile first;
    unsigned unk08;
    volatile unsigned count;
};
struct __attribute__((may_alias)) RacerControls {
    unsigned unk00;
    void* volatile interfaces;
};
struct FlagControl;
using SetFlag = void NFS_THISCALL(FlagControl*, int);
struct FlagTable { unsigned unk00[2]; SetFlag* volatile set; };
struct __attribute__((may_alias)) FlagControl { FlagTable* volatile table; };
struct ValueControl;
using ReadValue = long double NFS_THISCALL(ValueControl*);
// A raw F32 argument word avoids an extra load/store conversion on the floor arm.
using SetValueWord = void NFS_THISCALL(ValueControl*, unsigned);
struct ValueTable {
    unsigned unk00;
    ReadValue* volatile read;
    SetValueWord* volatile set;
};
struct __attribute__((may_alias)) ValueControl { ValueTable* volatile table; };
static_assert(offsetof(StartupState, parameters) == 0x1968);
static_assert(offsetof(StartupState, lapCount) == 0x454c);
static_assert(offsetof(StartupState, nameHash) == 0x4550);
static_assert(sizeof(RacerPair) == 8);
static_assert(offsetof(RacerPairs, first) == 4);
static_assert(offsetof(RacerPairs, count) == 0x0c);
static_assert(offsetof(RacerControls, interfaces) == 4);
static_assert(offsetof(FlagTable, set) == 8);
static_assert(offsetof(ValueTable, read) == 4);
static_assert(offsetof(ValueTable, set) == 8);

race::RaceStatus* CurrentRace() {
    return *reinterpret_cast<race::RaceStatus* volatile*>(::nfs::race::PublishedRaceStatus::Address());
}
StartupState& Startup(race::RaceStatus* race) {
    return *reinterpret_cast<StartupState*>(race);
}
race::RaceParameters* Parameters() { return Startup(CurrentRace()).parameters; }
const RawWord* Attribute(attrib::CollectionHandle* owner, unsigned key) {
    const void* value = attrib::GetValuePtr(owner, key, 0);
    if (value == nullptr) value = attrib::DefaultValuePtr(4);
    return static_cast<const RawWord*>(value);
}

ValueTable* PublishFloor(volatile unsigned* original, const RawWord* value,
                         ValueControl* control) {
    ValueTable* table;
    // Native holds the vtable between FILD and publication into the public
    // scratch. The slot itself remains fresh after that store, including alias.
    asm volatile("fildl %[value]\n\tmovl (%[control]),%[table]\n\tfstps %[floor]"
        : [table] "=&r"(table),
          [floor] "=m"(*reinterpret_cast<volatile RawFloat*>(original))
        : [value] "m"(*reinterpret_cast<const RawInt*>(value)),
          [control] "r"(control) : "st", "memory");
    return table;
}
__attribute__((always_inline)) inline unsigned SelectRaisedWord(
    long double current, volatile unsigned* original) {
    unsigned result;
    // Compare against the scratch after the getter callback. Only strict greater
    // narrows the wide reply; equal/less/unordered keep the raw scratch word.
    asm volatile("fcoms %[floor]\n\tfnstsw %%ax\n\ttestb $0x41,%%ah\n\t"
        "jne 1f\n\tfstps %[result]\n\tjmp 2f\n"
        "1:\n\tmovl %[floor],%%eax\n\tfstp %%st(0)\n\tmovl %%eax,%[result]\n2:"
        : [result] "=m"(result)
        : "t"(current), [floor] "m"(*original)
        : "eax", "cc", "st", "memory");
    return result;
}
} // namespace

struct ScriptRaceStartup::Session {
    volatile unsigned* original;
    attrib::CollectionHandle* owner;
};
struct ScriptRaceStartup::PendingEvent {
    volatile unsigned* original;
    void* allocation;
    volatile bool armed;
};

void* ScriptRaceStartup::SetActivity(void* activity) {
    void* const heldActivity = activity;
    return attrib::GRaceStatus_SetRaceActivity(CurrentRace(), heldActivity);
}

void ScriptRaceStartup::PrepareSystems() {
    race::RaceStatus* const race = CurrentRace();
    static_cast<volatile unsigned char&>(::nfs::race::RaceRestartPending()) = 0;
    race->EnterRace();
    attrib::GameplayManager::Current()->UnspawnAllCharacters();
    audio::AudioSystem::SetFrontEndScreenActive(false,
        reinterpret_cast<const char*>(NFS_AT(raceStartEventToken)));
    ai::ClearField74_41ace0();
}

void ScriptRaceStartup::SettleRaceSettings(Session& session) {
    unsigned laps = Parameters()->Read<unsigned>(0xc64bc341u);
    // The argument is first consumed after the startup callbacks and first read.
    session.owner = reinterpret_cast<attrib::CollectionHandle*>(*session.original + 4u);
    const int lapOverride = __builtin_bit_cast(int, *Attribute(session.owner, 0x5e161bbau));
    if (lapOverride > 0) laps = *Attribute(session.owner, 0x5e161bbau);

    race::RaceStatus* target = CurrentRace();
    bool storeLaps = true;
    if (target != nullptr) {
        race::RaceParameters* const parameters = Startup(target).parameters;
        if (parameters != nullptr) {
            if (parameters->RaceType() == 2) {
                Startup(CurrentRace()).lapCount = 0;
                storeLaps = false;
            } else {
                target = CurrentRace();
            }
        }
    }
    if (storeLaps) Startup(::nfs::Opaque(target)).lapCount = laps;
    const char* const name = reinterpret_cast<const char*>(Parameters()->Read<unsigned>(0x6319b692u));
    if (name != nullptr && *name != '\0') {
        race::RaceStatus* const holder = CurrentRace();
        const unsigned hash = ::nfs::HashStringLower(name);
        Startup(holder).nameHash = hash;
    } else {
        Startup(CurrentRace()).nameHash = 0;
    }
    const char* const track = Parameters()->EventID();
    if (str::Compare(reinterpret_cast<const char*>(NFS_AT(e3DemoToken)), track) == 0)
        ::nfs::world::SceneryGroupRegistry::ResetBarriersAndGroups();
}

void ScriptRaceStartup::ConstructStartedEvent(void* context) {
    auto& event = *static_cast<PendingEvent*>(context);
    ::nfs::message::EventRecordStorage::InitializeHeader<
        ::nfs::message::QueuedEventHeader::ResetProps>(event.allocation);
    event.armed = false;
}
void ScriptRaceStartup::ConstructFadeEvent(void* context) {
    auto& event = *static_cast<PendingEvent*>(context);
    init::Construct_621e80(event.allocation, 0x0161a918u);
    event.armed = false;
}
void ScriptRaceStartup::CancelEvent(void* context) {
    auto& event = *static_cast<PendingEvent*>(context);
    if (!event.armed) return;
    event.armed = false;
    message::EventArena::Account(reinterpret_cast<void*>(*event.original));
}
void ScriptRaceStartup::PublishStartedEvent(volatile unsigned* original) {
    void* const allocation = message::EventArena::Allocate(8);
    *original = reinterpret_cast<unsigned>(allocation);
    if (allocation != nullptr) {
        PendingEvent event{original, allocation, true};
        platform::RunWithRuntimeCleanup(&ConstructStartedEvent, &CancelEvent, &event);
    }
}
void ScriptRaceStartup::PublishFadeEvent(volatile unsigned* original) {
    void* const allocation = message::EventArena::Allocate(12);
    *original = reinterpret_cast<unsigned>(allocation);
    if (allocation != nullptr) {
        PendingEvent event{original, allocation, true};
        platform::RunWithRuntimeCleanup(&ConstructFadeEvent, &CancelEvent, &event);
    }
}

void ScriptRaceStartup::ApplyRacer(Session& session, unsigned index) {
    auto* const record = static_cast<volatile RawWord*>(race::RecordAt_5dbed0(CurrentRace(), index));
    const unsigned key = *record;
    if (key == 0) return;
    auto& pairs = *reinterpret_cast<RacerPairs*>(NFS_AT(bss_0092FEB0));
    const unsigned count = pairs.count;
    RacerPair* const first = pairs.first;
    auto* const last = reinterpret_cast<RacerPair*>(reinterpret_cast<unsigned>(first) + count * 8u);
    auto* const pair = static_cast<RacerPair*>(stl::FindPairByKey_5d51f0(first, last, key));
    if (pair == nullptr) return;
    RacerControls* const controls = pair->controls;
    if (controls == nullptr) return;
    race::RaceParameters* const parameters = Parameters();
    const int kind = parameters != nullptr ? parameters->RaceType() : -1;
    const int typeTwo = kind == 2 ? 1 : 0;
    auto* const flag = static_cast<FlagControl*>(stl::SortedFindValue8(
        controls->interfaces, CodeAddress(0x00403850u)));
    if (flag != nullptr) flag->table->set(flag, typeTwo);
    auto* const value = static_cast<ValueControl*>(stl::SortedFindValue8(
        controls->interfaces, CodeAddress(0x004037e0u)));
    if (value == nullptr) return;
    ValueTable* const getterTable = PublishFloor(
        session.original, Attribute(session.owner, 0xe4211f4fu), value);
    const long double current = getterTable->read(value);
    const unsigned raised = SelectRaisedWord(current, session.original);
    value->table->set(value, raised);
}
void ScriptRaceStartup::ApplyRacerSettings(Session& session) {
    for (unsigned index = 0;
         __builtin_bit_cast(int, index) < race::RaceStatus::ReadRacerCount(CurrentRace()); ++index)
        ApplyRacer(session, index);
}

void ScriptRaceStartup::StartIncoming(volatile unsigned* original) {
    Session session{original, nullptr};
    PrepareSystems();
    SettleRaceSettings(session);
    race::RaceStatus::ApplyRaceBarriers(CurrentRace());
    PublishStartedEvent(original);
    CurrentRace()->DetermineRaceLength();
    CurrentRace()->InitializeCatchUp();
    ApplyRacerSettings(session);
    if (frontend::ScreenIsUp_569bb0()) PublishFadeEvent(original);
}
} // namespace nfs::lua
