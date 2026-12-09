#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/early_shared_numeric_operands.h"
#include "game/net/sessions/online_manager_storage.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/sim/cinematic_storage.h"
#include "game/ai/pursuit/racer_busted_pursuit_record.h"
#include "game/attrib/keys/pursuit_stat_names.h"
#include "game/time/published_clock_ticks.h"
#include "game/audio/speech/current_sound_ai.h"
#include "game/race/status/race_publication.h"
#include "game/audio/state/audio_feature_gates.h"
#include "game/race/infractions/infraction_tracker.h"
#include "game/attrib/database/attribute_entries.h"
#include "core/hash.h"
#include "game/ai/legacy/groundsupportrequest.h"
#include "game/ai/racing/roadblock_proximity.h"
#include "game/sim/random.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/race/parameters/race_parameters.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "core/original.h"
#include "game/math/legacy/rawmath.h"
#include "core/x87.h"
#include "game/ai/pursuit/aipursuit.h"
#include "game/ai/pursuit/pursuit_perf.h"
#include "game/attrib/legacy/goalfactory.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/ai/original_data/manager_publication.h"

#include <cstdint>

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::sweep06 {
long double Distance_4100a0(const float* a, const float* b);
using Distance_4100a0Fn = long double(const float* a, const float* b);
}  // namespace nfs::sweep06

namespace nfs::math {
float LargerThenCapped(float left, float right, float cap);
using LargerThenCappedFn = float(float left, float right, float cap);

}  // namespace nfs::math

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::ai {
long double NFS_THISCALL FloatRange_402870(void* self, float range);
long double NFS_THISCALL GetSpeed_409ed0(void* self);
}  // namespace nfs::ai
namespace nfs::attrib {
void* NFS_THISCALL Attrib_Gen_pursuitlevels_CopFormations(void* owner, int index);
}  // namespace nfs::attrib
namespace nfs::frontend {
void NFS_THISCALL Hermes_Message_Deliver(void* self);
}  // namespace nfs::frontend
namespace nfs::message {
void* NFS_THISCALL MPerpBusted_MPerpBusted(void* self, unsigned payload);
}  // namespace nfs::message
namespace nfs::race {
void NFS_THISCALL ForceStop_5e9240(void* self);
}  // namespace nfs::race
namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);
}  // namespace nfs::stl
namespace nfs::sweep06 {
void* NFS_THISCALL UCrc32_UCrc32(void* self, const char* text);
}  // namespace nfs::sweep06


// The per-tick task of AIPursuit (zAI.obj), reached through slot +0x04 of
// its ITaskable table 0x008928E4 (the subobject at AIPursuit+0x08).

namespace nfs::ai {
namespace {
constexpr float roadblockSupportRange = 60.0f;


template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// Native +0x260 decisions used by the task stages; the stored word remains
// volatile unsigned so unmodeled values and other writers keep their bits.
enum PursuitEndReason : unsigned {
    kPursuitActive = 0u,
    kWithdrawalPending = 1u,
    kPursuitCooldown = 2u,
    kTargetBusted = 3u,
    kTargetEscaped = 4u,
};

inline long double Wide(float value) { return value; }

// Every `fstp DWORD` of the original: the value leaves the register stack
// rounded to a float.
inline float Round(long double value) {
    volatile float slot = value;
    return slot;
}

// A word the original moves with `mov` and later loads onto the x87 stack.
inline float FloatOf(unsigned bits) {
    float value;
    __builtin_memcpy(&value, &bits, sizeof value);
    return value;
}

inline unsigned WordAt(const void* base, unsigned offset) {
    unsigned bits;
    __builtin_memcpy(&bits, static_cast<const unsigned char*>(base) + offset, sizeof bits);
    return bits;
}

inline float Constant(unsigned address) {
    return Global<const float>(address);
}

}  // namespace

// Table slots, all thiscall; the stack words are the pushes at the call
// sites, checked against the implementers where one is named: AIPursuit
// 0x00892770 (+0x8C 0x0040AD80, +0x138 0x0040A9B0, +0x114 0x00433B60, +0x58
// 0x0040AE80, +0x0C 0x00433C90, +0x4C 0x00419890 `ret 0x4`, +0x78 through
// 0x00402900 `ret 0x4`, +0x110 0x004198E0, +0x24 0x004338F0 wide),
// AIPerpVehicle's IPerpetrator 0x00892250 (+0x04 GetHeat, +0x08 SetHeat
// `ret 0x4`, +0x10 GetPursuitLevelAttrib, +0x2C/+0x30 IsHidden..., +0x3C
// 0x00409480 `ret 0x4`), AIRoadBlock 0x00892130 (+0x24 byte, +0x28/+0x2C
// word, +0x44 0x0042BD00 `ret 0xC`, +0x4C byte, +0x0C through 0x00406630
// `ret 0x4`), AIVehiclePursuit's IPursuitAI 0x00891D48 (+0x74 wide, +0x88,
// +0x0C, +0x48 `ret 0x4`, +0x1C) and PVehicle 0x008AA828 (+0x88, +0x7C,
// +0x0C, +0xA4 `ret 0x4`).
using TaskPredicate = bool NFS_THISCALL(void* self);
using TaskNotify = void NFS_THISCALL(void* self);
using TaskIntegerQuery = int NFS_THISCALL(void* self);
using TaskObjectQuery = void* NFS_THISCALL(void* self);
using TaskWideQuery = long double NFS_THISCALL(void* self);
using TaskCountQuery = unsigned short NFS_THISCALL(void* self);
using TaskHandleQuery = unsigned NFS_THISCALL(void* self);
using TaskVehiclePredicate = bool NFS_THISCALL(void* self, void* vehicle);
using TaskIntegerCommand = void NFS_THISCALL(void* self, int value);
using TaskGoalCommand = void NFS_THISCALL(void* self, void* context);
using TaskFloatCommand = void NFS_THISCALL(void* self, float value);
using TaskGoalKeyCommand = void NFS_THISCALL(void* self,
                                               const unsigned* key);
using TaskPositionQuery = const float* NFS_THISCALL(void* self);
// Slot +0x44 of the road block: elapsed time, the flat distance out, the
// nearest vehicle out; wide answer.
using TaskRoadblockGap = RoadblockGap;

// 0x00419C30 AIPursuit::UpdateJerk / 0x00443300 UpdateFormation, `ret 0x4`.
using TaskElapsedCommand = void NFS_THISCALL(void* pursuit, unsigned elapsed);
// 0x0040E200 / 0x0040E6C0 / 0x0040E100 -- the interface under a key into
// the out word, `ret 0x4`, answers al.
using TaskInterfaceQuery = bool NFS_THISCALL(void* owner, void** out);
// 0x005D59F0 -- _IList::Find, `ret 0x4`.
using TaskRegistryQuery = void* NFS_THISCALL(void* list, unsigned key);
// 0x005EDA20 -- GManager::TrackValue, `ret 0x8`.
// 0x0040A7C0 -- MNotifyPursuitLength's constructor, `ret 0x8`; the length
// goes over as the word of +0xF4.
using TaskLengthMessage = void* NFS_THISCALL(void* message, unsigned handle,
                                                unsigned length);
// 0x00654AF0 -- `ret 0x4`, the kind by value.
using TaskPostMessage = void NFS_THISCALL(void* message, unsigned kind);
// 0x00408150 -- MPerpBusted's constructor, `ret 0x4`.
using TaskBustedMessageConstructor = void* NFS_THISCALL(void* message,
                                                unsigned handle);
// 0x004023C0 -- UCrc32::UCrc32(const char*), `ret 0x4`.
using TaskCrcConstructor = void* NFS_THISCALL(void* crc, const char* text);
// 0x00404AC0 -- GRaceStatus::IsChallengeRace, cdecl.
using TaskChallengeQuery = bool();
// 0x00403240 -- ScaleEscalationPerBucket, `ret 0x4`.
using TaskEscalationScale = const float* NFS_THISCALL(void* levels, int bucket);
// 0x00402060 -- bClamp, cdecl, wide answer.
// 0x00403340 -- StaggerFormationTime, plain `ret`.
using TaskFormationStagger = const unsigned* NFS_THISCALL(void* levels);
// 0x00402F90 -- CopFormations(index), `ret 0x4`.
using TaskFormationQuery = void* NFS_THISCALL(void* levels, int index);
// 0x00402870 -- SimRandom::_SimRandom_FloatRange, `ret 0x4`, wide.
// 0x004100A0 -- distance, cdecl, wide.
// 0x005C5E80 -- `fld; fsqrt; ret`, cdecl.
// 0x00454810 -- Attrib::Instance::GetAttributePointer, `ret 0x8`.
// 0x006269B0 -- Attrib::DefaultDataArea, cdecl.
// 0x005E8B20 -- GRaceStatus::GetRacerInfo, `ret 0x4`.
using TaskRacerQuery = void* NFS_THISCALL(void* status, void* simable);

namespace {

struct PursuitTaskRosterTable {
    void* unknown0[3];
    TaskIntegerQuery* engagedCount;
    void* unknown10[5];
    TaskWideQuery* requiredCooldown;
    void* unknown28[9];
    TaskVehiclePredicate* acceptsVehicle;
    void* unknown50[2];
    TaskPredicate* formationLocked;
    void* unknown5c[7];
    TaskVehiclePredicate* attachRoadblockVehicle;
    void* unknown7c[4];
    TaskPredicate* playerPursuit;
    void* unknown90[32];
    TaskNotify* bustTarget;
    TaskIntegerQuery* pursuitState;
    void* unknown118[8];
    TaskNotify* resetVehicleState;
};
struct __attribute__((may_alias)) PursuitTaskRoster {
    PursuitTaskRosterTable* volatile table;
};
static_assert(offsetof(PursuitTaskRosterTable, engagedCount) == 0xc);
static_assert(offsetof(PursuitTaskRosterTable, requiredCooldown) == 0x24);
static_assert(offsetof(PursuitTaskRosterTable, acceptsVehicle) == 0x4c);
static_assert(offsetof(PursuitTaskRosterTable, formationLocked) == 0x58);
static_assert(offsetof(PursuitTaskRosterTable, attachRoadblockVehicle) == 0x78);
static_assert(offsetof(PursuitTaskRosterTable, playerPursuit) == 0x8c);
static_assert(offsetof(PursuitTaskRosterTable, bustTarget) == 0x110);
static_assert(offsetof(PursuitTaskRosterTable, pursuitState) == 0x114);
static_assert(offsetof(PursuitTaskRosterTable, resetVehicleState) == 0x138);
struct TaskPerpetratorTable {
    void* unknown0[1];
    TaskWideQuery* heat;
    TaskFloatCommand* setHeat;
    void* unknownc[1];
    TaskObjectQuery* levels;
    void* unknown14[6];
    TaskPredicate* hidden;
    TaskPredicate* hiddenByWorld;
    void* unknown34[2];
    TaskIntegerCommand* awardPursuitPoints;
};
struct __attribute__((may_alias)) TaskPerpetrator {
    TaskPerpetratorTable* volatile table;
};
static_assert(offsetof(TaskPerpetratorTable, heat) == 0x4);
static_assert(offsetof(TaskPerpetratorTable, setHeat) == 0x8);
static_assert(offsetof(TaskPerpetratorTable, levels) == 0x10);
static_assert(offsetof(TaskPerpetratorTable, hidden) == 0x2c);
static_assert(offsetof(TaskPerpetratorTable, hiddenByWorld) == 0x30);
static_assert(offsetof(TaskPerpetratorTable, awardPursuitPoints) == 0x3c);
struct TaskVehicleTable {
    void* unknown0[3];
    TaskPositionQuery* position;
    void* unknown10[27];
    TaskPredicate* released;
    void* unknown80[2];
    TaskPredicate* active;
    void* unknown8c[6];
    TaskIntegerCommand* setForceStop;
};
struct __attribute__((may_alias)) TaskVehicle {
    TaskVehicleTable* volatile table;
};
static_assert(offsetof(TaskVehicleTable, position) == 0xc);
static_assert(offsetof(TaskVehicleTable, released) == 0x7c);
static_assert(offsetof(TaskVehicleTable, active) == 0x88);
static_assert(offsetof(TaskVehicleTable, setForceStop) == 0xa4);
struct TaskMindTable {
    void* unknown0[3];
    TaskNotify* flee;
    void* unknown10[3];
    TaskNotify* stop;
    void* unknown20[10];
    TaskGoalKeyCommand* setGoal;
    void* unknown4c[10];
    TaskWideQuery* timeSinceSeen;
    void* unknown78[4];
    TaskNotify* engage;
};
struct __attribute__((may_alias)) TaskMind {
    TaskMindTable* volatile table;
};
static_assert(offsetof(TaskMindTable, flee) == 0xc);
static_assert(offsetof(TaskMindTable, stop) == 0x1c);
static_assert(offsetof(TaskMindTable, setGoal) == 0x48);
static_assert(offsetof(TaskMindTable, timeSinceSeen) == 0x74);
static_assert(offsetof(TaskMindTable, engage) == 0x88);
struct TaskRoadblockTable {
    void* unknown0[3];
    TaskVehiclePredicate* removeVehicle;
    void* unknown10[5];
    TaskPredicate* blocked;
    TaskCountQuery* firstCount;
    TaskCountQuery* secondCount;
    void* unknown30[5];
    TaskRoadblockGap* updateGap;
    void* unknown48[1];
    TaskPredicate* complete;
};
struct __attribute__((may_alias)) TaskRoadblock {
    TaskRoadblockTable* volatile table;
};
static_assert(offsetof(TaskRoadblockTable, removeVehicle) == 0xc);
static_assert(offsetof(TaskRoadblockTable, blocked) == 0x24);
static_assert(offsetof(TaskRoadblockTable, firstCount) == 0x28);
static_assert(offsetof(TaskRoadblockTable, secondCount) == 0x2c);
static_assert(offsetof(TaskRoadblockTable, updateGap) == 0x44);
static_assert(offsetof(TaskRoadblockTable, complete) == 0x4c);
struct TaskSimableTable {
    void* unknown0[13];
    TaskHandleQuery* handle;
    void* unknown38[7];
    TaskObjectQuery* body;
};
struct __attribute__((may_alias)) TaskSimable {
    TaskSimableTable* volatile table;
};
static_assert(offsetof(TaskSimableTable, handle) == 0x34);
static_assert(offsetof(TaskSimableTable, body) == 0x54);
struct TaskBodyTable {
    void* unknown0[5];
    TaskIntegerQuery* mode;
    void* unknown18[6];
    TaskWideQuery* speed;
};
struct __attribute__((may_alias)) TaskBody {
    TaskBodyTable* volatile table;
};
static_assert(offsetof(TaskBodyTable, mode) == 0x14);
static_assert(offsetof(TaskBodyTable, speed) == 0x30);
struct TaskHudTable {
    void* unknown0[25];
    TaskPredicate* bustProgressSuppressed;
};
struct __attribute__((may_alias)) TaskHud {
    TaskHudTable* volatile table;
};
static_assert(offsetof(TaskHudTable, bustProgressSuppressed) == 0x64);
struct TaskSpeechTable {
    void* unknown0[11];
    TaskIntegerCommand* announceEvasion;
};
struct __attribute__((may_alias)) TaskSpeech {
    TaskSpeechTable* volatile table;
};
static_assert(offsetof(TaskSpeechTable, announceEvasion) == 0x2c);
template<class T> T* Borrow(void* object) { return static_cast<T*>(object); }
// Borrowed target and attribute prefixes, not allocation-size declarations.
struct __attribute__((may_alias)) TaskTarget {
    unsigned char unknown00[0x10];
    float position[3];
    void* volatile simable;
    unsigned char unknown20[0xc];
    unsigned char volatile active;
};
struct __attribute__((may_alias)) TaskLevelLayout {
    unsigned char unknown00[0x78];
    float volatile heatTime;
    unsigned char unknown7c[4];
    float volatile cooldownSupportCap;
    unsigned char unknown84[4];
    unsigned volatile pursuitPoints;
    unsigned char unknown8c[4];
    unsigned volatile cooldownTimeBits;
    unsigned char unknown94[4];
    unsigned volatile engagementRadiusBits;
    unsigned char unknown9c[4];
    unsigned volatile withdrawalDelayBits;
    unsigned char unknowna4[0xc];
    float volatile escapeDistance;
};
struct __attribute__((may_alias)) TaskLevels {
    unsigned char unknown00[8];
    TaskLevelLayout* volatile layout;
};
struct __attribute__((may_alias)) TaskFormation {
    int volatile kind;
    unsigned volatile staggerBits;
    float volatile weight;
};
struct __attribute__((may_alias)) TaskGroundSupport {
    unsigned char unknown00[0x74];
    float volatile timeLeft;
    int volatile state;
};
struct __attribute__((may_alias)) TaskRaceStatus {
    unsigned char unknown00[0x1960];
    int volatile state;
    unsigned char unknown1964[4];
    const race::RaceParameters* volatile parameters;
};
struct __attribute__((may_alias)) TaskRaceContext {
    unsigned char unknown00[0x10];
    unsigned volatile raceWord;
};
struct __attribute__((may_alias)) TaskEscalationBucket {
    unsigned char unknown00[0xb0];
    unsigned char volatile value;
};
struct __attribute__((may_alias)) TaskClock {
    unsigned char unknown00[0x138];
    int volatile state;
};
struct __attribute__((may_alias)) TaskBustedMessage {
    unsigned unknown00;
    unsigned volatile kind;
};
static_assert(offsetof(TaskRaceStatus, state) == 0x1960);
static_assert(offsetof(TaskRaceStatus, parameters) == 0x1968);
static_assert(offsetof(TaskRaceContext, raceWord) == 0x10);
static_assert(offsetof(TaskEscalationBucket, value) == 0xb0);
static_assert(offsetof(TaskClock, state) == 0x138);
static_assert(offsetof(TaskBustedMessage, kind) == 4);
struct __attribute__((may_alias)) TaskRegistered {
    unsigned unknown00;
    void* volatile registry;
};
static_assert(offsetof(TaskTarget, position) == 0x10);
static_assert(offsetof(TaskTarget, simable) == 0x1c);
static_assert(offsetof(TaskTarget, active) == 0x2c);
static_assert(offsetof(TaskLevels, layout) == 8);
static_assert(offsetof(TaskLevelLayout, heatTime) == 0x78);
static_assert(offsetof(TaskLevelLayout, cooldownSupportCap) == 0x80);
static_assert(offsetof(TaskLevelLayout, pursuitPoints) == 0x88);
static_assert(offsetof(TaskLevelLayout, cooldownTimeBits) == 0x90);
static_assert(offsetof(TaskLevelLayout, engagementRadiusBits) == 0x98);
static_assert(offsetof(TaskLevelLayout, withdrawalDelayBits) == 0xa0);
static_assert(offsetof(TaskLevelLayout, escapeDistance) == 0xb0);
static_assert(offsetof(TaskGroundSupport, timeLeft) == 0x74);
static_assert(offsetof(TaskGroundSupport, state) == 0x78);
static_assert(sizeof(TaskFormation) == 0xc);

// Attribute `key` of the pursuit levels, or the default data area.
float* PursuitAttribute(void* levels, unsigned key) {
    float* value = static_cast<float*>(::nfs::attrib::GetValuePtr(levels, key, 0u));
    if (value == nullptr) {
        value = static_cast<float*>(::nfs::attrib::DefaultValuePtr(4u));
    }
    return value;
}

void* TargetSimable(void* target) {
    return Borrow<TaskTarget>(target)->simable;
}

// MPerpBusted for the target with `kind` in its +0x04, delivered.
void DeliverBusted(void* simable, unsigned kind) {
    alignas(4) unsigned char message[0x14];
    const unsigned handle =
        Borrow<TaskSimable>(simable)->table->handle(simable);
    void* const built =
        ::nfs::Named<TaskBustedMessageConstructor>(&::nfs::message::MPerpBusted_MPerpBusted)(message, handle);
    Borrow<TaskBustedMessage>(built)->kind = kind;
    ::nfs::Named<TaskNotify>(&::nfs::frontend::Hermes_Message_Deliver)(built);
}

}  // namespace

// State shared by the native tick blocks. In particular, roadFlatSeed keeps
// the iterator bits consumed by AIRoadBlock's early exit instead of inventing
// a zero distance when that callback leaves the output unwritten.
using TaskElapsedFloat = float __attribute__((may_alias));
struct PursuitTick {
    volatile unsigned& elapsedWord;

    // Numeric uses reload the physical incoming cell at their native stage.
    const volatile TaskElapsedFloat& Elapsed() const {
        return *reinterpret_cast<const volatile TaskElapsedFloat*>(&elapsedWord);
    }
    float oldLength;
    void* levels = nullptr;
    void* perpetrator = nullptr;
    bool player = false;
    bool heatKnown = false;
    int heatLevel = 0;
    float nearest = 0.0f;
    float flat = 0.0f;
    unsigned roadFlatSeed = 0;
    float cruiseSpeed = 0.0f;
};

namespace {
using TaskFloatBits = unsigned __attribute__((may_alias));
void StoreBits(volatile float& destination, unsigned bits) {
    *reinterpret_cast<volatile TaskFloatBits*>(&destination) = bits;
}
unsigned ReadBits(const volatile float& value) {
    return *reinterpret_cast<const volatile TaskFloatBits*>(&value);
}
}

bool AIPursuit::OnTask(unsigned task, volatile unsigned& elapsed_bits) {
    if (task == this->cooldownTask) {
        const long double cooled =
            Wide(this->bustProgressStep) + this->bustProgress;
        this->bustProgress = Round(cooled);
        if (cooled < Constant(NFS_AT(sharedFloatZero))) {
            StoreBits(this->bustProgress, 0u);
        }
        return true;
    }
    if (task != this->pursuitTask) {
        return true;
    }
    if (Borrow<TaskTarget>(this->target)->active == 0) {
        pursuit_perf::Inactive(this, this->pursuitEndReason);
        return true;
    }

    // 0x00443C05..0x00443C35: not a pursuit race only when the race status
    // is in state 1 and its parameters are missing or say no.
    unsigned char pursuitRace = 1;
    void* const status = Global<void*>(::nfs::race::PublishedRaceStatus::Address());
    if (status != nullptr && Borrow<TaskRaceStatus>(status)->state == 1) {
        const race::RaceParameters* const parameters = Borrow<TaskRaceStatus>(status)->parameters;
        if (parameters == nullptr ||
            !(reinterpret_cast<const ::nfs::race::RaceParameters*>(parameters)->ReadFlag(0x2b1f54f6u, 7u) != 0)) {
            pursuitRace = 0;
        }
    }
    const unsigned initialElapsedWord = elapsed_bits;
    // 0x00443C3C..45 publishes statistics with the jerk argument pending.
    UpdateJerkForTask(initialElapsedWord, pursuitRace);
    UpdateFormation(initialElapsedWord);
    PursuitTick tick{elapsed_bits, this->roadblockElapsedTime};
    UpdateTaskTarget(tick);
    AdvanceTaskTimers(tick);
    SelectTaskFormation(tick);
    SurveyTaskVehicles(tick);
    UpdateTaskRoadblock(tick);
    UpdateTaskBust(tick);
    UpdateTaskEvasion(tick);
    pursuit_perf::Observe(this, tick.player, tick.heatKnown, tick.heatLevel,
                          this->pursuitEndReason);
    return true;
}


void AIPursuit::UpdateTaskTarget(PursuitTick& tick) {
    void* const pursuit = &this->field_48;
    const float oldLength = tick.oldLength;
    void*& levels = tick.levels;
    void*& perp = tick.perpetrator;
    tick.player = Borrow<PursuitTaskRoster>(pursuit)->table->playerPursuit(pursuit);

    if (CodeAt<TaskInterfaceQuery>(0x0040e200u)(this->target,
                                                 &perp)) {
        void* const bucketLevels =
            Borrow<TaskPerpetrator>(perp)->table->levels(perp);
        if (this->engagementAllowance == 0) {
            Borrow<PursuitTaskRoster>(pursuit)->table->resetVehicleState(pursuit);
        }
        if (Borrow<PursuitTaskRoster>(pursuit)->table->pursuitState(pursuit) != 2) {
            // 0x00443CBE..0x00443D3E: the pursuit length and its notice.
            if (this->statisticsEnabled != 0) {
                const long double grown =
                    Wide(tick.Elapsed()) + this->roadblockElapsedTime;
                const float length = Round(grown);
                this->roadblockElapsedTime = length;
                ::nfs::attrib::GameplayManager::Current()->TrackValue(::nfs::attrib::pursuit_stat_names::Duration(), length);
            }
            const int before = ::nfs::math::IntegerConversion::ToInt32(Wide(oldLength));
            const int after = ::nfs::math::IntegerConversion::ToInt32(Wide(this->roadblockElapsedTime));
            if (before != after) {
                alignas(4) unsigned char message[0x18];
                void* const simable = TargetSimable(this->target);
                const unsigned lengthBits = ReadBits(this->roadblockElapsedTime);
                const unsigned handle =
                    Borrow<TaskSimable>(simable)->table->handle(simable);
                void* const built = CodeAt<TaskLengthMessage>(0x0040a7c0u)(
                    message, handle, lengthBits);
                ::nfs::CodeAt<TaskPostMessage>(0x00654af0u)(built, 0x20d60dbfu);
            }

            // 0x00443D3E..0x00443DC3: heat plus elapsed over the bucket
            // scale (the raw attribute when the race word is -0xA8).
            float heat = Round(Borrow<TaskPerpetrator>(perp)->table->heat(perp));
            if (bucketLevels != nullptr) {
                TaskLevelLayout* const layout = Borrow<TaskLevels>(bucketLevels)->layout;
                const float base = layout->heatTime;
                StoreBits(this->cooldownTime, layout->cooldownTimeBits);
                long double divisor = base;
                // `add edx,0xa8; je`: the word at +0x10 is tested as
                // pointer-minus-0xA8, not dereferenced.
                if (Borrow<TaskRaceContext>(NFS_OBJ(bss_0091CF90, .field_00))->raceWord + 0xa8u != 0u) {
                    int bucket;
                    if (CodeAt<TaskChallengeQuery>(0x00404ac0u)()) {
                        bucket = 0xe;
                    } else {
                        bucket = Borrow<TaskEscalationBucket>(reinterpret_cast<void*>(
                            Borrow<TaskRaceContext>(NFS_OBJ(bss_0091CF90, .field_00))->raceWord))->value;
                        if (bucket < 0) {
                            bucket = 0;
                        } else if (bucket > 0xe) {
                            bucket = 0xe;
                        }
                    }
                    const float* const scale =
                        ::nfs::CodeAt<TaskEscalationScale>(0x00403240u)(bucketLevels,
                                                                 bucket);
                    divisor = Wide(base) * *scale;
                }
                heat = Round(Wide(tick.Elapsed()) / divisor + heat);
            }

            // 0x00443DC3..0x00443E2D: clamp into [+0xDC, +0xE0], set, and
            // note a change of the whole heat level.
            const float low = this->minimumHeat;
            const float high = this->maximumHeat;
            const float clamped =
                Round(::nfs::Named<::nfs::math::LargerThenCappedFn>(&::nfs::math::LargerThenCapped)(heat, low,
                                                                high));
            Borrow<TaskPerpetrator>(perp)->table->setHeat(perp, clamped);
            const int level = ::nfs::math::IntegerConversion::ToInt32(
                Borrow<TaskPerpetrator>(perp)->table->heat(perp));
            tick.heatLevel = level;
            tick.heatKnown = true;
            if (level != this->damageAttributeIndex) {
                StoreBits(this->formationDelay, 0u);
                this->damageAttributeIndex = level;
                this->leaderThresholdSeen = 0;
                void* const current =
                    Borrow<TaskPerpetrator>(perp)->table->levels(perp);
                this->attachmentLimit =
                    Borrow<TaskLevels>(current)->layout->pursuitPoints;
            }
        }
        levels = Borrow<TaskPerpetrator>(perp)->table->levels(perp);
    }

}

void AIPursuit::AdvanceTaskTimers(PursuitTick& tick) {
    // 0x00443E41..0x00443EDA: the timers.
    this->roadblockRequestDelay = Round(Wide(this->roadblockRequestDelay) - tick.Elapsed());
    this->formationDelay = Round(Wide(this->formationDelay) - tick.Elapsed());
    this->supportCountdowns[0] = Round(Wide(this->supportCountdowns[0]) - tick.Elapsed());
    this->supportCountdowns[1] = Round(Wide(this->supportCountdowns[1]) - tick.Elapsed());
    this->supportRetryTime = Round(Wide(this->supportRetryTime) - tick.Elapsed());
    this->destructionResetDelay = Round(Wide(this->destructionResetDelay) - tick.Elapsed());
    this->bustedMeterDelay = Round(Wide(tick.Elapsed()) + this->bustedMeterDelay);
    auto* const ground = reinterpret_cast<TaskGroundSupport*>(&this->field_1dc);
    if (ground->state != 0) {
        const long double left = Wide(ground->timeLeft) - tick.Elapsed();
        ground->timeLeft = Round(left);
        if (left < Constant(NFS_AT(sharedFloatZero))) {
            reinterpret_cast<GroundSupportRequest*>(ground)->Reset();
        }
    }

}

void AIPursuit::SelectTaskFormation(PursuitTick& tick) {
    void* const pursuit = &this->field_48;
    void* const owner = this;
    void*& levels = tick.levels;
    // 0x00443EDA..0x00443F4E: allowed in a pursuit race, when 0x008F8700
    // is clear, or after 15 s since +0x118.
    void* const clock = Global<void*>(NFS_ADDR(::nfs::audio::CurrentSoundAI()));
    if (clock != nullptr && Borrow<TaskClock>(clock)->state == 1) {
        this->pursuitGateStartTick = NFS_OBJ(publishedWorldClockTicks);
    }
    const int ticks = NFS_OBJ(publishedWorldClockTicks) - this->pursuitGateStartTick;
    const race::RaceParameters* const raceParameters =
        Borrow<TaskRaceStatus>(Global<void*>(::nfs::race::PublishedRaceStatus::Address()))->parameters;
    const float seconds = Round(static_cast<long double>(ticks) *
                                Constant(NFS_AT(sharedQuarterMillisecond)));
    bool allowed;
    if (raceParameters != nullptr &&
        (reinterpret_cast<const ::nfs::race::RaceParameters*>(raceParameters)->ReadFlag(0x2b1f54f6u, 7u) != 0)) {
        allowed = true;
    } else if (Global<int>(NFS_ADDR(::nfs::audio::AudioGates().speechEnabled)) == 0) {
        allowed = true;
    } else {
        allowed = seconds > Constant(NFS_AT(earlySharedFloatFifteen));
    }

    // 0x00443F50..0x004440D7: pick the next formation.
    if (this->formationDelay <= Constant(NFS_AT(sharedFloatZero)) && levels != nullptr &&
        !Borrow<PursuitTaskRoster>(pursuit)->table->formationLocked(pursuit) &&
        this->primaryRoadblockGate == 0 &&
        this->secondaryRoadblockGate == 0 && allowed) {
        const int count = CodeAt<TaskIntegerQuery>(0x00402fb0u)(levels);
        if (count > 0) {
            int formation = 7;
            unsigned stagger =
                *::nfs::CodeAt<TaskFormationStagger>(0x00403340u)(levels);
            void* road = this->activeRoadblock;
            bool blocked = false;
            if (road != nullptr &&
                !Borrow<TaskRoadblock>(road)->table->blocked(road)) {
                road = this->activeRoadblock;
                if (Borrow<TaskRoadblock>(road)->table->firstCount(road) == 0) {
                    road = this->activeRoadblock;
                    if (Borrow<TaskRoadblock>(road)->table->secondCount(road) == 0) {
                        blocked = true;
                    }
                }
            }
            if (blocked) {
                formation = 4;
            } else if ((this->formationSelectionCounter & 1u) != 0) {
                // 0x0044400D..0x00444089: a weighted draw over the
                // formations' +0x08 weights.
                float total = 0.0f;
                for (int i = 0; i < count; ++i) {
                    void* const entry =
                        ::nfs::Named<TaskFormationQuery>(&::nfs::attrib::Attrib_Gen_pursuitlevels_CopFormations)(levels, i);
                    total = Round(Wide(total) + Borrow<TaskFormation>(entry)->weight);
                }
                unsigned total_word;
                __builtin_memcpy(&total_word, &total, sizeof total_word);
                // Keep the rounded word in an integer register across Shared().
                asm volatile("" : "+r"(total_word));
                using RawRangeFn = long double NFS_THISCALL(void* random, unsigned range_word);
                const long double draw = ::nfs::Named<RawRangeFn>(
                    reinterpret_cast<RawRangeFn*>(&::nfs::ai::FloatRange_402870))(
                    &::nfs::sim::SimulationRandom::Shared(), total_word);
                asm volatile("fstps %[total]"
                             : [total] "=m"(total)
                             : "t"(draw)
                             : "st", "memory");
                for (int i = 0; i < count; ++i) {
                    void* const entry =
                        ::nfs::Named<TaskFormationQuery>(&::nfs::attrib::Attrib_Gen_pursuitlevels_CopFormations)(levels, i);
                    bool selected;
                    asm volatile(
                        "flds %[total]\n\t"
                        "fsubs %[weight]\n\t"
                        "fsts %[total]\n\t"
                        "fcomps %[zero]\n\t"
                        "fnstsw %%ax\n\t"
                        "testb $0x41, %%ah"
                        : [total] "+m"(total), "=@ccnp"(selected)
                        : [weight] "m"(Borrow<TaskFormation>(entry)->weight),
                          [zero] "m"(NFS_OBJ(sharedFloatZero))
                        : "eax", "st", "memory");
                    if (selected) {
                        formation = Borrow<TaskFormation>(entry)->kind;
                        stagger = Borrow<TaskFormation>(entry)->staggerBits;
                        break;
                    }
                }
            }
            const int visits = this->formationSelectionCounter + 1;
            const int previous = this->formationKind;
            this->formationSelectionCounter = visits;
            if (formation != previous) {
                this->formationKind = formation;
                const int cops = Borrow<PursuitTaskRoster>(pursuit)->table->engagedCount(pursuit);
                ::nfs::Named<TaskGoalCommand>(
                    &::nfs::attrib::RemakeGoalByKind_440330)(
                    owner, reinterpret_cast<void*>(static_cast<std::uintptr_t>(
                               static_cast<unsigned>(cops))));
            }
            const long double jitter = ::nfs::sim::SimulationRandom::Shared().FloatRange(3.0f);
            this->formationDelay = static_cast<float>(jitter + FloatOf(stagger));
        }
    }

}

void AIPursuit::SurveyTaskVehicles(PursuitTick& tick) {
    void* const pursuit = &this->field_48;
    void*& levels = tick.levels;
    float& nearest = tick.nearest;
    float& flat = tick.flat;
    this->RemoveUnwantedVehicles();
    this->timeSinceSeen = Round(Wide(tick.Elapsed()) + this->timeSinceSeen);
    nearest = FloatOf(0x7f7fffffu);
    flat = FloatOf(0x7f7fffffu);
    const float radius = levels != nullptr
                             ? FloatOf(Borrow<TaskLevels>(levels)->layout->engagementRadiusBits)
                             : FloatOf(0x43160000u);

    // 0x0044411A..0x00444292: every live vehicle of the pursuit.
    int engaged = 0;
    void** item = this->vehicles;
    void** end = item + this->vehicleCount;
    if (item != end) {
        do {
            void* const vehicle = *item;
            if (Borrow<TaskVehicle>(vehicle)->table->active(vehicle) &&
                !Borrow<TaskVehicle>(vehicle)->table->released(vehicle)) {
                void* const ai = ::nfs::Named<TaskRegistryQuery>(&::nfs::stl::SortedFindValue8)(
                    Borrow<TaskRegistered>(vehicle)->registry, CodeAddress(0x004038e0u));
                if (ai != nullptr) {
                    const long double seen =
                        Borrow<TaskMind>(ai)->table->timeSinceSeen(ai);
                    if (seen < this->timeSinceSeen) {
                        this->timeSinceSeen = Round(seen);
                    }
                }
                const float* target = Borrow<TaskTarget>(this->target)->position;
                const float* position =
                    Borrow<TaskVehicle>(vehicle)->table->position(vehicle);
                const float rise = Round(Wide(position[1]) - target[1]);
                target = Borrow<TaskTarget>(this->target)->position;
                position = Borrow<TaskVehicle>(vehicle)->table->position(vehicle);
                const float distance = Round(
                    ::nfs::Named<::nfs::sweep06::Distance_4100a0Fn>(&::nfs::sweep06::Distance_4100a0)(position,
                                                                target));
                target = Borrow<TaskTarget>(this->target)->position;
                position = Borrow<TaskVehicle>(vehicle)->table->position(vehicle);
                const long double dz = Wide(position[2]) - target[2];
                const long double dx = Wide(position[0]) - target[0];
                const long double length = ::nfs::Named<::nfs::math::SquareRootRawFn>(&::nfs::math::SquareRootRaw)(Round(dx * dx + dz * dz));
                if (__builtin_fabsl(Wide(rise)) < Constant(NFS_AT(earlySharedFloat1p5)) &&
                    length < flat) {
                    flat = Round(length);
                }
                if (distance < nearest) {
                    nearest = distance;
                }
                if (distance < radius) {
                    if (!Borrow<PursuitTaskRoster>(pursuit)->table->acceptsVehicle(pursuit,
                                                                vehicle)) {
                        ++engaged;
                    }
                    if (ai != nullptr && this->pursuitEndReason != kPursuitCooldown) {
                        Borrow<TaskMind>(ai)->table->engage(ai);
                    }
                }
            }
            ++item;
            end = this->vehicles + this->vehicleCount;
        } while (item != end);
    }
    tick.roadFlatSeed = reinterpret_cast<unsigned>(item);

    // 0x00444292..0x004442F7: the cop count at +0x184.
    int spare = this->engagementAllowance - static_cast<int>(this->withdrawnVehicleCount);
    this->engagedVehicleCount = engaged;
    if (spare <= 0) {
        this->engagementAllowance = this->engagementAllowance + 1;
        ++spare;
    }
    const int extra = engaged - spare;
    if (extra > 0) {
        this->engagementAllowance += extra;
    }
    if (this->engagementAllowance != 0 && this->pursuitEndReason == kPursuitActive &&
        spare <= this->engagementBuffer) {
        this->pursuitEndReason = kWithdrawalPending;
        StoreBits(this->withdrawalCountdown, Borrow<TaskLevels>(levels)->layout->withdrawalDelayBits);
    }
    void* const epicStatus = Global<void*>(::nfs::race::PublishedRaceStatus::Address());
    if (epicStatus != nullptr) {
        const race::RaceParameters* const parameters = Borrow<TaskRaceStatus>(epicStatus)->parameters;
        if (parameters != nullptr &&
            (reinterpret_cast<const ::nfs::race::RaceParameters*>(parameters)->Read<unsigned char>(0x4393f69bu) != 0)) {
            StoreBits(this->timeSinceSeen, 0u);
        }
    }

}

void AIPursuit::UpdateTaskRoadblock(PursuitTick& tick) {
    void* const pursuit = &this->field_48;
    volatile unsigned& elapsed_bits = tick.elapsedWord;
    void*& perp = tick.perpetrator;
    float& nearest = tick.nearest;
    float& flat = tick.flat;
    // 0x00444319..0x00444400: the road block.
    float roadFlat = FloatOf(tick.roadFlatSeed);  // L2C
    if (this->activeRoadblock == nullptr) {
        StoreBits(this->roadblockDistance, 0u);
        this->nearestRoadblockVehicle = reinterpret_cast<void*>(0u);
    } else {
        if (!Borrow<TaskPerpetrator>(perp)->table->hidden(perp)) {
            void* const road = this->activeRoadblock;
            const long double gap = Borrow<TaskRoadblock>(road)->table->updateGap(
                road, elapsed_bits, &roadFlat, const_cast<void**>(&this->nearestRoadblockVehicle));
            if (gap < nearest) {
                nearest = Round(gap);
                if (gap < roadblockSupportRange) {
                    this->groundSupportEnabled = 1;
                    StoreBits(this->timeSinceSeen, 0u);
                }
            }
            if (roadFlat < flat) {
                flat = roadFlat;
            }
            this->roadblockDistance = Round(gap);
        }
        void* road = this->activeRoadblock;
        if (Borrow<TaskRoadblock>(road)->table->complete(road) &&
            this->roadblockAttachmentCount == 0) {
            void* const blocker = this->nearestRoadblockVehicle;
            if (blocker != nullptr) {
                road = this->activeRoadblock;
                if (Borrow<TaskRoadblock>(road)->table->removeVehicle(road, blocker)) {
                    Borrow<PursuitTaskRoster>(pursuit)->table->attachRoadblockVehicle(
                        pursuit, this->nearestRoadblockVehicle);
                    this->engagementAllowance += 1;
                    this->roadblockAttachmentCount += 1;
                }
            }
        }
    }

}

void AIPursuit::UpdateTaskBust(PursuitTick& tick) {
    const bool player = tick.player;
    UpdateTaskBustProgressStep(tick);
    ApplyTaskBustOutcome(tick, player);
    FleeTaskVehicles();
}

void AIPursuit::UpdateTaskBustProgressStep(PursuitTick& tick) {
    void* const pursuit = &this->field_48;
    const float oldLength = tick.oldLength;
    void*& levels = tick.levels;
    void*& perp = tick.perpetrator;
    float& nearest = tick.nearest;
    float& flat = tick.flat;
    // 0x00444400..0x00444598: the back-off rate at +0x120.
    this->nearestVehicleDistance = nearest;
    const float cruise = Round(Wide(*PursuitAttribute(levels, 0x769e8d9eu)) *
                               Constant(NFS_AT(rdata_0089098C)));
    if (this->primaryRoadblockGate != 0) {
        this->bustProgressStep = Round(Wide(tick.Elapsed()) * Constant(NFS_AT(sharedFloatQuarter)));
    } else if (this->groundSupportEnabled == 0 ||
               this->secondaryRoadblockGate != 0) {
        this->bustProgressStep = Round(Wide(tick.Elapsed()) * Constant(NFS_AT(sharedFloatNegativeHalf)));
    } else {
        bool locked = false;  // bl
        void* body = nullptr;
        if (CodeAt<TaskInterfaceQuery>(0x0040e6c0u)(this->target,
                                                     &body)) {
            if (Borrow<TaskBody>(body)->table->mode(body) == 1) {
                locked = true;
            }
        }
        bool slow;
        long double threshold;
        if (locked) {
            threshold = Constant(NFS_AT(sharedFloat90));
            slow = true;
        } else {
            threshold = Constant(NFS_AT(earlySharedFloatFifteen));
            slow = ::nfs::Named<TaskWideQuery>(&::nfs::ai::GetSpeed_409ed0)(
                       this->target) < cruise;
        }
        if (slow && flat < threshold) {
            const long double rate = Wide(tick.Elapsed()) * Constant(NFS_AT(sharedFloatQuarter));
            this->bustProgressStep = Round(rate);
            if (locked) {
                this->bustProgressStep = Round(rate * Constant(NFS_AT(earlySharedFloatFour)));
            }
        } else {
            this->bustProgressStep =
                Round(Wide(tick.Elapsed()) * Constant(NFS_AT(sharedFloatNegativeHalf)));
        }
        void* const hud = Global<void*>(::nfs::sim::CinematicDirectorAddress());
        if (hud != nullptr && Borrow<TaskHud>(hud)->table->bustProgressSuppressed(hud)) {
            StoreBits(this->bustProgressStep, 0u);
        }
        const int tenthsBefore = ::nfs::math::IntegerConversion::ToInt32(
            Wide(oldLength) * Constant(NFS_AT(earlySharedFloat0p1)));
        const int tenthsAfter = ::nfs::math::IntegerConversion::ToInt32(
            Wide(this->roadblockElapsedTime) * Constant(NFS_AT(earlySharedFloat0p1)));
        if (tenthsBefore != tenthsAfter) {
            Borrow<TaskPerpetrator>(perp)->table->awardPursuitPoints(perp, this->attachmentLimit);
        }
        if (this->pursuitEndReason == kWithdrawalPending) {
            const long double left = Wide(this->withdrawalCountdown) - tick.Elapsed();
            this->withdrawalCountdown = Round(left);
            if (left < Constant(NFS_AT(sharedFloatZero))) {
                this->pursuitEndReason = kPursuitActive;
                Borrow<PursuitTaskRoster>(pursuit)->table->resetVehicleState(pursuit);
            }
        }
    }

    tick.cruiseSpeed = cruise;

}

void AIPursuit::ApplyTaskBustOutcome(PursuitTick& tick, bool player) {
    void* const pursuit = &this->field_48;
    // 0x00444598..0x0044479C: busted.
    const bool frozen = ::nfs::CodeAt<TaskPredicate>(0x00735620u)(
        reinterpret_cast<void*>(NFS_AT(onlineManagerStorage)));
    if (!frozen && this->primaryRoadblockGate == 0 &&
        this->secondaryRoadblockGate == 0 &&
        this->bustProgress > Constant(NFS_AT(earlySharedFloatFive))) {
        this->primaryRoadblockGate = 1;
        this->pursuitEndReason = kTargetBusted;
        if (player) {
            void** entry = this->vehicles;
            if (entry != this->vehicles + this->vehicleCount) {
                do {
                    void* const vehicle = *entry;
                    void* ai = nullptr;
                    if (Borrow<TaskVehicle>(vehicle)->table->active(vehicle) &&
                        !Borrow<TaskVehicle>(vehicle)->table->released(vehicle) &&
                        ::nfs::CodeAt<TaskInterfaceQuery>(0x0040e100u)(vehicle,
                                                                 &ai)) {
                        Borrow<TaskVehicle>(vehicle)->table->setForceStop(vehicle,
                                                                  0x7000);
                        const unsigned goal =
                            ::nfs::HashString_5cc240(
                                reinterpret_cast<const char*>(NFS_AT(rdata_00892FD8)));
                        Borrow<TaskMind>(ai)->table->setGoal(ai, &goal);
                        Borrow<TaskMind>(ai)->table->stop(ai);
                    }
                    ++entry;
                } while (entry !=
                         this->vehicles + this->vehicleCount);
            }
            DeliverBusted(TargetSimable(this->target), 0x20d60dbfu);
        } else {
            Borrow<PursuitTaskRoster>(pursuit)->table->bustTarget(pursuit);
            void* const race = Global<void*>(::nfs::race::PublishedRaceStatus::Address());
            if (race != nullptr) {
                void* const info = ::nfs::CodeAt<TaskRacerQuery>(0x005e8b20u)(
                    race, TargetSimable(this->target));
                if (info != nullptr) {
                    CodeAt<TaskNotify>(0x00600370u)(info);
                    ::nfs::Named<TaskNotify>(&::nfs::race::ForceStop_5e9240)(info);
                    void* const simable = TargetSimable(this->target);
                    unsigned kind;
                    ::nfs::Named<TaskCrcConstructor>(&::nfs::sweep06::UCrc32_UCrc32)(
                        &kind, RacerBustedPursuitRecord().field_04);
                    DeliverBusted(simable, kind);
                }
            }
        }
    } else if (this->primaryRoadblockGate != 0 && player) {
        // 0x00444738..0x0044479A: three seconds after the bust.
        const bool over = this->timeSinceBusted > Constant(NFS_AT(data_008EB318));
        const long double since = Wide(tick.Elapsed()) + this->timeSinceBusted;
        this->timeSinceBusted = Round(since);
        if (!over && since > Constant(NFS_AT(data_008EB318))) {
            DeliverBusted(TargetSimable(this->target), 0xfea34c0au);
        }
    }

}

void AIPursuit::FleeTaskVehicles() {
    // 0x0044479C..0x004447F8: bailing out -- every live cop flees.
    if (this->secondaryRoadblockGate != 0) {
        void** entry = this->vehicles;
        if (entry != this->vehicles + this->vehicleCount) {
            do {
                void* const vehicle = *entry;
                if (Borrow<TaskVehicle>(vehicle)->table->active(vehicle) &&
                    !Borrow<TaskVehicle>(vehicle)->table->released(vehicle)) {
                    void* const ai = ::nfs::Named<TaskRegistryQuery>(&::nfs::stl::SortedFindValue8)(
                        Borrow<TaskRegistered>(vehicle)->registry, CodeAddress(0x004038e0u));
                    if (ai != nullptr) {
                        Borrow<TaskMind>(ai)->table->flee(ai);
                    }
                }
                ++entry;
            } while (entry != this->vehicles + this->vehicleCount);
        }
    }

}

void AIPursuit::UpdateTaskEvasion(PursuitTick& tick) {
    void* const pursuit = &this->field_48;
    void*& levels = tick.levels;
    void*& perp = tick.perpetrator;
    float& nearest = tick.nearest;
    const float cruise = tick.cruiseSpeed;
    // 0x004447F8..0x004448CE: the evade meter at +0x164.
    this->groundSupportEnabled =
        this->timeSinceSeen < Constant(NFS_AT(aiPursuitSeven)) ? 1 : 0;
    if (perp != nullptr) {
        if ((Borrow<TaskPerpetrator>(perp)->table->hidden(perp) ||
             Borrow<TaskPerpetrator>(perp)->table->hiddenByWorld(perp)) &&
            this->groundSupportEnabled == 0) {
            if (levels != nullptr) {
                const float rate = *PursuitAttribute(levels, 0x7fcee250u);
                this->hiddenTime =
                    Round(Wide(rate) * tick.Elapsed() + this->hiddenTime);
            } else {
                this->hiddenTime =
                    Round(Wide(Constant(NFS_AT(rdata_00890604))) * tick.Elapsed() +
                          this->hiddenTime);
            }
        }
        if (this->groundSupportEnabled != 0) {
            StoreBits(this->hiddenTime, 0u);
            const float* const seen = Borrow<TaskTarget>(this->target)->position;
            StoreBits(this->lastKnownLocation[0], WordAt(seen, 0x0));
            StoreBits(this->lastKnownLocation[1], WordAt(seen, 0x4));
            StoreBits(this->lastKnownLocation[2], WordAt(seen, 0x8));
        }
    }

    const float evade =
        Round(Wide(this->hiddenTime) + this->timeSinceSeen);  // A58
    if (this->timeSinceSeen > Constant(NFS_AT(aiPursuitSeven))) {
        // 0x004448F5..0x00444A1F: cooling down.
        const long double share = Wide(evade) / this->cooldownTime;
        StoreBits(this->escapeBias, 0xbf800000u);
        this->cooldownProgress = Round(share);
        if (this->bustedMeterDelayed == 0) {
            StoreBits(this->cooldownProgress, 0u);
            if (this->bustedMeterDelay > Constant(NFS_AT(earlySharedFloat2p5))) {
                StoreBits(this->bustedMeterDelay, 0u);
                this->bustedMeterDelayed = 1;
                this->pursuitEndReason = kPursuitCooldown;
                const float cap =
                    Borrow<TaskLevels>(levels)->layout->cooldownSupportCap;
                const float current = this->supportCountdowns[0];
                this->supportCountdowns[0] = current < cap ? current : cap;
                StoreBits(this->withdrawalCountdown, 0u);
                this->cooldownTaskActive = 1;
                if (Borrow<PursuitTaskRoster>(pursuit)->table->playerPursuit(pursuit)) {
                    race::InfractionTracker::Current()->Report(0x40);
                }
            }
        } else if (share < Constant(NFS_AT(earlySharedFloat0p05))) {
            StoreBits(this->cooldownProgress, 0x3d4ccccdu);
        } else if (share >= Constant(NFS_AT(sharedUnitAndBaseInterface))) {
            StoreBits(this->cooldownProgress, 0x3f800000u);
            this->pursuitEndReason = kTargetEscaped;
            if (Borrow<PursuitTaskRoster>(pursuit)->table->playerPursuit(pursuit)) {
                void* const speech = NFS_OBJ(copManagerPursuitFace);
                if (speech != nullptr) {
                    Borrow<TaskSpeech>(speech)->table->announceEvasion(speech, 1);
                }
            }
        }
    } else {
        // 0x00444A1F..0x00444C01: the escape bias at +0x150.
        if (this->timeSinceSeen > Constant(reinterpret_cast<unsigned>(&RacerBustedPursuitRecord()))) {
            const long double bias =
                Constant(NFS_AT(sharedFloatNegativeHalf)) -
                Wide(this->timeSinceSeen) * Constant(NFS_AT(rdata_00892FC0));
            const float rounded = Round(bias);
            if (bias > Constant(NFS_AT(earlySharedFloatNegativeOne))) {
                this->escapeBias = Constant(NFS_AT(sharedFloatNegativeHalf)) < rounded
                                             ? Constant(NFS_AT(sharedFloatNegativeHalf))
                                             : rounded;
            } else {
                this->escapeBias = Constant(NFS_AT(earlySharedFloatNegativeOne));
            }
        } else if (levels != nullptr) {
            const float far = FloatOf(
                WordAt(PursuitAttribute(levels, 0x8ce3219fu), 0x0));  // A5C
            const float close = *PursuitAttribute(levels, 0xeda0e29cu);
            const float span = Borrow<TaskLevels>(levels)->layout->escapeDistance;
            StoreBits(this->escapeBias, 0u);
            if (nearest > close) {
                // 0x00444AE8..0x00444B3C
                const long double ratio =
                    (Wide(nearest) - close) / (Wide(span) - close);
                const float bias = Round(Global<const double>(NFS_AT(rdata_00892FB8)) -
                                         ratio * Constant(NFS_AT(sharedFloat0p4)));
                if (bias > Constant(NFS_AT(sharedFloatNegativeHalf))) {
                    this->escapeBias = Constant(NFS_AT(sharedFloatNegative0p1)) < bias
                                                 ? Constant(NFS_AT(sharedFloatNegative0p1))
                                                 : bias;
                } else {
                    this->escapeBias = Constant(NFS_AT(sharedFloatNegativeHalf));
                }
            } else if (nearest < far) {
                // 0x00444B58..0x00444BFB
                bool fast = false;
                void* const simable = TargetSimable(this->target);
                if (simable != nullptr) {
                    void* const body =
                        Borrow<TaskSimable>(simable)->table->body(simable);
                    if (Borrow<TaskBody>(body)->table->speed(body) >
                        Constant(NFS_AT(rdata_00892FB0))) {
                        fast = true;
                    }
                }
                if (fast) {
                    StoreBits(this->escapeBias, 0u);
                } else {
                    const long double speed =
                        ::nfs::Named<TaskWideQuery>(&::nfs::ai::GetSpeed_409ed0)(
                            this->target);
                    const float slowShare = Round(
                        (Constant(NFS_AT(rdata_00890D40)) - speed) /
                        (Wide(Constant(NFS_AT(rdata_00890D40))) - cruise));
                    const float slowPart = Round(
                        ::nfs::Named<::nfs::math::LargerThenCappedFn>(&::nfs::math::LargerThenCapped)(
                            slowShare, FloatOf(0u), FloatOf(0x3f800000u)) *
                        Constant(NFS_AT(sharedFloat0p7)));
                    const float farShare = Round(
                        (Wide(far) - nearest) /
                        (Wide(far) - Constant(NFS_AT(earlySharedFloatFifteen))));
                    const long double farPart =
                        ::nfs::Named<::nfs::math::LargerThenCappedFn>(&::nfs::math::LargerThenCapped)(
                            farShare, FloatOf(0u), FloatOf(0x3f800000u)) *
                        Constant(NFS_AT(rdata_008906A0));
                    this->escapeBias =
                        Round((farPart + slowPart) * Constant(NFS_AT(sharedFloat0p4)) +
                              Constant(NFS_AT(earlySharedFloat0p1)));
                }
            }
        }

        // 0x00444C01..0x00444C69
        if (this->bustedMeterDelayed != 0) {
            const long double decay =
                Wide(this->cooldownProgress) * Constant(NFS_AT(sharedFloat0p93));
            this->cooldownProgress = Round(decay);
            if (decay < Constant(NFS_AT(earlySharedFloat0p05))) {
                StoreBits(this->cooldownProgress, 0x3d4ccccdu);
            }
            if (this->bustedMeterDelay > Constant(NFS_AT(earlySharedFloat2p5))) {
                StoreBits(this->bustedMeterDelay, 0u);
                this->bustedMeterDelayed = 0;
                this->pursuitEndReason = kPursuitActive;
                this->cooldownTaskActive = 0;
            }
        } else {
            StoreBits(this->cooldownProgress, 0u);
        }
    }

    // 0x00444C69..0x00444CD3: the cool-down left, never below zero nor
    // above what the pursuit requires.
    const long double left = Wide(this->cooldownTime) - evade;
    const long double zero = Constant(NFS_AT(sharedFloatZero));
    this->cooldownRemaining = Round(zero > left ? zero : left);
    if (Borrow<PursuitTaskRoster>(pursuit)->table->requiredCooldown(pursuit) <
        this->cooldownRemaining) {
        this->cooldownRemaining =
            Round(Borrow<PursuitTaskRoster>(pursuit)->table->requiredCooldown(pursuit));
    }
    if (this->primaryRoadblockGate != 0 ||
        this->secondaryRoadblockGate != 0) {
        StoreBits(this->cooldownProgress, 0u);
    }
}

}  // namespace nfs::ai
