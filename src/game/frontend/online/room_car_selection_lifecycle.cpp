#include "game/net/sessions/online_manager_storage.h"
#include "game/net/accounts/persona_record_cache.h"
#include "game/frontend/online/room_car_selection_detail.h"
#include "game/memory/runtime_memory.h"
#include "platform/runtime_cleanup.h"

namespace nfs::sweep13 { void* GetSingleton_79bac0(); }

namespace nfs::frontend {
using namespace room_car_detail;

struct OnlineRoomCarSelection::Lifetime {
    OnlineRoomCarSelection* screen;
    void* setup;
    int stage;
};

void OnlineRoomCarSelection::ReleaseStage(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    auto* const screen = state.screen;
    switch (state.stage--) {
    case 5: screen->thirdStat.Destroy(); break;
    case 4: screen->secondStat.Destroy(); break;
    case 3: screen->firstStat.Destroy(); break;
    case 2: screen->choices.Destroy(); break;
    case 1: screen->ClearCars(); break;
    case 0: screen->base.Destroy(); break;
    }
}

void OnlineRoomCarSelection::Unwind(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    while (state.stage >= 0) {
        // If a destructor raises, the remaining native credits still unwind.
        platform::RunWithRuntimeCleanup(ReleaseStage, Unwind, &state);
    }
}

void OnlineRoomCarSelection::ConstructBody(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    auto* const screen = state.screen;
    auto* const fields = static_cast<volatile OnlineRoomCarSelection*>(screen);
    screen->base.Initialize(state.setup);
    fields->base.table = NFS_AT(rdata_0089E8B8);
    state.stage = 0;
    fields->cars.next = &screen->cars;
    fields->cars.previous = &screen->cars;
    state.stage = 1;
    screen->choices.Initialize(fields->base.packageName, nullptr, nullptr, 1, 1, 0, 1);
    state.stage = 2;
    screen->firstStat.Initialize();
    state.stage = 3;
    screen->secondStat.Initialize();
    state.stage = 4;
    screen->thirdStat.Initialize();
    state.stage = 5;
    net::PersonaRecordCache::BeginSessionChanges(sweep13::GetSingleton_79bac0());
    fields->database = static_cast<unsigned char*>(At<void*>(Settings(), 0x10)) + 0x414;
    screen->Setup();
    state.stage = -1;
}

OnlineRoomCarSelection* OnlineRoomCarSelection::Initialize(void* setup) {
    Lifetime state{this, setup, -1};
    platform::RunWithRuntimeCleanup(ConstructBody, Unwind, &state);
    return this;
}

void OnlineRoomCarSelection::DestroyBody(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    auto* const screen = state.screen;
    auto* const fields = static_cast<volatile OnlineRoomCarSelection*>(screen);
    fields->base.table = NFS_AT(rdata_0089E8B8);
    void* const package = Global<void*>(NFS_AT(data_008F32B0));
    state.stage = 5;
    QueueReturn(package);
    if (Global<unsigned>(NFS_AT(onlineManagerStorage)) != 0) {
        using End = void NFS_THISCALL(void*);
        ::nfs::net::PersonaRecordCache::FinishSessionChanges(sweep13::GetSingleton_79bac0());
    }
    screen->thirdStat.Destroy();
    screen->secondStat.Destroy();
    screen->firstStat.Destroy();
    state.stage = 1;
    screen->choices.Destroy();
    screen->ClearCars();
    state.stage = -1;
    screen->base.Destroy();
}

void OnlineRoomCarSelection::Destroy() {
    Lifetime state{this, nullptr, -1};
    platform::RunWithRuntimeCleanup(DestroyBody, Unwind, &state);
}

OnlineRoomCarSelection* OnlineRoomCarSelection::Delete(const volatile unsigned& flags) {
    Destroy();
    if ((flags & 1u) != 0) memory::runtime::Release(this);
    return this;
}

struct OnlineRoomCarSelection::Factory {
    void* const volatile* setup;
    OnlineRoomCarSelection* allocation;
    OnlineRoomCarSelection* result;
    bool credited;
};

void OnlineRoomCarSelection::ReleaseAllocation(void* payload) {
    auto& state = *static_cast<Factory*>(payload);
    if (state.credited) {
        state.credited = false;
        // Native placement-delete descriptor at 871322, not an owned screen.
        ::nfs::memory::runtime::Release(state.allocation);
    }
}

void OnlineRoomCarSelection::CreateBody(void* payload) {
    auto& state = *static_cast<Factory*>(payload);
    state.allocation = static_cast<OnlineRoomCarSelection*>(
        memory::runtime::Allocate(sizeof(OnlineRoomCarSelection)));
    state.credited = true;
    if (state.allocation != nullptr) {
        // The caller's setup cell is read after allocation, as at 563BC2.
        state.result = state.allocation->Initialize(*state.setup);
    } else {
        state.result = nullptr;
    }
    state.credited = false;
}

OnlineRoomCarSelection* OnlineRoomCarSelection::Create(void* const volatile& setup) {
    Factory state{&setup, nullptr, nullptr, false};
    platform::RunWithRuntimeCleanup(CreateBody, ReleaseAllocation, &state);
    return state.result;
}
} // namespace nfs::frontend
