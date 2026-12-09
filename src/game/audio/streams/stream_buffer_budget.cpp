#include "game/audio/streams/stream_buffer_budget.h"
#include "core/hook.h"

namespace nfs::audio {
void SetPriority_7edb0e(int handle, unsigned char priority);
namespace {
// The existing void provider is called with two raw DWORDs. Preserve its
// physical EAX; the native entry does not manufacture a Boolean reply.
unsigned ApplyPriority(unsigned priority, unsigned handle) {
    asm volatile("push %%eax\n\tpush %%ecx\n\tcall %c[target]\n\tadd $8,%%esp"
        : "+a"(priority), "+c"(handle)
        : [target] "i"(&SetPriority_7edb0e)
        : "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)",
          "st(4)", "st(5)", "st(6)", "st(7)");
    return priority;
}
int Signed(unsigned value) { return __builtin_bit_cast(int, value); }
} // namespace

unsigned StreamBufferBudget::Reclaim(StreamBufferBudgetState* header,
                                      const volatile unsigned& bytes) {
    header->mutex.Lock();
    const unsigned before = header->bytesUsed;
    const unsigned after = before - bytes;
    header->bytesUsed = after;
    header->mutex.Unlock();
    const unsigned mark = header->lowWaterMark;
    if (Signed(before) < Signed(mark) || Signed(after) >= Signed(mark)) return mark;
    const unsigned state = header->state;
    header->priorityPending = 1;
    if (state != 1) return 1;
    const unsigned priority = header->priority;
    const unsigned handle = header->fileHandle;
    return ApplyPriority(priority, handle);
}

unsigned StreamBufferBudget::NativeEntry(unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\tcall %c[body]\n\t"
                 "lea 8(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
        : : [body] "i"(&StreamBufferBudget::Reclaim) : "memory");
}
} // namespace nfs::audio
NFS_BIND_CODE(0x004b25f0, nfs::audio::StreamBufferBudget::NativeEntry);
NFS_DIAGNOSTIC_CODE(0x004b25f0, nfs::audio::StreamBufferBudget::NativeEntry);
