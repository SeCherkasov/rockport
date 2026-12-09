#include "game/attrib/database/database.h"

#include "core/hook.h"
#include "core/hash.h"

namespace nfs::attrib {
namespace {

// The handler table. Three parallel arrays in .data, filled by the image
// itself before any code runs, and never written again.
//
// The keys are not sorted the way a binary search wants them; they are laid
// out as an implicit binary tree, the shape a heap uses — the root at 0, the
// children of i at 2i+1 and 2i+2 — so a lookup walks down by index arithmetic
// with no bounds to carry. That is why the search below has no low and high.
//
// Seven keys, and what they name is not established: they are hashes of type
// names, the names live in the attribute file rather than in the image, and
// none of the obvious candidates hashes to any of them.
inline const unsigned* const kHandlerCount = reinterpret_cast<unsigned*>(NFS_AT_INT(data_008F66E0));
inline const unsigned* const kHandlerKeys = reinterpret_cast<unsigned*>(NFS_AT_INT(data_008F66E4));
inline void* const* const kHandlers = reinterpret_cast<void* const*>(NFS_AT_INT(data_008F6704));

}  // namespace

// The handler for a type key, or null when the type has none — which is the
// ordinary case, not an error.
//
// The step is the whole function: from the node at index, go to 2*index+1 for
// a key that sorts after the one we want and to 2*index+2 for one that sorts
// before it. The original computes it without a branch, as index*2 + 1 plus
// the borrow of the comparison, and unsigned: a type key is a hash and the
// tree was built with the same unsigned order.
//
// Running off the end of the tree means the key is not in it. The bounds test
// on the way out cannot fail — the loop only breaks on a node it has read —
// but the original has it and it costs nothing.
void* ValueType::HandlerFor(unsigned type_key) {
    const unsigned count = *kHandlerCount;
    if (count == 0) {
        return nullptr;
    }

    unsigned index = 0;
    while (kHandlerKeys[index] != type_key) {
        index = index * 2 + 1 + (kHandlerKeys[index] < type_key ? 1u : 0u);
        if (index >= count) {
            return nullptr;
        }
    }
    return index < count ? kHandlers[index] : nullptr;
}

// The descriptor for a type key. Never null: a key the database does not know
// answers with descriptor zero, the empty one the constructor builds before it
// reads any of the file's types.
//
// The probe is a whole descriptor on the stack rather than a bare key, because
// the map is keyed on the descriptor's first field and MSVC's find takes a
// value_type. Its handler field is filled in for nothing — the comparison
// never looks past the key — but the original fills it, and the call it makes
// to do so is the only thing in this function with a side effect worth
// preserving in order.
ValueType* Database::FindValueType(unsigned type_key) {
    ValueType probe;
    probe.key = type_key;
    probe.name = nullptr;
    probe.size = 0;
    probe.index = 0;
    probe.unknown_0e = 0;
    probe.handler = ValueType::HandlerFor(type_key);

    Database* const root = self;

    MapNode* found = nullptr;
    Map* const types = &root->type_map;
    MapFind(types, &found, &probe.key);
    if (found != types->head) {
        // The descriptor is part of the node, not something it points at.
        return MapNodeValue(found);
    }

    // The miss answers with descriptor zero, and the original reaches it
    // without the bounds test the indexed accessor carries: the index is a
    // literal zero and there is nothing to clamp.
    return root->types.first[0];
}

unsigned Database::ValueTypeCount() const {
    const volatile Database* const root = static_cast<const volatile Database*>(this)->self;
    return root->type_count;
}

unsigned Database::RegisterValueTypeArguments(
        Database* receiver, volatile TypeRegistrationArguments* arguments) {
    const char* const name = arguments->name;
    const unsigned key = HashString(name);
    ValueType record{key, name, arguments->size, 0, 0, nullptr};
    record.handler = ValueType::HandlerFor(key);
    Database* const root = receiver->self;
    Map* const types = &root->type_map;
    MapNode* found;
    types->Find<MapTraits>(&found, &record.key);
    // 459f47 gives find the original S4 cell, before the insertion can allocate.
    arguments->name = reinterpret_cast<const char*>(found);
    if (found == root->type_map.head) {
        MapInsertResult result;
        types->InsertUnique<MapTraits>(&result, &record);
    }
    return key;
}

unsigned Database::RegisterValueType(const char* name, unsigned size) {
    TypeRegistrationArguments arguments{name, size};
    return RegisterValueTypeArguments(this, &arguments);
}

unsigned NFS_THISCALL Database::RegisterValueTypeStorage(
        Database*, const char*, unsigned) {
    asm volatile(
        "leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $8\n\t"
        :: [body] "i"(&Database::RegisterValueTypeArguments) : "memory");
}

ValueType* Database::ValueTypeByTag(unsigned short tag) const {
    const volatile Database* const root = static_cast<const volatile Database*>(this)->self;
    const unsigned count = root->type_count;
    ValueType** const entries = root->types.first;
    return entries[tag < count ? tag : 0u];
}

unsigned NFS_THISCALL CountValueTypes(const Database* database) {
    return database->ValueTypeCount();
}

ValueType* NFS_THISCALL FindValueTypeByTag(const Database* database, unsigned short tag) {
    return database->ValueTypeByTag(tag);
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x00451780, nfs::attrib::CountValueTypes);
NFS_DIAGNOSTIC_CODE(0x00451780, nfs::attrib::CountValueTypes);
NFS_BIND_CODE(0x004574d0, nfs::attrib::FindValueTypeByTag);
NFS_DIAGNOSTIC_CODE(0x004574d0, nfs::attrib::FindValueTypeByTag);
NFS_BIND_CODE(0x00459f00, nfs::attrib::Database::RegisterValueTypeStorage);
NFS_DIAGNOSTIC_CODE(0x00459f00, nfs::attrib::Database::RegisterValueTypeStorage);
