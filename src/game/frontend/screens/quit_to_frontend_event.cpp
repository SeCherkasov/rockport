#include "game/runtime/flow/manager.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/message/events/arena_storage.h"
#include "game/race/status/race_publication.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "game/frontend/screens/screen_presence.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/career/career_settings.h"
#include "game/frontend/screens/career_end_screens.h"
#include "game/frontend/loading/events.h"
#include "game/frontend/screens/quit_to_frontend_event.h"
#include "game/frontend/manager/manager.h"
#include "game/race/parameters/race_parameters.h"
#include "platform/runtime_cleanup.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::car { void Unload_667340(); }
namespace nfs::str { int CompareNoCase(const char*, const char*); }
namespace nfs::frontend {
void SelectOpeningScreen();
void NFS_THISCALL Mark_57fd60(void*, int);
namespace {
using Word = unsigned __attribute__((may_alias, aligned(1)));
template<class T> T Read(const void* owner, unsigned offset) {
    typedef T Alias __attribute__((may_alias, aligned(1)));
    return *reinterpret_cast<const volatile Alias*>(
        static_cast<const unsigned char*>(owner) + offset);
}
template<class T> T Global(unsigned address) {
    return Read<T>(reinterpret_cast<const void*>(address), 0);
}
volatile Word& Flags() {
    return *reinterpret_cast<volatile Word*>(
        Global<unsigned>(NFS_AT(bss_0091CF90)) + 0x12cu);
}
void* CareerRecord() {
    return Read<void*>(Global<void*>(NFS_AT(bss_0091CF90)), 0x10);
}
const char* Text(unsigned address) { return reinterpret_cast<const char*>(address); }
void AskForScreen(const char* name) {
    FEManager::Current()->RequestScreen(name, 0, 0);
}
void SetGarageType(unsigned mode) { FEManager::Current()->SetGarageType(mode); }
using PickName = const char*();
using Version = unsigned char();
using Claim = unsigned char NFS_THISCALL(void*, unsigned, unsigned);
using Sweep = void();
using Discard = void NFS_THISCALL(void*, int, int);
}

// E is the native entry ESP. Only these three cells are observed across calls.
struct QuitToFrontendEvent::DestructionFrame {
    unsigned char unk_00[3];
    volatile unsigned char openingBit; // E-17
    QuitToFrontendEvent* volatile savedSelf; // E-16, own unwind action8772B0
    unsigned unk_08;
    unsigned unk_0c;
    volatile int credit; // E-4
};
struct QuitToFrontendEvent::Destruction {
    QuitToFrontendEvent* self;
    DestructionFrame* frame;
    volatile bool completed;
};

// Constructor frame is E-16..E-1. Its S4 parameter is reused for the fade record.
struct QuitToFrontendEvent::ConstructionFrame {
    QuitToFrontendEvent* volatile savedSelf;
    unsigned unk_04;
    unsigned unk_08;
    volatile int credit;
};
struct QuitToFrontendEvent::Construction {
    QuitToFrontendEvent* self;
    ConstructionFrame* frame;
    volatile unsigned* incoming;
    volatile bool completed;
};
struct QuitToFrontendEvent::FactoryFrame {
    QuitToFrontendEvent* volatile record;
    unsigned unk_04;
    unsigned unk_08;
    volatile int credit;
};
struct QuitToFrontendEvent::Factory {
    FactoryFrame* frame;
    volatile unsigned* incoming;
    void* volatile reply;
    volatile bool completed;
};

void QuitToFrontendEvent::RunConstruction(void* payload) {
    auto& work = *static_cast<Construction*>(payload);
    auto* const fields = static_cast<volatile QuitToFrontendEvent*>(work.self);
    fields->base.bytes = 0x10;
    const unsigned garage = work.incoming[0];
    const unsigned package = work.incoming[1];
    fields->garageType = garage;
    const unsigned cursor = Global<unsigned>(::nfs::message::EventArenaCursorAddress());
    fields->requestedPackage = reinterpret_cast<const char*>(package);
    const unsigned next = cursor + 0x10u;
    work.frame->credit = 0;
    fields->base.vtable = NFS_AT(rdata_008A7230, 0xc);
    *reinterpret_cast<volatile Word*>(::nfs::message::EventArenaCursorAddress()) = next;
    work.incoming[0] = cursor;
    // 62FE95 updates only the low byte; S4 is now the pending fade pointer.
    *reinterpret_cast<volatile unsigned char*>(&work.frame->credit) = 1;
    if (cursor != 0)
        FadeScreenEvent::Construct(reinterpret_cast<void*>(cursor), 0);
    work.completed = true;
}
void QuitToFrontendEvent::ReleasePendingFade(void* payload) {
    auto& work = *static_cast<Construction*>(payload);
    using ReleaseRecord = void*(void*, unsigned);
    // Native action878128 reads actual originalS4 late and supplies charge0xC.
    CodeAt<ReleaseRecord>(0x00627420u)(reinterpret_cast<void*>(work.incoming[0]), 0x0c);
}
void QuitToFrontendEvent::ReleaseConstructionBase(void* payload) {
    auto& work = *static_cast<Construction*>(payload);
    if (work.completed || work.frame->credit != 0) return;
    work.frame->credit = -1;
    work.frame->savedSelf->base.ResetBase();
}
void QuitToFrontendEvent::ReleaseConstruction(void* payload) {
    auto& work = *static_cast<Construction*>(payload);
    if (work.completed) return;
    if (work.frame->credit == 1) {
        work.frame->credit = 0;
        platform::RunWithRuntimeCleanup(ReleasePendingFade, ReleaseConstructionBase, payload);
    } else {
        ReleaseConstructionBase(payload);
    }
}
QuitToFrontendEvent* QuitToFrontendEvent::ConstructIncoming(
        QuitToFrontendEvent* self, ConstructionFrame* frame, volatile unsigned* incoming) {
    static_assert(sizeof(ConstructionFrame) == 16);
    static_assert(offsetof(ConstructionFrame, credit) == 12);
    frame->savedSelf = self;
    Construction work{self, frame, incoming, false};
    platform::RunWithRuntimeCleanup(RunConstruction, ReleaseConstruction, &work);
    return self;
}
QuitToFrontendEvent* QuitToFrontendEvent::Construct(
        void* storage, unsigned garage, const char* package) {
    ConstructionFrame frame;
    frame.credit = -1;
    volatile unsigned incoming[2] = {garage, reinterpret_cast<unsigned>(package)};
    return ConstructIncoming(static_cast<QuitToFrontendEvent*>(storage), &frame, incoming);
}

void QuitToFrontendEvent::RunFactory(void* payload) {
    auto& work = *static_cast<Factory*>(payload);
    auto* const record = reinterpret_cast<QuitToFrontendEvent*>(message::EventArena::ReserveRecord(0x10));
    work.frame->record = record;
    work.frame->credit = 0;
    // Preserve the existing raw callback reply, including cursor+16 on null.
    work.reply = reinterpret_cast<void*>(reinterpret_cast<unsigned>(record) + 0x10u);
    if (record != nullptr) {
        void* const message = reinterpret_cast<void*>(work.incoming[0]);
        const unsigned package = Read<unsigned>(message, 8);
        const unsigned garage = Read<unsigned>(message, 4);
        work.reply = ConstructEntry(record, garage, reinterpret_cast<const char*>(package));
    }
    work.completed = true;
}
void QuitToFrontendEvent::ReleaseFactory(void* payload) {
    auto& work = *static_cast<Factory*>(payload);
    if (work.completed || work.frame->credit != 0) return;
    work.frame->credit = -1;
    using ReleaseRecord = void*(void*, unsigned);
    CodeAt<ReleaseRecord>(0x00627420u)(work.frame->record, 0x10);
}
void* QuitToFrontendEvent::FromMessageIncoming(FactoryFrame* frame, volatile unsigned* incoming) {
    static_assert(sizeof(FactoryFrame) == 16);
    static_assert(offsetof(FactoryFrame, credit) == 12);
    Factory work{frame, incoming, nullptr, false};
    platform::RunWithRuntimeCleanup(RunFactory, ReleaseFactory, &work);
    return work.reply;
}

QuitToFrontendEvent* NFS_THISCALL QuitToFrontendEvent::ConstructEntry(
        void*, unsigned, const char*) {
    asm volatile(
        "sub $16,%%esp\n\t.cfi_def_cfa_offset 20\n\tmovl $-1,12(%%esp)\n\t"
        "push %%esi\n\t.cfi_def_cfa_offset 24\n\t.cfi_offset 6,-24\n\t"
        "push %%ebp\n\t.cfi_def_cfa_offset 28\n\t.cfi_offset 5,-28\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tand $-16,%%esp\n\tsub $4,%%esp\n\t"
        "lea 28(%%ebp),%%eax\n\tpush %%eax\n\t"
        "lea 8(%%ebp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\tcall %P[body]\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,24\n\t"
        "pop %%esi\n\t.cfi_restore 6\n\t.cfi_def_cfa_offset 20\n\t"
        "add $16,%%esp\n\t.cfi_def_cfa_offset 4\n\tret $8\n\t"
        : : [body] "i"(&QuitToFrontendEvent::ConstructIncoming) : "memory");
}
void* QuitToFrontendEvent::FromMessage(void*) {
    asm volatile(
        "sub $16,%%esp\n\t.cfi_def_cfa_offset 20\n\tmovl $-1,12(%%esp)\n\t"
        "push %%ebp\n\t.cfi_def_cfa_offset 24\n\t.cfi_offset 5,-24\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tand $-16,%%esp\n\tsub $8,%%esp\n\t"
        "lea 24(%%ebp),%%eax\n\tpush %%eax\n\t"
        "lea 4(%%ebp),%%eax\n\tpush %%eax\n\tcall %P[body]\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,20\n\t"
        "add $16,%%esp\n\t.cfi_def_cfa_offset 4\n\tret\n\t"
        : : [body] "i"(&QuitToFrontendEvent::FromMessageIncoming) : "memory");
}

void QuitToFrontendEvent::SelectCareerSubmenu() {
    Flags() &= ~1u;
    Flags() |= 0x100u;
    SetGarageType(1);
    AskForScreen(Text(NFS_AT(rdata_0089D1F0)));
}

void QuitToFrontendEvent::SelectCareerDestination() {
    Flags() = 0;
    Flags() |= 1u;
    // 624040 precedes PickName624060. The second package load is after PickName.
    if (str::CompareNoCase(static_cast<volatile QuitToFrontendEvent*>(this)->requestedPackage,
                          Text(NFS_AT(rdata_0089AFFC))) == 0) {
        Flags() |= 0x20000u;
        return;
    }
    const char* const opening = CodeAt<PickName>(0x00517250u)();
    if (str::CompareNoCase(static_cast<volatile QuitToFrontendEvent*>(this)->requestedPackage,
                          opening) == 0) {
        Flags() |= 0x20000u;
        return;
    }
    if (static_cast<volatile QuitToFrontendEvent*>(this)->garageType == 5u) {
        Flags() |= 0x8000u;
        AskForScreen(Text(NFS_AT(rdata_0089D998)));
        return;
    }
    auto* const parameters = Read<race::RaceParameters*>(
        Global<void*>(::nfs::race::PublishedRaceStatus::Address()), 0x1968);
    if (parameters == nullptr) {
        if (Read<unsigned char>(CareerRecord(), 0xb0) == 0x10)
            SelectCareerSubmenu();
        else
            AskForScreen(Text(NFS_AT(rdata_0089D1F0)));
        return;
    }
    if (static_cast<unsigned char>(parameters->ReadFlag(0x8cb01abfu, 4u)) != 0) {
        SelectCareerSubmenu();
        return;
    }
    // The native dead ECX load is still an observable volatile pointer read.
    (void)Global<void*>(NFS_AT(bss_0091CF90));
    if (CodeAt<Version>(0x0056dc00u)() == 0) {
        const unsigned char bin = Read<unsigned char>(CareerRecord(), 0xb0);
        *reinterpret_cast<volatile Word*>(NFS_AT(bss_0091CA3C)) = bin;
        AskForScreen(Text(NFS_AT(rdata_0089EE78)));
        return;
    }
    auto* const again = Read<race::RaceParameters*>(
        Global<void*>(::nfs::race::PublishedRaceStatus::Address()), 0x1968);
    // 6240DD holds the database before EventHash's callback at6240E3.
    void* const database = Global<void*>(::nfs::race::PublishedRaceDatabase::Address());
    const unsigned key = static_cast<unsigned>(again->EventHash());
    if (CodeAt<Claim>(0x005dca70u)(database, key, 2) == 0) {
        SelectCareerSubmenu();
        return;
    }
    CareerSettings::MarkVersionClaimed(reinterpret_cast<CareerSettings*>(
        static_cast<unsigned char*>(CareerRecord()) + 0xa8));
    Flags() |= 0x40000u;
    SetGarageType(2);
    CareerEndScreens::Reset();
    AskForScreen(Text(NFS_AT(rdata_0089FAF0)));
}

void QuitToFrontendEvent::SelectDestination(DestructionFrame& frame) {
    const unsigned flags = Flags();
    const unsigned mode = static_cast<volatile QuitToFrontendEvent*>(this)->garageType;
    frame.openingBit = static_cast<unsigned char>((flags >> 6) & 1u);
    SetGarageType(mode);
    if (static_cast<volatile QuitToFrontendEvent*>(this)->garageType == 3u)
        Flags() |= 0x20u;

    const int raceMode = Read<int>(Global<void*>(::nfs::race::PublishedRaceStatus::Address()), 0x1964);
    if (raceMode == 2) {
        SelectCareerDestination();
        if (static_cast<volatile QuitToFrontendEvent*>(this)->garageType == 2u &&
            Read<void*>(Global<void*>(::nfs::race::PublishedRaceStatus::Address()), 0x1968) == nullptr) {
            *reinterpret_cast<volatile unsigned char*>(
                reinterpret_cast<unsigned>(::nfs::attrib::GameplayManager::Current()) + 0x110u) = 1;
        }
    } else if (raceMode == 1) {
        const unsigned char heldOpening = frame.openingBit;
        Flags() |= heldOpening != 0 ? 0x40u : 0x08u;
        (void)FEManager::Current();
        SelectOpeningScreen();
    } else if (raceMode == 0) {
        if ((Flags() & 2u) != 0) {
            AskForScreen(Text(NFS_AT(rdata_0089AE54)));
        } else {
            Flags() = 0;
            Flags() |= 4u;
            AskForScreen(Text(NFS_AT(rdata_0089D1F0)));
        }
    } else {
        AskForScreen(Text(NFS_AT(rdata_0089AE54)));
    }
    const char* const requested = static_cast<volatile QuitToFrontendEvent*>(this)->requestedPackage;
    if (requested != nullptr) AskForScreen(requested);
}

void QuitToFrontendEvent::FinishTransition() {
    CodeAt<Sweep>(0x00569cc0u)();
    if (NameExists_516b50(Global<void*>(NFS_AT(publishedFrontendController)), Text(NFS_AT(rdata_00897404)))) {
        ScreenPackageStack::Current()->PopUncontrolledPackage(Text(NFS_AT(rdata_00897404)));
    }
    if (NameExists_516b50(Global<void*>(NFS_AT(publishedFrontendController)), Text(NFS_AT(rdata_00897464))))
        Mark_57fd60(Global<void*>(NFS_AT(bss_0091CF90)), 0);
    car::Unload_667340();
    CodeAt<Discard>(0x0056dba0u)(Global<void*>(NFS_AT(bss_0091CF90)), 1, -1);
}

void QuitToFrontendEvent::RunDestruction(void* payload) {
    auto& work = *static_cast<Destruction*>(payload);
    static_cast<volatile QuitToFrontendEvent*>(work.self)->base.vtable = NFS_AT(rdata_008A7230, 0xc);
    const unsigned state = Global<unsigned>(NFS_AT(publishedGameFlow, 0x20));
    work.frame->credit = 0;
    if (state == 6u) {
        work.self->SelectDestination(*work.frame);
        work.self->FinishTransition();
    }
    work.self->base.ResetBase();
    // Native leaves actual state0 armed. RuntimeCleanup also visits normal exit.
    work.completed = true;
}
void QuitToFrontendEvent::ReleaseBase(void* payload) {
    auto& work = *static_cast<Destruction*>(payload);
    if (work.completed || work.frame->credit != 0) return;
    work.frame->credit = -1;
    // Map8DA0BC, action8772B0 reads actual savedSelf E-16, then base61FEF0.
    work.frame->savedSelf->base.ResetBase();
}
void QuitToFrontendEvent::DestroyIncoming(QuitToFrontendEvent* self, DestructionFrame* frame) {
    static_assert(sizeof(DestructionFrame) == 20);
    static_assert(offsetof(DestructionFrame, openingBit) == 3);
    static_assert(offsetof(DestructionFrame, savedSelf) == 4);
    static_assert(offsetof(DestructionFrame, credit) == 16);
    frame->savedSelf = self;
    Destruction work{self, frame, false};
    platform::RunWithRuntimeCleanup(RunDestruction, ReleaseBase, &work);
}
void QuitToFrontendEvent::Destroy() {
    DestructionFrame frame;
    frame.credit = -1;
    DestroyIncoming(this, &frame);
}
QuitToFrontendEvent* NFS_THISCALL QuitToFrontendEvent::DeleteEntry(QuitToFrontendEvent* self, unsigned flags) {
    self->Destroy();
    const auto lowFlags = *reinterpret_cast<const volatile unsigned char*>(&flags);
    if ((lowFlags & 1u) != 0) message::EventArena::Retire(self->base);
    return self;
}
} // namespace nfs::frontend
NFS_BIND_CODE(0x0062fec0, nfs::frontend::QuitToFrontendEvent::DeleteEntry);
NFS_DIAGNOSTIC_CODE(0x0062fec0, nfs::frontend::QuitToFrontendEvent::DeleteEntry);

NFS_BIND_CODE(0x0062fe40, nfs::frontend::QuitToFrontendEvent::ConstructEntry);
NFS_DIAGNOSTIC_CODE(0x0062fe40, nfs::frontend::QuitToFrontendEvent::ConstructEntry);
NFS_BIND_CODE(0x0062fef0, nfs::frontend::QuitToFrontendEvent::FromMessage);
NFS_DIAGNOSTIC_CODE(0x0062fef0, nfs::frontend::QuitToFrontendEvent::FromMessage);
