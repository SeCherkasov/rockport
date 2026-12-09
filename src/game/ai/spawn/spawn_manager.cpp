#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/world/roads/road_segment_queries.h"
#include "game/ai/original_data/low_rdata.h"
#include "game/world/roads/road_network_publication.h"
#include "core/original_data/shared/objects.h"
#include "game/ai/original_data/objects.h"
#include "game/ai/spawn/spawn_manager.h"
#include "game/ai/spawn/spawn_candidates.h"
#include "core/fill.h"
#include "game/memory/runtime_memory.h"
#include "game/sim/random.h"

namespace nfs::ai {
int NFS_THISCALL GetSegmentNumTrafficLanes_76dd30(void*, const void*);
}
namespace nfs::ai {
namespace {
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }

// Both base vectors share a native coordinate conversion. Loads precede the
// first publication on the active path; fallback words remain interleaved.
template<unsigned component>
unsigned ReadBaseFrame(spawn::OutputArgument& arguments) {
    unsigned rounded[3];
    unsigned reply;
    asm volatile(
        "movb " NFS_ASM_AT(bss_00919650, +0x8, 0x00919658) ",%%al\n\ttestb %%al,%%al\n\tjnz 1f\n\t"
        "movl " NFS_ASM_AT(nfs_math_vector_constants, +0x00, 0x008a2fb4) ",%%ecx\n\tmovl (%%edi),%%eax\n\t"
        "movl %%ecx,(%%eax)\n\tmovl " NFS_ASM_AT(nfs_math_vector_constants, +0x04, 0x008a2fb8) ",%%edx\n\t"
        "movl %%edx,4(%%eax)\n\tmovl " NFS_ASM_AT(nfs_math_vector_constants, +0x08, 0x008a2fbc) ",%%ecx\n\t"
        "movl %%ecx,8(%%eax)\n\tjmp 2f\n\t"
        "1: movl " NFS_ASM_AT(bss_00919650, +0x40, 0x00919690) ",%%eax\n\tflds %c[x](%%eax)\n\t"
        "movl (%%edi),%%edx\n\tflds %c[z](%%eax)\n\tflds %c[y](%%eax)\n\tfchs\n\t"
        "fstps (%%esi)\n\tmovl (%%esi),%%eax\n\tmovl %%eax,(%%edx)\n\t"
        "fstps 4(%%esi)\n\tmovl 4(%%esi),%%ecx\n\tmovl %%ecx,4(%%edx)\n\t"
        "fstps 8(%%esi)\n\tmovl 8(%%esi),%%eax\n\tmovl %%eax,8(%%edx)\n\t2:"
        : "=&a"(reply)
        : "S"(rounded), "D"(&arguments), [x] "i"(component),
          [y] "i"(component + 4), [z] "i"(component + 8)
        : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)");
    return reply;
}

// 419F66..7E: publishing position happens while the segment word is pending.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
int PublishPositionAndCount(spawn::SegmentArguments& arguments,
                            const void* segment, unsigned draw) {
    unsigned anchor{};
    auto* cells = &arguments;
    int count;
    asm volatile(
        "lea %[anchor],%%edx\n\tmovl 8(%%esi),%%ecx\n\tmovl %%eax,(%%esi)\n\t"
        "fildl (%%esi)\n\tpush %%edi\n\tfmuls " NFS_ASM_AT(sharedFixed16Unit, +0x0, 0x00890980) "\n\t"
        "fstps (%%ecx)\n\tmovl " NFS_ASM_AT(nfs_world_road_network_publication, +0x00, 0x009b38b4) ",%%ecx\n\tcall %P[count]"
        : "=a"(count), "+S"(cells), "+D"(segment)
        : "0"(draw), [anchor] "m"(anchor),
          [count] "i"(&GetSegmentNumTrafficLanes_76dd30)
        : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return count;
}

// ECX is prepared before the two lane words even though this accepted leaf
// only reads its two stack arguments. Its full reply supplies the final EAX.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
unsigned ReadLane(const void* segment, unsigned lane) {
    unsigned anchor{};
    unsigned reply;
    asm volatile("lea %[anchor],%%edx\n\tmovl " NFS_ASM_AT(nfs_world_road_network_publication, +0x00, 0x009b38b4) ",%%ecx\n\t"
                 "push %[lane]\n\tpush %%esi\n\tcall %P[entry]"
        : "=a"(reply), "+S"(segment)
        : [lane] "m"(lane), [anchor] "m"(anchor),
          [entry] "i"(&::nfs::world::RoadSegmentQueries::TrafficLaneIndex)
        : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return reply;
}
}

AISpawnManager* AISpawnManager::Initialize(spawn::RangeArguments& arguments) {
    auto* held = this;
    auto* cells = &arguments;
    // The comparison operand is loaded before either field publication;
    // the winning incoming maximum is read again after those publications.
    asm volatile(
        "movl (%%edi),%%eax\n\tflds 4(%%edi)\n\tmovl 4(%%edi),%%ecx\n\t"
        "movl %%eax,4(%%esi)\n\tmovl $" NFS_ASM_AT(spawnManagerBaseTable, +0x0, 0x00890ec0) ",(%%esi)\n\t"
        "movl %%ecx,8(%%esi)\n\tfcomps %[reach]\n\t"
        "fnstsw %%ax\n\ttestb $65,%%ah\n\tjnz 1f\n\tflds 4(%%edi)\n\tjmp 2f\n\t"
        "1: flds %[reach]\n\t2: fstps %[reach]"
        : "+S"(held), "+D"(cells), [reach] "+m"(spawn::CandidateCache::ReachCeiling())
        : : "eax", "ecx", "cc", "memory", "st");
    ::nfs::FillWords(spawn::CandidateCache::Slots(), ~0u, spawn::CandidateCache::capacity);
    return this;
}
void AISpawnManager::Destroy() { table = reinterpret_cast<void*>(NFS_AT(spawnManagerBaseTable)); }
AISpawnManager* AISpawnManager::Delete(unsigned flags) {
    const bool release = (flags & 1u) != 0;
    asm volatile("" : : "r"(release) : "memory");
    Destroy();
    if (release) ::nfs::memory::runtime::Release(this);
    return this;
}
unsigned AISpawnManager::ReadBasePosition(spawn::OutputArgument& arguments) {
    return ReadBaseFrame<0x40>(arguments);
}
unsigned AISpawnManager::ReadBaseForward(spawn::OutputArgument& arguments) {
    return ReadBaseFrame<0x50>(arguments);
}
unsigned AISpawnManager::PickSegmentPoint(spawn::SegmentArguments& arguments) {
    const short number = *arguments.number;
    const unsigned segmentOffset = static_cast<unsigned>(static_cast<int>(number) * 0x16);
    const unsigned segmentBase = ::nfs::world::VolatileRoadNetwork().segments;
    const void* const segment = reinterpret_cast<void*>(segmentBase + segmentOffset);
    const unsigned draw = ::nfs::sim::SimulationRandom::Shared().Next();
    const int count = PublishPositionAndCount(arguments, segment, draw);
    const unsigned divisor = count < 1 ? 1u : static_cast<unsigned>(count);
    auto& counter = Global<volatile unsigned>(NFS_AT(data_0090D978));
    const unsigned previous = counter;
    const unsigned lane = previous % divisor;
    counter = previous + 1u;
    const unsigned reply = ReadLane(segment, lane);
    *arguments.lane = static_cast<unsigned char>(reply);
    return (reply & ~0xffu) | 1u;
}
}
