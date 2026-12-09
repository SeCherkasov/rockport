#include "game/net/rooms/lobbychat.h"
#include "game/net/platform/registryruntimeprefix.h"
#include "game/net/rooms/lobbycore.h"
#include "game/net/sessions/session_request_queue.h"
#include "core/hook.h"

namespace nfs::net {
void NFS_THISCALL DrainNodeList_7983d0(void*);
void NFS_THISCALL BindSearchChannels_79c840(void*);
}
namespace nfs::stl {
void NFS_THISCALL EraseSubtree_794ef0(void*, void*);
}

namespace nfs::net {
namespace {
// Only the three links reset by Open are observed here; node payload and
// allocation remain owned by the existing tree implementation.
struct __attribute__((may_alias)) AnswerLinks {
    void* first;
    void* parent;
    void* last;
};
static_assert(offsetof(AnswerLinks, first) == 0);
static_assert(offsetof(AnswerLinks, parent) == 4);
static_assert(offsetof(AnswerLinks, last) == 8);
}

int NFS_THISCALL LobbyChat::ListenChat(LobbyChat* self) {
    if (static_cast<volatile LobbyCore*>(LobbyCore::Global())->field_38 == nullptr)
        return -1;

    // The second singleton/channel read follows the initial availability test.
    void* const channel = static_cast<volatile LobbyCore*>(LobbyCore::Global())->field_38;
    const int answer = SessionRequestQueue::RegisterHandler(
        static_cast<SessionRequestQueue*>(channel), 1u,
        CodeAddress(0x0079e6e0u), reinterpret_cast<unsigned>(self));
    if (answer >= 0)
        return 0;
    DrainNodeList_7983d0(self);
    return -1;
}

int NFS_THISCALL RegistryRuntimePrefix::OpenRoomSearch(RegistryRuntimePrefix* self) {
    auto& state = *static_cast<volatile RegistryRuntimePrefix*>(self);
    if (state.field_0c != nullptr)
        return 0;
    BindSearchChannels_79c840(self);

    auto* const beforeErase = static_cast<volatile AnswerLinks*>(state.field_04);
    void* const root = beforeErase->parent;
    stl::EraseSubtree_794ef0(self, root);

    // Preserve each native head reread and the count store between the first
    // and second self-links, including aliases with the receiver's fields.
    void* const head = state.field_04;
    static_cast<volatile AnswerLinks*>(head)->parent = head;
    void* const again = state.field_04;
    state.field_08 = 0;
    static_cast<volatile AnswerLinks*>(again)->first = again;
    void* const last = state.field_04;
    static_cast<volatile AnswerLinks*>(last)->last = last;
    return 0;
}

} // namespace nfs::net

NFS_BIND_CODE(0x0079f050, nfs::net::LobbyChat::ListenChat);
NFS_DIAGNOSTIC_CODE(0x0079f050, nfs::net::LobbyChat::ListenChat);
NFS_BIND_CODE(0x0079c960, nfs::net::RegistryRuntimePrefix::OpenRoomSearch);
NFS_DIAGNOSTIC_CODE(0x0079c960, nfs::net::RegistryRuntimePrefix::OpenRoomSearch);
