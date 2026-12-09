#include "game/memory/runtime_memory.h"
#include "game/memory/pools/pooled_list_nodes.h"
#include "game/frontend/legacy/feplayercardb.h"
#include "game/containers/linked_list.h"
#include "game/frontend/screens/car_part_browser_screen.h"

#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/unreferenced/objects.h"

namespace nfs::frontend {
namespace {
template<class T>
volatile T& Field(const void* object, unsigned offset) {
    return *reinterpret_cast<volatile T*>(reinterpret_cast<unsigned>(object) + offset);
}

template<class T>
volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}

struct RingCredits {
    CarPartBrowserScreen* screen;
    volatile int stage = -1;
};

void ReleaseRemaining(void* payload);

void ReleaseCredit(void* payload) {
    auto& state = *static_cast<RingCredits*>(payload);
    const int stage = state.stage;
    state.stage = stage - 1;
    if (stage == 0) {
        state.screen->base.Destroy();
        return;
    }
    constexpr unsigned offsets[] = {0x2c, 0x38, 0x44, 0x50, 0x5c, 0x68};
    const unsigned offset = offsets[stage - 1];
    if (stage == 6) {
        reinterpret_cast<containers::RingLinks*>(
            reinterpret_cast<unsigned>(state.screen) + offset)->ClearPooled();
        return;
    }
    reinterpret_cast<containers::RingLinks*>(
        reinterpret_cast<unsigned>(state.screen) + offset)->ClearRuntimeNodes();
}

void ReleaseRemaining(void* payload) {
    auto& state = *static_cast<RingCredits*>(payload);
    if (state.stage >= 0) {
        platform::RunWithRuntimeCleanup(ReleaseCredit, ReleaseRemaining, payload);
    }
}

void InitializeHead(volatile BrowserRing& ring) {
    auto* const sentinel = reinterpret_cast<BrowserNode*>(
        const_cast<BrowserRing*>(&ring));
    ring.first = sentinel;
    ring.last = sentinel;
}

struct Construction {
    RingCredits credits;
    void* setup;
};

void Construct(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    auto* const self = state.credits.screen;
    auto* const fields = static_cast<volatile CarPartBrowserScreen*>(self);
    self->base.Initialize(state.setup);
    fields->base.table = NFS_AT(rdata_008B7F44, 0xc);
    state.credits.stage = 0;
    InitializeHead(fields->cars);
    InitializeHead(fields->carOptions);
    InitializeHead(fields->lookupOptions);
    InitializeHead(fields->partOptions);
    InitializeHead(fields->unk_5c);
    InitializeHead(fields->parts);
    fields->scrollStep = 1;
    void* const settings = Global<void*>(NFS_AT(bss_0091CF90));
    state.credits.stage = 6;
    using Mode = void NFS_THISCALL(void*, int);
    CodeAt<Mode>(0x0056dbe0u)(settings, 0xb);
    void* const freshSettings = Global<void*>(NFS_AT(bss_0091CF90));
    void* const database = reinterpret_cast<void*>(
        reinterpret_cast<unsigned>(Field<void*>(freshSettings, 0x10)) + 0x414u);
    using CarAt = int* NFS_THISCALL(void*, int);
    using Allocate = void*(unsigned);
    auto* const head = reinterpret_cast<BrowserNode*>(&self->cars);
    for (int index = 0; index < 200; ++index) {
        int* const car = CodeAt<CarAt>(0x0056ecf0u)(database, index);
        if (Field<int>(car, 0) == -1) {
            continue;
        }
        auto* const node = static_cast<BrowserNode*>(::nfs::memory::runtime::Allocate(0xc));
        if (node != nullptr) {
            static_cast<volatile BrowserNode*>(node)->carHandle = Field<unsigned>(car, 0);
        }
        BrowserNode* const previous = fields->cars.last;
        static_cast<volatile BrowserNode*>(previous)->next = node;
        fields->cars.last = node;
        static_cast<volatile BrowserNode*>(node)->previous = previous;
        static_cast<volatile BrowserNode*>(node)->next = head;
    }
    using Sort = void NFS_THISCALL(void*, unsigned);
    CodeAt<Sort>(0x00462830u)(&self->cars, CodeAddress(0x007a74b0u));
    void* const record = static_cast<FEPlayerCarDB*>(database)->ClaimWideRow();
    BrowserNode* const first = fields->cars.first;
    fields->customizationRecord = record;
    fields->currentCar = first;
    self->RefreshCar();
    self->BuildFilterLists();
    self->RebuildPartList();
    self->RefreshPartInfo();
    state.credits.stage = -1;
}

void ReleaseConstruction(void* payload) {
    ReleaseRemaining(&static_cast<Construction*>(payload)->credits);
}

using Free = void(void*);

void Drain(volatile BrowserRing& ring, BrowserNode* node, Free* release) {
    auto* const sentinel = reinterpret_cast<BrowserNode*>(const_cast<BrowserRing*>(&ring));
    while (node != sentinel) {
        auto* const fields = static_cast<volatile BrowserNode*>(node);
        BrowserNode* const next = fields->next;
        BrowserNode* const previous = fields->previous;
        static_cast<volatile BrowserNode*>(previous)->next = next;
        static_cast<volatile BrowserNode*>(next)->previous = previous;
        release(node);
        node = ring.first;
    }
}

void DestroyScreen(void* payload) {
    auto& state = *static_cast<RingCredits*>(payload);
    auto* const self = state.screen;
    auto* const fields = static_cast<volatile CarPartBrowserScreen*>(self);
    fields->base.table = NFS_AT(rdata_008B7F44, 0xc);
    void* const record = fields->customizationRecord;
    Field<unsigned char>(record, 0x194) = 0xff;
    BrowserNode* const first = fields->parts.first;
    state.stage = 5;
    Drain(fields->parts, first, &memory::PooledListNodes::Release);
    Free* const release = CodeAt<Free>(0x00652b00u);
    Drain(fields->unk_5c, fields->unk_5c.first, release);
    Drain(fields->partOptions, fields->partOptions.first, release);
    Drain(fields->lookupOptions, fields->lookupOptions.first, release);
    Drain(fields->carOptions, fields->carOptions.first, release);
    Drain(fields->cars, fields->cars.first, release);
    state.stage = -1;
    self->base.Destroy();
}

struct Allocation {
    void* const& setupArgument;
    CarPartBrowserScreen* volatile block = nullptr;
    CarPartBrowserScreen* result = nullptr;
    volatile bool armed = false;
};

void ReleaseAllocation(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    if (state.armed) {
        state.armed = false;
        using Cleanup = void(void*, const void*, unsigned);
        ::nfs::memory::runtime::Release(state.block);
    }
}

void AllocateScreen(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    using Allocate = void*(unsigned);
    state.block = static_cast<CarPartBrowserScreen*>(::nfs::memory::runtime::Allocate(0x80));
    CarPartBrowserScreen* const block = state.block;
    state.armed = true;
    if (block != nullptr) {
        void* const setup = static_cast<void* const volatile&>(state.setupArgument);
        state.result = block->Initialize(setup);
    }
    state.armed = false;
}
}  // namespace

CarPartBrowserScreen* CarPartBrowserScreen::Create(void* const& setupArgument) {
    Allocation state{setupArgument};
    platform::RunWithRuntimeCleanup(AllocateScreen, ReleaseAllocation, &state);
    return state.result;
}

CarPartBrowserScreen* CarPartBrowserScreen::Initialize(void* setup) {
    Construction state{{this}, setup};
    platform::RunWithRuntimeCleanup(Construct, ReleaseConstruction, &state);
    return this;
}

void CarPartBrowserScreen::Destroy() {
    RingCredits state{this};
    platform::RunWithRuntimeCleanup(DestroyScreen, ReleaseRemaining, &state);
}

}  // namespace nfs::frontend
