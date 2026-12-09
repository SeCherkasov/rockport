#include "game/sim/object_index_storage.h"
#include "game/ai/navigation/aitrafficmanager.h"

#include "core/hook.h"
#include "game/attrib/instances/attrib.h"
#include "core/original_data/shared/objects.h"

namespace nfs::ai {
namespace {
using Word __attribute__((may_alias)) = unsigned;
volatile Word& TrafficWord(unsigned address) {
    return *reinterpret_cast<volatile Word*>(address);
}
using PatternValueCount = unsigned NFS_THISCALL(attrib::CollectionHandle*);

// A borrowed Vehicles attribute entry. Keep the entry across the tally callback,
// while reading its ceiling, rate and eventual key at their native stages.
struct TrafficCandidate {
    unsigned address;
    unsigned ShareAddress() const { return address + 0xcu; }
    unsigned Key() const { return TrafficWord(address + 4u); }
    unsigned Ceiling() const { return TrafficWord(address + 0x10u); }
    unsigned Rate() const { return TrafficWord(address + 0x14u); }
};

bool TrafficValueGreater(unsigned left, unsigned right) {
    unsigned short status;
    __asm__ volatile("flds %1\n\tfcomps %2\n\tfnstsw %%ax"
                     : "=a"(status)
                     : "m"(TrafficWord(left)), "m"(TrafficWord(right))
                     : "st", "memory");
    return (status & 0x4100u) == 0u;
}

// The native tally receives an explicit hidden output and a three-word value.
// Only the filter's low BYTE is written; preserve the other physical bytes.
__attribute__((naked, noipa)) void TallyTrafficPopulationPacket(
        unsigned, void*, void*, volatile unsigned*, volatile unsigned*) {
    __asm__ volatile(
        "subl $24,%%esp\n\t"
        "movl 28(%%esp),%%eax\n\tmovl %%eax,12(%%esp)\n\t"
        "movl 40(%%esp),%%eax\n\tmovb $1,(%%eax)\n\tmovl (%%eax),%%eax\n\t"
        "movl %%eax,16(%%esp)\n\t"
        "movl 36(%%esp),%%eax\n\tmovl %%eax,8(%%esp)\n\t"
        "movl $0,20(%%esp)\n\t"
        "movl 32(%%esp),%%eax\n\tmovl %%eax,4(%%esp)\n\t"
        "movl 44(%%esp),%%eax\n\tmovl %%eax,(%%esp)\n\t"
        "call %P0\n\t"  // AITrafficManager::CountTrafficPopulation
        "addl $24,%%esp\n\tret"
        : : "i"(&AITrafficManager::CountTrafficPopulation) : "memory");
}
}  // namespace

unsigned AITrafficManager::NextSpawn(AITrafficManager*) {
    // Native scratch: filter S-20; tally result S-12..S-4. No C++ indeterminate
    // scalar is materialized, and the output/filter address relation is kept.
    __asm__ volatile("subl $0x24,%%esp\n\tleal 0x18(%%esp),%%eax\n\t"
                     "leal 0x10(%%esp),%%edx\n\tpushl %%eax\n\tpushl %%edx\n\t"
                     "pushl %%ecx\n\tcall %P0\n\taddl $0x30,%%esp\n\tret"
                     : : "i"(&AITrafficManager::NextSpawnArguments) : "memory");
}

unsigned AITrafficManager::NextSpawnArguments(
        AITrafficManager* self, volatile unsigned* filterCell,
        volatile unsigned* populationResult) {
    return self->SelectTrafficSpawn(filterCell, populationResult);
}

unsigned AITrafficManager::SelectTrafficSpawn(
        volatile unsigned* filterCell, volatile unsigned* populationResult) {
    const unsigned count = CodeAt<PatternValueCount>(0x00403b70u)(TrafficPatternHandle());
    if (count == 0u) return 0u;
    const unsigned limit = count > 10u ? 10u : count;
    const unsigned owner = reinterpret_cast<unsigned>(this);
    unsigned chosen = 0u;
    for (unsigned turn = 0u; turn < limit; ++turn) {
        if (chosen != 0u) break;
        const unsigned index = TrafficWord(owner + 0x60u) % limit;
        TrafficWord(owner + 0x60u) = index;
        void* entry = attrib::GetValuePtr(TrafficPatternHandle(), 0x94e3c795u, index);
        if (entry == nullptr) entry = attrib::DefaultValuePtr(0x18u);
        const TrafficCandidate candidate{reinterpret_cast<unsigned>(entry)};
        const unsigned slot = TrafficWord(owner + 0x60u);
        const unsigned weight = owner + 0x64u + slot * 4u;
        if (TrafficValueGreater(weight, candidate.ShareAddress()) &&
            TrafficValueGreater(candidate.ShareAddress(), NFS_AT(sharedFloatZero))) {
            const unsigned key = candidate.Key();
            const unsigned head = TrafficWord(owner + 0x94u);
            const unsigned first = TrafficWord(head);
            TallyTrafficPopulationPacket(key, reinterpret_cast<void*>(first),
                                   reinterpret_cast<void*>(head), filterCell,
                                   populationResult);
            const unsigned ceiling = candidate.Ceiling();
            __asm__ volatile("" : : : "memory");
            const unsigned matches = TrafficWord(
                reinterpret_cast<unsigned>(populationResult) + 8u);
            if (matches < ceiling || ceiling == 0u) {
                const unsigned rate = candidate.Rate();
                if (rate == 0u) {
                    chosen = candidate.Key();
                } else {
                    const unsigned age = TrafficWord(owner + 0x98u);
                    const unsigned population = TrafficWord(::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::CountOffset(0u)));
                    unsigned allowance = ((age - population + 20u) * rate) / 100u;
                    if (allowance <= 1u) allowance = 1u;
                    if (matches < allowance) chosen = candidate.Key();
                }
            }
        }
        const unsigned cursor = TrafficWord(owner + 0x60u);
        TrafficWord(owner + 0x60u) = cursor + 1u;
    }
    return chosen;
}
}  // namespace nfs::ai

NFS_BIND_CODE(0x00426230, nfs::ai::AITrafficManager::NextSpawn);
NFS_DIAGNOSTIC_CODE(0x00426230, nfs::ai::AITrafficManager::NextSpawn);
