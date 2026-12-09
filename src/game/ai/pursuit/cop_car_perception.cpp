#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/early_shared_numeric_operands.h"
#include "game/world/collision/wcollisionmgr.h"
#include "game/ai/pursuit/aivehiclecopcar.h"
#include "game/ai/pursuit/cop_car_interfaces.h"
#include "game/ai/targets/target.h"
#include "game/math/legacy/rawmath.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/sim/clock.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::stl { void* NFS_THISCALL SortedFindValue8(void*, unsigned); }
namespace nfs::world {
void* NFS_THISCALL Construct_4048c0(void*);
}
namespace nfs::ai {
unsigned char NFS_THISCALL IsTethered_409590(void*, void*);
unsigned char NFS_THISCALL CheckForPursuit_429ef0(void*, void*);
namespace {
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
void* VehicleAI(AIVehicleCopCar* self) { return reinterpret_cast<unsigned char*>(self) + 0x4c; }
void* PursuitAI(AIVehicleCopCar* self) { return &self->base.field_758; }
AITarget* CurrentTarget(void* vehicle) {
    return static_cast<AITarget*>(copcar::TableOf<copcar::VehicleAITable>(vehicle).target(vehicle));
}
void* Body(void* vehicle) {
    void* const owner = copcar::TableOf<copcar::VehicleAITable>(vehicle).owner(vehicle);
    return copcar::TableOf<copcar::OwnerTable>(owner).body(owner);
}
}
bool AIVehicleCopCar::IsTrailingTarget() {
    void* const vehicle = VehicleAI(this);
    void* body = Body(vehicle);
    const long double speed = copcar::TableOf<copcar::BodyTable>(body).speed(body);
    if (speed < NFS_OBJ(rdata_00890DD4)) return false;
    if (CurrentTarget(vehicle)->distance > NFS_OBJ(earlySharedFloatFifty)) return false;
    body = Body(vehicle);
    float forward[3];
    copcar::TableOf<copcar::BodyTable>(body).forward(body, forward);
    AITarget* const target = CurrentTarget(vehicle);
    const long double dot =
        (copcar::Wide(forward[2]) * target->direction.components[2] +
         copcar::Wide(forward[1]) * target->direction.components[1]) +
         copcar::Wide(forward[0]) * target->direction.components[0];
    return dot < NFS_OBJ(earlySharedFloatNegative0p2);
}
unsigned char AIVehicleCopCar::IsTetheredArgument(void* const volatile& target) {
    void* const vehicle = VehicleAI(this);
    if (CurrentTarget(vehicle)->active == 0) return 0;
    void* const chased = CurrentTarget(vehicle)->vehicle;
    if (chased != nullptr) {
        // Native4095B7 first reads the physical argument after both queries.
        void* const other = target;
        if (other != nullptr &&
            static_cast<copcar::RegistryOwner*>(chased)->registry ==
                static_cast<copcar::RegistryOwner*>(other)->registry) return 0;
    }
    void* const pursuit = PursuitAI(this);
    if (copcar::TableOf<copcar::PursuitTable>(pursuit).active(pursuit) == 0) return 0;
    return IsTrailingTarget() ? 1 : 0;
}
__attribute__((naked)) unsigned char NFS_THISCALL AIVehicleCopCar::IsTethered(void*) {
    asm volatile("jmp %P0" : : "i"(&IsTethered_409590));
}

struct AIVehicleCopCar::Visibility {
    void* target;
    void* evidence;
    void* gate;
    bool seen;
    float range, nearby;
    float goal[3], forward[3], own[3], offset[3];
};
bool AIVehicleCopCar::ObserveVisibilityTarget(Visibility& sight) {
    sight.seen = false;
    sight.evidence = nullptr;
    void* const owner = static_cast<AITarget*>(sight.target)->vehicle;
    if (owner != nullptr) {
        sight.evidence = stl::SortedFindValue8(
            static_cast<copcar::RegistryOwner*>(owner)->registry, CodeAddress(0x004037e0u));
        if (sight.evidence != nullptr &&
            copcar::TableOf<copcar::PerpetratorTable>(sight.evidence).seen(sight.evidence) != 0) {
            const unsigned char previous = field_7a8;
            sight.seen = true;
            if (previous != 0) return false;
        }
    }
    void* const vehicle = VehicleAI(this);
    // The vptr is captured before clearing the previous visibility byte.
    const auto& callbacks = copcar::TableOf<copcar::VehicleAITable>(vehicle);
    asm volatile("" : : "r"(&callbacks) : "memory");
    field_7a8 = 0;
    sight.gate = callbacks.gate(vehicle);
    sight.range = 150.0f;
    sight.nearby = 50.0f;
    if (sight.gate != nullptr && sight.evidence != nullptr) {
        void* const attributes = copcar::TableOf<copcar::PerpetratorTable>(sight.evidence)
                                     .attributes(sight.evidence);
        if (attributes != nullptr) {
            const float* const values = static_cast<copcar::AttributeObject*>(attributes)->values;
            unsigned rangeWord;
            unsigned nearby;
            unsigned char accepted;
            // Native4165C7..E6: FLD range, raw near read, FST DWORD,
            // then compare the still-live range; unordered keeps the limits.
            asm volatile("flds 176(%[values])\n\t"
                         "movl 184(%[values]), %%ecx\n\t"
                         "fsts %[range]\n\t"
                         "movl %%ecx, %[nearby]\n\t"
                         "fcomps %[zero]\n\t"
                         "fnstsw %%ax\n\t"
                         "testb $5, %%ah\n\t"
                         "setp %[accepted]"
                         : [range] "=m"(rangeWord), [nearby] "=m"(nearby),
                           [accepted] "=qm"(accepted)
                         : [values] "r"(values), [zero] "m"(NFS_OBJ(sharedFloatZero))
                         : "eax", "ecx", "st", "cc", "memory");
            if (accepted != 0) {
                __builtin_memcpy(&sight.range, &rangeWord, 4);
                __builtin_memcpy(&sight.nearby, &nearby, 4);
            }
        }
    }
    return true;
}
void AIVehicleCopCar::SnapshotVisibilityGeometry(Visibility& sight) {
    copcar::CopyPoint(sight.goal, static_cast<AITarget*>(sight.target)->position.components);
    void* const owner = *reinterpret_cast<void* const volatile*>(&base.base.base.field_34);
    void* const body = copcar::TableOf<copcar::OwnerTable>(owner).body(owner);
    copcar::TableOf<copcar::BodyTable>(body).forward(body, sight.forward);
    void* const freshOwner = *reinterpret_cast<void* const volatile*>(&base.base.base.field_34);
    void* const placed = copcar::TableOf<copcar::OwnerTable>(freshOwner).body(freshOwner);
    const float* const position = copcar::TableOf<copcar::BodyTable>(placed).position(placed);
    // The first target FLD precedes the actual position reads. X/Y/Z
    // snapshots stay raw, and each subtraction rounds once before normalize.
    asm volatile("flds %c[goal](%[sight])\n\t"
                 "movl 0(%[position]), %%eax\n\t"
                 "movl 4(%[position]), %%ecx\n\t"
                 "movl 8(%[position]), %%edx\n\t"
                 "movl %%eax, %c[own](%[sight])\n\t"
                 "fsubs %c[own](%[sight])\n\t"
                 "movl %%ecx, %c[own]+4(%[sight])\n\t"
                 "fstps %c[offset](%[sight])\n\t"
                 "movl %%edx, %c[own]+8(%[sight])\n\t"
                 "flds %c[goal]+4(%[sight])\n\tfsubs %c[own]+4(%[sight])\n\tfstps %c[offset]+4(%[sight])\n\t"
                 "flds %c[goal]+8(%[sight])\n\tfsubs %c[own]+8(%[sight])\n\tfstps %c[offset]+8(%[sight])"
                 : "=m"(sight.own), "=m"(sight.offset)
                 : [sight] "r"(&sight), [position] "r"(position),
                   [goal] "i"(offsetof(Visibility, goal)),
                   [own] "i"(offsetof(Visibility, own)),
                   [offset] "i"(offsetof(Visibility, offset))
                 : "eax", "ecx", "edx", "st", "memory");
    math::NormaliseIntoGated(sight.offset, sight.offset);
}
bool AIVehicleCopCar::IsVisibilityBlocked(Visibility& sight) {
    const long double x = copcar::Wide(sight.own[0]) - sight.goal[0];
    const long double y = copcar::Wide(sight.own[1]) - sight.goal[1];
    const long double z = copcar::Wide(sight.own[2]) - sight.goal[2];
    const float squared = copcar::Round((z * z + y * y) + x * x);
    const long double distance = math::SquareRootRaw(squared);
    if (distance >= sight.range) return true;
    if (!(distance >= sight.nearby)) return false;
    const long double dot =
        (copcar::Wide(sight.forward[2]) * sight.offset[2] +
         copcar::Wide(sight.forward[1]) * sight.offset[1]) +
         copcar::Wide(sight.forward[0]) * sight.offset[0];
    return dot <= field_7a4;
}
bool AIVehicleCopCar::ProbeVisibility(Visibility& sight) {
    if (IsVisibilityBlocked(sight)) return false;
    if (sight.gate != nullptr &&
        copcar::TableOf<copcar::GateTable>(sight.gate).visible(sight.gate) == 0) return false;
    float segment[8];
    copcar::CopyPoint(segment, sight.own);
    segment[1] = copcar::Round(copcar::Wide(segment[1]) + NFS_OBJ(earlySharedFloatHalf, .half));
    segment[3] = 1.0f;
    copcar::CopyPoint(segment + 4, sight.goal);
    segment[5] = copcar::Round(copcar::Wide(segment[5]) + NFS_OBJ(earlySharedFloatHalf, .half));
    segment[7] = 1.0f;
    struct CollisionInfo { unsigned char bytes[0x58]; } info;
    world::Construct_4048c0(&info);
    unsigned manager[2] = {0, 3};
    return world::WCollisionMgr::CheckSegment(manager, segment, &info, 3) == 0;
}
unsigned char AIVehicleCopCar::CanSee(void* target) {
    Visibility sight;
    sight.target = target;
    if (!ObserveVisibilityTarget(sight)) return 0;
    SnapshotVisibilityGeometry(sight);
    if (ProbeVisibility(sight)) return 1;
    if (sight.seen) field_7a8 = 1;
    return 0;
}

struct AIVehicleCopCar::PursuitCandidate {
    AIVehicleCopCar* cop;
    void* const volatile* incomingVehicle;
    void* vehicle;
    void* subject;
    void* evidence;
    AITarget target;
    volatile bool constructed;
    unsigned char answer;
};
bool AIVehicleCopCar::HasPursuitEvidence(PursuitCandidate& candidate) {
    void* const vehicle = candidate.vehicle;
    void* const marker = stl::SortedFindValue8(
        static_cast<copcar::RegistryOwner*>(vehicle)->registry, CodeAddress(0x00403700u));
    void* const evidence = candidate.evidence;
    const long double offence = copcar::TableOf<copcar::PerpetratorTable>(evidence).lastOffence(evidence);
    volatile float roundedOffence = offence;
    bool recent = false;
    if (offence > NFS_OBJ(sharedFloatZero)) {
        recent = sim::SimulationClock::ElapsedSeconds() - roundedOffence < NFS_OBJ(sharedUnitAndBaseInterface, .unity);
    }
    const bool wanted = copcar::TableOf<copcar::PerpetratorTable>(evidence).wanted(evidence) >
                        NFS_OBJ(sharedFloatZero);
    const bool listed = marker != nullptr &&
        copcar::TableOf<copcar::MarkerTable>(marker).marker(marker) != nullptr;
    const int heat = math::IntegerConversion::ToInt32(
        copcar::TableOf<copcar::PerpetratorTable>(evidence).heat(evidence));
    if (!listed && !wanted && !recent && heat < 4) {
        // Native42A04F reloads the actual incoming cell only in this arm.
        void* const current = *candidate.incomingVehicle;
        if (copcar::TableOf<copcar::VehicleTable>(current).speed(current) <
            NFS_OBJ(rdata_00891694)) return false;
    }
    return true;
}
void AIVehicleCopCar::RunPursuitCandidate(void* payload) {
    auto& candidate = *static_cast<PursuitCandidate*>(payload);
    AIVehicleCopCar* const cop = candidate.cop;
    void* const vehicleAI = VehicleAI(cop);
    void* const seeker = copcar::TableOf<copcar::VehicleAITable>(vehicleAI).owner(vehicleAI);
    AITarget::Initialize(&candidate.target, seeker);
    candidate.constructed = true;
    candidate.target.AcquireVehicle(candidate.subject);
    void* const pursuit = PursuitAI(cop);
    if (copcar::TableOf<copcar::PursuitTable>(pursuit).accept(pursuit, &candidate.target) != 0 &&
        cop->HasPursuitEvidence(candidate)) {
        // The subject is held across the target query, as native PUSH-before-call.
        void* const subject = candidate.subject;
        AITarget* const target = CurrentTarget(vehicleAI);
        target->AcquireVehicle(subject);
        candidate.answer = 1;
    }
    // Normal native paths unlink inline without the destructor's vptr store.
    void* const next = candidate.target.next;
    void* const previous = candidate.target.previous;
    *static_cast<void**>(previous) = next;
    *(static_cast<void**>(next) + 1) = previous;
    candidate.constructed = false;
}
void AIVehicleCopCar::UnwindPursuitCandidate(void* payload) {
    auto& candidate = *static_cast<PursuitCandidate*>(payload);
    if (candidate.constructed) {
        candidate.constructed = false;
        candidate.target.Unlink();
    }
}
unsigned char AIVehicleCopCar::ConsiderPursuitArgument(void* const volatile& incomingVehicle) {
    PursuitCandidate candidate;
    candidate.cop = this;
    candidate.incomingVehicle = &incomingVehicle;
    void* const vehicle = incomingVehicle;
    candidate.vehicle = vehicle;
    candidate.subject = copcar::TableOf<copcar::VehicleTable>(vehicle).subject(vehicle);
    candidate.evidence = stl::SortedFindValue8(
        static_cast<copcar::RegistryOwner*>(vehicle)->registry, CodeAddress(0x004037e0u));
    if (candidate.evidence == nullptr) return 0;
    candidate.constructed = false;
    candidate.answer = 0;
    platform::RunWithRuntimeCleanup(RunPursuitCandidate, UnwindPursuitCandidate, &candidate);
    return candidate.answer;
}
__attribute__((naked)) unsigned char NFS_THISCALL AIVehicleCopCar::ConsiderPursuit(void*) {
    asm volatile("jmp %P0" : : "i"(&CheckForPursuit_429ef0));
}

struct CopCarEntries {
    __attribute__((noipa)) static unsigned char Tether(AIVehicleCopCar* cop,
                                                      void* const volatile& target) {
        return cop->IsTetheredArgument(target);
    }
    __attribute__((noipa)) static unsigned char Consider(AIVehicleCopCar* cop,
                                                        void* const volatile& vehicle) {
        return cop->ConsiderPursuitArgument(vehicle);
    }
};
__attribute__((naked)) unsigned char NFS_THISCALL IsTethered_409590(void*, void*) {
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\tpushl %%ecx\n\t"
                 "call %P0\n\tleal 8(%%esp), %%esp\n\tret $4"
                 : : "i"(&CopCarEntries::Tether));
}
__attribute__((naked)) unsigned char NFS_THISCALL CheckForPursuit_429ef0(void*, void*) {
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\tpushl %%ecx\n\t"
                 "call %P0\n\tleal 8(%%esp), %%esp\n\tret $4"
                 : : "i"(&CopCarEntries::Consider));
}
unsigned char NFS_THISCALL CanSee_416540(void* part, void* target) {
    auto* const cop = reinterpret_cast<AIVehicleCopCar*>(static_cast<unsigned char*>(part) - 0x758);
    return cop->CanSee(target);
}
}  // namespace nfs::ai
NFS_BIND_CODE(0x00409590, nfs::ai::IsTethered_409590);
NFS_DIAGNOSTIC_CODE(0x00409590, nfs::ai::IsTethered_409590);
NFS_BIND_CODE(0x00416540, nfs::ai::CanSee_416540);
NFS_DIAGNOSTIC_CODE(0x00416540, nfs::ai::CanSee_416540);
NFS_BIND_CODE(0x00429ef0, nfs::ai::CheckForPursuit_429ef0);
NFS_DIAGNOSTIC_CODE(0x00429ef0, nfs::ai::CheckForPursuit_429ef0);
