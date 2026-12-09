#include "game/world/collision/collisiongeometry_collection.h"
#include "core/hook.h"
#include <cstddef>

namespace nfs::world {
// Physical 672050 arguments remain borrowed from their original stack homes.
struct __attribute__((may_alias)) CollisionRunArguments {
    void* volatile bounds;
    void* volatile record;
    void* volatile fallback;
    union {
        volatile unsigned expandWord;
        struct { volatile unsigned char expand; unsigned char padding[3]; };
    };
};
static_assert(offsetof(CollisionRunArguments, record) == 4);
static_assert(offsetof(CollisionRunArguments, fallback) == 8);
static_assert(offsetof(CollisionRunArguments, expand) == 12);
static_assert(sizeof(CollisionRunArguments) == 16);

namespace {
struct __attribute__((may_alias)) RunRecord {
    unsigned char unknown00[0x16];
    volatile unsigned char count;
    unsigned char unknown17[7];
    volatile short first;
};
static_assert(offsetof(RunRecord, count) == 0x16);
static_assert(offsetof(RunRecord, first) == 0x1e);

__attribute__((force_align_arg_pointer)) bool
SubmitIncoming(Collection* owner, CollisionRunArguments* original) {
    return owner->SubmitRun(*original);
}
}  // namespace

struct Collection::RunSubmission {
    Collection* owner;
    CollisionRunArguments& original;
    RunRecord* record;
    void* fallback;
    bool accepted = false;

    RunSubmission(Collection* heldOwner, CollisionRunArguments& incoming)
        : owner(heldOwner), original(incoming),
          record(static_cast<RunRecord*>(incoming.record)) {}

    void* ResolveElement(unsigned index) {
        const short first = record->first;
        if (first < 0) return nullptr;
        // Native signed16 first + unsigned loop index, then LEA*3/SHL4.
        // Keep address arithmetic wrapping in the original 32-bit word.
        const unsigned offset = (static_cast<unsigned>(first) + index) * 48u;
        return reinterpret_cast<void*>(reinterpret_cast<unsigned>(owner) + 0x10u + offset);
    }
    bool Offer(void* node, unsigned expand) {
        // Bounds is reloaded from S+4 before every callback; record and fallback
        // were retained before the first callback and must not be reloaded.
        return Collection::AddNodeEntry(owner, original.bounds, node, fallback, expand);
    }
    void SubmitExpanded(unsigned count) {
        unsigned index = 0;
        do {
            if (Offer(ResolveElement(index), 1u)) accepted = true;
            // Native 6720BE reads the callback-mutated count before increment.
            count = record->count;
            ++index;
        } while (index < count);
    }
    bool Run() {
        if (record == nullptr) return false;
        const unsigned char expand = original.expand;
        fallback = original.fallback;
        if (expand != 0) {
            const unsigned count = record->count;
            if (count != 0) SubmitExpanded(count);
        }
        if (accepted) return true;
        // No accepted expanded element: offer the original held record once.
        return Offer(record, 0u);
    }
};

bool Collection::SubmitRun(CollisionRunArguments& original) {
    Collection* held = this;
    asm volatile("" : "+r"(held) : : "memory");
    RunSubmission submission(held, original);
    return submission.Run();
}

__attribute__((naked)) bool NFS_THISCALL
Collection::SubmitRunEntry(void*, void*, void*, void*, unsigned) {
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "addl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $16"
                 : : "i"(&SubmitIncoming) : "memory");
}
}  // namespace nfs::world

NFS_BIND_CODE(0x00672050, nfs::world::Collection::SubmitRunEntry);
NFS_DIAGNOSTIC_CODE(0x00672050, nfs::world::Collection::SubmitRunEntry);
