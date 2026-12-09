#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/net/sessions/online_manager_storage.h"
#include "game/frontend/race/pursuit_data.h"
#include "game/race/status/race_publication.h"
#include "game/race/infractions/infraction_tracker.h"
#include "game/race/status/active_race.h"
#include "game/race/status/race_status.h"
#include "game/sim/registered_interface.h"
#include "game/sim/interface_registry.h"
#include "game/race/parameters/race_parameters.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "game/frontend/career/milestone_icons.h"
#include "core/original.h"
#include "game/sim/player/local_player.h"
#include <cstring>
#include <type_traits>
#include "core/original_data/shared/objects.h"
#include "game/sim/original_data/objects.h"

namespace nfs::attrib {
unsigned NFS_THISCALL GMilestone_GetLocalizationTag(const void* self);
using LocalizationTag = unsigned NFS_THISCALL(const void* self);
}  // namespace nfs::attrib
namespace nfs::race {
unsigned NFS_THISCALL Pending_735620(void* self);
using Pending = unsigned NFS_THISCALL(void* self);
}  // namespace nfs::race
namespace nfs::sweep06 {
unsigned NFS_THISCALL TailDelegate_404a70(void* self);
using RaceKind = unsigned NFS_THISCALL(void* self);
}  // namespace nfs::sweep06

namespace nfs::camera {
bool NFS_THISCALL HasPositive_4684d0(void* self);
}  // namespace nfs::camera
namespace nfs::frontend {
void NFS_THISCALL Snapshot_56a440(void* self, void* racer, void* stats, int place);
}  // namespace nfs::frontend
namespace nfs::race {
float NFS_THISCALL GetValue_5ee220(void* self);
}  // namespace nfs::race

namespace nfs::sim {
namespace {

template <class T>
volatile T& At(void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(reinterpret_cast<unsigned>(base) + offset);
}

template <class T>
volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    void* const table = *static_cast<void* volatile*>(object);
    return At<Fn*>(table, offset);
}

void* Bytes(void* base, unsigned offset) {
    return reinterpret_cast<void*>(reinterpret_cast<unsigned>(base) + offset);
}

inline long double Wide(float value) { return value; }

typedef unsigned RawWord __attribute__((may_alias));
struct __attribute__((may_alias)) HudPolicy {
    unsigned char unknown0[0x12c];
    volatile unsigned flags;
    unsigned char unknown130[0x12];
    volatile unsigned char allowNitrous;
};
struct __attribute__((may_alias)) RaceHudState {
    unsigned char unknown0[0x1960];
    volatile int mode;
    unsigned char unknown1964[4];
    const race::RaceParameters* volatile parameters;
    unsigned char unknown196c[0x1c];
    volatile unsigned char lapFlag;
    unsigned char unknown1989[0x17];
    volatile int crossed;
};
struct __attribute__((may_alias)) RacerHudState {
    unsigned char unknown0[8];
    const char* volatile name;
    unsigned char unknownc[4];
    volatile int position;
    unsigned char unknown14[8];
    volatile unsigned char flag1c;
    unsigned char unknown1d[2];
    volatile unsigned char flag1f;
    unsigned char unknown20;
    volatile unsigned char crossedFinish;
    unsigned char unknown22[6];
    volatile int laps;
    unsigned char unknown2c[4];
    volatile int crossed;
    unsigned char unknown34[0xec];
    volatile unsigned eventBits;
};
struct __attribute__((may_alias)) MilestoneHudState {
    volatile unsigned key;
    unsigned char unknown4[4];
    volatile unsigned char state;
    unsigned char unknown9[3];
    volatile unsigned goalWord;
};
template<class T> T& View(void* pointer) { return *static_cast<T*>(pointer); }
static_assert(offsetof(HudPolicy, allowNitrous) == 0x142);
static_assert(offsetof(RaceHudState, parameters) == 0x1968);
static_assert(offsetof(RaceHudState, lapFlag) == 0x1988);
static_assert(offsetof(RaceHudState, crossed) == 0x19a0);
static_assert(offsetof(RacerHudState, crossedFinish) == 0x21);
static_assert(offsetof(RacerHudState, laps) == 0x28);
static_assert(offsetof(RacerHudState, eventBits) == 0x120);
static_assert(offsetof(MilestoneHudState, goalWord) == 0xc);

using EpicChase = unsigned char(void* self);
using Test = unsigned char NFS_THISCALL(void* self);

// `pursuit` present and slot 0x2C (bailed) answering no; each call asks
// the pursuit again, as the original does.
bool InPursuit(void* pursuit) {
    return pursuit != nullptr &&
           !Slot<Test>(pursuit, 0x2c)(pursuit);
}

}  // namespace

// Interface lookups: the list find (0x005D59F0) and the query thunks
// (`mov ecx,[ecx+4]; push <handle>; call Find; mov [out],eax; setne al`).
using Query = unsigned char NFS_THISCALL(void* object, void** out);
// Table slots; every one is thiscall and pops its own words.
using Get = void* NFS_THISCALL(void* self);
using Count = int NFS_THISCALL(void* self);
using Real = long double NFS_THISCALL(void* self);
using WideReal = long double NFS_THISCALL(void* self);
using Flag = void NFS_THISCALL(void* self, bool flag);
using Number = void NFS_THISCALL(void* self, int value);
using Value = void NFS_THISCALL(void* self, float value);
using Bits = void NFS_THISCALL(void* self, unsigned bits);
using Limiter = void NFS_THISCALL(void* self, float redline,
                                          float top);
using TachGear = void NFS_THISCALL(void* self, int gear,
                                           int potential, bool traction);
using ShiftGear = void NFS_THISCALL(void* self, int gear, int state,
                                            int potential, bool traction);
using TimedFlag = void NFS_THISCALL(void* self, float time,
                                            bool flag);
using Destroyed = void NFS_THISCALL(void* self, int count,
                                            unsigned type, int multiplier,
                                            int reputation);
using TypeOut = void* NFS_THISCALL(void* self, unsigned* out);
using Hidden = unsigned char NFS_THISCALL(void* self, unsigned* amount);
using Launch = float NFS_THISCALL(void* self, float* range);
using IndexNumber = void NFS_THISCALL(void* self, int index,
                                              int value);
using IndexFlag = void NFS_THISCALL(void* self, int index,
                                            bool flag);
using IndexValue = void NFS_THISCALL(void* self, int index,
                                             float value);
using IndexBits = void NFS_THISCALL(void* self, int index,
                                            unsigned bits);
using IndexText = void NFS_THISCALL(void* self, int index,
                                            const char* text);
using Progress = void NFS_THISCALL(void* self, int index,
                                           float percent, float time,
                                           void* player);
using Laps = void NFS_THISCALL(void* self, int index, int laps,
                                       float time, void* player);
using HudUpdate = void NFS_THISCALL(void* self, void* player, unsigned dtWord);
// Direct callees.
using ValueOf = float NFS_THISCALL(void* manager, int key);
using RacerOf = void* NFS_THISCALL(void* status, void* simable);
using RacerAt = void* NFS_THISCALL(void* status, int index);
using ActivityOf = void*(void* pursuit);
using Chase = void NFS_THISCALL(void* self, bool chased,
                                        bool busted);
using Plain = void NFS_THISCALL(void* self);
using Tally = void NFS_THISCALL(void* self, void* pursuit,
                                        void* perpetrator, int index);

namespace {
void* Table(void* object) { return *static_cast<void* volatile*>(object); }
// These HUD transfers capture both tables before the sample callback. Slot
// lookup in the captured destination table remains after that callback.
template<class Put, class Sample, bool TargetFirst = false>
void ForwardSample(void* target, unsigned outputSlot, void* source, unsigned inputSlot) {
    void* sourceTable;
    void* targetTable;
    if constexpr (TargetFirst) { targetTable = Table(target); sourceTable = Table(source); }
    else { sourceTable = Table(source); targetTable = Table(target); }
    if constexpr (std::is_same_v<Sample, Real>) {
        volatile float value = At<Sample*>(sourceTable, inputSlot)(source);
        At<Put*>(targetTable, outputSlot)(target, value);
    } else {
        const auto value = At<Sample*>(sourceTable, inputSlot)(source);
        At<Put*>(targetTable, outputSlot)(target, value);
    }
}
void SetPursuitFlag(void* target, unsigned slot, void* pursuit) {
    const bool active = InPursuit(pursuit);
    Slot<Flag>(target, slot)(target, active);
}
}  // namespace

namespace {
// One update retains only the context captured by Prepare. Construction binds
// the player's fields and actual dt cell without reading globals or callbacks.
struct PlayerHudUpdate {
    void* const self;
    void* volatile& hud;
    volatile float& gameBreakerLevel;
    volatile int& lastActivityKey;
    const volatile unsigned& dtWord;
    void* owner;
    void* simable;
    void* vehicle;
    void* human;
    void* engine;
    void* drag;
    void* damage;
    void* inductable;
    void* gearbox;
    void* pursuit;
    void* perpetrator;

    PlayerHudUpdate(LocalPlayer& player, const volatile unsigned& dt)
        : self(&player), hud(player.hud), gameBreakerLevel(player.gameBreakerLevel),
          lastActivityKey(player.lastActivityKey), dtWord(dt) {}
    void* Interface(unsigned offset) const {
        return static_cast<LocalPlayer*>(self)->Interface(offset);
    }
    bool Prepare();
    void Gauges();
    void PursuitBoard();
    void Milestones();
    void BustedAndTime();
    void RaceBoard();
    void Leaderboard();
    void CostAndHeat();
    void Finish();
};
bool PlayerHudUpdate::Prepare() {
    if (hud == nullptr) {
        return false;
    }
    owner = Interface(0x2c);
    simable = Slot<Get>(owner, 0xc)(owner);
    if (simable == nullptr) {
        return false;
    }
    vehicle = static_cast<InterfaceRegistry*>(At<void*>(simable, 0x4))->Find(CodeAddress(0x004040e0u));
    if (vehicle == nullptr) {
        return false;
    }
    human = static_cast<InterfaceRegistry*>(At<void*>(simable, 0x4))->Find(CodeAddress(0x00403770u));
    if (human == nullptr) {
        return false;
    }
    if (static_cast<InterfaceRegistry*>(At<void*>(simable, 0x4))->Find(CodeAddress(0x00404040u)) == nullptr) {
        return false;
    }
    engine = nullptr;
    if (!::nfs::CodeAt<Query>(0x0040e4a0u)(simable, &engine)) {
        return false;
    }
    drag = nullptr;
    static_cast<::nfs::sim::RegisteredInterface*>(simable)->FindAndPublishKey(
        ::nfs::CodeAddress(0x0068a9e0u), &drag);
    damage = nullptr;
    static_cast<::nfs::sim::RegisteredInterface*>(simable)->FindAndPublishKey(
        ::nfs::CodeAddress(0x00604250u), &damage);
    inductable = nullptr;
    static_cast<::nfs::sim::RegisteredInterface*>(simable)->FindAndPublishKey(
        ::nfs::CodeAddress(0x0068a910u), &inductable);
    gearbox = nullptr;
    if (!::nfs::CodeAt<Query>(0x0040e440u)(simable, &gearbox)) {
        return false;
    }
    void* const brain = Slot<Get>(vehicle, 0xac)(vehicle);
    pursuit = Slot<Get>(brain, 0xa0)(brain);
    perpetrator = nullptr;
    ::nfs::CodeAt<Query>(0x0040e180u)(vehicle, &perpetrator);

    return true;
}
void PlayerHudUpdate::Gauges() {
    // 0x006F14D7..0x006F1504: speedometer, the vehicle speed (slot 0x90).
    void* speedometer = nullptr;
    if (static_cast<::nfs::sim::RegisteredInterface*>(hud)->FindAndPublishKey(
        RegisteredInterface::Key<RegisteredInterface::Kind::Speedometer>(), &speedometer)) {
        ForwardSample<Value, Real>(speedometer, 0x4, vehicle, 0x90);
    }

    // 0x006F1508..0x006F1654: tachometer. The rpm is the engine's, or the
    // car audio's (0x006EBA50) when not staging and the driver style is
    // not 1. The perfect-launch window lights while staging when range and
    // launch rpm are positive and rpm lies in [launch, launch + range].
    void* tachometer = nullptr;
    if (static_cast<::nfs::sim::RegisteredInterface*>(hud)->FindAndPublishKey(
        RegisteredInterface::Key<RegisteredInterface::Kind::Tachometer>(), &tachometer)) {
        const bool staging = Slot<Test>(vehicle, 0x20)(vehicle);
        volatile float rpm = Slot<Real>(engine, 0x4)(engine);
        if (!staging && Slot<Count>(vehicle, 0x30)(vehicle) != 1) {
            void* audio = nullptr;
            if (static_cast<::nfs::sim::RegisteredInterface*>(simable)->FindAndPublishKey(
                ::nfs::CodeAddress(0x00694080u), &audio)) {
                rpm = Slot<Real>(audio, 0x4)(audio);
            }
        }
        Slot<Value>(tachometer, 0x4)(tachometer, rpm);
        void* const engineTable = Table(engine);
        void* const limiterTable = Table(tachometer);
        const float top = At<Real*>(engineTable, 0xc)(engine);
        const float redline = Slot<Real>(engine, 8u)(engine);
        At<Limiter*>(limiterTable, 8u)(tachometer, redline, top);
        void* const gearboxTable = Table(gearbox);
        void* const gearTable = Table(tachometer);
        const int potential = At<Count*>(gearboxTable, 0x2c)(gearbox);
        const int gear = Slot<Count>(gearbox, 4u)(gearbox);
        At<TachGear*>(gearTable, 0xc)(tachometer, gear, potential, true);
        ForwardSample<Flag, Test>(tachometer, 0x10, gearbox, 0x10);
        Slot<Flag>(tachometer, 0x14)(tachometer, false);
        if (Slot<Test>(vehicle, 0x20)(vehicle)) {
            void* race = nullptr;
            if (static_cast<::nfs::sim::RegisteredInterface*>(engine)->FindAndPublishKey(
                ::nfs::CodeAddress(0x00668390u), &race)) {
                float range = 0.0f;
                volatile float launch =
                    Slot<Launch>(race, 0x4)(race, &range);
                const float zero = NFS_OBJ(sharedFloatZero);
                if (range > zero && launch > zero && rpm >= launch &&
                    Wide(launch) + range >= rpm) {
                    Slot<Flag>(tachometer, 0x14)(tachometer, true);
                }
            }
        }
    }

    // 0x006F1657..0x006F16D9: shift updater; traction is "not staging",
    // the engine temperature from the drag engine's heat (slot 8), the
    // blown flag from the engine damage (slot 4).
    void* shifter = nullptr;
    if (static_cast<::nfs::sim::RegisteredInterface*>(hud)->FindAndPublishKey(
        RegisteredInterface::Key<RegisteredInterface::Kind::ShiftLight>(), &shifter)) {
        const bool traction = !Slot<Test>(vehicle, 0x20)(vehicle);
        void* const gearboxTable = Table(gearbox);
        void* const shifterTable = Table(shifter);
        const int potential = At<Count*>(gearboxTable, 0x2c)(gearbox);
        const int state = Slot<Count>(gearbox, 0x28)(gearbox);
        const int gear = Slot<Count>(gearbox, 4u)(gearbox);
        At<ShiftGear*>(shifterTable, 4u)(shifter, gear, state, potential, traction);
        if (drag != nullptr) {
            ForwardSample<Value, Real>(shifter, 0xc, drag, 0x8);
        }
        if (damage != nullptr) {
            ForwardSample<Flag, Test>(shifter, 0x8, damage, 0x4);
        }
    }

    // 0x006F16E0..0x006F1766: turbo flag (HUD slot 0x20) and turbo meter,
    // then the engine temperature gauge from the drag engine.
    if (inductable != nullptr) {
        void* const currentHud = hud;
        void* const inductionTable = Table(inductable);
        void* const turboFlagTable = Table(currentHud);
        const int induction = At<Count*>(inductionTable, 4u)(inductable);
        At<Flag*>(turboFlagTable, 0x20)(hud, induction != 0);
        void* turbo = nullptr;
        if (static_cast<::nfs::sim::RegisteredInterface*>(hud)->FindAndPublishKey(
            RegisteredInterface::Key<RegisteredInterface::Kind::TurboMeter>(), &turbo)) {
            ForwardSample<Value, Real, true>(turbo, 0x4, inductable, 0xc);
        }
    }
    if (drag != nullptr) {
        void* gauge = nullptr;
        if (static_cast<::nfs::sim::RegisteredInterface*>(hud)->FindAndPublishKey(
            RegisteredInterface::Key<RegisteredInterface::Kind::EngineTemperatureGauge>(), &gauge)) {
            ForwardSample<Value, Real, true>(gauge, 0x4, drag, 0x8);
        }
    }

    // 0x006F1769..0x006F17ED: NOS, speed breaker, get-away meter.
    void* nos = nullptr;
    if (static_cast<::nfs::sim::RegisteredInterface*>(hud)->FindAndPublishKey(
        RegisteredInterface::Key<RegisteredInterface::Kind::NitrousMeter>(), &nos)) {
        volatile float amount = Slot<Real>(engine, 0x1c)(engine);
        void* const database = NFS_OBJ(bss_0091CF90, .field_00);
        const unsigned flags = View<HudPolicy>(database).flags;
        if ((((flags >> 3) & 1u) != 0 || ((flags >> 6) & 1u) != 0) &&
            View<HudPolicy>(database).allowNitrous == 0) {
            amount = 0.0f;
        }
        Slot<Value>(nos, 0x4)(nos, amount);
    }
    void* breaker = nullptr;
    if (static_cast<::nfs::sim::RegisteredInterface*>(hud)->FindAndPublishKey(
        RegisteredInterface::Key<RegisteredInterface::Kind::SpeedbreakerMeter>(), &breaker)) {
        Slot<Bits>(breaker, 0x4)(breaker, *reinterpret_cast<const volatile RawWord*>(&gameBreakerLevel));
    }
    void* getaway = nullptr;
    static_cast<::nfs::sim::RegisteredInterface*>(hud)->FindAndPublishKey(
        ::nfs::CodeAddress(0x005654a0u), &getaway);


}

void PlayerHudUpdate::PursuitBoard() {
    // 0x006F17F2..0x006F19C4: pursuit board, skipped in a race (+0x1960)
    // whose parameters (+0x1968) are not a pursuit race (0x005FBE70).
    void* const status = Global<void*>(::nfs::race::PublishedRaceStatus::Address());
    if (View<RaceHudState>(status).mode == 0 ||
        (View<RaceHudState>(status).parameters->ReadFlag(0x2b1f54f6u, 7u) != 0)) {
        void* board = nullptr;
        if (static_cast<::nfs::sim::RegisteredInterface*>(hud)->FindAndPublishKey(
            RegisteredInterface::Key<RegisteredInterface::Kind::PursuitBoard>(), &board)) {
            const bool chased = InPursuit(pursuit);
            void* const currentHud = hud;
            Slot<Flag>(currentHud, 0x1c)(currentHud, chased);
            SetPursuitFlag(board, 4u, pursuit);
            if (pursuit != nullptr) {
                ForwardSample<Flag, Test>(board, 0x18, pursuit, 0x28);
                ForwardSample<Value, Real>(board, 0x1c, pursuit, 0x18);
                ForwardSample<Value, Real>(board, 0x20, pursuit, 0x20);
                ForwardSample<Value, Real>(board, 0x24, pursuit, 0x24);
                ForwardSample<Number, Count>(board, 0x28, pursuit, 0xd0);
                // 0x006F18DC..0x006F190D: the cop type comes back through
                // a hidden pointer straight into its argument word.
                void* const reputationTable = Table(pursuit);
                void* const destroyedTable = Table(board);
                const int reputation = At<Count*>(reputationTable, 0xd8)(pursuit);
                const int multiplier =
                    Slot<Count>(pursuit, 0xd4)(pursuit);
                unsigned type = 0;
                Slot<TypeOut>(pursuit, 0xdc)(pursuit, &type);
                const int destroyed =
                    Slot<Count>(pursuit, 0x98)(pursuit);
                At<Destroyed*>(destroyedTable, 0x2c)(board, destroyed, type,
                                                     multiplier, reputation);
                ForwardSample<Number, Count>(board, 0x30, pursuit, 0x94);
                ForwardSample<Number, Count>(board, 0x34, pursuit, 0xa0);
                ForwardSample<Flag, Test>(board, 0x38, pursuit, 0x88);
                void* const timedTable = Table(board);
                const bool busted = Slot<Test>(pursuit, 0x74)(pursuit);
                const float bustedTime = Slot<Real>(pursuit, 0x60)(pursuit);
                At<TimedFlag*>(timedTable, 0x10)(board, bustedTime, busted);
                ForwardSample<Value, Real>(board, 0x14, pursuit, 0x118);
                if (perpetrator != nullptr) {
                    unsigned hidden = 0;
                    void* const hiddenSourceTable = Table(perpetrator);
                    void* const hiddenTable = Table(board);
                    const unsigned char hiddenFlag = At<Hidden*>(hiddenSourceTable, 0x34)(perpetrator, &hidden);
                    At<Flag*>(hiddenTable, 8u)(board, hiddenFlag);
                    Slot<Bits>(board, 0xc)(board, hidden);
                    void* const normalSourceTable = Table(perpetrator);
                    void* const countTable = Table(board);
                    const int fromCops = At<Count*>(normalSourceTable, 0x44)(perpetrator);
                    const int normal =
                        Slot<Count>(perpetrator, 0x40)(perpetrator);
                    At<Number*>(countTable, 0x3c)(board, static_cast<unsigned>(fromCops) + static_cast<unsigned>(normal));
                }
            }
        }
    }


}

void PlayerHudUpdate::Milestones() {
    // 0x006F19C8..0x006F1C1C: milestone board. A pursuit race that is not
    // the final epic chase (0x0056DC00) shows its one milestone; otherwise
    // an active pursuit lists the milestones of the current activity
    // (0x005E46D0 / 0x005DDA70 with the index at +0x10 -> +0xB0).
    void* milestones = nullptr;
    if (static_cast<::nfs::sim::RegisteredInterface*>(hud)->FindAndPublishKey(
        RegisteredInterface::Key<RegisteredInterface::Kind::MilestoneBoard>(), &milestones)) {
        void* const race = Global<void*>(::nfs::race::PublishedRaceStatus::Address());
        if (race != nullptr) {
            void* const params = const_cast<race::RaceParameters*>(View<RaceHudState>(race).parameters);
            if (params != nullptr &&
                (reinterpret_cast<const ::nfs::race::RaceParameters*>(params)->ReadFlag(0x2b1f54f6u, 7u) != 0) &&
                !::nfs::CodeAt<EpicChase>(0x0056dc00u)(
                    NFS_OBJ(bss_0091CF90, .field_00))) {
                // 0x006F1A22..0x006F1AF6.
                Slot<Number>(milestones, 0xc)(milestones, 1);
                Slot<Flag>(milestones, 0x8)(milestones, true);
                void* const iconTable = Table(milestones);
                const int kind =
                    static_cast<unsigned>(reinterpret_cast<const ::nfs::race::RaceParameters*>(params)->NameHash());
                void* const profile = NFS_OBJ(bss_0091CF90, .field_00);
                (void)profile;
                const int icon = __builtin_bit_cast(int,
                    ::nfs::frontend::MilestoneIconHash(static_cast<unsigned>(kind), 1));
                At<IndexNumber*>(iconTable, 0x10)(milestones, 0,
                                                            icon);
                void* const keyTable = Table(milestones);
                const unsigned keyValue = reinterpret_cast<const ::nfs::race::RaceParameters*>(params)->NameHash();
                At<IndexNumber*>(keyTable, 0x14)(milestones, 0, keyValue);
                void* const goalTable = Table(milestones);
                const float goal = reinterpret_cast<const ::nfs::race::RaceParameters*>(params)->RecordScalar();
                At<IndexValue*>(goalTable, 0x18)(milestones, 0, goal);
                void* const manager = ::nfs::attrib::GameplayManager::Current();
                void* const valueTable = Table(milestones);
                const int key = reinterpret_cast<const ::nfs::race::RaceParameters*>(params)->NameHash();
                const float currentValue = ::nfs::CodeAt<ValueOf>(0x005edc00u)(manager, key);
                At<IndexValue*>(valueTable, 0x20)(milestones, 0, currentValue);
                void* const textTable = Table(milestones);
                const int text = reinterpret_cast<const ::nfs::race::RaceParameters*>(params)->RecordInteger();
                At<IndexNumber*>(textTable, 0x24)(milestones, 0, text);
                void* const again = ::nfs::attrib::GameplayManager::Current();
                const int current =
                    static_cast<unsigned>(reinterpret_cast<const ::nfs::race::RaceParameters*>(params)->NameHash());
                volatile float value =
                    ::nfs::CodeAt<ValueOf>(0x005edc00u)(again,
                                                                current);
                // `fcomp; test ah,0x41; jp` -> clear: goal <= value.
                const bool done =
                    static_cast<long double>(reinterpret_cast<const ::nfs::race::RaceParameters*>(params)->RecordScalar()) <=
                    value;
                Slot<IndexFlag>(milestones, 0x1c)(milestones, 0,
                                                          done);
            } else if (InPursuit(pursuit)) {
                // 0x006F1B15..0x006F1BFB.
                void* const database = NFS_OBJ(bss_0091CF90, .field_00);
                const int index =
                    At<unsigned char>(At<void*>(database, 0x10), 0xb0);
                void* milestone =
                    reinterpret_cast<::nfs::attrib::GameplayManager*>(
                        static_cast<void*>(::nfs::attrib::GameplayManager::Current()))->FirstMilestone(0, index);
                unsigned char count = 0;
                while (milestone != nullptr) {
                    const int slot = count;
                    const unsigned milestoneKey = View<MilestoneHudState>(milestone).key;
                    void* const iconTable = Table(milestones);
                    void* const profile = NFS_OBJ(bss_0091CF90, .field_00);
                    (void)profile;
                    const int icon = __builtin_bit_cast(int,
                        ::nfs::frontend::MilestoneIconHash(milestoneKey, 1));
                    At<IndexNumber*>(iconTable, 0x10)(milestones, slot, icon);
                    const unsigned key = View<MilestoneHudState>(milestone).key;
                    Slot<IndexNumber>(milestones, 0x14)(milestones, slot, key);
                    const unsigned goal = View<MilestoneHudState>(milestone).goalWord;
                    Slot<IndexBits>(milestones, 0x18)(milestones, slot, goal);
                    void* const valueTable = Table(milestones);
                    const float value = ::nfs::Named<decltype(::nfs::race::GetValue_5ee220)>(&::nfs::race::GetValue_5ee220)(milestone);
                    At<IndexValue*>(valueTable, 0x20)(milestones, slot, value);
                    void* const textTable = Table(milestones);
                    const unsigned text = ::nfs::Named<::nfs::attrib::LocalizationTag>(&::nfs::attrib::GMilestone_GetLocalizationTag)(milestone);
                    At<IndexNumber*>(textTable, 0x24)(milestones, slot, text);
                    const unsigned char state =
                        View<MilestoneHudState>(milestone).state;
                    Slot<IndexFlag>(milestones, 0x1c)(
                        milestones, slot, state == 3 || state == 4);
                    milestone =
                        reinterpret_cast<::nfs::attrib::GameplayManager*>(
                            static_cast<void*>(::nfs::attrib::GameplayManager::Current()))->NextMilestone(
                                static_cast<::nfs::attrib::MilestoneRecord*>(milestone), 0, index);
                    ++count;
                }
                Slot<Number>(milestones, 0xc)(milestones, count);
                Slot<Flag>(milestones, 0x8)(milestones, false);
            }
        }
        SetPursuitFlag(milestones, 0x4, pursuit);
    }


}

void PlayerHudUpdate::BustedAndTime() {
    // 0x006F1C1F..0x006F1C98: busted meter.
    void* meter = nullptr;
    if (static_cast<::nfs::sim::RegisteredInterface*>(hud)->FindAndPublishKey(
        RegisteredInterface::Key<RegisteredInterface::Kind::BustedMeter>(), &meter)) {
        SetPursuitFlag(meter, 0x4, pursuit);
        if (pursuit != nullptr) {
            ForwardSample<Value, Real>(meter, 0xc, pursuit, 0x60);
            ForwardSample<Flag, Test>(meter, 0x10, pursuit, 0x74);
            if (perpetrator != nullptr) {
                unsigned hidden = 0;
                void* const sourceTable = Table(perpetrator);
                void* const hiddenTable = Table(meter);
                const unsigned char hiddenFlag = At<Hidden*>(sourceTable, 0x34)(perpetrator, &hidden);
                At<Flag*>(hiddenTable, 8u)(meter, hiddenFlag);
            }
        }
    }

    // 0x006F1C9B..0x006F1CD0: time extension, the race time remaining.
    if (::nfs::race::IsTollboothRaceActive()) {
        void* extension = nullptr;
        if (static_cast<::nfs::sim::RegisteredInterface*>(hud)->FindAndPublishKey(
            RegisteredInterface::Key<RegisteredInterface::Kind::TimeExtension>(), &extension)) {
            void* const race = Global<void*>(::nfs::race::PublishedRaceStatus::Address());
            void* const extensionTable = Table(extension);
            const float remaining = ::nfs::CodeAt<Real>(0x005fe090u)(race);
            At<Value*>(extensionTable, 4u)(extension, remaining);
        }
    }


}

void PlayerHudUpdate::RaceBoard() {
    // 0x006F1CD3..0x006F1E47: race information.
    if (View<RaceHudState>(Global<void*>(::nfs::race::PublishedRaceStatus::Address())).mode == 1) {
        void* board = nullptr;
        if (static_cast<::nfs::sim::RegisteredInterface*>(hud)->FindAndPublishKey(
            RegisteredInterface::Key<RegisteredInterface::Kind::RaceInformation>(), &board)) {
            void* const race = Global<void*>(::nfs::race::PublishedRaceStatus::Address());
            void* const countTable = Table(board);
            const int racerCount = ::nfs::race::RaceStatus::ReadRacerCount(static_cast<const ::nfs::race::RaceStatus*>(race));
            At<Number*>(countTable, 4u)(board, racerCount);
            const race::RaceParameters* const parameters = View<RaceHudState>(race).parameters;
            void* const lapTable = Table(board);
            const int lapCount = parameters->LapCount();
            At<Number*>(lapTable, 8u)(board, lapCount);
            void* const mine = Slot<Get>(owner, 0xc)(owner);
            void* const racer =
                ::nfs::CodeAt<RacerOf>(0x005e8b20u)(race, mine);
            if (racer != nullptr) {
                const int position = View<RacerHudState>(racer).position;
                Slot<Number>(board, 0xc)(board, position);
                const unsigned laps = View<RacerHudState>(racer).laps;
                Slot<Number>(board, 0x10)(board, laps + 1u);
                // 0x006F1D65..0x006F1DC5: types 6 and 7 count the time
                // left against the limit, (1 - left / limit) * 100.
                const int type =
                    ::nfs::Named<::nfs::sweep06::RaceKind>(&::nfs::sweep06::TailDelegate_404a70)(race);
                if (type >= 6 && type <= 7) {
                    volatile float left =
                        ::nfs::CodeAt<Real>(0x005fe090u)(race);
                    const long double limit =
                        static_cast<long double>(View<RaceHudState>(race).parameters->Read<float>(0x7585f041u));
                    const long double share =
                        (NFS_OBJ(sharedUnitAndBaseInterface, .unity) - left / limit) *
                        NFS_OBJ(earlySharedFloatHundred, .value);
                    Slot<Value>(board, 0x1c)(
                        board, static_cast<float>(share));
                } else {
                    void* const progressTable = Table(board);
                    const float progress = ::nfs::CodeAt<Real>(0x006004d0u)(racer);
                    At<Value*>(progressTable, 0x1c)(board, progress);
                }
                if (::nfs::Named<decltype(::nfs::camera::HasPositive_4684d0)>(&::nfs::camera::HasPositive_4684d0)(race)) {
                    void* const timeTable = Table(board);
                    const float remaining = ::nfs::CodeAt<Real>(0x005fe090u)(race);
                    At<Value*>(timeTable, 0x14)(board, remaining);
                    Slot<Number>(board, 0x18)(
                        board, View<RaceHudState>(race).lapFlag);
                } else {
                    void* const timeTable = Table(board);
                    const float lapTime = ::nfs::CodeAt<Real>(0x005ddec0u)(Bytes(racer, 0x14c));
                    At<Value*>(timeTable, 0x14)(board, lapTime);
                    Slot<Number>(board, 0x18)(board, 0);
                }
                if (::nfs::race::IsTollboothRaceActive()) {
                    const unsigned char finished = View<RacerHudState>(racer).crossedFinish;
                    unsigned crossed = View<RacerHudState>(racer).crossed;
                    if (finished != 0) ++crossed;
                    Slot<Number>(board, 0x20)(board, crossed);
                    const unsigned raceCrossed = View<RaceHudState>(race).crossed;
                    Slot<Number>(board, 0x24)(board, raceCrossed + 1u);
                }
            }
        }
    }


}

void PlayerHudUpdate::Leaderboard() {
    // 0x006F1E4A..0x006F204B: leader board, four places; the racer of
    // each place is searched by its position (+0x10).
    if (View<RaceHudState>(Global<void*>(::nfs::race::PublishedRaceStatus::Address())).mode == 1) {
        void* board = nullptr;
        if (static_cast<::nfs::sim::RegisteredInterface*>(hud)->FindAndPublishKey(
            RegisteredInterface::Key<RegisteredInterface::Kind::LeaderBoard>(), &board)) {
            void* const race = Global<void*>(::nfs::race::PublishedRaceStatus::Address());
            void* const countTable = Table(board);
            const int racerCount = ::nfs::race::RaceStatus::ReadRacerCount(static_cast<const ::nfs::race::RaceStatus*>(race));
            At<Number*>(countTable, 4u)(board, racerCount);
            const race::RaceParameters* const parameters = View<RaceHudState>(race).parameters;
            void* const lapTable = Table(board);
            const int lapCount = parameters->LapCount();
            At<Number*>(lapTable, 8u)(board, lapCount);
            void* const current = Global<void*>(::nfs::race::PublishedRaceStatus::Address());
            void* const simableNow = Slot<Get>(owner, 0xc)(owner);
            void* const mine =
                ::nfs::CodeAt<RacerOf>(0x005e8b20u)(current,
                                                            simableNow);
            for (int place = 0; place < 4; ++place) {
                const int position = place + 1;
                int found = -1;
                for (int index = 0;
                     index < ::nfs::race::RaceStatus::ReadRacerCount(static_cast<const ::nfs::race::RaceStatus*>(race));
                     ++index) {
                    void* const entry =
                        ::nfs::CodeAt<RacerAt>(0x005dbed0u)(race,
                                                                    index);
                    if (View<RacerHudState>(entry).position == position) {
                        found = index;
                        break;
                    }
                }
                Slot<IndexNumber>(board, 0x24)(board, place, 0);
                if (found < 0) {
                    continue;
                }
                void* const racer =
                    ::nfs::CodeAt<RacerAt>(0x005dbed0u)(race, found);
                // 0x006F1F43..0x006F1F93: headset of an online racer.
                if (::nfs::Named<::nfs::race::Pending>(&::nfs::race::Pending_735620)(
                        reinterpret_cast<void*>(NFS_AT(onlineManagerStorage)))) {
                    void* const entity =
                        ::nfs::CodeAt<Get>(0x0041eba0u)(racer);
                    if (entity != nullptr) {
                        void* const object =
                            Slot<Get>(entity, 0x20)(entity);
                        if (object != nullptr) {
                            void* online = nullptr;
                            if (static_cast<::nfs::sim::RegisteredInterface*>(object)->FindAndPublishKey(
                                RegisteredInterface::Key<RegisteredInterface::Kind::OnlinePlayer>(), &online)) {
                                void* const account =
                                    Slot<Get>(online, 0x8)(online);
                                if (account != nullptr) {
                                    Slot<IndexNumber>(board, 0x24)(
                                        board, place,
                                        At<unsigned char>(account, 0xf9e));
                                }
                            }
                        }
                    }
                }
                if (racer == mine) {
                    Slot<Number>(board, 0xc)(board, place);
                }
                const char* const racerName = View<RacerHudState>(racer).name;
                Slot<IndexText>(board, 0x10)(board, place, racerName);
                const int racerPosition = View<RacerHudState>(racer).position;
                Slot<IndexNumber>(board, 0x14)(board, place, racerPosition);
                const unsigned eventBits = View<RacerHudState>(racer).eventBits;
                Slot<IndexBits>(board, 0x18)(board, place, eventBits);
                void* const player = Interface(0x4c);
                void* const progressTable = Table(board);
                const float time = ::nfs::CodeAt<Real>(0x005ddec0u)(
                    Bytes(racer, 0x14c));
                const float percent =
                    ::nfs::CodeAt<Real>(0x006004d0u)(racer);
                At<Progress*>(progressTable, 0x20)(board, place, percent,
                                                    time, player);
                const int laps = View<RacerHudState>(racer).laps;
                void* const lapTable = Table(board);
                const float lapTime = ::nfs::CodeAt<Real>(0x005ddec0u)(
                    Bytes(racer, 0x158));
                At<Laps*>(lapTable, 0x1c)(board, place, laps, lapTime,
                                                Interface(0x4c));
                Slot<IndexNumber>(board, 0x28)(
                    board, place, View<RacerHudState>(racer).flag1f);
                Slot<IndexNumber>(board, 0x2c)(
                    board, place, View<RacerHudState>(racer).flag1c);
            }
        }
    }


}

void PlayerHudUpdate::CostAndHeat() {
    // 0x006F2051..0x006F20CA: cost to state; a new activity key (+8 of
    // 0x006F00C0) first clears the shown cost.
    void* cost = nullptr;
    if (static_cast<::nfs::sim::RegisteredInterface*>(hud)->FindAndPublishKey(
        RegisteredInterface::Key<RegisteredInterface::Kind::CostToState>(), &cost)) {
        if (InPursuit(pursuit)) {
            Slot<Flag>(cost, 0x8)(cost, true);
            void* const activity =
                ::nfs::CodeAt<ActivityOf>(0x006f00c0u)(pursuit);
            if (activity != nullptr &&
                At<int>(activity, 0x8) != lastActivityKey) {
                Slot<Number>(cost, 0x4)(cost, 0);
                lastActivityKey = At<int>(activity, 0x8);
            }
            ForwardSample<Number, Count>(cost, 0x4, pursuit, 0xe0);
        } else {
            Slot<Flag>(cost, 0x8)(cost, false);
        }
    }

    // 0x006F20CD..0x006F2131: wrong way (human AI slot 0x24) and heat.
    void* wrong = nullptr;
    if (static_cast<::nfs::sim::RegisteredInterface*>(hud)->FindAndPublishKey(
        RegisteredInterface::Key<RegisteredInterface::Kind::WrongWayWarning>(), &wrong)) {
        ForwardSample<Flag, Test>(wrong, 0x4, human, 0x24);
    }
    void* heat = nullptr;
    if (static_cast<::nfs::sim::RegisteredInterface*>(hud)->FindAndPublishKey(
        RegisteredInterface::Key<RegisteredInterface::Kind::HeatMeter>(), &heat) &&
        perpetrator != nullptr) {
        volatile float level =
            Slot<Real>(perpetrator, 0x4)(perpetrator);
        Slot<Value>(heat, 0x4)(heat, level);
        ::nfs::attrib::GameplayManager::Current()->TrackValue(reinterpret_cast<const char*>(NFS_AT(rdata_008B0608)), level);
    }


}

void PlayerHudUpdate::Finish() {
    // 0x006F2136..0x006F2187: pursuit state (status slot 0x114 == 2 is
    // busted), then the HUD's own update.
    const bool busted = pursuit != nullptr &&
                        Slot<Count>(pursuit, 0x114)(pursuit) == 2;
    const bool chased = InPursuit(pursuit);
    ::nfs::CodeAt<Chase>(0x006ede30u)(self, chased, busted);
    void* const currentHud = hud;
    if (currentHud != nullptr) {
        const unsigned capturedDt = dtWord;
        auto* const update = Slot<HudUpdate>(currentHud, 4u);
        update(currentHud, Interface(0x4c), capturedDt);
    }

    // 0x006F218A..0x006F2238: closer than 25 to the target, the speed
    // thresholds 67, 89.4 and 80.5 go to the three infraction flags.
    if (InPursuit(pursuit) &&
        Slot<WideReal>(pursuit, 0x128)(pursuit) <
            NFS_OBJ(rdata_008B01B8, .field_00)) {
        const long double speed =
            Slot<WideReal>(vehicle, 0x90)(vehicle);
        const volatile bool high = speed > NFS_OBJ(rdata_008A3814);
        const volatile bool middle = speed > NFS_OBJ(speedingInfractionSpeed);
        const volatile bool low = speed > NFS_OBJ(rdata_008A3810);
        race::InfractionTracker::Current()->SetObservedFlag(2u, 0x02u, low);
        race::InfractionTracker::Current()->SetObservedFlag(1u, 0x04u, high);
        race::InfractionTracker::Current()->SetObservedFlag(0u, 0x01u, middle);
    }

    if (View<RaceHudState>(Global<void*>(::nfs::race::PublishedRaceStatus::Address())).mode == 0) {
        static_cast<LocalPlayer*>(self)->UpdateZoneNotice();
    }
    ::nfs::Named<Tally>(&::nfs::frontend::Snapshot_56a440)(
        &::nfs::frontend::CurrentPursuitData(), pursuit, perpetrator, -1);
}

}  // namespace

void LocalPlayer::UpdateHud(float dt) {
    unsigned word;
    std::memcpy(&word, &dt, sizeof(word));
    UpdateHudArgument(word);
}
void LocalPlayer::UpdateHudArgument(const volatile unsigned& dtWord) {
    PlayerHudUpdate frame(*this, dtWord);
    if (!frame.Prepare()) return;
    frame.Gauges();
    frame.PursuitBoard();
    frame.Milestones();
    frame.BustedAndTime();
    frame.RaceBoard();
    frame.Leaderboard();
    frame.CostAndHeat();
    frame.Finish();
}

}  // namespace nfs::sim
