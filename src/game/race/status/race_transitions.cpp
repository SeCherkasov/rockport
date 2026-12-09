#include "core/original_data/shared/text_tokens.h"
#include "game/ai/pursuit/pursuit_disable_gate.h"
#include "game/sim/interface_index_storage.h"
#include "game/race/objects/gameplay_object.h"
#include "game/world/legacy/rain.h"
#include "game/world/roads/road_network_publication.h"
#include "game/message/events/event_record_storage.h"
#include "game/world/roads/road_network.h"
#include "game/race/status/race_status.h"
#include "game/race/parameters/race_parameters.h"
#include "game/attrib/database/attribute_entries.h"
#include "game/attrib/instances/default_value.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "game/audio/effects/audio_system.h"
#include "game/message/events/arena.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend { bool VersionMatches_56dc00(); }
namespace nfs::race {
void NFS_THISCALL Advance_5e1780(void*);
}
namespace nfs::stl { void* NFS_THISCALL SortedFindValue8(void*, unsigned); }
namespace nfs::str { int Compare(const char*, const char*); }

namespace nfs::race {
namespace {
struct __attribute__((may_alias)) Word { volatile unsigned value; };
unsigned ReadWord(const void* storage, unsigned offset = 0) {
    return reinterpret_cast<const Word*>(reinterpret_cast<unsigned>(storage) + offset)->value;
}
template<class T = void> T* ReadPointer(const void* storage, unsigned offset = 0) {
    return reinterpret_cast<T*>(ReadWord(storage, offset));
}
unsigned GlobalWord(unsigned address) { return ReadWord(reinterpret_cast<void*>(address)); }
template<class T = void> T* GlobalPointer(unsigned address) {
    return reinterpret_cast<T*>(GlobalWord(address));
}
template<class T> const T& TableOf(void* object) { return *ReadPointer<const T>(object); }

using Flag = unsigned char NFS_THISCALL(void*);
using Action = void NFS_THISCALL(void*);
using Object = void* NFS_THISCALL(void*);
using GetWord = unsigned NFS_THISCALL(void*);
using SetWord = void NFS_THISCALL(void*, unsigned);
using GetInt = int NFS_THISCALL(void*);
struct SimulableTable {
    void* unk_00;
    Object* interfaceOwner;
    unsigned char unk_08[0x38];
    Flag* needsActivation;
    unsigned char unk_44[0xc];
    Action* activate;
};
struct VehicleTable {
    unsigned char unk_00[0x70];
    SetWord* setDriveState;
    GetWord* driveState;
};
struct AiTable { unsigned char unk_00[0xa0]; GetInt* usesPlayerControl; };
struct PlayerTable { unsigned char unk_00[0x2c]; SetWord* setControl; };
struct __attribute__((may_alias)) InterfaceOwner {
    void* unk_00;
    void* volatile interfaces;
};
struct __attribute__((may_alias)) RaceTrigger {
    unsigned char unk_00[0x18];
    volatile unsigned short flags;
    unsigned char unk_1a[0xa];
    RaceTrigger* volatile next;
    unsigned char unk_28[0x4c];
    volatile unsigned raceEntryReady;
};
struct TriggerCursor { RaceTrigger* node; unsigned mask; };
struct __attribute__((may_alias)) ParametersView {
    unsigned char unk_00[8];
    void* volatile instance;
};
struct __attribute__((may_alias)) GameplayExitView {
    unsigned char unk_00[0x2d4];
    volatile unsigned suppressRaceExit;
};
static_assert(offsetof(SimulableTable, needsActivation) == 0x40);
static_assert(offsetof(SimulableTable, activate) == 0x50);
static_assert(offsetof(VehicleTable, setDriveState) == 0x70);
static_assert(offsetof(VehicleTable, driveState) == 0x74);
static_assert(offsetof(AiTable, usesPlayerControl) == 0xa0);
static_assert(offsetof(PlayerTable, setControl) == 0x2c);
static_assert(offsetof(InterfaceOwner, interfaces) == 4);
static_assert(offsetof(RaceTrigger, flags) == 0x18);
static_assert(offsetof(RaceTrigger, next) == 0x24);
static_assert(offsetof(RaceTrigger, raceEntryReady) == 0x74);
static_assert(sizeof(TriggerCursor) == 8);
static_assert(offsetof(ParametersView, instance) == 8);
static_assert(offsetof(GameplayExitView, suppressRaceExit) == 0x2d4);

unsigned ListedCount() { return GlobalWord(::nfs::sim::RegisteredInterfaceIndices::Address(0xc)); }
unsigned ListedBase() { return GlobalWord(::nfs::sim::RegisteredInterfaceIndices::Address(4)); }
void* FirstListedSimulable() { return ReadPointer(reinterpret_cast<void*>(ListedBase())); }
void ActivateSimulable(void* simulable) {
    if (TableOf<SimulableTable>(simulable).needsActivation(simulable) != 0)
        TableOf<SimulableTable>(simulable).activate(simulable);
}
void* FindInterface(void* owner, unsigned key) {
    void* const interfaces = reinterpret_cast<InterfaceOwner*>(owner)->interfaces;
    return stl::SortedFindValue8(interfaces, key);
}
} // namespace

// Re-find the current object after its callbacks; they may replace the entire range.
void* RaceStatus::NextListedSimulable(void* simulable) {
    const unsigned object = reinterpret_cast<unsigned>(simulable);
    const unsigned key = object + 8u != 0 ? object : 0u;
    unsigned cursor = ListedBase();
    const unsigned count = ListedCount();
    const unsigned end = cursor + count * 4u;
    while (cursor != end && ReadWord(reinterpret_cast<void*>(cursor)) != key) cursor += 4u;
    if (cursor == end) return nullptr;
    cursor += 4u;
    if (cursor == end) return nullptr;
    return ReadPointer(reinterpret_cast<void*>(cursor));
}
void RaceStatus::ActivateListedSimulables() {
    if (ListedCount() == 0) return;
    for (void* current = FirstListedSimulable(); current != nullptr;
         current = NextListedSimulable(current)) ActivateSimulable(current);
}
void RaceStatus::SettleSimulable(void* simulable) {
    ActivateSimulable(simulable);
    void* const owner = TableOf<SimulableTable>(simulable).interfaceOwner(simulable);
    if (owner == nullptr) return;
    void* const vehicle = FindInterface(owner, CodeAddress(0x004040e0u));
    if (vehicle == nullptr) return;
    const auto& heldTable = TableOf<VehicleTable>(vehicle);
    const unsigned value = heldTable.driveState(vehicle);
    heldTable.setDriveState(vehicle, value);
    void* const ai = FindInterface(vehicle, CodeAddress(0x00403700u));
    if (ai != nullptr && TableOf<AiTable>(ai).usesPlayerControl(ai) == 0) {
        void* const player = GlobalPointer(NFS_AT(bss_0092C67C));
        TableOf<PlayerTable>(player).setControl(player, 1);
    }
}
void RaceStatus::SettleListedSimulables() {
    if (ListedCount() == 0) return;
    for (void* current = FirstListedSimulable(); current != nullptr;
         current = NextListedSimulable(current)) SettleSimulable(current);
}

void RaceStatus::CountActiveRaceTriggers() {
    activeRaceTriggers = 0;
    RaceTrigger* head = reinterpret_cast<RaceTrigger*>(GameplayObjectRegistry::MarkerHead());
    TriggerCursor cursor{head, 0x800u};
    if (head == nullptr) return;
    if ((head->flags & cursor.mask) == 0) Advance_5e1780(&cursor);
    RaceTrigger* node = cursor.node;
    const unsigned mask = cursor.mask;
    while (node != nullptr) {
        if (node->raceEntryReady != 0) {
            activeRaceTriggers = activeRaceTriggers + 1u;
            head = reinterpret_cast<RaceTrigger*>(GameplayObjectRegistry::MarkerHead());
        }
        do {
            node = node->next;
            if (node == head) return;
        } while ((node->flags & mask) == 0);
    }
}

struct RaceStatus::TransitionEvent {
    void* allocation;
    bool autoSave;
    volatile bool credited;
};
void RaceStatus::ConstructTransitionEvent(void* payload) {
    auto& event = *static_cast<TransitionEvent*>(payload);
    event.allocation = message::EventArena::Allocate(8);
    event.credited = true;
    if (event.allocation != nullptr) {
        // These accepted event constructors take only ECX and return with RET0.
        if (event.autoSave) ::nfs::message::EventRecordStorage::InitializeHeader<
            ::nfs::message::QueuedEventHeader::AutoSave>(event.allocation);
        else ::nfs::message::EventRecordStorage::InitializeHeader<
            ::nfs::message::QueuedEventHeader::ReloadHud>(event.allocation);
    }
    event.credited = false;
}
void RaceStatus::CancelTransitionEvent(void* payload) {
    auto& event = *static_cast<TransitionEvent*>(payload);
    if (event.credited) {
        event.credited = false;
        // Native funclets pass a redundant size8 to the accepted one-word arena account.
        message::EventArena::Account(event.allocation);
    }
}
void RaceStatus::PostTransitionEvent(bool autoSave) {
    TransitionEvent event{nullptr, autoSave, false};
    platform::RunWithRuntimeCleanup(ConstructTransitionEvent, CancelTransitionEvent, &event);
}

bool RaceStatus::EntryNeedsAutoSave() {
    auto* const initial = ReadPointer<RaceParameters>(&parameters);
    if (initial != nullptr && static_cast<unsigned char>(initial->ReadFlag(0x8cb01abfu, 4)) != 0) {
        auto* const fresh = ReadPointer<RaceParameters>(&parameters);
        const char* const event = static_cast<const char*>(fresh->EventID());
        if (str::Compare(event, reinterpret_cast<const char*>(NFS_AT(version16p1p0Token))) != 0)
            return true;
    }
    // The accepted zero-argument provider ignores the native ECX receiver.
    (void)GlobalWord(NFS_AT(bss_0091CF90));
    return frontend::VersionMatches_56dc00();
}
void RaceStatus::EnterRace() {
    racePhase = 1;
    ResetRaceProgress();
    ActivateListedSimulables();
    CountActiveRaceTriggers();
    if (EntryNeedsAutoSave()) PostTransitionEvent(true);
    PostTransitionEvent(false);
    transitionPending = 0;
}

bool RaceStatus::CaptureChallengeExit() {
    auto* const initial = ReadPointer<RaceParameters>(&parameters);
    if (initial != nullptr) {
        const char* const event = static_cast<const char*>(initial->EventID());
        if (str::Compare(event, reinterpret_cast<const char*>(NFS_AT(version16p2p1Token))) == 0)
            return true;
    }
    return false;
}
void RaceStatus::ResetForFreeRoam() {
    auto* const fresh = ReadPointer<ParametersView>(&parameters);
    bool newGameplay = fresh == nullptr;
    if (!newGameplay) {
        void* value = attrib::GetValuePtr(fresh->instance, 0x64273c71u, 0);
        if (value == nullptr) value = attrib::DefaultValuePtr(4);
        newGameplay = ReadWord(value) == 0;
    }
    if (newGameplay) audio::AudioSystem::Current()->StartNewGamePlay();
    racePhase = 0;
    mode = 2;
    parameters = nullptr;
    loadingFlag = 0;
    // Preserve the native receiver read; the accepted reset uses global road tables.
    (void)::nfs::world::VolatileRoadNetwork().bookkeeping;
    world::RoadNetwork::ResetShortcuts();
}
void RaceStatus::CompleteFreeRoamTransition(bool challenge) {
    if (!challenge &&
        reinterpret_cast<GameplayExitView*>(::nfs::attrib::GameplayManager::Current())->suppressRaceExit == 0)
        PostTransitionEvent(false);
    PostTransitionEvent(true);
    auto* const fresh = ReadPointer<RaceParameters>(&parameters);
    if (fresh == nullptr || static_cast<unsigned char>(fresh->ReadFlag(0x8cb01abfu, 4)) == 0)
        world::Rain::SetIntensityOverrideBits(0);
    attrib::GameplayManager::Current()->SpawnLoadedSectionIcons();
    reinterpret_cast<Word*>(::nfs::ai::PursuitDisabledWordAddress())->value = 0;
}
void RaceStatus::LeaveRace() {
    const bool challenge = CaptureChallengeExit();
    ResetForFreeRoam();
    SettleListedSimulables();
    CompleteFreeRoamTransition(challenge);
}

void NFS_THISCALL EnterRace_602010(void* self) { static_cast<RaceStatus*>(self)->EnterRace(); }
void NFS_THISCALL LeaveRace_5fe3e0(void* self) { static_cast<RaceStatus*>(self)->LeaveRace(); }
} // namespace nfs::race

NFS_BIND_CODE(0x00602010, nfs::race::EnterRace_602010);
NFS_DIAGNOSTIC_CODE(0x00602010, nfs::race::EnterRace_602010);
NFS_BIND_CODE(0x005fe3e0, nfs::race::LeaveRace_5fe3e0);
NFS_DIAGNOSTIC_CODE(0x005fe3e0, nfs::race::LeaveRace_5fe3e0);
