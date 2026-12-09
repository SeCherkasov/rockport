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

void OrderedTreeCursor::Next(OrderedTreeNilByte nil) volatile {
    (void)NextWithReplies(nil, 0u);
}

OrderedTreeCursor::NativeAdvanceReply OrderedTreeCursor::NextWithReplies(
    OrderedTreeNilByte nil, unsigned incomingEdx) volatile {
    auto* const node = static_cast<OrderedTreeLinks*>(current);
    const unsigned char nodeMarker = EndMarker(node, nil);
    unsigned scratch = ReplaceLowByte(incomingEdx, nodeMarker);
    if (nodeMarker != 0) return {node, scratch};

    OrderedTreeLinks* candidate = node->right;
    if (EndMarker(candidate, nil) == 0) {
        OrderedTreeLinks* next = candidate->left;
        while (EndMarker(next, nil) == 0) {
            candidate = next;
            next = candidate->left;
        }
        current = candidate;
        // Native EAX retains the terminating left link, not the published node.
        return {next, reinterpret_cast<unsigned>(candidate)};
    }

    OrderedTreeLinks* parent = node->parent;
    unsigned char marker = EndMarker(parent, nil);
    scratch = ReplaceLowByte(reinterpret_cast<unsigned>(candidate), marker);
    while (marker == 0) {
        void* const observed = current;
        scratch = reinterpret_cast<unsigned>(observed);
        if (observed != parent->right) break;
        current = parent;
        parent = parent->parent;
        marker = EndMarker(parent, nil);
        scratch = ReplaceLowByte(scratch, marker);
    }
    current = parent;
    return {parent, scratch};
}

template <unsigned Identity, OrderedTreeNilByte Nil>
struct OrderedTreeIncrementEntries {
    __attribute__((force_align_arg_pointer, noipa))
    static void Walk(OrderedTreeCursor* cursor, unsigned incomingEdx,
                     OrderedTreeCursor::NativeAdvanceReply* reply) {
        *reply = cursor->NextWithReplies(Nil, incomingEdx);
    }

    __attribute__((naked, noipa, no_icf))
    static void NFS_THISCALL Advance(OrderedTreeCursor*) {
        // Preserve native ECX and branch-dependent EDX as well as full EAX.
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

NFS_BIND_CODE(0x005006e0, nfs::containers::OrderedTreeIncrementEntries<0x005006e0u, nfs::containers::OrderedTreeNilByte::Byte15>::Advance);
NFS_DIAGNOSTIC_CODE(0x005006e0, nfs::containers::OrderedTreeIncrementEntries<0x005006e0u, nfs::containers::OrderedTreeNilByte::Byte15>::Advance);
NFS_BIND_CODE(0x00504990, nfs::containers::OrderedTreeIncrementEntries<0x00504990u, nfs::containers::OrderedTreeNilByte::Byte15>::Advance);
NFS_DIAGNOSTIC_CODE(0x00504990, nfs::containers::OrderedTreeIncrementEntries<0x00504990u, nfs::containers::OrderedTreeNilByte::Byte15>::Advance);
NFS_BIND_CODE(0x00578b30, nfs::containers::OrderedTreeIncrementEntries<0x00578b30u, nfs::containers::OrderedTreeNilByte::Byte11>::Advance);
NFS_DIAGNOSTIC_CODE(0x00578b30, nfs::containers::OrderedTreeIncrementEntries<0x00578b30u, nfs::containers::OrderedTreeNilByte::Byte11>::Advance);
NFS_BIND_CODE(0x00578b90, nfs::containers::OrderedTreeIncrementEntries<0x00578b90u, nfs::containers::OrderedTreeNilByte::Byte15>::Advance);
NFS_DIAGNOSTIC_CODE(0x00578b90, nfs::containers::OrderedTreeIncrementEntries<0x00578b90u, nfs::containers::OrderedTreeNilByte::Byte15>::Advance);
NFS_BIND_CODE(0x00578bf0, nfs::containers::OrderedTreeIncrementEntries<0x00578bf0u, nfs::containers::OrderedTreeNilByte::Byte15>::Advance);
NFS_DIAGNOSTIC_CODE(0x00578bf0, nfs::containers::OrderedTreeIncrementEntries<0x00578bf0u, nfs::containers::OrderedTreeNilByte::Byte15>::Advance);
NFS_BIND_CODE(0x005dfa30, nfs::containers::OrderedTreeIncrementEntries<0x005dfa30u, nfs::containers::OrderedTreeNilByte::Byte15>::Advance);
NFS_DIAGNOSTIC_CODE(0x005dfa30, nfs::containers::OrderedTreeIncrementEntries<0x005dfa30u, nfs::containers::OrderedTreeNilByte::Byte15>::Advance);
NFS_BIND_CODE(0x005dfad0, nfs::containers::OrderedTreeIncrementEntries<0x005dfad0u, nfs::containers::OrderedTreeNilByte::Byte15>::Advance);
NFS_DIAGNOSTIC_CODE(0x005dfad0, nfs::containers::OrderedTreeIncrementEntries<0x005dfad0u, nfs::containers::OrderedTreeNilByte::Byte15>::Advance);
NFS_BIND_CODE(0x005e6390, nfs::containers::OrderedTreeIncrementEntries<0x005e6390u, nfs::containers::OrderedTreeNilByte::Byte1D>::Advance);
NFS_DIAGNOSTIC_CODE(0x005e6390, nfs::containers::OrderedTreeIncrementEntries<0x005e6390u, nfs::containers::OrderedTreeNilByte::Byte1D>::Advance);
NFS_BIND_CODE(0x005e66b0, nfs::containers::OrderedTreeIncrementEntries<0x005e66b0u, nfs::containers::OrderedTreeNilByte::Byte21>::Advance);
NFS_DIAGNOSTIC_CODE(0x005e66b0, nfs::containers::OrderedTreeIncrementEntries<0x005e66b0u, nfs::containers::OrderedTreeNilByte::Byte21>::Advance);
NFS_BIND_CODE(0x005e6920, nfs::containers::OrderedTreeIncrementEntries<0x005e6920u, nfs::containers::OrderedTreeNilByte::Byte21>::Advance);
NFS_DIAGNOSTIC_CODE(0x005e6920, nfs::containers::OrderedTreeIncrementEntries<0x005e6920u, nfs::containers::OrderedTreeNilByte::Byte21>::Advance);
NFS_BIND_CODE(0x006092a0, nfs::containers::OrderedTreeIncrementEntries<0x006092a0u, nfs::containers::OrderedTreeNilByte::Byte15>::Advance);
NFS_DIAGNOSTIC_CODE(0x006092a0, nfs::containers::OrderedTreeIncrementEntries<0x006092a0u, nfs::containers::OrderedTreeNilByte::Byte15>::Advance);
NFS_BIND_CODE(0x00609790, nfs::containers::OrderedTreeIncrementEntries<0x00609790u, nfs::containers::OrderedTreeNilByte::Byte19>::Advance);
NFS_DIAGNOSTIC_CODE(0x00609790, nfs::containers::OrderedTreeIncrementEntries<0x00609790u, nfs::containers::OrderedTreeNilByte::Byte19>::Advance);
NFS_BIND_CODE(0x00609860, nfs::containers::OrderedTreeIncrementEntries<0x00609860u, nfs::containers::OrderedTreeNilByte::Byte21>::Advance);
NFS_DIAGNOSTIC_CODE(0x00609860, nfs::containers::OrderedTreeIncrementEntries<0x00609860u, nfs::containers::OrderedTreeNilByte::Byte21>::Advance);
NFS_BIND_CODE(0x00629990, nfs::containers::OrderedTreeIncrementEntries<0x00629990u, nfs::containers::OrderedTreeNilByte::Byte15>::Advance);
NFS_DIAGNOSTIC_CODE(0x00629990, nfs::containers::OrderedTreeIncrementEntries<0x00629990u, nfs::containers::OrderedTreeNilByte::Byte15>::Advance);
NFS_BIND_CODE(0x00655a50, nfs::containers::OrderedTreeIncrementEntries<0x00655a50u, nfs::containers::OrderedTreeNilByte::Byte29>::Advance);
NFS_DIAGNOSTIC_CODE(0x00655a50, nfs::containers::OrderedTreeIncrementEntries<0x00655a50u, nfs::containers::OrderedTreeNilByte::Byte29>::Advance);
NFS_BIND_CODE(0x0066e540, nfs::containers::OrderedTreeIncrementEntries<0x0066e540u, nfs::containers::OrderedTreeNilByte::Byte15>::Advance);
NFS_DIAGNOSTIC_CODE(0x0066e540, nfs::containers::OrderedTreeIncrementEntries<0x0066e540u, nfs::containers::OrderedTreeNilByte::Byte15>::Advance);
NFS_BIND_CODE(0x0066ea50, nfs::containers::OrderedTreeIncrementEntries<0x0066ea50u, nfs::containers::OrderedTreeNilByte::Byte15>::Advance);
NFS_DIAGNOSTIC_CODE(0x0066ea50, nfs::containers::OrderedTreeIncrementEntries<0x0066ea50u, nfs::containers::OrderedTreeNilByte::Byte15>::Advance);
NFS_BIND_CODE(0x00675c30, nfs::containers::OrderedTreeIncrementEntries<0x00675c30u, nfs::containers::OrderedTreeNilByte::Byte15>::Advance);
NFS_DIAGNOSTIC_CODE(0x00675c30, nfs::containers::OrderedTreeIncrementEntries<0x00675c30u, nfs::containers::OrderedTreeNilByte::Byte15>::Advance);
NFS_BIND_CODE(0x006955b0, nfs::containers::OrderedTreeIncrementEntries<0x006955b0u, nfs::containers::OrderedTreeNilByte::Byte15>::Advance);
NFS_DIAGNOSTIC_CODE(0x006955b0, nfs::containers::OrderedTreeIncrementEntries<0x006955b0u, nfs::containers::OrderedTreeNilByte::Byte15>::Advance);
NFS_BIND_CODE(0x006cde50, nfs::containers::OrderedTreeIncrementEntries<0x006cde50u, nfs::containers::OrderedTreeNilByte::Byte25>::Advance);
NFS_DIAGNOSTIC_CODE(0x006cde50, nfs::containers::OrderedTreeIncrementEntries<0x006cde50u, nfs::containers::OrderedTreeNilByte::Byte25>::Advance);
NFS_BIND_CODE(0x006eb5f0, nfs::containers::OrderedTreeIncrementEntries<0x006eb5f0u, nfs::containers::OrderedTreeNilByte::Byte15>::Advance);
NFS_DIAGNOSTIC_CODE(0x006eb5f0, nfs::containers::OrderedTreeIncrementEntries<0x006eb5f0u, nfs::containers::OrderedTreeNilByte::Byte15>::Advance);
NFS_BIND_CODE(0x00726370, nfs::containers::OrderedTreeIncrementEntries<0x00726370u, nfs::containers::OrderedTreeNilByte::Byte15>::Advance);
NFS_DIAGNOSTIC_CODE(0x00726370, nfs::containers::OrderedTreeIncrementEntries<0x00726370u, nfs::containers::OrderedTreeNilByte::Byte15>::Advance);
NFS_BIND_CODE(0x0073fb50, nfs::containers::OrderedTreeIncrementEntries<0x0073fb50u, nfs::containers::OrderedTreeNilByte::Byte15>::Advance);
NFS_DIAGNOSTIC_CODE(0x0073fb50, nfs::containers::OrderedTreeIncrementEntries<0x0073fb50u, nfs::containers::OrderedTreeNilByte::Byte15>::Advance);
NFS_BIND_CODE(0x0076ad80, nfs::containers::OrderedTreeIncrementEntries<0x0076ad80u, nfs::containers::OrderedTreeNilByte::Byte15>::Advance);
NFS_DIAGNOSTIC_CODE(0x0076ad80, nfs::containers::OrderedTreeIncrementEntries<0x0076ad80u, nfs::containers::OrderedTreeNilByte::Byte15>::Advance);
NFS_BIND_CODE(0x0076aea0, nfs::containers::OrderedTreeIncrementEntries<0x0076aea0u, nfs::containers::OrderedTreeNilByte::Byte15>::Advance);
NFS_DIAGNOSTIC_CODE(0x0076aea0, nfs::containers::OrderedTreeIncrementEntries<0x0076aea0u, nfs::containers::OrderedTreeNilByte::Byte15>::Advance);
NFS_BIND_CODE(0x0076b170, nfs::containers::OrderedTreeIncrementEntries<0x0076b170u, nfs::containers::OrderedTreeNilByte::Byte15>::Advance);
NFS_DIAGNOSTIC_CODE(0x0076b170, nfs::containers::OrderedTreeIncrementEntries<0x0076b170u, nfs::containers::OrderedTreeNilByte::Byte15>::Advance);
NFS_BIND_CODE(0x0076bae0, nfs::containers::OrderedTreeIncrementEntries<0x0076bae0u, nfs::containers::OrderedTreeNilByte::Byte15>::Advance);
NFS_DIAGNOSTIC_CODE(0x0076bae0, nfs::containers::OrderedTreeIncrementEntries<0x0076bae0u, nfs::containers::OrderedTreeNilByte::Byte15>::Advance);
NFS_BIND_CODE(0x007719c0, nfs::containers::OrderedTreeIncrementEntries<0x007719c0u, nfs::containers::OrderedTreeNilByte::Byte15>::Advance);
NFS_DIAGNOSTIC_CODE(0x007719c0, nfs::containers::OrderedTreeIncrementEntries<0x007719c0u, nfs::containers::OrderedTreeNilByte::Byte15>::Advance);
NFS_BIND_CODE(0x0078f800, nfs::containers::OrderedTreeIncrementEntries<0x0078f800u, nfs::containers::OrderedTreeNilByte::Byte15>::Advance);
NFS_DIAGNOSTIC_CODE(0x0078f800, nfs::containers::OrderedTreeIncrementEntries<0x0078f800u, nfs::containers::OrderedTreeNilByte::Byte15>::Advance);
