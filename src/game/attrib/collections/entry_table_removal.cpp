#include "game/attrib/collections/entry_table.h"

namespace nfs::attrib {

unsigned EntryTable::Repair(unsigned home, unsigned hole) {
    const unsigned buckets = this->bucket_count;

    // Both arguments the same, and the slot's own bucket empty: it belongs to
    // somebody else's run. Walk forward from as far back as any run could
    // start and take the first bucket whose run reaches this far.
    if (home == hole && this->entries[hole].probe == 0) {
        unsigned remaining = this->max_probe;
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

    // Move the far end of the run down into the hole. Everything the slot
    // holds moves — key, type index, payload and flags — and the probe count
    // stays behind, because it is a property of the bucket rather than of what
    // sits in it.
    if (hole != last) {
        Entry* const from = &this->entries[last];
        Entry* const to = &this->entries[hole];
        to->key = from->key;
        to->type_index = from->type_index;
        to->payload = from->payload;
        to->flags = from->flags;
        from->payload = reinterpret_cast<unsigned>(from);
        from->flags = 0;
        from->key = 0;
    }

    // The new run length: the farthest offset still holding a key that maps
    // back to this bucket. Offset zero is not looked at, so a run of one
    // collapses to nothing.
    unsigned new_run = 0;
    for (unsigned offset = 1; offset < run; ++offset) {
        const Entry* const entry = &this->entries[(home + offset) % buckets];
        const unsigned key = EntryKey(entry);
        if (RotateLeft(key, this->rotate) % buckets == home) {
            new_run = offset;
        }
    }
    this->entries[home].probe = static_cast<unsigned char>(new_run);

    // And if that was the longest run in the table, the figure the table keeps
    // is now wrong. Three tests stand in front of the rescan; the last is the
    // real one, the other two are cheap ways of noticing nothing can have
    // changed.
    const unsigned longest = this->max_probe;
    if (run == longest && this->entries[hole].probe < longest && new_run < run) {
        this->max_probe = 0;
        for (unsigned index = 0; index < this->bucket_count; ++index) {
            // Stop as soon as the old figure is reached: nothing can beat it,
            // since it was the maximum a moment ago.
            if (this->max_probe >= longest) {
                break;
            }
            const unsigned probe = this->entries[index].probe;
            if (probe > this->max_probe) {
                this->max_probe = static_cast<unsigned short>(probe);
            }
        }
    }
    return last;
}

void* EntryTable::Take(Entry* entry, unsigned base, bool repair) {
    const unsigned char flags = entry->flags;
    const bool rebase = (flags & kFlagBaseRelative) != 0;
    const unsigned key = EntryKey(entry);

    void* value;
    if ((flags & kFlagInline) != 0) {
        value = &entry->payload;
    } else if (rebase) {
        value = reinterpret_cast<void*>(entry->payload + base);
    } else {
        value = reinterpret_cast<void*>(entry->payload);
    }

    // Removal rereads this byte after repair; taking alone does not clear it.
    entry->payload = reinterpret_cast<unsigned>(entry);
    entry->key = 0;
    --this->count;

    if (!repair) {
        entry->probe = 0;
        return value;
    }

    const unsigned index = static_cast<unsigned>(entry - this->entries);
    unsigned hole = Repair(RotateLeft(key, this->rotate) % this->bucket_count, index);
    // Each move leaves a fresh hole where it took the entry from, and that
    // hole goes straight back in with both arguments the same — which is what
    // tells the repair to work out for itself which run the slot is part of.
    while (hole < this->bucket_count) {
        hole = Repair(hole, hole);
    }
    return value;
}

}  // namespace nfs::attrib
