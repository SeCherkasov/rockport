#include "core/original_data/shared/shared_float_operands.h"
#include "game/race/status/race_publication.h"
#include "game/audio/original_data/low_rdata.h"
#include "game/math/vectors/vector_constant_operands.h"
#include "game/car/vehicles/helicopter_vehicle_kind.h"
#include "core/hash.h"
#include "game/race/parameters/race_parameters.h"
#include "game/ai/pursuit/cop_manager_interfaces.h"
#include "platform/runtime_cleanup.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/math/legacy/rawmath.h"
#include "game/ai/pursuit/aicopmanager.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::ai {
}  // namespace nfs::ai

namespace nfs::attrib {
void* DefaultValuePtr(unsigned);
void* GetGlobalPursuitLevelAttrib();
void* NFS_THISCALL GetValuePtr(void* owner, unsigned key, int index);
}  // namespace nfs::attrib
namespace nfs::frontend {
void NFS_THISCALL Hermes_Message_Deliver(void* self);
}  // namespace nfs::frontend
namespace nfs::math {
long double UMath_Normalize(float* vector);
}  // namespace nfs::math
namespace nfs::message {
unsigned* MUnspawnCop__GetKind(unsigned* out);
}  // namespace nfs::message
namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);
}  // namespace nfs::stl

namespace nfs::ai {
namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

inline const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

// "AIGoalPatrol" at 0x00891540 and "SoundAI" at 0x00890FC0.
constexpr auto kPatrolName = NFS_DATA_LOCATION(rdata_00891540);
constexpr auto kSoundAi = NFS_DATA_LOCATION(soundAIFactoryName);

using FindHolderFn = void*();
using GetValueFn = void* NFS_THISCALL(void*,unsigned,int);
using DefaultValueFn = void*(unsigned);
using FindValueFn = void* NFS_THISCALL(void*,unsigned);
using InsideFn = unsigned char NFS_THISCALL(void*,const float*,unsigned);
using NormaliseFn = long double(float*);
using KindFn = unsigned*(unsigned*);
using NotifyFn = void NFS_THISCALL(void*);

// The count of entries standing on the patrol goal, and the end of the list
// taken afresh at the bottom of every turn, exactly as the original takes it.
}  // namespace

int AICopManager::CountPatrols() {
    int patrols = 0;
    if (cachedVehicleCount == 0u) {
        return 0;
    }
    void** cursor = cachedVehicles;
    do {
        void* const entry = *cursor;
        void* const goal =
            cop::TableOf<cop::PatrolVehicleTable>(entry).ai(entry);
        if (goal != nullptr) {
            const unsigned* const kind =
                cop::TableOf<cop::PatrolAITable>(goal).goalKind(goal);
            if (*kind == NFS_OBJ(data_0090D9A0)) {
                ++patrols;
            }
        }
        ++cursor;
    } while (cursor !=
             cachedVehicles + cachedVehicleCount);
    return patrols;
}

// The point seventy-five units ahead of the anchor, and the distance from the
// cop to it. The original wide root stays live through the final comparison.
__attribute__((always_inline)) inline bool DistanceAhead(
    const float* here, const float* origin, const unsigned* heading, bool tagged) {
    struct {
        float direction[3];
        float aheadZ;
        float dx;
        unsigned tagged;
    } plane;
    ::nfs::StoreWord(plane.direction, 0x0u, heading[0]);
    ::nfs::StoreWord(plane.direction, 0x4u, heading[1]);
    ::nfs::StoreWord(plane.direction, 0x8u, heading[2]);
    ::nfs::Named<NormaliseFn>(&::nfs::math::UMath_Normalize)(plane.direction);
    plane.tagged = tagged;
    unsigned below;
    asm volatile(
        "pushl $0\n\t"
        "flds 0(%%ebx)\n\t"
        "fmuls " NFS_ASM_AT(rdata_0089198C, +0x0, 0x0089198c) "\n\t"
        "fadds 0(%%edi)\n\t"
        "flds 4(%%ebx)\n\t"
        "fmuls " NFS_ASM_AT(rdata_0089198C, +0x0, 0x0089198c) "\n\t"
        "fadds 4(%%edi)\n\t"
        "flds 8(%%ebx)\n\t"
        "fmuls " NFS_ASM_AT(rdata_0089198C, +0x0, 0x0089198c) "\n\t"
        "fadds 8(%%edi)\n\t"
        "fstps 12(%%ebx)\n\t"
        "flds 0(%%esi)\n\t"
        "fsub %%st(2), %%st\n\t"
        "fstps 16(%%ebx)\n\t"
        "flds 4(%%esi)\n\t"
        "fsub %%st(1), %%st\n\t"
        "fstp %%st(2)\n\t"
        "fstp %%st(0)\n\t"
        "flds 8(%%esi)\n\t"
        "fsubs 12(%%ebx)\n\t"
        "fld %%st(0)\n\t"
        "fmul %%st(1), %%st\n\t"
        "fld %%st(2)\n\t"
        "fmul %%st(3), %%st\n\t"
        "faddp %%st, %%st(1)\n\t"
        "flds 16(%%ebx)\n\t"
        "fmuls 16(%%ebx)\n\t"
        "faddp %%st, %%st(1)\n\t"
        "fstps (%%esp)\n\t"
        "fstp %%st(0)\n\t"
        "fstp %%st(0)\n\t"
        "call " NFS_ASM_CODE(6053504) "\n\t"
        "movl 20(%%ebx), %%eax\n\t"
        "addl $4, %%esp\n\t"
        "testb %%al, %%al\n\t"
        "jz 1f\n\t"
        "flds " NFS_ASM_AT(sharedFloat600, +0x0, 0x00891988) "\n\t"
        "jmp 2f\n\t"
        "1: flds " NFS_ASM_AT(rdata_00891984, +0x0, 0x00891984) "\n\t"
        "2: fxch %%st(1)\n\t"
        "fcomp %%st(1)\n\t"
        "fnstsw %%ax\n\t"
        "fstp %%st(0)\n\t"
        "testb $5, %%ah\n\t"
        "setnp %%al\n\t"
        "movzbl %%al, %%eax"
        : "=a"(below), "+m"(plane)
        : "b"(&plane), "S"(here), "D"(origin)
        : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return below != 0u;
}

AICopManager::PatrolVerdict AICopManager::JudgePatrol(void* cop) {
    if (cop::TableOf<cop::PatrolVehicleTable>(cop).active(cop) == 0u) {
        return PatrolVerdict::Next;
    }

    void* const goal = cop::TableOf<cop::PatrolVehicleTable>(cop).ai(cop);
    void* const hit = ::nfs::Named<FindValueFn>(&::nfs::stl::SortedFindValue8)(
        cop::Registry(goal), CodeAddress(0x004038e0u));
    if (hit == nullptr) {
        return PatrolVerdict::Next;
    }

    void* const body = cop::TableOf<cop::PatrolVehicleTable>(cop).body(cop);
    const unsigned* const stands =
        cop::TableOf<cop::PatrolBodyTable>(body).position(body);
    float here[3];
    ::nfs::StoreWord(here, 0x0u, stands[0]);
    ::nfs::StoreWord(here, 0x4u, stands[1]);
    ::nfs::StoreWord(here, 0x8u, stands[2]);

    const unsigned char inside = ::nfs::CodeAt<InsideFn>(0x00419e20u)(
        &field_48, here, 0u);
    volatile unsigned insideWord;
    // Native43165f writes only AL, then431669 pushes the whole caller cell.
    asm volatile("" : "=m"(insideWord));
    *reinterpret_cast<volatile unsigned char*>(&insideWord) = inside;
    void* const again = cop::TableOf<cop::PatrolVehicleTable>(cop).ai(cop);
    const unsigned char busy = cop::TableOf<cop::PatrolAITable>(again).occupied(again, insideWord);
    bool stale = busy != 0u &&
        *reinterpret_cast<volatile unsigned char*>(&insideWord) != 0u;

    const unsigned* const tag = cop::TableOf<cop::PatrolVehicleTable>(cop).key(cop);
    const bool tagged =
        *tag == ::nfs::car::HelicopterVehicleKind();

    if (cop::TableOf<cop::PatrolVehicleTable>(cop).held(cop) != 0u) {
        if (busy != 0u) {
            const long double speed =
                cop::TableOf<cop::PatrolVehicleTable>(cop).speed(cop);
            unsigned char above;
            asm volatile("fcomps " NFS_ASM_AT(rdata_00890604, +0x0, 0x00890604) "\n\t"
                         "fnstsw %%ax\n\t"
                         "testb $65, %%ah"
                         : "=@cce"(above)
                         : "t"(speed)
                         : "eax", "st", "cc", "memory");
            if (above != 0u) {
                stale = true;
            }
        }
    } else if (stale) {
        void* const post =
            cop::TableOf<cop::PatrolAITable>(goal).pursuit(goal);
        if (post != nullptr) {
            void* const anchor =
                cop::TableOf<cop::PursuitSubjectTable>(post).subject(post);
            const unsigned* const origin =
                static_cast<cop::SubjectView*>(anchor)->position;
            float base[3];
            ::nfs::StoreWord(base, 0x0u, origin[0]);
            ::nfs::StoreWord(base, 0x4u, origin[1]);
            ::nfs::StoreWord(base, 0x8u, origin[2]);

            void* const state =
                cop::TableOf<cop::PursuitSubjectTable>(post).subject(post);
            void* const rider = static_cast<cop::SubjectView*>(state)->vehicle;
            bool steered = false;
            if (rider != nullptr) {
                void* const mover =
                    cop::TableOf<cop::PatrolRiderTable>(rider).mover(rider);
                const long double rate =
                    cop::TableOf<cop::PatrolMoverTable>(mover).speed(mover);
                asm volatile("fcomps " NFS_ASM_AT(sharedUnitAndBaseInterface, +0x0, 0x0089096c) "\n\t"
                             "fnstsw %%ax\n\t"
                             "testb $65, %%ah"
                             : "=@cce"(steered)
                             : "t"(rate)
                             : "eax", "st", "cc", "memory");
            }

            unsigned defaultHeading[3];
            const unsigned* heading = nullptr;
            if (steered) {
                void* const second =
                    cop::TableOf<cop::PursuitSubjectTable>(post).subject(post);
                void* const other = static_cast<cop::SubjectView*>(second)->vehicle;
                if (other != nullptr) {
                    void* const mover = cop::TableOf<cop::PatrolRiderTable>(other).mover(other);
                    heading = cop::TableOf<cop::PatrolMoverTable>(mover).direction(mover);
                } else {
                    defaultHeading[0] = std::bit_cast<unsigned>(::nfs::math::ZeroVectorOperand<0>());
                    defaultHeading[1] = std::bit_cast<unsigned>(::nfs::math::ZeroVectorOperand<1>());
                    defaultHeading[2] = std::bit_cast<unsigned>(::nfs::math::ZeroVectorOperand<2>());
                    heading = defaultHeading;
                }
            } else {
                void* const third =
                    cop::TableOf<cop::PursuitSubjectTable>(post).subject(post);
                heading =
                    static_cast<cop::SubjectView*>(third)->direction;
            }

            if (DistanceAhead(here, base, heading, tagged)) {
                stale = false;
            }
        }
    }

    unsigned char kept = 0u;
    if (!tagged) {
        kept = cop::TableOf<cop::PatrolVehicleTable>(cop).kept(cop);
    }

    void* const gate = &field_54;
    if (cop::TableOf<cop::GateTable>(gate).enabled(gate,1u) == 0u) {
        return PatrolVerdict::Unspawn;
    }
    if (stale) {
        return PatrolVerdict::Unspawn;
    }
    if (kept != 0u) {
        return PatrolVerdict::Next;
    }
    if (cop::TableOf<cop::PatrolVehicleTable>(cop).held(cop) != 0u) {
        return PatrolVerdict::Next;
    }
    if (cop::TableOf<cop::DriverGoalTable>(hit).pursuit(hit) == 0) {
        return PatrolVerdict::Next;
    }
    return PatrolVerdict::Select;
}

void AICopManager::UnspawnPatrol(void* cop) {
    RemoveVehicle(cop);
    void* const body = cop::TableOf<cop::PatrolVehicleTable>(cop).body(cop);
    const unsigned sound = ::nfs::HashString_5cc240(Text(NFS_LOCATION_ADDRESS(kSoundAi)));
    const unsigned handle =
        cop::TableOf<cop::PatrolBodyTable>(body).handle(body);

    unsigned scratch = 0u;
    ::nfs::Named<KindFn>(&::nfs::message::MUnspawnCop__GetKind)(&scratch);

    unsigned message[6];
    message[0] = scratch;
    message[2] = 0x18u;
    message[3] = 0u;
    message[4] = handle;
    message[5] = 6u;
    message[1] = sound;
    ::nfs::Named<NotifyFn>(&::nfs::frontend::Hermes_Message_Deliver)(message);
}

int AICopManager::DesiredPatrolCount() {
    int wanted;
    void* const holder = ::nfs::Named<FindHolderFn>(&::nfs::attrib::GetGlobalPursuitLevelAttrib)();
    if (holder != nullptr) {
        void* value =
            ::nfs::Named<GetValueFn>(&::nfs::attrib::GetValuePtr)(holder, 0x24f7a1bcu, 0);
        if (value == nullptr) {
            value = ::nfs::Named<DefaultValueFn>(&::nfs::attrib::DefaultValuePtr)(4u);
        }
        wanted = At<int>(value, 0x0u);
    } else {
        wanted = 1;
    }

    const unsigned mode = static_cast<unsigned>(pursuits.count);
    if (mode > 1u) {
        wanted = 0;
    } else if (mode == 1u) {
        wanted = 0;
        void* const world = Global<void*>(::nfs::race::PublishedRaceStatus::Address());
        if (world != nullptr) {
            void* const record = At<void*>(world, 0x1968u);
            if (record != nullptr) {
                const int count = static_cast<int>(
                    static_cast<int>(reinterpret_cast<const ::nfs::race::RaceParameters*>(record)->Count<0x5839fa1au>()));
                if (count > 0) {
                    wanted = 1;
                }
            }
        }
    }
    if (spawnRequests.count != 0) {
        wanted = 0;
    }

    return wanted;
}

void AICopManager::InitializePatrolGoal(void* payload) {
    NFS_OBJ(data_0090D9A0) = ::nfs::HashString_5cc240(Text(NFS_LOCATION_ADDRESS(kPatrolName)));
    *static_cast<bool*>(payload) = false;
}

void AICopManager::ResetPatrolGoalGuard(void* payload) {
    if (*static_cast<bool*>(payload)) {
        *static_cast<bool*>(payload) = false;
        NFS_OBJ(data_0090D9A4) &= ~1u;
    }
}

void AICopManager::UpdatePatrols() {
    const int wanted = DesiredPatrolCount();
    // Native431548 tests a byte;431551/8684d0 update the full guard word.
    if ((*reinterpret_cast<const unsigned char*>(NFS_AT(data_0090D9A4)) & 1u)==0u) {
        NFS_OBJ(data_0090D9A4) |= 1u;
        bool initializing = true;
        platform::RunWithRuntimeCleanup(InitializePatrolGoal, ResetPatrolGoalGuard, &initializing);
    }
    if (wanted > CountPatrols()) {
        SpawnPatrol();
    }

    if (cachedVehicleCount == 0u) {
        return;
    }
    void** slot = cachedVehicles;
    for (;;) {
        void* const cop = *slot;
        const PatrolVerdict verdict = JudgePatrol(cop);
        if (verdict == PatrolVerdict::Select) {
            patrolCandidate = cop;
            return;
        }
        if (verdict == PatrolVerdict::Unspawn) {
            UnspawnPatrol(cop);
        }
        ++slot;
        if (slot == cachedVehicles + cachedVehicleCount) {
            return;
        }
    }
}

void NFS_THISCALL AICopManager_UpdatePatrols(void* self) {
    static_cast<AICopManager*>(self)->UpdatePatrols();
}

}  // namespace nfs::ai

NFS_BIND_CODE(0x004314c0, nfs::ai::AICopManager_UpdatePatrols);
NFS_DIAGNOSTIC_CODE(0x004314c0, nfs::ai::AICopManager_UpdatePatrols);
