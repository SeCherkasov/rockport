#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/ai/navigation/traffic_observer_registry.h"
#include "game/ai/navigation/spawn_candidate_order.h"
#include "game/ai/navigation/traffic_population_internal.h"
#include "game/array/original_data/objects.h"
#include "game/containers/predicate_word_ordering.h"

#include "core/hook.h"
#include "game/world/roads/wroadnav.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math {
long double RandomScaled(float);
void MakeTurnAboutSecondAxis(float*, float);
}
namespace nfs::ai {
int OrderOfTwo(unsigned, unsigned);

namespace {
constexpr float trafficSpawnDistanceBias = 350.0f;

using namespace traffic_population;
using CandidateSample = unsigned char NFS_THISCALL(void*, float*, float*);

volatile unsigned& CandidateFirst() { return Raw(TrafficObserverDataAddress()); }
volatile unsigned& CandidateCount() { return Raw(TrafficObserverCountAddress()); }
// Only these small numeric operations depend on x87 instruction/operand order.
// Storage copies stay integer operations; no float return adds an FLD/FST pair.
long double RandomOffset(unsigned spread) {
    long double value = math::RandomScaled(2.0f);
    asm volatile("fsubs %[one]\n\tfmuls %[spread]"
        : "+t"(value)
        : [one] "m"(Raw(NFS_AT(sharedUnitAndBaseInterface))), [spread] "m"(Raw(spread))
        : "memory");
    return value;
}
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void MakeTurn(float* matrix, unsigned angle) {
    volatile unsigned frameAnchor = 0;
    // Pass the rounded angle as its DWORD, without another FP load/store.
    asm volatile("sub $8,%%esp\n\tpush %[angle]\n\tpush %[matrix]\n\t"
                 "call %P[turn]\n\tadd $16,%%esp"
        : "+m"(frameAnchor) : [angle] "r"(angle), [matrix] "r"(matrix),
            [turn] "i"(&math::MakeTurnAboutSecondAxis)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)",
          "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}
void RotateCoordinate(volatile float& output, volatile float* matrix,
                      const unsigned* facing, unsigned axis) {
    // The native X coordinate loads facing.X before multiplying matrix[0];
    // Y/Z instead load the matrix cell first. Preserve NaN operand selection.
    if (axis == 0u) {
        asm volatile("flds %[z]\n\tfmuls %[fz]\n\tflds %[y]\n\tfmuls %[fy]\n\t"
                     "faddp\n\tflds %[fx]\n\tfmuls %[x]\n\tfaddp\n\tfstps %[out]"
            : [out] "=m"(output)
            : [z] "m"(matrix[8]), [y] "m"(matrix[4]), [x] "m"(matrix[0]),
              [fz] "m"(facing[2]), [fy] "m"(facing[1]), [fx] "m"(facing[0])
            : "st", "st(1)", "memory");
    } else {
        asm volatile("flds %[z]\n\tfmuls %[fz]\n\tflds %[y]\n\tfmuls %[fy]\n\t"
                     "faddp\n\tflds %[x]\n\tfmuls %[fx]\n\tfaddp\n\tfstps %[out]"
            : [out] "=m"(output)
            : [z] "m"(matrix[8u + axis]), [y] "m"(matrix[4u + axis]),
              [x] "m"(matrix[axis]), [fz] "m"(facing[2]),
              [fy] "m"(facing[1]), [fx] "m"(facing[0])
            : "st", "st(1)", "memory");
    }
}
long double HeadingDot(volatile float* velocity, volatile float* heading) {
    long double value;
    asm volatile("flds %[vz]\n\tfmuls %[hz]\n\tflds %[vy]\n\tfmuls %[hy]\n\t"
                 "faddp\n\tflds %[hx]\n\tfmuls %[vx]\n\tfaddp"
        : "=t"(value)
        : [vz] "m"(velocity[2]), [hz] "m"(heading[2]),
          [vy] "m"(velocity[1]), [hy] "m"(heading[1]),
          [hx] "m"(heading[0]), [vx] "m"(velocity[0])
        : "st(1)", "memory");
    return value;
}
unsigned short SnapshotAndCompare(long double value, unsigned& snapshot,
                                  unsigned limit) {
    unsigned short status;
    asm volatile("fsts %[snapshot]\n\tfcomps %[limit]\n\tfnstsw %%ax"
        : "=a"(status), [snapshot] "=m"(snapshot)
        : "t"(value), [limit] "m"(Raw(limit)) : "st", "memory");
    return status;
}
long double SpawnDistance(long double jitter, unsigned projection) {
    asm volatile("flds %[projection]\n\tfaddp\n\tfadds %[offset]"
        : "+t"(jitter)
        : [projection] "m"(projection), [offset] "m"(trafficSpawnDistanceBias)
        : "st(1)", "memory");
    return jitter;
}
void OffsetCoordinate(volatile float& output, volatile float& heading,
                      volatile float& origin, long double distance) {
    asm volatile("flds %[heading]\n\tfmul %%st(1),%%st\n\tfadds %[origin]\n\t"
                 "fstps %[out]"
        : [out] "=m"(output)
        : "t"(distance), [heading] "m"(heading), [origin] "m"(origin)
        : "st(1)", "memory");
}
long double ScaledProjection(unsigned projection) {
    long double value;
    asm volatile("flds %[projection]\n\tfmuls %[scale]"
        : "=t"(value)
        : [projection] "m"(projection), [scale] "m"(Raw(NFS_AT(sharedFloat0p02)))
        : "memory");
    return value;
}
unsigned LowerBias(unsigned projection) {
    unsigned output;
    // 437FB0..437FD7: the retained rounded word is loaded before zero and
    // rounded back only on the selected nonnegative/unordered branch.
    asm volatile("flds %[projection]\n\tflds %[zero]\n\tfcomps %[projection]\n\t"
                 "fnstsw %%ax\n\ttest $0x41,%%ah\n\tjnz 1f\n\tfstp %%st(0)\n\t"
                 "movl $0,%[out]\n\tjmp 2f\n1:\n\tfstps %[out]\n2:"
        : [out] "=m"(output)
        : [projection] "m"(projection), [zero] "m"(Raw(NFS_AT(sharedFloatZero)))
        : "eax", "cc", "st", "st(1)", "memory");
    return output;
}
unsigned short CompareBias(long double random, unsigned bias) {
    unsigned short status;
    asm volatile("flds %[bias]\n\tfmuls %[scale]\n\tfadds %[one]\n\t"
                 "fcompp\n\tfnstsw %%ax"
        : "=a"(status)
        : "t"(random), [bias] "m"(bias), [scale] "m"(Raw(NFS_AT(sharedFloatNegativeHalf))),
          [one] "m"(Raw(NFS_AT(sharedUnitAndBaseInterface)))
        : "st", "st(1)", "memory");
    return status;
}
void ReverseCoordinate(volatile float& coordinate) {
    asm volatile("flds %0\n\tfchs\n\tfstps %0"
        : "+m"(coordinate) : : "st", "memory");
}
}

// The virtual sampler borrows these two output buffers. Keep their identities
// across attempts, and read them again after calls that can reach the sampler.
struct AITrafficManager::SpawnCandidate {
    float matrix[16];
    float velocity[3];
    float heading[3];
    float position[3];
    float rotation[16];
    float collisionPoint[3];
};

void AITrafficManager::OrderSpawnCandidates() {
    volatile auto& reversed = SpawnCandidatesReversed();
    const unsigned char order = reversed == 0u ? 1u : 0u;
    const unsigned count = CandidateCount();
    reversed = order;
    const unsigned first = CandidateFirst();
    const unsigned last = first + count * 4u;
    // The established sorter observes only the predicate's AL reply.
    stl::SortPred<0x0041e7c0u, 0x0040fcc0u, 0x0040fd20u>(
        reinterpret_cast<unsigned*>(first), reinterpret_cast<unsigned*>(last),
        Signed(last - first) >> 2,
        reinterpret_cast<unsigned char (*)(unsigned, unsigned)>(&OrderOfTwo));
}

void AITrafficManager::PrepareSpawnCandidate(SpawnCandidate& sample) {
    using namespace traffic_population;
    auto& current = static_cast<volatile SpawnCandidate&>(sample);
    // 437E3E..437E60 are MOVs: even an SNaN must reach Random unchanged.
    const unsigned facing[3] = {Raw(Address(sample.matrix) + 0x20u),
        Raw(Address(sample.matrix) + 0x24u), Raw(Address(sample.matrix) + 0x28u)};
    const unsigned turn = Rounded(RandomOffset(NFS_AT(earlySharedFloatOneEighth)));
    MakeTurn(sample.rotation, turn);
    // Native 437E88..437F07: z + y + x, rounded only at each final store.
    for (unsigned axis = 0u; axis != 3u; ++axis) {
        RotateCoordinate(current.heading[axis], current.rotation, facing, axis);
    }
    const long double jitter = RandomOffset(NFS_AT(earlySharedFloatFifty));
    const long double dot = HeadingDot(current.velocity, current.heading);
    // FST snapshots the DWORD, but FCOMP still compares the wide dot.
    unsigned roundedDot;
    const unsigned short dotStatus = SnapshotAndCompare(dot, roundedDot,
        NFS_AT(sharedFloatZero));
    const unsigned forward = (dotStatus & 0x4100u) == 0u ? roundedDot :
        Raw(NFS_AT(sharedFloatZero));
    const long double distance = SpawnDistance(jitter, forward);
    for (unsigned axis = 0u; axis != 3u; ++axis) {
        OffsetCoordinate(current.position[axis], current.heading[axis],
            current.matrix[12u + axis], distance);
    }
    const long double scaled = ScaledProjection(roundedDot);
    // The first unordered comparison follows the native upper-clamp branch.
    const unsigned short clampStatus = SnapshotAndCompare(scaled, roundedDot,
        NFS_AT(sharedUnitAndBaseInterface)) & 0x0500u;
    const unsigned bias = clampStatus != 0x0100u && clampStatus != 0x0400u ?
        Raw(NFS_AT(sharedUnitAndBaseInterface)) : LowerBias(roundedDot);
    const long double random = math::RandomScaled(1.0f);
    if ((CompareBias(random, bias) & 0x0100u) == 0u) {
        for (unsigned axis = 0u; axis != 3u; ++axis)
            ReverseCoordinate(current.heading[axis]);
    }
}

bool AITrafficManager::AcceptSpawnCandidate(world::WRoadNav* navigation,
                                           SpawnCandidate& sample) {
    using namespace traffic_population;
    world::WRoadNav::InitializeAtPoint(navigation, Address(sample.position),
        Address(sample.heading), 0u, 0x3f800000u);
    if (static_cast<volatile world::WRoadNav*>(navigation)->field_50 == 0u ||
        navigation->CanTrafficSpawn() == 0u ||
        (MayUseSpawnPoint(navigation) & 0xffu) == 0u) return false;
    // 43805B..438072 snapshot all three words before publishing any of them.
    const unsigned x = Raw(Address(navigation->position));
    const unsigned y = Raw(Address(navigation->position) + 4u);
    const unsigned z = Raw(Address(navigation->position) + 8u);
    Raw(Address(sample.collisionPoint)) = x;
    Raw(Address(sample.collisionPoint) + 4u) = y;
    Raw(Address(sample.collisionPoint) + 8u) = z;
    return IsSpawnPointOccupied(this, sample.collisionPoint) == 0u;
}

bool NFS_THISCALL AITrafficManager::FindSpawnPoint(AITrafficManager* self,
                                                world::WRoadNav* navigation) {
    using namespace traffic_population;
    self->OrderSpawnCandidates();
    navigation->Reset();
    SpawnCandidate sample;
    unsigned cursor = CandidateFirst();
    const unsigned initialCount = CandidateCount();
    if (cursor == cursor + initialCount * 4u) return false;
    unsigned end;
    do {
        void* const candidate = Pointer(Raw(cursor));
        if (Slot<CandidateSample>(candidate, 0u)(candidate, sample.matrix,
                                               sample.velocity) != 0u) {
            self->PrepareSpawnCandidate(sample);
            if (self->AcceptSpawnCandidate(navigation, sample)) return true;
        }
        cursor += 4u;
        // Each sampler and navigation/collision callback can change the range.
        const unsigned first = CandidateFirst();
        const unsigned count = CandidateCount();
        end = first + count * 4u;
    } while (cursor != end);
    return false;
}
}  // namespace nfs::ai

// Native 437DC0..4380B2; the known 439A39 caller consumes AL only. Physical
// upper-EAX/ECX/EDX/flags replies are not a contract of this typed boundary.
NFS_BIND_CODE(0x00437dc0, nfs::ai::AITrafficManager::FindSpawnPoint);
NFS_DIAGNOSTIC_CODE(0x00437dc0, nfs::ai::AITrafficManager::FindSpawnPoint);
