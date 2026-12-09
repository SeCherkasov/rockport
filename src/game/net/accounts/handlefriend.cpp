#include "core/original_data/shared/online_mixed_operands.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/online/online_contact_ui_state.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/online/session_status.h"
#include "game/net/sessions/document_pending_entries.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void* FieldOfNamed_591e90(const char* name);
}  // namespace nfs::frontend
namespace nfs::str {
int Compare(const char* left, const char* right);
}  // namespace nfs::str
namespace nfs::sweep11 {
}  // namespace nfs::sweep11



// HandleFriend, EA library unit 01.

namespace nfs::net {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
// A summary may supply a full nonterminated name. Never scan its next field.
bool SameInvitationName(const char* right) {
    if (right == nullptr) { return false; }
    const char* const left = &NFS_OBJ(bss_0091C39C, .name_prefix[0]);
    for (unsigned i = 0; i < sizeof(::nfs::copy::Bss_0091C39C::name_prefix); ++i) {
        const char value = left[i];
        if (value != right[i]) { return false; }
        if (value == '\0') { return true; }
    }
    return false;
}

}  // namespace

// 0x0078CBF0 and 0x0078CCD0: thiscall, `ret 0x4`.
using ByName79abd0Fn = void NFS_THISCALL(void* self, const char* name);
// 0x00591E90: cdecl, one word -- the package loaded under a name.
using Package79abd0Fn = void*(const char* name);
// 0x0079A9E0 LobbyChat::Instance: cdecl, no words.
using Chat79abd0Fn = char*();
// 0x0045D3A0 bList::TraversebList: thiscall, `ret 0x4`.
using Traverse79abd0Fn = int NFS_THISCALL(void* list, void* node);
// 0x00572E80: cdecl, two words -- sets or clears one bit of 0x0091D264.

// 0x0079ABD0, 232 bytes. A friend-list widget's message handler. 0x400
// hands the widget's name (0x00837190) to 0x0078CBF0 on the fourth word
// and answers at once; 0x4000000 hands it to 0x0078CCD0 and goes on as
// 0x800; 0x800 posts 0x1CAD26E2 to OL_FriendDialogue.fng when the name is
// 0x0091C39C and that package is loaded, then leaves the bits alone while
// the chat list at LobbyChat+0x10 is not empty; 0x400000 sets bit 1 and
// anything else clears bit 0 (0x00572E80). All but 0x400 set 0x0091CA90.
// The first word is not read. Cdecl, bare `ret`.
void HandleFriend_79abd0(void* /*unused*/, const DocumentPendingEntries* widget, int message,
                         void* target) {
    unsigned bit = 0u;
    unsigned char on = 0u;
    bool chat = false;
    if (message > 0x400000) {
        if (message == 0x4000000) {
            ::nfs::CodeAt<ByName79abd0Fn>(0x0078ccd0u)(
                target,
                DocumentPendingEntries::Name(widget));
            chat = true;
        }
    } else if (message == 0x400000) {
        bit = 1u;
        on = 1u;
    } else if (message == 0x400) {
        ::nfs::CodeAt<ByName79abd0Fn>(0x0078cbf0u)(
            target, DocumentPendingEntries::Name(widget));
        return;
    } else if (message == 0x800) {
        chat = true;
    }
    if (chat) {
        bit = 1u;
        on = 0u;
        const char* const package =
            reinterpret_cast<const char*>(NFS_AT(friendDialoguePackageName));
        if (SameInvitationName(
                DocumentPendingEntries::Name(widget)) &&
            ::nfs::Named<Package79abd0Fn>(&::nfs::frontend::FieldOfNamed_591e90)(package) !=
                nullptr) {
            ::nfs::frontend::ScreenEventQueue::QueueWithDefaultCommand(
                reinterpret_cast<const ::nfs::frontend::ScreenPackageStack*>(NFS_OBJ(publishedFrontendController)),
                0x1cad26e2u, package, 0);
        }
        char* const lobbyChat = ::nfs::CodeAt<Chat79abd0Fn>(0x0079a9e0u)();
        if (::nfs::CodeAt<Traverse79abd0Fn>(0x0045d3a0u)(lobbyChat + 0x10,
                                                        nullptr) != 0) {
            ::nfs::frontend::OnlineContactUiState::RefreshPending() = 1;
            return;
        }
    }
    ::nfs::frontend::session_status::SetBit(bit, on);
    ::nfs::frontend::OnlineContactUiState::RefreshPending() = 1;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0079abd0, nfs::net::HandleFriend_79abd0);
NFS_DIAGNOSTIC_CODE(0x0079abd0, nfs::net::HandleFriend_79abd0);
