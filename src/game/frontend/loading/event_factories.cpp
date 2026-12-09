#include "game/frontend/loading/events.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"

namespace nfs::frontend {
namespace {
struct Creation {
    void* storage;
    const void* message;
    bool loading;
    volatile bool completed = false;
};
void BuildMessage(void* payload) {
    auto& state = *static_cast<Creation*>(payload);
    if (state.storage != nullptr) {
        if (state.loading) {
            LoadingScreenEvent::Construct(state.storage,
                static_cast<const unsigned*>(state.message)[1]);
        } else {
            FadeScreenEvent::Construct(state.storage,
                static_cast<const unsigned char*>(state.message)[4]);
        }
    }
    state.completed = true;
}
void RetireFailure(void* payload) {
    auto& state = *static_cast<Creation*>(payload);
    // 62d6f0 / 877c60 and 62cb00 / 877b20 account the raw arena block.
    if (!state.completed) message::EventArena::Account(state.storage);
}
}
void LoadingScreenEvent::FromMessage(const unsigned* payload) {
    Creation state{message::EventArena::Allocate(0x10), payload, true};
    platform::RunWithRuntimeCleanup(BuildMessage, RetireFailure, &state);
}
void* FadeScreenEvent::FromMessage(const void* payload) {
    Creation state{message::EventArena::Allocate(0x10), payload, false};
    platform::RunWithRuntimeCleanup(BuildMessage, RetireFailure, &state);
    // The factory's null path returns the advanced cursor, rather than null.
    return state.storage != nullptr ? state.storage : reinterpret_cast<void*>(0x10);
}
}  // namespace nfs::frontend

namespace nfs::message {
void MakeLoadingScreenEvent(const unsigned* payload) {
    frontend::LoadingScreenEvent::FromMessage(payload);
}
}
namespace nfs::init {
void* Make_62cb00(void* payload) {
    return frontend::FadeScreenEvent::FromMessage(payload);
}
}
NFS_BIND_CODE(0x0062d6f0, nfs::message::MakeLoadingScreenEvent);
NFS_DIAGNOSTIC_CODE(0x0062d6f0, nfs::message::MakeLoadingScreenEvent);
NFS_BIND_CODE(0x0062cb00, nfs::init::Make_62cb00);
NFS_DIAGNOSTIC_CODE(0x0062cb00, nfs::init::Make_62cb00);
