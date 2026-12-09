#include "core/hook.h"
#include "core/original.h"

#include "game/attrib/instances/attrib.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
}  // namespace nfs::attrib



// 0x00459250 -- the copy constructor of an attribute collection. It sits in
// this batch rather than in src/game/attrib because the batch was cut by
// address; everything it calls is already named there, and the five names in
// the comments below are the database's, not guesses.

namespace nfs::attrib {
namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
inline const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(
        reinterpret_cast<const char*>(self) + offset);
}

// A slot of the source table is twelve bytes: a key at +0x00, a link at +0x04
// that points at the slot itself when the slot stands for nothing, and a word
// at +0x08 whose top byte carries the flags.
constexpr unsigned kSlotSize = 0xcu;

inline bool SlotIsEmpty(const unsigned char* slot) {
    return (At<unsigned char>(slot, 0xb) & 0x10u) == 0 &&
           At<unsigned>(slot, 0x4) == reinterpret_cast<unsigned>(slot);
}

}  // namespace

// 0x00459250. Builds one collection out of another: the header is copied
// field by field, the collection registers itself with the table its owner
// keeps at +0x08 of +0x1C, the owner's and the parent's reference counts go
// up, the instance data is copied, and then every slot of the source that
// stands for something is added and its value copied over.
//
// Two things in the original are not written out here because they cannot
// happen. The store of nought into `edi` at 0x00459352 is reached only when
// the very test just above it went the other way -- MSVC inlined the same
// helper twice and folded neither -- so it is dead. And the leading run of
// empty slots is skipped by the same loop that skips the run after each slot
// that was processed; the original spells it twice.
//
// The count and the table base are read again after every slot, not once at
// the top. Attrib_AddAttribute can grow the collection, and the original asks
// again for that reason; so does this.
//
// The reserve threshold is the original's arithmetic and not a simplification
// of it: `((used * 5) << 2) >> 4` rounded up to a multiple of four. Written as
// `used * 5 / 4` it would differ wherever `used * 20` runs over a word, which
// is the case the original's shifts answer differently.
//
// The exception frame is not reproduced, for the reason given in entrytable.cpp.
void* NFS_THISCALL Attrib_Collection_CopyCtor_Dead(void* self, void* source,
                                                  void* context) {
    At<unsigned>(self, 0x0) = 0;
    At<unsigned>(self, 0x4) = 0;
    At<unsigned>(self, 0x8) = 0;
    At<unsigned short>(self, 0xc) = 0;
    At<unsigned short>(self, 0xe) = At<unsigned short>(source, 0xe);
    At<unsigned>(self, 0x10) = At<unsigned>(source, 0x10);

    void* const owner = reinterpret_cast<void*>(At<unsigned>(source, 0x14));
    At<unsigned>(self, 0x14) = reinterpret_cast<unsigned>(owner);
    At<unsigned>(self, 0x18) = 0;
    At<unsigned>(self, 0x1c) = 1;
    At<unsigned>(self, 0x20) = reinterpret_cast<unsigned>(context);
    At<unsigned>(self, 0x24) = 0;
    At<unsigned>(self, 0x28) = 0;

    IndexTable* const table = database::ClassCollectionTable(owner);
    table->Insert(reinterpret_cast<unsigned>(context), reinterpret_cast<unsigned>(self),
                  kCollectionProbeLimit);

    if ((table->max_probe & 0xfffffffeu) > 0x50u) {
        const unsigned used = table->bucket_count;
        const unsigned want = (((used * 5u) << 2) >> 4) + 3u;
        table->Reserve(want & 0xfffffffcu, kCollectionProbeLimit);
    }

    ++At<int>(reinterpret_cast<void*>(At<unsigned>(self, 0x14)), 0x4);
    const unsigned parent = At<unsigned>(self, 0x10);
    if (parent != 0) {
        ++At<int>(reinterpret_cast<void*>(parent), 0x1c);
    }

    At<unsigned>(self, 0x18) = reinterpret_cast<Class*>(At<unsigned>(self, 0x14))->CopyInstanceData(
        At<unsigned>(source, 0x18));

    unsigned count = At<unsigned>(source, 0x4);
    unsigned index = 0;
    if (count != 0) {
        const unsigned char* slot =
            reinterpret_cast<const unsigned char*>(At<unsigned>(source, 0x0));
        while (SlotIsEmpty(slot)) {
            ++index;
            slot += kSlotSize;
            if (index >= count) {
                break;
            }
        }
    }

    while (index < count) {
        unsigned char* const slot =
            reinterpret_cast<unsigned char*>(At<unsigned>(source, 0x0)) +
            index * kSlotSize;
        if (SlotIsEmpty(slot)) {
            break;
        }

        const unsigned char flags = At<unsigned char>(slot, 0xb);
        const bool marked = (flags & 0x10u) != 0;
        const bool alone =
            At<unsigned>(slot, 0x4) == reinterpret_cast<unsigned>(slot);

        unsigned kind;
        if (!marked && alone) {
            kind = 0;
        } else if ((flags & 0x2u) == 0) {
            kind = 1;
        } else {
            unsigned where = At<unsigned>(slot, 0x4);
            if (marked) {
                where += At<unsigned>(source, 0x18);
            }
            kind = At<unsigned short>(reinterpret_cast<void*>(where), 0x2);
        }

        const unsigned key =
            (!marked && alone) ? 0u : At<unsigned>(slot, 0x0);

        if (static_cast<Collection*>(self)->AddAttribute(key, kind)) {
            // Both are read again: the call above may have moved the slot's
            // contents, and the original reads them again for that reason.
            const bool still_marked =
                (At<unsigned char>(slot, 0xb) & 0x10u) != 0;
            const bool still_alone =
                At<unsigned>(slot, 0x4) == reinterpret_cast<unsigned>(slot);
            const unsigned linked =
                (still_marked || !still_alone) ? At<unsigned>(slot, 0x0) : 0u;
            Collection::CopyAttributeValue(static_cast<Collection*>(self), linked,
                                           static_cast<Collection*>(source));
        }

        count = At<unsigned>(source, 0x4);
        unsigned next = index + 1;
        if (next < count) {
            const unsigned char* ahead =
                reinterpret_cast<const unsigned char*>(
                    At<unsigned>(source, 0x0)) +
                next * kSlotSize;
            while (SlotIsEmpty(ahead)) {
                ++next;
                ahead += kSlotSize;
                if (next >= count) {
                    break;
                }
            }
        }
        index = next;
    }

    return self;
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x00459250, nfs::attrib::Attrib_Collection_CopyCtor_Dead);
NFS_DIAGNOSTIC_CODE(0x00459250, nfs::attrib::Attrib_Collection_CopyCtor_Dead);
