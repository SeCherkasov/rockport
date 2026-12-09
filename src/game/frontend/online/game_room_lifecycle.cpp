#include "game/frontend/screens/owned_dialog_session.h"
#include "game/net/rooms/lobbycore.h"
#include "game/thread/cooperative_timers.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/manager/manager.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/online/game_room_screen_detail.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/unreferenced/objects.h"


namespace nfs::frontend {

void* SingletonAt9b4c08();
}

namespace nfs::net {
void NFS_THISCALL DrainLocked_794860(void* self);
void NFS_THISCALL StorePair_78bad0(void* self, unsigned first, unsigned second);
}

namespace nfs::sweep04 {
void* GetSingleton_79a9e0();
}
namespace nfs::sweep13 {
void* GetSingleton_79bac0();
}
namespace nfs::sweep17 {
int SendMessage_838360(void* self, void* key, unsigned kind, void* done, void* context);
}


#include "platform/runtime_cleanup.h"
namespace nfs::frontend {
namespace {
template<class T> volatile T& At(void* p, unsigned n) { typedef T Alias __attribute__((may_alias)); return *reinterpret_cast<volatile Alias*>(static_cast<unsigned char*>(p)+n); }
template<class T> volatile T& Global(unsigned p) { typedef T Alias __attribute__((may_alias)); return *reinterpret_cast<volatile Alias*>(p); }
using Dtor5558f0SessionFn = void*();
using Dtor5558f0SendFn = int(void* session, void* channel, unsigned kind,
                             void* first, void* second);
using Dtor5558f0DismissFn = void(void* dialog);
using Dtor5558f0InstanceFn = void*();
using Dtor5558f0PairFn = void NFS_THISCALL(void* self, unsigned first,
                                           unsigned second);
using Dtor5558f0PlainFn = void NFS_THISCALL(void* self);

}
void OnlineGameRoomScreen::ReleaseServices() {
    void* const self = this;

    auto* const fields = static_cast<volatile OnlineGameRoomScreen*>(this);
    fields->base.table = NFS_AT(rdata_0089EC68, 0x10);
    if (((At<unsigned>(NFS_OBJ(bss_0091CF90, .field_00), 0x12c) >> 6) & 1u) == 0) {
        void* const state = ::nfs::Named<Dtor5558f0SessionFn>(&::nfs::frontend::SingletonAt9b4c08)();
        void* const session = At<void*>(state, 0xf8);
        if (session != nullptr) {
            for (int i = 0; i < Global<int>(NFS_AT(bss_0091C1A8)); ++i) {
                ::nfs::Named<Dtor5558f0SendFn>(&::nfs::sweep17::SendMessage_838360)(
                    session, Global<void*>(NFS_AT(bss_0091C1AC) + 4u * i), 2, nullptr,
                    nullptr);
            }
        }
        void** cursor = ::nfs::OpaqueAt<void*>(NFS_AT(bss_0091C1AC));
        void** const end = ::nfs::Opaque(cursor + sizeof(copy::Bss_0091C1AC) / sizeof(*cursor));
        do {
            ::nfs::memory::runtime::Release(*cursor);
            *cursor = nullptr;
            ++cursor;
        } while (cursor < end);
        Global<int>(NFS_AT(bss_0091C1A8)) = 0;
    }
    void* const dialog = static_cast<volatile OnlineGameRoomScreen*>(self)->dialog;
    if (dialog != nullptr) {
        ::nfs::frontend::OwnedDialogSession::Dismiss(dialog);
        static_cast<volatile OnlineGameRoomScreen*>(self)->dialog = nullptr;
    }
    if (At<int>(NFS_OBJ(bss_0091CF90, .field_00), 0x19c) >= 2) {
        ::nfs::Named<Dtor5558f0PairFn>(&::nfs::net::StorePair_78bad0)(
            ::nfs::Named<Dtor5558f0InstanceFn>(&::nfs::sweep04::GetSingleton_79a9e0)(), 0, 0);
        ::nfs::CodeAt<Dtor5558f0PairFn>(0x00790970u)(
            ::nfs::Named<Dtor5558f0InstanceFn>(&::nfs::sweep13::GetSingleton_79bac0)(), 0, 0);
        ::nfs::Named<Dtor5558f0PlainFn>(&::nfs::net::DrainLocked_794860)(
            ::nfs::net::LobbyCore::Global());
    }
    NFS_OBJ(bss_0091CA98) = 0;
    At<unsigned char>(NFS_OBJ(bss_0091CF90, .field_00), 0x16c) = 0;
    Global<unsigned>(NFS_AT(bss_0091CA78)) = 0;
    ::nfs::thread::CooperativeTimers::Remove(reinterpret_cast<::nfs::thread::CooperativeTimers::Callback*>(CodeAddress(0x0054af60u)));

}
void OnlineGameRoomScreen::ReleaseBase(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    if (state.credits != 0) { state.credits = 0; state.screen->base.Destroy(); }
}
void OnlineGameRoomScreen::ReleaseRows(void* payload) {
    static_cast<Construction*>(payload)->screen->rows.Destroy();
}
void OnlineGameRoomScreen::ReleaseConstruction(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    if (state.credits == 2) {
        state.credits = 1;
        platform::RunWithRuntimeCleanup(ReleaseRows, ReleaseBase, &state);
    }
    ReleaseBase(&state);
}
OnlineGameRoomScreen* OnlineGameRoomScreen::Initialize(void* volatile& setup) {
    Construction state{this, &setup};
    platform::RunWithRuntimeCleanup(ConstructBody, ReleaseConstruction, &state);
    return this;
}
void OnlineGameRoomScreen::DestroyBody(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    state.screen->ReleaseServices();
    ReleaseConstruction(&state);
}
void OnlineGameRoomScreen::Destroy() {
    Construction state{this, nullptr, 2};
    platform::RunWithRuntimeCleanup(DestroyBody, ReleaseConstruction, &state);
}
OnlineGameRoomScreen* OnlineGameRoomScreen::Delete(const volatile unsigned& flags) {
    Destroy();
    if ((*reinterpret_cast<const volatile unsigned char*>(&flags) & 1u) != 0)
        memory::runtime::Release(this);
    return this;
}
struct OnlineGameRoomScreen::Allocation {
    void* const volatile* setup;
    OnlineGameRoomScreen* block = nullptr;
    OnlineGameRoomScreen* result = nullptr;
    bool armed = false;
};
void OnlineGameRoomScreen::AllocateBody(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    state.block = static_cast<OnlineGameRoomScreen*>(memory::runtime::Allocate(sizeof(OnlineGameRoomScreen)));
    state.armed = true;
    if (state.block != nullptr) {
        void* constructorSetup = *state.setup;
        state.result = state.block->Initialize(constructorSetup);
    }
    state.armed = false;
}
void OnlineGameRoomScreen::ReleaseAllocation(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    if (state.armed) {
        state.armed = false;
        ::nfs::memory::runtime::Release(state.block);
    }
}
OnlineGameRoomScreen* OnlineGameRoomScreen::Create(void* const volatile& setup) {
    Allocation state{&setup};
    platform::RunWithRuntimeCleanup(AllocateBody, ReleaseAllocation, &state);
    return state.result;
}
} // namespace nfs::frontend
