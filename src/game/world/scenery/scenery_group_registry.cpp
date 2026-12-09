#include "game/world/original_data/scenery_effect_slots.h"
#include "game/world/scenery/scenery_group_registry.h"
#include "game/world/legacy/visiblesectionmanager.h"

#include "core/hook.h"
#include "game/containers/linked_list.h"
#include "game/runtime/exit_registry.h"
#include "game/world/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include <cstddef>

namespace nfs::world {
unsigned long long NFS_THISCALL AssignOverrides_728850(void* record, void* scenery);
namespace {
struct __attribute__((may_alias)) SceneryHolder {
    unsigned unk_00;
    void* scenery;
};
static_assert(offsetof(SceneryGroup, number) == 0x0c);
static_assert(offsetof(SceneryGroup, recordCount) == 0x0e);
static_assert(offsetof(SceneryGroup, alternateMark) == 0x11);
static_assert(sizeof(SceneryGroup) == 0x14);

template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
SceneryGroup* Head() {
    return reinterpret_cast<SceneryGroup*>(NFS_AT_INT(bss_009AB24C));
}
__attribute__((force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
containers::RingLinks* NFS_THISCALL ReleaseSceneryGroups(void* storage) {
    return static_cast<containers::RingLinks*>(storage)->ClearRuntimeNodes();
}

void ReleaseSceneryGroupRegistry() { ReleaseSceneryGroups(Head()); }

int InitializeSceneryGroupRegistry() {
    containers::RingLinks::InitializeSentinel(
        reinterpret_cast<containers::RingLinks*>(Head()));
    return runtime::ExitRegistry::RegisterAtExit(&ReleaseSceneryGroupRegistry);
}

volatile SceneryGroup& Group(SceneryGroup* group) { return *group; }
volatile unsigned char& Mark(short number) {
    return Global<unsigned char>(NFS_AT_INT(data_00902160) +
        static_cast<unsigned>(static_cast<int>(number)));
}
SceneryRecord* RecordAt(unsigned short index) {
    auto* const table = NFS_OBJ(sceneryRecordTable);
    return reinterpret_cast<SceneryRecord*>(reinterpret_cast<unsigned>(table) +
        static_cast<unsigned>(index) * 6u);
}
void PublishRecord(SceneryRecord* record, short holderIndex) {
    SceneryHolder* const holder = Global<SceneryHolder*>(
        VisibleSectionManager::Shared().SectionSlotAddress(
            static_cast<unsigned>(static_cast<int>(holderIndex))));
    if (holder == nullptr) return;
    void* const scenery = static_cast<volatile SceneryHolder&>(*holder).scenery;
    if (scenery != nullptr) AssignOverrides_728850(record, scenery);
}
}  // namespace

void SceneryGroup::Retag(unsigned char keep) {
    SceneryGroup* held = this;
    __asm__ volatile("" : "+r"(held), "+r"(keep) : : "memory");
    const unsigned short bit = keep != 0 ? 0x0400u : 0u;
    unsigned indexAddress = reinterpret_cast<unsigned>(held) + sizeof(SceneryGroup);
    for (int i = 0; i < Group(held).recordCount; ++i, indexAddress += 2u) {
        SceneryRecord* const record = RecordAt(Global<unsigned short>(indexAddress));
        auto& fields = static_cast<volatile SceneryRecord&>(*record);
        const short holder = fields.holderIndex;
        const unsigned short flags = fields.flags;
        fields.flags = static_cast<unsigned short>((flags & 0xfbefu) | bit);
        PublishRecord(record, holder);
    }
}
void SceneryGroup::DisableRendering() {
    SceneryGroup* held = this;
    __asm__ volatile("" : "+r"(held) : : "memory");
    unsigned indexAddress = reinterpret_cast<unsigned>(held) + sizeof(SceneryGroup);
    for (int i = 0; i < Group(held).recordCount; ++i, indexAddress += 2u) {
        SceneryRecord* const record = RecordAt(Global<unsigned short>(indexAddress));
        const short holder = static_cast<volatile SceneryRecord&>(*record).holderIndex;
        auto& lowFlags = *reinterpret_cast<volatile unsigned char*>(
            reinterpret_cast<unsigned char*>(record) + 4);
        lowFlags = static_cast<unsigned char>(lowFlags | 0x10u);
        PublishRecord(record, holder);
    }
}
SceneryGroup* SceneryGroupRegistry::Find(unsigned key) {
    SceneryGroup* const sentinel = Head();
    for (auto* group = Group(sentinel).next; group != sentinel;
         group = Group(group).next) {
        if (Group(group).key == key) return group;
    }
    return nullptr;
}
void SceneryGroupRegistry::Enable(unsigned key, unsigned flag) {
    auto* group = Find(key);
    if (group == nullptr) return;
    // Native holds both group and the flag word across record callbacks.
    __asm__ volatile("" : "+r"(group), "+r"(flag) : : "memory");
    group->Retag(static_cast<unsigned char>(flag));
    Mark(Group(group).number) = 1;
    if (static_cast<unsigned char>(flag) != 0) {
        auto& mark = Mark(Group(group).number);
        mark = static_cast<unsigned char>(mark | 2u);
    }
    if (Group(group).alternateMark != 0) {
        auto& mark = Mark(Group(group).number);
        mark = static_cast<unsigned char>(mark | 4u);
    }
}
void SceneryGroupRegistry::Disable(unsigned key) {
    auto* group = Find(key);
    if (group == nullptr) return;
    __asm__ volatile("" : "+r"(group) : : "memory");
    group->DisableRendering();
    Mark(Group(group).number) = 0;
}
void SceneryGroupRegistry::DisableAll() {
    SceneryGroup* const sentinel = Head();
    for (auto* group = Group(sentinel).next; group != sentinel;
         group = Group(group).next) {
        if (Mark(Group(group).number) == 0) continue;
        __asm__ volatile("" : "+r"(group) : : "memory");
        group->DisableRendering();
        Mark(Group(group).number) = 0;
    }
}
void NFS_THISCALL RetagSceneryGroup(SceneryGroup* group, unsigned char keep) {
    group->Retag(keep);
}
void NFS_THISCALL DisableSceneryGroupRendering(SceneryGroup* group) {
    group->DisableRendering();
}
}  // namespace nfs::world

NFS_BIND_CODE(0x0072b9c0, nfs::world::RetagSceneryGroup);
NFS_DIAGNOSTIC_CODE(0x0072b9c0, nfs::world::RetagSceneryGroup);
NFS_BIND_CODE(0x0072ba30, nfs::world::DisableSceneryGroupRendering);
NFS_DIAGNOSTIC_CODE(0x0072ba30, nfs::world::DisableSceneryGroupRendering);
NFS_BIND_CODE(0x0072c5c0, nfs::world::SceneryGroupRegistry::Enable);
NFS_DIAGNOSTIC_CODE(0x0072c5c0, nfs::world::SceneryGroupRegistry::Enable);
NFS_BIND_CODE(0x0072c620, nfs::world::SceneryGroupRegistry::Disable);
NFS_DIAGNOSTIC_CODE(0x0072c620, nfs::world::SceneryGroupRegistry::Disable);
NFS_BIND_CODE(0x0072c660, nfs::world::SceneryGroupRegistry::DisableAll);
NFS_DIAGNOSTIC_CODE(0x0072c660, nfs::world::SceneryGroupRegistry::DisableAll);
NFS_BIND_CODE(0x0072cfe0, nfs::world::ReleaseSceneryGroups);
NFS_DIAGNOSTIC_CODE(0x0072cfe0, nfs::world::ReleaseSceneryGroups);
NFS_BIND_CODE(0x00889ea0, nfs::world::InitializeSceneryGroupRegistry);
NFS_DIAGNOSTIC_CODE(0x00889ea0, nfs::world::InitializeSceneryGroupRegistry);
