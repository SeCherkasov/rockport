#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/race/status/race_publication.h"
#include "game/frontend/screens/unpause_event.h"
#include "game/frontend/manager/manager.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/race/parameters/race_parameters.h"
#include "game/sim/world.h"
#include "core/hook.h"
#include "platform/runtime_cleanup.h"
#include "game/message/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
namespace {
template<class T> T Read(const void* owner, unsigned offset = 0) {
    typedef T Alias __attribute__((may_alias, aligned(1)));
    return *reinterpret_cast<const volatile Alias*>(
        static_cast<const unsigned char*>(owner) + offset);
}

// 6258A9 leaves the zero pop-count pending before arming the actual EH cell.
__attribute__((naked, noipa)) void QueueUnpause(void*, volatile int*) {
    asm volatile(
        "push %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tand $-16,%%esp\n\tsub $12,%%esp\n\t"
        "push $0\n\tmov 12(%%ebp),%%edx\n\tmovl $0,(%%edx)\n\t"
        "mov 8(%%ebp),%%ecx\n\tcall %P[pop]\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret\n\t"
        : : [pop] "i"(&screen_stack_entries::Pop) : "memory");
}
}

// E is the native entry ESP; action8775D0 rereads savedSelf at E-16.
struct UnpauseEvent::DestructionFrame {
    UnpauseEvent* volatile savedSelf;
    unsigned unk_04;
    unsigned unk_08;
    volatile int credit; // E-4
};
struct UnpauseEvent::Destruction {
    UnpauseEvent* self;
    DestructionFrame* frame;
    volatile bool completed;
};

UnpauseEvent* UnpauseEvent::Construct(void* storage) {
    auto* const self = static_cast<UnpauseEvent*>(storage);
    auto* const fields = static_cast<volatile UnpauseEvent*>(self);
    fields->base.bytes = 0x10;
    fields->base.vtable = NFS_AT(rdata_008A76AC, 0x10);
    return self;
}
UnpauseEvent* NFS_THISCALL UnpauseEvent::ConstructEntry(void* storage) {
    return Construct(storage);
}
UnpauseEvent* UnpauseEvent::FromMessage() {
    void* const storage = message::EventArena::ReserveRecord(0x10);
    if (storage != nullptr) return Construct(storage);
    return nullptr;
}

void UnpauseEvent::ResumeRaceParameters() {
    if (sim::SimulationWorld::UserMode() == 1) return;
    void* const world = Read<void*>(reinterpret_cast<const void*>(::nfs::race::PublishedRaceStatus::Address()));
    if (world == nullptr) return;
    auto* const parameters = Read<race::RaceParameters*>(world, 0x1968);
    if (parameters != nullptr) static_cast<void>(parameters->RaceType());
}
void UnpauseEvent::RunDestruction(void* payload) {
    auto& work = *static_cast<Destruction*>(payload);
    static_cast<volatile UnpauseEvent*>(work.self)->base.vtable = NFS_AT(rdata_008A76AC, 0x10);
    void* const engine = Read<void*>(reinterpret_cast<const void*>(NFS_AT(publishedFrontendController)));
    QueueUnpause(engine, &work.frame->credit);
    static_cast<volatile FEManager*>(FEManager::Current())->allowControllerPromptsDuringSimulation = 0;
    ResumeRaceParameters();
    work.self->base.ResetBase();
    // The native state remains zero on success; RuntimeCleanup also runs normally.
    work.completed = true;
}
void UnpauseEvent::ReleaseBase(void* payload) {
    auto& work = *static_cast<Destruction*>(payload);
    if (work.completed || work.frame->credit != 0) return;
    work.frame->credit = -1;
    work.frame->savedSelf->base.ResetBase();
}
void UnpauseEvent::DestroyIncoming(UnpauseEvent* self, DestructionFrame* frame) {
    static_assert(sizeof(DestructionFrame) == 16);
    static_assert(offsetof(DestructionFrame, credit) == 12);
    frame->savedSelf = self;
    Destruction work{self, frame, false};
    platform::RunWithRuntimeCleanup(RunDestruction, ReleaseBase, &work);
}
void UnpauseEvent::Destroy() {
    DestructionFrame frame;
    frame.credit = -1;
    DestroyIncoming(this, &frame);
}
UnpauseEvent* NFS_THISCALL UnpauseEvent::DeleteEntry(UnpauseEvent* self, unsigned flags) {
    self->Destroy();
    const auto lowFlags = *reinterpret_cast<const volatile unsigned char*>(&flags);
    if ((lowFlags & 1u) != 0) message::EventArena::Retire(self->base);
    return self;
}
} // namespace nfs::frontend
NFS_BIND_CODE(0x00625870, nfs::frontend::UnpauseEvent::ConstructEntry);
NFS_DIAGNOSTIC_CODE(0x00625870, nfs::frontend::UnpauseEvent::ConstructEntry);
NFS_BIND_CODE(0x00632160, nfs::frontend::UnpauseEvent::DeleteEntry);
NFS_DIAGNOSTIC_CODE(0x00632160, nfs::frontend::UnpauseEvent::DeleteEntry);
NFS_BIND_CODE(0x00632190, nfs::frontend::UnpauseEvent::FromMessage);
NFS_DIAGNOSTIC_CODE(0x00632190, nfs::frontend::UnpauseEvent::FromMessage);
