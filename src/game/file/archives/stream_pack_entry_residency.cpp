#include "core/hook.h"
#include "game/file/archives/stream_pack_loader_state.h"
#include "game/file/archives/sorted_record_table.h"
#include "game/file/archives/stream_pack_entry_residency.h"
#include "game/file/archives/archive_decode_cohort.h"

#include "game/file/archives/stream_pack_registry.h"
#include "core/original_data/shared/objects.h"
#include <cstddef>

namespace nfs::memory {
void HeapFree(void* block);
}
namespace nfs::file {

// 500fd0 reloads the physical keys argument on each turn; 501036 reloads
// the count after every callback path. Either cell may alias entry data.
struct __attribute__((may_alias)) StreamEntryReleaseArguments {
    const unsigned* volatile keys;
    volatile int count;
};
static_assert(sizeof(StreamEntryReleaseArguments) == 8);
static_assert(offsetof(StreamEntryReleaseArguments, count) == 4);

namespace {

using UnloadCallback = void(void* data, void* entry, void* pack);
struct __attribute__((may_alias)) ResidentEntry {
    volatile unsigned key;
    unsigned char unk_04[4];
    volatile unsigned byte_count;
    unsigned char unk_0c[5];
    volatile unsigned char flags;
    volatile unsigned short references;
    void* volatile data;
};
struct __attribute__((may_alias)) ResidentPack {
    unsigned char unk_00[0xe];
    volatile unsigned char loading;
    unsigned char unk_0f[0x15];
    ResidentEntry* volatile records;
    volatile int record_count;
    unsigned char unk_2c[4];
    volatile unsigned entry_count;
    volatile unsigned byte_count;
};
struct __attribute__((may_alias)) ResidencyLoader {
    volatile unsigned alignment;
    unsigned char unk_04[4];
    UnloadCallback* volatile unload;
    unsigned char unk_0c[0x24];
    volatile unsigned entry_count;
    volatile unsigned byte_count;
};
static_assert(sizeof(unsigned) == 4);
static_assert(sizeof(ResidentEntry) == 0x18);
static_assert(sizeof(ResidentPack) == 0x38);
static_assert(sizeof(ResidencyLoader) == 0x38);
static_assert(offsetof(ResidentEntry, byte_count) == 8);
static_assert(offsetof(ResidentEntry, flags) == 0x11);
static_assert(offsetof(ResidentEntry, references) == 0x12);
static_assert(offsetof(ResidentEntry, data) == 0x14);
static_assert(offsetof(ResidentPack, loading) == 0xe);
static_assert(offsetof(ResidentPack, records) == 0x24);
static_assert(offsetof(ResidentPack, record_count) == 0x28);
static_assert(offsetof(ResidentPack, entry_count) == 0x30);
static_assert(offsetof(ResidentPack, byte_count) == 0x34);
static_assert(offsetof(ResidencyLoader, unload) == 8);
static_assert(offsetof(ResidencyLoader, entry_count) == 0x30);
static_assert(offsetof(ResidencyLoader, byte_count) == 0x34);

ResidentEntry* FindEntry(ResidentPack& pack, unsigned key) {
    if (pack.loading != 0) return nullptr;
    ResidentEntry* const records = pack.records;
    if (records == nullptr) return nullptr;
    return static_cast<ResidentEntry*>(
        ::nfs::file::SortedRecordTable::FindFirst(
            key, records, pack.record_count, 0, 0x18));
}

void RemoveResidentAccounting(ResidencyLoader& loader, ResidentPack& pack,
                               ResidentEntry& entry) {
    // Snapshot both counters before publishing the count. The entry size is
    // read after that publication, twice: all three views may alias.
    const unsigned packCount = pack.entry_count;
    const unsigned packBytes = pack.byte_count;
    pack.entry_count = packCount - 1u;
    pack.byte_count = packBytes - entry.byte_count;
    const unsigned loaderCount = loader.entry_count;
    const unsigned loaderBytes = loader.byte_count;
    loader.entry_count = loaderCount - 1u;
    loader.byte_count = loaderBytes - entry.byte_count;
}

void DropReference(void* self, ResidentPack& pack, unsigned key) {
    ResidentEntry* const entry = FindEntry(pack, key);
    if (entry == nullptr) return;
    entry->references = static_cast<unsigned short>(entry->references - 1u);
    if (entry->references != 0) return;
    const unsigned char flags = entry->flags;
    if ((flags & 0x10u) != 0) {
        entry->flags = static_cast<unsigned char>(flags | 0x20u);
        return;
    }
    StreamPackEntryResidency::UnloadResidentData(self, &pack, entry);
}
}  // namespace

void NFS_THISCALL StreamPackEntryResidency::UnloadResidentData(
    void* self, void* pack, void* entry) {
    ArchiveDecodeCohort::CancelOwner(entry);
    auto& loader = *static_cast<ResidencyLoader*>(self);
    auto& loaded = *static_cast<ResidentPack*>(pack);
    auto& record = *static_cast<ResidentEntry*>(entry);
    if ((record.flags & 0x20u) == 0) {
        const unsigned mask = loader.alignment - 1u;
        void* const data = reinterpret_cast<void*>(
            (reinterpret_cast<::nfs::Address>(record.data) + mask) & ~mask);
        loader.unload(data, entry, pack);
    }
    // The callback owns this pointer until it returns. Free its current value.
    ::nfs::Named<void(void*)>(&::nfs::memory::HeapFree)(record.data);
    record.data = nullptr;
    RemoveResidentAccounting(loader, loaded, record);
}

void NFS_THISCALL StreamPackEntryResidency::ReleaseReference(
    void* self, unsigned key, void* pack) {
    if (key == 0) return;
    if (pack == nullptr) {
        pack = StreamPackRegistry::FindByKeyThenPromote(self, key);
        if (pack == nullptr) return;
    }
    DropReference(self, *static_cast<ResidentPack*>(pack), key);
}

int NFS_THISCALL StreamPackEntryResidency::ReleaseReferences(
    void* self, const unsigned* keys, int count) {
    StreamEntryReleaseArguments arguments{keys, count};
    return ReleaseReferencesBorrowed(self, arguments);
}

// Preserve the actual native S4/S8 cells through callback-driven changes.
__attribute__((naked, noinline)) int NFS_THISCALL
StreamPackEntryResidency::ReleaseReferencesNative(
    void*, const unsigned*, int) {
    asm volatile("lea 4(%%esp),%%eax\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\t"
                 "lea 8(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
                 "ret $8"
                 :: "i"(&StreamPackEntryResidency::ReleaseReferencesEntry));
}

int StreamPackEntryResidency::ReleaseReferencesEntry(
    void* self, StreamEntryReleaseArguments* arguments) {
    return ReleaseReferencesBorrowed(self, *arguments);
}

int StreamPackEntryResidency::ReleaseReferencesBorrowed(
    void* self, StreamEntryReleaseArguments& arguments) {
    int count = arguments.count;
    if (count <= 0) return count;
    int index = 0;
    do {
        const unsigned* const keys = arguments.keys;
        unsigned key;
        // A preceding callback may have changed the next key's storage.
        __builtin_memcpy(&key, keys + index, sizeof(key));
        if (key != 0) {
            void* const pack = StreamPackRegistry::FindByKeyThenPromote(self, key);
            if (pack != nullptr)
                DropReference(self, *static_cast<ResidentPack*>(pack), key);
        }
        count = arguments.count;
        ++index;
    } while (index < count);
    return count;
}

int StreamPackEntryResidency::ReleaseSolidReferences(
    const unsigned* keys, int count) {
    return ReleaseReferences(StreamPackLoaderState::Solid(), keys, count);
}

int StreamPackEntryResidency::ReleaseTextureReferences(
    const unsigned* keys, int count) {
    return ReleaseReferences(StreamPackLoaderState::Texture(), keys, count);
}

void NFS_THISCALL StreamPackEntryResidency::ReleasePackEntries(
    void* self, const char* name) {
    auto* const pack = static_cast<ResidentPack*>(
        StreamPackRegistry::FindByNameThenPromote(self, name));
    if (pack == nullptr) return;
    int count = pack->record_count;
    ::nfs::Address cursor = reinterpret_cast<::nfs::Address>(pack->records);
    if (count <= 0) return;
    do {
        auto* const entry = reinterpret_cast<ResidentEntry*>(cursor);
        if (entry->data != nullptr) {
            const unsigned key = entry->key;
            entry->references = 1u;
            // Repeat the pack guard and key lookup, as the native operation
            // does; this may select a different record than the cursor.
            ReleaseReference(self, key, pack);
        }
        cursor += 0x18u;
    } while (--count != 0);
}

void StreamPackEntryResidency::ReleaseTexturePackEntries(const char* name) {
    ReleasePackEntries(StreamPackLoaderState::Texture(), name);
}
}  // namespace nfs::file

NFS_BIND_CODE(0x004fb530, nfs::file::StreamPackEntryResidency::UnloadResidentData);
NFS_DIAGNOSTIC_CODE(0x004fb530, nfs::file::StreamPackEntryResidency::UnloadResidentData);
NFS_BIND_CODE(0x00500f40, nfs::file::StreamPackEntryResidency::ReleaseReference);
NFS_DIAGNOSTIC_CODE(0x00500f40, nfs::file::StreamPackEntryResidency::ReleaseReference);
NFS_BIND_CODE(0x00500fc0, nfs::file::StreamPackEntryResidency::ReleaseReferencesNative);
NFS_DIAGNOSTIC_CODE(0x00500fc0, nfs::file::StreamPackEntryResidency::ReleaseReferencesNative);
