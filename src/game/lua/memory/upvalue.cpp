#include "game/lua/memory/upvalue.h"
#include "game/lua/memory/block_allocator.h"

#include "core/original.h"
#include "core/hook.h"

namespace nfs::lua {

OpenUpvalues& OpenUpvalues::Of(ValueStack* state) {
    return *reinterpret_cast<OpenUpvalues*>(state);
}

Upvalue* OpenUpvalues::FindOrCreate(ValueStack* state, Value* slot) {
    OpenUpvalues& list = Of(state);
    Upvalue* volatile* link = &list.head;
    Upvalue* node = list.head;
    const unsigned wanted = reinterpret_cast<unsigned>(slot);
    while (node != nullptr) {
        const unsigned watched = reinterpret_cast<unsigned>(node->value);
        if (watched < wanted) {
            break;
        }
        if (watched == wanted) {
            return node;
        }
        link = &node->next;
        node = node->next;
    }

    auto* const fresh = static_cast<Upvalue*>(
        BlockAllocator::Resize(state, nullptr, 0, 0x14, 0xd));
    fresh->kind = 0xa;
    fresh->mark = 1;
    fresh->value = slot;
    // Allocation can change the held insertion cell. Its new value is linked.
    fresh->next = *link;
    *link = fresh;
    return fresh;
}

void OpenUpvalues::CloseAbove(ValueStack*, const Value*) {
    // Keep the original mark cell unread on the empty-list path.
    asm volatile("lea 4(%%esp),%%eax\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tadd $4,%%esp\n\t"
                 ".cfi_adjust_cfa_offset -4\n\tret"
                 :: "i"(&OpenUpvalues::CloseArguments));
}

void OpenUpvalues::CloseArguments(volatile unsigned* packet) {
    OpenUpvalues& list = Of(reinterpret_cast<ValueStack*>(packet[0]));
    Upvalue* node = list.head;
    if (node == nullptr) {
        return;
    }
    const unsigned mark = packet[1];
    for (;;) {
        const volatile Value* const source = node->value;
        if (reinterpret_cast<unsigned>(source) < mark) {
            return;
        }
        // These reads/stores interleave even when source aliases the node.
        node->closed.kind = source->kind;
        node->closed.payload = source->payload;
        node->value = const_cast<Value*>(&node->closed);
        node = node->next;
        list.head = node;
        if (node == nullptr) {
            return;
        }
    }
}

}  // namespace nfs::lua

// Same cdecl state/slot and full pointer as the former core607310 tail front.
NFS_BIND_CODE(0x00607310, nfs::lua::OpenUpvalues::FindOrCreate);
NFS_DIAGNOSTIC_CODE(0x00607310, nfs::lua::OpenUpvalues::FindOrCreate);
