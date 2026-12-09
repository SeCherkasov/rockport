#pragma once

#include "game/containers/ordered_tree.h"

namespace nfs::stl {

// Existing binary entries keep their calling convention while all algorithms
// and state belong to Tree. New clients use the owner directly.
template <typename T> using NodeOf = TreeNode<typename T::Value>;
template <typename T> using TreeOf = Tree<typename T::Value>;
template <typename T> using ResultOf = InsertResult<typename T::Value>;

template <typename T>
NodeOf<T>* NFS_THISCALL Buynode(TreeOf<T>*, NodeOf<T>* left, NodeOf<T>* parent,
                                NodeOf<T>* right, const typename T::Value* value,
                                unsigned char color) {
    return TreeOf<T>::template AllocateNode<T>(left, parent, right, value, color);
}

template <typename T>
void NFS_THISCALL Lrotate(TreeOf<T>* self, NodeOf<T>* node) {
    self->template RotateLeft<T>(node);
}

template <typename T>
void NFS_THISCALL Rrotate(TreeOf<T>* self, NodeOf<T>* node) {
    self->template RotateRight<T>(node);
}

template <typename T>
void NFS_THISCALL Dec(NodeOf<T>** iter) {
    TreeOf<T>::template Previous<T>(iter);
}

template <typename T>
NodeOf<T>** NFS_THISCALL Insert(TreeOf<T>* self, NodeOf<T>** result,
                                bool add_left, NodeOf<T>* where,
                                const typename T::Value* value) {
    return self->template InsertAt<T>(result, add_left, where, value);
}

template <typename T>
ResultOf<T>* NFS_THISCALL TreeInsertUnique(TreeOf<T>* self, ResultOf<T>* result,
                                           const typename T::Value* value) {
    return self->template InsertUnique<T>(result, value);
}

template <typename T, typename C>
ResultOf<T>* NFS_THISCALL TreeInsertUniqueBy(TreeOf<T>* self,
                                             ResultOf<T>* result,
                                             const typename T::Value* value) {
    return self->template InsertUniqueBy<T, C>(result, value);
}

template <typename T>
NodeOf<T>** NFS_THISCALL InsertHint(TreeOf<T>* self, NodeOf<T>** result,
                                    NodeOf<T>* hint,
                                    const typename T::Value* value) {
    return self->template InsertWithHint<T>(result, hint, value);
}

template <typename T>
NodeOf<T>** NFS_THISCALL Find(TreeOf<T>* self, NodeOf<T>** result,
                              const unsigned* key) {
    return self->template Find<T>(result, key);
}

template <typename T>
NodeOf<T>** NFS_THISCALL FindSigned(TreeOf<T>* self, NodeOf<T>** result,
                                    const int* key) {
    return self->template FindSigned<T>(result, key);
}

template <typename T>
NodeOf<T>* BuynodeHead() {
    return TreeOf<T>::template AllocateSentinel<T>();
}

template <typename T>
void NFS_THISCALL Init(TreeOf<T>* self) {
    self->template Initialize<T>();
}

template <typename T>
TreeOf<T>* NFS_THISCALL Construct(TreeOf<T>* self, void*, void*) {
    self->template Initialize<T>();
    return self;
}

template <typename T>
TreeOf<T>* NFS_THISCALL ConstructDefault(TreeOf<T>* self) {
    self->template Initialize<T>();
    return self;
}

template <typename T>
NodeOf<T>* Min(NodeOf<T>* node) {
    return TreeOf<T>::template Minimum<T>(node);
}

template <typename T>
NodeOf<T>* Max(NodeOf<T>* node) {
    return TreeOf<T>::template Maximum<T>(node);
}

template <typename T>
void NFS_THISCALL Inc(NodeOf<T>** iter) {
    TreeOf<T>::template Next<T>(iter);
}

template <typename T>
void NFS_THISCALL EraseSubtree(TreeOf<T>* self, NodeOf<T>* root) {
    TreeOf<T>::template ReleaseSubtree<T>(root);
}

template <typename T>
void NFS_THISCALL ClearAll(TreeOf<T>* self) {
    self->template Clear<T>();
}

template <typename T>
NodeOf<T>** NFS_THISCALL Erase(TreeOf<T>* self, NodeOf<T>** result,
                               NodeOf<T>* pos) {
    return self->template Erase<T>(result, pos);
}

template <typename T>
NodeOf<T>** NFS_THISCALL EraseRange(TreeOf<T>* self, NodeOf<T>** result,
                                    NodeOf<T>* first, NodeOf<T>* last) {
    return self->template EraseRange<T>(result, first, last);
}

template <typename T>
void NFS_THISCALL Tidy(TreeOf<T>* self) {
    self->template Release<T>();
}

}  // namespace nfs::stl
