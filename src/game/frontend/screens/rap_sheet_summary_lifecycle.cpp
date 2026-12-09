#include "game/frontend/screens/rap_sheet_summary_screen.h"

#include "core/hook.h"
#include "game/memory/runtime_memory.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::frontend {
namespace {
unsigned ScreenTable() { return NFS_AT(rdata_0089E58C, 0x44); }
struct SummaryScreenCreation {
    void* const volatile& setup;
    RapSheetSummaryScreen* volatile storage = nullptr;
    RapSheetSummaryScreen* result = nullptr;
    volatile bool armed = false;
    static void Construct(void* payload) {
        auto& c = *static_cast<SummaryScreenCreation*>(payload);
        auto* const storage = static_cast<RapSheetSummaryScreen*>(
            ::nfs::memory::runtime::Allocate(0x2c));
        c.storage = storage;
        c.armed = true; // Native571045 credits even a null allocation.
        if (storage != nullptr) {
            void* const setup = c.setup; // Original public S4, after allocation.
            c.result = RapSheetSummaryScreen::Construct(storage, setup);
        }
        c.armed = false;
    }
    static void ReleaseUnfinished(void* payload) {
        auto& c = *static_cast<SummaryScreenCreation*>(payload);
        if (c.armed) {
            c.armed = false;
            ::nfs::memory::runtime::Release(c.storage);
        }
    }
};
}  // namespace

RapSheetSummaryScreen* RapSheetSummaryScreen::CreateBorrowed(void* const volatile& setup) {
    SummaryScreenCreation c{setup};
    platform::RunWithRuntimeCleanup(SummaryScreenCreation::Construct,
                                    SummaryScreenCreation::ReleaseUnfinished, &c);
    return c.result;
}

// Native571020..57107A,91bytes; cdecl1/bareRET/full constructor reply or null.
RapSheetSummaryScreen* RapSheetSummaryScreen::Create(void*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %c0\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 :: "i"(&CreateBorrowed) : "memory");
}

struct RapSheetSummaryScreen::Lifetime {
    RapSheetSummaryScreen* self;
    void* setup;
    volatile bool baseArmed = false;
    static void Initialize(void* payload) {
        auto& c = *static_cast<Lifetime*>(payload);
        c.self->base.Initialize(c.setup);
        c.baseArmed = true; // Native546679, before table publication546681.
        static_cast<volatile RapSheetSummaryScreen*>(c.self)->base.table = ScreenTable();
        PublishFields(c.self);
        c.baseArmed = false;
    }
    static void ReleaseBase(void* payload) {
        auto& c = *static_cast<Lifetime*>(payload);
        if (c.baseArmed) {
            c.baseArmed = false;
            c.self->base.Destroy();
        }
    }
};

// Native546650..54669F,80bytes; early setup value, base credit, held self reply.
RapSheetSummaryScreen* NFS_THISCALL RapSheetSummaryScreen::Construct(
    RapSheetSummaryScreen* self, void* setup) {
    Lifetime c{self, setup};
    platform::RunWithRuntimeCleanup(Lifetime::Initialize, Lifetime::ReleaseBase, &c);
    return self;
}

// Native5466C0..5466CA: publish the derived table before accepted base destruction.
void NFS_THISCALL RapSheetSummaryScreen::DestroyEntry(RapSheetSummaryScreen* self) {
    static_cast<volatile RapSheetSummaryScreen*>(self)->base.table = ScreenTable();
    self->base.Destroy();
}

RapSheetSummaryScreen* RapSheetSummaryScreen::DeleteFromFlags(
    RapSheetSummaryScreen* self, const volatile unsigned char& flags) {
    DestroyEntry(self);
    if ((flags & 1u) != 0) ::nfs::memory::runtime::Release(self);
    return self;
}

// Native5466A0..5466BD,30bytes; held self, late original S4 BYTE, RET4.
RapSheetSummaryScreen* NFS_THISCALL RapSheetSummaryScreen::Delete(RapSheetSummaryScreen*, unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %c0\n\t"
                 "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 :: "i"(&DeleteFromFlags) : "memory");
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x00571020, nfs::frontend::RapSheetSummaryScreen::Create);
NFS_DIAGNOSTIC_CODE(0x00571020, nfs::frontend::RapSheetSummaryScreen::Create);
NFS_BIND_CODE(0x00546650, nfs::frontend::RapSheetSummaryScreen::Construct);
NFS_DIAGNOSTIC_CODE(0x00546650, nfs::frontend::RapSheetSummaryScreen::Construct);
NFS_BIND_CODE(0x005466c0, nfs::frontend::RapSheetSummaryScreen::DestroyEntry);
NFS_DIAGNOSTIC_CODE(0x005466c0, nfs::frontend::RapSheetSummaryScreen::DestroyEntry);
NFS_BIND_CODE(0x005466a0, nfs::frontend::RapSheetSummaryScreen::Delete);
NFS_DIAGNOSTIC_CODE(0x005466a0, nfs::frontend::RapSheetSummaryScreen::Delete);
