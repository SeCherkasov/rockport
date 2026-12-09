#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/online/online_contact_ui_state.h"
#include "game/frontend/online/session_status.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/net/sessions/request_completion_session.h"
#include "game/net/sessions/session_record_lookup.h"
#include "game/net/sessions/sessionrecords.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void* FieldOfNamed_591e90(const char* name);
void* NFS_THISCALL Dispatch_4ae8f0(void* self, int code);
}  // namespace nfs::frontend
namespace nfs::net {
unsigned Bit9_8371a0(const void* holder);
void* NFS_THISCALL LockedFind_790920(void* self, unsigned key);
}  // namespace nfs::net
namespace nfs::str {
int Compare(const char* left, const char* right);
}  // namespace nfs::str
namespace nfs::sweep04 {
void* GetSingleton_79a9e0();
}  // namespace nfs::sweep04
namespace nfs::sweep13 {
void* GetSingleton_79bac0();
}  // namespace nfs::sweep13



// 0x0079D190 -- the eight-way switch behind the lobby's notices, called from
// 0x0079E230 and 0x0079E3A0. The selector is the third word; the first is the
// thing the notice is about, the second a second word only case 0 uses, and
// the fourth the session the notice belongs to.
//
// Every one of the seven exits ends the same way, which is why the flag at
// 0x0091CA90 is written once at the bottom here: the original writes it on
// each of its own seven `ret`s. A selector above seven does nothing else.
//
//   0  the player joined: the session is asked whether it already knows him
//      (0x0078C790) and told about him if not, then asked again and the answer
//      read for bit 9. With the bit, the joining goes through the ring
//      singleton's method at 0x00798380; without it the game is put back to
//      the front end -- 0x004AE8F0 with 0x57 over the object at 0x00911FA8,
//      then 0x00572E80(1, 1).
//   1  a bare notice, then the tail case 7 shares.
//   2  the same notice carrying the name at 0x008F32B0.
//   3  the player left: the line is shown unless he is one of the names the
//      roster singleton still holds -- the walk stops at the first match and
//      shows nothing.
//   4  a line about the player.
//   5  nothing.
//   6  a cleared line about the player.
//   7  a notice, a line, and then the tail: the ring singleton's first element
//      is asked for, and when there is none the front end is told
//      0x00572E80(1, 0).
//
// Cases 3, 4, 6 and 7 load the session into ecx before the line call, and the
// line calls do not read it: 0x0078CB70, 0x0078CBF0, 0x0078CC70 and 0x0078CCD0
// are all `ret 0x4` over one stack word (src/game/net/rooms/lobby.cpp). The load is
// the original's own dead one and is not reproduced.
//
// cdecl, bare `ret`, four stack arguments.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x00839770 -- ours, nfs::net::RequestCompletionSession::SendPayloadRequest. cdecl, three stack words.

// 0x008371A0 -- ours, nfs::net::Bit9_8371a0. cdecl, one stack word.
using Bit9Fn = unsigned(const void* holder);

// 0x0079A9E0, 0x0079BAC0, 0x0079CA30 -- ours, the three singleton getters in
// nfs::sweep04 and nfs::sweep13. cdecl, no arguments.
using SingletonFn = void*();

// 0x00798380 -- not ours. thiscall, `ret 0xc`.
using JoinFn = void NFS_THISCALL(void* self, void* key, void* second, int mode);

// 0x004AE8F0 -- ours, nfs::frontend::Dispatch_4ae8f0. thiscall, one stack word.
using DispatchFn = void* NFS_THISCALL(void* self, int code);

// 0x00572E80 -- not ours. cdecl, bare `ret`, two stack words.


// 0x00591E90 -- ours, nfs::frontend::FieldOfNamed_591e90. cdecl, one word.
using FieldFn = void*(const char* name);

// 0x00790920 -- ours, nfs::net::LockedFind_790920. thiscall, one stack word.
using FindFn = void* NFS_THISCALL(void* self, unsigned key);

// 0x00460D20 -- ours, nfs::str::Compare (bStrCmp). cdecl, two stack words.
using CompareFn = int(const char* left, const char* right);

// 0x0078CB70, 0x0078CBF0, 0x0078CC70, 0x0078CCD0 -- ours, the ShowLine and
// ShowClearedLine instances in src/game/net/rooms/lobby.cpp. stdcall, one word.
using ShowFn = int NFS_STDCALL(void* argument);

// 0x00790370 -- ours, nfs::net::ElementAt<0x10u>. thiscall, one stack word.
using ElementFn = void* NFS_THISCALL(void* self, int position);

constexpr auto kNoticeTarget = NFS_DATA_LOCATION(publishedFrontendController);
constexpr auto kNoticeName = NFS_DATA_LOCATION(data_008F32B0);
constexpr auto kFrontEnd = NFS_DATA_LOCATION(bss_00911FA8);

// 0x0079D36D -- the tail cases 1 and 7 share.
void AskFrontEndAgain() {
    if (::nfs::CodeAt<ElementFn>(0x00790370u)(
            ::nfs::Named<SingletonFn>(&::nfs::sweep04::GetSingleton_79a9e0)(), 0) == nullptr) {
        ::nfs::frontend::session_status::SetBit(1, 0);
    }
}

}  // namespace

void HandleSessionNotice_79d190(void* subject, void* second, unsigned kind,
                                void* session) {
    switch (kind) {
        case 0: {
            if (::nfs::net::SessionRecordLookup::FindByKey(session, subject) == nullptr) {
                ::nfs::net::RequestCompletionSession::SendPayloadRequest(
                    static_cast<::nfs::net::RequestCompletionSession*>(At<void*>(session, 0xf8)), subject,
                    reinterpret_cast<void*>(0x40));
            }
            void* const held = ::nfs::net::SessionRecordLookup::FindByKey(session, subject);
            if (::nfs::Named<Bit9Fn>(&::nfs::net::Bit9_8371a0)(
                    held) != 0) {
                ::nfs::CodeAt<JoinFn>(0x00798380u)(
                    ::nfs::Named<SingletonFn>(&::nfs::sweep04::GetSingleton_79a9e0)(), subject, second,
                    2);
            } else {
                ::nfs::Named<DispatchFn>(&::nfs::frontend::Dispatch_4ae8f0)(
                    Global<void*>(NFS_LOCATION_ADDRESS(kFrontEnd)), 0x57);
                ::nfs::frontend::session_status::SetBit(1, 1);
            }
            break;
        }

        case 1:
            ::nfs::frontend::PostScreenEvent(
                Global<void*>(NFS_LOCATION_ADDRESS(kNoticeTarget)), reinterpret_cast<void*>(0xf9e94d58u),
                nullptr, 0xff);
            AskFrontEndAgain();
            break;

        case 2:
            ::nfs::frontend::PostScreenEvent(
                Global<void*>(NFS_LOCATION_ADDRESS(kNoticeTarget)), reinterpret_cast<void*>(0x4fbee42au),
                Global<const char*>(NFS_LOCATION_ADDRESS(kNoticeName)), 0xff);
            break;

        case 3: {
            if (::nfs::Named<FieldFn>(&::nfs::frontend::FieldOfNamed_591e90)(
                    Global<const char*>(NFS_LOCATION_ADDRESS(kNoticeName))) == nullptr) {
                break;
            }
            void* const roster = ::nfs::Named<SingletonFn>(&::nfs::sweep13::GetSingleton_79bac0)();
            // 0x0079D298: the list is the field at +0x1C, and -1 there means
            // there is none.
            auto* const embedded = reinterpret_cast<SessionRecordPrefix*>(static_cast<unsigned char*>(roster) + 0x1c);
            auto* const list = SessionSignedWord(embedded->field_00) == -1 ? nullptr : embedded;
            ::nfs::net::RosterOwnerPrefix::Instance();
            if (list == nullptr) {
                break;
            }
            bool known = false;
            for (int index = 0; index < list->field_24; ++index) {
                void* const held = ::nfs::Named<FindFn>(&::nfs::net::LockedFind_790920)(
                    roster, static_cast<unsigned>(index));
                if (held != nullptr &&
                    ::nfs::Named<CompareFn>(&::nfs::str::Compare)(
                        static_cast<const char*>(held) + 4,
                        static_cast<const char*>(subject)) == 0) {
                    known = true;
                    break;
                }
            }
            if (!known) {
                ::nfs::CodeAt<ShowFn>(0x0078cbf0u)(subject);
            }
            break;
        }

        case 4:
            if (::nfs::Named<FieldFn>(&::nfs::frontend::FieldOfNamed_591e90)(
                    Global<const char*>(NFS_LOCATION_ADDRESS(kNoticeName))) != nullptr) {
                ::nfs::CodeAt<ShowFn>(0x0078cc70u)(subject);
            }
            break;

        case 5:
            break;

        case 6:
            if (::nfs::Named<FieldFn>(&::nfs::frontend::FieldOfNamed_591e90)(
                    Global<const char*>(NFS_LOCATION_ADDRESS(kNoticeName))) != nullptr) {
                ::nfs::CodeAt<ShowFn>(0x0078cb70u)(subject);
            }
            break;

        case 7:
            ::nfs::frontend::PostScreenEvent(
                Global<void*>(NFS_LOCATION_ADDRESS(kNoticeTarget)), reinterpret_cast<void*>(0x67bfa959u),
                nullptr, 0xff);
            if (::nfs::Named<FieldFn>(&::nfs::frontend::FieldOfNamed_591e90)(
                    Global<const char*>(NFS_LOCATION_ADDRESS(kNoticeName))) != nullptr) {
                ::nfs::CodeAt<ShowFn>(0x0078ccd0u)(subject);
            }
            AskFrontEndAgain();
            break;

        default:
            break;
    }

    ::nfs::frontend::OnlineContactUiState::RefreshPending() = 1;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0079d190, nfs::net::HandleSessionNotice_79d190);
NFS_DIAGNOSTIC_CODE(0x0079d190, nfs::net::HandleSessionNotice_79d190);
