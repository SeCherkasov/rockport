#include "game/attrib/database/current_database.h"
#include "game/attrib/collections/entry_table.h"
#include "game/attrib/database/database.h"
#include "core/hook.h"

namespace nfs::attrib {
namespace {
void ClearEntry(Entry* entry) {
    entry->key = 0;
    entry->payload = reinterpret_cast<unsigned>(entry);
    entry->type_index = 0;
    entry->probe = 0;
    entry->flags = 0;
}
}  // namespace

void EntryTable::Reserve(unsigned bucket_count) {
    if (bucket_count == 0) {
        return;
    }

    Entry* const old_entries = this->entries;
    const unsigned old_bucket_count = this->bucket_count;
    const unsigned bytes = bucket_count * sizeof(Entry);

    this->bucket_count = bucket_count;
    this->count = 0;
    this->max_probe = 0;
    memory::AttributeAllocation::AdjustAccountedBytes(bytes, 1);

    Entry* entries = nullptr;
    if (bytes != 0) {
        entries = static_cast<Entry*>(memory::Alloc(bytes, nullptr));
        if (entries != nullptr) {
            ClearEntry(entries);
        }
    }
    this->entries = entries;

    for (unsigned index = 1; index < this->bucket_count; ++index) {
        ClearEntry(this->entries + index);
    }

    if (old_entries == nullptr) {
        return;
    }

    for (unsigned index = 0; index < old_bucket_count; ++index) {
        Entry* const source = old_entries + index;
        if (IsOccupied(source)) {
            source->probe = 0;
            Rehash(source);
        }
    }

    const unsigned old_bytes = old_bucket_count * sizeof(Entry);
    memory::AttributeAllocation::AdjustAccountedBytes(old_bytes, 0);
    if (old_bytes != 0) {
        memory::Free(old_entries, old_bytes, nullptr);
    }
}

// Probe distances belong to buckets; clear the source payload, flags and key
// after transferring its value, while retaining its type index.
void EntryTable::Rehash(Entry* source) {
    const unsigned key = EntryKey(source);
    const unsigned home = RotateLeft(key, this->rotate) % this->bucket_count;

    unsigned probe = 0;
    const unsigned slot = FindFreeSlot(EntryKey(source), home, &probe);

    Entry* const target = this->entries + slot;
    target->key = source->key;
    target->type_index = source->type_index;
    target->payload = source->payload;
    target->flags = source->flags;

    source->payload = reinterpret_cast<unsigned>(source);
    source->flags = 0;
    source->key = 0;

    Entry* const home_entry = this->entries + home;
    if (home_entry->probe < static_cast<unsigned char>(probe)) {
        home_entry->probe = static_cast<unsigned char>(probe);
    }
    if (probe > this->max_probe) {
        this->max_probe = static_cast<unsigned short>(probe);
    }
    ++this->count;
}

unsigned EntryTable::FindFreeSlot(unsigned key, unsigned bucket, unsigned* probe) {
    *probe = 0;
    for (;;) {
        Entry* const entry = this->entries + bucket;
        if (!IsOccupied(entry)) {
            return bucket;
        }
        if (entry->key == key) {
            return ~0u;
        }
        bucket = (bucket + 1) % this->bucket_count;
        ++*probe;
    }
}

Entry* Entry::Initialize(unsigned key, unsigned type_key, unsigned payload,
                         bool rebase, unsigned char flags, unsigned base) {
    this->key = key;
    this->payload = payload;

    this->type_index = CurrentDatabase()->FindValueType(type_key)->index;
    this->flags = flags;

    if (rebase && (flags & kFlagBaseRelative) != 0) {
        this->payload = payload - base;
    }
    return this;
}

bool EntryTable::Insert(unsigned key, unsigned type_key, unsigned payload,
                        bool rebase, unsigned char flags, bool no_rehash,
                        unsigned base) {
    if (this->count == this->bucket_count) {
        Reserve(GrowBuckets(this->bucket_count));
    }

    const unsigned buckets = this->bucket_count;
    const unsigned home = RotateLeft(key, this->rotate) % buckets;

    unsigned probe = 0;
    const unsigned slot = FindFreeSlot(key, home, &probe);
    if (slot >= buckets) {
        return false;
    }

    (this->entries + slot)->Initialize(key, type_key, payload, rebase, flags, base);

    Entry* const home_entry = this->entries + home;
    if (home_entry->probe < static_cast<unsigned char>(probe)) {
        home_entry->probe = static_cast<unsigned char>(probe);
    }
    if (probe > this->max_probe) {
        this->max_probe = static_cast<unsigned short>(probe);
    }
    ++this->count;

    if (this->max_probe > kClassProbeLimit && !no_rehash) {
        Reserve(GrowBuckets(this->bucket_count));
    }
    return true;
}

}  // namespace nfs::attrib

namespace nfs::attrib {
EntryTable* EntryTable::Initialize(unsigned count, unsigned short rotation,
                                   unsigned char exactBuckets) {
    const volatile InitializeParameters arguments{count, rotation, {}, exactBuckets, {}};
    return InitializeArguments(this, &arguments);
}

EntryTable* EntryTable::InitializeArguments(EntryTable* self,
                                          const volatile InitializeParameters* arguments) {
    auto* const fields = static_cast<volatile EntryTable*>(self);
    // Rotation is held before the first store; count is read after that store.
    const unsigned short rotation = arguments->rotation;
    fields->rotate = rotation;
    const unsigned count = arguments->count;
    fields->entries = nullptr;
    fields->bucket_count = 0;
    fields->count = 0;
    fields->max_probe = 0;
    if (count != 0) {
        // Native reads only the low byte, after publishing the empty table.
        const unsigned char exactBuckets = arguments->exactBuckets;
        unsigned buckets = count;
        if (exactBuckets == 0) {
            buckets = ((((count * 5u - 5u) << 2) >> 4) + 3u) & ~3u;
        }
        self->Reserve(buckets);
    }
    return self;
}

EntryTable* NFS_THISCALL EntryTable::InitializeStorage(EntryTable*, unsigned,
                                                     unsigned short, unsigned char) {
    asm volatile(
        "leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $12\n\t"
        :: [body] "i"(&EntryTable::InitializeArguments) : "memory");
}
}  // namespace nfs::attrib

NFS_BIND_CODE(0x00457330, nfs::attrib::EntryTable::InitializeStorage);
NFS_DIAGNOSTIC_CODE(0x00457330, nfs::attrib::EntryTable::InitializeStorage);
