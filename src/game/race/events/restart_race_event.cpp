#include "game/race/events/race_restart_storage.h"
#include "game/race/status/race_publication.h"
#include "game/race/events/restart_race_event.h"
#include "game/race/parameters/race_parameters.h"
#include "game/audio/effects/audio_system.h"
#include "game/car/legacy/tirestate.h"
#include "game/camera/controllers/ice_manager.h"
#include "game/frontend/loading/events.h"
#include "game/render/postprocess/visual_treatment.h"
#include "platform/runtime_cleanup.h"
#include "core/original.h"
#include "game/message/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/camera/controllers/ice_manager_storage.h"

namespace nfs::message { unsigned* MRestartRace__GetKind(unsigned*); }
namespace nfs::frontend { void NFS_THISCALL Hermes_Message_Deliver(void*); }
namespace nfs::world { void World_RestoreProps_74d320(); void Reset_480ce0(); }
namespace nfs::render {
void CleanParticlesOnRaceRestart_509b20();
unsigned NFS_THISCALL ResetSixSubobjects(void*);
}
namespace nfs::file { void ResetCameraShakers(); }
namespace nfs::race {
namespace {
template<class T> T Read(const void* owner, unsigned offset) {
    typedef T Alias __attribute__((may_alias, aligned(1)));
    return *reinterpret_cast<const volatile Alias*>(
        static_cast<const unsigned char*>(owner) + offset);
}
template<class T> T Global(unsigned address) {
    return Read<T>(reinterpret_cast<const void*>(address), 0);
}
using ChangeState = void NFS_THISCALL(void*, int, int);
using Notify = void NFS_THISCALL(void*);
using Flush = void NFS_THISCALL(void*, bool);
using ReleaseRecord = void*(void*, unsigned);
template<class Signature> Signature* Slot(void* object, unsigned offset) {
    return Read<Signature*>(Read<void*>(object, 0), offset);
}
}

struct RestartRaceEvent::ConstructionFrame {
    volatile unsigned scratch; // E-36: kind output, then reserved fade record
    RestartRaceEvent* volatile savedSelf; // E-32
    volatile unsigned message[4]; // E-28..E-16: actual MRestartRace
    unsigned unk_18;
    unsigned unk_1c;
    volatile int credit; // E-4
};
struct RestartRaceEvent::DestructionFrame {
    RestartRaceEvent* volatile savedSelf; // E-16
    unsigned unk_04;
    unsigned unk_08;
    volatile int credit; // E-4
};
struct RestartRaceEvent::MakeFrame {
    RestartRaceEvent* volatile record; // E-16
    unsigned unk_04;
    unsigned unk_08;
    volatile int credit; // E-4
};
struct RestartRaceEvent::Construction {
    RestartRaceEvent* self;
    ConstructionFrame* frame;
    volatile bool completed;
};
struct RestartRaceEvent::Destruction {
    RestartRaceEvent* self;
    DestructionFrame* frame;
    volatile bool completed;
};
struct RestartRaceEvent::Make { MakeFrame* frame; volatile bool completed; };

void RestartRaceEvent::PrepareRaceRestart(void* heldWorld) {
    unsigned flag = 0;
    if (heldWorld != nullptr && Read<unsigned char>(heldWorld, 0x198a) != 0) {
        const auto* const parameters = Read<RaceParameters*>(heldWorld, 0x1968);
        if (parameters == nullptr || parameters->RaceType() != 8) flag = 1;
    }
    audio::AudioSystem::Current()->RestartRace(flag);
    // The world is loaded again after audio, including on the original null path.
    CodeAt<ChangeState>(0x005ff2e0u)(Global<void*>(::nfs::race::PublishedRaceStatus::Address()), 5, 0);
}
void RestartRaceEvent::PublishRestartMessage(ConstructionFrame& frame) {
    static_cast<volatile unsigned char&>(::nfs::race::RaceRestartPending()) = 1;
    message::MRestartRace__GetKind(const_cast<unsigned*>(&frame.scratch));
    frame.message[0] = frame.scratch;
    frame.message[2] = 0x10;
    frame.message[3] = 0;
    frame.message[1] = 0x20d60dbfu;
    frontend::Hermes_Message_Deliver(const_cast<unsigned*>(frame.message));
}
void RestartRaceEvent::RunConstruction(void* payload) {
    auto& work = *static_cast<Construction*>(payload);
    auto* const fields = static_cast<volatile RestartRaceEvent*>(work.self);
    fields->base.bytes = 0x10;
    fields->base.vtable = NFS_AT(rdata_008A7B00, 0x30);
    void* const heldWorld = Global<void*>(::nfs::race::PublishedRaceStatus::Address());
    work.frame->credit = 0;
    PrepareRaceRestart(heldWorld);
    PublishRestartMessage(*work.frame);
    void* const fade = message::EventArena::ReserveRecord(0x10);
    work.frame->scratch = reinterpret_cast<unsigned>(fade);
    // Native6308BF changes only the low byte of the actual credit word.
    *reinterpret_cast<volatile unsigned char*>(&work.frame->credit) = 1;
    if (fade != nullptr) frontend::FadeScreenEvent::Construct(fade, 0);
    // Native returns with state1, even when the reserved cursor was null.
    work.completed = true;
}
void RestartRaceEvent::ReleaseFade(void* payload) {
    auto& work = *static_cast<Construction*>(payload);
    // Action878238 deliberately charges0xC despite the0x10 reservation.
    CodeAt<ReleaseRecord>(0x00627420u)(
        reinterpret_cast<void*>(work.frame->scratch), 0x0c);
}
void RestartRaceEvent::ReleaseConstructionBase(void* payload) {
    auto& work = *static_cast<Construction*>(payload);
    if (work.completed || work.frame->credit != 0) return;
    work.frame->credit = -1;
    work.frame->savedSelf->base.ResetBase();
}
void RestartRaceEvent::ReleaseConstruction(void* payload) {
    auto& work = *static_cast<Construction*>(payload);
    if (work.completed) return;
    if (work.frame->credit == 1) {
        work.frame->credit = 0;
        // Map8DB1F8 retains base credit if the release action itself throws.
        platform::RunWithRuntimeCleanup(ReleaseFade, ReleaseConstructionBase, payload);
    } else {
        ReleaseConstructionBase(payload);
    }
}
RestartRaceEvent* RestartRaceEvent::ConstructIncoming(
        RestartRaceEvent* self, ConstructionFrame* frame) {
    static_assert(sizeof(ConstructionFrame) == 36);
    static_assert(offsetof(ConstructionFrame, savedSelf) == 4);
    static_assert(offsetof(ConstructionFrame, message) == 8);
    static_assert(offsetof(ConstructionFrame, credit) == 32);
    frame->savedSelf = self;
    Construction work{self, frame, false};
    platform::RunWithRuntimeCleanup(RunConstruction, ReleaseConstruction, &work);
    return self;
}
RestartRaceEvent* RestartRaceEvent::Construct(void* storage) {
    ConstructionFrame frame;
    frame.credit = -1;
    return ConstructIncoming(static_cast<RestartRaceEvent*>(storage), &frame);
}

void RestartRaceEvent::RestoreWorldEffects() {
    world::World_RestoreProps_74d320();
    render::CleanParticlesOnRaceRestart_509b20();
    car::TireState::StopAllSkids();
    if (render::VisualTreatment::Acquire() != nullptr)
        render::ResetSixSubobjects(render::VisualTreatment::Acquire());
}
void RestartRaceEvent::RestoreListenersAndCamera() {
    void* const listener = Global<void*>(NFS_AT(bss_0092C678));
    if (listener != nullptr) Slot<Notify>(listener, 8)(listener);
    void* const traffic = Global<void*>(NFS_AT(bss_0092C674));
    if (traffic != nullptr) Slot<Flush>(traffic, 4)(traffic, true);
    file::ResetCameraShakers();
    world::Reset_480ce0();
    camera::ICEManager::SetPlaybackNamesEntry(
        reinterpret_cast<camera::ICEManager*>(NFS_AT(iceManagerStorage)),
        reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel)),
        reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel)));
}
void RestartRaceEvent::RunDestruction(void* payload) {
    auto& work = *static_cast<Destruction*>(payload);
    static_cast<volatile RestartRaceEvent*>(work.self)->base.vtable = NFS_AT(rdata_008A7B00, 0x30);
    work.frame->credit = 0;
    RestoreWorldEffects();
    RestoreListenersAndCamera();
    work.self->base.ResetBase();
    work.completed = true;
}
void RestartRaceEvent::ReleaseDestruction(void* payload) {
    auto& work = *static_cast<Destruction*>(payload);
    if (work.completed || work.frame->credit != 0) return;
    work.frame->credit = -1;
    work.frame->savedSelf->base.ResetBase();
}
void RestartRaceEvent::DestroyIncoming(RestartRaceEvent* self, DestructionFrame* frame) {
    static_assert(sizeof(DestructionFrame) == 16);
    static_assert(offsetof(DestructionFrame, credit) == 12);
    frame->savedSelf = self;
    Destruction work{self, frame, false};
    platform::RunWithRuntimeCleanup(RunDestruction, ReleaseDestruction, &work);
}
void RestartRaceEvent::Destroy() {
    DestructionFrame frame;
    frame.credit = -1;
    DestroyIncoming(this, &frame);
}

void RestartRaceEvent::RunMake(void* payload) {
    auto& work = *static_cast<Make*>(payload);
    auto* const entry = reinterpret_cast<RestartRaceEvent*>(message::EventArena::ReserveRecord(0x10));
    work.frame->record = entry;
    work.frame->credit = 0;
    if (entry != nullptr) ConstructEntry(entry);
    work.completed = true;
}
void RestartRaceEvent::ReleaseMake(void* payload) {
    auto& work = *static_cast<Make*>(payload);
    if (work.completed || work.frame->credit != 0) return;
    work.frame->credit = -1;
    // The original Make action878280 uses charge8 and reads actualE-16 late.
    CodeAt<ReleaseRecord>(0x00627420u)(work.frame->record, 8);
}
void RestartRaceEvent::MakeIncoming(MakeFrame* frame) {
    static_assert(sizeof(MakeFrame) == 16);
    static_assert(offsetof(MakeFrame, credit) == 12);
    Make work{frame, false};
    platform::RunWithRuntimeCleanup(RunMake, ReleaseMake, &work);
}

RestartRaceEvent* NFS_THISCALL RestartRaceEvent::ConstructEntry(void*) {
    asm volatile(
        "sub $36,%%esp\n\t.cfi_def_cfa_offset 40\n\tmovl $-1,32(%%esp)\n\t"
        "push %%esi\n\t.cfi_def_cfa_offset 44\n\t.cfi_offset 6,-44\n\t"
        "push %%ebp\n\t.cfi_def_cfa_offset 48\n\t.cfi_offset 5,-48\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tand $-16,%%esp\n\tsub $8,%%esp\n\t"
        "lea 8(%%ebp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\tcall %P[body]\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,44\n\t"
        "pop %%esi\n\t.cfi_restore 6\n\t.cfi_def_cfa_offset 40\n\t"
        "add $36,%%esp\n\t.cfi_def_cfa_offset 4\n\tret\n\t"
        : : [body] "i"(&RestartRaceEvent::ConstructIncoming) : "memory");
}
RestartRaceEvent* NFS_THISCALL RestartRaceEvent::DeleteEntry(RestartRaceEvent* self, unsigned flags) {
    self->Destroy();
    const auto lowFlags = *reinterpret_cast<const volatile unsigned char*>(&flags);
    if ((lowFlags & 1u) != 0) message::EventArena::Retire(self->base);
    return self;
}
void RestartRaceEvent::FromMessage(void*) {
    asm volatile(
        "sub $16,%%esp\n\t.cfi_def_cfa_offset 20\n\tmovl $-1,12(%%esp)\n\t"
        "push %%ebp\n\t.cfi_def_cfa_offset 24\n\t.cfi_offset 5,-24\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tand $-16,%%esp\n\tsub $12,%%esp\n\t"
        "lea 4(%%ebp),%%eax\n\tpush %%eax\n\tcall %P[body]\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,20\n\t"
        "add $16,%%esp\n\t.cfi_def_cfa_offset 4\n\tret\n\t"
        : : [body] "i"(&RestartRaceEvent::MakeIncoming) : "memory");
}
} // namespace nfs::race
NFS_BIND_CODE(0x006307f0, nfs::race::RestartRaceEvent::ConstructEntry);
NFS_DIAGNOSTIC_CODE(0x006307f0, nfs::race::RestartRaceEvent::ConstructEntry);
NFS_BIND_CODE(0x0063afd0, nfs::race::RestartRaceEvent::DeleteEntry);
NFS_DIAGNOSTIC_CODE(0x0063afd0, nfs::race::RestartRaceEvent::DeleteEntry);
NFS_BIND_CODE(0x00630990, nfs::race::RestartRaceEvent::FromMessage);
NFS_DIAGNOSTIC_CODE(0x00630990, nfs::race::RestartRaceEvent::FromMessage);
