#include "game/net/sessions/online_manager_storage.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/net/legacy/richpresence.h"
#include "game/frontend/screens/owned_dialog_session.h"
#include "game/frontend/online/selected_identity_storage.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/language/language_services.h"
#include "game/frontend/online/game_room_members_detail.h"
#include "game/net/legacy/onlinemanager.h"
#include "game/net/link/reporting_runtime.h"
namespace nfs::frontend {

void* NFS_THISCALL SlotAt1c_78bcc0(void*);
void NFS_THISCALL Push_56e300(void*, void*);
void NFS_THISCALL StoreQuad_513470(void*, unsigned, unsigned, unsigned, unsigned);
unsigned FindOrFallback(unsigned);
}
namespace nfs::str { int Compare(const char*, const char*); }
namespace nfs::sweep04 { void* GetSingleton_79a9e0(); }
namespace nfs::sweep13 { void* GetSingleton_79bac0(); }
namespace nfs::net {
void* OnceObject_793910();
void NFS_THISCALL LockedClear_790a60(void*);
}
namespace nfs::frontend {
namespace {
using namespace game_room_members;
using ResetChatFn = int NFS_THISCALL(void*);
using LeaveSessionFn = int NFS_THISCALL(void*, unsigned, void*);
using DialogFn = void(void*, const char*, int, unsigned, unsigned, const char*);
using ShowFn = void NFS_THISCALL(void*, const void*, int, int, int);
using ClearPresenceFn = void NFS_THISCALL(void*, void*);
void SetLobbyPresence() { static_cast<net::RichPresence*>(net::OnceObject_793910())->SetTag(1); }
} // namespace

void OnlineGameRoomScreen::ResumeLobby() {
    auto* const fields = static_cast<volatile OnlineGameRoomScreen*>(this);
    void* const heldDialog = fields->dialog;
    if (heldDialog != nullptr) {
        ::nfs::frontend::OwnedDialogSession::Dismiss(heldDialog);
        fields->dialog = nullptr;
    }
    void* const settings = Settings();
    const unsigned wasOnline = At<unsigned>(settings, 0x12c) & 0x40u;
    At<unsigned>(settings, 0x12c) = 0;
    void* const freshSettings = Settings();
    const unsigned freshFlags = At<unsigned>(freshSettings, 0x12c);
    At<unsigned>(freshSettings, 0x12c) = freshFlags | (wasOnline != 0 ? 0x40u : 8u);
    ::nfs::frontend::ScreenPackageStack::SwitchAs<ShowFn>(MessageHub(), reinterpret_cast<const void*>(NFS_AT_INT(rdata_0089B044)), 0, 0, 0);
}

void OnlineGameRoomScreen::UpdateSelectionLabel() {
    auto* const fields = static_cast<volatile OnlineGameRoomScreen*>(this);
    void* const selected = fields->rows.selectedDatum;
    unsigned text = 0x552094e0u;
    if (selected != nullptr) {
        const char* const ownName = ::nfs::frontend::SelectedIdentityStorage(Field(Settings(), 0x134));
        if (str::Compare(static_cast<const char*>(selected) + 0x2a, ownName) == 0) text = 0x36282214u;
    }
    const char* const package = fields->base.packageName;
    ::nfs::frontend::language::SetObjectTextKey(const_cast<char*>(package), 0x478f18d7u, text);
}

void OnlineGameRoomScreen::RequestLeave() {
    CodeAt<ResetChatFn>(0x00798340u)(sweep04::GetSingleton_79a9e0());
    void* const session = SlotAt1c_78bcc0(sweep13::GetSingleton_79bac0());
    if (session != nullptr) {
        const int status = CodeAt<LeaveSessionFn>(0x0079df40u)(sweep13::GetSingleton_79bac0(),
            reinterpret_cast<unsigned>(&game_room_entries::LeaveCallback), this);
        if (status > 0) {
            Push_56e300(Field(Settings(), 0x134), reinterpret_cast<void*>(3u));
        } else {
            const char* const package = static_cast<volatile OnlineGameRoomScreen*>(this)->base.packageName;
            const unsigned localized = FindOrFallback(0xacc1f7dau);
            CodeAt<DialogFn>(0x00598a30u)(const_cast<char*>(package), EmptyText(), 1,
                0x417b2601u, 0x2c0e485au, reinterpret_cast<const char*>(localized));
        }
    } else {
        CodeAt<LeaveSessionFn>(0x0079df40u)(sweep13::GetSingleton_79bac0(), 0, this);
        SetLobbyPresence();
        if (At<int>(Settings(), 0x19c) == 1)
            net::OnlineManager::StopSession(reinterpret_cast<void*>(NFS_AT_INT(onlineManagerStorage)), 1);
        ResumeLobby();
    }
    SetLobbyPresence();
}

void OnlineGameRoomScreen::HandleLeaveEvent(volatile unsigned* arguments) {
    void* const record = reinterpret_cast<void*>(arguments[0]);
    const unsigned key = At<unsigned>(record, 0xc);
    if (key == 0 || key == 0x6e666e64u || key == 0x6a6f696eu) {
        net::LockedClear_790a60(net::ReportingRuntime::Global());
        auto* const screen = reinterpret_cast<volatile OnlineGameRoomScreen*>(arguments[1]);
        if (screen->peerLeft == 1) {
            const char* const package = screen->base.packageName;
            ScreenEventQueue::QueueForName(
                reinterpret_cast<const ScreenPackageStack*>(MessageHub()), 0x9ac4d6d1u, package, -1, 0xff);
        } else {
            screen->closing = 1;
        }
    } else if (key != 0x61737461u && key != 0x6c6f636bu) {
        const unsigned localized = FindOrFallback(0xacc1f7dau);
        auto* const screen = reinterpret_cast<OnlineGameRoomScreen*>(arguments[1]);
        StoreQuad_513470(screen, 0x417b2601u, 0x2c0e485au, 0x2c0e485au, localized);
    }
    Push_56e300(Field(Settings(), 0x134), reinterpret_cast<void*>(2u));
    CodeAt<ClearPresenceFn>(0x00791540u)(net::OnceObject_793910(), const_cast<char*>(EmptyText()));
}
} // namespace nfs::frontend
