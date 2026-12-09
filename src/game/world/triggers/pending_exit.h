#pragma once

#include <cstddef>

namespace nfs::world::pending_exit {

// Observed pending-exit node prefix; allocation and balancing stay in the set.
struct __attribute__((may_alias)) Node {
    Node* volatile left;
    Node* volatile parent;
    Node* volatile right;
    void* volatile trigger;
    unsigned volatile handle;
    unsigned char unknown14;
    unsigned char volatile nil;

    Node* Successor() {
        if (nil != 0u) return this;
        Node* next = right;
        if (next->nil == 0u) {
            for (;;) {
                Node* const child = next->left;
                if (child->nil != 0u) return next;
                next = child;
            }
        }
        next = this;
        Node* up = parent;
        while (up->nil == 0u && next == up->right) {
            next = up;
            up = up->parent;
        }
        return up;
    }
};

struct __attribute__((may_alias)) Tree {
    void* unknown00;
    Node* volatile head;
    unsigned volatile size;
};
struct Record {
    void* trigger;
    unsigned handle;
};
static_assert(offsetof(Node, parent) == 4);
static_assert(offsetof(Node, right) == 8);
static_assert(offsetof(Node, trigger) == 0xc);
static_assert(offsetof(Node, handle) == 0x10);
static_assert(offsetof(Node, nil) == 0x15);
static_assert(offsetof(Tree, head) == 4);
static_assert(offsetof(Tree, size) == 8);
static_assert(sizeof(Record) == 8);

}  // namespace nfs::world::pending_exit
