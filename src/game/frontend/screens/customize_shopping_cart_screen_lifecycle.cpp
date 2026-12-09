#include "game/memory/runtime_memory.h"
#include "game/frontend/screens/customize_shopping_cart_screen.h"

#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/unreferenced/objects.h"

namespace nfs::frontend {
namespace {
struct Construction {
    CustomizeShoppingCartScreen* screen;
    void* setup;
    volatile int stage = -1;
};
void ReleaseRemaining(void*);
void ReleaseCredit(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    const int stage = state.stage;
    state.stage = stage - 1;
    if (stage == 1) state.screen->heatMeter.Initialize();
    else if (stage == 0) state.screen->menu.Destroy();
}
void ReleaseRemaining(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    // RuntimeCleanup invokes the continuation on normal return as well.
    if (state.stage >= 0)
        platform::RunWithRuntimeCleanup(ReleaseCredit, ReleaseRemaining, payload);
}
void Construct(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    auto* const self = state.screen;
    auto* const fields = static_cast<volatile CustomizeShoppingCartScreen*>(self);
    self->menu.Initialize(state.setup);
    fields->menu.table = NFS_AT(rdata_008B7D3C);
    fields->heatMeter.table = NFS_AT(rdata_008B7240, 4);
    fields->heatMeter.minimumWord = 0;
    fields->heatMeter.maximumWord = 0x3f800000u;
    fields->heatMeter.valueWord = 0;
    fields->heatMeter.targetWord = 0;
    fields->heatMeter.previousTargetWord = 0;
    fields->heatMeter.unk_18 = 5;
    fields->heatMeter.unk_1c = 0;
    fields->heatMeter.indicatorObject = nullptr;
    state.stage = 0;
    fields->heatMeter.unk_24 = 0;
    fields->heatMeter.unk_28 = 0;
    fields->heatMeter.unk_2c = 0;
    fields->heatMeter.unk_30 = 0;
    fields->heatMeter.unk_34 = 0;
    fields->heatMeter.unk_38 = 0;
    fields->heatMeter.unk_3c = 0;
    fields->heatMeter.unk_40 = 0;
    fields->heatMeter.unk_44 = 0;
    fields->heatMeter.unk_48 = 0;
    fields->menu.pageNavigation = 0;
    void* const settings = *reinterpret_cast<void* const volatile*>(NFS_AT(bss_0091CF90));
    const unsigned char flags = *reinterpret_cast<const volatile unsigned char*>(
        static_cast<unsigned char*>(settings) + 0x12c);
    state.stage = 1;
    fields->menu.visibleCount = ((flags & 1u) != 0 ||
        *reinterpret_cast<const volatile unsigned char*>(NFS_AT(bss_009B9E8D)) != 0) ? 4 : 6;
    self->Refresh();
    state.stage = -1;
}
struct Allocation {
    void* const& setup;
    CustomizeShoppingCartScreen* volatile block = nullptr;
    volatile bool armed = false;
};
void ReleaseAllocation(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    if (state.armed) {
        state.armed = false;
        ::nfs::memory::runtime::Release(state.block);
    }
}
void AllocateAndConstruct(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    state.block = static_cast<CustomizeShoppingCartScreen*>(::nfs::memory::runtime::Allocate(0x174));
    state.armed = true;
    if (state.block != nullptr) {
        void* const setup = static_cast<void* const volatile&>(state.setup);
        state.block->Initialize(setup);
    }
    state.armed = false;
}
}  // namespace
CustomizeShoppingCartScreen* CustomizeShoppingCartScreen::Initialize(void* setup) {
    Construction state{this, setup};
    platform::RunWithRuntimeCleanup(Construct, ReleaseRemaining, &state);
    return this;
}
CustomizeShoppingCartScreen* NFS_THISCALL
CustomizeShoppingCartScreen::DestroyEntry(CustomizeShoppingCartScreen* self) {
    auto* const fields = static_cast<volatile CustomizeShoppingCartScreen*>(self);
    fields->menu.table = NFS_AT(rdata_008B7D3C);
    fields->heatMeter.table = NFS_AT(rdata_008B7240, 4);
    self->menu.Destroy();
    // Preserve the port reply; the native destructor tail does not specify EAX.
    return self;
}

void CustomizeShoppingCartScreen::Destroy() {
    (void)DestroyEntry(this);
}
CustomizeShoppingCartScreen* CustomizeShoppingCartScreen::Create(void* setup) { return CreateArgument(setup); }
CustomizeShoppingCartScreen* CustomizeShoppingCartScreen::CreateArgument(void* const& setup) {
    Allocation state{setup};
    platform::RunWithRuntimeCleanup(AllocateAndConstruct, ReleaseAllocation, &state);
    return state.block;
}
}  // namespace nfs::frontend
