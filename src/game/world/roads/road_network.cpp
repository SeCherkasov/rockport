#include "game/world/roads/road_network.h"
#include "game/world/roads/road_network_publication.h"
#include "game/world/roads/road_network_header_state.h"

#include "core/hook.h"
#include "game/ai/navigation/wroadsegment.h"
#include "game/world/roads/wroadnav.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

namespace nfs::world {
namespace {
struct __attribute__((packed, may_alias)) SegmentOverrides {
    unsigned short firstNode;
    unsigned short lastNode;
    unsigned char unk_04[6];
    unsigned char routeFlags;
    unsigned char raceFlags;
    unsigned char unk_0c[10];
};
struct __attribute__((packed, may_alias)) ShortcutOverride {
    unsigned char unk_00[4];
    unsigned char shortcut;
    unsigned char unk_05[3];
};
using RawWord = unsigned __attribute__((may_alias));
using RawNode = unsigned short __attribute__((may_alias));
static_assert(sizeof(SegmentOverrides) == 0x16);
static_assert(offsetof(SegmentOverrides, routeFlags) == 0xa);
static_assert(offsetof(SegmentOverrides, raceFlags) == 0xb);
static_assert(sizeof(ShortcutOverride) == 8);

template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
unsigned SegmentCount() { return ReadPublishedRoadNetworkCounts().segments; }
unsigned SegmentTable() { return ::nfs::world::VolatileRoadNetwork().segments; }
volatile SegmentOverrides& Segment(unsigned base, unsigned offset) {
    return *reinterpret_cast<volatile SegmentOverrides*>(base + offset);
}
int Signed(unsigned bits) { return __builtin_bit_cast(int, bits); }
unsigned short PathNode(const unsigned short* path, unsigned index) {
    return *reinterpret_cast<const volatile RawNode*>(
        reinterpret_cast<unsigned>(path) + index * 2u);
}

// The first node is held across the first flag publication; the second node
// is read afterwards. The two route flags intentionally have opposite senses.
void Connect(volatile SegmentOverrides& first, volatile SegmentOverrides& second) {
    const unsigned short head = first.firstNode;
    if (head == second.firstNode || head == second.lastNode)
        first.routeFlags = static_cast<unsigned char>(first.routeFlags & 0xfbu);
    else
        first.routeFlags = static_cast<unsigned char>(first.routeFlags | 4u);
    const unsigned short other = second.firstNode;
    if (other == head || other == first.lastNode)
        second.routeFlags = static_cast<unsigned char>(second.routeFlags | 4u);
    else
        second.routeFlags = static_cast<unsigned char>(second.routeFlags & 0xfbu);
}
} // namespace

const ai::WRoadSegment* RoadNetwork::SegmentAt(int index) {
    // Native lookup uses a signed index and a wrapping 32-bit address sum.
    return reinterpret_cast<const ai::WRoadSegment*>(
        SegmentTable() + static_cast<unsigned>(index) * sizeof(ai::WRoadSegment));
}

void RoadNetwork::ResetRaceSegments() {
    unsigned count = SegmentCount();
    Global<unsigned char>(NFS_AT(bss_009B3829)) = 0;
    if (Signed(count) <= 0) return;
    unsigned index = 0, offset = 0;
    do {
        auto& race = Segment(SegmentTable(), offset);
        race.raceFlags = static_cast<unsigned char>(race.raceFlags & 0x7fu);
        auto& route = Segment(SegmentTable(), offset);
        route.routeFlags = static_cast<unsigned char>(route.routeFlags & 0xfbu);
        count = SegmentCount();
        ++index;
        offset += 0x16u;
    } while (Signed(index) < Signed(count));
}

void NFS_STDCALL RoadNetwork::LinkRaceSegments(int first, int second) {
    const unsigned table = SegmentTable();
    Connect(Segment(table, static_cast<unsigned>(first) * 0x16u),
            Segment(table, static_cast<unsigned>(second) * 0x16u));
}

__attribute__((noipa)) void RoadNetwork::MarkIncomingPath(volatile unsigned* ownerOrCount) {
    auto& incoming = *reinterpret_cast<volatile RawWord*>(ownerOrCount);
    auto* const path = reinterpret_cast<volatile WRoadNav*>(incoming);
    if (path->navigationMode != 3) return;
    const unsigned count = static_cast<unsigned>(path->field_2e0);
    // 76525B replaces the actual owner argument with the loop's mutable bound.
    incoming = count;
    if (Signed(count) <= 0) return;
    const unsigned lastPair = count - 1u;
    unsigned index = 0;
    do {
        const unsigned short* const markedPath = path->pathSegments;
        const unsigned key = PathNode(markedPath, index);
        auto& segment = Segment(SegmentTable(), key * 0x16u);
        segment.raceFlags = static_cast<unsigned char>(segment.raceFlags | 0x80u);
        if (Signed(index) < Signed(lastPair)) {
            const unsigned short* const joinedPath = path->pathSegments;
            const unsigned table = SegmentTable();
            const unsigned first = PathNode(joinedPath, index);
            const unsigned second = PathNode(joinedPath, index + 1u);
            Connect(Segment(table, first * 0x16u), Segment(table, second * 0x16u));
        }
        const unsigned freshCount = incoming;
        ++index;
        if (Signed(index) >= Signed(freshCount)) break;
    } while (true);
}

// ECX is unused by the native entry. Borrow the original first stack word:
// writes through segment/path aliases can change the published loop bound.
__attribute__((naked, noipa)) void NFS_STDCALL RoadNetwork::MarkRacePath(
    [[maybe_unused]] WRoadNav* path) {
    asm volatile(
        "leal 4(%%esp),%%eax\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[mark]\n\t"
        "addl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\t"
        "ret $4"
        : : [mark] "i" (&RoadNetwork::MarkIncomingPath) : "eax", "ecx", "edx", "memory", "cc");
}

void RoadNetwork::ResetShortcuts() {
    unsigned count = SegmentCount();
    if (count != 0) {
        unsigned index = 0, offset = 0;
        do {
            auto& segment = Segment(SegmentTable(), offset);
            segment.routeFlags = static_cast<unsigned char>(segment.routeFlags & 0x7fu);
            count = SegmentCount();
            ++index;
            offset += 0x16u;
        } while (index < count);
    }
    count = ReadPublishedRoadNetworkCounts().roads;
    if (count == 0) return;
    unsigned index = 0;
    do {
        const unsigned table = ::nfs::world::VolatileRoadNetwork().roads;
        auto& shortcut = *reinterpret_cast<volatile ShortcutOverride*>(table + index * 8u);
        shortcut.shortcut = 0xff;
        count = ReadPublishedRoadNetworkCounts().roads;
        ++index;
    } while (index < count);
}

unsigned RoadNetwork::ResetBarriers() {
    unsigned count = SegmentCount();
    if (count == 0) return 0;
    unsigned index = 0, offset = 0;
    do {
        auto& segment = Segment(SegmentTable(), offset);
        segment.raceFlags = static_cast<unsigned char>(segment.raceFlags & 0xcfu);
        count = SegmentCount();
        ++index;
        offset += 0x16u;
    } while (index < count);
    return count;
}
} // namespace nfs::world

NFS_BIND_CODE(0x007651a0, nfs::world::RoadNetwork::ResetRaceSegments);
NFS_DIAGNOSTIC_CODE(0x007651a0, nfs::world::RoadNetwork::ResetRaceSegments);
NFS_BIND_CODE(0x007651f0, nfs::world::RoadNetwork::LinkRaceSegments);
NFS_DIAGNOSTIC_CODE(0x007651f0, nfs::world::RoadNetwork::LinkRaceSegments);
NFS_BIND_CODE(0x00765240, nfs::world::RoadNetwork::MarkRacePath);
NFS_DIAGNOSTIC_CODE(0x00765240, nfs::world::RoadNetwork::MarkRacePath);
NFS_BIND_CODE(0x007652f0, nfs::world::RoadNetwork::ResetShortcuts);
NFS_DIAGNOSTIC_CODE(0x007652f0, nfs::world::RoadNetwork::ResetShortcuts);
NFS_BIND_CODE(0x007653b0, nfs::world::RoadNetwork::ResetBarriers);
NFS_DIAGNOSTIC_CODE(0x007653b0, nfs::world::RoadNetwork::ResetBarriers);
