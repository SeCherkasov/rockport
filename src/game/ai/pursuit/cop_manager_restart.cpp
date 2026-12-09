#include "game/audio/speech/current_sound_ai.h"
#include "game/audio/original_data/low_rdata.h"
#include "game/race/status/race_publication.h"
#include "game/car/vehicles/helicopter_vehicle_kind.h"
#include "core/hash.h"
#include "game/race/database/race_database.h"
#include "game/ai/pursuit/aicopmanager.h"
#include "game/ai/pursuit/cop_manager_interfaces.h"
#include "game/attrib/instances/attrib.h"
#include "game/containers/linked_list.h"
#include "game/memory/legacy/memory.h"
#include "game/race/parameters/race_parameters.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
void NFS_THISCALL Reset_71cb10(void*, unsigned char);
void ReleaseVectorTable_70e570();
void* Slot_6ff2d0(int);
}
namespace nfs::frontend { void NFS_THISCALL Hermes_Message_Deliver(void*); }
namespace nfs::message { unsigned* MUnspawnCop__GetKind(unsigned*); }
namespace nfs::stl { void* NFS_THISCALL SortedFindValue8(void*, unsigned); }
namespace nfs::ai {
namespace {
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
struct RestartRace {
    unsigned char unk_0[0x1960];
    int mode;
    unsigned unk_1964;
    race::RaceParameters* parameters;
};
struct SpeechModuleTable { void* unk_0[18]; cop::Notify* reset; };
struct ResetRoadblockTable { void* unk_0[4]; cop::Notify* finish; };
struct ResetMoverTable { void* unk_0[18]; cop::Notify* reset; };
static_assert(offsetof(RestartRace, parameters) == 0x1968);
static_assert(offsetof(SpeechModuleTable, reset) == 0x48);
static_assert(offsetof(ResetRoadblockTable, finish) == 0x10);
static_assert(offsetof(ResetMoverTable, reset) == 0x48);

using LevelsConstructor = void* NFS_THISCALL(void*, const void*);
using Cleanup = void NFS_THISCALL(void*);

void SetDelayFromLevels(AICopManager& manager, void* levels, bool hasCollection) {
    if (hasCollection) {
        const void* value = attrib::GetValuePtr(levels, 0x06cb70d5u, 0);
        if (value == nullptr) value = attrib::DefaultValuePtr(4);
        manager.field_ac = *static_cast<const unsigned*>(value);
    }
}
void DestroyLevels(void* levels) {
    attrib::HandleRelease(static_cast<attrib::CollectionHandle*>(levels));
}
bool MayReadPursuitLevels(RestartRace* status) {
    if (status != nullptr && status->mode == 0) return true;
    void* const database = Global<void*>(::nfs::race::PublishedRaceDatabase::Address());
    return database != nullptr && ::nfs::race::RaceDatabase::ReadStartupRace(static_cast<const ::nfs::race::RaceDatabase*>(database)) == nullptr;
}

void AppendRestartSnapshot(containers::NodeList& list, void* unit, void*& valueCell) {
    auto* const head = list.head;
    void** const tail = &head->previous;
    valueCell = unit;
    auto* const node = containers::NodeList::CreateValueNode(head, *tail, &valueCell);
    list.AddSize(1);
    *tail = node;
    static_cast<containers::RingLinks*>(node->links.previous)->next = node;
}
void DrainRestartSnapshot(containers::NodeList& list, volatile int& state, int nextState) {
    auto* const head = list.head;
    void* node = head->next;
    head->next = head;
    state = nextState;
    head->previous = head;
    while (node != head) {
        void* const next = static_cast<containers::RingLinks*>(node)->next;
        memory::PoolFree(node, 12u, nullptr);
        node = next;
    }
    memory::PoolFree(head, 12u, nullptr);
}
void ReleaseRestartInterface(void* activity) {
    void* const release = stl::SortedFindValue8(cop::Registry(activity),
                                               CodeAddress(0x004028f0u));
    if (release != nullptr) cop::TableOf<cop::OwnedTable>(release).destroy(release);
}
}

struct AICopManager::Restart {
    AICopManager* manager;
    const volatile unsigned* empty;
    volatile int state;
    containers::NodeList pursuits;
    // Native reuses the Attrib instance's frame for the roadblock snapshot.
    union {
        unsigned levels[5];
        containers::NodeList roadblocks;
    };
    void* valueCell;
    unsigned kind;
    unsigned message[6];
};

struct AICopManager::Lockout {
    AICopManager* manager;
    unsigned levels[5];
    volatile bool constructed;
};

void AICopManager::ReadLockoutDelay(void* payload) {
    auto& lockout = *static_cast<Lockout*>(payload);
    CodeAt<LevelsConstructor>(0x00402db0u)(lockout.levels,
        Global<unsigned char*>(NFS_ADDR(::nfs::audio::CurrentSoundAI())) + 0x190);
    const bool hasCollection = static_cast<const volatile unsigned*>(lockout.levels)[1] != 0;
    lockout.constructed = true;
    SetDelayFromLevels(*lockout.manager, lockout.levels, hasCollection);
    lockout.constructed = false;
    DestroyLevels(lockout.levels);
}
void AICopManager::UnwindLockoutDelay(void* payload) {
    auto& lockout = *static_cast<Lockout*>(payload);
    if (lockout.constructed) {
        lockout.constructed = false;
        CodeAt<Cleanup>(0x00402e80u)(lockout.levels);
    }
}
void AICopManager::SetCopLockout(unsigned char on) {
    if (on != 1) {
        field_ac = 0;
        field_b4 = 0;
        return;
    }
    void* const speech = field_140;
    field_ac = 0x42700000u;
    if (speech == nullptr || !MayReadPursuitLevels(
            static_cast<RestartRace*>(Global<void*>(::nfs::race::PublishedRaceStatus::Address())))) return;
    Lockout lockout;
    lockout.manager = this;
    lockout.constructed = false;
    platform::RunWithRuntimeCleanup(ReadLockoutDelay, UnwindLockoutDelay, &lockout);
}

void AICopManager::RestoreRestartDelayAndSpeech(Restart& restart) {
    field_ac = 0x42700000u;
    auto* status = static_cast<RestartRace*>(Global<void*>(::nfs::race::PublishedRaceStatus::Address()));
    if (status != nullptr && status->parameters != nullptr) {
        if (static_cast<int>(status->parameters->RaceType()) == 8) field_ac = 0;
        status = static_cast<RestartRace*>(Global<void*>(::nfs::race::PublishedRaceStatus::Address()));
    }
    if (field_140 == nullptr) return;
    void* const sound = Global<void*>(NFS_ADDR(::nfs::audio::CurrentSoundAI()));
    if (MayReadPursuitLevels(status)) {
        CodeAt<LevelsConstructor>(0x00402db0u)(restart.levels,
            static_cast<unsigned char*>(sound) + 0x190);
        const bool hasCollection = static_cast<const volatile unsigned*>(restart.levels)[1] != 0;
        restart.state = 0;
        SetDelayFromLevels(*this, restart.levels, hasCollection);
        restart.state = -1;
        DestroyLevels(restart.levels);
    }
    audio::Reset_71cb10(sound, 1);
    audio::ReleaseVectorTable_70e570();
    void* const module = audio::Slot_6ff2d0(1);
    if (module != nullptr) cop::TableOf<SpeechModuleTable>(module).reset(module);
}

void AICopManager::DetachRestartRoadblocks(Restart& restart) {
    cop::Links* const volatile& sentinel = roadblocks.head;
    for (auto* link = sentinel->next; link != sentinel; link = link->next) {
        AppendRestartSnapshot(restart.roadblocks,
            static_cast<cop::UnitNode*>(static_cast<void*>(link))->unit, restart.valueCell);
    }
    void* const board = &field_2c;
    auto* const head = restart.roadblocks.head;
    for (void* link = head->next; link != head;
         link = static_cast<containers::RingLinks*>(link)->next) {
        void* const block = reinterpret_cast<cop::UnitNode*>(link)->unit;
        cop::TableOf<ResetRoadblockTable>(block).finish(block);
        ReleaseRestartInterface(block);
        cop::TableOf<cop::PursuitBoardTable>(board).detach(board, block);
    }
}

void AICopManager::DetachRestartPursuits(Restart& restart) {
    cop::Links* const volatile& sentinel = pursuits.head;
    for (auto* link = sentinel->next; link != sentinel; link = link->next) {
        AppendRestartSnapshot(restart.pursuits,
            static_cast<cop::UnitNode*>(static_cast<void*>(link))->unit, restart.valueCell);
    }
    void* const board = &field_2c;
    auto* const head = restart.pursuits.head;
    for (void* link = head->next; link != head;
         link = static_cast<containers::RingLinks*>(link)->next) {
        void* const pursuit = reinterpret_cast<cop::UnitNode*>(link)->unit;
        cop::TableOf<cop::PursuitBoardTable>(board).detach(board, pursuit);
        auto subject = [pursuit] {
            return static_cast<cop::SubjectView*>(
                cop::TableOf<cop::PursuitSubjectTable>(pursuit).subject(pursuit));
        };
        if (subject() != nullptr && subject()->vehicle != nullptr) {
            void* const seat = stl::SortedFindValue8(cop::Registry(subject()->vehicle),
                                                    CodeAddress(0x00402820u));
            if (seat != nullptr) {
                void* const mover = stl::SortedFindValue8(cop::Registry(subject()->vehicle),
                                                         CodeAddress(0x004037e0u));
                if (mover != nullptr) cop::TableOf<ResetMoverTable>(mover).reset(mover);
                cop::TableOf<cop::PursuitSeatTable>(seat).detach(seat, pursuit);
            }
        }
        for (void** unit = field_c8; unit != RestartCacheEnd(); ++unit) {
            void* const vehicle = *unit;
            void* const ai = cop::TableOf<cop::VehicleTable>(vehicle).ai(vehicle);
            void* const carried = cop::TableOf<cop::VehicleAITable>(ai).target(ai);
            if (carried != nullptr && cop::Registry(carried) == cop::Registry(pursuit)) {
                cop::TableOf<cop::PursuitTable>(pursuit).detach(pursuit, vehicle);
            }
        }
        ReleaseRestartInterface(pursuit);
    }
}

void** AICopManager::RestartCacheEnd() const {
    void** const volatile& base = field_c8;
    const volatile unsigned& count = field_d0;
    const unsigned length = count;
    void** const storage = base;
    return reinterpret_cast<void**>(reinterpret_cast<unsigned>(storage) + length * 4u);
}
void AICopManager::DeactivateRestartVehicles(Restart& restart) {
    for (void** unit = field_c8; unit != RestartCacheEnd(); ++unit) {
        void* const vehicle = *unit;
        if (cop::TableOf<cop::RetiringVehicleTable>(vehicle).active(vehicle) == 0) continue;
        const unsigned* const kind = cop::TableOf<cop::VehicleTable>(vehicle).key(vehicle);
        int& count = *kind == ::nfs::car::HelicopterVehicleKind() ? activeHelicopters : activeCars;
        count = static_cast<unsigned>(count) - 1u;
        void* const ai = cop::TableOf<cop::VehicleTable>(vehicle).ai(vehicle);
        cop::TableOf<cop::VehicleAITable>(ai).reset(ai);
        void* const owner = cop::TableOf<cop::VehicleTable>(vehicle).owner(vehicle);
        const unsigned name = ::nfs::HashString_5cc240(
            reinterpret_cast<const char*>(NFS_AT(soundAIFactoryName)));
        void* const target = cop::TableOf<cop::RestartOwnerTable>(owner).unspawnTarget(owner);
        message::MUnspawnCop__GetKind(&restart.kind);
        restart.message[0] = restart.kind;
        restart.message[2] = 0x18;
        restart.message[3] = 0;
        restart.message[4] = reinterpret_cast<unsigned>(target);
        restart.message[5] = 0;
        restart.message[1] = name;
        frontend::Hermes_Message_Deliver(restart.message);
    }
}

void AICopManager::ReleaseRestartCache() {
    void** unit = field_c8;
    void** const end = RestartCacheEnd();
    for (; unit != end; ++unit) {
        void* const client = stl::SortedFindValue8(cop::Registry(*unit),
                                                  CodeAddress(0x00402830u));
        if (client != nullptr) cop::TableOf<cop::RestartClientTable>(client).release(client);
    }
    if (static_cast<int>(field_d0) > 0) field_d0 = 0;
    void* const block = field_c8;
    if (block != nullptr) {
        void* const cache = &cacheTable;
        cop::TableOf<cop::CacheTable>(cache).release(cache, block, field_cc);
        field_c8 = nullptr;
        field_cc = 0;
        field_d0 = 0;
    }
}

void AICopManager::RunRestart(void* payload) {
    auto& restart = *static_cast<Restart*>(payload);
    auto& manager = *restart.manager;
    manager.RestoreRestartDelayAndSpeech(restart);
    restart.pursuits.head = static_cast<containers::RingLinks*>(
        containers::NodeList::CreateSentinel(12));
    restart.pursuits.size = 0;
    restart.state = 1;
    restart.roadblocks.head = static_cast<containers::RingLinks*>(
        containers::NodeList::CreateSentinel(12));
    restart.roadblocks.size = 0;
    restart.state = 2;
    manager.DetachRestartRoadblocks(restart);
    manager.DetachRestartPursuits(restart);
    manager.DeactivateRestartVehicles(restart);
    if (*reinterpret_cast<const volatile unsigned char*>(restart.empty) != 0) {
        manager.ReleaseRestartCache();
    }
    manager.field_b4 = 0;
    DrainRestartSnapshot(restart.roadblocks, restart.state, 1);
    DrainRestartSnapshot(restart.pursuits, restart.state, -1);
}
void AICopManager::ReleaseRestartPart(void* payload) {
    auto& restart = *static_cast<Restart*>(payload);
    const int stage = restart.state;
    restart.state = stage == 2 ? 1 : -1;
    if (stage == 0) CodeAt<Cleanup>(0x00402e80u)(restart.levels);
    if (stage == 1) reinterpret_cast<CopRequestRing*>(&restart.pursuits)->DestroyPursuitStorage();
    if (stage == 2) reinterpret_cast<CopRequestRing*>(&restart.roadblocks)->DestroyRoadblockStorage();
}
void AICopManager::UnwindRestart(void* payload) {
    auto& restart = *static_cast<Restart*>(payload);
    if (restart.state >= 0) {
        platform::RunWithRuntimeCleanup(ReleaseRestartPart, UnwindRestart, payload);
    }
}
void AICopManager::ResetForRestartArgument(const volatile unsigned& empty) {
    Restart restart;
    restart.manager = this;
    restart.empty = &empty;
    restart.state = -1;
    platform::RunWithRuntimeCleanup(RunRestart, UnwindRestart, &restart);
}
void AICopManager::ResetForRestart(unsigned empty) { ResetForRestartArgument(empty); }

struct CopRestartEntry {
    __attribute__((noipa)) static void Reset(AICopManager* manager,
                                             const volatile unsigned& empty) {
        manager->ResetForRestartArgument(empty);
    }
};
// Native43A5F2 reads the incoming word after all unspawn callbacks.
__attribute__((naked)) void NFS_THISCALL ResetCopsForRestart_43a200(
    [[maybe_unused]] void* self, [[maybe_unused]] int empty) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t"
                 "lea -84(%%ecx),%%eax\n\tpush %%eax\n\t"
                 "call %P0\n\tlea 8(%%esp),%%esp\n\tret $4"
                 : : "i"(&CopRestartEntry::Reset));
    __builtin_unreachable();
}
void NFS_THISCALL LockoutCops_411410(void* self, unsigned char on) {
    reinterpret_cast<AICopManager*>(static_cast<unsigned char*>(self) - 0x54)->SetCopLockout(on);
}
}
NFS_BIND_CODE(0x0043a200, nfs::ai::ResetCopsForRestart_43a200);
NFS_DIAGNOSTIC_CODE(0x0043a200, nfs::ai::ResetCopsForRestart_43a200);
NFS_BIND_CODE(0x00411410, nfs::ai::LockoutCops_411410);
NFS_DIAGNOSTIC_CODE(0x00411410, nfs::ai::LockoutCops_411410);
