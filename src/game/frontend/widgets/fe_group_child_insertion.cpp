#include "core/hook.h"
#include "game/frontend/widgets/fe_group.h"

namespace nfs::frontend {
namespace {
// The intrusive prefix is shared with the accepted package-reading Object.
struct __attribute__((may_alias)) ObjectLinks {
    unsigned table;
    FEObject* next;
    FEObject* previous;
};
static_assert(offsetof(ObjectLinks, next) == 4);
static_assert(offsetof(ObjectLinks, previous) == 8);
volatile ObjectLinks& Links(FEObject* object) {
    return *reinterpret_cast<volatile ObjectLinks*>(object);
}
}

unsigned long long FEGroup::AppendChildWithReplies(FEObject* child, unsigned incomingNext) {
    auto* const list = &static_cast<volatile FEGroup*>(this)->children;
    // Native takes the tail after saving ESI, including for a null child.
    FEObject* const heldTail = list->tail;
    unsigned nextReply = incomingNext;
    if (child != nullptr) {
        if (heldTail != nullptr) {
            FEObject* const next = Links(heldTail).next;
            nextReply = reinterpret_cast<unsigned>(next);
            Links(child).next = next;
            if (next != nullptr) Links(next).previous = child;
            Links(child).previous = heldTail;
            Links(heldTail).next = child;
        } else {
            FEObject* const head = list->head;
            nextReply = reinterpret_cast<unsigned>(head);
            Links(child).next = head;
            if (head != nullptr) Links(head).previous = child;
            Links(child).previous = nullptr;
            list->head = child;
        }
        // Child links can alias the owner. Re-read the tail only after all
        // publications and commit it only if it still equals the held tail.
        if (list->tail == heldTail) list->tail = child;
        list->count = list->count + 1u;
    }
    return (static_cast<unsigned long long>(nextReply) << 32) |
           reinterpret_cast<unsigned>(child);
}

FEObject* FEGroup::AppendChild(FEObject* child) {
    return reinterpret_cast<FEObject*>(
        static_cast<unsigned>(AppendChildWithReplies(child, 0u)));
}

unsigned long long __attribute__((noipa, force_align_arg_pointer))
FEGroup::AppendChildBody(FEGroup* self, FEObject* child, unsigned incomingNext) {
    return self->AppendChildWithReplies(child, incomingNext);
}

// The child is captured from original S4 before the saved ESI home S-4 is
// written. Private helper frames/call-return aliases are not native-identical.
FEObject* NFS_THISCALL __attribute__((naked, noipa))
FEGroup::AppendChildStorage(FEGroup*, FEObject*) {
    asm volatile(
        "movl 4(%%esp), %%eax\n\t"
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%esi, -8\n\t"
        "movl %%ecx, %%esi\n\t"
        "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\taddl $12, %%esp\n\t.cfi_adjust_cfa_offset -12\n\t"
        "movl %%esi, %%ecx\n\tpopl %%esi\n\t.cfi_adjust_cfa_offset -4\n\t"
        ".cfi_restore %%esi\n\tret $4\n\t"
        :: [body] "i"(&FEGroup::AppendChildBody) : "memory");
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x005b5420, nfs::frontend::FEGroup::AppendChildStorage);
NFS_DIAGNOSTIC_CODE(0x005b5420, nfs::frontend::FEGroup::AppendChildStorage);
