#include "game/ai/navigation/aitrafficmanager.h"

#include "core/hook.h"
#include "game/attrib/instances/attrib.h"
#include "platform/runtime_cleanup.h"

namespace nfs::math {
long double RandomScaled(float scale);
}

namespace nfs::ai {
namespace {
using Word __attribute__((may_alias)) = unsigned;
volatile Word& TrafficWord(unsigned address) {
    return *reinterpret_cast<volatile Word*>(address);
}
using BindPattern = attrib::CollectionHandle* NFS_THISCALL(
    attrib::CollectionHandle*, unsigned, unsigned, void*);
using PatternValueCount = unsigned NFS_THISCALL(attrib::CollectionHandle*);

void DrawTrafficWeight(unsigned entry, volatile unsigned* destinationCell) {
    const long double draw = math::RandomScaled(1.0f);
    unsigned destination;
    // The incoming key cell becomes the destination cursor. Load it after
    // the share, and retain that pointer even when the product aliases it.
    __asm__ volatile("fmuls %3\n\tmovl %1,%0\n\tfstps (%0)\n\t"
                     "addl $4,%0\n\tmovl %0,%1"
                     : "=&r"(destination), "+m"(*destinationCell)
                     : "t"(draw), "m"(TrafficWord(entry + 0xcu))
                     : "st", "memory", "cc");
}
}  // namespace

struct AITrafficManager::PatternChange {
    AITrafficManager* owner;
    volatile unsigned* keyCell;
    attrib::CollectionHandle temporary;
    volatile bool armed;
};

void AITrafficManager::SetTrafficPattern(AITrafficManager*, unsigned) {
    // The key is read only after the current-key callback has returned.
    __asm__ volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\tpushl %%ecx\n\t"
                     "call %P0\n\taddl $8,%%esp\n\tret $4"
                     : : "i"(&AITrafficManager::SetTrafficPatternArguments)
                     : "memory");
}

void AITrafficManager::SetTrafficPatternArguments(
        AITrafficManager* self, volatile unsigned* keyCell) {
    PatternChange change;
    change.owner = self;
    change.keyCell = keyCell;
    change.armed = false;
    platform::RunWithRuntimeCleanup(&ChangeTrafficPattern, &ReleasePatternChange,
                                    &change);
}

attrib::CollectionHandle* AITrafficManager::TrafficPatternHandle() {
    // The handle extends beyond the currently known manager prefix.
    return reinterpret_cast<attrib::CollectionHandle*>(
        reinterpret_cast<unsigned>(this) + 0x3a0u);
}

void AITrafficManager::ChangeTrafficPattern(void* payload) {
    auto& change = *static_cast<PatternChange*>(payload);
    attrib::CollectionHandle* const handle = change.owner->TrafficPatternHandle();
    const unsigned current = attrib::HandleGetCollectionKey(handle);
    const unsigned requested = *change.keyCell;
    if (requested == current) return;

    attrib::CollectionHandle* const bound = CodeAt<BindPattern>(0x00410460u)(
        &change.temporary, requested, 0u, nullptr);
    change.armed = true;
    attrib::HandleAssign(handle, bound);
    ReleasePatternChange(&change);
    change.owner->ClearTrafficWeights();
    change.owner->DrawTrafficWeights(change.keyCell);
}

void AITrafficManager::ReleasePatternChange(void* payload) {
    auto& change = *static_cast<PatternChange*>(payload);
    if (change.armed) {
        change.armed = false;
        __asm__ volatile("" : : : "memory");
        attrib::HandleRelease(&change.temporary);
    }
}

void AITrafficManager::ClearTrafficWeights() {
    const unsigned weights = reinterpret_cast<unsigned>(this) + 0x64u;
    TrafficWord(weights + 0x00u) = 0u;
    TrafficWord(weights + 0x04u) = 0u;
    TrafficWord(weights + 0x08u) = 0u;
    TrafficWord(weights + 0x0cu) = 0u;
    TrafficWord(weights + 0x10u) = 0u;
    TrafficWord(weights + 0x14u) = 0u;
    TrafficWord(weights + 0x18u) = 0u;
    TrafficWord(weights + 0x1cu) = 0u;
    TrafficWord(weights + 0x20u) = 0u;
    TrafficWord(weights + 0x24u) = 0u;
}

void AITrafficManager::DrawTrafficWeights(volatile unsigned* destinationCell) {
    attrib::CollectionHandle* const handle = TrafficPatternHandle();
    const unsigned count = CodeAt<PatternValueCount>(0x00403b70u)(handle);
    if (count == 0u) return;
    *destinationCell = reinterpret_cast<unsigned>(this) + 0x64u;
    for (unsigned index = 0u; index < count && index < 10u; ++index) {
        void* entry = attrib::GetValuePtr(handle, 0x94e3c795u, index);
        if (entry == nullptr) entry = attrib::DefaultValuePtr(0x18u);
        DrawTrafficWeight(reinterpret_cast<unsigned>(entry), destinationCell);
    }
}
}  // namespace nfs::ai

NFS_BIND_CODE(0x004108c0, nfs::ai::AITrafficManager::SetTrafficPattern);
NFS_DIAGNOSTIC_CODE(0x004108c0, nfs::ai::AITrafficManager::SetTrafficPattern);
