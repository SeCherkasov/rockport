#pragma once

#include "game/attrib/collections/collection_handle.h"
#include "game/containers/ordered_tree.h"

namespace nfs::attrib {

// Geometry materials are cached by name hash; each node retains its handle.
struct MaterialValue {
    unsigned key;
    CollectionHandle handle;
};
using MaterialTree = stl::Tree<MaterialValue>;
using MaterialNode = stl::TreeNode<MaterialValue>;
using MaterialInsertResult = stl::InsertResult<MaterialValue>;
static_assert(sizeof(MaterialValue) == 0x18);
static_assert(offsetof(MaterialValue, key) == 0);
static_assert(offsetof(MaterialValue, handle) == 4);
static_assert(sizeof(MaterialNode) == 0x28);
static_assert(offsetof(MaterialNode, value) == 0x0c);
static_assert(offsetof(MaterialNode, color) == 0x24);
static_assert(offsetof(MaterialNode, is_nil) == 0x25);
static_assert(sizeof(MaterialTree) == 0x0c);
static_assert(offsetof(MaterialTree, head) == 4);
static_assert(sizeof(MaterialInsertResult) == 8);
static_assert(offsetof(MaterialInsertResult, inserted) == 4);

struct MaterialTreeEntries {
    // Retains the native insert operation and its nontrivial node-copy policy.
    static MaterialInsertResult* NFS_THISCALL InsertUnique(
        MaterialTree* tree, MaterialInsertResult* result, const MaterialValue* value);
};

}  // namespace nfs::attrib
