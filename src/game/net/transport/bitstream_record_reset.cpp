#include "game/net/legacy/bitstreamrecord.h"
#if defined(__i386__)
#include "core/hook.h"
#endif

namespace nfs::net {

BitStreamRecord* BitStreamRecord::Reset(void* storage) {
    auto* const record = static_cast<volatile BitStreamRecord*>(storage);
    record->payload[0] = 0;
    record->field_400 = 0;
    record->field_404 = 0;
    record->field_408 = 1;
    return static_cast<BitStreamRecord*>(storage);
}

#if defined(__i386__)
BitStreamRecord* BitStreamRecord::ResetNative(void*) {
    // Native thiscall0 also leaves ECX zero and EDX untouched.
    asm volatile("push %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\tlea 4(%%esp),%%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\tpop %%edx\n\t"
        ".cfi_adjust_cfa_offset -4\n\txor %%ecx,%%ecx\n\tret"
        :: [body] "i" (&Reset) : "eax", "ecx", "memory", "cc");
}
#endif
} // namespace nfs::net
#if defined(__i386__)

NFS_BIND_CODE(0x0078f8a0, nfs::net::BitStreamRecord::ResetNative);
NFS_DIAGNOSTIC_CODE(0x0078f8a0, nfs::net::BitStreamRecord::ResetNative);
#endif
