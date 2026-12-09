#include "game/containers/linked_list.h"
#include "game/stl/original_data/low_rdata.h"

#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "game/memory/legacy/memory.h"
#include "game/memory/pools/objpool.h"
#include "game/memory/pools/pooled_list_nodes.h"

namespace nfs::containers {
namespace {

// Same four stores as LinkAtTail. The native entry also returns the new
// hook in EAX and the old tail in EDX, and removes the stack argument.
template <unsigned Identity>
__attribute__((naked, noipa))
RingLinks* NFS_THISCALL AppendRingHook(RingLinks*, RingLinks*) {
    asm volatile(
        "movl %c[previous](%%ecx),%%edx\n\tmovl 4(%%esp),%%eax\n\t"
        "movl %%eax,(%%edx)\n\tmovl %%eax,%c[previous](%%ecx)\n\t"
        "movl %%edx,%c[previous](%%eax)\n\tmovl %%ecx,(%%eax)\n\tret $4"
        : : [previous] "i"(offsetof(RingLinks, previous)) : "memory");
}

}  // namespace

RingLinks* NFS_THISCALL RingLinks::InitializeSentinel(RingLinks* sentinel) {
    auto& links = *static_cast<volatile RingLinks*>(sentinel);
    links.next = sentinel;
    links.previous = sentinel;
    return sentinel;
}

void RingLinks::LinkAtTail(void* node) {
    void* const last = previous;
    static_cast<RingLinks*>(last)->next = node;
    previous = node;
    static_cast<RingLinks*>(node)->previous = last;
    static_cast<RingLinks*>(node)->next = this;
}

void RingLinks::LinkAtHead(void* node) {
    void* const first = next;
    next = node;
    static_cast<RingLinks*>(first)->previous = node;
    static_cast<RingLinks*>(node)->previous = this;
    static_cast<RingLinks*>(node)->next = first;
}

void* RingLinks::InsertSorted(Compare* compare, void* node) {
    auto* stop = static_cast<RingLinks*>(next);
    while (stop != this) {
        if (compare(node, stop) == 0) {
            break;
        }
        stop = static_cast<RingLinks*>(stop->next);
    }
    void* const prev = stop->previous;
    static_cast<RingLinks*>(prev)->next = node;
    stop->previous = node;
    static_cast<RingLinks*>(node)->next = stop;
    static_cast<RingLinks*>(node)->previous = prev;
    return node;
}

void* RingLinks::AppendValue(unsigned value) {
    void* const node = memory::PooledListNodes::Allocate();
    if (node == nullptr) {
        void* const tail = previous;
        StoreWord(tail, offsetof(RingLinks, next), node);
        StoreWord(this, offsetof(RingLinks, previous), node);
        StoreWord(Opaque(node), offsetof(RingLinks, next), this);
        StoreWord(node, offsetof(RingLinks, previous), tail);
        return node;
    }
    StoreWord(node, offsetof(RingValueNode, value), value);
    void* const tail = previous;
    StoreWord(tail, offsetof(RingLinks, next), node);
    StoreWord(this, offsetof(RingLinks, previous), node);
    StoreWord(node, offsetof(RingLinks, next), this);
    StoreWord(node, offsetof(RingLinks, previous), tail);
    return node;
}

RingLinks* RingLinks::ClearPooled() {
    auto* const fields = static_cast<volatile RingLinks*>(this);
    auto* node = static_cast<RingLinks*>(fields->next);
    while (node != this) {
        const auto* const links = static_cast<const volatile RingLinks*>(node);
        void* const ahead = links->next;
        void* const back = links->previous;
        static_cast<volatile RingLinks*>(back)->next = ahead;
        static_cast<volatile RingLinks*>(ahead)->previous = back;
        memory::PooledListNodes::Release(node);
        node = static_cast<RingLinks*>(fields->next);
    }
    return node;
}

void NFS_THISCALL RingLinks::ClearPooledStorage(void* storage) {
    static_cast<RingLinks*>(storage)->ClearPooled();
}

void RingLinks::ClearPooled(memory::ObjPool** pool) {
    auto* node = static_cast<RingLinks*>(next);
    while (node != this) {
        void* const ahead = node->next;
        void* const back = node->previous;
        static_cast<RingLinks*>(back)->next = ahead;
        static_cast<RingLinks*>(ahead)->previous = back;
        (*pool)->ReleaseObject(node);
        node = static_cast<RingLinks*>(next);
    }
}

void RingLinks::ClearDeleting(unsigned hookOffset) {
    auto* node = static_cast<RingLinks*>(next);
    while (node != this) {
        void* const ahead = node->next;
        void* const back = node->previous;
        static_cast<RingLinks*>(back)->next = ahead;
        static_cast<RingLinks*>(ahead)->previous = back;
        void* const object = reinterpret_cast<void*>(
            reinterpret_cast<unsigned>(node) - hookOffset);
        if (object != nullptr) {
            using Delete = void NFS_THISCALL(void*, unsigned);
            auto** const table = *static_cast<void***>(object);
            reinterpret_cast<Delete*>(table[0])(object, 1u);
        }
        node = static_cast<RingLinks*>(next);
    }
}

void RingLinks::ClearDestroying(Destructor* destroy, unsigned nodeSize) {
    auto* node = static_cast<RingLinks*>(next);
    while (node != this) {
        void* const ahead = node->next;
        void* const back = node->previous;
        static_cast<RingLinks*>(back)->next = ahead;
        static_cast<RingLinks*>(ahead)->previous = back;
        destroy(node);
        memory::FastMem::Global().Free(node, nodeSize, nullptr);
        node = static_cast<RingLinks*>(next);
    }
}

void RingLinks::DrainPooled(Destructor* destroy, memory::ObjPool** pool) {
    for (auto* node = static_cast<RingLinks*>(next); node != this;
         node = static_cast<RingLinks*>(next)) {
        void* const back = node->previous;
        void* const ahead = node->next;
        static_cast<RingLinks*>(back)->next = ahead;
        static_cast<RingLinks*>(ahead)->previous = back;
        destroy(node);
        (*pool)->ReleaseObject(node);
    }
}

RingValueNode* NodeList::CreateValueNode(void* next, void* previous, const void* value) {
    return static_cast<RingValueNode*>(CreateWordNode(1u, next, previous, value));
}

void* NodeList::CreateWordNode(unsigned valueWords, void* next, void* previous,
                               const void* value) {
    const volatile NodeValueArguments arguments{next, previous, value};
    return CreateWordNodeArguments(valueWords, arguments);
}

void* NodeList::CreateWordNodeArguments(
    unsigned valueWords, const volatile NodeValueArguments& arguments) {
    typedef unsigned Word __attribute__((may_alias));
    auto* const node = static_cast<volatile Word*>(
        memory::FastMem::Global().Allocate(8u + valueWords * 4u, nullptr));
    if (node == nullptr) {
        return nullptr;
    }

    void* next;
    void* previous;
    const void* value;
    if (valueWords >= 7u) {
        // The wide rep-movsd instances capture the source before link stores.
        next = arguments.next;
        previous = arguments.previous;
        value = arguments.value;
        node[0] = reinterpret_cast<unsigned>(next);
        node[1] = reinterpret_cast<unsigned>(previous);
    } else if (valueWords >= 3u) {
        // Three, four and five words capture the source after both links.
        previous = arguments.previous;
        next = arguments.next;
        node[0] = reinterpret_cast<unsigned>(next);
        node[1] = reinterpret_cast<unsigned>(previous);
        value = arguments.value;
    } else {
        next = arguments.next;
        previous = arguments.previous;
        node[0] = reinterpret_cast<unsigned>(next);
        value = arguments.value;
        node[1] = reinterpret_cast<unsigned>(previous);
    }

    const auto* const source = static_cast<const volatile Word*>(value);
    for (unsigned index = 0; index < valueWords; ++index) {
        const unsigned word = source[index];
        node[index + 2u] = word;
    }
    return const_cast<Word*>(node);
}

void* NodeList::CreateTaggedValueNode(void* next, void* previous, const void* value) {
    const volatile NodeValueArguments arguments{next, previous, value};
    return CreateTaggedValueNodeArguments(arguments);
}

void* NodeList::CreateTaggedValueNodeArguments(
    const volatile NodeValueArguments& arguments) {
    typedef unsigned Word __attribute__((may_alias));
    auto* const node = static_cast<volatile Word*>(memory::FastMem::Global().Allocate(
        0x18u, reinterpret_cast<const char*>(NFS_AT(stlPoolTag))));
    if (node == nullptr) return nullptr;
    void* const previous = arguments.previous;
    void* const next = arguments.next;
    node[0] = reinterpret_cast<unsigned>(next);
    node[1] = reinterpret_cast<unsigned>(previous);
    const auto* const source = static_cast<const volatile Word*>(arguments.value);
    for (unsigned index = 0; index < 4u; ++index) {
        const unsigned word = source[index];
        node[index + 2u] = word;
    }
    return const_cast<Word*>(node);
}

void* NodeList::CreateSentinel(unsigned nodeSize) {
    void* const block = memory::FastMem::Global().Allocate(nodeSize, nullptr);
    if (block != nullptr) {
        static_cast<RingLinks*>(block)->next = block;
    }
    // The second condition tests the address of the word, not the allocation.
    auto** const second = reinterpret_cast<void**>(
        reinterpret_cast<unsigned>(block) + 4u);
    if (second != nullptr) {
        *second = block;
    }
    return block;
}

namespace {
void* LinkSentinel(void* block) {
    if (block != nullptr) {
        static_cast<volatile RingLinks*>(block)->next = block;
    }
    auto* const second = reinterpret_cast<void* volatile*>(
        reinterpret_cast<unsigned>(block) + 4u);
    if (second != nullptr) {
        *second = block;
    }
    return block;
}
}  // namespace

void* NodeList::CreateRequiredSentinel(unsigned nodeSize) {
    void* const block = memory::FastMem::Global().Allocate(nodeSize, nullptr);
    // AEMS callers retain their accepted allocation-exhaustion trap.
    if (block == nullptr) {
        __builtin_trap();
    }
    return LinkSentinel(block);
}

void* NodeList::CreateTaggedSentinel(unsigned nodeSize, const char* tag) {
    return LinkSentinel(memory::FastMem::Global().Allocate(nodeSize, tag));
}

void* NodeList::InitializeRequired(unsigned nodeSize) {
    auto* const fields = static_cast<volatile NodeList*>(this);
    fields->head = static_cast<RingLinks*>(CreateRequiredSentinel(nodeSize));
    fields->size = 0;
    return this;
}

void* NodeList::InitializeTagged(unsigned nodeSize, const char* tag) {
    auto* const fields = static_cast<volatile NodeList*>(this);
    fields->head = static_cast<RingLinks*>(CreateTaggedSentinel(nodeSize, tag));
    fields->size = 0;
    return this;
}

void* NodeList::Initialize(unsigned nodeSize) {
    head = static_cast<RingLinks*>(CreateSentinel(nodeSize));
    size = 0;
    return this;
}

void* NodeList::InitializeFrom(SentinelFactory* create) {
    head = static_cast<RingLinks*>(create());
    size = 0;
    return this;
}

void NodeList::AddSize(unsigned count) {
    size += count;
}

void** NodeList::Erase(void** result, RingLinks* node,
                       unsigned nodeSize, bool tagged) {
    void* const ahead = node->next;
    if (node != head) {
        static_cast<RingLinks*>(node->previous)->next = node->next;
        static_cast<RingLinks*>(node->next)->previous = node->previous;
        memory::FastMem::Global().Free(
            node, nodeSize, tagged ? memory::kStlTag : nullptr);
        --size;
    }
    *result = ahead;
    return result;
}

void NodeList::ClearDetached(unsigned nodeSize) {
    RingLinks* sentinel = head;
    auto* node = static_cast<RingLinks*>(sentinel->next);
    sentinel->next = sentinel;
    sentinel = head;
    sentinel->previous = sentinel;
    size = 0;
    while (node != head) {
        void* const ahead = node->next;
        memory::FastMem::Global().Free(node, nodeSize, nullptr);
        node = static_cast<RingLinks*>(ahead);
    }
}

void NodeList::DrainCaptured(unsigned nodeSize) {
    RingLinks* const sentinel = head;
    auto* node = static_cast<RingLinks*>(sentinel->next);
    sentinel->next = sentinel;
    sentinel->previous = sentinel;
    size = 0;
    while (node != sentinel) {
        void* const ahead = node->next;
        memory::FastMem::Global().Free(node, nodeSize, nullptr);
        node = static_cast<RingLinks*>(ahead);
    }
}

void NodeList::DestroyCapturedStorage() {
    constexpr unsigned nodeBytes = sizeof(RingValueNode);
    DrainCaptured(nodeBytes);
    ReleaseSentinelStorage(nodeBytes);
}

void NodeList::DestroyDetachedStorage(unsigned nodeSize) {
    ClearDetached(nodeSize);
    ReleaseSentinelStorage(nodeSize);
}

void NodeList::ReleaseSentinelStorage(unsigned nodeSize) {
    // Clear may replace the head. The owner still holds the sentinel while
    // it goes back into its own size bucket, even if the node list is empty.
    auto& fields = *static_cast<volatile NodeList*>(this);
    RingLinks* const sentinel = fields.head;
    if (sentinel != nullptr) {
        memory::FastMem::Global().Free(sentinel, nodeSize, nullptr);
    }
    fields.head = nullptr;
}

}  // namespace nfs::containers

NFS_BIND_CODE(0x00462190, nfs::containers::AppendRingHook<0x00462190>);
NFS_DIAGNOSTIC_CODE(0x00462190, nfs::containers::AppendRingHook<0x00462190>);
NFS_BIND_CODE(0x004622f0, nfs::containers::AppendRingHook<0x004622f0>);
NFS_DIAGNOSTIC_CODE(0x004622f0, nfs::containers::AppendRingHook<0x004622f0>);
NFS_BIND_CODE(0x00462350, nfs::containers::AppendRingHook<0x00462350>);
NFS_DIAGNOSTIC_CODE(0x00462350, nfs::containers::AppendRingHook<0x00462350>);
NFS_BIND_CODE(0x0046f150, nfs::containers::AppendRingHook<0x0046f150>);
NFS_DIAGNOSTIC_CODE(0x0046f150, nfs::containers::AppendRingHook<0x0046f150>);
NFS_BIND_CODE(0x0046f1f0, nfs::containers::AppendRingHook<0x0046f1f0>);
NFS_DIAGNOSTIC_CODE(0x0046f1f0, nfs::containers::AppendRingHook<0x0046f1f0>);
NFS_BIND_CODE(0x004ff5c0, nfs::containers::AppendRingHook<0x004ff5c0>);
NFS_DIAGNOSTIC_CODE(0x004ff5c0, nfs::containers::AppendRingHook<0x004ff5c0>);
NFS_BIND_CODE(0x004ff6f0, nfs::containers::AppendRingHook<0x004ff6f0>);
NFS_DIAGNOSTIC_CODE(0x004ff6f0, nfs::containers::AppendRingHook<0x004ff6f0>);
NFS_BIND_CODE(0x004ff880, nfs::containers::AppendRingHook<0x004ff880>);
NFS_DIAGNOSTIC_CODE(0x004ff880, nfs::containers::AppendRingHook<0x004ff880>);
NFS_BIND_CODE(0x004ff8d0, nfs::containers::AppendRingHook<0x004ff8d0>);
NFS_DIAGNOSTIC_CODE(0x004ff8d0, nfs::containers::AppendRingHook<0x004ff8d0>);
NFS_BIND_CODE(0x004ff940, nfs::containers::AppendRingHook<0x004ff940>);
NFS_DIAGNOSTIC_CODE(0x004ff940, nfs::containers::AppendRingHook<0x004ff940>);
NFS_BIND_CODE(0x004ff9c0, nfs::containers::AppendRingHook<0x004ff9c0>);
NFS_DIAGNOSTIC_CODE(0x004ff9c0, nfs::containers::AppendRingHook<0x004ff9c0>);
NFS_BIND_CODE(0x004ffa00, nfs::containers::AppendRingHook<0x004ffa00>);
NFS_DIAGNOSTIC_CODE(0x004ffa00, nfs::containers::AppendRingHook<0x004ffa00>);
NFS_BIND_CODE(0x004ffa80, nfs::containers::AppendRingHook<0x004ffa80>);
NFS_DIAGNOSTIC_CODE(0x004ffa80, nfs::containers::AppendRingHook<0x004ffa80>);
NFS_BIND_CODE(0x004ffae0, nfs::containers::AppendRingHook<0x004ffae0>);
NFS_DIAGNOSTIC_CODE(0x004ffae0, nfs::containers::AppendRingHook<0x004ffae0>);
NFS_BIND_CODE(0x004ffb40, nfs::containers::AppendRingHook<0x004ffb40>);
NFS_DIAGNOSTIC_CODE(0x004ffb40, nfs::containers::AppendRingHook<0x004ffb40>);
NFS_BIND_CODE(0x004ffb80, nfs::containers::AppendRingHook<0x004ffb80>);
NFS_DIAGNOSTIC_CODE(0x004ffb80, nfs::containers::AppendRingHook<0x004ffb80>);
NFS_BIND_CODE(0x004ffc40, nfs::containers::AppendRingHook<0x004ffc40>);
NFS_DIAGNOSTIC_CODE(0x004ffc40, nfs::containers::AppendRingHook<0x004ffc40>);
NFS_BIND_CODE(0x004ffd00, nfs::containers::AppendRingHook<0x004ffd00>);
NFS_DIAGNOSTIC_CODE(0x004ffd00, nfs::containers::AppendRingHook<0x004ffd00>);
NFS_BIND_CODE(0x004ffd50, nfs::containers::AppendRingHook<0x004ffd50>);
NFS_DIAGNOSTIC_CODE(0x004ffd50, nfs::containers::AppendRingHook<0x004ffd50>);
NFS_BIND_CODE(0x004ffdb0, nfs::containers::AppendRingHook<0x004ffdb0>);
NFS_DIAGNOSTIC_CODE(0x004ffdb0, nfs::containers::AppendRingHook<0x004ffdb0>);
NFS_BIND_CODE(0x005198f0, nfs::containers::AppendRingHook<0x005198f0>);
NFS_DIAGNOSTIC_CODE(0x005198f0, nfs::containers::AppendRingHook<0x005198f0>);
NFS_BIND_CODE(0x00519b90, nfs::containers::AppendRingHook<0x00519b90>);
NFS_DIAGNOSTIC_CODE(0x00519b90, nfs::containers::AppendRingHook<0x00519b90>);
NFS_BIND_CODE(0x00519c40, nfs::containers::AppendRingHook<0x00519c40>);
NFS_DIAGNOSTIC_CODE(0x00519c40, nfs::containers::AppendRingHook<0x00519c40>);
NFS_BIND_CODE(0x00519cc0, nfs::containers::AppendRingHook<0x00519cc0>);
NFS_DIAGNOSTIC_CODE(0x00519cc0, nfs::containers::AppendRingHook<0x00519cc0>);
NFS_BIND_CODE(0x00519de0, nfs::containers::AppendRingHook<0x00519de0>);
NFS_DIAGNOSTIC_CODE(0x00519de0, nfs::containers::AppendRingHook<0x00519de0>);
NFS_BIND_CODE(0x00519e60, nfs::containers::AppendRingHook<0x00519e60>);
NFS_DIAGNOSTIC_CODE(0x00519e60, nfs::containers::AppendRingHook<0x00519e60>);
NFS_BIND_CODE(0x00577ab0, nfs::containers::AppendRingHook<0x00577ab0>);
NFS_DIAGNOSTIC_CODE(0x00577ab0, nfs::containers::AppendRingHook<0x00577ab0>);
NFS_BIND_CODE(0x00654c40, nfs::containers::AppendRingHook<0x00654c40>);
NFS_DIAGNOSTIC_CODE(0x00654c40, nfs::containers::AppendRingHook<0x00654c40>);
NFS_BIND_CODE(0x00654d70, nfs::containers::AppendRingHook<0x00654d70>);
NFS_DIAGNOSTIC_CODE(0x00654d70, nfs::containers::AppendRingHook<0x00654d70>);
NFS_BIND_CODE(0x00654e00, nfs::containers::AppendRingHook<0x00654e00>);
NFS_DIAGNOSTIC_CODE(0x00654e00, nfs::containers::AppendRingHook<0x00654e00>);
NFS_BIND_CODE(0x00654eb0, nfs::containers::AppendRingHook<0x00654eb0>);
NFS_DIAGNOSTIC_CODE(0x00654eb0, nfs::containers::AppendRingHook<0x00654eb0>);
NFS_BIND_CODE(0x00654f10, nfs::containers::AppendRingHook<0x00654f10>);
NFS_DIAGNOSTIC_CODE(0x00654f10, nfs::containers::AppendRingHook<0x00654f10>);
NFS_BIND_CODE(0x00654f60, nfs::containers::AppendRingHook<0x00654f60>);
NFS_DIAGNOSTIC_CODE(0x00654f60, nfs::containers::AppendRingHook<0x00654f60>);
NFS_BIND_CODE(0x00694b10, nfs::containers::AppendRingHook<0x00694b10>);
NFS_DIAGNOSTIC_CODE(0x00694b10, nfs::containers::AppendRingHook<0x00694b10>);
NFS_BIND_CODE(0x00694ba0, nfs::containers::AppendRingHook<0x00694ba0>);
NFS_DIAGNOSTIC_CODE(0x00694ba0, nfs::containers::AppendRingHook<0x00694ba0>);
NFS_BIND_CODE(0x006cc030, nfs::containers::AppendRingHook<0x006cc030>);
NFS_DIAGNOSTIC_CODE(0x006cc030, nfs::containers::AppendRingHook<0x006cc030>);
NFS_BIND_CODE(0x006cc0b0, nfs::containers::AppendRingHook<0x006cc0b0>);
NFS_DIAGNOSTIC_CODE(0x006cc0b0, nfs::containers::AppendRingHook<0x006cc0b0>);
NFS_BIND_CODE(0x00725860, nfs::containers::AppendRingHook<0x00725860>);
NFS_DIAGNOSTIC_CODE(0x00725860, nfs::containers::AppendRingHook<0x00725860>);
NFS_BIND_CODE(0x007258e0, nfs::containers::AppendRingHook<0x007258e0>);
NFS_DIAGNOSTIC_CODE(0x007258e0, nfs::containers::AppendRingHook<0x007258e0>);
NFS_BIND_CODE(0x00725960, nfs::containers::AppendRingHook<0x00725960>);
NFS_DIAGNOSTIC_CODE(0x00725960, nfs::containers::AppendRingHook<0x00725960>);
NFS_BIND_CODE(0x007259c0, nfs::containers::AppendRingHook<0x007259c0>);
NFS_DIAGNOSTIC_CODE(0x007259c0, nfs::containers::AppendRingHook<0x007259c0>);
NFS_BIND_CODE(0x00725a00, nfs::containers::AppendRingHook<0x00725a00>);
NFS_DIAGNOSTIC_CODE(0x00725a00, nfs::containers::AppendRingHook<0x00725a00>);
NFS_BIND_CODE(0x00725b70, nfs::containers::AppendRingHook<0x00725b70>);
NFS_DIAGNOSTIC_CODE(0x00725b70, nfs::containers::AppendRingHook<0x00725b70>);
NFS_BIND_CODE(0x00725c70, nfs::containers::AppendRingHook<0x00725c70>);
NFS_DIAGNOSTIC_CODE(0x00725c70, nfs::containers::AppendRingHook<0x00725c70>);
NFS_BIND_CODE(0x00725d40, nfs::containers::AppendRingHook<0x00725d40>);
NFS_DIAGNOSTIC_CODE(0x00725d40, nfs::containers::AppendRingHook<0x00725d40>);
NFS_BIND_CODE(0x00725da0, nfs::containers::AppendRingHook<0x00725da0>);
NFS_DIAGNOSTIC_CODE(0x00725da0, nfs::containers::AppendRingHook<0x00725da0>);
NFS_BIND_CODE(0x00725de0, nfs::containers::AppendRingHook<0x00725de0>);
NFS_DIAGNOSTIC_CODE(0x00725de0, nfs::containers::AppendRingHook<0x00725de0>);
NFS_BIND_CODE(0x00725ea0, nfs::containers::AppendRingHook<0x00725ea0>);
NFS_DIAGNOSTIC_CODE(0x00725ea0, nfs::containers::AppendRingHook<0x00725ea0>);
NFS_BIND_CODE(0x00725ee0, nfs::containers::AppendRingHook<0x00725ee0>);
NFS_DIAGNOSTIC_CODE(0x00725ee0, nfs::containers::AppendRingHook<0x00725ee0>);
NFS_BIND_CODE(0x00725f20, nfs::containers::AppendRingHook<0x00725f20>);
NFS_DIAGNOSTIC_CODE(0x00725f20, nfs::containers::AppendRingHook<0x00725f20>);
NFS_BIND_CODE(0x0073ebe0, nfs::containers::AppendRingHook<0x0073ebe0>);
NFS_DIAGNOSTIC_CODE(0x0073ebe0, nfs::containers::AppendRingHook<0x0073ebe0>);
NFS_BIND_CODE(0x0073ee70, nfs::containers::AppendRingHook<0x0073ee70>);
NFS_DIAGNOSTIC_CODE(0x0073ee70, nfs::containers::AppendRingHook<0x0073ee70>);
NFS_BIND_CODE(0x0073ef10, nfs::containers::AppendRingHook<0x0073ef10>);
NFS_DIAGNOSTIC_CODE(0x0073ef10, nfs::containers::AppendRingHook<0x0073ef10>);
NFS_BIND_CODE(0x0073ef70, nfs::containers::AppendRingHook<0x0073ef70>);
NFS_DIAGNOSTIC_CODE(0x0073ef70, nfs::containers::AppendRingHook<0x0073ef70>);
NFS_BIND_CODE(0x0073efd0, nfs::containers::AppendRingHook<0x0073efd0>);
NFS_DIAGNOSTIC_CODE(0x0073efd0, nfs::containers::AppendRingHook<0x0073efd0>);
NFS_BIND_CODE(0x0073f030, nfs::containers::AppendRingHook<0x0073f030>);
NFS_DIAGNOSTIC_CODE(0x0073f030, nfs::containers::AppendRingHook<0x0073f030>);
NFS_BIND_CODE(0x0073f0c0, nfs::containers::AppendRingHook<0x0073f0c0>);
NFS_DIAGNOSTIC_CODE(0x0073f0c0, nfs::containers::AppendRingHook<0x0073f0c0>);
NFS_BIND_CODE(0x0073f120, nfs::containers::AppendRingHook<0x0073f120>);
NFS_DIAGNOSTIC_CODE(0x0073f120, nfs::containers::AppendRingHook<0x0073f120>);
NFS_BIND_CODE(0x0073f200, nfs::containers::AppendRingHook<0x0073f200>);
NFS_DIAGNOSTIC_CODE(0x0073f200, nfs::containers::AppendRingHook<0x0073f200>);
NFS_BIND_CODE(0x0073f390, nfs::containers::AppendRingHook<0x0073f390>);
NFS_DIAGNOSTIC_CODE(0x0073f390, nfs::containers::AppendRingHook<0x0073f390>);
NFS_BIND_CODE(0x0073f4e0, nfs::containers::AppendRingHook<0x0073f4e0>);
NFS_DIAGNOSTIC_CODE(0x0073f4e0, nfs::containers::AppendRingHook<0x0073f4e0>);
NFS_BIND_CODE(0x0073f540, nfs::containers::AppendRingHook<0x0073f540>);
NFS_DIAGNOSTIC_CODE(0x0073f540, nfs::containers::AppendRingHook<0x0073f540>);
NFS_BIND_CODE(0x0074b7f0, nfs::containers::AppendRingHook<0x0074b7f0>);
NFS_DIAGNOSTIC_CODE(0x0074b7f0, nfs::containers::AppendRingHook<0x0074b7f0>);
NFS_BIND_CODE(0x007699f0, nfs::containers::AppendRingHook<0x007699f0>);
NFS_DIAGNOSTIC_CODE(0x007699f0, nfs::containers::AppendRingHook<0x007699f0>);
NFS_BIND_CODE(0x0078f140, nfs::containers::AppendRingHook<0x0078f140>);
NFS_DIAGNOSTIC_CODE(0x0078f140, nfs::containers::AppendRingHook<0x0078f140>);
NFS_BIND_CODE(0x0078f230, nfs::containers::AppendRingHook<0x0078f230>);
NFS_DIAGNOSTIC_CODE(0x0078f230, nfs::containers::AppendRingHook<0x0078f230>);
NFS_BIND_CODE(0x0078f2c0, nfs::containers::AppendRingHook<0x0078f2c0>);
NFS_DIAGNOSTIC_CODE(0x0078f2c0, nfs::containers::AppendRingHook<0x0078f2c0>);
NFS_BIND_CODE(0x0078f420, nfs::containers::AppendRingHook<0x0078f420>);
NFS_DIAGNOSTIC_CODE(0x0078f420, nfs::containers::AppendRingHook<0x0078f420>);
NFS_BIND_CODE(0x0078f540, nfs::containers::AppendRingHook<0x0078f540>);
NFS_DIAGNOSTIC_CODE(0x0078f540, nfs::containers::AppendRingHook<0x0078f540>);
NFS_BIND_CODE(0x007a7e60, nfs::containers::AppendRingHook<0x007a7e60>);
NFS_DIAGNOSTIC_CODE(0x007a7e60, nfs::containers::AppendRingHook<0x007a7e60>);
NFS_BIND_CODE(0x007a7ee0, nfs::containers::AppendRingHook<0x007a7ee0>);
NFS_DIAGNOSTIC_CODE(0x007a7ee0, nfs::containers::AppendRingHook<0x007a7ee0>);
