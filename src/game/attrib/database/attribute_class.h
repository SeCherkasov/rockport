#pragma once

#include "game/attrib/collections/entry_table.h"
#include "game/attrib/database/database.h"

namespace nfs::attrib {

struct ClassHeader;

// One field of a class, 16 bytes. Classes carry an array of these sorted by
// key — the binary search at 0x00456780 is what settles that they are sorted.
struct ClassFieldDesc {
    unsigned       key;          // +0x00  attribute key
    unsigned       type_key;     // +0x04  value type key
    unsigned short offset;       // +0x08  where the default value sits inside
                                 //        the class's own block of data
    unsigned short size;         // +0x0a  bytes of one value; compared against
                                 //        four at 0x00458DD3 to decide inline
    unsigned short capacity;     // +0x0c  elements to size an array field's
                                 //        storage for. Read in exactly one
                                 //        place — the loop in
                                 //        ClassAllocInstanceData that builds a
                                 //        header in every array field — and
                                 //        passed straight through as
                                 //        ArrayInit's capacity, with a count
                                 //        of nothing. So a class declares how
                                 //        big its arrays may grow, and every
                                 //        instance starts them empty
    unsigned char  flags;        // +0x0e
    unsigned char  unknown_0f;

    static ClassFieldDesc* LowerBound(ClassFieldDesc* first, ClassFieldDesc* last,
                                      const unsigned* key);
};

// Bit 0 becomes kFlagArray, shifted up one place by the class constructor, and
// that much is proven twice over — the shift itself, and the array branch at
// 0x00458D80 which tests the same bit and asks for an array.
inline constexpr unsigned char kFieldFlagArray = 0x01;

// The other two bits the constructor looks at. They are named for what it does
// with them and for nothing else: a field is given a default entry when the
// first is set and the second is clear. The binary holds three dead one-line
// predicates over this byte — 0x004537F0, 0x00453800, 0x00453810 — so there
// were three named questions to ask of it in the sources, but what those two
// were called, and what they meant beyond this one test, is not known.
inline constexpr unsigned char kFieldFlagDefaultWanted = 0x02;
inline constexpr unsigned char kFieldFlagDefaultSuppressed = 0x08;

// An attribute class, 0x3C bytes. Two things about it are easy to get wrong.
//
// The pointer at +0x08 points at the class itself, and the indirection is
// invisible in every result and load-bearing in the code: the constructor
// reads its own field array as this->self->fields and inserts into
// this->self->defaults, never through this directly. Everything that reaches a
// class's tables from outside goes the same way — database::ClassCollectionTable
// follows this field and lands back on the same object.
//
// The two tables are not the same kind of table. Defaults at +0x0C is an
// EntryTable: twelve-byte entries with flags, a rotate, a plain probe count
// and a limit of sixteen. Collections at +0x1C is an IndexTable: no flags, a
// shifted probe count and a limit of forty. They sit sixteen bytes apart and
// neither can stand in for the other.
struct Class {
    unsigned        key;           // +0x00
    unsigned        ref_count;     // +0x04  starts at one
    Class*          self;          // +0x08  == this
    EntryTable      defaults;      // +0x0c
    IndexTable      collections;   // +0x1c
    unsigned short  instance_size; // +0x2c
    unsigned short  field_count;   // +0x2e
    ClassFieldDesc* fields;        // +0x30
    unsigned*       owner;         // +0x34  the chunk image the description was
                                   //        read from; its first dword is a
                                   //        reference count, taken here and
                                   //        dropped by the destructor
    unsigned        unknown_38;    // +0x38  zeroed here and read nowhere in
                                   //        the image

    Class* Register(unsigned key, Class* receiverSelf);
    Class* Initialize(const ClassHeader* header, unsigned* owner);
    bool AddCollection(Collection* collection);
    bool RemoveCollection(const Collection* collection);
    // Native lookup accepts the first greater key too, without an equality test.
    ClassFieldDesc* FindFieldAtOrAfter(unsigned key) const;
    unsigned FieldCount() const;
    unsigned FirstFieldKey() const;
    unsigned NextFieldKey(unsigned key) const;
    static void NFS_THISCALL AdoptCollectionStorage(
        Class* receiver, IndexEntry* entries, unsigned sizeInBytes);
    static void NFS_THISCALL ReserveCollections(Class* receiver, unsigned extra);
    unsigned AllocateInstanceData();
    unsigned CopyInstanceData(unsigned source);
    static Collection* FindCollection(Class* object, unsigned collectionKey);
    Collection* FindCollectionOrDefault(unsigned collectionKey);
    unsigned CollectionCount() const;
    unsigned FirstCollectionKey() const;
    unsigned NextCollectionKey(unsigned key) const;
    void Unregister();
    void Destroy();
    static void Delete(Class* receiver);

};

static_assert(offsetof(Class, self) == 0x08);
static_assert(offsetof(Class, defaults) == 0x0c);
static_assert(offsetof(Class, collections) == 0x1c);
static_assert(offsetof(Class, instance_size) == 0x2c);
static_assert(offsetof(Class, fields) == 0x30);
static_assert(offsetof(Class, owner) == 0x34);
static_assert(sizeof(Class) == 0x3c, "a class must be 60 bytes");
static_assert(sizeof(ClassFieldDesc) == 16, "a field description must be 16 bytes");



}  // namespace nfs::attrib
