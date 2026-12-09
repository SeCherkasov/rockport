#include "game/frontend/online/online_contact_ui_state.h"
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/online/session_status.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/widgets/feobject.h"
#include "game/net/sessions/session_record_lookup.h"
#include "game/frontend/screens/online_player_options_screen.h"
#include "game/net/sessions/document_pending_entries.h"
#include "game/net/sessions/challenge_replies.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::str { int Compare(const char*, const char*); }
namespace nfs::sweep04 { void* GetSingleton_79a9e0(); }
namespace nfs::frontend {
void* SingletonAt9b4c08();
void ReportCode_513b50(void*, int);
namespace {
template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
inline T& Global(unsigned address) {
    return *::nfs::OpaqueAt<T>(address);
}

inline void* Byte(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

inline const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

using AskPointerFn = void*();
using CountFn = int NFS_THISCALL(void*, int);
using AskRowFn = void* NFS_THISCALL(void*, int);
using DropFn = void NFS_THISCALL(void*, const char*);
using DropRowFn = void NFS_THISCALL(void*, const char*, unsigned, int);
using CompareTextFn = int(const char*, const char*);
using AskFlagFn = unsigned char NFS_THISCALL(void*, const char*);
using AskAnswerFn = int NFS_THISCALL(void*, const char*, int, void*, void*);
using AskTextDialogFn = void NFS_THISCALL(void*, unsigned, const char*);
using RemoveChildFn = void NFS_THISCALL(void*, void*, unsigned char);
using ReportErrorFn = void(void*, int);
}  // namespace

// Remove previous requests for the live selected-player name. Each singleton,
// name and callback-dependent global read stays in its original expression.
void OnlinePlayerOptionsScreen::RetirePlayerRequests() {
    ::nfs::CodeAt<DropFn>(0x00798270u)(
        ::nfs::Named<AskPointerFn>(&::nfs::sweep04::GetSingleton_79a9e0)(), static_cast<const char*>(&reinterpret_cast<::nfs::copy::Bss_0091C39C*>(NFS_AT(bss_0091C39C))->name_prefix[0]));
    for (int index = ::nfs::CodeAt<CountFn>(0x0045d3a0u)(
                         Byte(::nfs::Named<AskPointerFn>(&::nfs::sweep04::GetSingleton_79a9e0)(), 0x10),
                         0) -
                     1;
         index >= 0; --index) {
        void* const row = ::nfs::CodeAt<AskRowFn>(0x00790370u)(
            ::nfs::Named<AskPointerFn>(&::nfs::sweep04::GetSingleton_79a9e0)(), index);
        const char* const name = static_cast<const char*>(Byte(row, 0xc));
        if (::nfs::Named<CompareTextFn>(&::nfs::str::Compare)(name,
                                                      static_cast<const char*>(&reinterpret_cast<::nfs::copy::Bss_0091C39C*>(NFS_AT(bss_0091C39C))->name_prefix[0])) == 0) {
            ::nfs::CodeAt<DropRowFn>(0x00798380u)(
                ::nfs::Named<AskPointerFn>(&::nfs::sweep04::GetSingleton_79a9e0)(), name,
                At<unsigned>(row, 8), 1);
        }
    }
    if (::nfs::CodeAt<CountFn>(0x0045d3a0u)(
            Byte(::nfs::Named<AskPointerFn>(&::nfs::sweep04::GetSingleton_79a9e0)(), 0x10), 0) == 0) {
        ::nfs::frontend::session_status::SetBit(1, 0);
    }
    if (::nfs::CodeAt<AskFlagFn>(0x0078c900u)(
            ::nfs::Named<AskPointerFn>(&::nfs::frontend::SingletonAt9b4c08)(), static_cast<const char*>(&reinterpret_cast<::nfs::copy::Bss_0091C39C*>(NFS_AT(bss_0091C39C))->name_prefix[0])) !=
        0) {
        Global<unsigned>(NFS_ADDR(::nfs::frontend::OnlineContactUiState::InvitationMode())) = 0;
        ::nfs::net::ChallengeReplies::DeclineInvitation(
            ::nfs::net::ChallengeReplies::ActiveLobbyInvitation(),
            0);
        ::nfs::frontend::session_status::SetBit(2, 0);
    }
    ::nfs::net::DocumentPendingEntries::Purge(
        static_cast<::nfs::net::DocumentPendingEntries*>(Global<void*>(NFS_AT(bss_0091C398))), 0);
}

// The unavailable-session branch clears the pending flag before publishing its
// status, then drops out on each original missing widget/entry boundary.
void OnlinePlayerOptionsScreen::ClearUnavailablePlayerSession(OnlinePlayerOptionsScreen* self) {
    self->field_f7 = 0;
    Global<unsigned>(NFS_ADDR(::nfs::frontend::OnlineContactUiState::RefreshPending())) = 1;
    void* const screen = At<void*>(self, 0x10);
    if (screen == nullptr) {
        return;
    }
    void* const widget = ScreenPackageStack::FindCurrentPackage(static_cast<const char*>(screen));
    if (widget == nullptr) {
        return;
    }
    void* const list =
        static_cast<FEPackage*>(widget)->FindObjectByHash(0x47ff4e7cu);
    if (list == nullptr) {
        return;
    }
    void* const entry =
        static_cast<::nfs::frontend::FEObject*>(list)->FindScript(reinterpret_cast<const void*>(0xde6eff34u));
    if (entry == nullptr) {
        return;
    }
    static_cast<::nfs::frontend::FEObject*>(list)->MakeScriptCurrent(entry, 0);
    At<void*>(entry, 0x10) = nullptr;
    return;
}

// Whole54C620: no stack arguments or semantic return. Its completion keeps
// the same whole-screen context and now belongs to this owner as well.
void NFS_THISCALL OnlinePlayerOptionsScreen::RequestPlayerSession(OnlinePlayerOptionsScreen* self) {
    self->field_f7 = 1;
    RetirePlayerRequests();
    void* const session = ::nfs::net::SessionRecordLookup::FindByKey(
        ::nfs::Named<AskPointerFn>(&::nfs::frontend::SingletonAt9b4c08)(), static_cast<const char*>(&reinterpret_cast<::nfs::copy::Bss_0091C39C*>(NFS_AT(bss_0091C39C))->name_prefix[0]));
    if (session == nullptr) {
        ClearUnavailablePlayerSession(self);
        return;
    }
    const int answer = ::nfs::CodeAt<AskAnswerFn>(0x0078d070u)(
        ::nfs::Named<AskPointerFn>(&::nfs::frontend::SingletonAt9b4c08)(), static_cast<const char*>(&reinterpret_cast<::nfs::copy::Bss_0091C39C*>(NFS_AT(bss_0091C39C))->name_prefix[0]), 4,
        reinterpret_cast<void*>(&OnlinePlayerOptionsScreen::CompletePlayerSessionCallback), self);
    if (answer == 0) {
        ::nfs::CodeAt<AskTextDialogFn>(0x005141e0u)(self, 0x0b8066fdu,
                                                    static_cast<const char*>(&reinterpret_cast<::nfs::copy::Bss_0091C39C*>(NFS_AT(bss_0091C39C))->name_prefix[0]));
    } else if (self->field_f6 == 0 ||
               answer != -0x6c) {
        ::nfs::Named<ReportErrorFn>(&::nfs::frontend::ReportCode_513b50)(At<void*>(self, 0x10),
                                                  answer);
    }
    Global<unsigned>(NFS_ADDR(::nfs::frontend::OnlineContactUiState::RefreshPending())) = 1;
}
}  // namespace nfs::frontend
NFS_BIND_CODE(0x0054c620, nfs::frontend::OnlinePlayerOptionsScreen::RequestPlayerSession);
NFS_DIAGNOSTIC_CODE(0x0054c620, nfs::frontend::OnlinePlayerOptionsScreen::RequestPlayerSession);
