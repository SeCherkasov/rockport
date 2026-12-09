#if defined(__x86_64__)
#include "game/world/roads/wroadnav.h"
#include "game/world/roads/road_continuation.h"
namespace nfs::world {
unsigned WRoadNav::ChooseTrafficSegment(WRoadNav* self,const float* heading,float* offset,
    signed char* end,signed char* fresh) { return ChooseRoadTraffic(*self,heading,offset,end,fresh); }
}
#else
#include "game/world/roads/road_continuation.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/world/roads/wroadnav.h"
#include "game/world/roads/road_profile_storage.h"
#include "game/world/original_data/objects.h"
#include "game/world/roads/road_network_publication.h"
#include "game/world/roads/road_network.h"
#include "game/world/roads/road_lane_profile.h"
#include "game/ai/navigation/wroadsegment.h"
#include "game/math/legacy/rawmath.h"
#include "game/math/vectors/spanvector.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math { unsigned RandomBelow(unsigned); }

namespace nfs::world {
namespace {
using Word = unsigned __attribute__((may_alias));
using Half = unsigned short __attribute__((may_alias));
template<class T> volatile T& At(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
unsigned Read(unsigned address) { return At<Word>(address); }
unsigned HalfAt(unsigned address) { return At<Half>(address); }
unsigned ByteAt(unsigned address) { return At<unsigned char>(address); }
int SignedByte(unsigned address) { return At<signed char>(address); }
unsigned Node(unsigned nodes, unsigned index) { return nodes + (index << 5); }
unsigned Link(unsigned links, unsigned index) { return links + index * 0x16u; }
unsigned SignedHalf(unsigned value) {
    return static_cast<unsigned>(static_cast<int>(static_cast<short>(value)));
}
float Float(unsigned word) { return __builtin_bit_cast(float, word); }
long double Value(unsigned address) { return Float(Read(address)); }
unsigned RoundedWord(long double value) {
    unsigned word;
    asm volatile("fldt %[value]\n\tfstps %[word]"
        : [word] "=m"(word) : [value] "m"(value) : "st");
    return word;
}
const RoadLaneProfile* Profile(unsigned node) {
    if (node != 0) {
        const int index = static_cast<short>(HalfAt(node + 0xeu));
        if (index >= 0) {
            return reinterpret_cast<const RoadLaneProfile*>(
                ::nfs::world::VolatileRoadNetwork().profiles + static_cast<unsigned>(index) * 0x40u);
        }
    }
    return reinterpret_cast<const RoadLaneProfile*>(NFS_AT(defaultRoadLaneProfile));
}
unsigned Attached(unsigned node) {
    return reinterpret_cast<unsigned>(RoadNetwork::FindAttachedDirectionalSegment(
        reinterpret_cast<const RoadJunction*>(node), 0xffffu));
}
} // namespace

// The native base is entryESP-216 (200 local bytes and four saved registers).
// Scalars and the seven 16-byte candidates retain their published homes; the
// first sixteen bytes do not claim the native saved-register contents.
struct WRoadNav::TrafficChoice {
    unsigned char savedRegisters[19];
    unsigned char lane;
    Word spanOrCodeOrDraw;
    Word seenOrIds;
    Word cursorOrCount;
    Word start;
    Word chosen;
    Word ordinal;
    Word hereOrCodeOrLeft;
    Word bestOrFar;
    Word hereOrIndex;
    Word manager;
    Word direction[3];
    Word beyondOrWidth;
    Word second;
    Word owner;
    unsigned char turnedOne;
    unsigned char unused55[3];
    unsigned char reversed;
    unsigned char unused59[3];
    Word away[3];
    unsigned char candidates[7 * 16];
};

unsigned WRoadNav::ChooseTraffic(WRoadNav* self, volatile unsigned* arguments,
                                TrafficChoice* storage) {
    static_assert(sizeof(TrafficChoice) == 216);
    static_assert(offsetof(TrafficChoice, lane) == 0x13);
    static_assert(offsetof(TrafficChoice, chosen) == 0x24);
    static_assert(offsetof(TrafficChoice, direction) == 0x3c);
    static_assert(offsetof(TrafficChoice, owner) == 0x50);
    static_assert(offsetof(TrafficChoice, away) == 0x5c);
    static_assert(offsetof(TrafficChoice, candidates) == 0x68);
    volatile TrafficChoice& frame = *storage;
    const unsigned owner = reinterpret_cast<unsigned>(self);
    const unsigned manager = ::nfs::world::VolatileRoadNetwork().bookkeeping;
    const unsigned links = ::nfs::world::VolatileRoadNetwork().segments;
    const unsigned here = HalfAt(owner + 0x8eu);
    const unsigned nodes = ::nfs::world::VolatileRoadNetwork().nodes;
    const unsigned signedHere = SignedHalf(here);
    frame.hereOrIndex = signedHere;
    const unsigned own = Link(links, signedHere);
    frame.manager = manager;
    const int end = SignedByte(owner + 0x8cu);
    const unsigned start = Node(nodes, HalfAt(own + static_cast<unsigned>(end) * 2u));
    frame.owner = owner;
    frame.hereOrCodeOrLeft = here;
    frame.start = start;
    const RoadLaneProfile* const profile = Profile(start);
    const unsigned ownFlags = HalfAt(own + 0xau);
    const unsigned reverse = ((ownFlags >> (end == 0 ? 10 : 9)) & 1u) ^ unsigned(end == 1);
    frame.ordinal = 0;
    frame.seenOrIds = 0;
    const unsigned lane = ByteAt(owner + 0x2c1u);
    const int middle = ByteAt(reinterpret_cast<unsigned>(profile) + 1u);
    frame.lane = static_cast<unsigned char>(reverse);
    const int span = reverse != 0
        ? static_cast<int>(ByteAt(reinterpret_cast<unsigned>(profile))) - middle : middle;
    if (span > 0) {
        int up = middle;
        unsigned down = static_cast<unsigned>(middle - 1);
        frame.spanOrCodeOrDraw = static_cast<unsigned>(span);
        do {
            unsigned index;
            if (frame.lane != 0) {
                const int total = ByteAt(reinterpret_cast<unsigned>(profile));
                index = static_cast<unsigned>(up < total ? up : total - 1);
            } else {
                index = __builtin_bit_cast(int, down) >= 0 ? down : 0u;
            }
            if ((Read(reinterpret_cast<unsigned>(profile) + 4u + index * 4u) & 0xfu) == 1u) {
                if (static_cast<int>(static_cast<signed char>(lane)) == __builtin_bit_cast(int, index)) {
                    const unsigned seen = frame.seenOrIds;
                    frame.ordinal = seen;
                }
                frame.seenOrIds = frame.seenOrIds + 1u;
            }
            const unsigned left = frame.spanOrCodeOrDraw;
            ++up;
            --down;
            frame.spanOrCodeOrDraw = left - 1u;
        } while (frame.spanOrCodeOrDraw != 0);
    }
    const unsigned junction = frame.start;
    frame.lane = static_cast<unsigned char>(lane);
    const unsigned fanout = ByteAt(junction + 0x10u);
    frame.chosen = here;
    unsigned other = 0;
    for (unsigned slot = 0; slot < fanout; ++slot) {
        const unsigned index = HalfAt(junction + 0x12u + slot * 2u);
        const unsigned currentLinks = ::nfs::world::VolatileRoadNetwork().segments;
        const unsigned record = Link(currentLinks, index);
        if (HalfAt(record + 8u) == static_cast<unsigned short>(frame.hereOrIndex)) continue;
        if ((ByteAt(record + 0xau) & 1u) == 0) { other = record; break; }
    }

    if (fanout <= 1u) {
        At<Half>(reinterpret_cast<unsigned>(&storage->chosen)) = static_cast<unsigned short>(HalfAt(own + 8u));
    } else if (other != 0) {
        const unsigned firstIndex = HalfAt(other);
        const unsigned currentNodes = ::nfs::world::VolatileRoadNetwork().nodes;
        const unsigned code = HalfAt(other + 8u);
        const unsigned original = frame.start;
        const bool atStart = original == Node(currentNodes, firstIndex);
        const unsigned mirrored = arguments[2];
        At<Half>(reinterpret_cast<unsigned>(&storage->chosen)) = static_cast<unsigned short>(code);
        At<unsigned char>(mirrored) = static_cast<unsigned char>(atStart);
        const unsigned flags = HalfAt(other + 0xau);
        const unsigned endpoint = HalfAt(other + unsigned(atStart) * 2u);
        const unsigned endpointNodes = ::nfs::world::VolatileRoadNetwork().nodes;
        const RoadLaneProfile* const farProfile = Profile(Node(endpointNodes, endpoint));
        const unsigned direction = ((flags >> (atStart ? 9 : 10)) & 1u) ^ unsigned(atStart);
        const unsigned ordinal = frame.ordinal;
        const int picked = farProfile->NthTrafficLane(__builtin_bit_cast(int, ordinal),
            static_cast<unsigned char>(direction));
        frame.lane = static_cast<unsigned char>(picked);
    } else {
        const unsigned heading = arguments[0];
        const long double length = RoadChoiceSquare(reinterpret_cast<const float*>(heading));
        if (length > Value(NFS_AT(earlySharedFloat0p01))) {
            frame.bestOrFar = 0xbf800000u;
            frame.spanOrCodeOrDraw = 0xbf800000u;
            frame.hereOrIndex = 0;
            if (fanout != 0) {
                const unsigned original = frame.start;
                frame.cursorOrCount = original + 0x12u;
                do {
                    const unsigned cursor = frame.cursorOrCount;
                    const unsigned index = HalfAt(cursor);
                    const unsigned currentLinks = ::nfs::world::VolatileRoadNetwork().segments;
                    const unsigned record = Link(currentLinks, index);
                    const unsigned code = HalfAt(record + 8u);
                    const unsigned currentOwner = frame.owner;
                    if (code != HalfAt(currentOwner + 0x8eu) && (ByteAt(record + 0xau) & 2u) == 0) {
                        const unsigned firstIndex = HalfAt(record);
                        const unsigned secondIndex = HalfAt(record + 2u);
                        const unsigned currentNodes = ::nfs::world::VolatileRoadNetwork().nodes;
                        const unsigned first = Node(currentNodes, firstIndex);
                        const unsigned second = Node(currentNodes, secondIndex);
                        frame.second = second;
                        const unsigned far = original == first ? second : first;
                        const unsigned beyond = Attached(far);
                        if (beyond != 0 && (ByteAt(beyond + 0xau) & 2u) == 0) {
                            const unsigned headIndex = HalfAt(beyond);
                            const unsigned headNodes = ::nfs::world::VolatileRoadNetwork().nodes;
                            const bool turn = far != Node(headNodes, headIndex);
                            ai::WRoadSegment::ForwardDirection(
                                reinterpret_cast<const ai::WRoadSegment*>(beyond),
                                reinterpret_cast<float*>(storage->direction));
                            if (turn) {
                                const unsigned zWord = RoundedWord(-Value(reinterpret_cast<unsigned>(&storage->direction[2])));
                                const unsigned yWord = RoundedWord(-Value(reinterpret_cast<unsigned>(&storage->direction[1])));
                                const unsigned xWord = RoundedWord(-Value(reinterpret_cast<unsigned>(&storage->direction[0])));
                                const float* const made = math::Initialize3(
                                    reinterpret_cast<float*>(storage->away), Float(xWord), Float(yWord), Float(zWord));
                                const unsigned madeAddress = reinterpret_cast<unsigned>(made);
                                const unsigned madeX = Read(madeAddress);
                                const unsigned madeY = Read(madeAddress + 4u);
                                frame.direction[0] = madeX;
                                const unsigned madeZ = Read(madeAddress + 8u);
                                frame.direction[1] = madeY;
                                frame.direction[2] = madeZ;
                            }
                            math::NormaliseIntoGated(reinterpret_cast<float*>(storage->direction),
                                reinterpret_cast<float*>(storage->direction));
                            const unsigned lateHeading = arguments[0];
                            const long double dot = RoadChoiceDot(
                                reinterpret_cast<const float*>(storage->direction),
                                reinterpret_cast<const float*>(lateHeading));
                            if (dot >= Value(reinterpret_cast<unsigned>(&storage->bestOrFar))) {
                                const unsigned chosenCursor = frame.cursorOrCount;
                                frame.bestOrFar = RoundedWord(dot);
                                const unsigned beyondCode = SignedHalf(HalfAt(beyond + 8u));
                                const unsigned chosen = HalfAt(chosenCursor);
                                frame.chosen = chosen;
                                const unsigned chosenLinks = ::nfs::world::VolatileRoadNetwork().segments;
                                frame.hereOrCodeOrLeft = beyondCode;
                                const unsigned chosenNode = HalfAt(Link(chosenLinks, SignedHalf(chosen)));
                                const long double wideCode = static_cast<int>(beyondCode);
                                const unsigned chosenNodes = ::nfs::world::VolatileRoadNetwork().nodes;
                                const unsigned mirrored = arguments[2];
                                frame.spanOrCodeOrDraw = RoundedWord(wideCode);
                                At<unsigned char>(mirrored) = static_cast<unsigned char>(original == Node(chosenNodes, chosenNode));
                            }
                        }
                    }
                    const unsigned step = frame.hereOrIndex;
                    const unsigned cursorEnd = frame.cursorOrCount;
                    const unsigned currentFanout = ByteAt(original + 0x10u);
                    frame.hereOrIndex = step + 1u;
                    frame.cursorOrCount = cursorEnd + 2u;
                    if (__builtin_bit_cast(int, step + 1u) >= static_cast<int>(currentFanout)) break;
                } while (true);
                const unsigned codeWord = frame.spanOrCodeOrDraw;
                const unsigned missingWord = Read(NFS_AT(earlySharedFloatNegativeOne));
                if (Float(codeWord) != Float(missingWord)) {
                    const unsigned mirrored = arguments[2];
                    const int at = SignedByte(mirrored);
                    const unsigned chosen = SignedHalf(HalfAt(reinterpret_cast<unsigned>(&storage->chosen)));
                    const unsigned currentLinks = ::nfs::world::VolatileRoadNetwork().segments;
                    const unsigned currentNodes = ::nfs::world::VolatileRoadNetwork().nodes;
                    frame.lane = static_cast<unsigned char>(at == 1);
                    const unsigned record = Link(currentLinks, chosen);
                    const unsigned nodeIndex = HalfAt(record + static_cast<unsigned>(at) * 2u);
                    const RoadLaneProfile* const selectedProfile = Profile(Node(currentNodes, nodeIndex));
                    const unsigned flags = HalfAt(record + 0xau);
                    const unsigned mark = (flags >> (at != 0 ? 9 : 10)) & 1u;
                    const unsigned arrivalWord = frame.spanOrCodeOrDraw;
                    const int arrival = math::IntegerConversion::ToInt32FromFloatBits(arrivalWord);
                    const int reached = RoadNetwork::RightMostTrafficEntrance(nodeIndex, static_cast<unsigned>(arrival));
                    int picked;
                    if (__builtin_bit_cast(int, chosen) == reached) {
                        const unsigned atStart = frame.lane;
                        const unsigned ordinal = frame.ordinal;
                        const unsigned seen = frame.seenOrIds;
                        picked = RoadLaneProfile::ReverseTrafficLane(selectedProfile,
                            __builtin_bit_cast(int, seen - ordinal - 1u), mark ^ atStart);
                    } else {
                        const unsigned atStart = frame.lane;
                        const unsigned ordinal = frame.ordinal;
                        picked = selectedProfile->NthTrafficLane(__builtin_bit_cast(int, ordinal),
                            static_cast<unsigned char>(mark ^ atStart));
                    }
                    frame.lane = static_cast<unsigned char>(picked);
                }
            }
        } else {
            frame.cursorOrCount = 0;
            if (fanout != 0) {
                const unsigned original = frame.start;
                unsigned currentNodes = ::nfs::world::VolatileRoadNetwork().nodes;
                frame.spanOrCodeOrDraw = reinterpret_cast<unsigned>(storage->candidates);
                frame.seenOrIds = original + 0x12u;
                frame.hereOrCodeOrLeft = fanout;
                do {
                    const unsigned cursor = frame.seenOrIds;
                    const unsigned index = HalfAt(cursor);
                    if (index != frame.hereOrIndex) {
                        const unsigned currentLinks = ::nfs::world::VolatileRoadNetwork().segments;
                        const unsigned record = Link(currentLinks, index);
                        if ((ByteAt(record + 0xau) & 2u) == 0) {
                            const unsigned secondIndex = HalfAt(record + 2u);
                            const unsigned firstIndex = HalfAt(record);
                            const unsigned liveStart = frame.start;
                            const unsigned first = Node(currentNodes, firstIndex);
                            const unsigned second = Node(currentNodes, secondIndex);
                            const unsigned far = liveStart == first ? second : first;
                            frame.bestOrFar = far;
                            const unsigned beyond = Attached(far);
                            frame.beyondOrWidth = beyond;
                            if (beyond != 0) {
                                const unsigned flags = HalfAt(beyond + 0xau);
                                if ((flags & 2u) == 0) {
                                    const unsigned headIndex = HalfAt(beyond);
                                    if (far == Node(currentNodes, headIndex) || (flags & 0x40u) == 0) {
                                        const unsigned startNode = frame.start;
                                        const int nodeCode = static_cast<short>(HalfAt(startNode + 0xcu));
                                        const unsigned turned = unsigned(nodeCode != static_cast<int>(secondIndex));
                                        const unsigned turnedOne = unsigned(turned == 1u);
                                        frame.turnedOne = static_cast<unsigned char>(turnedOne);
                                        const unsigned side = ai::WRoadSegment::IsProfileReversed(
                                            reinterpret_cast<const ai::WRoadSegment*>(record), turned);
                                        frame.reversed = static_cast<unsigned char>(side);
                                        const RoadLaneProfile* const selectedProfile = ai::WRoadSegment::ProfileForEnd(
                                            reinterpret_cast<const ai::WRoadSegment*>(record), turned);
                                        const int lanes = RoadLaneProfile::TrafficLaneCount(selectedProfile,
                                            static_cast<unsigned char>(side ^ turnedOne));
                                        if (lanes != 0) {
                                            const unsigned lateBeyond = frame.beyondOrWidth;
                                            const unsigned arrival = SignedHalf(HalfAt(lateBeyond + 8u));
                                            const unsigned lateFar = frame.bestOrFar;
                                            const unsigned nodeIndex = SignedHalf(HalfAt(lateFar + 0xcu));
                                            const int reached = RoadNetwork::RightMostTrafficEntrance(nodeIndex, arrival);
                                            const unsigned lateCursor = frame.seenOrIds;
                                            const unsigned candidateIndex = HalfAt(lateCursor);
                                            const unsigned liveSide = Read(reinterpret_cast<unsigned>(&storage->reversed));
                                            int picked;
                                            unsigned destination;
                                            if (static_cast<int>(candidateIndex) == reached) {
                                                const unsigned ordinal = frame.ordinal;
                                                const unsigned spare = static_cast<unsigned>(lanes) - ordinal - 1u;
                                                destination = frame.spanOrCodeOrDraw;
                                                At<unsigned char>(destination + 0xcu) = static_cast<unsigned char>(__builtin_bit_cast(int, spare) > 0);
                                                const unsigned liveTurn = Read(reinterpret_cast<unsigned>(&storage->turnedOne));
                                                picked = RoadLaneProfile::DirectionalTrafficLane(selectedProfile,
                                                    __builtin_bit_cast(int, spare), static_cast<unsigned char>(liveTurn), static_cast<unsigned char>(liveSide));
                                            } else {
                                                const unsigned liveTurn = Read(reinterpret_cast<unsigned>(&storage->turnedOne));
                                                const unsigned ordinal = frame.ordinal;
                                                destination = frame.spanOrCodeOrDraw;
                                                At<unsigned char>(destination + 0xcu) = 0;
                                                picked = selectedProfile->NthTrafficLane(__builtin_bit_cast(int, ordinal),
                                                    static_cast<unsigned char>(liveTurn), static_cast<unsigned char>(liveSide));
                                            }
                                            const unsigned count = frame.cursorOrCount;
                                            At<Word>(destination) = static_cast<unsigned>(picked);
                                            At<Word>(destination + 4u) = turned;
                                            At<Word>(destination + 8u) = candidateIndex;
                                            frame.cursorOrCount = count + 1u;
                                            frame.spanOrCodeOrDraw = destination + 0x10u;
                                        }
                                        currentNodes = ::nfs::world::VolatileRoadNetwork().nodes;
                                    }
                                }
                            }
                        }
                    }
                    const unsigned cursorEnd = frame.seenOrIds;
                    const unsigned left = frame.hereOrCodeOrLeft;
                    frame.seenOrIds = cursorEnd + 2u;
                    frame.hereOrCodeOrLeft = left - 1u;
                } while (frame.hereOrCodeOrLeft != 0);
                const unsigned count = frame.cursorOrCount;
                if (__builtin_bit_cast(int, count) > 0) {
                    unsigned picked = 0;
                    if (__builtin_bit_cast(int, count) > 1) {
                        picked = math::RandomBelow(count);
                        const unsigned candidate = reinterpret_cast<unsigned>(storage->candidates) + picked * 0x10u;
                        if (ByteAt(candidate + 0xcu) != 0) {
                            picked = static_cast<unsigned>(__builtin_bit_cast(int, picked + 1u) % __builtin_bit_cast(int, count));
                        }
                    }
                    const unsigned candidate = reinterpret_cast<unsigned>(storage->candidates) + picked * 0x10u;
                    const unsigned selectedLane = ByteAt(candidate);
                    const unsigned selectedEnd = ByteAt(candidate + 4u);
                    frame.lane = static_cast<unsigned char>(selectedLane);
                    const unsigned mirrored = arguments[2];
                    At<unsigned char>(mirrored) = static_cast<unsigned char>(selectedEnd);
                    const unsigned selected = HalfAt(candidate + 8u);
                    At<Half>(reinterpret_cast<unsigned>(&storage->chosen)) = static_cast<unsigned short>(selected);
                }
            }
        }
    }

    const unsigned chosen = frame.chosen;
    const unsigned lateOwner = frame.owner;
    if (static_cast<unsigned short>(chosen) == HalfAt(lateOwner + 0x8eu)) {
        const unsigned fresh = arguments[3];
        At<unsigned char>(fresh) = 1;
        return (fresh & 0xffff0000u) | static_cast<unsigned short>(chosen);
    }
    unsigned pickedLane = frame.lane;
    if (static_cast<signed char>(pickedLane) < 0) {
        frame.lane = 0;
        pickedLane = frame.lane;
    }
    At<unsigned char>(lateOwner + 0x2c3u) = static_cast<unsigned char>(pickedLane);
    At<unsigned char>(lateOwner + 0x2c1u) = static_cast<unsigned char>(pickedLane);
    const unsigned lateLinks = ::nfs::world::VolatileRoadNetwork().segments;
    const unsigned lateNodes = ::nfs::world::VolatileRoadNetwork().nodes;
    const unsigned record = Link(lateLinks, SignedHalf(chosen));
    const unsigned firstIndex = HalfAt(record);
    const unsigned secondIndex = HalfAt(record + 2u);
    const unsigned second = Node(lateNodes, secondIndex);
    frame.second = second;
    const unsigned original = frame.start;
    const unsigned first = Node(lateNodes, firstIndex);
    const unsigned far = original == first ? frame.second : first;
    const unsigned profileIndex = SignedHalf(HalfAt(far + 0xeu));
    const unsigned profiles = ::nfs::world::VolatileRoadNetwork().profiles;
    const unsigned laneIndex = static_cast<unsigned>(static_cast<int>(static_cast<signed char>(pickedLane)));
    const unsigned packed = Read(profiles + (profileIndex * 0x10u + laneIndex) * 4u + 4u);
    const unsigned carried = arguments[1];
    const unsigned fresh = arguments[3];
    const unsigned width = static_cast<unsigned>(__builtin_bit_cast(int, packed) >> 18);
    frame.beyondOrWidth = width;
    asm volatile("fildl %[width]\n\tfmuls %[scale]\n\tfstps (%[output])"
        : : [width] "m"(frame.beyondOrWidth),
            [scale] "m"(*reinterpret_cast<const volatile float*>(NFS_AT(roadLaneProfileScale))),
            [output] "r"(carried) : "memory", "st");
    At<unsigned char>(fresh) = 1;
    return (width & 0xffff0000u) | static_cast<unsigned short>(chosen);
}

unsigned NFS_THISCALL WRoadNav::ChooseTrafficSegment(WRoadNav*, const float*,
    float*, signed char*, signed char*) {
    asm volatile(
        "subl $216, %%esp\n\t.cfi_adjust_cfa_offset 216\n\t"
        "movl %%esp, %%eax\n\t"
        "leal 220(%%esp), %%edx\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\t"
        "leal 228(%%esp), %%esp\n\t.cfi_adjust_cfa_offset -228\n\t"
        "ret $16\n\t"
        : : [body] "i"(&ChooseTraffic));
}
} // namespace nfs::world

NFS_BIND_CODE(0x00774c50, nfs::world::WRoadNav::ChooseTrafficSegment);
NFS_DIAGNOSTIC_CODE(0x00774c50, nfs::world::WRoadNav::ChooseTrafficSegment);

#endif
