#include "game/frontend/garage/state_storage.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/garage/carcustomizemanager.h"
#include "game/frontend/garage/customize_screen.h"
#include "game/frontend/screens/customize_sub_screen.h"

#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/unreferenced/objects.h"

namespace nfs::frontend {
namespace {
using Plain = void NFS_THISCALL(void*);

struct Construction {
    CustomizeSubScreen* screen;
    void* setup;
    volatile bool armed = false;
};

void ReleaseConstruction(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    if (state.armed) {
        state.armed = false;
        reinterpret_cast<CustomizeScreen*>(state.screen)->Destroy();
    }
}

void Construct(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    auto* const self = state.screen;
    reinterpret_cast<CustomizeScreen*>(self)->Initialize(state.setup);
    state.armed = true;
    static_cast<volatile CustomizeSubScreen*>(self)->menu.base.table = NFS_AT(rdata_008B8054);
    self->firstSelectionWord = 0;
    self->secondSelectionWord = 0;
    self->captionHash = 0;
    self->BuildCategories();
    static_cast<CarCustomizeManager*>(reinterpret_cast<void*>(NFS_AT(carCustomizationStorage)))->RefreshGarage();
    state.armed = false;
}

struct Allocation {
    void* const& setupArgument;
    CustomizeSubScreen* volatile block = nullptr;
    CustomizeSubScreen* result = nullptr;
    volatile bool armed = false;
};

void ReleaseAllocation(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    if (state.armed) {
        state.armed = false;
        ::nfs::memory::runtime::Release(state.block);
    }
}

void AllocateScreen(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    state.block = static_cast<CustomizeSubScreen*>(::nfs::memory::runtime::Allocate(0x1b4));
    CustomizeSubScreen* const block = state.block;
    state.armed = true;
    if (block != nullptr) {
        void* const setup = static_cast<void* const volatile&>(state.setupArgument);
        state.result = block->Initialize(setup);
    }
    state.armed = false;
}
}  // namespace

CustomizeSubScreen* CustomizeSubScreen::Create(void* const& setup) {
    Allocation state{setup};
    platform::RunWithRuntimeCleanup(AllocateScreen, ReleaseAllocation, &state);
    return state.result;
}

CustomizeSubScreen* CustomizeSubScreen::Initialize(void* setup) {
    Construction state{this, setup};
    platform::RunWithRuntimeCleanup(Construct, ReleaseConstruction, &state);
    return this;
}

void* NFS_THISCALL CustomizeSubScreen::DestroyEntry(CustomizeSubScreen* self) {
    static_cast<volatile CustomizeSubScreen*>(self)->menu.base.table = NFS_AT(rdata_008B7DF8, 0x50);
    *reinterpret_cast<volatile unsigned*>(self->heatMeter) = NFS_AT(rdata_008B7240, 4);
    return reinterpret_cast<void*>(self->menu.Destroy());
}

void CustomizeSubScreen::Destroy() {
    (void)DestroyEntry(this);
}

}  // namespace nfs::frontend
