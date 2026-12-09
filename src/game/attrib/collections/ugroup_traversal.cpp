#include "game/attrib/collections/ugroup_visitor.h"
#include "core/hook.h"

namespace nfs::attrib {
namespace {
UGroupRecord* Records(UGroup* node, unsigned packed, unsigned base) {
    const unsigned address = (packed & 2u) != 0
        ? reinterpret_cast<unsigned>(node) + base * 16u : base;
    return reinterpret_cast<UGroupRecord*>(address);
}
}
// 5CF530: ECX=node, S4=visitor, RET4. The visitor is held across callbacks;
// its vtable and the mutable group counts/base are loaded again at each step.
unsigned NFS_THISCALL UGroup::WalkLeavesFirst(UGroup* node, UGroupVisitor* visitor) {
    const volatile UGroup& live = *node;
    const unsigned entered = visitor->callbacks->enter(visitor, node);
    if ((entered & 0xffu) != 0) {
        unsigned index = 0;
        for (;;) {
            const unsigned char stop = visitor->stopLeaves;
            visitor->stopLeaves = 0;
            if (stop != 0 || index >= live.secondCount) break;
            const unsigned packed = live.packed;
            UGroupRecord* const base = Records(node, packed, live.recordBase);
            const auto* const callbacks = visitor->callbacks;
            UGroupRecord* const leaf = reinterpret_cast<UGroupRecord*>(
                reinterpret_cast<unsigned>(base) + ((packed >> 5) + index) * 16u);
            const unsigned reply = callbacks->leaf(visitor, node, leaf);
            ++index;
            if ((reply & 0xffu) == 0) return visitor->callbacks->leave(visitor, node);
        }
        unsigned char stop = visitor->stopChildren;
        visitor->stopChildren = 0;
        if (stop == 0) {
            unsigned child = 0;
            unsigned offset = 0;
            for (;;) {
                const unsigned packed = live.packed;
                if (child >= (packed >> 5)) break;
                UGroupRecord* const base = Records(node, packed, live.recordBase);
                UGroup* const next = reinterpret_cast<UGroup*>(reinterpret_cast<unsigned>(base) + offset);
                WalkLeavesFirst(next, visitor);
                stop = visitor->stopChildren;
                ++child;
                offset += 16u;
                visitor->stopChildren = 0;
                if (stop != 0) break;
            }
        }
    }
    return visitor->callbacks->leave(visitor, node);
}
} // namespace nfs::attrib
NFS_BIND_CODE(0x005cf530, nfs::attrib::UGroup::WalkLeavesFirst);
NFS_DIAGNOSTIC_CODE(0x005cf530, nfs::attrib::UGroup::WalkLeavesFirst);

namespace nfs::attrib {
namespace {
// The native frame holds the full visitor pointer separately after replacing
// the low byte of its own public S4 word with Enter's reply.
unsigned __attribute__((noipa, optimize("no-optimize-sibling-calls")))
WalkChildrenFirstArguments(UGroup* node, UGroupVisitor* visitor, volatile unsigned* visitorWord) {
    const volatile UGroup& live = *node;
    const unsigned entered = visitor->callbacks->enter(visitor, node);
    auto* const enteredByte = reinterpret_cast<volatile unsigned char*>(visitorWord);
    *enteredByte = static_cast<unsigned char>(entered);
    if ((entered & 0xffu) != 0 && (live.packed & 0xffffffe0u) != 0) {
        unsigned child = 0;
        unsigned offset = 0;
        do {
            const unsigned char stop = visitor->stopChildren;
            visitor->stopChildren = 0;
            if (stop != 0) break;
            // Native loads the relative bit before the base and rereads the
            // child count after recursion, before deciding to read stop again.
            const unsigned packed = live.packed;
            UGroupRecord* const base = Records(node, packed, live.recordBase);
            UGroup* const next = reinterpret_cast<UGroup*>(reinterpret_cast<unsigned>(base) + offset);
            UGroup::WalkChildrenFirst(next, visitor);
            const unsigned count = live.packed >> 5;
            ++child;
            offset += 16u;
            if (child >= count) break;
        } while (true);
    }
    if (*enteredByte != 0) {
        unsigned index = 0;
        for (;;) {
            const unsigned char stop = visitor->stopLeaves;
            visitor->stopLeaves = 0;
            if (stop != 0 || index >= live.secondCount) break;
            const unsigned packed = live.packed;
            UGroupRecord* const base = Records(node, packed, live.recordBase);
            const auto* const callbacks = visitor->callbacks;
            UGroupRecord* const leaf = reinterpret_cast<UGroupRecord*>(
                reinterpret_cast<unsigned>(base) + ((packed >> 5) + index) * 16u);
            const unsigned reply = callbacks->leaf(visitor, node, leaf);
            ++index;
            if ((reply & 0xffu) == 0) break;
        }
    }
    return visitor->callbacks->leave(visitor, node);
}
}
// 5CF480: ECX=node, S4=visitor. The helper borrows that same S4 cell;
// recursion receives a new outgoing visitor word. Full Leave EAX and RET4.
unsigned UGroup::WalkChildrenFirst(UGroup*, UGroupVisitor*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl 8(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\taddl $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\tret $4"
                 : : "i"(&WalkChildrenFirstArguments) : "memory");
}
} // namespace nfs::attrib

NFS_BIND_CODE(0x005cf480, nfs::attrib::UGroup::WalkChildrenFirst);
NFS_DIAGNOSTIC_CODE(0x005cf480, nfs::attrib::UGroup::WalkChildrenFirst);
