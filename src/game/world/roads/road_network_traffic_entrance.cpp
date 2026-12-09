#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/world/roads/road_network.h"
#include "game/world/roads/road_network_publication.h"
#include "game/world/roads/road_lane_profile.h"
#include "game/ai/navigation/wroadsegment.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::world {
namespace {
using Word = unsigned __attribute__((may_alias));
using Half = unsigned short __attribute__((may_alias));

unsigned Read(unsigned address) {
    return *reinterpret_cast<const volatile Word*>(address);
}
unsigned ReadHalf(unsigned address) {
    return *reinterpret_cast<const volatile Half*>(address);
}
float Float(unsigned word) { return __builtin_bit_cast(float, word); }
long double Value(unsigned address) { return Float(Read(address)); }
unsigned RoundedWord(long double value) {
    unsigned word;
    asm volatile("fldt %[value]\n\tfstps %[word]"
        : [word] "=m"(word) : [value] "m"(value) : "st");
    return word;
}
int TrafficLanes(unsigned node, unsigned arrivalFlags, bool flipped) {
    const unsigned shifted = arrivalFlags >> (flipped ? 9 : 10);
    const unsigned char direction = static_cast<unsigned char>(unsigned(!flipped) ^ (shifted & 1u));
    const unsigned profiles = ::nfs::world::VolatileRoadNetwork().profiles;
    const int index = static_cast<short>(ReadHalf(node + 0x0eu));
    return RoadLaneProfile::TrafficLaneCount(reinterpret_cast<const RoadLaneProfile*>(
        profiles + static_cast<unsigned>(index) * 0x40u), direction);
}
} // namespace

// Native frame is entryESP-132. Only witnessed scalar/vector homes are used;
// the saved-register region remains the responsibility of the native front ABI.
struct RoadNetwork::TrafficEntrance {
    unsigned char reserved[19];
    unsigned char first;
    Word best;
    Word arrivalFlags;
    Word cursor;
    Word cross;
    Word remaining;
    Word bestCross;
    Word direction[2];
    Word deltaX;
    Word deltaZ;
    unsigned char unused3c[8];
    Word bestX;
    Word bestZ;
    unsigned char unused4c[4];
    Word otherEnd;
    Word roundedX;
    Word roundedY;
    unsigned char unused5c[20];
    Word otherY;
    Word otherZ;
    unsigned char unused78[8];
    Word roundedZ;
};

int RoadNetwork::SelectTrafficEntrance(const volatile unsigned* arguments,
                                      TrafficEntrance* storage) {
    static_assert(sizeof(TrafficEntrance) == 132);
    static_assert(__builtin_offsetof(TrafficEntrance, best) == 20);
    static_assert(__builtin_offsetof(TrafficEntrance, direction) == 44);
    static_assert(__builtin_offsetof(TrafficEntrance, roundedX) == 84);
    static_assert(__builtin_offsetof(TrafficEntrance, roundedY) == 88);
    static_assert(__builtin_offsetof(TrafficEntrance, otherY) == 112);
    static_assert(__builtin_offsetof(TrafficEntrance, roundedZ) == 128);
    volatile TrafficEntrance& query = *storage;
    const unsigned nodeIndex = arguments[0];
    const unsigned nodes = ::nfs::world::VolatileRoadNetwork().nodes;
    const unsigned node = nodes + (nodeIndex << 5);
    const unsigned count = *reinterpret_cast<const volatile unsigned char*>(node + 0x10u);
    query.best = 0xffffffffu;
    query.remaining = count;
    if (count <= 2) return -1;

    const unsigned links = ::nfs::world::VolatileRoadNetwork().segments;
    const unsigned arrival = links + arguments[1] * 0x16u;
    const unsigned arrivalFirst = ReadHalf(arrival);
    const bool arrivalFlips = nodeIndex != arrivalFirst;
    const unsigned flags = ReadHalf(arrival + 0x0au);
    query.arrivalFlags = flags;
    if (TrafficLanes(node, flags, arrivalFlips) <= 0) return static_cast<int>(query.best);

    ai::WRoadSegment::ForwardVector(reinterpret_cast<const ai::WRoadSegment*>(arrival),
        unsigned(arrivalFlips), reinterpret_cast<float*>(storage->direction));
    if (arrivalFlips) {
        const long double x = Float(query.direction[0]);
        query.direction[0] = RoundedWord(x * Value(NFS_AT(earlySharedFloatNegativeOne)));
        const long double z = Float(query.direction[1]);
        query.direction[1] = RoundedWord(z * Value(NFS_AT(earlySharedFloatNegativeOne)));
    }

    const unsigned remaining = query.remaining;
    query.first = 1;
    if (static_cast<int>(remaining) <= 0) return static_cast<int>(query.best);
    query.cursor = node + 0x12u;
    query.remaining = remaining;
    for (;;) {
        const unsigned neighbour = ReadHalf(query.cursor);
        // S8 remains a borrowed cell across the lane/direction providers.
        if (neighbour != arguments[1]) {
            const unsigned currentLinks = ::nfs::world::VolatileRoadNetwork().segments;
            const unsigned currentNodes = ::nfs::world::VolatileRoadNetwork().nodes;
            const unsigned segment = currentLinks + neighbour * 0x16u;
            const unsigned second = ReadHalf(segment + 2u);
            const unsigned first = ReadHalf(segment);
            const unsigned firstNode = currentNodes + (first << 5);
            const unsigned secondNode = currentNodes + (second << 5);
            query.otherEnd = secondNode;
            const unsigned other = node == firstNode ? secondNode : firstNode;
            const unsigned oppositeIndex = ReadHalf(segment + 2u);
            const unsigned lateNodeIndex = arguments[0];
            const unsigned heldFlags = query.arrivalFlags;
            const bool flipped = lateNodeIndex != oppositeIndex;
            // The candidate deliberately uses the arrival segment's flags.
            if (TrafficLanes(other, heldFlags, flipped) != 0) {
                const unsigned otherY = Read(other + 4u);
                const long double x = Value(other) - Value(node);
                const unsigned otherZ = Read(other + 8u);
                query.otherY = otherY;
                const long double y = static_cast<long double>(Float(query.otherY)) - Value(node + 4u);
                query.otherZ = otherZ;
                const long double z = static_cast<long double>(Float(query.otherZ)) - Value(node + 8u);
                query.roundedZ = RoundedWord(z);
                const unsigned roundedZ = query.roundedZ;
                query.roundedX = RoundedWord(x);
                const unsigned roundedX = query.roundedX;
                // Native also computes and narrows Y although scoring uses X/Z.
                query.roundedY = RoundedWord(y);
                query.deltaX = roundedX;
                const long double xProduct = static_cast<long double>(Float(query.deltaX)) * Float(query.direction[1]);
                query.deltaZ = roundedZ;
                const long double zProduct = static_cast<long double>(Float(query.deltaZ)) * Float(query.direction[0]);
                const bool firstCandidate = query.first != 0;
                query.cross = RoundedWord(xProduct - zProduct);
                bool take = firstCandidate;
                if (!take) {
                    const long double firstProduct = static_cast<long double>(Float(query.deltaZ)) * Float(query.bestX);
                    const long double secondProduct = static_cast<long double>(Float(query.bestZ)) * Float(query.deltaX);
                    const long double turn = firstProduct - secondProduct;
                    const bool nearSide = Float(query.cross) >= Value(NFS_AT(sharedFloatZero));
                    const bool turnsRight = turn >= Value(NFS_AT(sharedFloatZero));
                    const bool previousFar = Float(query.bestCross) < Value(NFS_AT(sharedFloatZero));
                    take = previousFar ? (nearSide || turnsRight) : (nearSide && turnsRight);
                }
                if (take) {
                    const unsigned cross = query.cross;
                    query.first = 0;
                    query.bestCross = cross;
                    query.bestX = roundedX;
                    query.bestZ = roundedZ;
                    query.best = neighbour;
                }
            }
        }
        const unsigned cursor = query.cursor;
        const unsigned remaining = query.remaining;
        query.cursor = cursor + 2u;
        query.remaining = remaining - 1u;
        if (remaining - 1u == 0) break;
    }
    return static_cast<int>(query.best);
}

int NFS_STDCALL RoadNetwork::RightMostTrafficEntrance(unsigned, unsigned) {
    asm volatile(
        "subl $132,%%esp\n\t.cfi_adjust_cfa_offset 132\n\t"
        "movl %%esp,%%edx\n\tleal 136(%%esp),%%eax\n\t"
        "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[select]\n\t"
        "leal 140(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -140\n\t"
        "ret $8"
        : : [select] "i"(&RoadNetwork::SelectTrafficEntrance) : "memory");
}
} // namespace nfs::world

NFS_BIND_CODE(0x007749c0, nfs::world::RoadNetwork::RightMostTrafficEntrance);
NFS_DIAGNOSTIC_CODE(0x007749c0, nfs::world::RoadNetwork::RightMostTrafficEntrance);
