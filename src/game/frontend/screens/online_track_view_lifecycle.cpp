#include "game/frontend/screens/online_track_view_screen.h"

#include "core/hook.h"
#include "game/memory/runtime_memory.h"
#include "platform/runtime_cleanup.h"
#include "game/runtime/original_data/objects.h"

namespace nfs::frontend {
namespace {
unsigned ScreenTable() { return NFS_AT(rdata_0089EFF8); }
struct TrackViewCreation {
    void* const volatile& setup;
    OnlineTrackViewScreen* volatile storage = nullptr;
    OnlineTrackViewScreen* result = nullptr;
    volatile bool armed = false;
    static void Construct(void* payload) {
        auto& c = *static_cast<TrackViewCreation*>(payload);
        auto* const storage = static_cast<OnlineTrackViewScreen*>(
            ::nfs::memory::runtime::Allocate(0x114));
        c.storage = storage;
        c.armed = true; // Native561DC8 credits even a null allocation.
        if (storage != nullptr) {
            void* const setup = c.setup; // Original public S4, after allocation.
            c.result = OnlineTrackViewScreen::Construct(storage, setup);
        }
        c.armed = false;
    }
    static void ReleaseUnfinished(void* payload) {
        auto& c = *static_cast<TrackViewCreation*>(payload);
        if (c.armed) {
            c.armed = false;
            ::nfs::memory::runtime::Release(c.storage);
        }
    }
};
}  // namespace

OnlineTrackViewScreen* OnlineTrackViewScreen::CreateBorrowed(void* const volatile& setup) {
    TrackViewCreation c{setup};
    platform::RunWithRuntimeCleanup(TrackViewCreation::Construct,
                                    TrackViewCreation::ReleaseUnfinished, &c);
    return c.result;
}

// Native561DA0..561DFD,94bytes; cdecl1/bareRET/full constructor reply or null.
OnlineTrackViewScreen* OnlineTrackViewScreen::Create(void*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %c0\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 :: "i"(&CreateBorrowed) : "memory");
}

struct OnlineTrackViewScreen::Lifetime {
    OnlineTrackViewScreen* self;
    void* setup;
    volatile bool baseArmed = false;
    static void Initialize(void* payload) {
        auto& c = *static_cast<Lifetime*>(payload);
        c.self->base.Initialize(c.setup);
        c.baseArmed = true; // Native55F089, before table publication55F091.
        static_cast<volatile OnlineTrackViewScreen*>(c.self)->base.base.table = ScreenTable();
        Refresh(c.self);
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

// Native55F060..55F0AF,80bytes; early setup value, base credit, held self reply.
OnlineTrackViewScreen* NFS_THISCALL OnlineTrackViewScreen::Construct(
    OnlineTrackViewScreen* self, void* setup) {
    Lifetime c{self, setup};
    platform::RunWithRuntimeCleanup(Lifetime::Initialize, Lifetime::ReleaseBase, &c);
    return self;
}

// Native55F0D0..55F0DA: publish the derived table before accepted base destruction.
void NFS_THISCALL OnlineTrackViewScreen::DestroyEntry(OnlineTrackViewScreen* self) {
    static_cast<volatile OnlineTrackViewScreen*>(self)->base.base.table = ScreenTable();
    self->base.Destroy();
}

OnlineTrackViewScreen* OnlineTrackViewScreen::DeleteFromFlags(
    OnlineTrackViewScreen* self, const volatile unsigned char& flags) {
    DestroyEntry(self);
    if ((flags & 1u) != 0) ::nfs::memory::runtime::Release(self);
    return self;
}

// Native55F0B0..55F0CD,30bytes; held self, late original S4 BYTE, RET4.
OnlineTrackViewScreen* NFS_THISCALL OnlineTrackViewScreen::Delete(OnlineTrackViewScreen*, unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %c0\n\t"
                 "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 :: "i"(&DeleteFromFlags) : "memory");
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x00561da0, nfs::frontend::OnlineTrackViewScreen::Create);
NFS_DIAGNOSTIC_CODE(0x00561da0, nfs::frontend::OnlineTrackViewScreen::Create);
NFS_BIND_CODE(0x0055f060, nfs::frontend::OnlineTrackViewScreen::Construct);
NFS_DIAGNOSTIC_CODE(0x0055f060, nfs::frontend::OnlineTrackViewScreen::Construct);
NFS_BIND_CODE(0x0055f0d0, nfs::frontend::OnlineTrackViewScreen::DestroyEntry);
NFS_DIAGNOSTIC_CODE(0x0055f0d0, nfs::frontend::OnlineTrackViewScreen::DestroyEntry);
NFS_BIND_CODE(0x0055f0b0, nfs::frontend::OnlineTrackViewScreen::Delete);
NFS_DIAGNOSTIC_CODE(0x0055f0b0, nfs::frontend::OnlineTrackViewScreen::Delete);
