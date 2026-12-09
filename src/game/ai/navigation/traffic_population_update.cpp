#include "game/ai/navigation/traffic_population_internal.h"
#include "game/math/sampling/sample_table.h"

#include "core/hook.h"
#include "game/math/legacy/table.h"
#include "game/memory/legacy/memory.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void*, unsigned);
}

namespace nfs::ai {
bool NFS_THISCALL ValidateVehicle_410b00(void*, void*, float);
}

namespace nfs::ai {
using namespace traffic_population;

namespace {
constexpr float populationRateSamples[]{
    0.0f, 0.05f, 0.1f, 0.125f, 0.2f, 0.4f, 0.6f, 1.0f, 3.0f, 5.0f, 8.0f,
};
constexpr math::SampleTable populationRate{11, 0.0f, 1.0f, 10.0f, populationRateSamples};
}

void NFS_THISCALL AITrafficManager::OnPopulationVehicleDetached(
        void* listener, void* vehicle) {
    auto* const owner = reinterpret_cast<AITrafficManager*>(Address(listener) - 0x38u);
    void* const interface = stl::SortedFindValue8(
        Pointer(Raw(Address(vehicle) + 4u)), CodeAddress(0x004040e0u));
    if (interface == nullptr) return;
    TrafficPopulationNode* const head = owner->populationVehicles;
    TrafficPopulationNode* node = head->next;
    while (node != head && node->vehicle != interface) node = node->next;
    if (node == owner->populationVehicles) return;
    // Re-read next/previous after the first publication; node links may alias.
    TrafficPopulationNode* previous = node->previous;
    TrafficPopulationNode* next = node->next;
    previous->next = next;
    next = node->next;
    previous = node->previous;
    next->previous = previous;
    memory::FastMemFree(memory::kFastMem, node, sizeof(TrafficPopulationNode), nullptr);
    owner->populationVehicleCount = owner->populationVehicleCount - 1u;
}

void AITrafficManager::AccumulatePopulationBudgets(
        const volatile float& elapsed, unsigned density) {
    const long double rate = math::TableGetValue_6533b0(
        &populationRate, Float(density));
    // 439BF5..439C65: one wide increment, ten distinct FSTP32 stores.
    long double increment;
    asm volatile("fmuls %2" : "=t"(increment)
        : "0"(rate), "m"(elapsed) : "memory");
    for (volatile float& budget : populationBudgets) AddBudget(budget, increment);
    // This second read follows every budget publication and can observe aliasing
    // of the actual incoming elapsed word with one of those fields.
    const long double freshElapsed = elapsed;
    AddBudget(populationRetryTimer, freshElapsed);
}

void AITrafficManager::RetireInvalidPopulation(unsigned density) {
    TrafficPopulationNode* const head = populationVehicles;
    TrafficPopulationNode* node = head->next;
    if (node == head) return;
    do {
        void* const vehicle = node->vehicle;
        if (Slot<Flag>(vehicle, 0x88u)(vehicle) != 0u &&
            !ValidateVehicle_410b00(this, vehicle, Float(density))) {
            void* const part = Slot<Part>(vehicle, 0xacu)(vehicle);
            Slot<Command>(part, 0x8cu)(part);
        }
        node = node->next;
    } while (node != populationVehicles);
}

__attribute__((noipa)) void AITrafficManager::UpdatePopulationArgument(
        AITrafficManager* self, const volatile float* elapsed) {
    using DebugPass = void NFS_THISCALL(void*);
    CodeAt<DebugPass>(0x00404eb0u)(self);
    const long double density = PopulationDensity();
    unsigned level;
    unsigned short status;
    // The density's FST32 precedes FCOMP but does not narrow the comparison.
    asm volatile("fsts %[level]\n\tfcomps %[zero]\n\tfnstsw %%ax"
        : "=a"(status), [level] "=m"(level)
        : "t"(density), [zero] "m"(Raw(NFS_AT(sharedFloatZero)))
        : "st", "memory");
    if ((status & 0x4100u) == 0u && ChoosePopulationPattern(self) != 0) {
        self->AccumulatePopulationBudgets(*elapsed, level);
        SpawnPopulationVehicle(self);
    }
    self->RetireInvalidPopulation(level);
}

void NFS_THISCALL AITrafficManager::UpdatePopulation(AITrafficManager*, float) {
    asm volatile(
        "lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : [body] "i"(&AITrafficManager::UpdatePopulationArgument) : "memory");
}
}  // namespace nfs::ai

NFS_BIND_CODE(0x0042e3c0, nfs::ai::AITrafficManager::OnPopulationVehicleDetached);
NFS_DIAGNOSTIC_CODE(0x0042e3c0, nfs::ai::AITrafficManager::OnPopulationVehicleDetached);
NFS_BIND_CODE(0x00439bb0, nfs::ai::AITrafficManager::UpdatePopulation);
NFS_DIAGNOSTIC_CODE(0x00439bb0, nfs::ai::AITrafficManager::UpdatePopulation);
