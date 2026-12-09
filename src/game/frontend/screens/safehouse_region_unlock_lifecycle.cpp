#include "game/frontend/screens/safehouse_region_unlock_screen.h"

#include "core/hook.h"
#include "game/file/archives/stream_pack_lifetime.h"
#include "game/memory/runtime_memory.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::frontend {
namespace {
unsigned ScreenTable() { return NFS_AT(rdata_0089C3F8, 4); }
struct RegionUnlockCreation {
    void* const volatile& setup;
    SafehouseRegionUnlockScreen* volatile storage = nullptr;
    SafehouseRegionUnlockScreen* result = nullptr;
    volatile bool armed = false;
    static void Construct(void* payload) {
        auto& c = *static_cast<RegionUnlockCreation*>(payload);
        auto* const storage = static_cast<SafehouseRegionUnlockScreen*>(
            ::nfs::memory::runtime::Allocate(0x70));
        c.storage = storage;
        c.armed = true; // Allocation credit includes null, as in native5714C5.
        if (storage != nullptr) {
            void* const setup = c.setup; // Original public S4, after allocation.
            c.result = SafehouseRegionUnlockScreen::Construct(storage, setup);
        }
        c.armed = false;
    }
    static void ReleaseUnfinished(void* payload) {
        auto& c = *static_cast<RegionUnlockCreation*>(payload);
        if (c.armed) {
            c.armed = false;
            ::nfs::memory::runtime::Release(c.storage);
        }
    }
};
}  // namespace

SafehouseRegionUnlockScreen* SafehouseRegionUnlockScreen::CreateBorrowed(
    void* const volatile& setup) {
    RegionUnlockCreation c{setup};
    platform::RunWithRuntimeCleanup(RegionUnlockCreation::Construct,
                                    RegionUnlockCreation::ReleaseUnfinished, &c);
    return c.result;
}

// Native5714A0..5714FA,91bytes; cdecl1/bareRET/full constructor reply or null.
SafehouseRegionUnlockScreen* SafehouseRegionUnlockScreen::Create(void*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %c0\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 :: "i"(&CreateBorrowed) : "memory");
}

void SafehouseRegionUnlockScreen::InitializeRivals(void* owner) {
    // This constructor inlines the existing streamer's initialization. Retain
    // its native order rather than changing the accepted shared Initialize API.
    auto* const fields = static_cast<volatile RapSheetRivalStreamer*>(&rivals);
    fields->table = NFS_AT(rdata_0089C3F8);
    fields->state = 0;
    fields->inRace = 0;
    fields->owner = owner;
    fields->rivalIndex = 0xffffffffu;
    fields->pendingIndex = 0xffffffffu;
    fields->busy = 1;
    fields->memoryReady = 0;
    fields->pendingRequests = 0;
    fields->portrait = nullptr;
    fields->description = nullptr;
    fields->extra = nullptr;
}

void SafehouseRegionUnlockScreen::RequestRivalPack() {
    file::StreamPackLifetime::AcquireTexture(
        reinterpret_cast<const char*>(NFS_AT(rdata_0089C3E4)),
        RapSheetRivalStreamer::PackReady, &rivals, 0);
}

struct SafehouseRegionUnlockScreen::Lifetime {
    SafehouseRegionUnlockScreen* self;
    void* setup;
    volatile int stage = -1;
    static void ReleaseOne(void* payload) {
        auto& c = *static_cast<Lifetime*>(payload);
        const int stage = c.stage;
        c.stage = stage - 1; // Disarm before either cleanup callback.
        if (stage == 1) c.self->rivals.Destroy();
        else if (stage == 0) c.self->base.Destroy();
    }
    static void ReleaseRemaining(void* payload) {
        if (static_cast<Lifetime*>(payload)->stage >= 0)
            platform::RunWithRuntimeCleanup(ReleaseOne, ReleaseRemaining, payload);
    }
    static void Construct(void* payload) {
        auto& c = *static_cast<Lifetime*>(payload);
        c.self->base.Initialize(c.setup);
        static_cast<volatile SafehouseRegionUnlockScreen*>(c.self)->base.table = ScreenTable();
        void* const owner = *static_cast<void* const volatile*>(c.setup);
        c.stage = 0; // Native55B064, before inline streamer fields and Acquire.
        c.self->InitializeRivals(owner);
        c.self->RequestRivalPack();
        c.stage = 1; // Native55B09A, only after the pack request returns.
        Rebind(c.self);
        c.stage = -1;
    }
    static void Destroy(void* payload) {
        auto& c = *static_cast<Lifetime*>(payload);
        static_cast<volatile SafehouseRegionUnlockScreen*>(c.self)->base.table = ScreenTable();
        c.stage = 0; // Native51F656 credits only the base around member cleanup.
        c.self->rivals.Destroy();
        c.stage = -1;
        c.self->base.Destroy();
    }
};

// Native55B020..55B0B8,153bytes; early held setup, fresh setup[0] after base/table.
SafehouseRegionUnlockScreen* NFS_THISCALL SafehouseRegionUnlockScreen::Construct(
    SafehouseRegionUnlockScreen* self, void* setup) {
    asm volatile("" : "+r"(setup) :: "memory");
    Lifetime c{self, setup};
    platform::RunWithRuntimeCleanup(Lifetime::Construct, Lifetime::ReleaseRemaining, &c);
    return self;
}

// Native51F630..51F681,82bytes; table, streamer cleanup, then uncredited base.
void NFS_THISCALL SafehouseRegionUnlockScreen::Destroy(SafehouseRegionUnlockScreen* self) {
    Lifetime c{self, nullptr};
    platform::RunWithRuntimeCleanup(Lifetime::Destroy, Lifetime::ReleaseRemaining, &c);
}

SafehouseRegionUnlockScreen* SafehouseRegionUnlockScreen::DeleteFromFlags(
    SafehouseRegionUnlockScreen* self, const volatile unsigned char& flags) {
    Destroy(self);
    if ((flags & 1u) != 0) ::nfs::memory::runtime::Release(self);
    return self;
}

// Native5302A0..5302BD,30bytes; heldself, late original flagsS4 BYTE, RET4.
SafehouseRegionUnlockScreen* NFS_THISCALL SafehouseRegionUnlockScreen::Delete(
    SafehouseRegionUnlockScreen*, unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %c0\n\t"
                 "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 :: "i"(&DeleteFromFlags) : "memory");
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x005714a0, nfs::frontend::SafehouseRegionUnlockScreen::Create);
NFS_DIAGNOSTIC_CODE(0x005714a0, nfs::frontend::SafehouseRegionUnlockScreen::Create);
NFS_BIND_CODE(0x0055b020, nfs::frontend::SafehouseRegionUnlockScreen::Construct);
NFS_DIAGNOSTIC_CODE(0x0055b020, nfs::frontend::SafehouseRegionUnlockScreen::Construct);
NFS_BIND_CODE(0x0051f630, nfs::frontend::SafehouseRegionUnlockScreen::Destroy);
NFS_DIAGNOSTIC_CODE(0x0051f630, nfs::frontend::SafehouseRegionUnlockScreen::Destroy);
NFS_BIND_CODE(0x005302a0, nfs::frontend::SafehouseRegionUnlockScreen::Delete);
NFS_DIAGNOSTIC_CODE(0x005302a0, nfs::frontend::SafehouseRegionUnlockScreen::Delete);
