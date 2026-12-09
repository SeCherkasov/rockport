#if defined(__x86_64__)
#include "game/ai/steering/flock_steering.h"
#include "game/ai/steering/steering_decisions.h"
#include "game/math/vectors/vector_normalization.h"
#include <bit>
#include <cstring>
namespace nfs::ai {
math::Calculation FlockSteering::TurnsToward(const float* from, const float* heading, const float* target) {
    float apart[3];
    math::WithPrecision([&]<class Real> {
        apart[0] = static_cast<float>(Real(target[0]) - from[0]);
        apart[1] = static_cast<float>(Real(target[1]) - from[1]);
        apart[2] = static_cast<float>(Real(target[2]) - from[2]);
    });
    math::NormaliseIntoGated(apart, apart);
    volatile unsigned cosine;
    return SteeringAngleInTurns(apart, heading, cosine);
}
void FlockSteering::AccumulateSeparation(float* steer, void* vehicle, void* neighbours, unsigned base, unsigned weight) {
    if (vehicle == nullptr) return;
    auto* const ring = static_cast<FlockRing*>(neighbours);
    FlockNeighbour* const initialEnd = ring->end;
    FlockNeighbour* node = initialEnd->next;
    while (node != ring->end) {
        CapsuleVehicle* const theirs = node->separation;
        if (theirs != nullptr && node->separationEligible) {
            float sample[3] = {0, 0, 0};
            CapsuleAvoidanceSteering::AccumulateVehiclePush(sample, vehicle, theirs, base, weight);
            AddSteeringSample(steer, sample);
        }
        node = node->next;
    }
}
namespace {
template<bool Ahead> void Mean(float* steer, const float* centre, FlockRing& ring) {
    FlockNeighbour* const initialEnd = ring.end;
    FlockNeighbour* node = initialEnd->next;
    volatile float count = 0;
    if (node == initialEnd) return;
    do {
        FlockMotionView* const motion = node->motion;
        if (motion != nullptr) {
            float point[3];
            if constexpr (Ahead) {
                const bool useAhead = motion->reach(motion->context) > 1.0;
                // Reload the view after reach, matching the original vptr query.
                FlockMotionView* const fresh = motion;
                if (useAhead) std::memcpy(point, fresh->ahead(fresh->context), sizeof point);
                else fresh->facing(fresh->context, point);
            } else std::memcpy(point, motion->position(motion->context), sizeof point);
            AddSteeringSample(steer, point);
            math::WithPrecision([&]<class Real> { count = static_cast<float>(Real(count) + Real(1)); });
        }
        node = node->next;
    } while (node != ring.end);
    if (!(count > 0)) return;
    volatile unsigned meanY;
    AverageRelativeSteering(steer, centre, meanY, count);
    math::NormaliseIntoGated(steer, steer);
}
}
void FlockSteering::AccumulateAhead(float* steer, const float* centre, void* ring) {
    Mean<true>(steer, centre, *static_cast<FlockRing*>(ring));
}
void FlockSteering::AccumulateCohesion(float* steer, const float* centre, void* ring) {
    Mean<false>(steer, centre, *static_cast<FlockRing*>(ring));
}
} // namespace nfs::ai
#else
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/ai/steering/flock_steering.h"
#include "game/ai/steering/steering_decisions.h"
#include "game/math/vectors/vector_constants.h"
#include "game/ai/steering/capsule_avoidance_steering.h"
#include "game/math/legacy/rawmath.h"
#include "game/math/scalar/inverse_trigonometry.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

#include <cstddef>
#include <bit>

namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void*, unsigned);
}
namespace nfs::ai {

namespace {

// Only the prefixes consumed by flock steering are described here. These
// borrowed objects and their rings are owned by the calling action.
struct __attribute__((may_alias)) RegistryOwner {
    void* unk_00;
    void* volatile interfaces;
};
struct __attribute__((may_alias)) Neighbour {
    unsigned char unk_00[0x14];
    RegistryOwner* volatile interfaceOwner;
};
struct __attribute__((may_alias)) NeighbourNode {
    NeighbourNode* volatile next;
    void* unk_04;
    Neighbour* volatile value;
};
struct __attribute__((may_alias)) NeighbourRing {
    unsigned unk_00;
    NeighbourNode* volatile end;
};
using VectorQuery = const float* NFS_THISCALL(void*);
using ReachQuery = long double NFS_THISCALL(void*);
using VectorFill = void NFS_THISCALL(void*, float*);
struct __attribute__((may_alias)) MotionTable {
    void* unk_00[8];
    VectorQuery* position;
    VectorQuery* ahead;
    void* unk_28;
    ReachQuery* reach;
    void* unk_30;
    VectorFill* facing;
};
struct __attribute__((may_alias)) MotionInterface {
    MotionTable* volatile table;
};
static_assert(offsetof(RegistryOwner, interfaces) == 4);
static_assert(offsetof(Neighbour, interfaceOwner) == 0x14);
static_assert(offsetof(NeighbourNode, next) == 0);
static_assert(offsetof(NeighbourNode, value) == 8);
static_assert(offsetof(NeighbourRing, end) == 4);
static_assert(offsetof(MotionTable, position) == 0x20);
static_assert(offsetof(MotionTable, ahead) == 0x24);
static_assert(offsetof(MotionTable, reach) == 0x2c);
static_assert(offsetof(MotionTable, facing) == 0x34);

struct __attribute__((may_alias)) TurnArguments {
    volatile unsigned from;
    volatile unsigned heading;
    volatile unsigned targetOrCosine;
};
struct __attribute__((may_alias)) SeparationArguments {
    volatile unsigned steer;
    volatile unsigned vehicleOrInterface;
    volatile unsigned ring;
    volatile unsigned base;
    volatile unsigned weight;
};
struct __attribute__((may_alias)) MeanArguments {
    volatile unsigned steer;
    volatile unsigned centre;
    volatile unsigned ringOrMeanY;
};
static_assert(sizeof(TurnArguments) == 12);
static_assert(sizeof(SeparationArguments) == 20);
static_assert(sizeof(MeanArguments) == 12);
static_assert(offsetof(TurnArguments, targetOrCosine) == 8);
static_assert(offsetof(SeparationArguments, vehicleOrInterface) == 4);
static_assert(offsetof(MeanArguments, ringOrMeanY) == 8);

template<class T> T* Pointer(unsigned word) {
    return reinterpret_cast<T*>(word);
}
unsigned ReadWord(const void* source, unsigned offset) {
    unsigned word;
    __builtin_memcpy(&word, static_cast<const unsigned char*>(source) + offset, 4);
    return word;
}
void StoreWord(void* destination, unsigned offset, unsigned word) {
    __builtin_memcpy(static_cast<unsigned char*>(destination) + offset, &word, 4);
}
void CopyPoint(float* destination, const void* source) {
    StoreWord(destination, 0, ReadWord(source, 0));
    StoreWord(destination, 4, ReadWord(source, 4));
    StoreWord(destination, 8, ReadWord(source, 8));
}
void* FindInterface(RegistryOwner* owner, unsigned key) {
    return stl::SortedFindValue8(owner->interfaces, CodeAddress(key));
}
MotionInterface* FindMotion(Neighbour* neighbour) {
    RegistryOwner* const owner = neighbour->interfaceOwner;
    if (owner == nullptr) return nullptr;
    return static_cast<MotionInterface*>(FindInterface(owner, 0x004039f0u));
}

// The sample is the first FADD operand. Each component is published before
// the next is loaded, including when steer overlaps another borrowed object.
void AddSample(float* steer, const float* sample) {
    AddSteeringSample(steer, sample);
}
bool ReachExceedsOne(long double reach) {
    unsigned short status;
    asm volatile("fcomps " NFS_ASM_AT(sharedUnitAndBaseInterface, +0x0, 0x0089096c) "\n\tfnstsw %%ax"
                 : "=a"(status) : "t"(reach) : "cc", "memory", "st");
    return (status & 0x4100u) == 0;
}
bool HasSamples(const volatile float& count) {
    unsigned short status;
    asm volatile("flds %1\n\tfcomps " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\tfnstsw %%ax"
                 : "=a"(status) : "m"(count) : "cc", "memory", "st");
    return (status & 0x4100u) == 0;
}
void CountSample(volatile float& count) {
    asm volatile("flds %0\n\tfadds " NFS_ASM_AT(sharedUnitAndBaseInterface, +0x0, 0x0089096c) "\n\tfstps %0"
                 : "+m"(count) : : "memory", "st");
}

// X remains wide until the subtraction; Y is rounded into the actual third
// argument cell, Z into count. Read centre only after all three mean stores.
void AverageRelative(float* steer, const float* centre,
                     volatile unsigned& meanY, volatile float& count) {
    AverageRelativeSteering(steer, centre, meanY, count);
}

struct SeparationSample {
    float point[3];
    void* ours;
    void* theirs;
    unsigned baseWord;
    unsigned weightWord;
};
static_assert(offsetof(SeparationSample, point) == 0);
static_assert(offsetof(SeparationSample, ours) == 12);
static_assert(offsetof(SeparationSample, theirs) == 16);
static_assert(offsetof(SeparationSample, baseWord) == 20);
static_assert(offsetof(SeparationSample, weightWord) == 24);

// Transfer the two float words without FLD/FSTP quieting or rounding them.
// The cdecl helper consumes its five-word packet with caller ADD20; explicit
// CFA changes describe each pending word without relying on an inferred EBP.
__attribute__((naked, noipa)) void SampleSeparation(SeparationSample*) {
    asm volatile(
        "movl 4(%%esp),%%eax\n\t"
        "pushl 24(%%eax)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl 20(%%eax)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl 16(%%eax)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl 12(%%eax)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[separate]\n\taddl $20,%%esp\n\t"
        ".cfi_adjust_cfa_offset -20\n\tret"
        : : [separate] "i"(&CapsuleAvoidanceSteering::AccumulateVehiclePush)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)",
          "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}

class SeparationTraversal {
public:
    explicit SeparationTraversal(SeparationArguments& arguments)
        : arguments_(arguments) {}

    void Run() {
        RegistryOwner* const vehicle = Pointer<RegistryOwner>(arguments_.vehicleOrInterface);
        void* const ours = FindInterface(vehicle, 0x004039d0u);
        arguments_.vehicleOrInterface = reinterpret_cast<unsigned>(ours);
        if (ours == nullptr) return;

        NeighbourRing* const initialRing = Pointer<NeighbourRing>(arguments_.ring);
        NeighbourNode* const initialEnd = initialRing->end;
        NeighbourNode* node = initialEnd->next;
        if (node == initialEnd) return;
        float* const steer = Pointer<float>(arguments_.steer);
        do {
            AccumulateNeighbour(steer, node->value);
            // Unlike mean steering, separation reloads the actual ring word.
            NeighbourRing* const currentRing = Pointer<NeighbourRing>(arguments_.ring);
            node = node->next;
            if (node == currentRing->end) return;
        } while (true);
    }

private:
    void AccumulateNeighbour(float* steer, Neighbour* neighbour) {
        RegistryOwner* const firstOwner = neighbour->interfaceOwner;
        if (firstOwner == nullptr) return;
        void* const theirs = FindInterface(firstOwner, 0x004039d0u);
        if (theirs == nullptr) return;
        RegistryOwner* const currentOwner = neighbour->interfaceOwner;
        if (currentOwner == nullptr ||
            FindInterface(currentOwner, 0x004040e0u) == nullptr) return;

        SeparationSample sample;
        CopyPoint(sample.point, ::nfs::math::vectorConstants.zeroVector);
        sample.weightWord = arguments_.weight;
        sample.baseWord = arguments_.base;
        sample.ours = Pointer<void>(arguments_.vehicleOrInterface);
        sample.theirs = theirs;
        SampleSeparation(&sample);
        AddSample(steer, sample.point);
    }

    SeparationArguments& arguments_;
};

bool ReadAheadPoint(Neighbour* neighbour, float* point) {
    MotionInterface* const motion = FindMotion(neighbour);
    if (motion == nullptr) return false;
    const long double reach = motion->table->reach(motion);
    const bool useAhead = ReachExceedsOne(reach);
    MotionTable* const freshTable = motion->table;
    if (useAhead) CopyPoint(point, freshTable->ahead(motion));
    else freshTable->facing(motion, point);
    return true;
}
bool ReadPositionPoint(Neighbour* neighbour, float* point) {
    MotionInterface* const motion = FindMotion(neighbour);
    if (motion == nullptr) return false;
    CopyPoint(point, motion->table->position(motion));
    return true;
}

class MeanTraversal {
public:
    explicit MeanTraversal(MeanArguments& arguments) : arguments_(arguments) {}

    template<bool (*ReadPoint)(Neighbour*, float*)> void Run() {
        NeighbourRing* const ring = Pointer<NeighbourRing>(arguments_.ringOrMeanY);
        NeighbourNode* const initialEnd = ring->end;
        NeighbourNode* node = initialEnd->next;
        volatile float count;
        asm volatile("movl $0,%0" : "=m"(count));
        if (node == initialEnd) return;

        float* const steer = Pointer<float>(arguments_.steer);
        do {
            float point[3];
            if (ReadPoint(node->value, point)) {
                AddSample(steer, point);
                CountSample(count);
            }
            node = node->next;
        } while (node != ring->end);

        if (!HasSamples(count)) return;
        const float* const centre = Pointer<const float>(arguments_.centre);
        AverageRelative(steer, centre, arguments_.ringOrMeanY, count);
        math::NormaliseIntoGated(steer, steer);
    }

private:
    MeanArguments& arguments_;
};

// Preserve the dot grouping, wide upper comparison, rounded lower comparison
// and actual third-cell publication before computing the angle.
long double AngleInTurns(const float* apart, const float* heading,
                         volatile unsigned& cosine) {
    return SteeringAngleInTurns(apart, heading, cosine);
}

__attribute__((noipa)) long double ExecuteTurns(TurnArguments* arguments) {
    const float* const target = Pointer<const float>(arguments->targetOrCosine);
    const float* const from = Pointer<const float>(arguments->from);
    float apart[3];
    apart[0] = target[0] - from[0];
    apart[1] = target[1] - from[1];
    apart[2] = target[2] - from[2];
    math::NormaliseIntoGated(apart, apart);
    const float* const heading = Pointer<const float>(arguments->heading);
    return AngleInTurns(apart, heading, arguments->targetOrCosine);
}
__attribute__((noipa)) void ExecuteSeparation(SeparationArguments* arguments) {
    SeparationTraversal(*arguments).Run();
}
__attribute__((noipa)) void ExecuteAhead(MeanArguments* arguments) {
    MeanTraversal(*arguments).Run<&ReadAheadPoint>();
}
__attribute__((noipa)) void ExecuteCohesion(MeanArguments* arguments) {
    MeanTraversal(*arguments).Run<&ReadPositionPoint>();
}

}  // namespace

// Cdecl fronts lend the original formal words rather than a C++ value copy.
// The private call's sole extra word is described for both platform unwinders.
#define FLOCK_BORROWED_FRONT(run) \
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t" \
                 ".cfi_adjust_cfa_offset 4\n\tcall %P[entry]\n\t" \
                 "addl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret" \
                 : : [entry] "i"(&run) : "eax", "ecx", "edx", "cc", "memory")

__attribute__((naked, noipa))
long double FlockSteering::TurnsToward(const float*, const float*, const float*) {
    FLOCK_BORROWED_FRONT(ExecuteTurns);
}
__attribute__((naked, noipa))
void FlockSteering::AccumulateSeparation(float*, void*, void*, unsigned, unsigned) {
    FLOCK_BORROWED_FRONT(ExecuteSeparation);
}
__attribute__((naked, noipa))
void FlockSteering::AccumulateAhead(float*, const float*, void*) {
    FLOCK_BORROWED_FRONT(ExecuteAhead);
}
__attribute__((naked, noipa))
void FlockSteering::AccumulateCohesion(float*, const float*, void*) {
    FLOCK_BORROWED_FRONT(ExecuteCohesion);
}
#undef FLOCK_BORROWED_FRONT

}  // namespace nfs::ai

NFS_BIND_CODE(0x0041a180, nfs::ai::FlockSteering::TurnsToward);
NFS_DIAGNOSTIC_CODE(0x0041a180, nfs::ai::FlockSteering::TurnsToward);
NFS_BIND_CODE(0x00423990, nfs::ai::FlockSteering::AccumulateSeparation);
NFS_DIAGNOSTIC_CODE(0x00423990, nfs::ai::FlockSteering::AccumulateSeparation);
NFS_BIND_CODE(0x00423bd0, nfs::ai::FlockSteering::AccumulateAhead);
NFS_DIAGNOSTIC_CODE(0x00423bd0, nfs::ai::FlockSteering::AccumulateAhead);
NFS_BIND_CODE(0x00423cf0, nfs::ai::FlockSteering::AccumulateCohesion);
NFS_DIAGNOSTIC_CODE(0x00423cf0, nfs::ai::FlockSteering::AccumulateCohesion);

#endif
