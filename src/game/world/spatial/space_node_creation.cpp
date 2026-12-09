#include "game/world/spatial/spacenode.h"
#include "game/memory/pools/slotpool.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"
#include "game/world/original_data/objects.h"

namespace nfs::world {
namespace {
using Word = unsigned __attribute__((may_alias, aligned(1)));
struct Creation {
    const volatile unsigned* parent;
    volatile unsigned* allocation;
    volatile int credit;
    bool completed;
    SpaceNode* node;
};
void ReleaseFailedCreation(void* payload) {
    auto& work = *static_cast<Creation*>(payload);
    if (work.credit >= 0 && !work.completed) {
        work.credit = -1;
        // Native881140 reads the actual E-16 allocation cell on unwind.
        void* const block = reinterpret_cast<void*>(*work.allocation);
        memory::ObjPool::ReleasePublishedStorage<0x007369a0u>(block);
    }
}
void RunCreation(void* payload) {
    auto& work = *static_cast<Creation*>(payload);
    auto* const pool = *reinterpret_cast<memory::SlotPool* const volatile*>(
        NFS_AT_INT(bss_009B09B8));
    void* const block = pool->Allocate();
    *work.allocation = reinterpret_cast<unsigned>(block);
    work.credit = 0;
    SpaceNode* node = nullptr;
    if (block != nullptr) {
        // Original S4 is read only after allocation, on the nonnull branch.
        void* const parent = reinterpret_cast<void*>(*work.parent);
        node = SpaceNode::Initialize(static_cast<SpaceNode*>(block), parent);
    }
    // Keep the native DWORD operation even when Initialize/Allocate yields null.
    auto& references = *reinterpret_cast<volatile Word*>(
        reinterpret_cast<unsigned>(node) + 0xe8u);
    asm volatile("incl %0" : "+m"(references) : : "cc", "memory");
    work.node = node;
    // Native state0 lasts through return; this guard suppresses only the
    // runtime boundary's normal cleanup call, without a native normal free.
    work.completed = true;
}
SpaceNode* CreateIncoming(const volatile unsigned*, volatile unsigned*)
    __attribute__((noipa, force_align_arg_pointer));
SpaceNode* CreateIncoming(const volatile unsigned* parent, volatile unsigned* allocation) {
    Creation work{parent, allocation, -1, false, nullptr};
    platform::RunWithRuntimeCleanup(RunCreation, ReleaseFailedCreation, &work);
    return work.node;
}
}
SpaceNode* SpaceNode::Create(void* parent) {
    volatile unsigned parentWord = reinterpret_cast<unsigned>(parent);
    volatile unsigned allocation;
    return CreateIncoming(&parentWord, &allocation);
}
SpaceNode* SpaceNode::CreateEntry(void*) {
    asm volatile(
        "subl $16,%%esp\n\t.cfi_adjust_cfa_offset 16\n\t"
        "pushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-24\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa 5,24\n\t"
        "movl %%ecx,4(%%ebp)\n\tleal 4(%%ebp),%%edx\n\tleal 24(%%ebp),%%eax\n\t"
        "andl $-16,%%esp\n\tsubl $8,%%esp\n\tpushl %%edx\n\tpushl %%eax\n\tcall %P[body]\n\t"
        "movl %%ebp,%%esp\n\tpopl %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,20\n\t"
        "addl $16,%%esp\n\t.cfi_adjust_cfa_offset -16\n\tret"
        : : [body] "i"(&CreateIncoming) : "memory", "cc");
}
}
NFS_BIND_CODE(0x00759410, nfs::world::SpaceNode::CreateEntry);
NFS_DIAGNOSTIC_CODE(0x00759410, nfs::world::SpaceNode::CreateEntry);
