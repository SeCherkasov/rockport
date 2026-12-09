#pragma once

#include "game/attrib/database/current_database.h"

#include <cstddef>

#include "core/original.h"
#include "game/memory/legacy/memory.h"
#include "game/stl/trees/tree.h"
#include "game/anim/original_data/objects.h"
#include "game/attrib/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// The attribute database singleton.
//
// Layouts are shared with loaded attribute images and native callbacks.
// Unknown storage remains explicit; operations belong to the owning records.

namespace nfs::attrib {

struct Collection;
struct Class;

// Table entry of the database's own hash tables, 12 bytes. Plainer than the
// Entry of a Collection: no flags, and the probe limit is a whole dword.
struct IndexEntry {
    unsigned key;      // +0x00
    unsigned payload;  // +0x04  points at the entry itself while the slot is free
    unsigned probe;    // +0x08  how far probing may run from this bucket
};

// Header of those tables, 16 bytes. The first three fields line up with
// Collection, which is why the same "is it empty" test works on both.
struct IndexTable {
    IndexEntry* entries;      // +0x00
    unsigned    bucket_count; // +0x04
    unsigned    count;        // +0x08  live entries; the table grows when this
                              //        reaches bucket_count
    unsigned    max_probe;    // +0x0c  the longest probe run in the table,
                              //        shifted up by one. Bit 0 says the entry
                              //        array was handed to the table from
                              //        outside and is not the table's to free;
                              //        only 0x00456E40 sets it, and nothing
                              //        calls 0x00456E40 in the retail build

    unsigned FindIndex(unsigned key) const;
    void* LookupStoredKey(unsigned key) const;
    static void* Lookup(const IndexTable* table, unsigned key);
    unsigned NextKey(unsigned index) const;
    unsigned NextKeyAfter(unsigned key) const;

    bool Insert(unsigned key, unsigned payload, unsigned probeLimit);
    void Rebuild(IndexEntry* oldEntries, unsigned oldBuckets, bool freeOld,
                 unsigned probeLimit);
    void Reserve(unsigned buckets, unsigned probeLimit);
    bool Add(unsigned key, unsigned payload, unsigned probeLimit);
    void Adopt(IndexEntry* borrowed, unsigned sizeInBytes);
    unsigned Repair(unsigned home, unsigned hole);
    unsigned Erase(unsigned index);
    static unsigned NFS_THISCALL EraseKey(IndexTable* table, unsigned key);
    void ClearCollections();
    void ReleaseEntries();
    IndexTable* Initialize(unsigned buckets, unsigned probeLimit);

};

static_assert(sizeof(IndexEntry) == 12, "a database entry must be 12 bytes");
static_assert(offsetof(IndexEntry, payload) == 0x04);
static_assert(offsetof(IndexEntry, probe) == 0x08);
static_assert(offsetof(IndexTable, bucket_count) == 0x04);
static_assert(offsetof(IndexTable, count) == 0x08);
static_assert(offsetof(IndexTable, max_probe) == 0x0c);
static_assert(sizeof(IndexTable) == 16, "a database table header must be 16 bytes");

// Declared here as well as in attrib.h: the table helpers below need it, and
// attrib.h is the one that includes this file, not the other way round.
unsigned NFS_THISCALL FindIndex(const IndexTable* table, unsigned key);

// Node of the destruction queues, 12 bytes: MSVC 7.1 laid std::list out this
// way and the drain reads it back field for field.
struct ListNode {
    ListNode* next;   // +0x00
    ListNode* prev;   // +0x04
    void*     value;  // +0x08
};

// The list itself, 12 bytes. head is a sentinel node whose next and prev point
// at itself while the list is empty, so there is no null anywhere in the ring.
struct List {
    void*     unknown_00;  // +0x00  the allocator member of std::list; MSVC
                           //        gives it a slot even though it is empty,
                           //        and nothing in the attribute code reads it
    ListNode* head;        // +0x04
    unsigned  size;        // +0x08

    static ListNode* CreateSentinel();
    List* Initialize();
    void Clear();
    void Release();
};

static_assert(sizeof(ListNode) == 12, "a list node must be 12 bytes");
static_assert(offsetof(ListNode, value) == 0x08);
static_assert(offsetof(List, head) == 0x04);
static_assert(offsetof(List, size) == 0x08);

// Description of one value type, 20 bytes. Two containers hold these and they
// hold the same objects: the map above is where they live — a descriptor is
// part of its node, starting at node +0x0C — and the vector at kValueTypes
// holds pointers into those nodes. Nothing else owns one, which is why the
// vector must never be asked to free its elements.
//
// Assembled by the database constructor at 0x0045AE40 out of the file's list
// of type names and sizes; index runs from 1 upward, because slot zero is the
// fallback descriptor built before the loop.
struct ValueType {
    unsigned       key;      // +0x00  hash of the type name
    const char*    name;     // +0x04
    unsigned       size;     // +0x08  bytes of one value; four or fewer is
                             //        what lets an entry hold it inline
    unsigned short index;    // +0x0c  its own place in the vector, which is
                             //        what an Entry stores in type_index and
                             //        what a loaded array records in its
                             //        header — see the patch loop at the end
                             //        of CollectionConstructFromData
    unsigned short unknown_0e;
    void*          handler;  // +0x10  from 0x00626C50; only seven types have
                             //        one, the rest carry null

    static void* HandlerFor(unsigned typeKey);
};

static_assert(sizeof(ValueType) == 20, "a value type descriptor must be 20 bytes");
static_assert(offsetof(ValueType, size) == 0x08);
static_assert(offsetof(ValueType, index) == 0x0c);
static_assert(offsetof(ValueType, handler) == 0x10);

// The vector of the same descriptors, at Root() + 0x1C. MSVC 7.1 laid
// std::vector out as an allocator followed by three pointers, and the
// allocator is empty, so the first pointer sits at +0x04 — which is why
// kValueTypes below is 0x20 and not 0x1C.
//
// The elements are pointers into map nodes. Nothing here owns them: the map
// does. That is why no destructor of this vector ever frees an element, and
// why the vector's own buffer comes from gFastMem while its elements do not.
struct Vector {
    void*       unknown_00;  // +0x00  the allocator member, never read
    ValueType** first;       // +0x04
    ValueType** last;        // +0x08
    ValueType** end;         // +0x0c  one past the buffer, not past the data

    bool Buy(unsigned count);
    void Reserve(unsigned count);
    void InsertCopies(ValueType** where, unsigned count, ValueType* const* value);
    ValueType*** Insert(ValueType*** result, ValueType** where, ValueType* const* value);
    void PushBack(ValueType* const* value);
    static ValueType** CopyBlockRange(ValueType** first, ValueType** last,
                                     ValueType** destination);
    void Release();
};

static_assert(offsetof(Vector, first) == 0x04);
static_assert(offsetof(Vector, last) == 0x08);
static_assert(offsetof(Vector, end) == 0x0c);
static_assert(sizeof(Vector) == 16, "a vector header must be 16 bytes");

// The other associative container of the database: the map of value types,
// at Root() + 0x2C. It is the red-black tree of MSVC 7.1, and it is one of
// three instantiations of it in the game — the other two are the caches the
// chunk loader keeps — so the tree itself lives in src/game/stl/trees/tree.h and
// what is here is only what makes this instantiation this one.
//
// The node is 0x24 bytes for a 20-byte value: the value_type starts at +0x0C
// and the colour and nil flag follow it at +0x20 and +0x21. The descriptor is
// not something the node points at, it is part of the node, which is why a
// lookup can hand back a pointer into it — and why the vector at
// Root() + kValueTypes can hold pointers to the same objects.
using MapNode = stl::TreeNode<ValueType>;
using Map = stl::Tree<ValueType>;
using MapInsertResult = stl::InsertResult<ValueType>;

// Where this instantiation's nodes come from and what it does when it is asked
// to grow past its maximum. The overflow check needs a map of 214 million
// nodes to fire, which at 36 bytes a node is more memory than the process can
// address; what answers it is in tree.h, next to the check itself.
struct MapTraits {
    using Value = ValueType;

    static void* Allocate(unsigned size) {
        return memory::PoolAlloc(size, memory::kStlTag);
    }

    static void Free(void* block, unsigned size) {
        memory::PoolFree(block, size, memory::kStlTag);
    }

    // Nothing to take down: the value is plain words. See the note beside
    // the call in tree.h.
    static void Destroy(Value*) {}

    static void TooLong() { stl::ReportTooLong(); }
};

static_assert(sizeof(MapNode) == 0x24, "a value-type node must be 0x24 bytes");
static_assert(offsetof(MapNode, value) == 0x0c);
static_assert(offsetof(MapNode, color) == 0x20);
static_assert(offsetof(MapNode, is_nil) == 0x21);
static_assert(offsetof(Map, head) == 0x04);
static_assert(offsetof(Map, size) == 0x08);
static_assert(sizeof(MapInsertResult) == 8, "insert answers with eight bytes");

// The descriptor a node carries.
inline ValueType* MapNodeValue(MapNode* node) {
    return &node->value;
}

static_assert(offsetof(MapInsertResult, inserted) == 0x04);

// The empty list, from containers.cpp: it allocates its own sentinel.
ListNode* ListBuynodeHead();
List* NFS_THISCALL ListConstruct(List* self);

// The map's own operations are the template's, spelled once here so that the
// call sites do not have to name the traits every time.
inline auto* MapFind(Map* self, MapNode** result, const unsigned* key) {
    return stl::Find<MapTraits>(self, result, key);
}

inline auto* MapInsert(Map* self, MapInsertResult* result, const ValueType* value) {
    return stl::TreeInsertUnique<MapTraits>(self, result, value);
}

inline auto* MapConstruct(Map* self, void* compare, void* allocator) {
    return stl::Construct<MapTraits>(self, compare, allocator);
}

namespace database {

// Set when something has asked the database to go away. The flush picks it up
// on its next pass, destroys the singleton and clears the flag. Written in
// exactly one place in the whole image, read in exactly one.
inline bool* const kShutdownRequested = reinterpret_cast<bool*>(NFS_AT_INT(data_0090DCB8));

// Offset of the object that owns the class table, inside the singleton.
inline constexpr unsigned kRoot = 0x04;

// Inside that object: the table of classes, and two queues of things waiting
// to be destroyed — collections in one, classes in the other. Both are drained
// by the same flush, in a loop, because draining either can feed the other.
inline constexpr unsigned kClassTable = 0x08;
inline constexpr unsigned kQueue = 0x38;
inline constexpr unsigned kClassQueue = 0x44;

inline char* Root() {
    return *reinterpret_cast<char**>(reinterpret_cast<char*>(CurrentDatabase()) + kRoot);
}

inline IndexTable* ClassTable() {
    return reinterpret_cast<IndexTable*>(Root() + kClassTable);
}

inline List* CollectionQueue(char* root) {
    return reinterpret_cast<List*>(root + kQueue);
}

inline List* ClassQueue(char* root) {
    return reinterpret_cast<List*>(root + kClassQueue);
}

// The same table, but reached through a given singleton rather than the
// global. Every caller passes the global, yet the functions that take it as
// this must read it from there and not quietly go around the argument.
inline IndexTable* ClassTableOf(void* self) {
    return reinterpret_cast<IndexTable*>(
        *reinterpret_cast<char**>(static_cast<char*>(self) + kRoot) + kClassTable);
}

// Inside the root object: the table of value types — how many there are, and
// a vector of pointers to their descriptors. The first dword of a descriptor
// is the type's key, which is what the game compares against.
//
// The count is one more than the constructor at 0x0045AE40 is handed, because
// index 0 is a fallback type built before the loop that adds the real ones.
// That is what makes the clamp in CursorGetTypeKey harmless: an index out of
// range does not fault and does not lie, it answers with the fallback type.
inline constexpr unsigned kValueTypeCount = 0x18;
inline constexpr unsigned kValueTypeVector = 0x1c;
inline constexpr unsigned kValueTypes = 0x20;

inline Vector* ValueTypeVector(char* root) {
    return reinterpret_cast<Vector*>(root + kValueTypeVector);
}

// And the map of the same descriptors, keyed by type key.
inline constexpr unsigned kValueTypeMap = 0x2c;

inline Map* ValueTypeMap(char* root) {
    return reinterpret_cast<Map*>(root + kValueTypeMap);
}

// A descriptor by index. Out of range answers with slot zero rather than with
// nothing — the original writes the bounds test as a clamp (cmp/sbb/and), and
// slot zero is the fallback descriptor that exists to be landed on. The same
// clamp appears in CursorGetTypeKey and in the array patch loop.
inline ValueType* ValueTypeAt(char* root, unsigned index) {
    const unsigned count = *reinterpret_cast<const unsigned*>(root + kValueTypeCount);
    const unsigned safe = index < count ? index : 0u;
    ValueType* const* const types =
        *reinterpret_cast<ValueType* const* const*>(root + kValueTypes);
    return types[safe];
}

// Three counters the loader keeps and nothing ever reads back. They are not
// decoration: they are the only record in the retail build of how much of a
// collection file went where, and the loader would be wrong without them only
// in the sense of writing different numbers to unread memory. Restored because
// leaving them out would silently change three globals the game does write.
inline unsigned* const kInlineValueBytes = reinterpret_cast<unsigned*>(NFS_AT_INT(data_0090DCB0));
inline unsigned* const kAttributeBytes = reinterpret_cast<unsigned*>(NFS_AT_INT(data_0090DCA8));
inline unsigned* const kAttributeCount = reinterpret_cast<unsigned*>(NFS_AT_INT(data_0090DCAC));

// Inside a class object: the pointer to its owner, and the table of that
// class's collections within the owner.
inline constexpr unsigned kClassOwner = 0x08;
inline constexpr unsigned kOwnerCollectionTable = 0x1c;

// What a key names in one of these tables, or null. Both the miss and the two
// kinds of empty slot answer the same way: FindIndex returns bucket_count when
// probing runs out, a free slot's payload points at the slot itself, and a
// slot that was never filled has a payload of zero.
//
// The original repeats the self-pointer test twice in a row, at 0x0045C1B6 and
// 0x0045C1BA and again at 0x0045853F and 0x00458547. Two identical compares
// with two identical branches; it is written once here.
inline void* FindInTable(const IndexTable* table, unsigned key) {
    return IndexTable::Lookup(table, key);
}

inline IndexTable* ClassCollectionTable(void* class_object) {
    char* const owner = *reinterpret_cast<char**>(
        static_cast<char*>(class_object) + kClassOwner);
    return reinterpret_cast<IndexTable*>(owner + kOwnerCollectionTable);
}

}  // namespace database

// The head of the database chunk's data. Five fields, of which one is used and
// dropped: the size handed to DefaultValuePtr is the largest value in the
// file, and asking for it does nothing in the retail build. The call is kept
// because it is what the original does and because the day that function stops
// being a constant return is the day the size matters.
struct DatabaseHeader {
    unsigned    class_buckets;   // +0x00
    unsigned    max_value_size;  // +0x04
    unsigned    type_count;      // +0x08
    const char* type_names;      // +0x0c  type_count of them, NUL-separated
    unsigned    type_sizes[1];   // +0x10  type_count of them
};

// Own dispatch after the base subobject has been constructed. The next
// original record starts immediately after this one deleting-destructor slot.
struct DatabaseDispatch {
    void* (NFS_THISCALL *deletingDestructor)(void*, unsigned);
};
static_assert(sizeof(DatabaseDispatch) == 4);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern const DatabaseDispatch databaseDispatch __asm__("databaseDispatch");
#endif

inline void* DatabaseDispatchAddress() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return const_cast<DatabaseDispatch*>(&databaseDispatch);
#else
    return reinterpret_cast<void*>(0x00893ce8u);
#endif
}

// What the empty descriptor is given for a name. It points at a NUL, so it is
// the empty string; what follows it in the image is unrelated data.
inline const char* const kNoName = reinterpret_cast<const char*>(NFS_AT_INT(sharedZeroSentinel));

// The database object, 0x50 bytes. The offsets are the ones the rest of the
// code reaches by name from database.h, and the static_asserts tie the two
// descriptions together rather than leaving them to drift.
struct Database {
    void*      vtable;      // +0x00
    Database*  self;        // +0x04
    IndexTable classes;     // +0x08
    unsigned   type_count;  // +0x18  one more than the file's
    Vector     types;       // +0x1c  pointers into the map's nodes
    Map        type_map;    // +0x2c  where the descriptors live
    List       queue;       // +0x38  collections waiting to be destroyed
    List       class_queue; // +0x44  classes waiting to be destroyed

    Database* Initialize(const DatabaseHeader* header);
    void Destroy();
    Database* Delete(unsigned flags);

    // Explicit receiver preserves the null-key return before touching a
    // database pointer supplied by legacy callers.
    static Class* FindClass(Database* database, unsigned classKey);
    static Collection* FindCollection(unsigned classKey, unsigned collectionKey);
    static Collection* FindCollectionOrDefault(unsigned classKey, unsigned collectionKey);
    unsigned NextClassKey(unsigned key) const;
    static unsigned NFS_THISCALL FirstClassKey(Database* receiver);
    static unsigned NFS_THISCALL EraseClassKey(Database* receiver, const unsigned* key);
    static void NFS_THISCALL QueueClassForDestroy(Database* receiver, Class* object);
    ValueType* FindValueType(unsigned typeKey);
    unsigned RegisterValueType(const char* name, unsigned size);
    static unsigned NFS_THISCALL __attribute__((naked, noipa))
        RegisterValueTypeStorage(Database*, const char* name, unsigned size);
    unsigned ValueTypeCount() const;
    ValueType* ValueTypeByTag(unsigned short tag) const;
    void QueueCollection(Collection* collection);
    void Flush();
private:
    struct __attribute__((may_alias)) TypeRegistrationArguments {
        const char* name;
        unsigned size;
    };
    static_assert(sizeof(TypeRegistrationArguments) == 8);
    static unsigned __attribute__((noipa, force_align_arg_pointer))
        RegisterValueTypeArguments(Database*, volatile TypeRegistrationArguments*);
};

static_assert(sizeof(Database) == 0x50, "the database object is 0x50 bytes");
static_assert(offsetof(Database, self) == database::kRoot);
static_assert(offsetof(Database, classes) == database::kClassTable);
static_assert(offsetof(Database, type_count) == database::kValueTypeCount);
static_assert(offsetof(Database, types) == database::kValueTypeVector);
static_assert(offsetof(Database, type_map) == database::kValueTypeMap);
static_assert(offsetof(Database, queue) == database::kQueue);
static_assert(offsetof(Database, class_queue) == database::kClassQueue);

Database* NFS_THISCALL DatabaseConstruct(Database* self,
                                        const DatabaseHeader* header);

}  // namespace nfs::attrib
