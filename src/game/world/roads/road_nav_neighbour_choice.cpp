#if defined(__x86_64__)
#include "game/world/roads/wroadnav.h"
#include "game/world/roads/road_continuation.h"
namespace nfs::world {
unsigned WRoadNav::ChooseNextSegment(WRoadNav* self,const float* heading,float* offset,
    signed char* end,signed char* fresh) { return ChooseRoadNeighbour(*self,heading,offset,end,fresh); }
}
#else
#include "game/world/roads/road_continuation.h"
#include "game/world/roads/wroadnav.h"
#include "game/world/roads/road_profile_storage.h"
#include "game/world/roads/road_network_publication.h"
#include "game/world/roads/road_network.h"
#include "game/world/roads/road_connections.h"
#include "game/ai/navigation/wroadsegment.h"
#include "game/math/legacy/rawmath.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

namespace nfs::ai {
void* NFS_STDCALL WRoadNetwork_GetSegmentOppNode(const unsigned short*, const void*);
}
namespace nfs::attrib {
bool NFS_THISCALL WRoadNav_MakeShortcutDecision(void*, int, unsigned*, unsigned*);
}
namespace nfs::math { long double RandomScaled(float); }

namespace nfs::world {
namespace {
using Word = unsigned __attribute__((may_alias));
using Half = unsigned short __attribute__((may_alias));

template <class T> volatile T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(reinterpret_cast<unsigned>(base) + offset);
}
unsigned Global(unsigned address) { return *reinterpret_cast<const volatile Word*>(address); }
unsigned char* NodeAt(unsigned nodes, unsigned index) {
    return reinterpret_cast<unsigned char*>(nodes + (index << 5));
}
unsigned char* LinkAt(unsigned links, unsigned index) {
    return reinterpret_cast<unsigned char*>(links + index * 0x16u);
}
float Float(unsigned word) { return __builtin_bit_cast(float, word); }
unsigned RoundedWord(long double value) {
    unsigned word;
    asm volatile("fldt %[value]\n\tfstps %[word]"
        : [word] "=m"(word) : [value] "m"(value) : "st");
    return word;
}
volatile signed char& Byte(unsigned address) {
    return *reinterpret_cast<volatile signed char*>(address);
}
} // namespace

// The borrowed vectors, shortcut masks and chosen word keep their native homes.
// In particular carried may point at chosen (entryESP-84) during the final store.
struct WRoadNav::NeighbourChoice {
    unsigned char reserved[18];
    unsigned char narrow;
    unsigned char exhausted;
    Word chosen;
    Word deviation;
    Word steps;
    Word cursor;
    Word start;
    Word budget;
    Word node;
    Word limit;
    Word won;
    Word drawn;
    Word target;
    Word index;
    Word manager;
    Word length;
    Word second;
    Word along[3];
    Word wanted[3];
};

unsigned WRoadNav::ChooseNeighbour(WRoadNav* self, volatile unsigned* arguments,
                                   NeighbourChoice* storage) {
    static_assert(sizeof(NeighbourChoice) == 104);
    static_assert(offsetof(NeighbourChoice, chosen) == 20);
    static_assert(offsetof(NeighbourChoice, won) == 52);
    static_assert(offsetof(NeighbourChoice, drawn) == 56);
    static_assert(offsetof(NeighbourChoice, along) == 80);
    static_assert(offsetof(NeighbourChoice, wanted) == 92);
    volatile NeighbourChoice& choice = *storage;
    volatile WRoadNav& nav = *self;
    Byte(arguments[3]) = 1;
    const unsigned links = ::nfs::world::VolatileRoadNetwork().segments;
    const int side = static_cast<signed char>(nav.segmentEnd);
    const unsigned here = static_cast<unsigned short>(nav.segmentIndex);
    const unsigned manager = ::nfs::world::VolatileRoadNetwork().bookkeeping;
    unsigned char* const own = LinkAt(links, static_cast<unsigned>(static_cast<int>(static_cast<short>(here))));
    const unsigned nodeIndex = At<Half>(own, static_cast<unsigned>(side) * 2u);
    const unsigned nodes = ::nfs::world::VolatileRoadNetwork().nodes;
    const unsigned start = reinterpret_cast<unsigned>(NodeAt(nodes, nodeIndex));
    choice.start = start;
    choice.exhausted = 0;
    choice.chosen = here;
    choice.manager = manager;

    if (nav.navigationMode == 3) {
        bool carriedOn = false;
        unsigned earlySeed = start;
        unsigned earlyChosen = here;
        const unsigned ring = reinterpret_cast<unsigned>(nav.pathSegments);
        if (ring != 0) {
            unsigned index = 0;
            if (nav.field_2e0 > 0) {
                for (;;) {
                    if (static_cast<int>(static_cast<short>(here)) ==
                        static_cast<int>(At<Half>(reinterpret_cast<void*>(ring), index * 2u))) {
                        break;
                    }
                    ++index;
                    if (static_cast<int>(index) >= nav.field_2e0) {
                        break;
                    }
                }
            }
            const int count = nav.field_2e0;
            ++index;
            earlySeed = index;
            if (static_cast<int>(index) >= count) {
                earlyChosen = choice.chosen;
                choice.exhausted = 1;
            } else {
                const unsigned currentRing = reinterpret_cast<unsigned>(nav.pathSegments);
                const unsigned next = At<Half>(reinterpret_cast<void*>(currentRing), index * 2u);
                unsigned char* const record = LinkAt(links, next);
                const unsigned first = reinterpret_cast<unsigned>(NodeAt(nodes, At<Half>(record, 0)));
                const unsigned second = reinterpret_cast<unsigned>(NodeAt(nodes, At<Half>(record, 2)));
                choice.second = second;
                const bool firstEnd = start == first;
                if (firstEnd || start == choice.second) {
                    Byte(arguments[2]) = static_cast<signed char>(firstEnd);
                    choice.chosen = next;
                } else {
                    const unsigned mirrored = arguments[2];
                    Byte(mirrored) = static_cast<signed char>(Byte(mirrored) ^ 1);
                    Byte(arguments[3]) = 0;
                }
                carriedOn = true;
            }
        }
        if (!carriedOn) {
            if (nav.field_7c == 3) {
                return (earlySeed & 0xffff0000u) | (earlyChosen & 0xffffu);
            }
            nav.navigationMode = 2;
        }
    }

    unsigned mirrored;
    if (nav.navigationMode == 2) {
        const unsigned heading = arguments[0];
        const unsigned x = At<Word>(reinterpret_cast<void*>(heading), 0);
        const unsigned y = At<Word>(reinterpret_cast<void*>(heading), 4);
        const unsigned z = At<Word>(reinterpret_cast<void*>(heading), 8);
        choice.wanted[0] = x;
        choice.wanted[1] = y;
        choice.wanted[2] = z;
        math::NormaliseIntoGated(reinterpret_cast<float*>(storage->wanted),
                                 reinterpret_cast<float*>(storage->wanted));
        unsigned char* const initialNode = reinterpret_cast<unsigned char*>(choice.start);
        const unsigned current = static_cast<unsigned short>(nav.segmentIndex);
        void* const found = RoadNetwork::FindAttachedDirectionalSegment(
            reinterpret_cast<const RoadJunction*>(initialNode), current);
        if (At<unsigned char>(initialNode, 0x10) <= 1 ||
            (found == nullptr && (At<unsigned char>(own, 0xa) & 1u) != 0)) {
            mirrored = arguments[2];
            const signed char oldEnd = Byte(mirrored);
            const unsigned fresh = arguments[3];
            Byte(mirrored) = static_cast<signed char>(oldEnd ^ 1);
            Byte(fresh) = 0;
        } else if (found != nullptr) {
            const unsigned next = At<Half>(found, 8);
            const unsigned first = At<Half>(found, 0);
            mirrored = arguments[2];
            *reinterpret_cast<volatile Half*>(&storage->chosen) = static_cast<unsigned short>(next);
            const unsigned currentNodes = ::nfs::world::VolatileRoadNetwork().nodes;
            Byte(mirrored) = static_cast<signed char>(initialNode == NodeAt(currentNodes, first));
        } else {
            choice.drawn = 0;
            choice.won = 0;
            const unsigned char surface = self->GetShortcutNumber();
            if (surface != 0xff) {
                const unsigned bit = 1u << (surface & 31u);
                choice.drawn = bit;
                choice.won = bit;
            }
            const unsigned random = *reinterpret_cast<const volatile unsigned char*>(NFS_AT(bss_009B3900));
            choice.limit = 0x40000000u;
            choice.target = random != 0 ? RoundedWord(math::RandomScaled(1.0f)) : 0x3f800000u;
            const unsigned initialFanout = At<unsigned char>(initialNode, 0x10);
            choice.index = 0;
            if (initialFanout != 0) {
                choice.cursor = reinterpret_cast<unsigned>(initialNode) + 0x12u;
                for (;;) {
                    const unsigned code = At<Half>(reinterpret_cast<void*>(choice.cursor), 0);
                    if (static_cast<int>(code) != static_cast<int>(nav.segmentIndex)) {
                        const unsigned currentLinks = ::nfs::world::VolatileRoadNetwork().segments;
                        const int kind = nav.field_7c;
                        unsigned char* link = LinkAt(currentLinks, code);
                        choice.narrow = kind != 0 && kind != 5;
                        const unsigned char turning = kind == 2 || kind == 4 || kind == 3 || kind == 6;
                        // Native 77468D/774693 reuses the low byte of actual S4.
                        *reinterpret_cast<volatile unsigned char*>(arguments) = turning;
                        choice.deviation = 0;
                        choice.budget = 0x42c80000u;
                        choice.node = reinterpret_cast<unsigned>(initialNode);
                        choice.steps = 0;
                        bool ready = false;
                        for (;;) {
                            const unsigned turnGate = *reinterpret_cast<const volatile unsigned char*>(arguments);
                            if (choice.narrow != 0 || turnGate != 0) {
                                const unsigned bits = At<Half>(link, 0xa);
                                unsigned barred = (bits >> 12) & 1u;
                                if (turnGate != 0) {
                                    barred |= (bits >> 13) & 1u;
                                }
                                if (barred != 0) break;
                            }
                            const unsigned first = At<Half>(link, 0);
                            const unsigned currentNodes = ::nfs::world::VolatileRoadNetwork().nodes;
                            const unsigned node = choice.node;
                            const unsigned firstFilter = nav.field_51;
                            const bool atFirst = node == reinterpret_cast<unsigned>(NodeAt(currentNodes, first));
                            if (firstFilter != 0) {
                                const unsigned bits = At<Half>(link, 0xa);
                                if ((bits & 0x8000u) == 0 || ((bits >> 2) & 1u) != unsigned(atFirst)) break;
                            }
                            if (nav.field_52 != 0) {
                                const unsigned bits = At<unsigned char>(link, 0xa);
                                if (((~(bits >> 1)) & 1u) == 0) break;
                            }
                            if (nav.field_53 != 0) {
                                const unsigned bits = At<Half>(link, 0xa);
                                if ((((~(bits >> 5)) ^ (bits >> 1)) & 1u) == 0) break;
                            }
                            if ((At<unsigned char>(link, 0xa) & 0x80u) != 0) {
                                const int markerIndex = At<short>(link, 6);
                                const unsigned markers = ::nfs::world::VolatileRoadNetwork().roads;
                                const unsigned number = At<unsigned char>(reinterpret_cast<void*>(
                                    markers + static_cast<unsigned>(markerIndex) * 8u), 4);
                                if (!attrib::WRoadNav_MakeShortcutDecision(self, number,
                                        &storage->drawn, &storage->won)) break;
                            }
                            ai::WRoadSegment::ForwardDirection(
                                reinterpret_cast<const ai::WRoadSegment*>(link),
                                reinterpret_cast<float*>(storage->along));
                            if (!atFirst) {
                                choice.along[0] = RoundedWord(-static_cast<long double>(Float(choice.along[0])));
                                choice.along[1] = RoundedWord(-static_cast<long double>(Float(choice.along[1])));
                                choice.along[2] = RoundedWord(-static_cast<long double>(Float(choice.along[2])));
                            }
                            math::NormaliseIntoGated(reinterpret_cast<float*>(storage->along),
                                                     reinterpret_cast<float*>(storage->along));
                            const long double turn = RoadChoiceDeviation(
                                reinterpret_cast<const float*>(storage->wanted),
                                reinterpret_cast<const float*>(storage->along),Float(choice.target));
                            if (turn > Float(choice.deviation)) choice.deviation = RoundedWord(turn);
                            if (Float(choice.deviation) >= Float(choice.limit)) break;
                            choice.length = At<Half>(link, 4);
                            const int steps = static_cast<int>(choice.steps);
                            choice.budget = __builtin_bit_cast(unsigned, RoadChoiceBudget(
                                Float(choice.budget), static_cast<unsigned short>(choice.length),
                                *reinterpret_cast<const volatile float*>(NFS_AT(roadSegmentLengthScale))));
                            if (steps > 0 && Float(choice.budget) <= 0.0f) {
                                ready = true;
                                break;
                            }
                            const unsigned heldNode = choice.node;
                            unsigned char* const other = static_cast<unsigned char*>(ai::WRoadNetwork_GetSegmentOppNode(
                                reinterpret_cast<const unsigned short*>(link), reinterpret_cast<void*>(heldNode)));
                            const unsigned onwardCode = At<Half>(link, 8);
                            void* const onward = RoadNetwork::FindAttachedDirectionalSegment(
                                reinterpret_cast<const RoadJunction*>(other), onwardCode);
                            if (onward == nullptr) {
                                ready = choice.steps != 0;
                                break;
                            }
                            const unsigned onwardFirst = At<Half>(onward, 0);
                            const unsigned onwardNodes = ::nfs::world::VolatileRoadNetwork().nodes;
                            if (other != NodeAt(onwardNodes, onwardFirst) &&
                                (At<unsigned char>(onward, 0xa) & 0x40u) != 0) break;
                            if (choice.exhausted != 0) {
                                ready = true;
                                break;
                            }
                            link = static_cast<unsigned char*>(onward);
                            const unsigned nextStep = choice.steps + 1u;
                            choice.node = reinterpret_cast<unsigned>(other);
                            choice.steps = nextStep;
                            if (static_cast<int>(nextStep) >= 0x14) {
                                ready = true;
                                break;
                            }
                        }
                        if (ready && link != nullptr && Float(choice.limit) > Float(choice.deviation)) {
                            const int taken = At<short>(reinterpret_cast<void*>(choice.cursor), 0);
                            const unsigned deviation = choice.deviation;
                            choice.limit = deviation;
                            const unsigned chosenLinks = ::nfs::world::VolatileRoadNetwork().segments;
                            choice.chosen = static_cast<unsigned>(taken);
                            const unsigned first = At<Half>(LinkAt(chosenLinks, static_cast<unsigned>(taken)), 0);
                            const unsigned chosenNodes = ::nfs::world::VolatileRoadNetwork().nodes;
                            const unsigned originalNode = choice.start;
                            const unsigned mirrorAddress = arguments[2];
                            Byte(mirrorAddress) = static_cast<signed char>(
                                originalNode == reinterpret_cast<unsigned>(NodeAt(chosenNodes, first)));
                        }
                    }
                    const unsigned originalNode = choice.start;
                    const unsigned index = choice.index;
                    const unsigned cursor = choice.cursor;
                    const unsigned fanout = At<unsigned char>(reinterpret_cast<void*>(originalNode), 0x10);
                    choice.index = index + 1u;
                    choice.cursor = cursor + 2u;
                    if (static_cast<int>(index + 1u) >= static_cast<int>(fanout)) break;
                }
            }
            const unsigned short chosen = *reinterpret_cast<const volatile Half*>(&storage->chosen);
            const unsigned current = static_cast<unsigned short>(nav.segmentIndex);
            mirrored = arguments[2];
            if (chosen == current) {
                Byte(mirrored) = static_cast<signed char>(Byte(mirrored) ^ 1);
                Byte(arguments[3]) = 0;
            }
        }
    } else {
        mirrored = arguments[2];
    }

    const int end = Byte(mirrored);
    const int chosen = static_cast<short>(*reinterpret_cast<const volatile Half*>(&storage->chosen));
    const unsigned offset = *reinterpret_cast<const volatile Word*>(&nav.laneOffset);
    const long double carried = self->SnapForSegment(offset, chosen, end);
    const unsigned carriedAddress = arguments[1];
    asm volatile("fldt %[carried]\n\tfstps (%[output])"
        : : [carried] "m"(carried), [output] "r"(carriedAddress) : "memory", "st");
    const unsigned lateChosen = *reinterpret_cast<const volatile Half*>(&storage->chosen);
    return (carriedAddress & 0xffff0000u) | lateChosen;
}

unsigned NFS_THISCALL WRoadNav::ChooseNextSegment(WRoadNav*, const float*, float*,
                                                 signed char*, signed char*) {
    asm volatile(
        "subl $104, %%esp\n\t"
        "movl %%esp, %%eax\n\t"
        "leal 108(%%esp), %%edx\n\t"
        "pushl %%eax\n\t"
        "pushl %%edx\n\t"
        "pushl %%ecx\n\t"
        "call %P[choose]\n\t"
        "leal 116(%%esp), %%esp\n\t"
        "ret $16\n\t"
        : : [choose] "i"(&WRoadNav::ChooseNeighbour));
}
} // namespace nfs::world

NFS_BIND_CODE(0x00774430, nfs::world::WRoadNav::ChooseNextSegment);
NFS_DIAGNOSTIC_CODE(0x00774430, nfs::world::WRoadNav::ChooseNextSegment);

#endif
