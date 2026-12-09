#include "game/audio/legacy/sound_audioevent.h"

#include "core/hook.h"
#include "game/attrib/collections/collection_handle.h"
#include "platform/runtime_cleanup.h"
#include "game/audio/original_data/objects.h"

#include <cstddef>

namespace nfs::audio {
// Existing parameter ownership boundaries; this owner does not redefine them.
void* NFS_THISCALL CopyParams_4aaee0(void*, const void*);
void NFS_THISCALL Release_4aaf50(void*);

namespace {
using Word = unsigned __attribute__((may_alias));
volatile Word& WordAt(unsigned address) {
    return *reinterpret_cast<volatile Word*>(address);
}
unsigned Address(const void* value) { return reinterpret_cast<unsigned>(value); }

// Publish the source argument before the native saved-self cell and vtable.
__attribute__((naked, noipa)) void CopyEventParameters(
    Sound_AudioEvent*, const void*, volatile unsigned*) {
    asm volatile(
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "and $-16,%%esp\n\tsub $12,%%esp\n\tpush 12(%%ebp)\n\t"
        "mov 8(%%ebp),%%ecx\n\tmov 16(%%ebp),%%edx\n\tmov %%ecx,(%%edx)\n\t"
        "movl $%c[table],(%%ecx)\n\tadd $16,%%ecx\n\tcall %P[copy]\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret"
        : : [table] "i" (NFS_AT(rdata_00896EA0, 0xc4)),
            [copy] "i" (&CopyParams_4aaee0) : "memory");
}

// Native state0 starts only after all three outgoing handle arguments exist.
__attribute__((naked, noipa)) void InitializeEventAttributes(
    Sound_AudioEvent*, const void*, volatile unsigned*) {
    asm volatile(
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "and $-16,%%esp\n\tsub $4,%%esp\n\tpush $0\n\tpush $0\n\t"
        "mov 12(%%ebp),%%eax\n\tadd $52,%%eax\n\tpush %%eax\n\t"
        "mov 8(%%ebp),%%ecx\n\tadd $96,%%ecx\n\t"
        "mov 16(%%ebp),%%edx\n\tmovl $0,(%%edx)\n\tcall %P[initialize]\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret"
        : : [initialize] "i" (&attrib::CollectionHandle::InitializeFromRefStorage)
        : "memory");
}

// ReleaseStorage remains a void provider. Capture its physical EAX without
// inventing a return type; native has already restored ESI before this call.
__attribute__((naked, noipa)) unsigned ReleaseReferenceReply(
    attrib::CollectionRef*, unsigned, unsigned) {
    asm volatile(
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "push %%esi\n\t.cfi_offset 6,-12\n\tand $-16,%%esp\n\t"
        "mov 8(%%ebp),%%ecx\n\tmov 12(%%ebp),%%eax\n\tmov 16(%%ebp),%%esi\n\t"
        "call %P[release]\n\tmov -4(%%ebp),%%esi\n\t.cfi_restore 6\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret"
        : : [release] "i" (&attrib::CollectionRef::ReleaseStorage) : "memory");
}
}  // namespace

// Offsets are from the original entry ESP, including the surviving EH cells.
struct Sound_AudioEvent::ConstructionFrame {
    volatile unsigned savedEDI;      // E-24
    volatile unsigned savedESI;      // E-20
    volatile unsigned savedSelf;     // E-16
    volatile unsigned retiredFS;
    volatile unsigned retiredHandler;
    volatile unsigned credit;        // E-4
    unsigned returnAddress;
    volatile unsigned source;        // original S4
};
struct Sound_AudioEvent::DestructionFrame {
    volatile unsigned savedESI;      // E-20, consumed before reference release
    volatile unsigned savedSelf;     // E-16
    volatile unsigned retiredFS;
    volatile unsigned retiredHandler;
    volatile unsigned credit;        // E-4
    unsigned returnAddress;
};
struct Sound_AudioEvent::LifecycleOperation {
    Sound_AudioEvent* self;
    const void* source;
    volatile unsigned* savedSelf;
    volatile unsigned* credit;
    volatile unsigned* savedESI;
    unsigned* restoredESI;
    volatile bool completed;
    unsigned reply;
};

void Sound_AudioEvent::BuildEvent(void* payload) {
    auto& work = *static_cast<LifecycleOperation*>(payload);
    CopyEventParameters(work.self, work.source, work.savedSelf);
    InitializeEventAttributes(work.self, work.source, work.credit);
    // Native returns with state0 still in its original cell. Only the separate
    // normal-completion guard suppresses the runtime boundary's normal cleanup.
    work.completed = true;
}

void Sound_AudioEvent::ReleaseEvent(void* payload) {
    auto& work = *static_cast<LifecycleOperation*>(payload);
    const unsigned self = Address(work.self);
    *work.savedSelf = self;
    WordAt(self) = NFS_AT(rdata_00896EA0, 0xc4);
    *work.credit = 0;
    attrib::HandleReleaseWithReply(reinterpret_cast<attrib::CollectionHandle*>(self + 0x60));
    const unsigned collection = WordAt(self + 0x4c);
    *work.credit = ~0u;
    // Native POP ESI precedes the optional reference callback; later aliases of
    // the old stack cell cannot change the value restored to this entry's caller.
    const unsigned restored = *work.savedESI;
    *work.restoredESI = restored;
    work.reply = collection == 0 ? 0 : ReleaseReferenceReply(
        reinterpret_cast<attrib::CollectionRef*>(self + 0x44), collection, restored);
}

void Sound_AudioEvent::UnwindParameters(void* payload) {
    auto& work = *static_cast<LifecycleOperation*>(payload);
    if (!work.completed && *work.credit == 0) {
        *work.credit = ~0u;  // Advance the owned stage before entering its action.
        const unsigned savedSelf = *work.savedSelf;
        Release_4aaf50(reinterpret_cast<void*>(savedSelf + 0x10));
    }
}

Sound_AudioEvent* Sound_AudioEvent::ConstructIncoming(
    Sound_AudioEvent* self, ConstructionFrame* frame, const void* source) {
    static_assert(offsetof(ConstructionFrame, savedSelf) == 8);
    static_assert(offsetof(ConstructionFrame, credit) == 20);
    static_assert(offsetof(ConstructionFrame, source) == 28);
    static_assert(sizeof(ConstructionFrame) == 32);
    LifecycleOperation work{self, source, &frame->savedSelf, &frame->credit,
                            nullptr, nullptr, false, 0};
    platform::RunWithRuntimeCleanup(BuildEvent, UnwindParameters, &work);
    return self;
}

unsigned Sound_AudioEvent::DestroyIncoming(
    Sound_AudioEvent* self, DestructionFrame* frame, unsigned* restoredESI) {
    static_assert(offsetof(DestructionFrame, savedSelf) == 4);
    static_assert(offsetof(DestructionFrame, credit) == 16);
    static_assert(sizeof(DestructionFrame) == 24);
    LifecycleOperation work{self, nullptr, &frame->savedSelf, &frame->credit,
                            &frame->savedESI, restoredESI, false, 0};
    platform::RunWithRuntimeCleanup(ReleaseEvent, UnwindParameters, &work);
    return work.reply;
}

Sound_AudioEvent* Sound_AudioEvent::Construct(Sound_AudioEvent* self, const void* source) {
    ConstructionFrame frame{};
    frame.savedSelf = Address(self);
    frame.credit = ~0u;
    frame.source = Address(source);
    return ConstructIncoming(self, &frame, source);
}
unsigned Sound_AudioEvent::Destroy() { return DestroyEntry(this); }

Sound_AudioEvent* NFS_THISCALL Sound_AudioEvent::ConstructEntry(
    Sound_AudioEvent*, const void*) {
    asm volatile(
        "push $-1\n\t.cfi_adjust_cfa_offset 4\n\tsub $8,%%esp\n\t.cfi_adjust_cfa_offset 8\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tpush %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-24\n\t"
        "push %%edi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 7,-28\n\t"
        "mov 28(%%esp),%%edx\n\tpush %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-32\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tand $-16,%%esp\n\tsub $4,%%esp\n\t"
        "push %%edx\n\tlea 4(%%ebp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\tcall %P[incoming]\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_def_cfa 4,28\n\t.cfi_restore 5\n\t"
        "pop %%edi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 7\n\t"
        "pop %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\t"
        "lea 16(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -16\n\tret $4"
        : : [incoming] "i" (&ConstructIncoming) : "memory");
}

unsigned NFS_THISCALL Sound_AudioEvent::DestroyEntry(Sound_AudioEvent*) {
    asm volatile(
        "push $-1\n\t.cfi_adjust_cfa_offset 4\n\tsub $8,%%esp\n\t.cfi_adjust_cfa_offset 8\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tpush %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-24\n\t"
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-28\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tsub $4,%%esp\n\t"
        "lea -4(%%ebp),%%edx\n\tand $-16,%%esp\n\tsub $4,%%esp\n\t"
        "push %%edx\n\tlea 4(%%ebp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\tcall %P[incoming]\n\t"
        "mov -4(%%ebp),%%esi\n\t.cfi_restore 6\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_def_cfa 4,24\n\t.cfi_restore 5\n\t"
        "lea 20(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -20\n\tret"
        : : [incoming] "i" (&DestroyIncoming) : "memory");
}
}  // namespace nfs::audio

NFS_BIND_CODE(0x004b87a0, nfs::audio::Sound_AudioEvent::ConstructEntry);
NFS_DIAGNOSTIC_CODE(0x004b87a0, nfs::audio::Sound_AudioEvent::ConstructEntry);
NFS_BIND_CODE(0x004b8800, nfs::audio::Sound_AudioEvent::DestroyEntry);
NFS_DIAGNOSTIC_CODE(0x004b8800, nfs::audio::Sound_AudioEvent::DestroyEntry);
