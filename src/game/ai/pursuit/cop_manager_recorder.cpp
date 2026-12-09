#include "game/ai/pursuit/aicopmanager.h"
#include "game/message/queues/actionqueue.h"
#include "core/hook.h"

namespace nfs::ai {

unsigned AICopManager::DrainRecorderBorrowed(AICopManager* self,
                                            void* volatile& action) {
    if (self->recorder->IsEmpty()) return 1;
    do {
        // The manager may publish a different recorder between queue operations.
        // Keep the native output write even though the manager drops the sample.
        action = self->recorder->GetAction();
        self->recorder->Advance();
    } while (!self->recorder->IsEmpty());
    return 1;
}

unsigned AICopManager::DrainRecorder() {
    void* volatile action = this;
    return DrainRecorderBorrowed(this, action);
}

unsigned AICopManager::DrainRecorderEntry(AICopManager*) {
    // Native PUSH ECX is the real out-cell used by GetAction, then POP ECX.
    asm volatile(
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "mov %%esp,%%eax\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\t"
        "lea 8(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "xor %%edx,%%edx\n\t"
        "test %%al,%%al\n\t"
        "pop %%ecx\n\t.cfi_adjust_cfa_offset -4\n\t"
        "ret"
        : : [body] "i"(&AICopManager::DrainRecorderBorrowed) : "memory");
}

} // namespace nfs::ai

NFS_BIND_CODE(0x00406500, nfs::ai::AICopManager::DrainRecorderEntry);
NFS_DIAGNOSTIC_CODE(0x00406500, nfs::ai::AICopManager::DrainRecorderEntry);
