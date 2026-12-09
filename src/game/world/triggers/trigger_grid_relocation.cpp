#include "game/world/spatial/managed_grid_updates.h"
#include "game/world/triggers/wtrigger.h"
#include "game/world/collision/wcollisionassets.h"
#include "core/hook.h"

namespace nfs::world {
namespace {
using Word = unsigned __attribute__((may_alias));
struct __attribute__((may_alias)) MoveArguments {
    const Word* volatile position;
    void* volatile element;
};
static_assert(sizeof(MoveArguments) == 8);
static_assert(offsetof(MoveArguments, element) == 4);
}

struct WTrigger::GridRelocation {
    static volatile Word* Box(WTrigger* trigger) {
        return reinterpret_cast<volatile Word*>(
            reinterpret_cast<unsigned char*>(trigger) + 0x30);
    }

    static void RetainOldBox(volatile Word* box, unsigned* retained) {
        retained[0] = box[0];
        retained[1] = box[1];
        retained[2] = box[2];
        retained[3] = box[3];
    }

    static void PublishPosition(volatile Word* box, const volatile Word* position) {
        // Keep read/store pairs separate: the source can overlap the live box.
        box[0] = position[0];
        box[1] = position[1];
        box[2] = position[2];
    }

    __attribute__((force_align_arg_pointer))
    static bool MoveBorrowed(WTrigger* trigger, MoveArguments* original) {
        volatile Word* const box = Box(trigger);
        unsigned retained[4];
        RetainOldBox(box, retained);
        // Native reads S+4 only after all four old-box words were sampled.
        const Word* const position = original->position;
        PublishPosition(box, position);
        // S+8 remains live through the three aliased destination publications.
        void* const element = original->element;
        ManagedGridUpdates::RelocateElement(retained, const_cast<Word*>(box), 1, element);
        // Native promises AL=1; the upper EAX bits are not a return contract.
        return true;
    }
};

__attribute__((naked)) bool NFS_THISCALL WTrigger::MoveGridElement(
    void*, const unsigned*, void*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $8"
        : : "i"(&GridRelocation::MoveBorrowed) : "memory");
}

bool NFS_STDCALL WCollisionAssets::AddTrigger(WTrigger* trigger) {
    const auto* const position = reinterpret_cast<const unsigned*>(
        reinterpret_cast<unsigned char*>(trigger) + 0x30);
    return WTrigger::MoveGridElement(trigger, position, trigger);
}
}  // namespace nfs::world

NFS_BIND_CODE(0x00783180, nfs::world::WTrigger::MoveGridElement);
NFS_DIAGNOSTIC_CODE(0x00783180, nfs::world::WTrigger::MoveGridElement);
NFS_BIND_CODE(0x00783b60, nfs::world::WCollisionAssets::AddTrigger);
NFS_DIAGNOSTIC_CODE(0x00783b60, nfs::world::WCollisionAssets::AddTrigger);
