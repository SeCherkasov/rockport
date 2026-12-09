#include "game/anim/directory/directory.h"
#include "game/anim/directory/animation_tree_definition.h"
#include "game/memory/pools/pooled_list_nodes.h"
#include "game/memory/pools/objpool.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"
#include "game/anim/original_data/objects.h"
#include "core/hook.h"

namespace nfs::anim {
namespace {
using Word = unsigned __attribute__((may_alias, aligned(1)));
unsigned Read(unsigned address) {
    return *reinterpret_cast<const volatile Word*>(address);
}
void Write(unsigned address, unsigned value) {
    *reinterpret_cast<volatile Word*>(address) = value;
}
void* Pointer(unsigned address) { return reinterpret_cast<void*>(address); }
void UnlinkAndRelease(unsigned node) {
    const unsigned next = Read(node);
    const unsigned previous = Read(node + 4u);
    Write(previous, next);
    Write(next + 4u, previous);
    memory::PooledListNodes::Release(Pointer(node));
}
unsigned DrainFrom(unsigned head, unsigned node) {
    while (node != head) {
        UnlinkAndRelease(node);
        node = Read(head);
    }
    return node;
}
struct Destruction {
    AnimationTreeDefinition* self;
    volatile unsigned* savedSelf;
    volatile int credit;
    unsigned front;
};
void DrainPartialTree(void* payload) {
    auto& work = *static_cast<Destruction*>(payload);
    if (work.credit >= 0) {
        work.credit = -1;
        // Native869B30 reads the actual saved-self cell only on unwind.
        const unsigned saved = *work.savedSelf;
        AnimationTreeDefinition::DrainRing(Pointer(saved + 0x10u));
    }
}
void DestroyTailProtected(void* payload) {
    auto& work = *static_cast<Destruction*>(payload);
    const unsigned self = reinterpret_cast<unsigned>(work.self);
    const unsigned head = self + 0x10u;
    *work.savedSelf = self;
    Write(self, NFS_AT_INT(rdata_00893AD0, 0xc));
    unsigned next = Read(head);
    work.credit = 0;
    while (next != head) {
        const unsigned tail = Read(self + 0x14u);
        UnlinkAndRelease(tail);
        next = Read(head);
    }
    // This second head read still belongs to state0. The front pass does not.
    work.front = Read(head);
    work.credit = -1;
}
unsigned DestroyIncoming(AnimationTreeDefinition*, volatile unsigned*)
    __attribute__((noipa, force_align_arg_pointer));
unsigned DestroyIncoming(AnimationTreeDefinition* self, volatile unsigned* savedSelf) {
    Destruction work{self, savedSelf, -1, 0u};
    platform::RunWithRuntimeCleanup(DestroyTailProtected, DrainPartialTree, &work);
    return DrainFrom(reinterpret_cast<unsigned>(self) + 0x10u, work.front);
}
void* DeleteAfterDestruction(AnimationTreeDefinition*, const volatile unsigned*)
    __attribute__((noipa, force_align_arg_pointer));
void* DeleteAfterDestruction(AnimationTreeDefinition* self,
                             const volatile unsigned* flags) {
    // The native TEST is a late byte access to the original full-word home.
    if ((*reinterpret_cast<const volatile unsigned char*>(flags) & 1u) != 0u) {
        const unsigned counter = NFS_AT_INT(data_0090DA00, 0);
        Write(counter, Read(counter) - 1u);
        auto* const pool = reinterpret_cast<memory::ObjPool*>(
            WorldAnimInstanceDirectory::Shared().pools[2]);
        memory::ObjPool::ReleaseObjectTo(pool, self);
    }
    return self;
}
}

unsigned AnimationTreeDefinition::DrainRing(void* sentinel) {
    const unsigned head = reinterpret_cast<unsigned>(sentinel);
    return DrainFrom(head, Read(head));
}
unsigned AnimationTreeDefinition::Destroy(AnimationTreeDefinition* self) {
    volatile unsigned savedSelf;
    return DestroyIncoming(self, &savedSelf);
}
void* AnimationTreeDefinition::Delete(AnimationTreeDefinition* self, unsigned flags) {
    volatile unsigned incomingFlags = flags;
    Destroy(self);
    return DeleteAfterDestruction(self, &incomingFlags);
}

unsigned NFS_THISCALL AnimationTreeDefinition::DrainRingEntry(void*) {
    asm volatile(
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-8\n\t"
        "sub $4,%%esp\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "pop %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\tret"
        :: "i"(&AnimationTreeDefinition::DrainRing) : "memory", "cc");
}
unsigned NFS_THISCALL AnimationTreeDefinition::DestroyEntry(AnimationTreeDefinition*) {
    asm volatile(
        "sub $16,%%esp\n\t.cfi_adjust_cfa_offset 16\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-24\n\t"
        "push %%edi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 7,-28\n\t"
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-32\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa 5,32\n\t"
        "lea 12(%%ebp),%%eax\n\tand $-16,%%esp\n\tsub $8,%%esp\n\t"
        "push %%eax\n\tpush %%ecx\n\tcall %P0\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,28\n\t"
        "pop %%edi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 7\n\t"
        "pop %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\t"
        "add $16,%%esp\n\t.cfi_adjust_cfa_offset -16\n\tret"
        :: "i"(&DestroyIncoming) : "memory", "cc");
}
void* NFS_THISCALL AnimationTreeDefinition::DeleteEntry(void*, unsigned) {
    asm volatile(
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-8\n\t"
        "mov %%ecx,%%esi\n\t"
        // The native nested frame is retained; DestroyEntry aligns its helper.
        "call %P[destroy]\n\t"
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-12\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "lea 12(%%ebp),%%eax\n\tand $-16,%%esp\n\tsub $8,%%esp\n\t"
        "push %%eax\n\tpush %%esi\n\tcall %P[finish]\n\t"
        "mov %%ebp,%%esp\n\t.cfi_def_cfa_register 4\n\t"
        "pop %%ebp\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 5\n\t"
        "pop %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\tret $4"
        :: [destroy] "i"(&AnimationTreeDefinition::DestroyEntry),
           [finish] "i"(&DeleteAfterDestruction) : "memory", "cc");
}
}
NFS_BIND_CODE(0x0044def0, nfs::anim::AnimationTreeDefinition::DrainRingEntry);
NFS_DIAGNOSTIC_CODE(0x0044def0, nfs::anim::AnimationTreeDefinition::DrainRingEntry);
NFS_BIND_CODE(0x0044e1c0, nfs::anim::AnimationTreeDefinition::DestroyEntry);
NFS_DIAGNOSTIC_CODE(0x0044e1c0, nfs::anim::AnimationTreeDefinition::DestroyEntry);
NFS_BIND_CODE(0x0044f2c0, nfs::anim::AnimationTreeDefinition::DeleteEntry);
NFS_DIAGNOSTIC_CODE(0x0044f2c0, nfs::anim::AnimationTreeDefinition::DeleteEntry);
