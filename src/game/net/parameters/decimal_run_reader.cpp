#include "game/net/parameters/decimal_run_reader.h"
#include "core/hook.h"

namespace nfs::net {

const char* DecimalRunReader::Read(const char* text, int width, volatile unsigned* value) {
    int remaining = width > 0 ? width : 0x100;
    *value = 0;
    const auto* cursor = reinterpret_cast<const volatile signed char*>(text);
    int digit = *cursor;
    while (digit >= '0' && digit <= '9' && remaining > 0) {
        const unsigned next = *value * 10u + static_cast<unsigned>(digit & 0xf);
        ++cursor;
        *value = next;
        // Read the following byte even when this was the final allowed digit.
        digit = *cursor;
        --remaining;
    }
    return reinterpret_cast<const char*>(const_cast<const signed char*>(cursor));
}

const char* DecimalRunReader::ReadEntry() {
    asm volatile("push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\tlea 12(%%esp),%%esp\n\t"
        ".cfi_adjust_cfa_offset -12\n\tret"
        :: [body] "i" (&Read) : "eax", "ecx", "edx", "memory", "cc");
}

} // namespace nfs::net

NFS_BIND_CODE(0x0083a0f0, nfs::net::DecimalRunReader::ReadEntry);
NFS_DIAGNOSTIC_CODE(0x0083a0f0, nfs::net::DecimalRunReader::ReadEntry);
