#include "game/attrib/instances/attrib.h"

namespace nfs::attrib {
namespace {
bool Occupied(const IndexEntry* entry) {
    return entry->payload != reinterpret_cast<unsigned>(entry);
}
}  // namespace

// A free slot points at itself. Probe distances belong to buckets, so erasing
// an entry moves only its key and payload while repairing the bucket runs.
bool IndexTable::Insert(unsigned key, unsigned payload, unsigned probeLimit) {
    if (this->count == this->bucket_count) {
        Reserve(GrowBuckets(this->bucket_count), probeLimit);
    }

    const unsigned buckets = this->bucket_count;
    const unsigned home = key % buckets;
    unsigned bucket = home;
    unsigned distance = 0;

    while (Occupied(&this->entries[bucket])) {
        if (this->entries[bucket].key == key) {
            return false;
        }
        bucket = (bucket + 1) % buckets;
        ++distance;
    }

    IndexEntry* const entry = &this->entries[bucket];
    if (reinterpret_cast<unsigned>(entry) != 0) {
        entry->key = key;
        entry->payload = payload;
    }

    IndexEntry* const home_entry = &this->entries[home];
    if (home_entry->probe < distance) {
        home_entry->probe = distance;
    }

    if (distance > (this->max_probe >> 1)) {
        this->max_probe = (this->max_probe & 1u) | (distance << 1);
    }
    ++this->count;
    return true;
}

void IndexTable::Rebuild(IndexEntry* old_entries, unsigned old_bucket_count,
                         bool free_old, unsigned probeLimit) {
    for (unsigned index = 0; index < this->bucket_count; ++index) {
        auto* const entry = this->entries + index;
        if (reinterpret_cast<unsigned>(entry) != 0) {
            entry->key = 0;
            entry->payload = reinterpret_cast<unsigned>(entry);
            entry->probe = 0;
        }
    }

    if (old_entries == nullptr) {
        return;
    }

    for (unsigned index = 0; index < old_bucket_count; ++index) {
        IndexEntry* const entry = old_entries + index;
        if (Occupied(entry)) {
            Insert(entry->key, entry->payload, probeLimit);
        }
    }

    if (free_old) {
        memory::Free(old_entries, old_bucket_count * sizeof(IndexEntry), nullptr);
    }
}

void IndexTable::Reserve(unsigned bucket_count, unsigned probeLimit) {
    if (bucket_count == 0) {
        return;
    }

    unsigned flag = this->max_probe & 1u;
    for (;;) {
        const unsigned old_bucket_count = this->bucket_count;
        IndexEntry* const old_entries = this->entries;

        this->bucket_count = bucket_count;
        this->count = 0;
        this->max_probe = flag;
        this->entries = static_cast<IndexEntry*>(
            memory::Alloc(bucket_count * sizeof(IndexEntry), nullptr));

        Rebuild(old_entries, old_bucket_count, true, probeLimit);

        if ((this->max_probe & ~1u) <= probeLimit * 2) {
            return;
        }
        ++bucket_count;
        flag = this->max_probe & 1u;
    }
}

bool IndexTable::Add(unsigned key, unsigned payload, unsigned probeLimit) {
    const bool inserted = Insert(key, payload, probeLimit);
    if ((this->max_probe & ~1u) > probeLimit * 2) {
        Reserve(GrowBuckets(this->bucket_count), probeLimit);
    }
    return inserted;
}

void IndexTable::Adopt(IndexEntry* borrowed, unsigned size_in_bytes) {
    const bool free_old = (this->max_probe & 1u) == 0;
    const unsigned flag = this->max_probe & 1u;

    IndexEntry* const old_entries = this->entries;
    const unsigned old_bucket_count = this->bucket_count;

    this->count = 0;
    this->max_probe = flag;
    this->bucket_count = size_in_bytes / sizeof(IndexEntry);

    if (borrowed != nullptr) {
        this->max_probe = flag | 1u;
        this->entries = borrowed;
    } else {
        this->max_probe = flag & ~1u;
        this->entries = static_cast<IndexEntry*>(
            memory::Alloc(this->bucket_count * sizeof(IndexEntry), nullptr));
    }

    Rebuild(old_entries, old_bucket_count, free_old, kCollectionProbeLimit);
}

unsigned IndexTable::Repair(unsigned home, unsigned hole) {
    const unsigned buckets = this->bucket_count;

    if (home == hole && this->entries[hole].probe == 0) {
        unsigned remaining = this->max_probe >> 1;
        unsigned bucket = (buckets - remaining + hole) % buckets;
        while (this->entries[bucket].probe < remaining) {
            if (remaining == 0) {
                break;
            }
            bucket = (bucket + 1) % buckets;
            --remaining;
        }
        if (remaining == 0) {
            return ~0u;
        }
        home = bucket;
    }

    const unsigned run = this->entries[home].probe;
    const unsigned last = (home + run) % buckets;

    if (hole != last) {
        this->entries[hole].key = this->entries[last].key;
        this->entries[hole].payload = this->entries[last].payload;
        this->entries[last].key = 0;
        this->entries[last].payload =
            reinterpret_cast<unsigned>(&this->entries[last]);
    }

    unsigned new_run = 0;
    for (unsigned offset = 1; offset < run; ++offset) {
        const IndexEntry* const entry = &this->entries[(home + offset) % buckets];
        const unsigned key = Occupied(entry) ? entry->key : 0;
        if (key % buckets == home) {
            new_run = offset;
        }
    }
    this->entries[home].probe = new_run;

    const unsigned longest = this->max_probe >> 1;
    if (run == longest && this->entries[hole].probe < longest && new_run < run) {
        this->max_probe &= 1u;
        for (unsigned index = 0; index < this->bucket_count; ++index) {
            if ((this->max_probe >> 1) >= longest) {
                break;
            }
            const unsigned probe = this->entries[index].probe;
            if (probe > (this->max_probe >> 1)) {
                this->max_probe = (probe << 1) | (this->max_probe & 1u);
            }
        }
    }
    return last;
}

unsigned IndexTable::Erase(unsigned index) {
    if (index >= this->bucket_count) {
        return 0;
    }
    IndexEntry* const entry = &this->entries[index];
    if (!Occupied(entry)) {
        return 0;
    }

    const unsigned payload = entry->payload;
    const unsigned key = entry->key;

    entry->key = 0;
    entry->payload = reinterpret_cast<unsigned>(entry);
    --this->count;

    unsigned hole = Repair(key % this->bucket_count, index);
    while (hole < this->bucket_count) {
        hole = Repair(hole, hole);
    }
    return payload;
}

IndexTable* IndexTable::Initialize(unsigned bucket_count, unsigned probeLimit) {
    this->entries = nullptr;
    this->bucket_count = 0;
    this->count = 0;
    this->max_probe = 0;
    if (bucket_count != 0) {
        Reserve(bucket_count, probeLimit);
    }
    return this;
}

}  // namespace nfs::attrib
