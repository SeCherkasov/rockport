#include "game/file/archives/archive_resource_storage.h"
#include "game/file/archives/loaded_texture_header_ring.h"
#include "game/render/resources/render_resource_fixups.h"
#include "game/file/archives/sorted_record_table.h"
#include "game/string/shared_string_pool.h"
#include "game/file/archives/chunk_registration.h"
#include "game/file/archives/chunk_registration_records.h"

#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "game/file/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::render {
void* GetTextureInfo_503400(unsigned key, int warn, int unloaded);
}
namespace nfs::str {
unsigned Hash(const char* text);
}
namespace nfs::stl {
unsigned NFS_THISCALL StoreFirstWord(unsigned* self, unsigned value);
}
namespace nfs::file {
struct __attribute__((may_alias)) TextureEntry {
    unsigned char unk_00[0xc];
    TextureRecordName name;
    unsigned key;
    unsigned unk_28;
    unsigned secondary_key;
    unsigned char unk_30[0xc];
    void* secondary_required;
    unsigned char unk_40[0x28];
    void* owner;
    void* secondary;
    void* primary_data;
    void* secondary_data;
};
struct __attribute__((may_alias)) TextureRecordSetNameArguments {
    unsigned volatile key;
    const TextureRecordName* volatile source;
};
struct __attribute__((may_alias)) TextureRecordSwapNameArguments {
    unsigned volatile firstKey;
    unsigned volatile secondKey;
};
static_assert(sizeof(TextureRecordSetNameArguments) == 8);
static_assert(offsetof(TextureRecordSetNameArguments, source) == 4);
static_assert(sizeof(TextureRecordSwapNameArguments) == 8);
static_assert(offsetof(TextureRecordSwapNameArguments, secondKey) == 4);

namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
using registration::Link;
using registration::Chunk;

struct __attribute__((may_alias)) NamedRegistration {
    Link links;
    const char* name;
    void* extra;
    unsigned key;
    void* owner;
    void* tag;
    unsigned state;
};
struct __attribute__((may_alias)) Registry {
    unsigned char unk_00[0x14];
    Chunk* chunk;
    int record_count;
};
struct __attribute__((may_alias)) Binding {
    unsigned key;
    TextureEntry* entry;
};
struct __attribute__((may_alias)) Holder {
    unsigned char unk_00[0x60];
    void* value;
};
static_assert(sizeof(NamedRegistration) == 0x20);
static_assert(offsetof(NamedRegistration, owner) == 0x14);
static_assert(offsetof(Registry, chunk) == 0x14);
static_assert(offsetof(Registry, record_count) == 0x18);
static_assert(offsetof(TextureEntry, name) == 0xc);
static_assert(offsetof(TextureEntry, key) == 0x24);
static_assert(offsetof(TextureEntry, secondary_key) == 0x2c);
static_assert(offsetof(TextureEntry, secondary_required) == 0x3c);
static_assert(offsetof(TextureEntry, owner) == 0x68);
static_assert(offsetof(TextureEntry, secondary) == 0x6c);
static_assert(offsetof(TextureEntry, primary_data) == 0x70);
static_assert(offsetof(TextureEntry, secondary_data) == 0x74);
static_assert(sizeof(Binding) == 8);

struct NameSnapshot {
    unsigned first;
    unsigned second;
    unsigned third;
    unsigned fourth;
    unsigned fifth;
    unsigned sixth;
};

TextureEntry* AcquireNamedRecord(unsigned key) {
    return static_cast<TextureEntry*>(
        Named<void*(unsigned, int, int)>(&render::GetTextureInfo_503400)(key, 0, 1));
}

// Each source word is read only after the previous destination store.
// A full source snapshot would change partially overlapping copies.
void CopyNameWords(TextureRecordName& destination, const TextureRecordName& source) {
    destination.words[0] = source.words[0];
    destination.words[1] = source.words[1];
    destination.words[2] = source.words[2];
    destination.words[3] = source.words[3];
    destination.words[4] = source.words[4];
    destination.words[5] = source.words[5];
}

NameSnapshot CaptureName(const TextureRecordName& name) {
    return {name.words[0], name.words[1], name.words[2],
            name.words[3], name.words[4], name.words[5]};
}

void PublishSavedName(TextureRecordName& name, const NameSnapshot& saved) {
    name.words[0] = saved.first;
    name.words[1] = saved.second;
    name.words[2] = saved.third;
    name.words[3] = saved.fourth;
    name.words[4] = saved.fifth;
    name.words[5] = saved.sixth;
}

void RehashName(TextureEntry& entry) {
    const unsigned key = str::Hash(reinterpret_cast<const char*>(&entry.name));
    static_cast<volatile TextureEntry&>(entry).key = key;
}

// Resolve only after checking the owner/table: the entry key may share the
// native data image with the owner, and is loaded at the same stage as retail.
Binding* FindEntryBinding(Registry& owner, TextureEntry& entry) {
    Chunk* const chunk = owner.chunk;
    if (chunk == nullptr) return nullptr;
    void* const table = chunk->records;
    if (table == nullptr) return nullptr;
    return static_cast<Binding*>(SortedRecordTable::FindFirst(
        entry.key, table, owner.record_count, 0u, sizeof(Binding)));
}
Binding* FindBinding(Registry& owner, unsigned key) {
    Chunk* const chunk = owner.chunk;
    if (chunk == nullptr) return nullptr;
    void* const table = chunk->records;
    if (table == nullptr) return nullptr;
    return static_cast<Binding*>(SortedRecordTable::FindFirst(
        key, table, owner.record_count, 0u, sizeof(Binding)));
}
void* DefaultEntry() {
    void* value;
    __builtin_memcpy(&value, reinterpret_cast<void*>(NFS_ADDR(::nfs::file::DefaultTextureEntrySlot())), 4);
    return value;
}
void SetDefaultEntry(void* value) {
    ::nfs::StoreWordAt(NFS_ADDR(::nfs::file::DefaultTextureEntrySlot()), value);
}
const char* ResolveName(const char* name, void* owner, unsigned offset) {
    if (name == nullptr && owner != nullptr)
        name = static_cast<const char*>(owner) + offset;
    return name != nullptr ? name : reinterpret_cast<const char*>(NFS_AT(rdata_00899E10));
}
}  // namespace

void* TextureRecordRegistry::FindByHolder(void* value) {
    auto* const head = reinterpret_cast<Link*>(::nfs::Opaque(NFS_ADDR(::nfs::file::LoadedTextureHeaderRing())));
    for (Link* link = head->next; link != head; link = link->next) {
        auto* const item = reinterpret_cast<NamedRegistration*>(link);
        if (static_cast<Holder*>(item->owner)->value == value) return item;
    }
    return nullptr;
}

void* NFS_THISCALL TextureRecordRegistry::Initialize(
    void* self, void* owner, void* tag, const char* name, const char* extra) {
    name = ResolveName(name, owner, 4);
    extra = ResolveName(extra, owner, 0x20);
    auto& item = *static_cast<NamedRegistration*>(self);
    ::nfs::StoreWord(self, 8, ::nfs::str::SharedStringPool::Current().Allocate(name));
    item.extra = ::nfs::str::SharedStringPool::Current().Allocate(extra);
    item.owner = owner;
    item.key = ::nfs::str::Hash(item.name);
    item.tag = tag;
    item.state = 0;
    registration::PushBack(reinterpret_cast<Link*>(NFS_ADDR(::nfs::file::LoadedTextureHeaderRing())), &item.links);
    return self;
}

unsigned NFS_THISCALL TextureRecordRegistry::Bind(
    void* self, void* entry, unsigned first, void* found) {
    auto& owner = *static_cast<Registry*>(self);
    auto& item = *static_cast<TextureEntry*>(entry);
    auto* binding = static_cast<Binding*>(found);
    if (binding == nullptr) binding = FindEntryBinding(owner, item);
    if (binding != nullptr) {
        binding->entry = &item;
        KeyPresenceTable::Add(KeyPresenceTable::Global(), item.key);
    }
    const unsigned second = item.secondary_key;
    if (second == 0) {
        item.secondary = entry;
    } else {
        Binding* const other = FindBinding(owner, second);
        item.secondary = other != nullptr ? other->entry : nullptr;
    }
    item.owner = self;
    item.primary_data = nullptr;
    item.secondary_data = nullptr;
    const unsigned reply = ::nfs::stl::StoreFirstWord(static_cast<unsigned*>(entry), first);
    // Native 0x502df0 compares before dirty publication: the key can alias
    // the image word that the following store changes.
    const bool is_default = item.key == 0x66994f4au;
    ::nfs::render::RenderResourceFixups::TextureBindingsDirty() = 1u;
    if (is_default) SetDefaultEntry(entry);
    return reply;
}

unsigned char* NFS_THISCALL TextureRecordRegistry::Unbind(
    void* self, void* entry, unsigned, void* found) {
    auto& owner = *static_cast<Registry*>(self);
    auto& item = *static_cast<TextureEntry*>(entry);
    auto* binding = static_cast<Binding*>(found);
    if (binding == nullptr) binding = FindEntryBinding(owner, item);
    unsigned char* reply = nullptr;
    if (binding != nullptr) {
        binding->entry = nullptr;
        reply = KeyPresenceTable::Drop(KeyPresenceTable::Global(), item.key);
    }
    if (entry == DefaultEntry()) SetDefaultEntry(nullptr);
    return reply;
}

// Native 0x00503458: find the first binding even if its data is not resident.
void* TextureRecordRegistry::FindInPack(void* pack, unsigned key) {
    Binding* const binding = FindBinding(*static_cast<Registry*>(pack), key);
    return binding == nullptr ? nullptr : binding->entry;
}

// Native 0x00502E80 also checks current key presence and resident data.
void* NFS_THISCALL TextureRecordRegistry::FindReady(void* self, unsigned key) {
    if (KeyPresenceTable::CountForKey(KeyPresenceTable::Global(), key) == 0) return nullptr;
    Binding* const binding = FindBinding(*static_cast<Registry*>(self), key);
    if (binding == nullptr) return nullptr;
    TextureEntry* const item = binding->entry;
    if (item == nullptr || item->primary_data == nullptr) return nullptr;
    if (item->secondary_required == nullptr) return item;
    if (item->secondary_data != nullptr) return item;
    return nullptr;
}

// 0x00503600: subtraction and table addressing wrap in native 32-bit words.
void* TextureRecordRegistry::AtIndex(int index) {
    Link* const head = OpaqueAt<Link>(NFS_ADDR(::nfs::file::LoadedTextureHeaderRing()));
    Link* node = static_cast<volatile Link*>(head)->next;
    while (node != head) {
        auto* const registry = reinterpret_cast<volatile Registry*>(node);
        const int count = registry->record_count;
        if (index < count) {
            // The found arm deliberately repeats the native count read.
            if (index >= registry->record_count) return nullptr;
            Chunk* const chunk = registry->chunk;
            void* const records = static_cast<volatile Chunk*>(chunk)->records;
            const unsigned address = reinterpret_cast<unsigned>(records) +
                static_cast<unsigned>(index) * sizeof(Binding);
            return reinterpret_cast<volatile Binding*>(address)->entry;
        }
        Link* const next = static_cast<volatile Link*>(node)->next;
        index = static_cast<int>(static_cast<unsigned>(index) -
                                 static_cast<unsigned>(count));
        node = next;
    }
    return nullptr;
}

int TextureRecordRegistry::SetName(unsigned key, const TextureRecordName* source) {
    TextureRecordSetNameArguments arguments{key, source};
    return SetNameBorrowed(arguments);
}

int TextureRecordRegistry::SetNameBorrowed(TextureRecordSetNameArguments& arguments) {
    TextureEntry* const entry = AcquireNamedRecord(arguments.key);
    if (entry == nullptr) return 0;
    const TextureRecordName* const source = arguments.source;
    CopyNameWords(entry->name, *source);
    RehashName(*entry);
    return 1;
}

int TextureRecordRegistry::SwapNames(unsigned firstKey, unsigned secondKey) {
    TextureRecordSwapNameArguments arguments{firstKey, secondKey};
    return SwapNamesBorrowed(arguments);
}

int TextureRecordRegistry::SwapNamesBorrowed(TextureRecordSwapNameArguments& arguments) {
    TextureEntry* const first = AcquireNamedRecord(arguments.firstKey);
    TextureEntry* const second = AcquireNamedRecord(arguments.secondKey);
    if (first == nullptr || second == nullptr) return 0;
    const NameSnapshot saved = CaptureName(first->name);
    CopyNameWords(first->name, second->name);
    RehashName(*first);
    PublishSavedName(second->name, saved);
    RehashName(*second);
    return 1;
}

}  // namespace nfs::file

NFS_BIND_CODE(0x00502be0, nfs::file::TextureRecordRegistry::FindByHolder);
NFS_DIAGNOSTIC_CODE(0x00502be0, nfs::file::TextureRecordRegistry::FindByHolder);
NFS_BIND_CODE(0x00502c80, nfs::file::TextureRecordRegistry::Initialize);
NFS_DIAGNOSTIC_CODE(0x00502c80, nfs::file::TextureRecordRegistry::Initialize);
NFS_BIND_CODE(0x00502d40, nfs::file::TextureRecordRegistry::Bind);
NFS_DIAGNOSTIC_CODE(0x00502d40, nfs::file::TextureRecordRegistry::Bind);
NFS_BIND_CODE(0x00502e10, nfs::file::TextureRecordRegistry::Unbind);
NFS_DIAGNOSTIC_CODE(0x00502e10, nfs::file::TextureRecordRegistry::Unbind);
NFS_BIND_CODE(0x00502e80, nfs::file::TextureRecordRegistry::FindReady);
NFS_DIAGNOSTIC_CODE(0x00502e80, nfs::file::TextureRecordRegistry::FindReady);
NFS_BIND_CODE(0x00503600, nfs::file::TextureRecordRegistry::AtIndex);
NFS_DIAGNOSTIC_CODE(0x00503600, nfs::file::TextureRecordRegistry::AtIndex);
