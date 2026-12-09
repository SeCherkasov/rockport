#include "game/lua/bindings/binding_value_tree.h"

#include "game/memory/pools/fast_memory.h"

namespace nfs::stl {
void NFS_THISCALL VectorFree_613660(void* self);
}

namespace nfs::lua {

struct __attribute__((may_alias)) BindingValueTree::Node {
    containers::OrderedTreeLinks links;
    unsigned char unknown0c[0x14];
    unsigned char color;
    unsigned char volatile nil;
    unsigned char padding[2];
};

void BindingValueTree::DestroySubtree(containers::OrderedTreeLinks* root) {
    static_assert(sizeof(Node) == 0x24);
    static_assert(offsetof(Node, nil) == 0x21);
    auto* node = reinterpret_cast<Node*>(root);
    while (node->nil == 0) {
        DestroySubtree(node->links.right);
        // Recursive destruction can change the remaining left link. Capture it
        // before releasing this node's value, then keep it through pool release.
        auto* const next = reinterpret_cast<Node*>(node->links.left);
        stl::VectorFree_613660(node);
        if (node != nullptr)
            memory::FastMem::Global().Free(node, sizeof(Node), nullptr);
        node = next;
    }
}

void BindingValueTree::Clear(containers::OrderedTreeStorage& records) {
    auto* const root = records.head->parent;
    DestroySubtree(root);
    auto* head = records.head;
    head->parent = head;
    head = records.head;
    records.size = 0;
    head->left = head;
    head = records.head;
    head->right = head;
}

}  // namespace nfs::lua
