#include "game/attrib/legacy/sound_collisionevent.h"

#include "core/hook.h"
#include "game/audio/legacy/sound_audioevent.h"
#include "game/memory/runtime_memory.h"
#include "platform/runtime_cleanup.h"
#include "game/audio/original_data/objects.h"

#include <cstddef>

namespace nfs::sweep04 {
void NFS_THISCALL ReleaseAndDecrement_7831e0(void*);
}
namespace nfs::sweep13 {
void* NFS_THISCALL SetKeyAndRefreshRecord_7869c0(void*, void*);
}
namespace nfs::attrib {
namespace {
using Word = unsigned __attribute__((may_alias));
unsigned Address(const void* pointer) { return reinterpret_cast<unsigned>(pointer); }
volatile Word& WordAt(unsigned address) {
    return *reinterpret_cast<volatile Word*>(address);
}

// Native publishes the null target argument before arming state1.
__attribute__((naked, noipa)) void ResetConnectionArmed(void*, volatile unsigned*) {
    asm volatile(
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "and $-16,%%esp\n\tsub $12,%%esp\n\tpush $0\n\t"
        "mov 8(%%ebp),%%ecx\n\tmov 12(%%ebp),%%edx\n\tmovl $1,(%%edx)\n\t"
        "call %P[reset]\n\tmov %%ebp,%%esp\n\tpop %%ebp\n\t"
        ".cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret"
        : : [reset] "i" (&::nfs::sweep13::SetKeyAndRefreshRecord_7869c0) : "memory");
}
}  // namespace

// F=original ESP-24. Keep the native saved-self and credit cells at E-16/E-4.
struct Sound_CollisionEvent::DestructionFrame {
    volatile unsigned savedEDI;
    volatile unsigned savedESI;
    volatile unsigned savedSelf;
    volatile unsigned retiredFS;
    volatile unsigned retiredHandler;
    volatile unsigned credit;
    unsigned returnAddress;
};
struct Sound_CollisionEvent::Destruction {
    Sound_CollisionEvent* self;
    DestructionFrame* frame;
};

void Sound_CollisionEvent::ReleaseEventState(void* payload) {
    auto& work = *static_cast<Destruction*>(payload);
    const unsigned self = Address(work.self);
    work.frame->savedSelf = self;
    WordAt(self) = NFS_AT(rdata_00896FA8, 0xf0);
    void* const connection = reinterpret_cast<void*>(self + 0xdc);
    ResetConnectionArmed(connection, &work.frame->credit);
    // 4BA23D writes only the low byte of the original credit cell. Preserve
    // any upper bytes changed while the reset callback had control.
    *reinterpret_cast<volatile unsigned char*>(&work.frame->credit) = 0;
    ::nfs::sweep04::ReleaseAndDecrement_7831e0(connection);
    work.frame->credit = ~0u;
    // The connected deleting caller returns held self; no EAX contract here.
    ::nfs::audio::Sound_AudioEvent::DestroyEntry(
        reinterpret_cast<::nfs::audio::Sound_AudioEvent*>(self));
}

void Sound_CollisionEvent::ReleaseFailedReference(void* payload) {
    auto& work = *static_cast<Destruction*>(payload);
    const unsigned savedSelf = work.frame->savedSelf;
    ::nfs::sweep04::ReleaseAndDecrement_7831e0(
        reinterpret_cast<void*>(savedSelf + 0xdc));
}

void Sound_CollisionEvent::ReleaseRemaining(void* payload) {
    auto& work = *static_cast<Destruction*>(payload);
    const unsigned stage = work.frame->credit;
    if (stage == 1) {
        work.frame->credit = 0;
        // The remaining base stage must run even if the reference action
        // unwinds. Reuse the accepted nested cleanup boundary for that edge.
        platform::RunWithRuntimeCleanup(ReleaseFailedReference, ReleaseRemaining, &work);
    } else if (stage == 0) {
        work.frame->credit = ~0u;
        const unsigned savedSelf = work.frame->savedSelf;
        ::nfs::audio::Sound_AudioEvent::DestroyEntry(
            reinterpret_cast<::nfs::audio::Sound_AudioEvent*>(savedSelf));
    }
}

void Sound_CollisionEvent::DestroyIncoming(
    Sound_CollisionEvent* self, DestructionFrame* frame) {
    static_assert(offsetof(DestructionFrame, savedSelf) == 8);
    static_assert(offsetof(DestructionFrame, credit) == 20);
    static_assert(sizeof(DestructionFrame) == 28);
    Destruction work{self, frame};
    platform::RunWithRuntimeCleanup(ReleaseEventState, ReleaseRemaining, &work);
}

void Sound_CollisionEvent::Destroy() { DestroyEntry(this); }

void NFS_THISCALL Sound_CollisionEvent::DestroyEntry(Sound_CollisionEvent*) {
    asm volatile(
        "push $-1\n\t.cfi_adjust_cfa_offset 4\n\tsub $8,%%esp\n\t.cfi_adjust_cfa_offset 8\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tpush %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-24\n\t"
        "push %%edi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 7,-28\n\t"
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-32\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "and $-16,%%esp\n\tsub $8,%%esp\n\t"
        "lea 4(%%ebp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\tcall %P[incoming]\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t"
        ".cfi_def_cfa 4,28\n\t.cfi_restore 5\n\t"
        "pop %%edi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 7\n\t"
        "pop %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\t"
        "lea 16(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -16\n\tret"
        : : [incoming] "i" (&DestroyIncoming) : "memory");
}

Sound_CollisionEvent* Sound_CollisionEvent::DeleteIncoming(
    Sound_CollisionEvent* self, const volatile unsigned& flags) {
    DestroyEntry(self);
    // The caller's original S4 is borrowed until the destructor has returned.
    if ((*reinterpret_cast<const volatile unsigned char*>(&flags) & 1u) != 0) {
        ::nfs::memory::runtime::Release(self);
    }
    return self;
}

Sound_CollisionEvent* NFS_THISCALL Sound_CollisionEvent::DeleteEntry(
    Sound_CollisionEvent*, unsigned) {
    asm volatile(
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-8\n\t"
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-12\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "lea 12(%%ebp),%%edx\n\tand $-16,%%esp\n\tsub $8,%%esp\n\t"
        "push %%edx\n\tpush %%ecx\n\tcall %P[incoming]\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_def_cfa 4,8\n\t.cfi_restore 5\n\t"
        "pop %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\tret $4"
        : : [incoming] "i" (&DeleteIncoming) : "memory");
}
}  // namespace nfs::attrib

NFS_BIND_CODE(0x004ba200, nfs::attrib::Sound_CollisionEvent::DestroyEntry);
NFS_DIAGNOSTIC_CODE(0x004ba200, nfs::attrib::Sound_CollisionEvent::DestroyEntry);
NFS_BIND_CODE(0x004c3e60, nfs::attrib::Sound_CollisionEvent::DeleteEntry);
NFS_DIAGNOSTIC_CODE(0x004c3e60, nfs::attrib::Sound_CollisionEvent::DeleteEntry);
