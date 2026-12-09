#include "game/race/status/race_publication.h"
#include "game/world/roads/road_network.h"
#include "game/world/roads/road_network_publication.h"
#include "game/world/roads/road_network_header_state.h"

#include "core/hook.h"
#include "game/race/parameters/race_parameters.h"
#include "game/world/roads/wroadnav.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

namespace nfs::world {
namespace {
using RawWord = unsigned __attribute__((may_alias));
using RawIndex = short __attribute__((may_alias));

template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
unsigned Word(unsigned address) {
    return *reinterpret_cast<const volatile RawWord*>(address);
}
short RoadIndex(unsigned segment) {
    return *reinterpret_cast<const volatile RawIndex*>(segment + 6u);
}
unsigned char Byte(unsigned address) {
    return *reinterpret_cast<const volatile unsigned char*>(address);
}
volatile unsigned char& MutableByte(unsigned address) {
    return *reinterpret_cast<volatile unsigned char*>(address);
}
} // namespace

struct RoadNetwork::ShortcutResolution {
    WRoadNav* navigator;
    const race::RaceParameters* race;
    volatile bool armed;
};

void RoadNetwork::ReleaseShortcutNavigator(void* payload) {
    auto& resolution = *static_cast<ShortcutResolution*>(payload);
    if (!resolution.armed) return;
    // Native removes its sole credit before calling the navigator destructor.
    resolution.armed = false;
    resolution.navigator->Destroy();
}

void RoadNetwork::MarkShortcutSegments() {
    unsigned count = ReadPublishedRoadNetworkCounts().segments;
    if (count == 0) return;
    unsigned table = ::nfs::world::VolatileRoadNetwork().segments;
    unsigned index = 0, offset = 0;
    do {
        const int road = RoadIndex(table + offset);
        if (road != -1) {
            const unsigned roads = ::nfs::world::VolatileRoadNetwork().roads;
            if (Byte(roads + static_cast<unsigned>(road) * 8u + 4u) != 0xffu) {
                const unsigned flagAddress = table + offset + 0xau;
                MutableByte(flagAddress) = static_cast<unsigned char>(
                    Byte(flagAddress) | 0x80u);
                // The native holds the table on the unmarked branch and
                // reacquires it only after publishing this flag (78898F).
                table = ::nfs::world::VolatileRoadNetwork().segments;
            }
        }
        count = ReadPublishedRoadNetworkCounts().segments;
        ++index;
        offset += 0x16u;
    } while (index < count);
}

void RoadNetwork::ResolveShortcutRoads(void* payload) {
    auto& resolution = *static_cast<ShortcutResolution*>(payload);
    auto& navigator = *static_cast<volatile WRoadNav*>(resolution.navigator);
    navigator.field_54 = 1;
    navigator.navigationMode = 2;
    const int count = __builtin_bit_cast(int,
        resolution.race->Count<0x7b6d296eu>());
    for (int index = 0; index < count; ++index) {
        const unsigned shortcut = reinterpret_cast<unsigned>(
            resolution.race->Shortcut(index));
        if (shortcut == 0) continue;
        // Point and heading are held across placement. The 1.0 argument is
        // transported as its original word, with no FP conversion in this owner.
        WRoadNav::InitializeAtPoint(resolution.navigator, shortcut + 0x28u,
                                    shortcut + 0x34u, 1u, 0x3f800000u);
        if (navigator.field_50 == 0) continue;
        const int segment = navigator.segmentIndex;
        const unsigned segments = ::nfs::world::VolatileRoadNetwork().segments;
        const int road = RoadIndex(segments + static_cast<unsigned>(segment) * 0x16u);
        const unsigned roads = ::nfs::world::VolatileRoadNetwork().roads;
        MutableByte(roads + static_cast<unsigned>(road) * 8u + 4u) =
            static_cast<unsigned char>(index);
    }
    MarkShortcutSegments();
}

void RoadNetwork::ResolveShortcuts() {
    ResetShortcuts();
    const unsigned manager = Global<RawWord>(::nfs::race::PublishedRaceStatus::Address());
    if (manager == 0) return;
    const auto* const race = reinterpret_cast<const ::nfs::race::RaceParameters*>(
        Word(manager + 0x1968u));
    if (race == nullptr) return;
    WRoadNav navigator;
    navigator.Initialize();
    ShortcutResolution resolution{&navigator, race, true};
    platform::RunWithRuntimeCleanup(ResolveShortcutRoads,
                                    ReleaseShortcutNavigator, &resolution);
}

unsigned char NFS_STDCALL RoadNetwork::SegmentShortcutNumber(const void* segment) {
    const unsigned address = reinterpret_cast<unsigned>(segment);
    if ((Byte(address + 0xau) & 0x80u) == 0) return 0xffu;
    const int road = RoadIndex(address);
    if (road == -1) return 0xffu;
    const unsigned roads = ::nfs::world::VolatileRoadNetwork().roads;
    return Byte(roads + static_cast<unsigned>(road) * 8u + 4u);
}
} // namespace nfs::world

NFS_BIND_CODE(0x00788890, nfs::world::RoadNetwork::ResolveShortcuts);
NFS_DIAGNOSTIC_CODE(0x00788890, nfs::world::RoadNetwork::ResolveShortcuts);
NFS_BIND_CODE(0x007661a0, nfs::world::RoadNetwork::SegmentShortcutNumber);
NFS_DIAGNOSTIC_CODE(0x007661a0, nfs::world::RoadNetwork::SegmentShortcutNumber);
