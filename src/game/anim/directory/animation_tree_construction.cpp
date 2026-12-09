#include "game/anim/directory/animation_tree_definition.h"
#include "core/hook.h"
#include "game/memory/pools/pooled_list_nodes.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"

namespace nfs::anim {
namespace {
using Word = unsigned __attribute__((may_alias, aligned(1)));
unsigned Read(const void* base, unsigned offset = 0) {
    return *reinterpret_cast<const volatile Word*>(reinterpret_cast<unsigned>(base) + offset);
}
void Store(void* base, unsigned offset, unsigned value) {
    *reinterpret_cast<volatile Word*>(reinterpret_cast<unsigned>(base) + offset) = value;
}
void* Pointer(unsigned value) { return reinterpret_cast<void*>(value); }
signed char SortKey(const void* value) {
    return *reinterpret_cast<const volatile signed char*>(reinterpret_cast<unsigned>(value) + 0x29u);
}
struct Construction {
    AnimationTreeDefinition* self;
    const volatile unsigned* arguments;
    volatile unsigned* savedSelf;
    volatile int credit;
};
void ReleasePartialRing(void* payload) {
    auto& work = *static_cast<Construction*>(payload);
    if (work.credit >= 0) {
        work.credit = -1;
        // Funclet869AF0 loads the actual saved-self home only on unwind.
        const unsigned saved = *work.savedSelf;
        AnimationTreeDefinition::DrainRing(Pointer(saved + 0x10u));
    }
}
void ConstructProtected(void* payload) {
    auto& work = *static_cast<Construction*>(payload);
    auto* const self = work.self;
    void* const head = Pointer(reinterpret_cast<unsigned>(self) + 0x10u);
    Store(self, 0, NFS_AT_INT(rdata_00893AD0, 0xc));
    *work.savedSelf = reinterpret_cast<unsigned>(self);
    Store(head, 0, reinterpret_cast<unsigned>(head));
    Store(head, 4, reinterpret_cast<unsigned>(head));
    const unsigned key = work.arguments[0];
    void* const source = Pointer(work.arguments[1]);
    Store(self, 0xc, key);
    bool nonempty = Read(source) != reinterpret_cast<unsigned>(source);
    work.credit = 0;
    while (nonempty) {
        void* const old = Pointer(Read(source, 4));
        const unsigned next = Read(old);
        const unsigned previous = Read(old, 4);
        const unsigned value = Read(old, 8);
        Store(Pointer(previous), 0, next);
        Store(Pointer(next), 4, previous);
        memory::PooledListNodes::Release(old);
        void* const fresh = memory::PooledListNodes::Allocate();
        if (fresh != nullptr) Store(fresh, 8, value);
        void* at = Pointer(Read(head));
        if (at != head) {
            const signed char keyByte = SortKey(Pointer(Read(fresh, 8)));
            while (at != head) {
                const unsigned current = Read(at, 8);
                if (keyByte < SortKey(Pointer(current))) break;
                at = Pointer(Read(at));
            }
        }
        const unsigned before = Read(at, 4);
        Store(Pointer(before), 0, reinterpret_cast<unsigned>(fresh));
        Store(at, 4, reinterpret_cast<unsigned>(fresh));
        Store(fresh, 4, before);
        Store(fresh, 0, reinterpret_cast<unsigned>(at));
        nonempty = Read(source) != reinterpret_cast<unsigned>(source);
    }
    const void* const frame = Pointer(work.arguments[2]);
    for (unsigned offset = 0; offset != 0x40; offset += 4) {
        const unsigned word = Read(frame, offset);
        Store(self, 0x18 + offset, word);
    }
    work.credit = -1;
}
AnimationTreeDefinition* ConstructIncoming(AnimationTreeDefinition*,
    const volatile unsigned*, volatile unsigned*) __attribute__((noipa, force_align_arg_pointer));
AnimationTreeDefinition* ConstructIncoming(AnimationTreeDefinition* self,
    const volatile unsigned* arguments, volatile unsigned* savedSelf) {
    Construction work{self, arguments, savedSelf, -1};
    platform::RunWithRuntimeCleanup(ConstructProtected, ReleasePartialRing, &work);
    return self;
}
}
AnimationTreeDefinition* AnimationTreeDefinition::Construct(
    AnimationTreeDefinition* self, void* key, void* source, const unsigned* frame) {
    volatile unsigned arguments[]{reinterpret_cast<unsigned>(key),
        reinterpret_cast<unsigned>(source), reinterpret_cast<unsigned>(frame)};
    volatile unsigned savedSelf;
    return ConstructIncoming(self, arguments, &savedSelf);
}
AnimationTreeDefinition* AnimationTreeDefinition::ConstructEntry(
    AnimationTreeDefinition*, void*, void*, const unsigned*) {
    asm volatile("sub $16,%%esp\n\t.cfi_adjust_cfa_offset 16\n\t"
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-24\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa 5,24\n\t"
        "lea 4(%%ebp),%%edx\n\tlea 24(%%ebp),%%eax\n\t"
        "and $-16,%%esp\n\tsub $4,%%esp\n\tpush %%edx\n\tpush %%eax\n\tpush %%ecx\n\t"
        "call %P[body]\n\tmov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,20\n\t"
        "add $16,%%esp\n\t.cfi_adjust_cfa_offset -16\n\tret $12"
        : : [body] "i"(&ConstructIncoming) : "memory", "cc");
}
}
NFS_BIND_CODE(0x0044e000, nfs::anim::AnimationTreeDefinition::ConstructEntry);
NFS_DIAGNOSTIC_CODE(0x0044e000, nfs::anim::AnimationTreeDefinition::ConstructEntry);
