#include "game/attrib/legacy/cameraanchor.h"
#include "game/attrib/collections/collection_handle.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"

namespace nfs::attrib {

// Native E is entry ESP. The unwind map consumes savedSelf at E-16;
// the normal path holds its original receiver through all three releases.
struct CameraAnchor::DestructionFrame {
    volatile unsigned savedESI;   // E-20
    volatile unsigned savedSelf;  // E-16
    unsigned retiredFS;
    unsigned retiredHandler;
    volatile unsigned credit;     // E-4
    unsigned returnAddress;
};
struct CameraAnchor::Destruction {
    CameraAnchor* self;
    DestructionFrame* frame;
};

void CameraAnchor::ReleaseAttributes(void* payload) {
    auto& work = *static_cast<Destruction*>(payload);
    const unsigned self = reinterpret_cast<unsigned>(work.self);
    work.frame->savedSelf = self;
    work.frame->credit = 1;
    HandleRelease(reinterpret_cast<CollectionHandle*>(self + 0x100));
    // Native46A696 writes only the low byte, retaining any aliased high bits.
    *reinterpret_cast<volatile unsigned char*>(&work.frame->credit) = 0;
    HandleRelease(reinterpret_cast<CollectionHandle*>(self + 0xec));
    work.frame->credit = ~0u;
    HandleRelease(reinterpret_cast<CollectionHandle*>(self + 0x98));
}

void CameraAnchor::ReleaseUnwindCredit(void* payload) {
    auto& work = *static_cast<Destruction*>(payload);
    const unsigned credit = work.frame->credit;
    work.frame->credit = credit - 1u;
    // Each native funclet reads the actual saved-self cell afresh, after
    // the runtime has advanced the credit and before calling its action.
    const unsigned self = work.frame->savedSelf;
    HandleRelease(reinterpret_cast<CollectionHandle*>(
        self + (credit == 1 ? 0xecu : 0x98u)));
}
void CameraAnchor::UnwindAttributes(void* payload) {
    auto& work = *static_cast<Destruction*>(payload);
    const unsigned credit = work.frame->credit;
    if (credit == 1 || credit == 0) {
        // The nested boundary also releases the remaining member when the
        // current action itself unwinds, matching the two-entry native map.
        platform::RunWithRuntimeCleanup(ReleaseUnwindCredit, UnwindAttributes, &work);
    }
}
void CameraAnchor::DestroyIncoming(CameraAnchor* self, DestructionFrame* frame) {
    static_assert(offsetof(DestructionFrame, savedSelf) == 4);
    static_assert(offsetof(DestructionFrame, credit) == 16);
    static_assert(sizeof(DestructionFrame) == 24);
    Destruction work{self, frame};
    platform::RunWithRuntimeCleanup(ReleaseAttributes, UnwindAttributes, &work);
}
void CameraAnchor::Destroy() { DestroyEntry(this); }

void NFS_THISCALL CameraAnchor::DestroyEntry(void*) {
    asm volatile(
        "pushl $-1\n\t.cfi_adjust_cfa_offset 4\n\tsubl $8,%%esp\n\t.cfi_adjust_cfa_offset 8\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tpushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-24\n\t"
        "pushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-28\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tleal 4(%%ebp),%%eax\n\t"
        "andl $-16,%%esp\n\tsubl $8,%%esp\n\tpushl %%eax\n\tpushl %%ecx\n\tcall %P[body]\n\t"
        "movl %%ebp,%%esp\n\tpopl %%ebp\n\t.cfi_def_cfa 4,24\n\t.cfi_restore 5\n\t"
        "popl %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\t"
        "leal 16(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -16\n\tret"
        : : [body] "i"(&DestroyIncoming) : "memory", "cc");
}
}  // namespace nfs::attrib

NFS_BIND_CODE(0x0046a660, nfs::attrib::CameraAnchor::DestroyEntry);
NFS_DIAGNOSTIC_CODE(0x0046a660, nfs::attrib::CameraAnchor::DestroyEntry);
