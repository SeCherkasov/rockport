#include "game/net/transport/socket_address_configuration.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"

namespace nfs::net {
namespace {
struct __attribute__((packed, may_alias)) Rule {
    volatile unsigned network;
    volatile unsigned mask;
    volatile unsigned replacement;
};
struct __attribute__((packed, may_alias)) Word { volatile unsigned value; };
static_assert(sizeof(Rule) == 12 && sizeof(Word) == 4);
}

int SocketAddressConfiguration::Configure(unsigned, unsigned, const void*) {
    // Preserve the native branch-specific argument reads and register effects:
    // pamx keeps ECX; sndx loads only S8 into ECX; both leave EDX untouched.
    asm volatile("mov 4(%%esp),%%eax\n\tcmp $0x786d6170,%%eax\n\tjne 1f\n\t"
        "mov 12(%%esp),%%eax\n\tmov %%eax,%[rules]\n\tor $-1,%%eax\n\tret\n\t"
        "1: cmp $0x78646e73,%%eax\n\tjne 2f\n\t"
        "mov 8(%%esp),%%ecx\n\tmov %%ecx,%[unknown]\n\t"
        "2: or $-1,%%eax\n\tret"
        : [rules] "=m" (::nfs::copy::bss_009C3704),
          [unknown] "=m" (::nfs::copy::bss_009C3708)
        : : "eax", "ecx", "memory", "cc");
}

void SocketAddressConfiguration::Reset() {
    *reinterpret_cast<volatile unsigned*>(NFS_AT(bss_009C3704)) = 0u;
    *reinterpret_cast<volatile unsigned*>(NFS_AT(bss_009C3708)) = 0u;
}

unsigned char* SocketAddressConfiguration::Rules() {
    const unsigned rules = *reinterpret_cast<const volatile unsigned*>(NFS_AT(bss_009C3704));
    return reinterpret_cast<unsigned char*>(rules);
}

const void* SocketAddressConfiguration::Rewrite(const void* address, void* scratch) {
    auto* rule = reinterpret_cast<Rule*>(Rules());
    if (rule == nullptr) return address;
    const auto* const bytes = static_cast<const volatile unsigned char*>(address);
    const unsigned first = bytes[4];
    const unsigned third = bytes[6];
    const unsigned second = bytes[5];
    const unsigned fourth = bytes[7];
    const unsigned host = (((first << 8) | second) << 8 | third) << 8 | fourth;
    if (rule->replacement == 0u) return address;
    for (;;) {
        const unsigned mask = rule->mask;
        const unsigned network = rule->network;
        if (network == (mask & host)) break;
        const unsigned next = rule[1].replacement;
        ++rule;
        if (next == 0u) return address;
    }
    const auto* const source = static_cast<const Word*>(address);
    auto* const destination = static_cast<Word*>(scratch);
    destination[0].value = source[0].value;
    destination[1].value = source[1].value;
    destination[2].value = source[2].value;
    destination[3].value = source[3].value;
    const unsigned replacement = rule->replacement;
    auto* const out = static_cast<volatile unsigned char*>(scratch);
    out[7] = static_cast<unsigned char>(replacement);
    out[6] = static_cast<unsigned char>(replacement >> 8);
    out[5] = static_cast<unsigned char>(replacement >> 16);
    out[4] = static_cast<unsigned char>(replacement >> 24);
    return scratch;
}

const void* SocketAddressConfiguration::RewriteNative() {
    asm volatile("push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\tlea 8(%%esp),%%esp\n\t"
        ".cfi_adjust_cfa_offset -8\n\tret"
        :: [body] "i" (&Rewrite) : "eax", "ecx", "edx", "memory", "cc");
}

} // namespace nfs::net

NFS_BIND_CODE(0x0084b590, nfs::net::SocketAddressConfiguration::Configure);
NFS_DIAGNOSTIC_CODE(0x0084b590, nfs::net::SocketAddressConfiguration::Configure);
NFS_BIND_CODE(0x0084a7c0, nfs::net::SocketAddressConfiguration::RewriteNative);
NFS_DIAGNOSTIC_CODE(0x0084a7c0, nfs::net::SocketAddressConfiguration::RewriteNative);
