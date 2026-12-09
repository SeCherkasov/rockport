#include "game/car/powertrain/engineracer.h"

#include "core/hook.h"
#include "game/stl/algorithms/sortedmap.h"
#include "core/original_data/shared/objects.h"

namespace nfs::car {
namespace {
using Word = unsigned __attribute__((may_alias));

unsigned MessageIdentifier(const void* message) {
    unsigned id = *static_cast<const volatile Word*>(message);
    __asm__ volatile("" : "+r"(id) : : "memory");
    return id;
}

unsigned EventIdentifier(unsigned address) {
    return *reinterpret_cast<const volatile Word*>(address);
}
}  // namespace

void* EngineRacer::ResolveRacerBehaviorInterface(unsigned selector) {
    RacerConstructionOwner* const owner = constructionOwner;
    void* const registry = owner->registry;
    return stl::SortedFindValue8(registry, selector);
}

// 0x006A0670: every arm reads the message and current owner again. A lookup
// may change either before the next arm, so this is not a cached-id switch.
void EngineRacer::RefreshBehaviorBindings(const void* message) {
    const unsigned controlMessage = MessageIdentifier(message);
    if (controlMessage == EventIdentifier(NFS_AT_INT(bss_009261B8))) {
        controlSource = static_cast<RacerControlSource*>(
            ResolveRacerBehaviorInterface(CodeAddress(0x403f90)));
    }
    const unsigned wheelMessage = MessageIdentifier(message);
    if (wheelMessage == EventIdentifier(NFS_AT_INT(bss_0092C658))) {
        wheelSet = static_cast<RacerWheelSet*>(
            ResolveRacerBehaviorInterface(CodeAddress(0x404040)));
    }
    const unsigned torqueMessage = MessageIdentifier(message);
    if (torqueMessage == EventIdentifier(NFS_AT_INT(bss_0092C5F0))) {
        torqueBoost = static_cast<RacerTorqueBoost*>(
            ResolveRacerBehaviorInterface(CodeAddress(0x405240)));
    }
}

void NFS_THISCALL EngineRacer::RefreshBehaviorBindingsEntry(
    void* self, const void* message) {
    static_cast<EngineRacer*>(self)->RefreshBehaviorBindings(message);
}

}  // namespace nfs::car

NFS_BIND_CODE(0x006a0670, nfs::car::EngineRacer::RefreshBehaviorBindingsEntry);
NFS_DIAGNOSTIC_CODE(0x006a0670, nfs::car::EngineRacer::RefreshBehaviorBindingsEntry);
