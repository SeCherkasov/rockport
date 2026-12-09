#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/ai/navigation/wroadsegment.h"
#include "game/world/roads/road_network_publication.h"
#include "game/ai/pursuit/herd_formation.h"
#include "game/world/roads/wroadnav.h"
#include "game/world/roads/road_lane_profile.h"
#include "platform/runtime_cleanup.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include <cstdint>

namespace nfs::math { long double UMath_Normalize(float*); }
namespace nfs::stl { void* NFS_THISCALL SortedFindValue8(void*, unsigned); }
namespace nfs::world {
float* NFS_STDCALL Forward_773fb0(int, float*);
}

namespace nfs::ai {
namespace {
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }

// Borrowed interfaces, not complete object layouts.
struct Leader {
    unsigned char unk_00[0x10];
    float position[3];
    void* interfaceOwner;
    unsigned heading[3];
};
struct RegistryOwner { void* table; void* registry; };
using LeaderQuery = Leader* NFS_THISCALL(void*);
using ReadyQuery = int NFS_THISCALL(void*);
struct PursuitTable { void* unk_00[2]; LeaderQuery* leader; };
struct ReadyTable { void* unk_00[18]; ReadyQuery* ready; };
template<class Table> const Table& TableOf(void* object) {
    return **reinterpret_cast<const Table* const*>(object);
}
static_assert(offsetof(Leader, position) == 0x10);
static_assert(offsetof(Leader, interfaceOwner) == 0x1c);
static_assert(offsetof(Leader, heading) == 0x20);
static_assert(offsetof(PursuitTable, leader) == 8);
static_assert(offsetof(ReadyTable, ready) == 0x48);

Leader* FindReadyLeader(void* pursuit) {
    Leader* const leader = TableOf<PursuitTable>(pursuit).leader(pursuit);
    if (leader == nullptr || leader->interfaceOwner == nullptr) return nullptr;
    void* const registry = static_cast<RegistryOwner*>(leader->interfaceOwner)->registry;
    void* const ready = stl::SortedFindValue8(registry, CodeAddress(0x00403700u));
    if (ready == nullptr || TableOf<ReadyTable>(ready).ready(ready) == 0) return nullptr;
    return leader;
}
unsigned LaneKind(const world::RoadLaneProfile& profile, unsigned lane) {
    const auto address = reinterpret_cast<std::uintptr_t>(&profile) + 4u + lane * 4u;
    return *reinterpret_cast<const volatile unsigned*>(address) & 0xfu;
}
unsigned RawWord(const void* source, unsigned offset) {
    unsigned result;
    __builtin_memcpy(&result, static_cast<const unsigned char*>(source) + offset, 4);
    return result;
}
void CopyWords(void* destination, const void* source) {
    // Raw moves preserve NaN payloads until the native arithmetic begins.
    StoreWord(destination, 0, RawWord(source, 0));
    StoreWord(destination, 4, RawWord(source, 4));
    StoreWord(destination, 8, RawWord(source, 8));
}
}

struct HerdFormation::RoadSpread {
    HerdFormation* formation;
    Leader* leader;
    world::WRoadNav navigator;
    bool volatile cleanupArmed;
    unsigned heading[3];
    unsigned roadPoint[3];
    float forward[3];
    struct Projection {
        unsigned forwardY;
        unsigned forwardZ;
        float negativeX;
        float side;
    } projection;
    world::RoadLaneProfile* profile;
    volatile float widest;
};

void HerdFormation::UpdateRoadSpread(void* pursuit) {
    Leader* const leader = FindReadyLeader(pursuit);
    if (leader == nullptr) return;
    RoadSpread spread;
    spread.formation = this;
    spread.leader = leader;
    spread.cleanupArmed = false;
    spread.navigator.Initialize();
    platform::RunWithRuntimeCleanup(RunRoadSpread, ReleaseRoadSpread, &spread);
}

void HerdFormation::RunRoadSpread(void* payload) {
    auto& spread = *static_cast<RoadSpread*>(payload);
    CopyWords(spread.heading, spread.leader->heading);
    // The constructor completed before the native state0 credit. InitAtPoint
    // and all later callbacks own that one navigator cleanup credit.
    spread.cleanupArmed = true;
    ::nfs::world::WRoadNav::InitializeAtPoint(&spread.navigator,
        reinterpret_cast<unsigned>(spread.leader->position),
        reinterpret_cast<unsigned>(spread.heading), 1, 0);
    ProjectLeader(spread);
    auto& nav = spread.navigator;
    const auto segmentAddress = reinterpret_cast<std::uintptr_t>(
        reinterpret_cast<void*>(::nfs::world::PublishedRoadNetwork().segments)) +
        static_cast<unsigned>(static_cast<int>(nav.segmentIndex)) * 0x16u;
    // Accepted 765410 is stdcall(segment, side); its incoming ECX is unused.
    spread.profile = WRoadSegment::ProfileForEnd(
        reinterpret_cast<const WRoadSegment*>(segmentAddress),
        static_cast<unsigned>(static_cast<int>(static_cast<signed char>(nav.segmentEnd))));
    if (spread.profile != nullptr && spread.profile->count != 0) {
        SelectRoadEdge(spread);
        spread.formation->PublishRoadSpread(spread);
    }
    ReleaseRoadSpread(&spread);
}

void HerdFormation::ReleaseRoadSpread(void* payload) {
    auto& spread = *static_cast<RoadSpread*>(payload);
    if (spread.cleanupArmed) {
        // Disarm before the destructor, including the normal callback path.
        spread.cleanupArmed = false;
        spread.navigator.Destroy();
    }
}

void HerdFormation::ProjectLeader(RoadSpread& spread) {
    auto& nav = spread.navigator;
    CopyWords(spread.roadPoint, nav.position);
    CopyWords(spread.forward, &nav.field_bc);
    math::UMath_Normalize(spread.forward);
    auto& projection = spread.projection;
    const float* const forward = spread.forward;
    const float* const place = spread.leader->position;
    const unsigned* const point = spread.roadPoint;
    // Preserve the rounded negative X and the retained coordinate stack.
    asm volatile(
        "flds 0(%[forward])\n\t"
        "movl 8(%[forward]), %%eax\n\t"
        "movl 4(%[forward]), %%edx\n\t"
        "movl %%eax, 4(%[work])\n\t"
        "movl %%edx, 0(%[work])\n\t"
        "fchs\n\t"
        "fstps 8(%[work])\n\t"
        "flds 0(%[place])\n\t"
        "fsubs 0(%[corner])\n\t"
        "flds 4(%[place])\n\t"
        "fsubs 4(%[corner])\n\t"
        "flds 8(%[place])\n\t"
        "fsubs 8(%[corner])\n\t"
        "flds 8(%[work])\n\t"
        "fmul %%st(1), %%st\n\t"
        "flds 0(%[work])\n\t"
        "fmul %%st(3), %%st\n\t"
        "faddp %%st, %%st(1)\n\t"
        "fxch %%st(3)\n\t"
        "fmuls 4(%[work])\n\t"
        "faddp %%st, %%st(3)\n\t"
        "fxch %%st(2)\n\t"
        "fstps 12(%[work])\n\t"
        "fstp %%st(1)\n\t"
        "fstp %%st(0)"
        :
        : [forward] "r"(forward), [place] "r"(place),
          [corner] "r"(point), [work] "r"(&projection)
        : "eax", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)");

}

void HerdFormation::SelectRoadEdge(RoadSpread& spread) {
    float along[3];
    world::Forward_773fb0(spread.navigator.segmentIndex, along);
    const unsigned* const heading = spread.heading;
    unsigned char reversed;
    asm volatile(
        "flds 8(%[heading])\n\t"
        "fmuls 8(%[along])\n\t"
        "flds 4(%[heading])\n\t"
        "fmuls 4(%[along])\n\t"
        "faddp %%st, %%st(1)\n\t"
        "flds 0(%[heading])\n\t"
        "fmuls 0(%[along])\n\t"
        "faddp %%st, %%st(1)\n\t"
        "fcomps " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\t"
        "fnstsw %%ax\n\t"
        "testb $5, %%ah"
        : "=@ccnp"(reversed)
        : [heading] "r"(heading), [along] "r"(along)
        : "eax", "cc", "memory", "st", "st(1)");

    const int count = world::RoadLaneProfile::LaneSpan(spread.profile, 1, reversed);
    volatile float& widest = spread.widest;
    widest = 0.0f;
    for (int lane = 0; lane < count; ++lane) {
        const unsigned slot = reversed != 0
            ? spread.profile->count - static_cast<unsigned>(lane) - 1u
            : static_cast<unsigned>(lane);
        if (LaneKind(*spread.profile, slot) != 1) continue;
        const long double offset = world::RoadLaneProfile::LaneOffset(
            spread.profile, static_cast<unsigned>(lane), reversed);
        // The old DWORD is compared with the wide provider result; unordered
        // selects the provider result. Round only the chosen lane edge.
        asm volatile(
            "flds %[widest]\n\t"
            "fcomp %%st(1)\n\t"
            "fnstsw %%ax\n\t"
            "testb $0x41, %%ah\n\t"
            "jne 1f\n\t"
            "fstp %%st(0)\n\t"
            "flds %[widest]\n"
            "1: fstps %[widest]"
            : [widest] "+m"(widest) : "t"(offset)
            : "eax", "cc", "memory", "st", "st(1)");
    }
}

void HerdFormation::PublishRoadSpread(const RoadSpread& work) {
    const float& side = work.projection.side;
    const volatile float& widest = work.widest;
    float spread;
    auto* const herd_formation = this;
    // Keep the selected wide value live across every FST32 and fresh last read.
    asm volatile(
        "flds %[side]\n\t"
        "fsubs %[widest]\n\t"
        "fadds " NFS_ASM_AT(earlySharedFloatTwo, +0x0, 0x00890d3c) "\n\t"
        "fstps %[spread]\n\t"
        "flds " NFS_ASM_AT(rdata_00890604, +0x0, 0x00890604) "\n\t"
        "fcomps %[spread]\n\t"
        "fnstsw %%ax\n\t"
        "testb $5, %%ah\n\t"
        "jp 1f\n\t"
        "flds " NFS_ASM_AT(rdata_00890604, +0x0, 0x00890604) "\n\t"
        "jmp 2f\n"
        "1: flds %[spread]\n\t"
        "flds " NFS_ASM_AT(sharedUnitAndBaseInterface, +0x0, 0x0089096c) "\n\t"
        "fcomps %[spread]\n\t"
        "fnstsw %%ax\n\t"
        "testb $0x41, %%ah\n\t"
        "jne 2f\n\t"
        "fstp %%st(0)\n\t"
        "flds " NFS_ASM_AT(sharedUnitAndBaseInterface, +0x0, 0x0089096c) "\n"
        "2: movl 20(%[self]), %%eax\n\t"
        "cmpl 24(%[self]), %%eax\n\t"
        "je 4f\n\t"
        "fchs\n"
        "3: fsts (%%eax)\n\t"
        "movl 24(%[self]), %%edx\n\t"
        "addl $32, %%eax\n\t"
        "cmpl %%edx, %%eax\n\t"
        "jne 3b\n"
        "4: fstp %%st(0)"
        : [spread] "=&m"(spread)
        : [side] "m"(side), [widest] "m"(widest),
          [self] "r"(herd_formation)
        : "eax", "edx", "cc", "memory", "st", "st(1)");
}

void NFS_THISCALL UpdateHerdRoadSpread_42b130(void* self, unsigned, void* pursuit) {
    static_cast<HerdFormation*>(self)->UpdateRoadSpread(pursuit);
}
}  // namespace nfs::ai

NFS_BIND_CODE(0x0042b130, nfs::ai::UpdateHerdRoadSpread_42b130);
NFS_DIAGNOSTIC_CODE(0x0042b130, nfs::ai::UpdateHerdRoadSpread_42b130);
