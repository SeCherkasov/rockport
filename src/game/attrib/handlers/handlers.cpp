#include "game/attrib/database/current_database.h"
#include "game/attrib/images/chunk_image.h"

#include "core/hook.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "game/attrib/database/database.h"

// The three type handlers, all but their loading slot.
//
// An attribute file exports three kinds of object — the database, classes,
// collections — and the registry keeps one handler for each. A handler holds
// no state at all: it is four bytes, a vtable pointer and nothing else, and
// every one of its methods gets the image and the export's key as arguments
// and works entirely through them. `this` is read in none of the nine
// functions here.
//
// The vtable has four slots:
//
//   0  load     build the object from the bytes the file carried
//   1  in use   is anyone besides this image still holding it?
//   2  notify   the image is about to be unloaded
//   3  unload   give up this image's own hold on the object
//
// Slot 0 is the one piece not restored yet; the other three are below.
//
// Slots 2 and 3 are two passes over the same export table, in the same
// descending order, and the split between them is not cosmetic. Slot 3 queues
// an object for destruction only when its reference count has come down to
// one — the image's own. A collection that another collection of the same file
// points at is holding two, so slot 3 would decrement it and walk away, and
// the object would never be destroyed at all. Slot 2 is what prevents that: it
// makes every collection let go of the values it holds, which drops all the
// cross-references inside the file, so that by the time slot 3 runs each
// object really is down to the one reference the export table owns.

namespace nfs::attrib {
namespace {

// Which export a key names. A linear search, and a miss answers with an index
// of one past the end, which the bounds test below turns into -1.
unsigned FindExport(const ChunkImage* image, unsigned key) {
    const unsigned* const keys = image->export_keys;
    const unsigned count = image->export_count;
    unsigned index = 0;
    while (index < count && keys[index] != key) {
        ++index;
    }
    return index < count ? index : ~0u;
}

// The export at an index, with the wrap left in.
//
// Five functions in the original follow a failed search straight into this
// without a check, and -1 scaled by the sixteen-byte stride reads the entry
// just before the export array — which is the last import slot, live memory
// that happens to be laid out there. It cannot be reached with a key that came
// out of this image's own table, which is the only kind any caller has. The
// arithmetic is unsigned so the wrap is defined and lands on the same address
// the original computes.
ChunkEntry* ExportAt(ChunkImage* image, unsigned index) {
    return reinterpret_cast<ChunkEntry*>(reinterpret_cast<char*>(image->exports) +
                                         index * sizeof(ChunkEntry));
}

void* ExportedObject(ChunkImage* image, const unsigned* key) {
    return ExportAt(image, FindExport(image, *key))->object;
}

// A counter inside an exported object, at an offset that depends on which kind
// of object it is.
unsigned& CountAt(void* object, unsigned offset) {
    return *reinterpret_cast<unsigned*>(static_cast<char*>(object) + offset);
}

// Class objects count their references at +0x04 and queue on Root() +0x44;
// collections at +0x1C — Collection::ref_count — and on Root() +0x38. The two
// unload slots in the original are the same function with those three
// constants substituted, instruction for instruction.
constexpr unsigned kClassRefCount = 0x04;
constexpr unsigned kCollectionRefCount = 0x1c;

// The database object's own +0x10 is not a reference count at all: it is the
// live entry count of the class table that starts at Root() +0x08. It answers
// the in-use question anyway, and for the same reason — a database with
// classes still registered in it is a database somebody is still using.
constexpr unsigned kDatabaseClassCount = 0x10;

// Slot 1 in general: find the export, and if it exists ask whether its counter
// is above the threshold. The threshold is one for objects whose count
// includes the image's own reference, zero for the database, whose field
// counts something else entirely.
bool InUse(ChunkImage* image, const unsigned* key, unsigned offset,
           unsigned threshold) {
    void* const object = ExportedObject(image, key);
    if (object == nullptr) {
        return false;
    }
    return threshold < CountAt(object, offset);
}

// Slot 3 in general, for the two kinds that are counted.
void ReleaseExport(ChunkImage* image, const unsigned* key, unsigned offset,
                   unsigned queue_offset) {
    void* const object = ExportedObject(image, key);
    if (object == nullptr) {
        return;
    }

    // The export goes first, so that nothing can find the object through this
    // image again even if the destruction is only queued.
    image->SetExport(key, nullptr, 0);

    unsigned& references = CountAt(object, offset);
    if (references > 1) {
        --references;
        return;
    }
    references = 0;
    QueueForDestroy(object, reinterpret_cast<List*>(database::Root() + queue_offset));
}

}  // namespace

// ---- slot 1: is this export still wanted? -------------------------------
//
// Nothing in the retail build asks. The only caller is 0x00457890, reached
// only from 0x00457950, and 0x00457950 has no callers at all and appears in no
// vtable — the whole chain is what is left of an editor or debug build. The
// slots are restored regardless, because a vtable with a hole in it is worse
// than dead code in it.

bool NFS_THISCALL ChunkType_DatabaseInUse(void*, ChunkImage* image, const unsigned*,
                                const unsigned* key) {
    return InUse(image, key, kDatabaseClassCount, 0);
}

bool NFS_THISCALL ChunkType_ClassInUse(void*, ChunkImage* image, const unsigned*,
                             const unsigned* key) {
    return InUse(image, key, kClassRefCount, 1);
}

bool NFS_THISCALL ChunkType_CollectionInUse(void*, ChunkImage* image, const unsigned*,
                                  const unsigned* key) {
    return InUse(image, key, kCollectionRefCount, 1);
}

// ---- slot 2: the image is going away ------------------------------------
//
// Two of the three have nothing to do. A database and a class hold no values
// of their own; only a collection does, and only a collection has a body here.

void NFS_THISCALL ChunkType_DatabaseNotifyUnload(void*, ChunkImage*, const unsigned*,
                                       const unsigned*) {}

void NFS_THISCALL ChunkType_ClassNotifyUnload(void*, ChunkImage*, const unsigned*,
                                    const unsigned*) {}

// Note what this one does not do: it leaves the export in place. Slot 3 has to
// find the same object again on the second pass, so clearing it here would
// lose it.
void NFS_THISCALL ChunkType_CollectionNotifyUnload(void*, ChunkImage* image,
                                         const unsigned*, const unsigned* key) {
    void* const object = ExportedObject(image, key);
    if (object != nullptr) {
        static_cast<Collection*>(object)->ReleaseValues();
    }
}

// ---- slot 3: give up this image's hold ----------------------------------

void NFS_THISCALL ChunkType_ClassUnloadExport(void*, ChunkImage* image, const unsigned*,
                                    const unsigned* key) {
    ReleaseExport(image, key, kClassRefCount, database::kClassQueue);
}

void NFS_THISCALL ChunkType_CollectionUnloadExport(void*, ChunkImage* image,
                                         const unsigned*, const unsigned* key) {
    ReleaseExport(image, key, kCollectionRefCount, database::kQueue);
}

// The database's is a different function, not a substitution of the same one.
// The database is one per image and its "object" is the image itself: the load
// slot took a reference on the image at 0x0045AD98 because the database's data
// lives inside the image's buffer, and this gives that reference back.
//
// The flush comes first and it has to. Everything queued by the passes before
// this one — every collection, every class — is still waiting, and destroying
// a collection reads the database singleton (0x0045A11A, 0x0045A14C). The last
// thing the function does is ask for the singleton itself to be torn down, so
// this is the last moment at which draining the queues is still possible.
//
// Because the database is the first export in the file and the passes run
// backwards, this runs last of all, which is what makes that ordering work.
void NFS_THISCALL DatabaseUnloadExport(void*, ChunkImage* image,
                                       const unsigned*, const unsigned* key) {
    CurrentDatabase()->Flush();
    image->SetExport(key, nullptr, 0);

    // An inlined NoExportsResolved sits here in the original, at 0x0045C630,
    // and the instruction after it overwrites its result. The same dead assert
    // is inlined in Destruct; see the note there.

    image->ReleaseReference();

    // Not a teardown, a request for one. The next flush picks the flag up,
    // destroys the singleton and clears it — and the next flush is the one in
    // Unload, three instructions after the loop that called this.
    *database::kShutdownRequested = true;
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x00455a20, nfs::attrib::ChunkType_DatabaseInUse);
NFS_DIAGNOSTIC_CODE(0x00455a20, nfs::attrib::ChunkType_DatabaseInUse);
NFS_BIND_CODE(0x00455a80, nfs::attrib::ChunkType_ClassInUse);
NFS_DIAGNOSTIC_CODE(0x00455a80, nfs::attrib::ChunkType_ClassInUse);
NFS_BIND_CODE(0x00455ae0, nfs::attrib::ChunkType_CollectionInUse);
NFS_DIAGNOSTIC_CODE(0x00455ae0, nfs::attrib::ChunkType_CollectionInUse);

NFS_BIND_CODE(0x00454580, nfs::attrib::ChunkType_DatabaseNotifyUnload);
NFS_DIAGNOSTIC_CODE(0x00454580, nfs::attrib::ChunkType_DatabaseNotifyUnload);
NFS_BIND_CODE(0x004545a0, nfs::attrib::ChunkType_ClassNotifyUnload);
NFS_DIAGNOSTIC_CODE(0x004545a0, nfs::attrib::ChunkType_ClassNotifyUnload);
NFS_BIND_CODE(0x00458600, nfs::attrib::ChunkType_CollectionNotifyUnload);
NFS_DIAGNOSTIC_CODE(0x00458600, nfs::attrib::ChunkType_CollectionNotifyUnload);

NFS_BIND_CODE(0x0045c610, nfs::attrib::DatabaseUnloadExport);
NFS_DIAGNOSTIC_CODE(0x0045c610, nfs::attrib::DatabaseUnloadExport);
NFS_BIND_CODE(0x0045a310, nfs::attrib::ChunkType_ClassUnloadExport);
NFS_DIAGNOSTIC_CODE(0x0045a310, nfs::attrib::ChunkType_ClassUnloadExport);
NFS_BIND_CODE(0x0045a3a0, nfs::attrib::ChunkType_CollectionUnloadExport);
NFS_DIAGNOSTIC_CODE(0x0045a3a0, nfs::attrib::ChunkType_CollectionUnloadExport);
