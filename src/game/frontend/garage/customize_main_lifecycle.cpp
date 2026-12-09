#include "game/frontend/garage/state_storage.h"
#include "game/frontend/garage/customization_mode.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/garage/customize_screen.h"
#include "game/frontend/garage/customize_main_screen.h"
#include "game/frontend/garage/player_car_database_snapshot.h"
#include "game/frontend/garage/carcustomizemanager.h"

#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/unreferenced/objects.h"

namespace nfs::frontend {
namespace {
using Mode = void(unsigned, unsigned);
using Word __attribute__((may_alias)) = unsigned;

template <class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
template <class T> volatile T& At(void* base, unsigned offset) {
    return Global<T>(reinterpret_cast<unsigned>(base) + offset);
}

struct Construction {
    CustomizeMainScreen* screen;
    void* record;
    volatile bool armed = false;
};
void ReleaseBase(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    if (state.armed) {
        state.armed = false;
        reinterpret_cast<CustomizeScreen*>(state.screen)->Destroy();
    }
}
void InitializeScreen(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    auto* const self = state.screen;
    auto* const fields = static_cast<volatile CustomizeMainScreen*>(self);
    reinterpret_cast<CustomizeScreen*>(self)->Initialize(state.record);
    fields->menu.base.table = NFS_AT(rdata_008B8054, 0x34);
    fields->unk_1a8 = 0;
    fields->pendingUnlocksWord = 0;
    const unsigned first = Global<Word>(NFS_AT(data_008F5108));
    state.armed = true;
    if (first == 0) {
        Global<unsigned char>(NFS_AT(publishedGarageRideFlag)) = 0;
    }
    const unsigned second = Global<Word>(NFS_AT(bss_0091D3D4));
    CarCustomizeManager::Instance()->LoadPreview(first, reinterpret_cast<void*>(second));
    for (unsigned index = 0; index < 0x39u; ++index) {
        void* const world = Global<void*>(NFS_AT(bss_0091CF90));
        unsigned mode;
        if ((At<unsigned char>(world, 0x12c) & 1u) != 0) {
            mode = ::nfs::frontend::customization_mode::IsBackRoom() != 0 ? 10u : 2u;
        } else {
            const unsigned flags = At<Word>(world, 0x12c);
            mode = (flags & 8u) != 0 && (flags & 0x20u) != 0 ? 4u : 1u;
        }
        CodeAt<Mode>(0x00576410u)(index, mode);
    }
    self->Setup();
    void* const world = Global<void*>(NFS_AT(bss_0091CF90));
    if ((At<unsigned char>(world, 0x12c) & 1u) != 0 ||
        Global<unsigned char>(NFS_AT(bss_009B9E8D)) != 0) {
        PlayerCarDatabaseSnapshot::BeginIfAbsent(
            reinterpret_cast<PlayerCarDatabaseSnapshot*>(world));
    }
    state.armed = false;
}

struct Allocation {
    void* const& record;
    CustomizeMainScreen* volatile block = nullptr;
    CustomizeMainScreen* result = nullptr;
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
    state.block = static_cast<CustomizeMainScreen*>(
        ::nfs::memory::runtime::Allocate(0x1b0));
    CustomizeMainScreen* const block = state.block;
    state.armed = true;
    if (block != nullptr) {
        void* const record = static_cast<void* const volatile&>(state.record);
        state.result = block->Initialize(record);
    }
    state.armed = false;
}
}  // namespace

CustomizeMainScreen* CustomizeMainScreen::Create(void* const& record) {
    Allocation state{record};
    platform::RunWithRuntimeCleanup(AllocateScreen, ReleaseAllocation, &state);
    return state.result;
}

CustomizeMainScreen* CustomizeMainScreen::Initialize(void* record) {
    Construction state{this, record};
    platform::RunWithRuntimeCleanup(InitializeScreen, ReleaseBase, &state);
    return this;
}

void* NFS_THISCALL CustomizeMainScreen::DestroyEntry(CustomizeMainScreen* self) {
    auto* const fields = static_cast<volatile CustomizeMainScreen*>(self);
    fields->menu.base.table = NFS_AT(rdata_008B7DF8, 0x50);
    At<Word>(self->heatBar, 0) = NFS_AT(rdata_008B7240, 4);
    return reinterpret_cast<void*>(self->menu.Destroy());
}

void CustomizeMainScreen::Destroy() {
    (void)DestroyEntry(this);
}

}  // namespace nfs::frontend
