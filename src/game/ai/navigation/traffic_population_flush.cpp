#include "game/ai/navigation/traffic_population_internal.h"

#include "core/hook.h"
#include "game/attrib/database/attribute_entries.h"
#include "game/memory/legacy/memory.h"

namespace nfs::math { long double RandomScaled(float scale); }
namespace nfs::stl { void* NFS_THISCALL SortedFindValue8(void*, unsigned); }

namespace nfs::ai {
namespace {
using namespace traffic_population;

// Only this word of the 24-byte trafficpattern entry participates in flush.
struct PopulationWeight {
    unsigned unk_0[3];
    volatile float weight;
};
static_assert(offsetof(PopulationWeight, weight) == 0x0c);

void RerollWeight(const PopulationWeight& entry, volatile float& budget) {
    const long double draw = math::RandomScaled(1.0f);
    // 4265E9..F5: read weight after Random, retain its wide product until
    // the single FSTP32 publication. No intermediate float multiplication.
    asm volatile("fmuls %2\n\tfstps %0"
        : "=m"(budget) : "t"(draw), "m"(entry.weight) : "st", "memory");
}
}

void AITrafficManager::FlushTrafficArguments(
        AITrafficManager* self, volatile unsigned* flagsCell) {
    // Native captures only BL before the first callback. Later the same
    // physical incoming word is reused as the collection handle cursor.
    const unsigned char release =
        *reinterpret_cast<const volatile unsigned char*>(flagsCell);
    self->FlushTraffic(release, flagsCell);
}

void AITrafficManager::FlushTraffic(
        unsigned char release, volatile unsigned* patternHandleCell) {
    NotifyTrafficVehicles(release);
    if (release != 0u) ReleaseTrafficVehicleNodes();
    RerollTrafficWeights(patternHandleCell);
}

void AITrafficManager::NotifyTrafficVehicles(unsigned char release) {
    using namespace traffic_population;
    TrafficPopulationNode* const head = populationVehicles;
    TrafficPopulationNode* node = head->next;
    if (node == head) return;
    do {
        void* const vehicle = node->vehicle;
        if (release != 0u) {
            void* const part = stl::SortedFindValue8(
                Pointer(Raw(Address(vehicle) + 4u)), CodeAddress(0x00402830u));
            if (part != nullptr) Slot<Command>(part, 8u)(part);
        } else if (Slot<Flag>(vehicle, 0x88u)(vehicle) != 0u) {
            void* const part = Slot<Part>(vehicle, 0xacu)(vehicle);
            Slot<Command>(part, 0x8cu)(part);
        }
        // Neither next nor the manager's sentinel is held over callbacks.
        node = node->next;
    } while (node != populationVehicles);
}

void AITrafficManager::ReleaseTrafficVehicleNodes() {
    TrafficPopulationNode* const head = populationVehicles;
    TrafficPopulationNode* node = head->next;
    head->next = head;
    TrafficPopulationNode* const headAgain = populationVehicles;
    headAgain->previous = headAgain;
    TrafficPopulationNode* const bound = populationVehicles;
    populationVehicleCount = 0u;
    if (node == bound) return;
    do {
        // Unlike the notify pass, free retains next across the allocator call.
        TrafficPopulationNode* const next = node->next;
        memory::FastMemFree(memory::kFastMem, node, sizeof(*node), nullptr);
        node = next;
    } while (node != populationVehicles);
}

void AITrafficManager::RerollTrafficWeights(volatile unsigned* patternHandleCell) {
    if (populationPattern == nullptr) return;
    attrib::CollectionHandle* const handle = &ownedPattern;
    // 4265A8 precedes ValueCount; its callback may overwrite this borrowed
    // formal. Each GetValuePtr therefore takes the current cell, not handle.
    *patternHandleCell = reinterpret_cast<unsigned>(handle);
    const unsigned count = attrib::ValueCount<0x94e3c795u>(handle);
    for (unsigned index = 0u; index < count && index < 10u; ++index) {
        auto* const current = reinterpret_cast<attrib::CollectionHandle*>(
            *patternHandleCell);
        void* entry = attrib::GetValuePtr(current, 0x94e3c795u, static_cast<int>(index));
        if (entry == nullptr) entry = attrib::DefaultValuePtr(0x18u);
        RerollWeight(*static_cast<const PopulationWeight*>(entry),
                     populationBudgets[index]);
    }
}

void NFS_THISCALL AITrafficManager::FlushTrafficListener(void*, unsigned) {
    // Listener self is the embedded interface at owner+48. Preserve the
    // original incoming flags/cursor cell while borrowing it for C++ stages.
    asm volatile("leal 4(%%esp),%%eax\n\tsubl $0x48,%%ecx\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
        "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : "i"(&FlushTrafficArguments) : "memory");
}
}  // namespace nfs::ai

NFS_BIND_CODE(0x00426500, nfs::ai::AITrafficManager::FlushTrafficListener);
NFS_DIAGNOSTIC_CODE(0x00426500, nfs::ai::AITrafficManager::FlushTrafficListener);
