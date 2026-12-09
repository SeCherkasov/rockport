#include "game/init/loading_screen_dismissal.h"

#include "core/hook.h"
#include "core/original.h"
#include "game/message/events/arena.h"
#include "platform/runtime_cleanup.h"

namespace nfs::message {
void* NFS_THISCALL Construct_62d450(void* storage);
}

namespace nfs::init {

struct LoadingScreenDismissal::EventAdmission {
    void* volatile block;
    void* result;
    unsigned char volatile credit;
};

void* LoadingScreenDismissal::Queue() {
    EventAdmission admission{nullptr, nullptr, 0};
    platform::RunWithRuntimeCleanup(&ConstructEvent, &RollbackEvent, &admission);
    return admission.result;
}

void* __attribute__((noipa, optimize("no-omit-frame-pointer")))
LoadingScreenDismissal::AllocateEvent() {
    const volatile unsigned frameAnchor = 0;
    void* block;
    asm volatile(
        "lea %[frame], %%eax\n\tpushl $8\n\t"
        "call %P[allocate]\n\taddl $4, %%esp"
        : "=a"(block)
        : [frame] "m"(frameAnchor), [allocate] "i"(&message::EventArena::Allocate)
        : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)",
          "st(4)", "st(5)", "st(6)", "st(7)");
    return block;
}

void LoadingScreenDismissal::ConstructEvent(void* state) {
    auto& admission = *static_cast<EventAdmission*>(state);
    admission.block = AllocateEvent();
    // Native state0 is installed after storing the allocation, even for null.
    admission.credit = 1;
    void* const block = admission.block;
    admission.result = block == nullptr ? nullptr : message::Construct_62d450(block);
    admission.credit = 0;
}

void LoadingScreenDismissal::RollbackEvent(void* state) {
    auto& admission = *static_cast<EventAdmission*>(state);
    if (admission.credit != 0) {
        admission.credit = 0;
        ReleaseUnconstructedEvent(&admission.block);
    }
}

// Own unwind funclet879FA0 pushes the size before rereading its allocation
// cell. Account is the accepted arena provider behind native627420; it consumes
// the pointer argument while both original words remain pending until ADD8.
void __attribute__((noipa, optimize("no-omit-frame-pointer")))
LoadingScreenDismissal::ReleaseUnconstructedEvent(void* const volatile* block) {
    const volatile unsigned frameAnchor = 0;
    asm volatile(
        "lea %[frame], %%eax\n\tpushl $8\n\tmovl (%%esi), %%eax\n\t"
        "pushl %%eax\n\tcall %P[account]\n\taddl $8, %%esp"
        :
        : [frame] "m"(frameAnchor), "S"(block),
          [account] "i"(&message::EventArena::Account)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)",
          "st(4)", "st(5)", "st(6)", "st(7)");
}

}  // namespace nfs::init

NFS_BIND_CODE(0x0064b4f0, nfs::init::LoadingScreenDismissal::Queue);
NFS_DIAGNOSTIC_CODE(0x0064b4f0, nfs::init::LoadingScreenDismissal::Queue);
