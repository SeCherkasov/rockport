#include "game/race/racers/racer_info.h"
#include "game/stl/algorithms/sortedmap.h"
#include "game/stl/legacy/cominterfaceprefix.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::stl {
void* FindPairByKey_5d51f0(const void* first, const void* last, unsigned key);
}

namespace nfs::race {
namespace {
// The registry owns 8-byte key/interface pairs; only its live range is borrowed.
struct __attribute__((may_alias)) RacerRegistry {
    unsigned unk_00;
    unsigned char* volatile entries;
    unsigned unk_08;
    unsigned volatile count;
};
struct __attribute__((may_alias)) RacerRegistryEntry {
    unsigned key;
    stl::COMInterfacePrefix* holder;
};
static_assert(offsetof(RacerRegistry, entries) == 4);
static_assert(offsetof(RacerRegistry, count) == 12);
static_assert(sizeof(RacerRegistry) == 16);
static_assert(sizeof(RacerRegistryEntry) == 8);

// All components are transported as raw words, including NaNs and signed zero.
struct StartPlacement {
    unsigned position[3];
    unsigned speed;
    unsigned heading[3];
    unsigned unk_1c;
    unsigned restore;
};
static_assert(offsetof(StartPlacement, speed) == 0x0c);
static_assert(offsetof(StartPlacement, heading) == 0x10);
static_assert(offsetof(StartPlacement, restore) == 0x20);
static_assert(sizeof(StartPlacement) == 0x24);

struct PlacementReceiver;
using PublishPlacementFn = void NFS_THISCALL(PlacementReceiver*, const StartPlacement*);
struct PlacementReceiverTable {
    void* unk_00;
    PublishPlacementFn* publish;
};
struct __attribute__((may_alias)) PlacementReceiver {
    PlacementReceiverTable* volatile table;
};
static_assert(offsetof(PlacementReceiverTable, publish) == 4);

PlacementReceiver* FindPlacementReceiver(unsigned racerHandle) {
    if (racerHandle == 0) return nullptr;
    auto& registry = *reinterpret_cast<RacerRegistry*>(NFS_AT(bss_0092FEB0));
    const unsigned count = registry.count;
    unsigned char* const first = registry.entries;
    const unsigned endAddress = reinterpret_cast<unsigned>(first) + count * 8u;
    auto* const entry = static_cast<RacerRegistryEntry*>(stl::FindPairByKey_5d51f0(
        first, reinterpret_cast<void*>(endAddress), racerHandle));
    if (entry == nullptr || entry->holder == nullptr) return nullptr;
    return static_cast<PlacementReceiver*>(stl::SortedFindValue8(
        entry->holder->list, CodeAddress(0x00403850u)));
}

using RawWord = unsigned __attribute__((may_alias));
unsigned LoadPlacementWord(const void* source) {
    return *static_cast<const volatile RawWord*>(source);
}
void CapturePlacement(const RacerInfo& racer, StartPlacement& placement) {
    placement.heading[0] = LoadPlacementWord(&racer.savedHeading[0]);
    placement.heading[1] = LoadPlacementWord(&racer.savedHeading[1]);
    placement.heading[2] = LoadPlacementWord(&racer.savedHeading[2]);
    placement.unk_1c = LoadPlacementWord(&racer.unk_17c);
    placement.speed = LoadPlacementWord(&racer.savedSpeed);
    placement.position[0] = LoadPlacementWord(&racer.savedPosition[0]);
    placement.position[1] = LoadPlacementWord(&racer.savedPosition[1]);
    placement.position[2] = LoadPlacementWord(&racer.savedPosition[2]);
}
}  // namespace

void RacerInfo::PublishPlacement() {
    PlacementReceiver* const receiver = FindPlacementReceiver(racerHandle);
    if (receiver == nullptr) return;
    StartPlacement placement{};
    CapturePlacement(*this, placement);
    PlacementReceiverTable* const table = receiver->table;
    placement.restore = 1;
    table->publish(receiver, &placement);
}

void NFS_THISCALL PublishPlacement_5e96d0(void* self) {
    static_cast<RacerInfo*>(self)->PublishPlacement();
}
}  // namespace nfs::race

NFS_BIND_CODE(0x005e96d0, nfs::race::PublishPlacement_5e96d0);
NFS_DIAGNOSTIC_CODE(0x005e96d0, nfs::race::PublishPlacement_5e96d0);
