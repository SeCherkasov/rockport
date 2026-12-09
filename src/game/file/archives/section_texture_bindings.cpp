#include "game/file/archives/archive_resource_storage.h"
#include "game/memory/pools/pooled_list_nodes.h"
#include "game/file/archives/section_texture_bindings.h"
#include "game/file/archives/chunk_registration.h"
#include "game/file/archives/solid_resource_bindings.h"
#include "game/file/archives/solid_section_registry.h"

#include "game/containers/linked_list.h"

#include "core/hook.h"
#include "core/opaque.h"
#include "game/file/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include <cstddef>

namespace nfs::file {
namespace {

struct __attribute__((may_alias)) DependencyLink {
    DependencyLink* next;
    DependencyLink* previous;
};
struct __attribute__((may_alias)) DependencyNode {
    DependencyLink links;
    void* value;
};
struct __attribute__((may_alias)) TextureHandle {
    unsigned char unk_00[0x24];
    unsigned key;
    unsigned char unk_28[0x2b];
    unsigned char referenced;
    unsigned char unk_54[0x14];
    void* owner;
};
struct __attribute__((may_alias)) TextureSlot {
    unsigned key;
    TextureHandle* value;
};
struct __attribute__((may_alias)) TextureGroup {
    unsigned char unk_00[0x19];
    signed char texture_count;
    unsigned char unk_1a[0x12];
    TextureSlot* textures;
};
struct __attribute__((may_alias)) GroupSlot {
    unsigned unk_00;
    TextureGroup* group;
};
struct __attribute__((may_alias)) Section {
    Section* next;
    unsigned char unk_04[8];
    int group_count;
    unsigned char unk_10[0x64];
    GroupSlot* groups;
    unsigned char unk_78[4];
    unsigned short owner_count;
    unsigned short pending_count;
    DependencyLink owners;
    DependencyLink pending;
};
static_assert(sizeof(DependencyLink) == 8);
static_assert(offsetof(DependencyNode, value) == 8);
static_assert(offsetof(TextureHandle, key) == 0x24);
static_assert(offsetof(TextureHandle, referenced) == 0x53);
static_assert(offsetof(TextureHandle, owner) == 0x68);
static_assert(sizeof(TextureSlot) == 8);
static_assert(offsetof(TextureSlot, value) == 4);
static_assert(offsetof(TextureGroup, texture_count) == 0x19);
static_assert(offsetof(TextureGroup, textures) == 0x2c);
static_assert(sizeof(GroupSlot) == 8);
static_assert(offsetof(Section, group_count) == 0xc);
static_assert(offsetof(Section, groups) == 0x74);
static_assert(offsetof(Section, owner_count) == 0x7c);
static_assert(offsetof(Section, pending_count) == 0x7e);
static_assert(offsetof(Section, owners) == 0x80);
static_assert(offsetof(Section, pending) == 0x88);

TextureHandle* DefaultTexture() {
    return *::nfs::OpaqueAt<TextureHandle*>(NFS_ADDR(::nfs::file::DefaultTextureEntrySlot()));
}
unsigned RelocationDelta() {
    return *::nfs::OpaqueAt<unsigned>(NFS_AT(bss_00925860));
}
Section* SectionAnchor() {
    return reinterpret_cast<Section*>(SolidSectionRegistry::LoadedSectionHead());
}
Section* FirstSection() {
    return static_cast<Section*>(::nfs::Opaque(SolidSectionRegistry::LoadedSectionHead())->next);
}
DependencyNode& Node(DependencyLink* link) {
    return *reinterpret_cast<DependencyNode*>(link);
}

// The sentinel has only links. Payload is read only after excluding it.
class DependencyList final {
public:
    explicit DependencyList(DependencyLink& head) : head_(head) {}
    bool ContainsOwner(void* owner) const {
        for (auto* node = head_.next; node != &head_; node = node->next)
            if (Node(node).value == owner) return true;
        return false;
    }
    bool ContainsPending(TextureHandle* placeholder) const {
        auto* node = head_.next;
        if (node == &head_) return false;
        const unsigned key = placeholder->key;
        do {
            if (static_cast<TextureSlot*>(Node(node).value)->key == key)
                return true;
            node = node->next;
        } while (node != &head_);
        return false;
    }
    static void Release(DependencyLink* node) {
        DependencyLink* const next = node->next;
        DependencyLink* const previous = node->previous;
        previous->next = next;
        next->previous = previous;
        ::nfs::memory::PooledListNodes::Release(node);
    }
    void Clear() {
        while (head_.next != &head_) Release(head_.next);
    }
    void Add(void* value) {
        SectionTextureBindings::PushDependency(&head_, value);
    }
private:
    DependencyLink& head_;
};

void CollectTexture(Section& section, TextureSlot& slot) {
    TextureHandle* const texture = slot.value;
    if (texture == DefaultTexture()) {
        DependencyList pending(section.pending);
        if (!pending.ContainsPending(texture)) {
            pending.Add(&slot);
            ++section.pending_count;
        }
    } else {
        DependencyList owners(section.owners);
        // Native does not read texture->owner when the list is empty until
        // preparing the insertion, and reloads it for that insertion.
        if (section.owners.next == &section.owners ||
            !owners.ContainsOwner(texture->owner)) {
            owners.Add(texture->owner);
            ++section.owner_count;
        }
    }
}

void EnsureDependencies(Section& section) {
    if (section.owner_count == 0xffff) SectionTextureBindings::Rebuild(&section);
}

bool ResolvePending(Section& section, void* owner) {
    bool changed = false;
    for (auto* node = section.pending.next; node != &section.pending;) {
        // Save the traversal successor before a lookup or release can mutate
        // the ring; the unlink itself uses the node's fresh links.
        DependencyLink* const following = node->next;
        auto* const slot = static_cast<TextureSlot*>(Node(node).value);
        TextureHandle* held = slot->value;
        if (held == DefaultTexture()) {
            auto* const found = static_cast<TextureHandle*>(
                TextureRecordRegistry::FindReady(owner, slot->key));
            if (found != nullptr) {
                found->referenced = 1;
                held = found;
            }
        }
        // The lookup may alter this slot. Native compares its current value.
        if (held != slot->value) {
            DependencyList::Release(node);
            --section.pending_count;
            changed = true;
        }
        node = following;
    }
    return changed;
}

void AttachOwner(Section& section, void* owner) {
    if (!ResolvePending(section, owner)) return;
    DependencyList owners(section.owners);
    if (!owners.ContainsOwner(owner)) {
        owners.Add(owner);
        ++section.owner_count;
    }
    // Both the group table and count belong to the package. A notification
    // may replace them, so reload them on the following turn.
    for (int index = 0; index < section.group_count; ++index) {
        TextureGroup* const group = section.groups[index].group;
        if (group != nullptr) SolidResourceBindings::TexturesLoaded(group, owner);
    }
}

void DetachOwner(Section& section, void* owner) {
    if (!DependencyList(section.owners).ContainsOwner(owner)) return;
    unsigned char changed = 0;
    for (int index = 0; index < section.group_count; ++index) {
        TextureGroup* const group = section.groups[index].group;
        if (group != nullptr &&
            SolidResourceBindings::TexturesUnloaded(group, owner) != 0)
            changed = 1;
    }
    if (changed != 0) SectionTextureBindings::Rebuild(&section);
}

void RelocateGroup(TextureGroup& group, void* owner, void* moved) {
    for (int index = 0; index < group.texture_count; ++index) {
        TextureSlot& slot = group.textures[index];
        TextureHandle* const value = slot.value;
        if (moved != nullptr ? value == moved : value->owner == owner) {
            const unsigned address = reinterpret_cast<unsigned>(value);
            slot.value = reinterpret_cast<TextureHandle*>(RelocationDelta() + address);
        }
    }
}
}  // namespace

void* NFS_THISCALL SectionTextureBindings::PushDependency(void* head, void* value) {
    auto* const node = static_cast<DependencyNode*>(::nfs::memory::PooledListNodes::Allocate());
    if (node != nullptr) node->value = value;
    auto& ring = *static_cast<DependencyLink*>(head);
    DependencyLink* const next = ring.next;
    ring.next = reinterpret_cast<DependencyLink*>(node);
    next->previous = reinterpret_cast<DependencyLink*>(node);
    // Keep the native publication and absolute writes at +4/+0 even when the
    // pool returned null. OpaqueAt prevents C++ null-based optimization here.
    auto* const links = ::nfs::OpaqueAt<DependencyLink>(reinterpret_cast<unsigned>(node));
    links->previous = &ring;
    links->next = next;
    return node;
}

void SectionTextureBindings::Clear(void* self) {
    auto& section = *static_cast<Section*>(self);
    DependencyList(section.owners).Clear();
    DependencyList(section.pending).Clear();
    section.owner_count = 0;
    section.pending_count = 0;
}

void SectionTextureBindings::Rebuild(void* self) {
    auto& section = *static_cast<Section*>(self);
    Clear(self);
    for (int group_index = 0; group_index < section.group_count; ++group_index) {
        TextureGroup* const group = section.groups[group_index].group;
        if (group == nullptr) continue;
        for (int index = 0; index < group->texture_count; ++index)
            CollectTexture(section, group->textures[index]);
    }
}

void SectionTextureBindings::Relocate(void* owner, void* moved) {
    for (Section* section = FirstSection(); section != SectionAnchor();
         section = section->next) {
        EnsureDependencies(*section);
        if (!DependencyList(section->owners).ContainsOwner(owner)) continue;
        for (int index = 0; index < section->group_count; ++index) {
            TextureGroup* const group = section->groups[index].group;
            if (group != nullptr) RelocateGroup(*group, owner, moved);
        }
    }
}

void SectionTextureBindings::NotifyOwner(void* owner, void* other,
                                         unsigned char attaching) {
    const unsigned busy = RelocationDelta();
    if (busy != 0) {
        if (attaching == 0) Relocate(owner, other);
        return;
    }
    for (Section* section = FirstSection(); section != SectionAnchor();
         section = section->next) {
        EnsureDependencies(*section);
        if (attaching != 0) AttachOwner(*section, owner);
        else DetachOwner(*section, owner);
    }
}

}  // namespace nfs::file

NFS_BIND_CODE(0x00506d00, nfs::file::SectionTextureBindings::Rebuild);
NFS_DIAGNOSTIC_CODE(0x00506d00, nfs::file::SectionTextureBindings::Rebuild);
