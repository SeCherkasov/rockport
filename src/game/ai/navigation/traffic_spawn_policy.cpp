#include "game/race/status/race_publication.h"
#include "game/ai/navigation/traffic_population_internal.h"
#include "game/world/roads/road_network_publication.h"
#include "core/original_data/shared/objects.h"
#include "game/race/status/race_status.h"
#include "game/world/roads/wroadnav.h"

#include "core/hook.h"

namespace nfs::attrib {
bool NFS_THISCALL ReadFlag_5faf10(void* parameters);
}

namespace nfs::ai {
namespace {
// The segment's flags word is the only part of this record used by this
// policy; the native table has a 22-byte stride.
struct __attribute__((may_alias)) SpawnSegmentPrefix {
    unsigned char unk_0[0xa];
    volatile unsigned short flags;
};
static_assert(offsetof(SpawnSegmentPrefix, flags) == 0xa);

unsigned WithPermission(unsigned reply, unsigned permission) {
    return (reply & 0xffffff00u) | permission;
}

unsigned ReadFinishLineReply(void* parameters, unsigned reply) {
    // Existing bool provider is unchanged. Capture its physical EAX rather
    // than widening its AL result and discarding the native upper bytes.
    asm volatile("call %P[read]"
        : "+a"(reply), "+c"(parameters)
        : [read] "i"(&attrib::ReadFlag_5faf10)
        : "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)",
          "st(4)", "st(5)", "st(6)", "st(7)");
    return reply;
}
} // namespace

struct __attribute__((may_alias)) AITrafficManager::SpawnPolicyArguments {
    world::WRoadNav* volatile navigation;
};
static_assert(sizeof(void*) == 4);

unsigned AITrafficManager::ReadSpawnPolicyArgument(
    const SpawnPolicyArguments* arguments) {
    using namespace traffic_population;
    unsigned reply = Raw(::nfs::race::PublishedRaceStatus::Address());
    if (reply == 0u) return WithPermission(reply, 1u);
    const auto* const raceState = reinterpret_cast<const volatile race::RaceStatus*>(reply);
    if (raceState->racePhase != 1u) return WithPermission(reply, 1u);
    void* const parameters = raceState->parameters;
    if (parameters == nullptr) return WithPermission(reply, 1u);
    reply = ReadFinishLineReply(parameters, reply);
    if ((reply & 0xffu) == 0u) return WithPermission(reply, 1u);

    // Read actualS4 after the provider, which can retain/mutate caller cells.
    const volatile world::WRoadNav* const navigation = arguments->navigation;
    const int segmentIndex = navigation->segmentIndex;
    const unsigned firstSegment = ::nfs::world::VolatileRoadNetwork().segments;
    reply = firstSegment + static_cast<unsigned>(segmentIndex) * 0x16u;
    if (reply == 0u) return WithPermission(reply, 0u);
    const auto* const segment = reinterpret_cast<const SpawnSegmentPrefix*>(reply);
    return WithPermission(reply, (segment->flags >> 15u) & 1u);
}

unsigned AITrafficManager::MayUseSpawnPoint(world::WRoadNav* navigation) {
    const SpawnPolicyArguments arguments{navigation};
    return ReadSpawnPolicyArgument(&arguments);
}

unsigned NFS_STDCALL AITrafficManager::MayUseSpawnPointEntry(world::WRoadNav*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "add $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret $4"
        : : [body] "i"(&AITrafficManager::ReadSpawnPolicyArgument) : "memory");
}
} // namespace nfs::ai

NFS_BIND_CODE(0x00404f20, nfs::ai::AITrafficManager::MayUseSpawnPointEntry);
NFS_DIAGNOSTIC_CODE(0x00404f20, nfs::ai::AITrafficManager::MayUseSpawnPointEntry);
