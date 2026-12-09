#include "game/audio/events/event_parameter_clamp.h"
#include "core/hook.h"

namespace nfs::audio {
int Notify_831696(void* handle, void* event);
namespace {
using SignedWord = int __attribute__((may_alias));
volatile SignedWord& Value(unsigned address) {
    return *reinterpret_cast<volatile SignedWord*>(address);
}
unsigned Count(unsigned record) {
    return *reinterpret_cast<volatile unsigned char*>(record + 9u);
}
} // namespace

// The raw entry has already passed the positive-count gate and saved the
// actual ESI/EDI homes. Value writes may change a later bound or the count.
unsigned long long EventParameterClamp::ClampValues(unsigned record, unsigned values) {
    unsigned index = 0u;
    do {
        const int low = Value(record + index * 8u + 12u);
        const int current = Value(values);
        const int high = Value(record + index * 8u + 16u);
        const int clamped = current < low ? low : (current > high ? high : current);
        Value(values) = clamped;
        const unsigned count = Count(record);
        ++index;
        values += 4u;
        if (index >= count) break;
    } while (true);
    return (static_cast<unsigned long long>(values) << 32) | record;
}

// Original S4 becomes the borrowed notification-header cell. The loop may
// overwrite it indirectly; the entry reloads that actual cell after late
// EDI/ESI POPs, then drops EBX before constructing Notify's native packet.
int EventParameterClamp::Update(void*) {
    asm volatile(
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tmov 8(%%ebp),%%eax\n\t"
        "cmpb $0,8(%%eax)\n\tpush %%ebx\n\t.cfi_offset 3,-12\n\tje 1f\n\t"
        "movzbl 9(%%eax),%%ecx\n\tlea 12(%%eax,%%ecx,8),%%edx\n\txor %%ebx,%%ebx\n\t"
        "test %%ecx,%%ecx\n\tmov %%edx,8(%%ebp)\n\tjle 2f\n\t"
        "push %%esi\n\t.cfi_offset 6,-16\n\tlea 4(%%edx),%%ecx\n\t"
        "push %%edi\n\t.cfi_offset 7,-20\n\t"
        "sub $96,%%esp\n\tpush %%ecx\n\tpush %%eax\n\tcall %P[clamp]\n\t"
        "add $104,%%esp\n\tmov %%edx,%%ecx\n\t"
        "pop %%edi\n\t.cfi_restore 7\n\tpop %%esi\n\t.cfi_restore 6\n\tjmp 3f\n\t"
        "1: lea 12(%%eax),%%ecx\n\tmov %%ecx,8(%%ebp)\n\t"
        "3: mov 8(%%ebp),%%edx\n\t2: cmpl $0,(%%edx)\n\t"
        "pop %%ebx\n\t.cfi_restore 3\n\tje 4f\n\t"
        "add $4,%%edx\n\tpush %%edx\n\tpush %%eax\n\tcall %P[notify]\n\tpop %%ecx\n\tpop %%ecx\n\t"
        "4: xor %%eax,%%eax\n\tpop %%ebp\n\t.cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret"
        :: [clamp] "i"(&ClampValues), [notify] "i"(&Notify_831696) : "memory", "cc");
}
} // namespace nfs::audio

NFS_BIND_CODE(0x00819809, nfs::audio::EventParameterClamp::Update);
NFS_DIAGNOSTIC_CODE(0x00819809, nfs::audio::EventParameterClamp::Update);
