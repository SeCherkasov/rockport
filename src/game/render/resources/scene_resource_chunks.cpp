#include "game/render/resources/pending_solid_resources.h"
#include "game/world/scenery/visible_section_user_info.h"
#include "game/world/legacy/visiblesectionmanager.h"
#include "game/render/resources/scene_resource_chunks.h"

#include <cstddef>
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/containers/linked_list.h"
#include "game/memory/runtime_memory.h"
#include "game/runtime/exit_registry.h"
#include "game/render/lighting/light_material.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::render {

struct __attribute__((may_alias)) SceneResourceLink {
    SceneResourceLink* volatile next;
    SceneResourceLink* volatile previous;
};

namespace {
constexpr unsigned kMaterial = 0x00135200;
constexpr unsigned kEntryList = 0x80135100;
constexpr unsigned kTable = 0x80135000;

// Observed binary prefixes, without claims about complete allocation sizes.
using Link = SceneResourceLink;
struct __attribute__((may_alias)) Chunk {
    volatile unsigned tag;
    volatile unsigned bytes;
};
struct __attribute__((may_alias)) Material {
    unsigned unknown00;
    Link link;
    volatile unsigned nameHash;
    volatile int kind;
};
struct __attribute__((may_alias)) EntryList {
    Link link;
    volatile int kind;
    unsigned char unknown0c[0x44];
    volatile unsigned short entryCount;
    volatile signed char initialized;
    unsigned char unknown53;
    volatile int slot;
    Link entries;
};
struct __attribute__((may_alias)) Table {
    Link link;
    volatile short kind;
    volatile signed char initialized;
    unsigned char unknown0b;
    volatile int slot;
    void* volatile data;
    unsigned unknown14;
    void* volatile extra;
};
static_assert(sizeof(Link) == 8);
static_assert(offsetof(Material, link) == 4);
static_assert(offsetof(Material, nameHash) == 0xc);
static_assert(offsetof(Material, kind) == 0x10);
static_assert(offsetof(EntryList, entryCount) == 0x50);
static_assert(offsetof(EntryList, initialized) == 0x52);
static_assert(offsetof(EntryList, slot) == 0x54);
static_assert(offsetof(EntryList, entries) == 0x58);
static_assert(offsetof(Table, kind) == 8);
static_assert(offsetof(Table, initialized) == 0xa);
static_assert(offsetof(Table, slot) == 0xc);
static_assert(offsetof(Table, data) == 0x10);
static_assert(offsetof(Table, extra) == 0x18);

template<class T> T* Payload(Chunk* chunk) {
    const unsigned aligned = (reinterpret_cast<unsigned>(chunk) + 0x17u) & ~15u;
    return reinterpret_cast<T*>(aligned);
}
Chunk* First(void* chunk) {
    return reinterpret_cast<Chunk*>(reinterpret_cast<unsigned>(chunk) + 8u);
}
Chunk* End(void* chunk) {
    const unsigned bytes = static_cast<Chunk*>(chunk)->bytes;
    return reinterpret_cast<Chunk*>(reinterpret_cast<unsigned>(chunk) + 8u + bytes);
}
Chunk* Next(Chunk* chunk) {
    const unsigned bytes = chunk->bytes;
    return reinterpret_cast<Chunk*>(reinterpret_cast<unsigned>(chunk) + 8u + bytes);
}
Link* Ring(unsigned address) { return reinterpret_cast<Link*>(address); }
void Unlink(Link& link) {
    Link* const next = link.next;
    Link* const previous = link.previous;
    previous->next = next;
    next->previous = previous;
}

constinit Link materialRing{};

Link* NFS_THISCALL ReleaseMaterialRing(Link* head) {
    for (Link* link = head->next; link != head; link = head->next) {
        auto* const material = reinterpret_cast<void*>(
            reinterpret_cast<unsigned>(link) - offsetof(Material, link));
        Unlink(*link);
        if (material != nullptr) memory::runtime::Release(material);
    }
    return head;
}

void ReleaseGlobalMaterials() { ReleaseMaterialRing(SceneResourceChunks::MaterialAnchor()); }

int InitializeGlobalMaterials() {
    Link* const ring = SceneResourceChunks::MaterialAnchor();
    ring->next = ring;
    ring->previous = ring;
    return runtime::ExitRegistry::RegisterAtExit(&ReleaseGlobalMaterials);
}
Link* SceneTableRing() { return OpaqueAt<Link>(NFS_AT(bss_00917574)); }

containers::RingLinks* NFS_THISCALL __attribute__((force_align_arg_pointer,
                                                no_icf, optimize("no-optimize-sibling-calls")))
ReleaseSceneTableRing(containers::RingLinks* ring) {
    return ring->ClearRuntimeNodes();
}

void ReleaseSceneTables() {
    ReleaseSceneTableRing(reinterpret_cast<containers::RingLinks*>(SceneTableRing()));
}

int InitializeSceneTables() {
    Link* const head = SceneTableRing();
    head->next = head;
    head->previous = head;
    return runtime::ExitRegistry::RegisterAtExit(&ReleaseSceneTables);
}

volatile world::VisibleSectionUserInfo* Claim(int slot) {
    return world::AcquireVisibleSectionUserInfo(
        &::nfs::world::VisibleSectionManager::Shared(), slot);
}
volatile world::VisibleSectionUserInfo* Slot(int slot) {
    auto* const entries = reinterpret_cast<world::VisibleSectionUserInfo* volatile*>(::nfs::world::VisibleSectionManager::Shared().SectionSlotAddress());
    return entries[static_cast<unsigned>(slot)];
}
void Release(int slot) {
    world::ReleaseVisibleSectionUserInfo(
        &::nfs::world::VisibleSectionManager::Shared(), slot);
}
}  // namespace

SceneResourceLink* SceneResourceChunks::MaterialAnchor() {
    return Opaque(&materialRing);
}

void SceneResourceChunks::LoadMaterial(void* payload) {
    auto* const record = static_cast<Material*>(payload);
    if (record->kind != 3) return;
    auto& material = *static_cast<LightMaterialState*>(payload);
    LightMaterial::Initialize(material);
    LightMaterial::Update(material);
    Link* const head = MaterialAnchor();
    Link* const tail = head->previous;
    Link* const node = &record->link;
    tail->next = node;
    head->previous = node;
    node->previous = tail;
    node->next = head;
    if (record->nameHash == 0x2c420d64u) {
        *reinterpret_cast<void* volatile*>(NFS_AT(data_008F23E8)) = payload;
    }
}

void SceneResourceChunks::LoadEntryList(void* chunk) {
    Chunk* const end = End(chunk);
    EntryList* record = nullptr;
    for (Chunk* cursor = First(chunk); cursor != end; cursor = Next(cursor)) {
        const unsigned tag = cursor->tag;
        if (tag == 0x00135101u) {
            record = Payload<EntryList>(cursor);
            if (record->initialized == 0) record->initialized = 1;
            if (record->kind != 3) {
                record = nullptr;
            } else {
                record->entries.next = &record->entries;
                record->entries.previous = &record->entries;
            }
        } else if (tag == 0x00135102u && record != nullptr) {
            unsigned remaining = record->entryCount;
            auto* entry = Payload<unsigned char>(cursor);
            while (remaining != 0) {
                Link* const node = reinterpret_cast<Link*>(entry);
                Link* const head = &record->entries;
                Link* const tail = head->previous;
                tail->next = node;
                head->previous = node;
                node->previous = tail;
                node->next = head;
                entry += 0x30;
                --remaining;
            }
        }
    }
    if (record == nullptr) return;
    Link* const head = Ring(NFS_AT(bss_0091757C));
    Link* const tail = head->previous;
    tail->next = &record->link;
    head->previous = &record->link;
    record->link.previous = tail;
    const int slot = record->slot;
    record->link.next = head;
    Claim(slot)->entryList = record;
}

void SceneResourceChunks::LoadTable(void* chunk) {
    Chunk* const end = End(chunk);
    Table* record = nullptr;
    for (Chunk* cursor = First(chunk); cursor != end; cursor = Next(cursor)) {
        const unsigned tag = cursor->tag;
        if (tag == 0x00135001u) {
            record = Payload<Table>(cursor);
            const signed char initialized = record->initialized;
            if (initialized == 0) record->initialized = 1;
            if (record->kind != 4) return;
        } else if (tag == 0x00135002u) {
            auto* const table = Payload<unsigned char>(cursor);
            record->data = table;
            *reinterpret_cast<void* volatile*>(table) = table + 0x10;
        } else if (tag == 0x00135003u) {
            record->extra = Payload<void>(cursor);
        }
    }
    if (record == nullptr) return;
    Link* const head = SceneTableRing();
    Link* const tail = head->previous;
    tail->next = &record->link;
    head->previous = &record->link;
    const int slot = record->slot;
    record->link.previous = tail;
    record->link.next = head;
    Claim(slot)->table = record;
}

void SceneResourceChunks::UnloadMaterial(void* payload) {
    auto* const record = static_cast<Material*>(payload);
    if (record->kind != 3) return;
    Unlink(record->link);
    if (record->nameHash == 0x2c420d64u) {
        *reinterpret_cast<void* volatile*>(NFS_AT(data_008F23E8)) =
            PendingSolidResourceStorage().fallbackLightMaterial;
    }
}

void SceneResourceChunks::UnloadEntryList(void* chunk) {
    Chunk* const end = End(chunk);
    Chunk* cursor = First(chunk);
    if (cursor == end) return;
    while (cursor->tag != 0x00135101u) {
        cursor = Next(cursor);
        if (cursor == end) return;
    }
    auto* const record = Payload<EntryList>(cursor);
    if (record->kind != 3) return;
    Unlink(record->link);
    Slot(record->slot)->entryList = nullptr;
    // Slot storage can overlap the record: reload after clearing the entry.
    Release(record->slot);
}

void SceneResourceChunks::UnloadTable(void* chunk) {
    Chunk* const end = End(chunk);
    Chunk* const cursor = First(chunk);
    if (cursor == end) return;
    const unsigned tag = cursor->tag;
    // Native 501cb0 deliberately neither advances nor rereads this tag.
    while (tag != 0x00135001u) asm volatile("");
    auto* const record = Payload<Table>(cursor);
    if (record->kind != 4) return;
    Unlink(record->link);
    Slot(record->slot)->table = nullptr;
    Release(record->slot);
}

int SceneResourceChunks::Load(void* chunk) {
    switch (static_cast<Chunk*>(chunk)->tag) {
    case kMaterial: LoadMaterial(First(chunk)); return 1;
    case kEntryList: LoadEntryList(chunk); return 1;
    case kTable: LoadTable(chunk); return 1;
    default: return 0;
    }
}
int SceneResourceChunks::Unload(void* chunk) {
    switch (static_cast<Chunk*>(chunk)->tag) {
    case kMaterial: UnloadMaterial(First(chunk)); return 1;
    case kEntryList: UnloadEntryList(chunk); return 1;
    case kTable: UnloadTable(chunk); return 1;
    default: return 0;
    }
}
}  // namespace nfs::render

NFS_BIND_CODE(0x00506380, nfs::render::ReleaseMaterialRing);
NFS_DIAGNOSTIC_CODE(0x00506380, nfs::render::ReleaseMaterialRing);
NFS_BIND_CODE(0x00886130, nfs::render::InitializeGlobalMaterials);
NFS_DIAGNOSTIC_CODE(0x00886130, nfs::render::InitializeGlobalMaterials);

NFS_BIND_CODE(0x00508150, nfs::render::ReleaseSceneTableRing);
NFS_DIAGNOSTIC_CODE(0x00508150, nfs::render::ReleaseSceneTableRing);
NFS_BIND_CODE(0x00886110, nfs::render::InitializeSceneTables);
NFS_DIAGNOSTIC_CODE(0x00886110, nfs::render::InitializeSceneTables);
