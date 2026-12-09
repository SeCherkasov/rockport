#include "game/net/transport/network_word_order.h"
#include "core/hook.h"

namespace nfs::net {

unsigned NetworkWordOrder::Reverse32ValueEntry(unsigned) {
    // Preserve the native ECX/EDX outputs as well as the full EAX result.
    asm volatile("movl 4(%%esp),%%eax\n\t"
        "xor %%ecx,%%ecx\n\t"
        "movb %%al,%%ch\n\t"
        "movzbl %%ah,%%edx\n\t"
        "shr $16,%%eax\n\t"
        "movzbl %%al,%%eax\n\t"
        "or %%edx,%%ecx\n\t"
        "movl 4(%%esp),%%edx\n\t"
        "shl $8,%%ecx\n\t"
        "or %%eax,%%ecx\n\t"
        "shl $8,%%ecx\n\t"
        "shr $24,%%edx\n\t"
        "or %%edx,%%ecx\n\t"
        "mov %%ecx,%%eax\n\tret"
        ::: "memory");
}

unsigned NetworkWordOrder::Reverse32Entry(unsigned) {
    asm volatile("movl 4(%%esp),%%eax\n\t"
        "movb %%al,7(%%esp)\n\tshr $8,%%eax\n\t"
        "movb %%al,6(%%esp)\n\tshr $8,%%eax\n\t"
        "movb %%al,5(%%esp)\n\tshr $8,%%eax\n\t"
        "movb %%al,4(%%esp)\n\t"
        "movl 4(%%esp),%%eax\n\tret"
        ::: "memory");
}

unsigned NetworkWordOrder::Reverse16ValueEntry(unsigned) {
    asm volatile("movw 4(%%esp),%%ax\n\t"
        "xor %%ecx,%%ecx\n\t"
        "movb %%al,%%ch\n\t"
        "movzbl %%ah,%%edx\n\t"
        "or %%edx,%%ecx\n\t"
        "movw %%cx,%%ax\n\tret"
        ::: "memory");
}

unsigned NetworkWordOrder::Reverse16Entry(unsigned) {
    // Keep the physical argument write and the untouched high half of EAX.
    asm volatile("movw 4(%%esp),%%ax\n\t"
        "movb %%al,5(%%esp)\n\t"
        "movb %%ah,4(%%esp)\n\t"
        "movw 4(%%esp),%%ax\n\tret"
        ::: "memory");
}

} // namespace nfs::net

NFS_BIND_CODE(0x0083faa0, nfs::net::NetworkWordOrder::Reverse16Entry);
NFS_DIAGNOSTIC_CODE(0x0083faa0, nfs::net::NetworkWordOrder::Reverse16Entry);
NFS_BIND_CODE(0x00866d60, nfs::net::NetworkWordOrder::Reverse16Entry);
NFS_DIAGNOSTIC_CODE(0x00866d60, nfs::net::NetworkWordOrder::Reverse16Entry);
NFS_BIND_CODE(0x0083fa50, nfs::net::NetworkWordOrder::Reverse16ValueEntry);
NFS_DIAGNOSTIC_CODE(0x0083fa50, nfs::net::NetworkWordOrder::Reverse16ValueEntry);
NFS_BIND_CODE(0x00866d10, nfs::net::NetworkWordOrder::Reverse16ValueEntry);
NFS_DIAGNOSTIC_CODE(0x00866d10, nfs::net::NetworkWordOrder::Reverse16ValueEntry);
NFS_BIND_CODE(0x0083fa70, nfs::net::NetworkWordOrder::Reverse32ValueEntry);
NFS_DIAGNOSTIC_CODE(0x0083fa70, nfs::net::NetworkWordOrder::Reverse32ValueEntry);
NFS_BIND_CODE(0x00866d30, nfs::net::NetworkWordOrder::Reverse32ValueEntry);
NFS_DIAGNOSTIC_CODE(0x00866d30, nfs::net::NetworkWordOrder::Reverse32ValueEntry);
NFS_BIND_CODE(0x0083fac0, nfs::net::NetworkWordOrder::Reverse32Entry);
NFS_DIAGNOSTIC_CODE(0x0083fac0, nfs::net::NetworkWordOrder::Reverse32Entry);
NFS_BIND_CODE(0x00866d80, nfs::net::NetworkWordOrder::Reverse32Entry);
NFS_DIAGNOSTIC_CODE(0x00866d80, nfs::net::NetworkWordOrder::Reverse32Entry);
