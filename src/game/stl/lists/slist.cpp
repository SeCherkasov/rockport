#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
void NFS_THISCALL ClearList_7ee314(void* self);
}  // namespace nfs::stl



// One intrusive singly-linked list, inlined by MSVC 7.1 over and over into the
// 0x007EE300..0x007EE700 block, plus the constructor and the destructor of the
// object that owns four of those lists.
//
// The container is three words: head at +0x00, tail at +0x04, element count at
// +0x08. Two hook layouts share the block and are told apart only by where the
// next pointer sits inside the element:
//
//   * hook at +0x08 -- head and tail hold the element, the next pointer holds
//     the address of the *hook* of the following element, so the code keeps
//     converting one to the other with `add eax,0xfffffff8` behind a null
//     check. That is the `lea edx,[eax+8]` / `add edx,-8` pair below;
//   * hook at +0x00 -- element and hook are the same address, and the whole
//     conversion collapses away. Same algorithms, shorter code.
//
// Two idioms recur and are worth naming once. `mov eax,esi / neg eax / sbb
// eax,eax / and eax,edi` is the compiler writing `node ? node + 8 : nullptr`
// without a branch, and `xor al,al` / `inc al` / `mov al,1` is a bool built in
// the low byte alone -- these functions answer in al, not in eax.
//
// The addresses this file replaces are not the function boundaries the database
// reports: nothing in this block is separated by `cc` padding, so the analyzer
// merged neighbours into one record. Every body here was cut by hand at the
// `ret` that actually ends it.

namespace nfs::stl {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

void* Shift(void* base, int delta) {
    return static_cast<unsigned char*>(base) + delta;
}

}  // namespace


// 0x007EE350, and byte for byte again at 0x007EE37E -- empty the list whose
// hook is at +0x00 by walking it and nulling every next pointer on the way,
// then zero all three words of the container.
//
// The walk stops on the first null next pointer, which means the last element
// keeps its own (already null) pointer and is never written to; the loop tests
// the value it just loaded rather than the node it is about to leave. This is
// pointer chasing, not a fill, so no memset can grow out of it.
void NFS_THISCALL ClearList_7ee350(void* self) {
    void* node = At<void*>(self, 0x00);
    if (node != nullptr) {
        void* next = At<void*>(node, 0x00);
        while (next != nullptr) {
            At<void*>(node, 0x00) = nullptr;
            node = next;
            next = At<void*>(node, 0x00);
        }
    }
    At<void*>(self, 0x04) = nullptr;
    At<void*>(self, 0x00) = nullptr;
    At<unsigned>(self, 0x08) = 0u;
}

// 0x007EE3F3 -- push to the front of a list whose hook is at +0x08.
//
// The new element points at the hook of the old head, so an empty list leaves a
// null there, and the tail is then set to the very element just pushed. The
// test that decides that is a re-read of the field written three instructions
// earlier, not a re-use of the value -- kept as written, because self and the
// element are two pointers the compiler had no reason to assume distinct.
void NFS_THISCALL PushFront_7ee3f3(void* self, void* node) {
    void* const head = At<void*>(self, 0x00);
    At<void*>(node, 0x08) = head != nullptr ? Shift(head, 0x08) : nullptr;
    ++At<unsigned>(self, 0x08);
    At<void*>(self, 0x00) = node;
    if (At<void*>(node, 0x08) == nullptr) {
        At<void*>(self, 0x04) = node;
    }
}

// 0x007EE41B -- push to the back of the same list. The old tail's hook gets the
// address of the new element's hook; an empty list gets a head instead.
void NFS_THISCALL PushBack_7ee41b(void* self, void* node) {
    void* const tail = At<void*>(self, 0x04);
    void* const tail_hook = tail != nullptr ? Shift(tail, 0x08) : nullptr;
    void* const node_hook = Shift(node, 0x08);
    *static_cast<void**>(node_hook) = nullptr;
    ++At<unsigned>(self, 0x08);
    At<void*>(self, 0x04) = node;
    if (tail_hook == nullptr) {
        At<void*>(self, 0x00) = node;
    } else {
        *static_cast<void**>(tail_hook) = node_hook;
    }
}

// 0x007EE44B -- pop the front of the same list and answer the element that came
// off, null for an empty list. The answer is not incidental: eax is loaded once
// at the top and never written again, and both callers read it -- 0x007ED48D
// keeps it in edi across a second call, 0x007ED5A2 stores it into a field.
void* NFS_THISCALL PopFront_7ee44b(void* self) {
    void* const head = At<void*>(self, 0x00);
    if (head == nullptr) {
        return nullptr;
    }
    if (head == At<void*>(self, 0x04)) {
        At<void*>(self, 0x04) = nullptr;
        At<void*>(self, 0x00) = nullptr;
    } else {
        void* const hook = At<void*>(head, 0x08);
        At<void*>(self, 0x00) = hook != nullptr ? Shift(hook, -0x08) : nullptr;
    }
    --At<unsigned>(self, 0x08);
    At<void*>(head, 0x08) = nullptr;
    return head;
}

// 0x007EE477 -- insert after a given element, or at the front when none is
// given. The original reaches the front case with a plain `call 0x007EE3F3`
// leaving ecx alone, so it is the same this; the replacement above stands at
// that address now, and it is called by name -- going through OriginalAt would
// land on our own jump and come straight back here.
void NFS_THISCALL InsertAfter_7ee477(void* self, void* where, void* node) {
    if (where == nullptr) {
        PushFront_7ee3f3(self, node);
        return;
    }
    // The tail moves before the links are touched, and the test is on the old
    // contents of the hook -- appending after the last element.
    if (At<void*>(where, 0x08) == nullptr) {
        At<void*>(self, 0x04) = node;
    }
    void* const following = At<void*>(where, 0x08);
    void* const node_hook = Shift(node, 0x08);
    *static_cast<void**>(node_hook) = following;
    At<void*>(where, 0x08) = node_hook;
    ++At<unsigned>(self, 0x08);
}

// 0x007EE4AB -- unlink one element of the hook-at-+0x08 list, answering whether
// it was found. Two arguments are taken off the stack (`ret 8`) and only the
// first is ever read; the second is passed as 0 from 0x007ED4B5 and as a live
// register from 0x007ED748, and the body ignores both.
//
// The search loop has a branch that cannot be taken: after `edx = prev->next`
// the original still asks whether edx is null before subtracting eight, and the
// loop is only entered while the previous next pointer was non-null. It is the
// same null-checked hook-to-element conversion inlined once more, and it is
// kept here so the shape stays recognisable.
bool NFS_THISCALL Erase_7ee4ab(void* self, void* node, void* unused) {
    (void)unused;
    void* const head = At<void*>(self, 0x00);
    if (node == head) {
        --At<unsigned>(self, 0x08);
        if (node == At<void*>(self, 0x04)) {
            At<void*>(self, 0x00) = nullptr;
            At<void*>(self, 0x04) = nullptr;
        } else {
            void* const hook = At<void*>(node, 0x08);
            At<void*>(self, 0x00) =
                hook != nullptr ? Shift(hook, -0x08) : nullptr;
        }
        At<void*>(node, 0x08) = nullptr;
        return true;
    }
    if (head == nullptr) {
        return false;
    }
    void* const target = node != nullptr ? Shift(node, 0x08) : nullptr;
    void* previous = head;
    if (At<void*>(previous, 0x08) != nullptr) {
        for (;;) {
            void* const link = At<void*>(previous, 0x08);
            if (link == target) {
                break;
            }
            previous = link != nullptr ? Shift(link, -0x08) : nullptr;
            if (At<void*>(previous, 0x08) == nullptr) {
                break;
            }
        }
    }
    void* const found = At<void*>(previous, 0x08);
    if (found == nullptr || found != target) {
        return false;
    }
    --At<unsigned>(self, 0x08);
    At<void*>(previous, 0x08) = At<void*>(node, 0x08);
    if (node == At<void*>(self, 0x04)) {
        At<void*>(self, 0x04) = previous;
    }
    At<void*>(node, 0x08) = nullptr;
    return true;
}

// 0x007EE548 -- push to the front of the other layout, hook at +0x00. The same
// body as 0x007EE3F3 with every hook conversion gone.
void NFS_THISCALL PushFront_7ee548(void* self, void* node) {
    At<void*>(node, 0x00) = At<void*>(self, 0x00);
    ++At<unsigned>(self, 0x08);
    At<void*>(self, 0x00) = node;
    if (At<void*>(node, 0x00) == nullptr) {
        At<void*>(self, 0x04) = node;
    }
}

// 0x007EE5E3 -- unlink one element of the hook-at-+0x00 list. The counterpart
// of 0x007EE4AB, and the missing element is answered the same way, in al.
//
// One difference worth keeping: here an empty rest of the list returns without
// clearing the element's own pointer, because the original jumps past the store
// at 0x007EE63C rather than to it. 0x007EE4AB reaches the same answer by
// falling into a second comparison instead.
bool NFS_THISCALL Erase_7ee5e3(void* self, void* node, void* unused) {
    (void)unused;
    void* const head = At<void*>(self, 0x00);
    if (node == head) {
        --At<unsigned>(self, 0x08);
        if (node == At<void*>(self, 0x04)) {
            At<void*>(self, 0x00) = nullptr;
            At<void*>(self, 0x04) = nullptr;
        } else {
            At<void*>(self, 0x00) = At<void*>(node, 0x00);
        }
        At<void*>(node, 0x00) = nullptr;
        return true;
    }
    if (head == nullptr) {
        return false;
    }
    if (At<void*>(head, 0x00) == nullptr) {
        return false;
    }
    void* previous = head;
    for (;;) {
        void* const link = At<void*>(previous, 0x00);
        if (link == node) {
            break;
        }
        previous = link;
        if (At<void*>(previous, 0x00) == nullptr) {
            break;
        }
    }
    void* const found = At<void*>(previous, 0x00);
    if (found == nullptr || found != node) {
        return false;
    }
    --At<unsigned>(self, 0x08);
    At<void*>(previous, 0x00) = At<void*>(node, 0x00);
    if (node == At<void*>(self, 0x04)) {
        At<void*>(self, 0x04) = previous;
    }
    At<void*>(node, 0x00) = nullptr;
    return true;
}

// 0x007EE665 -- the constructor of the owner: four empty list containers at
// +0x00, +0x28, +0x70 and +0x7C, and three sub-objects at +0x0C, +0x34 and
// +0x54 handed to the 0x1C-sized constructor, which is ours already and is
// therefore called by name.
//
// this is answered in eax and the answer is used: 0x007EE11F takes it straight
// into `lea ecx,[eax+0x9C]`.
//
// The three zeroed words of each container are written tail, head, count -- the
// order the original chose. The one at +0x54 gets no zeroing at all, because
// the sub-object constructor there covers +0x54..+0x70 by itself.


// 0x007EE6AD -- the destructor of the same owner: three of its four lists are
// emptied by the hook-at-+0x00 walker, and the fourth, the one at +0x00 with
// the hook at +0x08, by the walker at 0x007EE314, which is still the game's.
// The original leaves that last one as a tail `jmp` with ecx already set.
//
// The two calls the original makes to 0x007EE37E go to ClearList_7ee350 here:
// 0x007EE350 and 0x007EE37E are the same thirty-three bytes, and both addresses
// carry that one replacement.


}  // namespace nfs::stl

NFS_BIND_CODE(0x007ee350, nfs::stl::ClearList_7ee350);
NFS_DIAGNOSTIC_CODE(0x007ee350, nfs::stl::ClearList_7ee350);
NFS_BIND_CODE(0x007ee37e, nfs::stl::ClearList_7ee350);
NFS_DIAGNOSTIC_CODE(0x007ee37e, nfs::stl::ClearList_7ee350);
NFS_BIND_CODE(0x007ee3f3, nfs::stl::PushFront_7ee3f3);
NFS_DIAGNOSTIC_CODE(0x007ee3f3, nfs::stl::PushFront_7ee3f3);
NFS_BIND_CODE(0x007ee41b, nfs::stl::PushBack_7ee41b);
NFS_DIAGNOSTIC_CODE(0x007ee41b, nfs::stl::PushBack_7ee41b);
NFS_BIND_CODE(0x007ee44b, nfs::stl::PopFront_7ee44b);
NFS_DIAGNOSTIC_CODE(0x007ee44b, nfs::stl::PopFront_7ee44b);
NFS_BIND_CODE(0x007ee477, nfs::stl::InsertAfter_7ee477);
NFS_DIAGNOSTIC_CODE(0x007ee477, nfs::stl::InsertAfter_7ee477);
NFS_BIND_CODE(0x007ee4ab, nfs::stl::Erase_7ee4ab);
NFS_DIAGNOSTIC_CODE(0x007ee4ab, nfs::stl::Erase_7ee4ab);
NFS_BIND_CODE(0x007ee548, nfs::stl::PushFront_7ee548);
NFS_DIAGNOSTIC_CODE(0x007ee548, nfs::stl::PushFront_7ee548);
NFS_BIND_CODE(0x007ee5e3, nfs::stl::Erase_7ee5e3);
NFS_DIAGNOSTIC_CODE(0x007ee5e3, nfs::stl::Erase_7ee5e3);

// Копии, найденные `make twins` 7 сентября 2026: те же байты по другому
// адресу, каждая проверена на то, что ни один относительный переход не
// уходит за пределы своего тела.
NFS_BIND_CODE(0x007efed8, nfs::stl::PushFront_7ee548);
NFS_DIAGNOSTIC_CODE(0x007efed8, nfs::stl::PushFront_7ee548);
