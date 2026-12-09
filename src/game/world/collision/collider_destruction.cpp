#include "game/world/collision/wcollisiontrilist.h"
#include "game/world/collision/wcollider.h"
#include "game/memory/pools/fast_memory.h"
#include "game/memory/legacy/memory.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"

namespace nfs::sweep04 { void NFS_THISCALL ReleaseTable_77c6e0(void*); }

namespace nfs::world {
namespace {
using Word = unsigned __attribute__((may_alias));
using ReleaseList = void NFS_THISCALL(void*);
volatile Word& Field(WCollider* owner, unsigned offset) {
    return *reinterpret_cast<volatile Word*>(reinterpret_cast<unsigned char*>(owner) + offset);
}
void* List(WCollider* owner, unsigned offset) {
    return reinterpret_cast<unsigned char*>(owner) + offset;
}
}  // namespace

struct WCollider::Destruction {
    WCollider* owner;
    // Native state4 covers all four embedded lists and the registered base.
    volatile unsigned credits = 5;

    __attribute__((force_align_arg_pointer))
    void ReleaseWordStorage(unsigned firstOffset, unsigned capacityOffset,
                            unsigned remaining) {
        const unsigned first = Field(owner, firstOffset);
        bool allocated = first != 0;
        // Native tests the sampled pointer before decrementing its EH state;
        // capacity remains a fresh read after that transition (783762/7837A7).
        asm volatile("" : "+q"(allocated) : : "memory");
        credits = remaining;
        if (allocated) {
            // SUB/SAR2/SHL2 has this exact unsigned wrapped byte result.
            const unsigned bytes = (Field(owner, capacityOffset) - first) & ~3u;
            memory::FastMem::Global().Free(reinterpret_cast<void*>(first), bytes, nullptr);
        }
        Field(owner, firstOffset) = 0;
        Field(owner, firstOffset + 4) = 0;
        Field(owner, capacityOffset) = 0;
    }
    __attribute__((noipa, force_align_arg_pointer))
    static void Run(void* payload) {
        auto& destruction = *static_cast<Destruction*>(payload);
        destruction.owner->Clear();
        destruction.ReleaseWordStorage(0x74, 0x7c, 4);
        destruction.credits = 3;
        WCollisionTriList::Destroy(List(destruction.owner, 0x5c));
        destruction.credits = 2;
        sweep04::ReleaseTable_77c6e0(List(destruction.owner, 0x4c));
        destruction.ReleaseWordStorage(0x40, 0x48, 1);
        // Keep state0 armed during unregistration, and disarm only after success.
        WCollider::UnregisterFromWorld(destruction.owner);
        destruction.credits = 0;
    }
    __attribute__((noipa, force_align_arg_pointer))
    static void ReleaseOne(void* payload) {
        auto& destruction = *static_cast<Destruction*>(payload);
        const unsigned credit = destruction.credits;
        destruction.credits = credit - 1u;
        asm volatile("" : : : "memory");
        switch (credit) {
        case 5: CodeAt<ReleaseList>(0x0077d400u)(List(destruction.owner, 0x70)); break;
        case 4: WCollisionTriList::Destroy(List(destruction.owner, 0x5c)); break;
        case 3: sweep04::ReleaseTable_77c6e0(List(destruction.owner, 0x4c)); break;
        case 2: CodeAt<ReleaseList>(0x0077d3c0u)(List(destruction.owner, 0x3c)); break;
        case 1: WCollider::UnregisterFromWorld(destruction.owner); break;
        default: break;
        }
    }
    __attribute__((noipa, force_align_arg_pointer))
    static void Unwind(void* payload) {
        auto& destruction = *static_cast<Destruction*>(payload);
        // Preserve remaining credits even when a cleanup action itself throws.
        while (destruction.credits != 0)
            platform::RunWithRuntimeCleanup(&ReleaseOne, &Unwind, payload);
    }
};

// Body destruction only: reference counts, registry removal and Free(0x98)
// remain with ReleaseWithIterator and the scalar-delete caller respectively.
__attribute__((force_align_arg_pointer)) void NFS_THISCALL WCollider::Destroy(void* self) {
    Destruction destruction{static_cast<WCollider*>(self)};
    platform::RunWithRuntimeCleanup(&Destruction::Run, &Destruction::Unwind, &destruction);
}
// 0x007837F0: body destruction precedes the scalar-delete flag check.
// Keep the original allocation pointer for both the free packet and full reply.
__attribute__((force_align_arg_pointer)) void* NFS_THISCALL
WCollider::Delete(void* self, unsigned flags) {
    WCollider::Destroy(self);
    if ((flags & 1) != 0 && self != nullptr) {
        memory::FastMemFree(memory::kFastMem, self, 0x98, nullptr);
    }
    return self;
}
}  // namespace nfs::world

NFS_BIND_CODE(0x00783730, nfs::world::WCollider::Destroy);
NFS_DIAGNOSTIC_CODE(0x00783730, nfs::world::WCollider::Destroy);

NFS_BIND_CODE(0x007837f0, nfs::world::WCollider::Delete);
NFS_DIAGNOSTIC_CODE(0x007837f0, nfs::world::WCollider::Delete);
