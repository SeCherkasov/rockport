#pragma once

#include "game/attrib/collections/array.h"
#include "game/attrib/collections/collection_handle.h"
#include "game/attrib/instances/attribute_records.h"
#include "game/attrib/instances/default_value.h"

namespace nfs::attrib {


// Bucket index for a key. Linear probing from rotl(key, rotate) modulo
// bucket_count; the probe count is limited by the probe byte of the starting
// bucket. Returning bucket_count means "not found".
unsigned NFS_THISCALL HashIndex(const Collection* collection, unsigned key);

// Array element by index, or nullptr when the index is out of bounds.
void* NFS_THISCALL GetArrayElement(Array* array, int index);

// Number of elements in an array.
unsigned NFS_THISCALL ArrayGetCount(const Array* array);

// The rest of the array's own methods. See array.cpp.
Array* NFS_THISCALL ArrayConstruct(Array* self, unsigned element_size,
                                   unsigned count, unsigned capacity,
                                   unsigned flags, bool shift_data);
void NFS_THISCALL ArraySetElement(Array* self, unsigned index,
                                  const void* value);
void NFS_THISCALL ArrayDestroyElements(Array* self);
Array* NFS_THISCALL ArrayAssign(Array* self, const Array* source);
bool NFS_THISCALL ArrayResize(Array* self, unsigned count);
void ArrayFreeStorage(Array* self);

// Building an array for a value type named by key, in place or on the heap.
// See instance.cpp; the second sizes the block in multiples of sixty-four and
// hands back whatever capacity that leaves room for.
Array* ArrayInit(Array* dest, unsigned type_key, unsigned count,
                 unsigned capacity);
Array* ArrayCreate(unsigned type_key, unsigned count);

// Bytes one of this entry's values takes: zero for an empty slot, the array's
// own stride for an array, the type's size otherwise.
unsigned NFS_THISCALL EntryValueSize(const Entry* self, unsigned base);

// The block of instance data a class describes — freshly zeroed with array
// headers built into it, or copied out of a parent's block.
unsigned NFS_THISCALL ClassAllocInstanceData(Class* self);
unsigned NFS_THISCALL ClassCopyInstanceData(Class* self, unsigned source);

// Does this collection answer to that key out of its own table or its class's
// defaults? Parents are not walked — unlike FindEntry.
bool NFS_THISCALL HasAttribute(Collection* self, unsigned key);

// std::lower_bound over a class's field descriptions, which are sorted by key.
// The fourth argument is MSVC's difference_type* and is never read.
ClassFieldDesc* FieldLowerBound(ClassFieldDesc* first, ClassFieldDesc* last,
                                const unsigned* key, void* unused);

// Give a collection a value of its own for one attribute. False means it
// already had one, or the class declares no field at or above that key.
bool NFS_THISCALL AddAttribute(Collection* self, unsigned key, unsigned count);

// Hand every value this collection can reach to slot 2 of that value's type
// handler, so that it lets go of whatever it was holding. Nothing is freed.
// See release.cpp.
void NFS_THISCALL CollectionReleaseValues(Collection* self);

// Taking an attribute back out again. See erase.cpp; EntryTableRepair is
// TableRepair for the other family of tables, and EntryTake hands back the
// address the value was at — which for an inline entry it has just written
// over.
unsigned NFS_THISCALL EntryTableRepair(EntryTable* self, unsigned home,
                                       unsigned hole);
void* NFS_THISCALL EntryTake(EntryTable* self, Entry* entry, unsigned base,
                             bool repair);
bool NFS_THISCALL RemoveAttribute(Collection* self, unsigned key);
bool NFS_THISCALL CursorResizeArray(EntryCursor* self, unsigned count);
void NFS_STDCALL CopyAllAttributes(Collection* dest, CollectionHandle* handle,
                                   Collection* source, bool walk_parents);

// Find an entry by key, walking up the inheritance chain.
// *owner receives the collection the entry was found in — the base for
// offsets is taken from it. On failure *owner is zeroed and nullptr returned.
Entry* NFS_THISCALL FindEntry(Collection* collection, unsigned key, Collection** owner);

// Pointer to an attribute value inside a collection.
void* NFS_THISCALL GetValuePtrInCollection(Collection* collection, unsigned key, int index);

// Pointer to an attribute value on the object that owns the collection.
void* NFS_THISCALL GetValuePtr(void* owner, unsigned key, int index);

// Copy a handle, taking a reference of its own. The copy starts with no
// cursors on it: cursors belong to the handle they were made from.
CollectionHandle* NFS_THISCALL HandleCopy(CollectionHandle* self,
                                          const CollectionHandle* other);

// Assign one handle to another. The cursor count is left alone, which is why
// the original copies two bytes of flags and not four.
CollectionHandle* NFS_THISCALL HandleAssign(CollectionHandle* self,
                                            const CollectionHandle* other);

// Create an entry in the handle's collection. count is the number of elements
// when the class says the field is an array, and ignored otherwise. False if
// the entry is already there, the class knows no such field, or the collection
// does not own its data.
bool NFS_THISCALL HandleAddAttribute(CollectionHandle* self, unsigned key, unsigned count);

// Point the handle at another collection: releases the one held now and takes
// a reference on the new one. Does nothing when the collection is unchanged.
void NFS_THISCALL HandleSetCollection(CollectionHandle* self, Collection* collection);

// Move the handle up to the parent collection, but only while
// kHandleFlagOwnsData is set. The reference moves with it.
void NFS_THISCALL HandleStepToParent(CollectionHandle* self);

// Give up one reference to a collection. The last one gone does not destroy
// it: it goes on the queue, and the flush decides later. See destroy.cpp.
void NFS_THISCALL CollectionRelease(Collection* self);

// The parent collection key, or zero when there is no parent.
unsigned NFS_THISCALL HandleGetParentCollectionKey(CollectionHandle* self);

// Finding an entry and standing a cursor on it. The original returns the
// cursor by value; here the hidden pointer to the result is spelled out as an
// argument, because MSVC and GCC disagree about where it goes. The functions
// return it, which is what the original does too.
//
// The reference the cursor takes on the handle is the caller's to release.
EntryCursor* NFS_THISCALL CollectionFindCursor(Collection* self, EntryCursor* result,
                                               CollectionHandle* handle, unsigned key);

// The same search, assigning into a cursor that already exists. False means
// the handle holds no collection, and then *out is not touched at all.
bool NFS_THISCALL HandleTryFindCursor(CollectionHandle* self, unsigned key,
                                      EntryCursor* out);

// Deferred destruction. Dropping the last reference queues a collection;
// the flush drains the queue, rechecks the count, and only then destroys.
void QueueForDestroy(void* object, List* queue);
void NFS_THISCALL CollectionDestruct(Collection* collection);
void* NFS_THISCALL CollectionDeleteDestruct(Collection* collection, unsigned free_it);
void NFS_THISCALL CollectionDelete(Collection* collection);
void NFS_THISCALL DestroyValues(Collection* collection);

// The same four for a class (classdeath.cpp), plus the two pieces of the
// destructor that exist separately only as unwind funclets.
void NFS_THISCALL ClassDestruct(Class* self);
void* NFS_THISCALL ClassDeleteDestruct(Class* self, unsigned free_it);
void NFS_THISCALL ClassDelete(void* self);
void NFS_THISCALL ClassCollectionTableClear(IndexTable* table);
void NFS_THISCALL ClassUnregister(Class* self);
void NFS_THISCALL TableFreeEntries(IndexTable* table);
// stdcall, not cdecl: the original pops its own four arguments (ret 0x10).
void NFS_STDCALL DestroyValue(bool is_array, void* value, bool owns_storage,
                              const void* type);
// One body over two addresses: the repair it calls is a template parameter
// because MSVC gave each instantiation its own copy of it.
template <unsigned Repair>
unsigned NFS_THISCALL TableErase(IndexTable* table, unsigned index);
unsigned NFS_THISCALL TableRepair(IndexTable* table, unsigned home, unsigned hole);
void DrainClassQueue(List* queue);
void DrainCollectionQueue(List* queue);
void NFS_THISCALL DatabaseQueueCollection(void* self, Collection* collection);

// Drain both queues until neither has anything left, then finish a shutdown
// if one was asked for. Called from eight places around the game.
void NFS_THISCALL DatabaseFlush(void* self);

// std::list internals as MSVC 7.1 emitted them, reachable only from the two
// functions above. The list argument of Buynode is ignored, as in the original
// — it loads the allocator itself.
ListNode* NFS_THISCALL ListBuynode(List* self, ListNode* next, ListNode* prev,
                                   void* const* value);
void NFS_THISCALL ListIncsize(List* self, unsigned count);

// std::vector internals, likewise: the one vector in the game holds pointers
// to value type descriptors and lives inside the database object. See
// vector.cpp for what the buffer is taken from and why that matters.
// The two lookups of the value type registry. See types.cpp.
void* FindValueHandler(unsigned type_key);
ValueType* NFS_THISCALL FindValueType(void* database, unsigned type_key);

ValueType** UninitializedCopy(ValueType** first, ValueType** last, ValueType** dest);
ValueType** UninitializedCopyBlock(ValueType** first, ValueType** last,
                                   ValueType** dest);
bool NFS_THISCALL VectorBuy(Vector* self, unsigned count);
void NFS_THISCALL VectorReserve(Vector* self, unsigned count);
void NFS_THISCALL VectorInsertN(Vector* self, ValueType** where, unsigned count,
                                ValueType* const* value);
ValueType*** NFS_THISCALL VectorInsert(Vector* self, ValueType*** result,
                                       ValueType** where, ValueType* const* value);
void NFS_THISCALL VectorPushBack(Vector* self, ValueType* const* value);

// Bucket index in one of the database's own tables. Same linear probing as
// HashIndex, but the key is used as-is and the probe limit is the dword at
// IndexEntry::probe. Returning bucket_count means "not found".
unsigned NFS_THISCALL FindIndex(const IndexTable* table, unsigned key);

// Resolve a collection by class and collection key: the database's class
// table, then that class's own table. Null on any miss.
Collection* FindCollection(unsigned class_key, unsigned collection_key);

// The same, but a class that has no collection under that key falls back to
// its collection named "default" (key 0xEEC2271A — checked against the hash).
Collection* FindCollectionOrDefault(unsigned class_key, unsigned collection_key);

// The class object under a name key. Null when the key is zero or unknown.
// What sits behind the pointer is not established beyond kClassOwner.
void* NFS_THISCALL DatabaseFindClass(void* database, unsigned class_key);

// A collection of one class, without and with the "default" fallback.
Collection* NFS_THISCALL ClassFindCollection(void* class_object, unsigned collection_key);
Collection* NFS_THISCALL ClassFindCollectionOrDefault(void* class_object,
                                                      unsigned collection_key);

// Walking the collections of a class. Both return a key, and zero ends the
// walk; pass the key just returned to get the next one.
unsigned NFS_THISCALL ClassFirstCollectionKey(void* class_object);
unsigned NFS_THISCALL ClassNextCollectionKey(void* class_object, unsigned key);

// Key of the first occupied bucket after index, or zero once the table runs
// out. Passing -1 starts from the beginning.
unsigned TableNextKey(const IndexTable* table, unsigned index);

// Cursor lifetime. Each of these keeps the handle's cursor count in step.
EntryCursor* NFS_THISCALL CursorInit(EntryCursor* self, CollectionHandle* handle,
                                     Collection* owner, Entry* entry);
EntryCursor* NFS_THISCALL CursorInitEmpty(EntryCursor* self);
EntryCursor* NFS_THISCALL CursorCopy(EntryCursor* self, const EntryCursor* other);
EntryCursor* NFS_THISCALL CursorAssign(EntryCursor* self, const EntryCursor* other);

// Pointer to the value under the cursor. index selects an element of an
// array and must be zero for a scalar.
void* NFS_THISCALL CursorGetValuePtr(EntryCursor* self, int index);

// How many values sit under the cursor: the element count for an array,
// one for a scalar, zero for an empty slot.
unsigned NFS_THISCALL CursorGetCount(EntryCursor* self);

// Whether the cursor stands on an entry at all.
bool NFS_THISCALL CursorHasEntry(const EntryCursor* self);

// How many values one named attribute holds: zero if it is not there, one if it
// is a scalar, the length if it is an array. The cursor is a local and is
// released before the count is returned, so the answer outlives nothing.
template <unsigned Key>
unsigned NFS_THISCALL ValueCount(CollectionHandle* self) {
    // Registered keys use the explicit native declarations below. Other
    // template keys retain this ordinary implementation; no native frame
    // or caller contract is inferred for unresolved future instantiations.
    EntryCursor cursor;
    self->FindCursor(&cursor, Key);
    const unsigned count = cursor.Count();
    cursor.Release();
    return count;
}

// These separately read registered keys use the native frames in bind.cpp.
// Keep their definitions out of ordinary callers; other template keys retain
// the generic implementation and have no inferred native-frame contract.
template <>
unsigned NFS_THISCALL ValueCount<0xc15856dfu>(CollectionHandle* self);
template <>
unsigned NFS_THISCALL ValueCount<0xdadb5580u>(CollectionHandle* self);
template <>
unsigned NFS_THISCALL ValueCount<0xc9218f8cu>(CollectionHandle* self);
template <>
unsigned NFS_THISCALL ValueCount<0xefbca3c9u>(CollectionHandle* self);
template <>
unsigned NFS_THISCALL ValueCount<0x09925106u>(CollectionHandle* self);
template <>
unsigned NFS_THISCALL ValueCount<0x4166fa80u>(CollectionHandle* self);
template <>
unsigned NFS_THISCALL ValueCount<0xf2d90101u>(CollectionHandle* self);
template <>
unsigned NFS_THISCALL ValueCount<0xa311c644u>(CollectionHandle* self);
template <>
unsigned NFS_THISCALL ValueCount<0x50eab0e6u>(CollectionHandle* self);
template <>
unsigned NFS_THISCALL ValueCount<0x8ae8bee0u>(CollectionHandle* self);
template <>
unsigned NFS_THISCALL ValueCount<0x0e9bfb66u>(CollectionHandle* self);
template <>
unsigned NFS_THISCALL ValueCount<0xee501c6au>(CollectionHandle* self);
template <>
unsigned NFS_THISCALL ValueCount<0xf9a7d5f7u>(CollectionHandle* self);
template <>
unsigned NFS_THISCALL ValueCount<0xb54d4a41u>(CollectionHandle* self);
template <>
unsigned NFS_THISCALL ValueCount<0x737714deu>(CollectionHandle* self);
template <>
unsigned NFS_THISCALL ValueCount<0x1002ea65u>(CollectionHandle* self);
template <>
unsigned NFS_THISCALL ValueCount<0xd5a174aau>(CollectionHandle* self)
    __attribute__((naked, noipa));
template <>
unsigned NFS_THISCALL ValueCount<0x916e0e78u>(CollectionHandle* self);
template <>
unsigned NFS_THISCALL ValueCount<0x56e1436du>(CollectionHandle* self);
template <>
unsigned NFS_THISCALL ValueCount<0x5839fa1au>(CollectionHandle* self);
template <>
unsigned NFS_THISCALL ValueCount<0xa7ef40efu>(CollectionHandle* self);
template <>
unsigned NFS_THISCALL ValueCount<0x50104d90u>(CollectionHandle* self);
template <>
unsigned NFS_THISCALL ValueCount<0x822179d1u>(CollectionHandle* self);
template <>
unsigned NFS_THISCALL ValueCount<0xfc8995c8u>(CollectionHandle* self);
template <>
unsigned NFS_THISCALL ValueCount<0x104e9d16u>(CollectionHandle* self);
template <>
unsigned NFS_THISCALL ValueCount<0xda5f19f9u>(CollectionHandle* self);
template <>
unsigned NFS_THISCALL ValueCount<0x0dfc2418u>(CollectionHandle* self);
template <>
unsigned NFS_THISCALL ValueCount<0xc8c5d475u>(CollectionHandle* self);
template <>
unsigned NFS_THISCALL ValueCount<0x4710d6d5u>(CollectionHandle* self);
template <>
unsigned NFS_THISCALL ValueCount<0x489212dau>(CollectionHandle* self);
template <>
unsigned NFS_THISCALL ValueCount<0x5c2a7972u>(CollectionHandle* self);
template <>
unsigned NFS_THISCALL ValueCount<0x3c6dbcb3u>(CollectionHandle* self);
template <>
unsigned NFS_THISCALL ValueCount<0xa73c3512u>(CollectionHandle* self);
template <>
unsigned NFS_THISCALL ValueCount<0xebd53935u>(CollectionHandle* self);
template <>
unsigned NFS_THISCALL ValueCount<0x94e3c795u>(CollectionHandle* self);
template <>
unsigned NFS_THISCALL ValueCount<0xf380286bu>(CollectionHandle* self);
template <>
unsigned NFS_THISCALL ValueCount<0xbaf89280u>(CollectionHandle* self);
template <>
unsigned NFS_THISCALL ValueCount<0xb671abb6u>(CollectionHandle* self);
template <>
unsigned NFS_THISCALL ValueCount<0x7b6d296eu>(CollectionHandle* self);


// Walking the keys of a collection: both its own table and its class's
// fallback table, in that order. See iterate.cpp — in particular the note on
// why this and FindEntry do not agree about parents.
unsigned CollectionTableNextKey(const Collection* table, unsigned index);
unsigned NFS_THISCALL CollectionNextKey(const Collection* self, unsigned key,
                                        bool* phase);
CollectionIter* NFS_THISCALL IterInit(CollectionIter* self,
                                      Collection* collection);
bool NFS_THISCALL IterNext(CollectionIter* self);
CollectionIter* NFS_THISCALL HandleIter(CollectionHandle* self,
                                        CollectionIter* result);

// The key of the value type this entry holds. The entry stores a small index
// into the database's table of value types; this turns it back into the hash
// the rest of the game compares against.
unsigned NFS_THISCALL CursorGetTypeKey(const EntryCursor* self);

// ---------------------------------------------------------------------------
// The database's own tables. Defined in table.cpp and instantiated there for
// both probe limits; declared here because the construction path in
// construct.cpp inserts into them and must reach our implementation rather
// than jump back through the address we replaced.

template <unsigned kProbeLimit>
bool NFS_THISCALL TableInsert(IndexTable* self, unsigned key, unsigned payload);
template <unsigned kProbeLimit>
void NFS_THISCALL TableReserve(IndexTable* self, unsigned bucket_count);
template <unsigned kProbeLimit>
IndexTable* NFS_THISCALL TableConstruct(IndexTable* self, unsigned bucket_count);

extern template bool NFS_THISCALL TableInsert<kClassProbeLimit>(IndexTable*, unsigned,
                                                                unsigned);
extern template bool NFS_THISCALL TableInsert<kCollectionProbeLimit>(IndexTable*,
                                                                     unsigned, unsigned);
extern template void NFS_THISCALL TableReserve<kClassProbeLimit>(IndexTable*, unsigned);
extern template void NFS_THISCALL TableReserve<kCollectionProbeLimit>(IndexTable*,
                                                                      unsigned);
extern template IndexTable* NFS_THISCALL TableConstruct<kClassProbeLimit>(IndexTable*,
                                                                          unsigned);
extern template IndexTable* NFS_THISCALL TableConstruct<kCollectionProbeLimit>(
    IndexTable*, unsigned);

// ---------------------------------------------------------------------------
// Building the objects. Everything below is the mirror of destroy.cpp: how a
// class, a collection and a single entry come into being.

// Resize a collection's table and move what is in it across. A count of zero
// does nothing at all — which is why an insert into a table that has never
// been sized divides by zero rather than growing, since GrowBuckets(0) is 0.
void NFS_THISCALL EntryTableReserve(EntryTable* self, unsigned bucket_count);

// Move one entry into the table it is being rebuilt into, leaving the old slot
// empty. Only the reserve above calls it.
void NFS_THISCALL EntryTableRehash(EntryTable* self, Entry* source);

// The slot a key should be written to, and how many steps of probing it took
// to get there. Returns ~0u when the key is already in the table. There is no
// exit on a full table: the callers grow it before it can fill.
unsigned NFS_THISCALL EntryTableFindFreeSlot(EntryTable* self, unsigned key,
                                             unsigned bucket, unsigned* probe);

// Fill in one entry. The type key is resolved to an index here, and a payload
// is turned from an address into an offset when rebase is asked for and the
// entry is base-relative.
Entry* NFS_THISCALL EntryConstruct(Entry* self, unsigned key, unsigned type_key,
                                   unsigned payload, bool rebase, unsigned char flags,
                                   unsigned base);

// Insert one attribute. False means the key was already there and nothing was
// touched. no_rehash forbids the rebuild a too-long probe run would otherwise
// trigger; the class constructor sets it and the collection loader does not.
bool NFS_THISCALL EntryTableInsert(EntryTable* self, unsigned key, unsigned type_key,
                                   unsigned payload, bool rebase, unsigned char flags,
                                   bool no_rehash, unsigned base);

// The base of a class: its key, its reference count, its self-pointer, and its
// registration in the database's table of classes.
Class* NFS_THISCALL ClassRegister(Class* self, unsigned key, Class* self_again);

// A whole class out of its chunk description.
Class* NFS_THISCALL ClassConstruct(Class* self, const ClassHeader* header,
                                   unsigned* owner);

// Put a collection into its class's table under its own name key. Dead in the
// retail image — both constructors below do it inline — and restored because
// it is that inlined block written once.
bool NFS_THISCALL ClassAddCollection(Class* self, Collection* collection);

// A collection built from arguments rather than from a file: the one the game
// uses when it makes a collection at runtime. capacity_hint is passed through
// GrowBuckets after one is subtracted from it, which is odd and is the
// original's.
Collection* NFS_THISCALL CollectionConstruct(Collection* self, Class* owner_class,
                                             Collection* parent, unsigned name_key,
                                             unsigned capacity_hint);

// A collection read out of a chunk, with all of its attributes.
Collection* NFS_THISCALL CollectionConstructFromData(Collection* self,
                                                     const CollectionHeader* header,
                                                     unsigned* data_owner);



}  // namespace nfs::attrib
