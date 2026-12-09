#include "game/containers/ordered_tree_extrema.h"
#include "core/hook.h"

namespace nfs::containers {
namespace {

unsigned char EndMarker(OrderedTreeLinks* node, OrderedTreeNilByte nil) {
    return reinterpret_cast<const volatile unsigned char*>(node)[
        static_cast<unsigned>(nil)];
}

template<bool Left>
OrderedTreeLinks* Extremum(OrderedTreeLinks* node, OrderedTreeNilByte nil,
                           OrderedTreeExtremumReply* reply) {
    // Test the child, never the initial node's own marker. There is no null
    // guard: even a nil initial node follows its selected link in the native.
    OrderedTreeLinks* next = Left ? node->left : node->right;
    unsigned char marker = EndMarker(next, nil);
    while (marker == 0) {
        node = next;
        next = Left ? node->left : node->right;
        marker = EndMarker(next, nil);
    }
    if (reply != nullptr) {
        reply->end = next;
        reply->marker = marker;
    }
    return node;
}

// Cdecl one-word ingress, with native EAX=node, ECX=end and DL=marker replies.
// The C++ worker realigns its own stack; EDX[31:8] survives its scratch use.
#define EXTREMUM_BRIDGE(Name, Worker) \
__attribute__((naked, noipa)) OrderedTreeLinks* Name(OrderedTreeLinks*) { \
    asm volatile("pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t" \
        "subl $8,%%esp\n\t.cfi_adjust_cfa_offset 8\n\t" \
        "movl %%esp,%%ecx\n\tpushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t" \
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t" \
        "pushl 24(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t" \
        "leal 12(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -12\n\t" \
        "movl 0(%%esp),%%ecx\n\tmovl 8(%%esp),%%edx\n\t" \
        "movb 4(%%esp),%%dl\n\tleal 12(%%esp),%%esp\n\t" \
        ".cfi_adjust_cfa_offset -12\n\ttestb %%dl,%%dl\n\tret" \
        : : "i"(&OrderedTreeExtrema::Worker)); \
}
EXTREMUM_BRIDGE(MinimumEntry, MinimumWithReply)
EXTREMUM_BRIDGE(MaximumEntry, MaximumWithReply)
#undef EXTREMUM_BRIDGE

}  // namespace

OrderedTreeLinks* OrderedTreeExtrema::Minimum(OrderedTreeLinks* node,
                                             OrderedTreeNilByte nil) {
    return Extremum<true>(node, nil, nullptr);
}
OrderedTreeLinks* OrderedTreeExtrema::Maximum(OrderedTreeLinks* node,
                                             OrderedTreeNilByte nil) {
    return Extremum<false>(node, nil, nullptr);
}
OrderedTreeLinks* OrderedTreeExtrema::MinimumWithReply(OrderedTreeLinks* node,
    OrderedTreeNilByte nil, OrderedTreeExtremumReply* reply) {
    return Extremum<true>(node, nil, reply);
}
OrderedTreeLinks* OrderedTreeExtrema::MaximumWithReply(OrderedTreeLinks* node,
    OrderedTreeNilByte nil, OrderedTreeExtremumReply* reply) {
    return Extremum<false>(node, nil, reply);
}

// These distinct native identities select the policy; they contain no walk.
#define EXTREMUM_FRONT(Operation, Address, Nil) \
template<> __attribute__((naked, noipa)) OrderedTreeLinks* \
OrderedTreeExtremaEntries::Operation<0x00##Address>(OrderedTreeLinks*) { \
    asm volatile("movl %0,%%eax\n\tjmp %P1" \
        : : "i"(OrderedTreeNilByte::Nil), "i"(&Operation##Entry)); \
}

EXTREMUM_FRONT(Minimum, 5004f0, Byte15)
EXTREMUM_FRONT(Minimum, 500590, Byte15)
EXTREMUM_FRONT(Minimum, 578420, Byte15)
EXTREMUM_FRONT(Minimum, 578460, Byte15)
EXTREMUM_FRONT(Minimum, 5784a0, Byte11)
EXTREMUM_FRONT(Minimum, 5deb70, Byte15)
EXTREMUM_FRONT(Minimum, 5ded50, Byte15)
EXTREMUM_FRONT(Minimum, 5df8f0, Byte0F)
EXTREMUM_FRONT(Minimum, 5df980, Byte1D)
EXTREMUM_FRONT(Minimum, 5dfcf0, Byte21)
EXTREMUM_FRONT(Minimum, 5dfd40, Byte21)
EXTREMUM_FRONT(Minimum, 6088e0, Byte15)
EXTREMUM_FRONT(Minimum, 6095d0, Byte21)
EXTREMUM_FRONT(Minimum, 6096a0, Byte19)
EXTREMUM_FRONT(Minimum, 629780, Byte15)
EXTREMUM_FRONT(Minimum, 6550b0, Byte29)
EXTREMUM_FRONT(Minimum, 66d570, Byte15)
EXTREMUM_FRONT(Minimum, 66e770, Byte15)
EXTREMUM_FRONT(Minimum, 66e890, Byte15)
EXTREMUM_FRONT(Minimum, 695140, Byte15)
EXTREMUM_FRONT(Minimum, 6cc810, Byte25)
EXTREMUM_FRONT(Minimum, 6eb2e0, Byte15)
EXTREMUM_FRONT(Minimum, 726120, Byte15)
EXTREMUM_FRONT(Minimum, 73f6f0, Byte15)
EXTREMUM_FRONT(Minimum, 769fe0, Byte15)
EXTREMUM_FRONT(Minimum, 76a580, Byte15)
EXTREMUM_FRONT(Minimum, 76a740, Byte15)
EXTREMUM_FRONT(Minimum, 76af70, Byte15)
EXTREMUM_FRONT(Minimum, 76b580, Byte15)
EXTREMUM_FRONT(Minimum, 76b780, Byte0F)
EXTREMUM_FRONT(Minimum, 78f7b0, Byte15)
EXTREMUM_FRONT(Maximum, 5004d0, Byte15)
EXTREMUM_FRONT(Maximum, 500570, Byte15)
EXTREMUM_FRONT(Maximum, 578400, Byte15)
EXTREMUM_FRONT(Maximum, 578440, Byte15)
EXTREMUM_FRONT(Maximum, 578480, Byte11)
EXTREMUM_FRONT(Maximum, 5deb50, Byte15)
EXTREMUM_FRONT(Maximum, 5ded30, Byte15)
EXTREMUM_FRONT(Maximum, 5dfff0, Byte21)
EXTREMUM_FRONT(Maximum, 5e00e0, Byte21)
EXTREMUM_FRONT(Maximum, 5e0200, Byte0F)
EXTREMUM_FRONT(Maximum, 5e0250, Byte1D)
EXTREMUM_FRONT(Maximum, 6088c0, Byte15)
EXTREMUM_FRONT(Maximum, 6095b0, Byte21)
EXTREMUM_FRONT(Maximum, 609680, Byte19)
EXTREMUM_FRONT(Maximum, 629760, Byte15)
EXTREMUM_FRONT(Maximum, 655090, Byte29)
EXTREMUM_FRONT(Maximum, 66d550, Byte15)
EXTREMUM_FRONT(Maximum, 66e750, Byte15)
EXTREMUM_FRONT(Maximum, 66e870, Byte15)
EXTREMUM_FRONT(Maximum, 695120, Byte15)
EXTREMUM_FRONT(Maximum, 6cc7f0, Byte25)
EXTREMUM_FRONT(Maximum, 6eb2c0, Byte15)
EXTREMUM_FRONT(Maximum, 726100, Byte15)
EXTREMUM_FRONT(Maximum, 73f6d0, Byte15)
EXTREMUM_FRONT(Maximum, 769fc0, Byte15)
EXTREMUM_FRONT(Maximum, 76a560, Byte15)
EXTREMUM_FRONT(Maximum, 76a720, Byte15)
EXTREMUM_FRONT(Maximum, 76b560, Byte15)
EXTREMUM_FRONT(Maximum, 76b660, Byte15)
EXTREMUM_FRONT(Maximum, 76b760, Byte0F)
EXTREMUM_FRONT(Maximum, 78f790, Byte15)
#undef EXTREMUM_FRONT
}  // namespace nfs::containers

NFS_BIND_CODE(0x005004f0, nfs::containers::OrderedTreeExtremaEntries::Minimum<0x005004f0>);
NFS_DIAGNOSTIC_CODE(0x005004f0, nfs::containers::OrderedTreeExtremaEntries::Minimum<0x005004f0>);
NFS_BIND_CODE(0x00500590, nfs::containers::OrderedTreeExtremaEntries::Minimum<0x00500590>);
NFS_DIAGNOSTIC_CODE(0x00500590, nfs::containers::OrderedTreeExtremaEntries::Minimum<0x00500590>);
NFS_BIND_CODE(0x00578420, nfs::containers::OrderedTreeExtremaEntries::Minimum<0x00578420>);
NFS_DIAGNOSTIC_CODE(0x00578420, nfs::containers::OrderedTreeExtremaEntries::Minimum<0x00578420>);
NFS_BIND_CODE(0x00578460, nfs::containers::OrderedTreeExtremaEntries::Minimum<0x00578460>);
NFS_DIAGNOSTIC_CODE(0x00578460, nfs::containers::OrderedTreeExtremaEntries::Minimum<0x00578460>);
NFS_BIND_CODE(0x005784a0, nfs::containers::OrderedTreeExtremaEntries::Minimum<0x005784a0>);
NFS_DIAGNOSTIC_CODE(0x005784a0, nfs::containers::OrderedTreeExtremaEntries::Minimum<0x005784a0>);
NFS_BIND_CODE(0x005deb70, nfs::containers::OrderedTreeExtremaEntries::Minimum<0x005deb70>);
NFS_DIAGNOSTIC_CODE(0x005deb70, nfs::containers::OrderedTreeExtremaEntries::Minimum<0x005deb70>);
NFS_BIND_CODE(0x005ded50, nfs::containers::OrderedTreeExtremaEntries::Minimum<0x005ded50>);
NFS_DIAGNOSTIC_CODE(0x005ded50, nfs::containers::OrderedTreeExtremaEntries::Minimum<0x005ded50>);
NFS_BIND_CODE(0x005df8f0, nfs::containers::OrderedTreeExtremaEntries::Minimum<0x005df8f0>);
NFS_DIAGNOSTIC_CODE(0x005df8f0, nfs::containers::OrderedTreeExtremaEntries::Minimum<0x005df8f0>);
NFS_BIND_CODE(0x005df980, nfs::containers::OrderedTreeExtremaEntries::Minimum<0x005df980>);
NFS_DIAGNOSTIC_CODE(0x005df980, nfs::containers::OrderedTreeExtremaEntries::Minimum<0x005df980>);
NFS_BIND_CODE(0x005dfcf0, nfs::containers::OrderedTreeExtremaEntries::Minimum<0x005dfcf0>);
NFS_DIAGNOSTIC_CODE(0x005dfcf0, nfs::containers::OrderedTreeExtremaEntries::Minimum<0x005dfcf0>);
NFS_BIND_CODE(0x005dfd40, nfs::containers::OrderedTreeExtremaEntries::Minimum<0x005dfd40>);
NFS_DIAGNOSTIC_CODE(0x005dfd40, nfs::containers::OrderedTreeExtremaEntries::Minimum<0x005dfd40>);
NFS_BIND_CODE(0x006088e0, nfs::containers::OrderedTreeExtremaEntries::Minimum<0x006088e0>);
NFS_DIAGNOSTIC_CODE(0x006088e0, nfs::containers::OrderedTreeExtremaEntries::Minimum<0x006088e0>);
NFS_BIND_CODE(0x006095d0, nfs::containers::OrderedTreeExtremaEntries::Minimum<0x006095d0>);
NFS_DIAGNOSTIC_CODE(0x006095d0, nfs::containers::OrderedTreeExtremaEntries::Minimum<0x006095d0>);
NFS_BIND_CODE(0x006096a0, nfs::containers::OrderedTreeExtremaEntries::Minimum<0x006096a0>);
NFS_DIAGNOSTIC_CODE(0x006096a0, nfs::containers::OrderedTreeExtremaEntries::Minimum<0x006096a0>);
NFS_BIND_CODE(0x00629780, nfs::containers::OrderedTreeExtremaEntries::Minimum<0x00629780>);
NFS_DIAGNOSTIC_CODE(0x00629780, nfs::containers::OrderedTreeExtremaEntries::Minimum<0x00629780>);
NFS_BIND_CODE(0x006550b0, nfs::containers::OrderedTreeExtremaEntries::Minimum<0x006550b0>);
NFS_DIAGNOSTIC_CODE(0x006550b0, nfs::containers::OrderedTreeExtremaEntries::Minimum<0x006550b0>);
NFS_BIND_CODE(0x0066d570, nfs::containers::OrderedTreeExtremaEntries::Minimum<0x0066d570>);
NFS_DIAGNOSTIC_CODE(0x0066d570, nfs::containers::OrderedTreeExtremaEntries::Minimum<0x0066d570>);
NFS_BIND_CODE(0x0066e770, nfs::containers::OrderedTreeExtremaEntries::Minimum<0x0066e770>);
NFS_DIAGNOSTIC_CODE(0x0066e770, nfs::containers::OrderedTreeExtremaEntries::Minimum<0x0066e770>);
NFS_BIND_CODE(0x0066e890, nfs::containers::OrderedTreeExtremaEntries::Minimum<0x0066e890>);
NFS_DIAGNOSTIC_CODE(0x0066e890, nfs::containers::OrderedTreeExtremaEntries::Minimum<0x0066e890>);
NFS_BIND_CODE(0x00695140, nfs::containers::OrderedTreeExtremaEntries::Minimum<0x00695140>);
NFS_DIAGNOSTIC_CODE(0x00695140, nfs::containers::OrderedTreeExtremaEntries::Minimum<0x00695140>);
NFS_BIND_CODE(0x006cc810, nfs::containers::OrderedTreeExtremaEntries::Minimum<0x006cc810>);
NFS_DIAGNOSTIC_CODE(0x006cc810, nfs::containers::OrderedTreeExtremaEntries::Minimum<0x006cc810>);
NFS_BIND_CODE(0x006eb2e0, nfs::containers::OrderedTreeExtremaEntries::Minimum<0x006eb2e0>);
NFS_DIAGNOSTIC_CODE(0x006eb2e0, nfs::containers::OrderedTreeExtremaEntries::Minimum<0x006eb2e0>);
NFS_BIND_CODE(0x00726120, nfs::containers::OrderedTreeExtremaEntries::Minimum<0x00726120>);
NFS_DIAGNOSTIC_CODE(0x00726120, nfs::containers::OrderedTreeExtremaEntries::Minimum<0x00726120>);
NFS_BIND_CODE(0x0073f6f0, nfs::containers::OrderedTreeExtremaEntries::Minimum<0x0073f6f0>);
NFS_DIAGNOSTIC_CODE(0x0073f6f0, nfs::containers::OrderedTreeExtremaEntries::Minimum<0x0073f6f0>);
NFS_BIND_CODE(0x00769fe0, nfs::containers::OrderedTreeExtremaEntries::Minimum<0x00769fe0>);
NFS_DIAGNOSTIC_CODE(0x00769fe0, nfs::containers::OrderedTreeExtremaEntries::Minimum<0x00769fe0>);
NFS_BIND_CODE(0x0076a580, nfs::containers::OrderedTreeExtremaEntries::Minimum<0x0076a580>);
NFS_DIAGNOSTIC_CODE(0x0076a580, nfs::containers::OrderedTreeExtremaEntries::Minimum<0x0076a580>);
NFS_BIND_CODE(0x0076a740, nfs::containers::OrderedTreeExtremaEntries::Minimum<0x0076a740>);
NFS_DIAGNOSTIC_CODE(0x0076a740, nfs::containers::OrderedTreeExtremaEntries::Minimum<0x0076a740>);
NFS_BIND_CODE(0x0076af70, nfs::containers::OrderedTreeExtremaEntries::Minimum<0x0076af70>);
NFS_DIAGNOSTIC_CODE(0x0076af70, nfs::containers::OrderedTreeExtremaEntries::Minimum<0x0076af70>);
NFS_BIND_CODE(0x0076b580, nfs::containers::OrderedTreeExtremaEntries::Minimum<0x0076b580>);
NFS_DIAGNOSTIC_CODE(0x0076b580, nfs::containers::OrderedTreeExtremaEntries::Minimum<0x0076b580>);
NFS_BIND_CODE(0x0076b780, nfs::containers::OrderedTreeExtremaEntries::Minimum<0x0076b780>);
NFS_DIAGNOSTIC_CODE(0x0076b780, nfs::containers::OrderedTreeExtremaEntries::Minimum<0x0076b780>);
NFS_BIND_CODE(0x0078f7b0, nfs::containers::OrderedTreeExtremaEntries::Minimum<0x0078f7b0>);
NFS_DIAGNOSTIC_CODE(0x0078f7b0, nfs::containers::OrderedTreeExtremaEntries::Minimum<0x0078f7b0>);
NFS_BIND_CODE(0x005004d0, nfs::containers::OrderedTreeExtremaEntries::Maximum<0x005004d0>);
NFS_DIAGNOSTIC_CODE(0x005004d0, nfs::containers::OrderedTreeExtremaEntries::Maximum<0x005004d0>);
NFS_BIND_CODE(0x00500570, nfs::containers::OrderedTreeExtremaEntries::Maximum<0x00500570>);
NFS_DIAGNOSTIC_CODE(0x00500570, nfs::containers::OrderedTreeExtremaEntries::Maximum<0x00500570>);
NFS_BIND_CODE(0x00578400, nfs::containers::OrderedTreeExtremaEntries::Maximum<0x00578400>);
NFS_DIAGNOSTIC_CODE(0x00578400, nfs::containers::OrderedTreeExtremaEntries::Maximum<0x00578400>);
NFS_BIND_CODE(0x00578440, nfs::containers::OrderedTreeExtremaEntries::Maximum<0x00578440>);
NFS_DIAGNOSTIC_CODE(0x00578440, nfs::containers::OrderedTreeExtremaEntries::Maximum<0x00578440>);
NFS_BIND_CODE(0x00578480, nfs::containers::OrderedTreeExtremaEntries::Maximum<0x00578480>);
NFS_DIAGNOSTIC_CODE(0x00578480, nfs::containers::OrderedTreeExtremaEntries::Maximum<0x00578480>);
NFS_BIND_CODE(0x005deb50, nfs::containers::OrderedTreeExtremaEntries::Maximum<0x005deb50>);
NFS_DIAGNOSTIC_CODE(0x005deb50, nfs::containers::OrderedTreeExtremaEntries::Maximum<0x005deb50>);
NFS_BIND_CODE(0x005ded30, nfs::containers::OrderedTreeExtremaEntries::Maximum<0x005ded30>);
NFS_DIAGNOSTIC_CODE(0x005ded30, nfs::containers::OrderedTreeExtremaEntries::Maximum<0x005ded30>);
NFS_BIND_CODE(0x005dfff0, nfs::containers::OrderedTreeExtremaEntries::Maximum<0x005dfff0>);
NFS_DIAGNOSTIC_CODE(0x005dfff0, nfs::containers::OrderedTreeExtremaEntries::Maximum<0x005dfff0>);
NFS_BIND_CODE(0x005e00e0, nfs::containers::OrderedTreeExtremaEntries::Maximum<0x005e00e0>);
NFS_DIAGNOSTIC_CODE(0x005e00e0, nfs::containers::OrderedTreeExtremaEntries::Maximum<0x005e00e0>);
NFS_BIND_CODE(0x005e0200, nfs::containers::OrderedTreeExtremaEntries::Maximum<0x005e0200>);
NFS_DIAGNOSTIC_CODE(0x005e0200, nfs::containers::OrderedTreeExtremaEntries::Maximum<0x005e0200>);
NFS_BIND_CODE(0x005e0250, nfs::containers::OrderedTreeExtremaEntries::Maximum<0x005e0250>);
NFS_DIAGNOSTIC_CODE(0x005e0250, nfs::containers::OrderedTreeExtremaEntries::Maximum<0x005e0250>);
NFS_BIND_CODE(0x006088c0, nfs::containers::OrderedTreeExtremaEntries::Maximum<0x006088c0>);
NFS_DIAGNOSTIC_CODE(0x006088c0, nfs::containers::OrderedTreeExtremaEntries::Maximum<0x006088c0>);
NFS_BIND_CODE(0x006095b0, nfs::containers::OrderedTreeExtremaEntries::Maximum<0x006095b0>);
NFS_DIAGNOSTIC_CODE(0x006095b0, nfs::containers::OrderedTreeExtremaEntries::Maximum<0x006095b0>);
NFS_BIND_CODE(0x00609680, nfs::containers::OrderedTreeExtremaEntries::Maximum<0x00609680>);
NFS_DIAGNOSTIC_CODE(0x00609680, nfs::containers::OrderedTreeExtremaEntries::Maximum<0x00609680>);
NFS_BIND_CODE(0x00629760, nfs::containers::OrderedTreeExtremaEntries::Maximum<0x00629760>);
NFS_DIAGNOSTIC_CODE(0x00629760, nfs::containers::OrderedTreeExtremaEntries::Maximum<0x00629760>);
NFS_BIND_CODE(0x00655090, nfs::containers::OrderedTreeExtremaEntries::Maximum<0x00655090>);
NFS_DIAGNOSTIC_CODE(0x00655090, nfs::containers::OrderedTreeExtremaEntries::Maximum<0x00655090>);
NFS_BIND_CODE(0x0066d550, nfs::containers::OrderedTreeExtremaEntries::Maximum<0x0066d550>);
NFS_DIAGNOSTIC_CODE(0x0066d550, nfs::containers::OrderedTreeExtremaEntries::Maximum<0x0066d550>);
NFS_BIND_CODE(0x0066e750, nfs::containers::OrderedTreeExtremaEntries::Maximum<0x0066e750>);
NFS_DIAGNOSTIC_CODE(0x0066e750, nfs::containers::OrderedTreeExtremaEntries::Maximum<0x0066e750>);
NFS_BIND_CODE(0x0066e870, nfs::containers::OrderedTreeExtremaEntries::Maximum<0x0066e870>);
NFS_DIAGNOSTIC_CODE(0x0066e870, nfs::containers::OrderedTreeExtremaEntries::Maximum<0x0066e870>);
NFS_BIND_CODE(0x00695120, nfs::containers::OrderedTreeExtremaEntries::Maximum<0x00695120>);
NFS_DIAGNOSTIC_CODE(0x00695120, nfs::containers::OrderedTreeExtremaEntries::Maximum<0x00695120>);
NFS_BIND_CODE(0x006cc7f0, nfs::containers::OrderedTreeExtremaEntries::Maximum<0x006cc7f0>);
NFS_DIAGNOSTIC_CODE(0x006cc7f0, nfs::containers::OrderedTreeExtremaEntries::Maximum<0x006cc7f0>);
NFS_BIND_CODE(0x006eb2c0, nfs::containers::OrderedTreeExtremaEntries::Maximum<0x006eb2c0>);
NFS_DIAGNOSTIC_CODE(0x006eb2c0, nfs::containers::OrderedTreeExtremaEntries::Maximum<0x006eb2c0>);
NFS_BIND_CODE(0x00726100, nfs::containers::OrderedTreeExtremaEntries::Maximum<0x00726100>);
NFS_DIAGNOSTIC_CODE(0x00726100, nfs::containers::OrderedTreeExtremaEntries::Maximum<0x00726100>);
NFS_BIND_CODE(0x0073f6d0, nfs::containers::OrderedTreeExtremaEntries::Maximum<0x0073f6d0>);
NFS_DIAGNOSTIC_CODE(0x0073f6d0, nfs::containers::OrderedTreeExtremaEntries::Maximum<0x0073f6d0>);
NFS_BIND_CODE(0x00769fc0, nfs::containers::OrderedTreeExtremaEntries::Maximum<0x00769fc0>);
NFS_DIAGNOSTIC_CODE(0x00769fc0, nfs::containers::OrderedTreeExtremaEntries::Maximum<0x00769fc0>);
NFS_BIND_CODE(0x0076a560, nfs::containers::OrderedTreeExtremaEntries::Maximum<0x0076a560>);
NFS_DIAGNOSTIC_CODE(0x0076a560, nfs::containers::OrderedTreeExtremaEntries::Maximum<0x0076a560>);
NFS_BIND_CODE(0x0076a720, nfs::containers::OrderedTreeExtremaEntries::Maximum<0x0076a720>);
NFS_DIAGNOSTIC_CODE(0x0076a720, nfs::containers::OrderedTreeExtremaEntries::Maximum<0x0076a720>);
NFS_BIND_CODE(0x0076b560, nfs::containers::OrderedTreeExtremaEntries::Maximum<0x0076b560>);
NFS_DIAGNOSTIC_CODE(0x0076b560, nfs::containers::OrderedTreeExtremaEntries::Maximum<0x0076b560>);
NFS_BIND_CODE(0x0076b660, nfs::containers::OrderedTreeExtremaEntries::Maximum<0x0076b660>);
NFS_DIAGNOSTIC_CODE(0x0076b660, nfs::containers::OrderedTreeExtremaEntries::Maximum<0x0076b660>);
NFS_BIND_CODE(0x0076b760, nfs::containers::OrderedTreeExtremaEntries::Maximum<0x0076b760>);
NFS_DIAGNOSTIC_CODE(0x0076b760, nfs::containers::OrderedTreeExtremaEntries::Maximum<0x0076b760>);
NFS_BIND_CODE(0x0078f790, nfs::containers::OrderedTreeExtremaEntries::Maximum<0x0078f790>);
NFS_DIAGNOSTIC_CODE(0x0078f790, nfs::containers::OrderedTreeExtremaEntries::Maximum<0x0078f790>);
NFS_BIND_CODE(0x0040d9d0, nfs::containers::OrderedTreeExtremaEntries::Minimum<0x005df8f0>);
NFS_DIAGNOSTIC_CODE(0x0040d9d0, nfs::containers::OrderedTreeExtremaEntries::Minimum<0x005df8f0>);
NFS_BIND_CODE(0x0040dd70, nfs::containers::OrderedTreeExtremaEntries::Maximum<0x005e0200>);
NFS_DIAGNOSTIC_CODE(0x0040dd70, nfs::containers::OrderedTreeExtremaEntries::Maximum<0x005e0200>);
