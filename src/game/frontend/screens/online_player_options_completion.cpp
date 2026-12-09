#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/online/online_contact_ui_state.h"
#include "game/frontend/language/language_services.h"
#include "game/frontend/engine/fengine.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/packages/package_manager.h"
#include "game/frontend/online/session_status.h"
#include "game/frontend/screens/online_player_options_screen.h"
#include "game/net/sessions/document_pending_entries.h"
#include "game/net/sessions/challenge_replies.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include <bit>

namespace nfs::str { int Compare(const char*, const char*); }
namespace nfs::sweep04 { void* GetSingleton_79a9e0(); }
namespace nfs::frontend {
void* SingletonAt9b4c08();
void ReportCode_513b50(void*, int);
namespace {
template<class T> T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
template<class T> T& Global(unsigned address) {
    return *::nfs::OpaqueAt<T>(address);
}
void* Byte(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}
const char* Text(unsigned address) { return reinterpret_cast<const char*>(address); }
using AskPointerFn = void*();
using CountFn = int NFS_THISCALL(void*, int);
using AskRowFn = void* NFS_THISCALL(void*, int);
using DropRowFn = void NFS_THISCALL(void*, const char*, unsigned, int);
using CompareTextFn = int(const char*, const char*);
using AskFlagFn = unsigned char NFS_THISCALL(void*, const char*);
using OnSelfWordFn = void NFS_THISCALL(void*, int);
using FormatLimitFn = int(char*, unsigned, const char*, ...);
using ReportFn = void(void*, unsigned, int, unsigned, unsigned, unsigned, const char*, ...);
using ReportErrorFn = void(void*, int);
using AskScreenFn = void* NFS_THISCALL(void*, const void*);

}  // namespace

// Completion owns this retirement phase without an extra initial drop: unlike
// RequestPlayerSession, the successful callback starts with the reverse scan.
void OnlinePlayerOptionsScreen::RetireCompletedPlayerRequests() {
    for (int index = ::nfs::CodeAt<CountFn>(0x0045d3a0u)(
                         Byte(::nfs::Named<AskPointerFn>(&::nfs::sweep04::GetSingleton_79a9e0)(),
                              0x10),
                         0) -
                     1;
         index >= 0; --index) {
        void* const row = ::nfs::CodeAt<AskRowFn>(0x00790370u)(
            ::nfs::Named<AskPointerFn>(&::nfs::sweep04::GetSingleton_79a9e0)(), index);
        const char* const name = static_cast<const char*>(Byte(row, 0xc));
        if (::nfs::Named<CompareTextFn>(&::nfs::str::Compare)(
                name, static_cast<const char*>(&reinterpret_cast<::nfs::copy::Bss_0091C39C*>(NFS_AT(bss_0091C39C))->name_prefix[0])) == 0) {
            ::nfs::CodeAt<DropRowFn>(0x00798380u)(
                ::nfs::Named<AskPointerFn>(&::nfs::sweep04::GetSingleton_79a9e0)(), name,
                At<unsigned>(row, 8), 1);
        }
    }
    if (::nfs::CodeAt<CountFn>(0x0045d3a0u)(
            Byte(::nfs::Named<AskPointerFn>(&::nfs::sweep04::GetSingleton_79a9e0)(), 0x10), 0) ==
        0) {
        ::nfs::frontend::session_status::SetBit(1, 0);
    }
    if (::nfs::CodeAt<AskFlagFn>(0x0078c900u)(
            ::nfs::Named<AskPointerFn>(&::nfs::frontend::SingletonAt9b4c08)(),
            static_cast<const char*>(&reinterpret_cast<::nfs::copy::Bss_0091C39C*>(NFS_AT(bss_0091C39C))->name_prefix[0])) != 0) {
        Global<unsigned>(NFS_ADDR(::nfs::frontend::OnlineContactUiState::InvitationMode())) = 0;
        ::nfs::net::ChallengeReplies::DeclineInvitation(
            ::nfs::net::ChallengeReplies::ActiveLobbyInvitation(),
            0);
        ::nfs::frontend::session_status::SetBit(2, 0);
    }
    ::nfs::net::DocumentPendingEntries::Purge(
        static_cast<::nfs::net::DocumentPendingEntries*>(Global<void*>(NFS_AT(bss_0091C398))), 0);
}

void OnlinePlayerOptionsScreen::PublishPlayerRequestCompletion(
    OnlinePlayerOptionsScreen* self, char* message) {
    ::nfs::CodeAt<FormatLimitFn>(0x00515e20u)(
        message, 0x100, ::nfs::frontend::language::LookupText(0x050185f4u),
        static_cast<const char*>(&reinterpret_cast<::nfs::copy::Bss_0091C39C*>(NFS_AT(bss_0091C39C))->name_prefix[0]), static_cast<const char*>(&reinterpret_cast<::nfs::copy::Bss_0091C39C*>(NFS_AT(bss_0091C39C))->name_prefix[0]));
    ::nfs::CodeAt<ReportFn>(0x00598970u)(At<void*>(self, 0x10), NFS_AT(sharedZeroSentinel),
                                         1, 0x417b2601u, 0x34dc1becu,
                                         0x34dc1becu, message);
    ::nfs::frontend::session_status::SetBit(0, 0);
    Global<unsigned>(NFS_ADDR(::nfs::frontend::OnlineContactUiState::RefreshPending())) = 1;
}

// Whole532B original53F630: 0x100 scratch, thiscall2 RET8. Null lookup gives
// zero; otherwise the final5B7780 EAX is forwarded unchanged.
unsigned NFS_THISCALL OnlinePlayerOptionsScreen::CompletePlayerRequest(
    OnlinePlayerOptionsScreen* self, int /*first*/, int second) {
    // 0x104 bytes of frame: the word that holds `this` across the walk below,
    // and a text of 0x100 behind it.
    char message[0x100];
    ::nfs::CodeAt<OnSelfWordFn>(0x0053f560u)(self, 0);
    message[0] = '\0';
    ::nfs::FillBlock(message + 1, 0, 0xff);
    if (second == 0) {
        RetireCompletedPlayerRequests();
        PublishPlayerRequestCompletion(self, message);
    } else if (second == -5) {
        // 0x0053F7BE: the `add esp,0x20` takes eight words, so the hash pushed
        // for 0x0056BC10 is the last argument of 0x00598970.
        ::nfs::CodeAt<ReportFn>(0x00598970u)(
            At<void*>(self, 0x10), NFS_AT(sharedZeroSentinel), 1, 0x417b2601u, 0x34dc1becu,
            0x34dc1becu, ::nfs::frontend::language::LookupText(0xd7a26411u),
            0xd7a26411u);
    } else if (self->field_f6 == 0 ||
               second != -0x6c) {
        ::nfs::Named<ReportErrorFn>(&::nfs::frontend::ReportCode_513b50)(At<void*>(self, 0x10),
                                                  second);
    }
    void* answer = nullptr;
    if (Global<int>(NFS_AT(bss_0091D218)) > 0) {
        answer = ::nfs::CodeAt<AskScreenFn>(0x00591d90u)(
            FEPackageManager::Current(), Text(NFS_AT(rdata_0089E234)));
    } else {
        answer = ::nfs::CodeAt<AskScreenFn>(0x005b5b70u)(
            Byte(At<void*>(Global<void*>(NFS_AT(publishedFrontendController)), 0), 0xd8),
            Text(NFS_AT(rdata_0089E234)));
    }
    if (answer == nullptr) {
        return 0u;
    }
    void* const room = Global<void*>(NFS_AT(publishedFrontendController));
    void* const widget =
        ScreenPackageStack::FindPackage(
            static_cast<const ScreenPackageStack*>(room), Text(NFS_AT(rdata_0089E234)));
    const unsigned count = static_cast<FEngine*>(At<void*>(room, 0))->QueueMessage(
        reinterpret_cast<void*>(0xe1fde1d1u), nullptr, widget,
        reinterpret_cast<void*>(0xffffffffu), nullptr);
    // Keep the original scratch alive through the final callback.
    asm volatile("" : : "m"(message));
    return count;
}


unsigned OnlinePlayerOptionsScreen::CompletePlayerRequestCallback(
    void*, void* first, void* second, OnlinePlayerOptionsScreen* self) {
    return CompletePlayerRequest(self,
        std::bit_cast<int>(reinterpret_cast<unsigned>(first)),
        std::bit_cast<int>(reinterpret_cast<unsigned>(second)));
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x0053f630, nfs::frontend::OnlinePlayerOptionsScreen::CompletePlayerRequest);
NFS_DIAGNOSTIC_CODE(0x0053f630, nfs::frontend::OnlinePlayerOptionsScreen::CompletePlayerRequest);
NFS_BIND_CODE(0x00544ca0, nfs::frontend::OnlinePlayerOptionsScreen::CompletePlayerRequestCallback);
NFS_DIAGNOSTIC_CODE(0x00544ca0, nfs::frontend::OnlinePlayerOptionsScreen::CompletePlayerRequestCallback);
