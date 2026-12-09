#include "game/world/triggers/world_publication.h"
#include "game/world/roads/road_network_loader.h"
#include "game/world/roads/road_network_header_state.h"
#include "game/world/roads/road_network_publication.h"

#include "core/hook.h"
#include "core/original.h"
#include "game/attrib/collections/ugroup.h"
#include "game/memory/pools/fast_memory.h"
#include "game/world/roads/road_barrier_resolution.h"
#include "game/world/roads/road_network.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

namespace nfs::attrib {
// Accepted unit-relative payload boundary; RN table records use byte offsets.
void* NFS_THISCALL Resolve_5c8140(void* self);
}

namespace nfs::world {
namespace detail {
constinit RoadNetworkHeaderState publishedRoadNetworkHeader{};
constinit RoadNetworkPublication roadNetworkPublication{};
}

namespace {
using RawWord = unsigned __attribute__((may_alias));
using RawHalf = unsigned short __attribute__((may_alias));
struct __attribute__((may_alias)) NetworkHeader {
    RawHalf auxiliaryCount;
    RawHalf nodeCount;
    RawHalf segmentCount;
    RawHalf profileCount;
    RawHalf roadCount;
};
static_assert(sizeof(NetworkHeader) == 10);
static_assert(offsetof(NetworkHeader, roadCount) == 8);

template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
unsigned Word(const void* object, unsigned offset) {
    return *reinterpret_cast<const volatile RawWord*>(
        reinterpret_cast<unsigned>(object) + offset);
}
unsigned char Byte(const void* object, unsigned offset) {
    return *reinterpret_cast<const volatile unsigned char*>(
        reinterpret_cast<unsigned>(object) + offset);
}
unsigned PayloadBytes(const void* record) {
    const unsigned char flags = Byte(record, 4);
    unsigned payload = Word(record, 0xc);
    if ((flags & 2u) != 0) payload += reinterpret_cast<unsigned>(record);
    return payload;
}
unsigned GroupPayload(attrib::UGroup* group) {
    return reinterpret_cast<unsigned>(attrib::Resolve_5c8140(group));
}
unsigned FirstEnd(attrib::UGroup* group) {
    const unsigned base = GroupPayload(group);
    return base + ((Word(group, 4) >> 5) << 4);
}
unsigned SecondEnd(attrib::UGroup* group) {
    const unsigned base = GroupPayload(group);
    const unsigned first = Word(group, 4) >> 5;
    const unsigned second = Word(group, 8);
    return base + ((first + second) << 4);
}
attrib::UGroup* CurrentBundle() {
    const unsigned loader = Global<RawWord>(NFS_AT(publishedWorldState));
    return reinterpret_cast<attrib::UGroup*>(Word(reinterpret_cast<void*>(loader), 0x14));
}
} // namespace

void RoadNetworkLoader::ClearPublishedSizes() {
    volatile auto& counts = PublishedRoadNetworkCounts();
    volatile auto& sizes = PublishedRoadNetworkSizes();
    Global<unsigned char>(NFS_AT(bss_009B3828)) = 0;
    Global<unsigned char>(NFS_AT(bss_009B3829)) = 0;
    counts.spawnCandidateScanEnabled = 1;
    counts.roads = 0;
    counts.profiles = 0;
    counts.segments = 0;
    counts.nodes = 0;
    sizes.total = 0;
    sizes.profiles = 0;
    sizes.segments = 0;
    sizes.auxiliary = 0;
    sizes.nodes = 0;
    sizes.roads = 0;
}

bool RoadNetworkLoader::PublishHeader(const void* payload) {
    volatile auto& counts = PublishedRoadNetworkCounts();
    volatile auto& sizes = PublishedRoadNetworkSizes();
    const auto& header = *static_cast<const volatile NetworkHeader*>(payload);
    // Reads remain interleaved with their publications: the source may alias
    // the network globals. Only the node count is held for the final branch.
    const unsigned auxiliary = header.auxiliaryCount;
    counts.auxiliary = auxiliary;
    const unsigned nodes = header.nodeCount;
    counts.nodes = nodes;
    const unsigned segments = header.segmentCount;
    counts.segments = segments;
    const unsigned profiles = header.profileCount;
    counts.profiles = profiles;
    const unsigned roads = header.roadCount;
    counts.roads = roads;
    const unsigned profileBytes = profiles << 6;
    const unsigned roadBytes = roads << 3;
    sizes.profiles = profileBytes;
    sizes.roads = roadBytes;
    const unsigned nodeBytes = nodes << 5;
    sizes.nodes = nodeBytes;
    const unsigned auxiliaryBytes = auxiliary << 6;
    const unsigned segmentBytes = segments * 0x16u;
    const unsigned total = profileBytes + segmentBytes + auxiliaryBytes + nodeBytes +
        sizes.roads;
    sizes.auxiliary = auxiliaryBytes;
    sizes.segments = segmentBytes;
    sizes.total = total;
    return nodes != 0;
}

void RoadNetworkLoader::PublishTable(attrib::UGroup* group, unsigned tag,
                                    volatile unsigned& destination) {
    const auto* const record = group->LocateSecond(tag);
    // Native resolves even an end record's payload before comparing the end.
    const unsigned payload = PayloadBytes(record);
    const unsigned end = SecondEnd(group);
    if (reinterpret_cast<unsigned>(record) != end)
        destination = payload;
}

void RoadNetworkLoader::FinishRoadOverrides() {
    RoadBarrierResolution::Resolve(
        reinterpret_cast<void*>(::nfs::world::VolatileRoadNetwork().bookkeeping));
    RoadNetwork::ResolveShortcuts();
    RoadNetwork::ResetRaceSegments();
}

void RoadNetworkLoader::Shutdown() {
    void* const bookkeeping = reinterpret_cast<void*>(
        ::nfs::world::VolatileRoadNetwork().bookkeeping);
    if (bookkeeping == nullptr) return;
    // Do not clear the published slot until the accepted Free returns.
    memory::FastMem::Global().Free(bookkeeping, 1, nullptr);
    ::nfs::world::VolatileRoadNetwork().bookkeeping = 0;
}

void RoadNetworkLoader::Initialize() {
    if (::nfs::world::VolatileRoadNetwork().bookkeeping != 0) return;
    void* const bookkeeping = memory::FastMem::Global().Allocate(1, nullptr);
    ::nfs::world::VolatileRoadNetwork().bookkeeping = reinterpret_cast<unsigned>(bookkeeping);
    // Native holds the loader before resetting the published sizes, then reads
    // its bundle afterwards. LocateFirst can replace that loader/bundle.
    const unsigned loader = Global<RawWord>(NFS_AT(publishedWorldState));
    ClearPublishedSizes();
    auto* const bundle = reinterpret_cast<attrib::UGroup*>(
        Word(reinterpret_cast<void*>(loader), 0x14));
    if (bundle != nullptr) {
        auto* const group = reinterpret_cast<attrib::UGroup*>(bundle->LocateFirst(0x524e6770u));
        auto* const freshBundle = CurrentBundle();
        if (reinterpret_cast<unsigned>(group) != FirstEnd(freshBundle)) {
            const auto* const header = group->LocateSecond(0x524e6864u);
            if (!PublishHeader(reinterpret_cast<void*>(PayloadBytes(header)))) {
                // A present header with zero nodes skips all trailing stages.
                Global<unsigned char>(NFS_AT(bss_009B3828)) = 0;
                return;
            }
            PublishTable(group, 0x524e7066u, VolatileRoadNetwork().profiles);
            PublishTable(group, 0x524e6e64u, VolatileRoadNetwork().nodes);
            PublishTable(group, 0x524e7367u, VolatileRoadNetwork().segments);
            PublishTable(group, 0x524e7264u, VolatileRoadNetwork().roads);
            Global<unsigned char>(NFS_AT(bss_009B3828)) = 1;
        }
    }
    FinishRoadOverrides();
}
} // namespace nfs::world

NFS_BIND_CODE(0x00789980, nfs::world::RoadNetworkLoader::Initialize);
NFS_DIAGNOSTIC_CODE(0x00789980, nfs::world::RoadNetworkLoader::Initialize);

NFS_BIND_CODE(0x0076d770, nfs::world::RoadNetworkLoader::Shutdown);
NFS_DIAGNOSTIC_CODE(0x0076d770, nfs::world::RoadNetworkLoader::Shutdown);
