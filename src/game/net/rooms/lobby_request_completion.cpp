#include "game/net/rooms/lobbycore.h"
#include "game/net/sessions/pending_request.h"
#include "game/memory/runtime_memory.h"
#include "core/hook.h"

namespace nfs::net {
namespace {
using CompletionCallback = void(void* result, void* context);
// Only the request's callback prefix is observed here, not its complete size.
struct __attribute__((may_alias)) CompletionRequestPrefix {
    unsigned char unk_00[0x18];
    CompletionCallback* callback_18;
    void* context_1c;
};
static_assert(offsetof(CompletionRequestPrefix, callback_18) == 0x18);
static_assert(offsetof(CompletionRequestPrefix, context_1c) == 0x1c);
} // namespace

void LobbyCore::CompletePendingRequest(void*, void* result) {
    LobbyCore* const owner = Global();
    auto& active = static_cast<volatile LobbyCore*>(owner)->field_40;
    void* const pending = active;
    if (pending == nullptr) return;

    auto* const request = static_cast<volatile CompletionRequestPrefix*>(pending);
    CompletionCallback* const callback = request->callback_18;
    if (callback != nullptr) {
        void* context = request->context_1c;
        // Native reads the context before the original S8 result home.
        asm volatile("" : "+r"(context) : : "memory");
        void* const reply = *static_cast<void* const volatile*>(&result);
        callback(reply, context);
    }

    // The callback may replace or clear the active request. Hold the fresh
    // replacement across payload release and free; do not fetch it again.
    void* const completed = active;
    if (completed != nullptr) {
        PendingRequest::ReleasePayload(completed);
        memory::runtime::Release(completed);
    }
    active = nullptr;
}
} // namespace nfs::net

NFS_BIND_CODE(0x00794ff0, nfs::net::LobbyCore::CompletePendingRequest);
NFS_DIAGNOSTIC_CODE(0x00794ff0, nfs::net::LobbyCore::CompletePendingRequest);
