#include "game/frontend/packages/fepackage.h"

namespace nfs::frontend {
namespace {
typedef void* Pointer __attribute__((may_alias));
typedef unsigned Word __attribute__((may_alias));

volatile Pointer& Link(void* object, unsigned offset) {
    return *reinterpret_cast<volatile Pointer*>(
        static_cast<unsigned char*>(object) + offset);
}

volatile Word& CountWord(PackageList* list) {
    return *reinterpret_cast<volatile Word*>(
        reinterpret_cast<unsigned char*>(list) + 4);
}

// Inline so the public incoming packet is never reused for another call.
__attribute__((always_inline)) inline void SpliceAfter(
    PackageList* list, void* position, void* node) {
    if (position != nullptr) {
        void* const next = Link(position, 4);
        Link(node, 4) = next;
        if (next != nullptr) {
            Link(next, 8) = node;
        }
        Link(node, 8) = position;
        Link(position, 4) = node;
    } else {
        void* const head = Link(list, 8);
        Link(node, 4) = head;
        if (head != nullptr) {
            Link(head, 8) = node;
        }
        Link(node, 8) = nullptr;
        Link(list, 8) = node;
    }
    if (Link(list, 0xc) == position) {
        Link(list, 0xc) = node;
    }
    const unsigned count = CountWord(list);
    CountWord(list) = count + 1u;
}
}  // namespace

void* NFS_THISCALL PackageList::InsertAfter(PackageList* self, void* node,
                                          void* position) {
    if (node != nullptr) {
        SpliceAfter(self, position, node);
    }
    return node;
}

void* NFS_THISCALL PackageList::PushFront(PackageList* self, void* node) {
    if (node != nullptr) {
        void* const head = Link(self, 8);
        Link(node, 4) = head;
        if (head != nullptr) {
            Link(head, 8) = node;
        }
        Link(node, 8) = nullptr;
        void* const tail = Link(self, 0xc);
        Link(self, 8) = node;
        if (tail == nullptr) {
            Link(self, 0xc) = node;
        }
        const unsigned count = CountWord(self);
        CountWord(self) = count + 1u;
    }
    return node;
}

void NFS_THISCALL PackageList::ReplaceNodeReference(PackageList* self,
                                                  void* previous,
                                                  void* replacement) {
    void* node = Link(self, 8);
    // Both original words become held only on the nonempty path.
    if (node != nullptr) {
        asm volatile("" : "+r"(replacement), "+r"(previous) :: "memory");
        do {
            if (Link(node, 0x3c) == previous) {
                Link(node, 0x3c) = replacement;
            }
            node = Link(node, 4);
        } while (node != nullptr);
    }
}

void* NFS_THISCALL FEPackage::AppendSeparateMessage(FEPackage* self,
                                                  void* message) {
    PackageList* const list = &self->list_54;
    void* const tail = Link(list, 0xc);
    if (message != nullptr) {
        SpliceAfter(list, tail, message);
    }
    return message;
}
}  // namespace nfs::frontend
