#include "game/world/roads/wroadnav.h"
#include "game/world/roads/road_profile_storage.h"
#include "game/world/roads/road_network_publication.h"
#include "game/world/roads/road_segment_queries.h"
#include "game/ai/navigation/wroadsegment.h"
#include "game/math/legacy/rawmath.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::world {
namespace {
using Word = unsigned __attribute__((may_alias));

float Float(unsigned word) { return __builtin_bit_cast(float, word); }

unsigned RoundedWord(long double value) {
    unsigned word;
    asm volatile("fldt %[value]\n\tfstps %[word]"
        : [word] "=m"(word) : [value] "m"(value) : "st");
    return word;
}

__attribute__((noipa, force_align_arg_pointer))
unsigned short Compare(long double left, long double right) {
    unsigned short status;
    asm volatile("fldt %[right]\n\tfldt %[left]\n\tfcompp\n\tfnstsw %%ax"
        : "=a"(status) : [left] "m"(left), [right] "m"(right)
        : "memory", "st", "st(1)");
    return status;
}

// C++ temporaries have their own register-stack depth. The native reply
// records TOP at its original comparison, independently of those temporaries.
unsigned StatusReply(unsigned seed, unsigned short status, unsigned entryStatus,
                     unsigned liveOperands) {
    const unsigned top = ((entryStatus >> 11) - liveOperands) & 7u;
    return (seed & 0xffff0000u) | (status & 0xc7ffu) | (top << 11);
}

long double Distance(const volatile Word* point, const volatile Word* reference) {
    const long double x = static_cast<long double>(Float(point[0])) - Float(reference[0]);
    const long double y = static_cast<long double>(Float(point[1])) - Float(reference[1]);
    const long double z = static_cast<long double>(Float(point[2])) - Float(reference[2]);
    return math::SquareRootRaw(Float(RoundedWord((z * z + y * y) + x * x)));
}
} // namespace

// Point and direction retain their native entryESP-24 and entryESP-12 homes.
struct WRoadNav::SplineWalk {
    unsigned eaxReply;
    unsigned entryStatus;
    Word point[3];
    Word direction[3];
};
float WRoadNav::WalkSpline(volatile unsigned* arguments, SplineWalk* walk) {
    static_assert(sizeof(SplineWalk) == 32);
    static_assert(__builtin_offsetof(SplineWalk, point) == 8);
    static_assert(__builtin_offsetof(SplineWalk, direction) == 20);
    const unsigned segments = ::nfs::world::VolatileRoadNetwork().segments;
    auto* const moving = reinterpret_cast<volatile Word*>(arguments[1]);
    const auto* const reference = reinterpret_cast<const volatile Word*>(arguments[0]);
    const unsigned segmentIndex = arguments[4];
    auto* const segment = reinterpret_cast<const ai::WRoadSegment*>(segments + segmentIndex * 0x16u);
    auto* const point = static_cast<volatile Word*>(walk->point);

    point[0] = RoundedWord(static_cast<long double>(Float(moving[0])) - Float(reference[0]));
    point[1] = RoundedWord(static_cast<long double>(Float(moving[1])) - Float(reference[1]));
    const long double z = static_cast<long double>(Float(moving[2])) - Float(reference[2]);
    const unsigned count = *reinterpret_cast<const volatile unsigned short*>(
        reinterpret_cast<unsigned>(segment) + 4u);
    point[2] = RoundedWord(z);
    // 77BD15 uses the incoming moving-pointer cell as its integer scratch.
    arguments[1] = count;
    const long double scale = static_cast<long double>(static_cast<int>(arguments[1])) *
        *reinterpret_cast<const volatile float*>(NFS_AT(roadSegmentLengthScale));
    const long double one = *reinterpret_cast<const volatile float*>(NFS_AT(sharedUnitAndBaseInterface));
    const unsigned short divisorStatus = Compare(one, scale);
    const long double divisor = (divisorStatus & 0x4100u) == 0 ? one : scale;
    const long double span = Float(arguments[3]);
    const short forwardIndex = *reinterpret_cast<const volatile short*>(
        reinterpret_cast<unsigned>(segment) + 8u);
    // 77BD4E narrows the step into actual S4 before the forward query.
    arguments[0] = RoundedWord(span / divisor);
    ai::WRoadSegment::ForwardDirection(reinterpret_cast<const ai::WRoadSegment*>(
        segments + static_cast<unsigned>(static_cast<int>(forwardIndex)) * 0x16u),
        reinterpret_cast<float*>(walk->direction));

    const long double dot =
        (static_cast<long double>(Float(walk->direction[2])) * Float(point[2]) +
         static_cast<long double>(Float(walk->direction[0])) * Float(point[0])) +
        static_cast<long double>(Float(walk->direction[1])) * Float(point[1]);
    const long double zero = *reinterpret_cast<const volatile float*>(NFS_AT(sharedFloatZero));
    if ((Compare(dot, zero) & 0x4100u) == 0) {
        arguments[0] = RoundedWord(-static_cast<long double>(Float(arguments[0])));
    }

    const long double initialDistance = Distance(moving, reference);
    const unsigned progress = arguments[2];
    // Native S20 is the rounded best-distance slot after the index is held.
    arguments[4] = RoundedWord(initialDistance);
    const long double initial = static_cast<long double>(Float(arguments[0])) +
        *reinterpret_cast<const volatile float*>(progress);
    arguments[1] = RoundedWord(initial);
    unsigned short status = Compare(initial, zero);
    unsigned seed = reinterpret_cast<unsigned>(walk->direction);
    walk->eaxReply = StatusReply(seed, status, walk->entryStatus, 0);
    if ((status & 0x4100u) != 0) {
        return Float(arguments[4]);
    }

    for (;;) {
        status = Compare(Float(arguments[1]),
            *reinterpret_cast<const volatile float*>(NFS_AT(sharedUnitAndBaseInterface)));
        walk->eaxReply = StatusReply(walk->eaxReply, status, walk->entryStatus, 0);
        // TEST AH,5 / JP stops on greater, equal and unordered.
        const unsigned mask = (status >> 8) & 5u;
        if (mask == 0 || mask == 5) {
            return Float(arguments[4]);
        }
        seed = static_cast<unsigned>(RoadSegmentQueries::PointOnSegment(
            const_cast<ai::WRoadSegment*>(segment), Float(arguments[1]),
            reinterpret_cast<float*>(walk->point)));
        const long double reached = Distance(point, reference);
        status = Compare(reached, Float(arguments[4]));
        walk->eaxReply = StatusReply(seed, status, walk->entryStatus, 1);
        if ((status & 0x4100u) == 0) {
            return Float(arguments[4]);
        }

        const unsigned x = point[0];
        arguments[4] = RoundedWord(reached);
        const long double travel = Float(arguments[1]);
        const unsigned y = point[1];
        const long double next = travel + Float(arguments[0]);
        moving[0] = x;
        const unsigned nextZ = point[2];
        moving[1] = y;
        // This raw read follows the two moving writes; they can alias S8.
        seed = arguments[1];
        arguments[1] = RoundedWord(next);
        status = Compare(next,
            *reinterpret_cast<const volatile float*>(NFS_AT(sharedFloatZero)));
        moving[2] = nextZ;
        auto* const currentProgress = reinterpret_cast<volatile Word*>(arguments[2]);
        *currentProgress = seed;
        walk->eaxReply = StatusReply(seed, status, walk->entryStatus, 0);
        if ((status & 0x4100u) != 0) {
            return Float(arguments[4]);
        }
    }
}

float NFS_STDCALL WRoadNav::FindClosestOnSpline(
    const float*, float*, float*, float, unsigned) {
    asm volatile(
        "subl $32,%%esp\n\t.cfi_adjust_cfa_offset 32\n\t"
        "fnstsw %%ax\n\tmovzwl %%ax,%%eax\n\tmovl %%eax,4(%%esp)\n\t"
        "movl %%esp,%%edx\n\tleal 36(%%esp),%%eax\n\t"
        "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[walk]\n\t"
        "leal 8(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "movl (%%esp),%%eax\n\tleal 32(%%esp),%%esp\n\t"
        ".cfi_adjust_cfa_offset -32\n\tret $20"
        :: [walk] "i"(&WRoadNav::WalkSpline) : "memory");
}
} // namespace nfs::world

NFS_BIND_CODE(0x0077bcd0, nfs::world::WRoadNav::FindClosestOnSpline);
NFS_DIAGNOSTIC_CODE(0x0077bcd0, nfs::world::WRoadNav::FindClosestOnSpline);
