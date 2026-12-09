#include "game/frontend/screens/menuzonetrigger.h"

#include "game/memory/pools/pooled_list_nodes.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::stl {
void* NFS_THISCALL SortedRemoveValue8(void* self, const void* value);
}
namespace nfs::frontend {
namespace {
// Ring nodes and the embedded head use the same two pointer-width links.
struct __attribute__((may_alias)) ChildLinks {
    ChildLinks* next;
    ChildLinks* previous;
};
static_assert(sizeof(ChildLinks) == 8);
ChildLinks* ChildHead(MenuZoneTrigger* self) {
    return reinterpret_cast<ChildLinks*>(reinterpret_cast<unsigned>(self) + 8u);
}
volatile ChildLinks* Links(ChildLinks* node) { return node; }
}
struct MenuZoneTrigger::Destruction {
    MenuZoneTrigger* self;
    volatile unsigned* stage;
    volatile unsigned* savedSelf;
    unsigned result;
};
void MenuZoneTrigger::UnbindPresentation(Destruction& work) {
    auto* const fields = static_cast<volatile MenuZoneTrigger*>(this);
    fields->field_0 = NFS_AT(rdata_008A24F8, 0x2c);
    fields->field_30 = NFS_AT(rdata_008A24F8);
    void* const owner = fields->field_34;
    *work.stage = 0;
    fields->field_30 = NFS_AT(sharedUnitAndBaseInterface, 4);
    stl::SortedRemoveValue8(owner,
        reinterpret_cast<void*>(reinterpret_cast<unsigned>(this) + 0x30u));
}
unsigned MenuZoneTrigger::DrainChildren(Destruction& work) {
    auto* const fields = static_cast<volatile MenuZoneTrigger*>(this);
    fields->field_0 = NFS_AT(rdata_008A1E80);
    ChildLinks* const head = ChildHead(this);
    ChildLinks* node = Links(head)->next;
    // Native takes the first link before disarming the base credit. A fault
    // or alias at that read must still see the outstanding base cleanup.
    *work.stage = 0xffffffffu;
    while (node != head) {
        ChildLinks* const next = Links(node)->next;
        ChildLinks* const previous = Links(node)->previous;
        // Both native link snapshots precede either publication. Do not reload
        // node->next/previous between stores: nodes and the head may overlap.
        Links(previous)->next = next;
        Links(next)->previous = previous;
        memory::PooledListNodes::Release(node);
        node = Links(head)->next;
    }
    return reinterpret_cast<unsigned>(node);
}
void MenuZoneTrigger::DestroyPresentation(void* payload) {
    auto& work = *static_cast<Destruction*>(payload);
    work.self->UnbindPresentation(work);
    work.result = work.self->DrainChildren(work);
}
void MenuZoneTrigger::FinishBaseOnUnwind(void* payload) {
    auto& work = *static_cast<Destruction*>(payload);
    if (*work.stage == 0xffffffffu) return;
    *work.stage = 0xffffffffu;
    // Own action873440 loads actual saved selfS-10 after the credit is gone.
    void* const self = reinterpret_cast<void*>(*work.savedSelf);
    CodeAt<void NFS_THISCALL(void*)>(0x0059c930u)(self);
}
unsigned MenuZoneTrigger::DestroyBorrowed(volatile unsigned* stage,
    volatile unsigned* savedSelf) {
    Destruction work{this, stage, savedSelf, 0};
    platform::RunWithRuntimeCleanup(DestroyPresentation, FinishBaseOnUnwind, &work);
    return work.result;
}
}  // namespace nfs::frontend
