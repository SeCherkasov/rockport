#include "game/containers/ordered_tree_sentinels.h"

#include "core/hook.h"
#include "game/memory/legacy/memory.h"

namespace nfs::containers {
namespace {

typedef unsigned AliasWord __attribute__((may_alias));

// Integer addresses retain the native modulo-32-bit destination tests.
// In particular, allocation failure does not become a successful null return.
void InitializeSentinel(unsigned address, unsigned colorOffset) {
    if (address != 0) {
        reinterpret_cast<OrderedTreeLinks*>(address)->left = nullptr;
    }
    const unsigned parent = address + 4u;
    if (parent != 0) {
        *reinterpret_cast<volatile AliasWord*>(parent) = 0;
    }
    const unsigned right = address + 8u;
    if (right != 0) {
        *reinterpret_cast<volatile AliasWord*>(right) = 0;
    }
    *reinterpret_cast<volatile unsigned char*>(address + colorOffset) = 1;
    *reinterpret_cast<volatile unsigned char*>(address + colorOffset + 1u) = 0;
}

// These two physical entries expose the allocator's EDX in addition to EAX.
// ESI carries the caller ESP across its callee-cleanup allocation packet;
// the stable EBP frame keeps the temporary alignment visible to normal CFI.
__attribute__((noinline, optimize("no-omit-frame-pointer")))
unsigned long long AllocateSentinelWithReplies() {
    unsigned address;
    unsigned allocatorEdx;
    auto* pool = memory::kFastMem;
    asm volatile(
        "movl %%esp,%%esi\n\t"
        "andl $-16,%%esp\n\t"
        "subl $8,%%esp\n\t"
        "pushl $0\n\t"
        "pushl $0x18\n\t"
        "call %P[allocate]\n\t"
        "movl %%esi,%%esp"
        : "=a"(address), "=d"(allocatorEdx), "+c"(pool)
        : [allocate] "i"(&memory::FastMemAlloc)
        : "esi", "cc", "memory");
    InitializeSentinel(address, 0x14);
    return (static_cast<unsigned long long>(allocatorEdx) << 32) | address;
}

}  // namespace

OrderedTreeLinks* AllocateOrderedTreeSentinel(
    const OrderedTreeSentinelPolicy& policy) {
    void* const allocation = memory::FastMemAlloc(
        memory::kFastMem, policy.allocationBytes, policy.allocationTag);
    InitializeSentinel(reinterpret_cast<unsigned>(allocation), policy.colorOffset);
    return static_cast<OrderedTreeLinks*>(allocation);
}

__attribute__((force_align_arg_pointer, no_icf))
void* AllocateSentinel_5047f0() {
    const OrderedTreeSentinelPolicy policy{
        0x18, 0x14, nullptr};
    return AllocateOrderedTreeSentinel(policy);
}

__attribute__((force_align_arg_pointer, no_icf))
void* AllocateSentinel_5048f0() {
    const OrderedTreeSentinelPolicy policy{
        0x18, 0x14, nullptr};
    return AllocateOrderedTreeSentinel(policy);
}

__attribute__((force_align_arg_pointer, no_icf))
void* AllocateSentinel_5e6a30() {
    const OrderedTreeSentinelPolicy policy{
        0x18, 0x14, nullptr};
    return AllocateOrderedTreeSentinel(policy);
}

__attribute__((force_align_arg_pointer, no_icf))
void* AllocateSentinel_5e6b90() {
    const OrderedTreeSentinelPolicy policy{
        0x24, 0x20, nullptr};
    return AllocateOrderedTreeSentinel(policy);
}

__attribute__((force_align_arg_pointer, no_icf))
void* AllocateSentinel_5e6c40() {
    const OrderedTreeSentinelPolicy policy{
        0x18, 0x14, nullptr};
    return AllocateOrderedTreeSentinel(policy);
}

__attribute__((force_align_arg_pointer, no_icf))
void* AllocateSentinel_5e6dc0() {
    const OrderedTreeSentinelPolicy policy{
        0x24, 0x20, nullptr};
    return AllocateOrderedTreeSentinel(policy);
}

__attribute__((force_align_arg_pointer, no_icf))
void* AllocateSentinel_5e6e80() {
    const OrderedTreeSentinelPolicy policy{
        0x20, 0x1c, nullptr};
    return AllocateOrderedTreeSentinel(policy);
}

__attribute__((force_align_arg_pointer, no_icf))
void* AllocateSentinel_60cac0() {
    const OrderedTreeSentinelPolicy policy{
        0x18, 0x14, nullptr};
    return AllocateOrderedTreeSentinel(policy);
}

__attribute__((force_align_arg_pointer, no_icf))
void* AllocateSentinel_60cc50() {
    const OrderedTreeSentinelPolicy policy{
        0x24, 0x20, nullptr};
    return AllocateOrderedTreeSentinel(policy);
}

__attribute__((force_align_arg_pointer, no_icf))
void* AllocateSentinel_60cd30() {
    const OrderedTreeSentinelPolicy policy{
        0x1c, 0x18, nullptr};
    return AllocateOrderedTreeSentinel(policy);
}

__attribute__((force_align_arg_pointer, no_icf))
void* AllocateSentinel_65cfa0() {
    const OrderedTreeSentinelPolicy policy{
        0x30, 0x28, nullptr};
    return AllocateOrderedTreeSentinel(policy);
}

__attribute__((force_align_arg_pointer, no_icf))
void* AllocateSentinel_675a10() {
    const OrderedTreeSentinelPolicy policy{
        0x18, 0x14, nullptr};
    return AllocateOrderedTreeSentinel(policy);
}

__attribute__((force_align_arg_pointer, no_icf))
void* AllocateSentinel_675ab0() {
    const OrderedTreeSentinelPolicy policy{
        0x18, 0x14, nullptr};
    return AllocateOrderedTreeSentinel(policy);
}

__attribute__((force_align_arg_pointer, no_icf))
void* AllocateSentinel_675b80() {
    const OrderedTreeSentinelPolicy policy{
        0x18, 0x14, nullptr};
    return AllocateOrderedTreeSentinel(policy);
}

__attribute__((force_align_arg_pointer, no_icf))
void* AllocateSentinel_6a63a0() {
    const OrderedTreeSentinelPolicy policy{
        0x18, 0x14, nullptr};
    return AllocateOrderedTreeSentinel(policy);
}

__attribute__((force_align_arg_pointer, no_icf))
void* AllocateSentinel_6efef0() {
    const OrderedTreeSentinelPolicy policy{
        0x18, 0x14, nullptr};
    return AllocateOrderedTreeSentinel(policy);
}

__attribute__((force_align_arg_pointer, no_icf))
void* AllocateSentinel_72b5c0() {
    const OrderedTreeSentinelPolicy policy{
        0x18, 0x14, nullptr};
    return AllocateOrderedTreeSentinel(policy);
}

__attribute__((force_align_arg_pointer, no_icf))
void* AllocateSentinel_74cd10() {
    const OrderedTreeSentinelPolicy policy{
        0x18, 0x14, nullptr};
    return AllocateOrderedTreeSentinel(policy);
}

__attribute__((force_align_arg_pointer, no_icf))
void* AllocateSentinel_771d20() {
    const OrderedTreeSentinelPolicy policy{
        0x18, 0x14, nullptr};
    return AllocateOrderedTreeSentinel(policy);
}

__attribute__((force_align_arg_pointer, no_icf))
void* AllocateSentinel_771f50() {
    const OrderedTreeSentinelPolicy policy{
        0x10, 0xe, nullptr};
    return AllocateOrderedTreeSentinel(policy);
}

__attribute__((force_align_arg_pointer, no_icf))
void* AllocateSentinel_772030() {
    const OrderedTreeSentinelPolicy policy{
        0x18, 0x14, nullptr};
    return AllocateOrderedTreeSentinel(policy);
}

__attribute__((force_align_arg_pointer, no_icf))
void* AllocateSentinel_792860() {
    const OrderedTreeSentinelPolicy policy{
        0x18, 0x14, nullptr};
    return AllocateOrderedTreeSentinel(policy);
}

__attribute__((force_align_arg_pointer, no_icf))
void* AllocateSentinel_41c8a0() {
    const OrderedTreeSentinelPolicy policy{
        0x10, 0xe, nullptr};
    return AllocateOrderedTreeSentinel(policy);
}

__attribute__((force_align_arg_pointer, no_icf))
void* AllocateSentinel_594520() {
    const OrderedTreeSentinelPolicy policy{
        0x18, 0x14, memory::kStlTag};
    return AllocateOrderedTreeSentinel(policy);
}

__attribute__((force_align_arg_pointer, no_icf))
void* AllocateSentinel_594570() {
    const OrderedTreeSentinelPolicy policy{
        0x18, 0x14, memory::kStlTag};
    return AllocateOrderedTreeSentinel(policy);
}

__attribute__((force_align_arg_pointer, no_icf))
void* AllocateSentinel_5945c0() {
    const OrderedTreeSentinelPolicy policy{
        0x14, 0x10, memory::kStlTag};
    return AllocateOrderedTreeSentinel(policy);
}

__attribute__((force_align_arg_pointer, no_icf))
void* AllocateSentinel_63fe90() {
    const OrderedTreeSentinelPolicy policy{
        0x18, 0x14, memory::kStlTag};
    return AllocateOrderedTreeSentinel(policy);
}

__attribute__((force_align_arg_pointer, no_icf))
void* AllocateSentinel_6dd6f0() {
    const OrderedTreeSentinelPolicy policy{
        0x28, 0x24, memory::kStlTag};
    return AllocateOrderedTreeSentinel(policy);
}

__attribute__((force_align_arg_pointer, no_icf))
void* AllocateSentinel_77a230() {
    const OrderedTreeSentinelPolicy policy{
        0x18, 0x14, memory::kStlTag};
    return AllocateOrderedTreeSentinel(policy);
}

// Keep the two register-reply boundaries distinct; payload initialization is
// shared with the typed factories, rather than copied into these adapters.
__attribute__((naked, no_icf)) void* AllocateSentinel_771e00() {
    asm volatile(
        "pushl %%ebp\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t"
        ".cfi_def_cfa_register 5\n\t"
        "andl $-16,%%esp\n\t"
        "call %P[allocate]\n\t"
        "leal 8(%%eax),%%ecx\n\t"
        "movl %%ebp,%%esp\n\t"
        "popl %%ebp\n\t"
        ".cfi_def_cfa 4,4\n\t"
        ".cfi_restore 5\n\t"
        "ret"
        : : [allocate] "i"(&AllocateSentinelWithReplies));
}

__attribute__((naked, no_icf)) void* AllocateSentinel_771eb0() {
    asm volatile(
        "pushl %%ebp\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t"
        ".cfi_def_cfa_register 5\n\t"
        "andl $-16,%%esp\n\t"
        "call %P[allocate]\n\t"
        "leal 8(%%eax),%%ecx\n\t"
        "movl %%ebp,%%esp\n\t"
        "popl %%ebp\n\t"
        ".cfi_def_cfa 4,4\n\t"
        ".cfi_restore 5\n\t"
        "ret"
        : : [allocate] "i"(&AllocateSentinelWithReplies));
}

}  // namespace nfs::containers

NFS_BIND_CODE(0x005047f0, nfs::containers::AllocateSentinel_5047f0);
NFS_DIAGNOSTIC_CODE(0x005047f0, nfs::containers::AllocateSentinel_5047f0);
NFS_BIND_CODE(0x005048f0, nfs::containers::AllocateSentinel_5048f0);
NFS_DIAGNOSTIC_CODE(0x005048f0, nfs::containers::AllocateSentinel_5048f0);
NFS_BIND_CODE(0x005e6a30, nfs::containers::AllocateSentinel_5e6a30);
NFS_DIAGNOSTIC_CODE(0x005e6a30, nfs::containers::AllocateSentinel_5e6a30);
NFS_BIND_CODE(0x005e6b90, nfs::containers::AllocateSentinel_5e6b90);
NFS_DIAGNOSTIC_CODE(0x005e6b90, nfs::containers::AllocateSentinel_5e6b90);
NFS_BIND_CODE(0x005e6c40, nfs::containers::AllocateSentinel_5e6c40);
NFS_DIAGNOSTIC_CODE(0x005e6c40, nfs::containers::AllocateSentinel_5e6c40);
NFS_BIND_CODE(0x005e6dc0, nfs::containers::AllocateSentinel_5e6dc0);
NFS_DIAGNOSTIC_CODE(0x005e6dc0, nfs::containers::AllocateSentinel_5e6dc0);
NFS_BIND_CODE(0x005e6e80, nfs::containers::AllocateSentinel_5e6e80);
NFS_DIAGNOSTIC_CODE(0x005e6e80, nfs::containers::AllocateSentinel_5e6e80);
NFS_BIND_CODE(0x0060cac0, nfs::containers::AllocateSentinel_60cac0);
NFS_DIAGNOSTIC_CODE(0x0060cac0, nfs::containers::AllocateSentinel_60cac0);
NFS_BIND_CODE(0x0060cc50, nfs::containers::AllocateSentinel_60cc50);
NFS_DIAGNOSTIC_CODE(0x0060cc50, nfs::containers::AllocateSentinel_60cc50);
NFS_BIND_CODE(0x0060cd30, nfs::containers::AllocateSentinel_60cd30);
NFS_DIAGNOSTIC_CODE(0x0060cd30, nfs::containers::AllocateSentinel_60cd30);
NFS_BIND_CODE(0x0065cfa0, nfs::containers::AllocateSentinel_65cfa0);
NFS_DIAGNOSTIC_CODE(0x0065cfa0, nfs::containers::AllocateSentinel_65cfa0);
NFS_BIND_CODE(0x00675a10, nfs::containers::AllocateSentinel_675a10);
NFS_DIAGNOSTIC_CODE(0x00675a10, nfs::containers::AllocateSentinel_675a10);
NFS_BIND_CODE(0x00675ab0, nfs::containers::AllocateSentinel_675ab0);
NFS_DIAGNOSTIC_CODE(0x00675ab0, nfs::containers::AllocateSentinel_675ab0);
NFS_BIND_CODE(0x00675b80, nfs::containers::AllocateSentinel_675b80);
NFS_DIAGNOSTIC_CODE(0x00675b80, nfs::containers::AllocateSentinel_675b80);
NFS_BIND_CODE(0x006a63a0, nfs::containers::AllocateSentinel_6a63a0);
NFS_DIAGNOSTIC_CODE(0x006a63a0, nfs::containers::AllocateSentinel_6a63a0);
NFS_BIND_CODE(0x006efef0, nfs::containers::AllocateSentinel_6efef0);
NFS_DIAGNOSTIC_CODE(0x006efef0, nfs::containers::AllocateSentinel_6efef0);
NFS_BIND_CODE(0x0072b5c0, nfs::containers::AllocateSentinel_72b5c0);
NFS_DIAGNOSTIC_CODE(0x0072b5c0, nfs::containers::AllocateSentinel_72b5c0);
NFS_BIND_CODE(0x0074cd10, nfs::containers::AllocateSentinel_74cd10);
NFS_DIAGNOSTIC_CODE(0x0074cd10, nfs::containers::AllocateSentinel_74cd10);
NFS_BIND_CODE(0x00771d20, nfs::containers::AllocateSentinel_771d20);
NFS_DIAGNOSTIC_CODE(0x00771d20, nfs::containers::AllocateSentinel_771d20);
NFS_BIND_CODE(0x00771e00, nfs::containers::AllocateSentinel_771e00);
NFS_DIAGNOSTIC_CODE(0x00771e00, nfs::containers::AllocateSentinel_771e00);
NFS_BIND_CODE(0x00771eb0, nfs::containers::AllocateSentinel_771eb0);
NFS_DIAGNOSTIC_CODE(0x00771eb0, nfs::containers::AllocateSentinel_771eb0);
NFS_BIND_CODE(0x00771f50, nfs::containers::AllocateSentinel_771f50);
NFS_DIAGNOSTIC_CODE(0x00771f50, nfs::containers::AllocateSentinel_771f50);
NFS_BIND_CODE(0x00772030, nfs::containers::AllocateSentinel_772030);
NFS_DIAGNOSTIC_CODE(0x00772030, nfs::containers::AllocateSentinel_772030);
NFS_BIND_CODE(0x00792860, nfs::containers::AllocateSentinel_792860);
NFS_DIAGNOSTIC_CODE(0x00792860, nfs::containers::AllocateSentinel_792860);
NFS_BIND_CODE(0x0041c8a0, nfs::containers::AllocateSentinel_41c8a0);
NFS_DIAGNOSTIC_CODE(0x0041c8a0, nfs::containers::AllocateSentinel_41c8a0);
NFS_BIND_CODE(0x00594520, nfs::containers::AllocateSentinel_594520);
NFS_DIAGNOSTIC_CODE(0x00594520, nfs::containers::AllocateSentinel_594520);
NFS_BIND_CODE(0x00594570, nfs::containers::AllocateSentinel_594570);
NFS_DIAGNOSTIC_CODE(0x00594570, nfs::containers::AllocateSentinel_594570);
NFS_BIND_CODE(0x005945c0, nfs::containers::AllocateSentinel_5945c0);
NFS_DIAGNOSTIC_CODE(0x005945c0, nfs::containers::AllocateSentinel_5945c0);
NFS_BIND_CODE(0x0063fe90, nfs::containers::AllocateSentinel_63fe90);
NFS_DIAGNOSTIC_CODE(0x0063fe90, nfs::containers::AllocateSentinel_63fe90);
NFS_BIND_CODE(0x006dd6f0, nfs::containers::AllocateSentinel_6dd6f0);
NFS_DIAGNOSTIC_CODE(0x006dd6f0, nfs::containers::AllocateSentinel_6dd6f0);
NFS_BIND_CODE(0x0077a230, nfs::containers::AllocateSentinel_77a230);
NFS_DIAGNOSTIC_CODE(0x0077a230, nfs::containers::AllocateSentinel_77a230);
