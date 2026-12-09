#include "game/containers/ordered_tree_cursor.h"
#include "core/hook.h"

namespace nfs::containers {
namespace {
unsigned char EndMarker(OrderedTreeLinks* node, OrderedTreeNilByte nil) {
    return reinterpret_cast<const volatile unsigned char*>(node)[
        static_cast<unsigned>(nil)];
}
unsigned ReplaceLowByte(unsigned word, unsigned char byte) {
    return (word & 0xffffff00u) | byte;
}
}  // namespace

void OrderedTreeCursor::Previous(OrderedTreeNilByte nil) volatile {
    (void)PreviousWithReplies(nil, 0u);
}

OrderedTreeCursor::NativeAdvanceReply OrderedTreeCursor::PreviousWithReplies(
    OrderedTreeNilByte nil, unsigned incomingEdx) volatile {
    auto* const node = static_cast<OrderedTreeLinks*>(current);
    const unsigned char nodeMarker = EndMarker(node, nil);
    unsigned scratch = ReplaceLowByte(incomingEdx, nodeMarker);
    if (nodeMarker != 0) {
        OrderedTreeLinks* const last = node->right;
        current = last;
        return {last, scratch};
    }

    OrderedTreeLinks* candidate = node->left;
    if (EndMarker(candidate, nil) == 0) {
        OrderedTreeLinks* next = candidate->right;
        while (EndMarker(next, nil) == 0) {
            candidate = next;
            next = candidate->right;
        }
        current = candidate;
        // Native EAX keeps the terminating right link, EDX the predecessor.
        return {next, reinterpret_cast<unsigned>(candidate)};
    }

    OrderedTreeLinks* parent = node->parent;
    unsigned char marker = EndMarker(parent, nil);
    scratch = ReplaceLowByte(reinterpret_cast<unsigned>(candidate), marker);
    if (marker != 0) return {parent, scratch};

    for (;;) {
        void* const observed = current;
        scratch = reinterpret_cast<unsigned>(observed);
        if (observed != parent->left) break;
        current = parent;
        parent = parent->parent;
        marker = EndMarker(parent, nil);
        scratch = ReplaceLowByte(scratch, marker);
        if (marker != 0) break;
    }
    // 0x500672 reads the marker again, including after the climb reaches end.
    marker = EndMarker(parent, nil);
    scratch = ReplaceLowByte(scratch, marker);
    if (marker == 0) current = parent;
    return {parent, scratch};
}

template <unsigned Identity, OrderedTreeNilByte Nil>
struct OrderedTreeDecrementEntries {
    __attribute__((force_align_arg_pointer, noipa))
    static void Walk(OrderedTreeCursor* cursor, unsigned incomingEdx,
                     OrderedTreeCursor::NativeAdvanceReply* reply) {
        *reply = cursor->PreviousWithReplies(Nil, incomingEdx);
    }

    __attribute__((naked, noipa, no_icf))
    static void NFS_THISCALL Retreat(OrderedTreeCursor*) {
        // Only the native ingress exposes the original EAX/ECX/EDX protocol.
        asm volatile(
            ".cfi_def_cfa %%esp,4\n\t"
            "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
            ".cfi_offset %%ecx,-8\n\t"
            "sub $8,%%esp\n\t.cfi_adjust_cfa_offset 8\n\t"
            "mov %%esp,%%eax\n\t"
            "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
            "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
            "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
            "call %P0\n\t"
            "add $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\t"
            "mov (%%esp),%%eax\n\t"
            "mov 4(%%esp),%%edx\n\t"
            "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
            "pop %%ecx\n\t.cfi_adjust_cfa_offset -4\n\t"
            ".cfi_restore %%ecx\n\tret"
            : : "i"(&Walk) : "eax", "ecx", "edx", "memory");
    }
};
}  // namespace nfs::containers

NFS_BIND_CODE(0x00500620, nfs::containers::OrderedTreeDecrementEntries<0x00500620u, nfs::containers::OrderedTreeNilByte::Byte15>::Retreat);
NFS_DIAGNOSTIC_CODE(0x00500620, nfs::containers::OrderedTreeDecrementEntries<0x00500620u, nfs::containers::OrderedTreeNilByte::Byte15>::Retreat);
NFS_BIND_CODE(0x00500680, nfs::containers::OrderedTreeDecrementEntries<0x00500680u, nfs::containers::OrderedTreeNilByte::Byte15>::Retreat);
NFS_DIAGNOSTIC_CODE(0x00500680, nfs::containers::OrderedTreeDecrementEntries<0x00500680u, nfs::containers::OrderedTreeNilByte::Byte15>::Retreat);
NFS_BIND_CODE(0x0058b620, nfs::containers::OrderedTreeDecrementEntries<0x0058b620u, nfs::containers::OrderedTreeNilByte::Byte11>::Retreat);
NFS_DIAGNOSTIC_CODE(0x0058b620, nfs::containers::OrderedTreeDecrementEntries<0x0058b620u, nfs::containers::OrderedTreeNilByte::Byte11>::Retreat);
NFS_BIND_CODE(0x0058b680, nfs::containers::OrderedTreeDecrementEntries<0x0058b680u, nfs::containers::OrderedTreeNilByte::Byte15>::Retreat);
NFS_DIAGNOSTIC_CODE(0x0058b680, nfs::containers::OrderedTreeDecrementEntries<0x0058b680u, nfs::containers::OrderedTreeNilByte::Byte15>::Retreat);
NFS_BIND_CODE(0x0058b6e0, nfs::containers::OrderedTreeDecrementEntries<0x0058b6e0u, nfs::containers::OrderedTreeNilByte::Byte15>::Retreat);
NFS_DIAGNOSTIC_CODE(0x0058b6e0, nfs::containers::OrderedTreeDecrementEntries<0x0058b6e0u, nfs::containers::OrderedTreeNilByte::Byte15>::Retreat);
NFS_BIND_CODE(0x005e0190, nfs::containers::OrderedTreeDecrementEntries<0x005e0190u, nfs::containers::OrderedTreeNilByte::Byte21>::Retreat);
NFS_DIAGNOSTIC_CODE(0x005e0190, nfs::containers::OrderedTreeDecrementEntries<0x005e0190u, nfs::containers::OrderedTreeNilByte::Byte21>::Retreat);
NFS_BIND_CODE(0x005e0290, nfs::containers::OrderedTreeDecrementEntries<0x005e0290u, nfs::containers::OrderedTreeNilByte::Byte15>::Retreat);
NFS_DIAGNOSTIC_CODE(0x005e0290, nfs::containers::OrderedTreeDecrementEntries<0x005e0290u, nfs::containers::OrderedTreeNilByte::Byte15>::Retreat);
NFS_BIND_CODE(0x005e0320, nfs::containers::OrderedTreeDecrementEntries<0x005e0320u, nfs::containers::OrderedTreeNilByte::Byte21>::Retreat);
NFS_DIAGNOSTIC_CODE(0x005e0320, nfs::containers::OrderedTreeDecrementEntries<0x005e0320u, nfs::containers::OrderedTreeNilByte::Byte21>::Retreat);
NFS_BIND_CODE(0x005e0380, nfs::containers::OrderedTreeDecrementEntries<0x005e0380u, nfs::containers::OrderedTreeNilByte::Byte15>::Retreat);
NFS_DIAGNOSTIC_CODE(0x005e0380, nfs::containers::OrderedTreeDecrementEntries<0x005e0380u, nfs::containers::OrderedTreeNilByte::Byte15>::Retreat);
NFS_BIND_CODE(0x005e6f20, nfs::containers::OrderedTreeDecrementEntries<0x005e6f20u, nfs::containers::OrderedTreeNilByte::Byte1D>::Retreat);
NFS_DIAGNOSTIC_CODE(0x005e6f20, nfs::containers::OrderedTreeDecrementEntries<0x005e6f20u, nfs::containers::OrderedTreeNilByte::Byte1D>::Retreat);
NFS_BIND_CODE(0x00609550, nfs::containers::OrderedTreeDecrementEntries<0x00609550u, nfs::containers::OrderedTreeNilByte::Byte15>::Retreat);
NFS_DIAGNOSTIC_CODE(0x00609550, nfs::containers::OrderedTreeDecrementEntries<0x00609550u, nfs::containers::OrderedTreeNilByte::Byte15>::Retreat);
NFS_BIND_CODE(0x00609730, nfs::containers::OrderedTreeDecrementEntries<0x00609730u, nfs::containers::OrderedTreeNilByte::Byte19>::Retreat);
NFS_DIAGNOSTIC_CODE(0x00609730, nfs::containers::OrderedTreeDecrementEntries<0x00609730u, nfs::containers::OrderedTreeNilByte::Byte19>::Retreat);
NFS_BIND_CODE(0x00609800, nfs::containers::OrderedTreeDecrementEntries<0x00609800u, nfs::containers::OrderedTreeNilByte::Byte21>::Retreat);
NFS_DIAGNOSTIC_CODE(0x00609800, nfs::containers::OrderedTreeDecrementEntries<0x00609800u, nfs::containers::OrderedTreeNilByte::Byte21>::Retreat);
NFS_BIND_CODE(0x00629930, nfs::containers::OrderedTreeDecrementEntries<0x00629930u, nfs::containers::OrderedTreeNilByte::Byte15>::Retreat);
NFS_DIAGNOSTIC_CODE(0x00629930, nfs::containers::OrderedTreeDecrementEntries<0x00629930u, nfs::containers::OrderedTreeNilByte::Byte15>::Retreat);
NFS_BIND_CODE(0x00655ce0, nfs::containers::OrderedTreeDecrementEntries<0x00655ce0u, nfs::containers::OrderedTreeNilByte::Byte29>::Retreat);
NFS_DIAGNOSTIC_CODE(0x00655ce0, nfs::containers::OrderedTreeDecrementEntries<0x00655ce0u, nfs::containers::OrderedTreeNilByte::Byte29>::Retreat);
NFS_BIND_CODE(0x0066e920, nfs::containers::OrderedTreeDecrementEntries<0x0066e920u, nfs::containers::OrderedTreeNilByte::Byte15>::Retreat);
NFS_DIAGNOSTIC_CODE(0x0066e920, nfs::containers::OrderedTreeDecrementEntries<0x0066e920u, nfs::containers::OrderedTreeNilByte::Byte15>::Retreat);
NFS_BIND_CODE(0x0066e980, nfs::containers::OrderedTreeDecrementEntries<0x0066e980u, nfs::containers::OrderedTreeNilByte::Byte15>::Retreat);
NFS_DIAGNOSTIC_CODE(0x0066e980, nfs::containers::OrderedTreeDecrementEntries<0x0066e980u, nfs::containers::OrderedTreeNilByte::Byte15>::Retreat);
NFS_BIND_CODE(0x0066e9f0, nfs::containers::OrderedTreeDecrementEntries<0x0066e9f0u, nfs::containers::OrderedTreeNilByte::Byte15>::Retreat);
NFS_DIAGNOSTIC_CODE(0x0066e9f0, nfs::containers::OrderedTreeDecrementEntries<0x0066e9f0u, nfs::containers::OrderedTreeNilByte::Byte15>::Retreat);
NFS_BIND_CODE(0x006956c0, nfs::containers::OrderedTreeDecrementEntries<0x006956c0u, nfs::containers::OrderedTreeNilByte::Byte15>::Retreat);
NFS_DIAGNOSTIC_CODE(0x006956c0, nfs::containers::OrderedTreeDecrementEntries<0x006956c0u, nfs::containers::OrderedTreeNilByte::Byte15>::Retreat);
NFS_BIND_CODE(0x006d9dc0, nfs::containers::OrderedTreeDecrementEntries<0x006d9dc0u, nfs::containers::OrderedTreeNilByte::Byte25>::Retreat);
NFS_DIAGNOSTIC_CODE(0x006d9dc0, nfs::containers::OrderedTreeDecrementEntries<0x006d9dc0u, nfs::containers::OrderedTreeNilByte::Byte25>::Retreat);
NFS_BIND_CODE(0x006eb7e0, nfs::containers::OrderedTreeDecrementEntries<0x006eb7e0u, nfs::containers::OrderedTreeNilByte::Byte15>::Retreat);
NFS_DIAGNOSTIC_CODE(0x006eb7e0, nfs::containers::OrderedTreeDecrementEntries<0x006eb7e0u, nfs::containers::OrderedTreeNilByte::Byte15>::Retreat);
NFS_BIND_CODE(0x007264a0, nfs::containers::OrderedTreeDecrementEntries<0x007264a0u, nfs::containers::OrderedTreeNilByte::Byte15>::Retreat);
NFS_DIAGNOSTIC_CODE(0x007264a0, nfs::containers::OrderedTreeDecrementEntries<0x007264a0u, nfs::containers::OrderedTreeNilByte::Byte15>::Retreat);
NFS_BIND_CODE(0x0073fcb0, nfs::containers::OrderedTreeDecrementEntries<0x0073fcb0u, nfs::containers::OrderedTreeNilByte::Byte15>::Retreat);
NFS_DIAGNOSTIC_CODE(0x0073fcb0, nfs::containers::OrderedTreeDecrementEntries<0x0073fcb0u, nfs::containers::OrderedTreeNilByte::Byte15>::Retreat);
NFS_BIND_CODE(0x0076b0d0, nfs::containers::OrderedTreeDecrementEntries<0x0076b0d0u, nfs::containers::OrderedTreeNilByte::Byte15>::Retreat);
NFS_DIAGNOSTIC_CODE(0x0076b0d0, nfs::containers::OrderedTreeDecrementEntries<0x0076b0d0u, nfs::containers::OrderedTreeNilByte::Byte15>::Retreat);
NFS_BIND_CODE(0x0076b450, nfs::containers::OrderedTreeDecrementEntries<0x0076b450u, nfs::containers::OrderedTreeNilByte::Byte15>::Retreat);
NFS_DIAGNOSTIC_CODE(0x0076b450, nfs::containers::OrderedTreeDecrementEntries<0x0076b450u, nfs::containers::OrderedTreeNilByte::Byte15>::Retreat);
NFS_BIND_CODE(0x0076b6f0, nfs::containers::OrderedTreeDecrementEntries<0x0076b6f0u, nfs::containers::OrderedTreeNilByte::Byte15>::Retreat);
NFS_DIAGNOSTIC_CODE(0x0076b6f0, nfs::containers::OrderedTreeDecrementEntries<0x0076b6f0u, nfs::containers::OrderedTreeNilByte::Byte15>::Retreat);
NFS_BIND_CODE(0x0076b880, nfs::containers::OrderedTreeDecrementEntries<0x0076b880u, nfs::containers::OrderedTreeNilByte::Byte15>::Retreat);
NFS_DIAGNOSTIC_CODE(0x0076b880, nfs::containers::OrderedTreeDecrementEntries<0x0076b880u, nfs::containers::OrderedTreeNilByte::Byte15>::Retreat);
NFS_BIND_CODE(0x007928a0, nfs::containers::OrderedTreeDecrementEntries<0x007928a0u, nfs::containers::OrderedTreeNilByte::Byte15>::Retreat);
NFS_DIAGNOSTIC_CODE(0x007928a0, nfs::containers::OrderedTreeDecrementEntries<0x007928a0u, nfs::containers::OrderedTreeNilByte::Byte15>::Retreat);
