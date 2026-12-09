#include "core/original_data/shared/text_tokens.h"
#include "game/frontend/online/online_contact_ui_state.h"
#include "game/frontend/online/session_status.h"
#include "game/string/string.h"
#include "game/frontend/online/selected_identity_storage.h"
#include "game/net/rooms/lobbycore.h"
#include "game/net/sessions/document_pending_entries.h"
#include "game/net/sessions/request_completion_session.h"
#include "game/net/sessions/challenge_replies.h"
#include "game/net/transport/peer_handler_slots.h"
#include "game/thread/system_mutex.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::net {
int IsClear_838160(const void* owner);;
using IsClear_838160Fn = int(const void* owner);;
}  // namespace nfs::net

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void* SingletonAt9b4c08();
}  // namespace nfs::frontend
namespace nfs::net {
void DropCallback_837090(void* stream);
void NFS_THISCALL PublishLocal_7914b0(void* self);
void* At_8376d0(void* self, int index);
void* OnceObject_793910();
}  // namespace nfs::net
namespace nfs::str {
int Compare(const char* left, const char* right);
}  // namespace nfs::str
namespace nfs::sweep04 {
void* GetSingleton_79a9e0();
}  // namespace nfs::sweep04



// Three bodies of the peer session -- the object whose live connection sits at
// +0xF8 and whose roster of names sits at +0x55.
//
// 0x00790C80 -- step away from the session: unhook the four handlers, write
//               down who was on it, and let the invitation object go.
// 0x00790DF0 -- close it for good: the same unhooking, then tell everyone who
//               is still marked as invited, destroy the connection and clear
//               every word that pointed at it.
// 0x0079E230 -- come back to it: hook the four handlers again, make a fresh
//               invitation object, and re-invite everyone whose name the first
//               of the three wrote down.
//
// The roster is what ties them together. It is ten slots of sixteen bytes at
// +0x55 -- 0x28 words, which is exactly the `rep stos` both of the other two
// end with -- and the flag at +0x975 says which side of the pair the object is
// on: 0x00790C80 raises it, and the other two clear it.
//
// The four handler slots are the same four addresses every time and in the same
// order: 0x00837100, 0x00836FD0, 0x00837130 and 0x008370D0. Stepping away
// passes null for the handler and null for its context; coming back passes the
// real handler and the session as context.

//
// A note on the calls below. Where the address is one the module has already
// replaced -- and most of the helpers this file reaches are -- the call is
// written `CodeAt` and not `OriginalAt`: the two differ only in what they
// assert, and `make abi` refuses OriginalAt on an address we have replaced,
// because such a call reaches our own body rather than the game's. The
// remaining OriginalAt calls are the addresses nothing in the tree stands on.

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

void* Offset(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

// 0x00572E80 -- cdecl, two stack words (`[esp+0x4]` and, behind one push,
// `[esp+0xc]`), plain `ret`: raise or drop bit `1 << which` of the word at
// 0x0091D264. The four calls at the head of both teardowns drop bits 0 to 3.

// 0x008376D0 -- cdecl, two stack words, plain `ret`: entry number `index` of
// the connection, or null.
using EntryAtFn = void*(void* link, int index);

// 0x00838160 -- cdecl, one stack word, plain `ret`, folded to 0 or 1: whether
// the entry is one whose name is worth writing down.
using IsWantedFn = int(void* entry);

// 0x00837B70 -- cdecl, one stack word, plain `ret`: the entry's flag word. Only
// bit 0x400000 is looked at here.

// 0x00460C70 -- bStrCpy, cdecl, two stack words.

// 0x00837090 -- cdecl, one stack word: drop the connection's own callback.
using ClearOwnerFn = void(void* link);

// 0x00839440 -- cdecl, one stack word: the tail of stepping away.
using StepAwayFn = int (void* link);

// 0x007EC1B2 was the native thiscall entry for deleting the mutex at self+4. The original
// reaches it by a tail jump with 0x009B46EC in ecx.
using DeleteLockFn = void NFS_THISCALL(void* self);

// The addresses 0x0079E230 adds on top of those.

// 0x00837000 -- cdecl, one stack word: ready the connection for handlers. It
// ends in a tail jump and so carries no `ret` of its own.
// The full container pointer returned by Close is ignored at this call.

// 0x00794F80 -- cdecl, no arguments: the owner of the request list, the same
// singleton src/game/net/legacy/auxrequests.cpp asks for. Ours already, so CodeAt.

// 0x0056E340 -- thiscall, no stack words: the text of a localised string, the
// object being the table at 0x0091CF90 + 0x134.

// 0x0078C730 and 0x0079A9E0 -- cdecl, no arguments.
using MakeTokenFn = void*();
using SessionRecordFn = void*();

// 0x00460C50 -- bStrLen; 0x00460D20 -- bStrCmp. Both cdecl.
using StrCmpFn = int(const char* left, const char* right);

// 0x00839770 -- cdecl, three stack words: invite the named peer.

// 0x008378E0 -- cdecl, three stack words: name the session and its language.
using DescribeFn = void(void* link, const char* product, const char* language);

// 0x00793910 -- cdecl, no arguments; 0x007914B0 -- thiscall on its answer.
using PendingListFn = void*();
using FlushPendingFn = void NFS_THISCALL(void* self);

constexpr unsigned kLink = 0xf8u;        // the live connection
constexpr unsigned kInvite = 0x108u;     // the invitation object
constexpr unsigned kRoster = 0x55u;      // ten slots of sixteen bytes
constexpr unsigned kRosterWords = 0x28u; // what the `rep stos` clears
constexpr unsigned kRosterSlots = 10u;
constexpr unsigned kStride = 0x10u;
constexpr unsigned kJoined = 0x968u;
constexpr unsigned kSteppedAway = 0x975u;
constexpr auto kState = NFS_DATA_LOCATION(bss_0091CF90); // its +0x19C gates the roster

// The four handlers 0x0079E230 puts back, in the order the original hooks them.
constexpr unsigned kOnMessage = 0x0079ae50u;
constexpr unsigned kOnJoin = 0x0078f4d0u;
constexpr unsigned kOnLeave = 0x0079abd0u;
constexpr unsigned kOnClose = 0x0078f4f0u;

void DropSessionBits() {
    for (int which = 0; which < 4; ++which) {
        ::nfs::frontend::session_status::SetBit(which, 0);
    }
}

int LinkCount(void* link) {
    if (link == nullptr) {
        return 0;
    }
    return RequestCompletionSession::CountFlaggedPeers(
        static_cast<RequestCompletionSession*>(link));
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x00790C80. thiscall, no stack words, plain `ret`, no answer.
//
// A session already stepped away from is left alone: the flag at +0x975 is the
// first thing read and the only way out when it stands.
//
// The roster is written before anything is unhooked, and it is written from the
// connection itself rather than from anything kept: for each entry the game
// still holds, if the state at 0x0091CF90 says the match is really running
// (+0x19C at two), if the entry answers 0x00838160, and if fewer than ten names
// have been taken, the entry's name is copied into the next slot. The slot
// pointer only advances when a name was taken, so the ten slots fill from the
// front with no holes.
//
// The connection is re-read out of the object on every turn of that loop, which
// is why it is read again here and not carried: nothing in the loop can clear
// it, but the original does not assume so.
//
// Then the four handlers are unhooked with null and null, the joined flag is
// dropped on both the object and the global at 0x0091CA8C, the invitation
// object is cancelled and given back, and the connection is told it has stepped
// away. The flag at +0x975 goes up last, so that a throw -- or, here, a crash
// -- part way through leaves it looking like a session still joined.
void NFS_THISCALL SuspendPeerSession_790c80(void* self) {
    if (At<unsigned char>(self, kSteppedAway) != 0) {
        return;
    }

    DropSessionBits();

    const int count = LinkCount(At<void*>(self, kLink));

    int kept = 0;
    if (count > 0) {
        char* slot = static_cast<char*>(Offset(self, kRoster));
        for (int index = 0; index < count; ++index) {
            void* const link = At<void*>(self, kLink);
            if (link == nullptr) {
                continue;
            }
            if (At<int>(Global<void*>(NFS_LOCATION_ADDRESS(kState)), 0x19c) < 2) {
                continue;
            }
            void* const entry =
                ::nfs::Named<EntryAtFn>(&::nfs::net::At_8376d0)(link, index);
            if (entry == nullptr) {
                continue;
            }
            if (::nfs::Named<::nfs::net::IsClear_838160Fn>(&::nfs::net::IsClear_838160)(entry) == 0) {
                continue;
            }
            if (kept >= static_cast<int>(kRosterSlots)) {
                continue;
            }
            ::nfs::str::Copy(
                slot, DocumentPendingEntries::Name(
                    static_cast<const DocumentPendingEntries*>(entry)));
            ++kept;
            slot += kStride;
        }
    }

    ::nfs::Named<ClearOwnerFn>(&::nfs::net::DropCallback_837090)(At<void*>(self, kLink));
    PeerHandlerSlots::SetMessage(At<void*>(self, kLink), nullptr, nullptr);
    PeerHandlerSlots::SetJoin(At<void*>(self, kLink), nullptr, nullptr);
    PeerHandlerSlots::SetLeave(At<void*>(self, kLink), nullptr, nullptr);
    PeerHandlerSlots::SetClose(At<void*>(self, kLink), nullptr, nullptr);

    At<unsigned char>(self, kJoined) = 0;
    ::nfs::StoreWordAt(NFS_ADDR(::nfs::frontend::OnlineContactUiState::InvitationMode()), 0);

    void* const invite = At<void*>(self, kInvite);
    if (invite != nullptr) {
        ChallengeReplies::DeclineInvitation(static_cast<ChallengeReplySessionPrefix*>(invite), 0);
        ChallengeReplies::Destroy(
            static_cast<ChallengeReplySessionPrefix*>(At<void*>(self, kInvite)));
    }
    ::nfs::StoreWord(self, kInvite, static_cast<void*>(nullptr));
    ::nfs::net::RequestCompletionSession::LeaveSession(
        static_cast<::nfs::net::RequestCompletionSession*>(At<void*>(self, kLink)));

    At<unsigned char>(self, kSteppedAway) = 1;
}

// ---------------------------------------------------------------------------
// 0x00790DF0. thiscall, no stack words, plain `ret`, no answer -- none of its
// three callers reads eax, and the two that could overwrite it at once.
//
// The flag at +0x975 is cleared first and unconditionally, before the test that
// can end the body: an object with no connection is already closed, and saying
// so is the whole of what happens to it.
//
// The loop here is the mirror of the one in 0x00790C80. That one reads names
// out to keep them; this one tells every entry whose flags carry 0x400000 that
// the session is over, through 0x00838360 with a 1 and two nulls. The two loops
// share their guards -- the connection re-read each turn, the state at
// 0x0091CF90 at two -- because they are the same walk over the same entries.
//
// What follows is the teardown proper, and its order is the original's: the
// four handlers unhooked, both halves of the shutdown, then every word that
// pointed at the connection cleared -- +0xFC, +0x100, +0x104 and +0xF8 itself.
// The invitation object goes after those, the roster is cleared last, and the
// body leaves through a tail jump into the lock deleter with 0x009B46EC in ecx.
void NFS_THISCALL ClosePeerSession_790df0(void* self) {
    At<unsigned char>(self, kSteppedAway) = 0;
    if (At<void*>(self, kLink) == nullptr) {
        return;
    }

    At<unsigned char>(self, kJoined) = 0;
    ::nfs::StoreWordAt(NFS_ADDR(::nfs::frontend::OnlineContactUiState::InvitationMode()), 0);

    DropSessionBits();

    const int count = LinkCount(At<void*>(self, kLink));

    for (int index = 0; index < count; ++index) {
        void* const link = At<void*>(self, kLink);
        if (link == nullptr) {
            continue;
        }
        if (At<int>(Global<void*>(NFS_LOCATION_ADDRESS(kState)), 0x19c) < 2) {
            continue;
        }
        void* const entry =
            ::nfs::Named<EntryAtFn>(&::nfs::net::At_8376d0)(link, index);
        if (entry == nullptr) {
            continue;
        }
        if ((::nfs::net::DocumentPendingEntries::TakeNotificationFlags(static_cast<::nfs::net::DocumentPendingEntries*>(entry)) & 0x400000u) ==
            0) {
            continue;
        }
        const char* const name = DocumentPendingEntries::Name(
            static_cast<const DocumentPendingEntries*>(entry));
        ::nfs::CodeAt<void(void*, const char*, int, int, int)>(0x00838360u)(
            At<void*>(self, kLink), name, 1, 0, 0);
    }

    if (At<void*>(self, kLink) != nullptr) {
        ::nfs::StoreWord(self, 0xfc, 0);
        ::nfs::Named<ClearOwnerFn>(&::nfs::net::DropCallback_837090)(At<void*>(self, kLink));
    }

    PeerHandlerSlots::SetMessage(At<void*>(self, kLink), nullptr, nullptr);
    PeerHandlerSlots::SetJoin(At<void*>(self, kLink), nullptr, nullptr);
    PeerHandlerSlots::SetLeave(At<void*>(self, kLink), nullptr, nullptr);
    ::nfs::net::RequestCompletionSession::Shutdown(
        static_cast<::nfs::net::RequestCompletionSession*>(At<void*>(self, kLink)));
    ::nfs::net::RequestCompletionSession::Destroy(
        static_cast<::nfs::net::RequestCompletionSession*>(At<void*>(self, kLink)));

    ::nfs::StoreWord(self, 0xfc, 0);
    ::nfs::StoreWord(self, 0x100, 0);
    ::nfs::StoreWord(self, 0x104, 0);
    ::nfs::StoreWord(self, kLink, static_cast<void*>(nullptr));
    At<unsigned char>(self, kJoined) = 0;
    ::nfs::StoreWordAt(NFS_ADDR(::nfs::frontend::OnlineContactUiState::InvitationMode()), 0);

    void* const invite = At<void*>(self, kInvite);
    if (invite != nullptr) {
        ChallengeReplies::DeclineInvitation(static_cast<ChallengeReplySessionPrefix*>(invite), 0);
        ChallengeReplies::Destroy(
            static_cast<ChallengeReplySessionPrefix*>(At<void*>(self, kInvite)));
    }
    ::nfs::StoreWord(self, kInvite, static_cast<void*>(nullptr));

    __builtin_memset(Offset(self, kRoster), 0, kRosterWords * 4u);

    ::nfs::thread::SystemMutex::Destroy(
        reinterpret_cast<void*>(NFS_ADDR(NFS_OBJ(bss_009B46EC, .unk_00))));
}

// ---------------------------------------------------------------------------
// 0x0079E230. thiscall, no stack words, plain `ret`, and the answer is in eax.
//
// The four handlers go back on one after another, and each answer is tested at
// once: the first that comes back above zero closes the session again through
// 0x00790DF0 and is returned as the answer. That is why the four cannot be
// written as a loop over a table -- the failing one is what the caller is told.
// Success is zero, and the body only reaches the rest of itself when the fourth
// answered zero or less.
//
// The invitation object is made from the localised title at 0x0091CF90 + 0x134
// and the body at 0x00792680, with the session as its context and a timeout of
// 0x1D4C0 -- two minutes in milliseconds. It lands at +0x108, the same word the
// other two release.
//
// Then the roster is spent. All ten slots are walked whatever they hold; an
// empty one is skipped by its length, and a slot holding our own localised name
// is skipped by the comparison -- there is no point inviting ourselves. Every
// other name is invited with 0x40. The roster is cleared straight after, so a
// name is spent once; the clear is the same 0x28 words 0x00790DF0 ends with.
//
// The tail names the session for the browser -- "BlackBox Games" in "English",
// both literals of the original -- and flushes whatever was waiting on
// 0x00793910. It runs only with a connection: without one there is nothing to
// name.
int NFS_THISCALL ResumePeerSession_79e230(void* self) {
    ::nfs::net::RequestCompletionSession::Close(
        static_cast<::nfs::net::RequestCompletionSession*>(At<void*>(self, kLink)));

    int failed = PeerHandlerSlots::SetMessage(
        At<void*>(self, kLink), CodeAddress<const void*>(kOnMessage),
        self);
    if (failed <= 0) {
        failed = PeerHandlerSlots::SetJoin(
            At<void*>(self, kLink), CodeAddress<const void*>(kOnJoin),
            self);
    }
    if (failed <= 0) {
        failed = PeerHandlerSlots::SetLeave(
            At<void*>(self, kLink), CodeAddress<const void*>(kOnLeave),
            self);
    }
    if (failed <= 0) {
        failed = PeerHandlerSlots::SetClose(
            At<void*>(self, kLink), CodeAddress<const void*>(kOnClose),
            self);
    }
    if (failed > 0) {
        // The original reaches the close by address, and the address is one we
        // have replaced -- so the call is CodeAt and not the name. A by-name
        // call would quietly reach our copy even where a neighbouring plugin
        // owns the bytes at 0x00790DF0; going by address gives whoever owns
        // them the answer, which is what the original does.
        ::nfs::Named<void NFS_THISCALL(void*)>(&::nfs::net::ClosePeerSession_790df0)(self);
        return failed;
    }

    void* const owner = ::nfs::net::LobbyCore::Global();
    auto* const channels = static_cast<SessionRequestQueue*>(At<void*>(owner, 0x38));
    const char* const title = ::nfs::frontend::SelectedIdentityStorage(
        Offset(Global<void*>(NFS_LOCATION_ADDRESS(kState)), 0x134));
    ::nfs::StoreWord(self, kInvite,
        ChallengeReplies::Create(channels, title, CodeAddress(0x00792680u), self, 0x1d4c0u));

    void* const token = ::nfs::Named<MakeTokenFn>(&::nfs::frontend::SingletonAt9b4c08)();
    void* const record = ::nfs::Named<SessionRecordFn>(&::nfs::sweep04::GetSingleton_79a9e0)();
    ::nfs::StoreWord(record, 0x1c, token);
    ::nfs::StoreWord(record, 0x18,
                     CodeAddress<void*>(0x0079d190u));

    char* name = static_cast<char*>(Offset(self, kRoster));
    for (unsigned slot = 0; slot < kRosterSlots; ++slot) {
        if (static_cast<int>(::nfs::str::Length(name)) > 0) {
            const char* const mine =
                ::nfs::frontend::SelectedIdentityStorage(
                    Offset(Global<void*>(NFS_LOCATION_ADDRESS(kState)), 0x134));
            if (::nfs::Named<StrCmpFn>(&::nfs::str::Compare)(mine, name) != 0) {
                ::nfs::net::RequestCompletionSession::SendPayloadRequest(
                    static_cast<::nfs::net::RequestCompletionSession*>(At<void*>(self, kLink)), name, reinterpret_cast<void*>(0x40));
            }
        }
        name += kStride;
    }
    __builtin_memset(Offset(self, kRoster), 0, kRosterWords * 4u);

    if (At<void*>(self, kLink) != nullptr) {
        ::nfs::CodeAt<DescribeFn>(0x008378e0u)(
            At<void*>(self, kLink), reinterpret_cast<const char*>(NFS_AT(rdata_008B6E00)),
            reinterpret_cast<const char*>(NFS_AT(englishLanguageName)));
        ::nfs::Named<FlushPendingFn>(&::nfs::net::PublishLocal_7914b0)(
            ::nfs::Named<PendingListFn>(&::nfs::net::OnceObject_793910)());
    }

    At<unsigned char>(self, kSteppedAway) = 0;
    return 0;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00790c80, nfs::net::SuspendPeerSession_790c80);
NFS_DIAGNOSTIC_CODE(0x00790c80, nfs::net::SuspendPeerSession_790c80);
NFS_BIND_CODE(0x00790df0, nfs::net::ClosePeerSession_790df0);
NFS_DIAGNOSTIC_CODE(0x00790df0, nfs::net::ClosePeerSession_790df0);
NFS_BIND_CODE(0x0079e230, nfs::net::ResumePeerSession_79e230);
NFS_DIAGNOSTIC_CODE(0x0079e230, nfs::net::ResumePeerSession_79e230);
