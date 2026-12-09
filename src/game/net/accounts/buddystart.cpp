#include "core/original_data/shared/text_tokens.h"
#include "game/init/build_locale_data.h"
#include "game/string/string.h"
#include "game/frontend/online/selected_identity_storage.h"
#include "game/net/rooms/lobbycore.h"
#include "game/net/sessions/request_completion_session.h"
#include "game/net/parameters/parameter_value_reader.h"
#include "game/net/parameters/parameter_lookup.h"
#include "game/memory/allocation/heap.h"
#include "game/net/sessions/challenge_replies.h"
#include "game/net/transport/peer_handler_slots.h"
#include "game/thread/system_mutex.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
unsigned short Port_56e460();
void* SingletonAt9b4c08();
}  // namespace nfs::frontend
namespace nfs::net {
int Submit_836fa0(void* parser, void* first, void* second, void* third);
void BuddyCore_clearEAMStatusIcons();
void NFS_THISCALL ClosePeerSession_790df0(void* self);
void* FieldForTag_840c60(void* self, unsigned tag);
}  // namespace nfs::net
namespace nfs::str {
int Format(char* destination, const char* format, ...);
int ParseInt(const char* text, int fallback);
}  // namespace nfs::str
namespace nfs::sweep04 {
void* GetSingleton_79a9e0();
}  // namespace nfs::sweep04



// 0x0079E3A0, the opening of the buddy session. Its only caller in the image
// is UIOnlineLogin::ProcessLobbyLogin (0x00553980); the owner implementation
// is in frontend/online/online_login_lobby.cpp.
//
// Convention: `this` in ecx (`mov esi,ecx` at 0x0079E3A7) and `ret 0x10` at
// 0x0079E592 -- thiscall over four words. The first of the four is never
// read: the only reads of the incoming frame are [esp+0x250], [esp+0x254]
// and [esp+0x258] at 0x0079E4B1..0x0079E4BF, and the word at [esp+0x24C] is
// not among them. The caller hands it the player name all the same, which is
// why it is named and ignored rather than dropped from the signature -- the
// operand of `ret` counts it.
//
// The body is a chain of eight calls into the session layer, and every one of
// them is checked the same way: a result greater than nought is a failure,
// and the failure path closes the peer session (0x00790DF0) and answers the
// code. The successful way out answers nought -- what `xor eax,eax` leaves
// behind for the final fill at 0x0079E5FA.
//
// Three buffers live on the frame, and their sizes are taken from the
// original's own layout rather than rounded: the server name at [esp+0x08]
// is handed to 0x0083B210 with a capacity of 0x40; the address text at
// [esp+0x48] reaches up to the next slot, 0x100 bytes; and the copy of the
// key at [esp+0x148] runs to the end of the 0x240-byte frame, 0xF8 bytes.
//
// Two register loads of the original are dead and are named rather than
// written. `mov ecx,ds:0x91CF90; add ecx,0x134` at 0x0079E3E6 prepares an
// object for 0x0056E460, which reads the same global itself and never looks
// at ecx; and `mov ecx,esi` at 0x0079E5DF prepares one for 0x0078CE40, whose
// body is four calls with immediate arguments and no read of ecx at all.
// The same pair before 0x0056E340 at 0x0079E5B8 is live -- that one is
// thiscall and reads its object.

namespace nfs::net {
namespace {

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

inline void* Bytes(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

// 0x007EC1A7, ours since msvc/locks.cpp: thiscall, no stack words.
using MutexCreateFn = void NFS_THISCALL(void* self);

// 0x0083A020, ours since net/paramtext.cpp.

// 0x00836EA0, ours since net/docsession.cpp.

// 0x0056E460, ours since frontend/renderslots.cpp: reads its own global.
using PortFn = unsigned short();

// 0x004647C0 and 0x00460C70, ours since string/format.cpp and
// string/string.cpp.
using FormatFn = int(char* destination, const char* format, ...);

// 0x00836FA0 submits the startup request before the peer handlers are installed.
using SubmitFn = int(void* parser, void* first, void* second, void* third);

// 0x00794F80, 0x00840C60, 0x0083A670, 0x0083ABC0 and 0x0083B210 -- the
// configuration lookup, all ours.
using FieldForTagFn = void*(void* self, unsigned tag);
using ParseIntFn = int(const char* text, int fallback);

// 0x00790DF0, ours since net/peersession.cpp.
using CloseFn = void NFS_THISCALL(void* self);

// 0x0078C730, 0x0079A9E0 and 0x0078CE40.
using SingletonObjFn = void*();
using ClearIconsFn = void();

// The registry the settings object sits 0x134 into, and the static text the
// port is printed into -- 0x009B41CC is the original's own buffer, not a
// frame slot.
constexpr auto kRegistry = NFS_DATA_LOCATION(bss_0091CF90);
constexpr auto kPortText = NFS_DATA_LOCATION(bss_009B41CC);

inline void* Settings() {
    return Bytes(Global<void*>(NFS_LOCATION_ADDRESS(kRegistry)), 0x134u);
}

}  // namespace

int NFS_THISCALL StartBuddySession_79e3a0(void* self, const char* /*name*/,
                                          const char* key, void* handler,
                                          void* owner) {
    char server[0x40];
    char address[0x100];
    char copied[0xf8];

    ::nfs::thread::SystemMutex::Initialize(
        reinterpret_cast<void*>(NFS_ADDR(NFS_OBJ(bss_009B46EC, .unk_00))));
    At<unsigned char>(self, 0x975) = 0;

    void* const session = ::nfs::net::RequestCompletionSession::CreateWithHooks(
        CodeAddress<void*>(0x0078af30u),
        reinterpret_cast<void*>(&::nfs::memory::HeapFree),
        reinterpret_cast<void*>(NFS_AT(data_00905DC4)),
        reinterpret_cast<void*>(NFS_AT(rdata_008B70D8, 0xc)));
    At<void*>(self, 0xf8) = session;

    ::nfs::net::RequestCompletionSession::AttachNotificationSink(
        static_cast<::nfs::net::RequestCompletionSession*>(session), reinterpret_cast<unsigned>(self),
        CodeAddress<void*>(0x0078f500u));

    ::nfs::Named<FormatFn>(&::nfs::str::Format)(
        reinterpret_cast<char*>(NFS_LOCATION_ADDRESS(kPortText)),
        reinterpret_cast<const char*>(NFS_AT(rdata_0089D748, 0x1c)),
        static_cast<unsigned>(::nfs::Named<PortFn>(&::nfs::frontend::Port_56e460)()));

    int code = ::nfs::Named<SubmitFn>(&::nfs::net::Submit_836fa0)(
        At<void*>(self, 0xf8), reinterpret_cast<void*>(NFS_LOCATION_ADDRESS(kPortText)),
        reinterpret_cast<void*>(0x6e667336u),
        const_cast<char*>(init::BuildLocale().languageEnglish));

    if (code <= 0) {
        code = PeerHandlerSlots::SetMessage(
            At<void*>(self, 0xf8), CodeAddress<const void*>(0x0079ae50u), self);
    }
    if (code <= 0) {
        code = PeerHandlerSlots::SetJoin(
            At<void*>(self, 0xf8), CodeAddress<const void*>(0x0078f4d0u), self);
    }
    if (code <= 0) {
        code = PeerHandlerSlots::SetLeave(
            At<void*>(self, 0xf8), CodeAddress<const void*>(0x0079abd0u), self);
    }
    if (code <= 0) {
        code = PeerHandlerSlots::SetClose(
            At<void*>(self, 0xf8), CodeAddress<const void*>(0x0078f4f0u), self);
    }

    if (code <= 0) {
        At<void*>(self, 0x100) = handler;
        At<void*>(self, 0x104) = owner;

        ::nfs::str::Copy(copied, key);
        ::nfs::Named<FormatFn>(&::nfs::str::Format)(
            address, reinterpret_cast<const char*>(NFS_AT(joinedNamesFormat)),
            reinterpret_cast<const char*>(NFS_AT(data_00905DD0)),
            reinterpret_cast<const char*>(NFS_AT(data_00905DC4)));

        server[0] = '\0';
        void* const holder =
            At<void*>(::nfs::net::LobbyCore::Global(), 0x38);
        const char* const text = static_cast<const char*>(
            ::nfs::Named<FieldForTagFn>(&::nfs::net::FieldForTag_840c60)(holder, 0x636f6e66u));

        const int port = ::nfs::Named<ParseIntFn>(&::nfs::str::ParseInt)(
            ::nfs::net::ParameterLookup::Find(
                text, reinterpret_cast<const char*>(NFS_AT(rdata_008B70D8))),
            0x34c1);
        ::nfs::net::ParameterValueReader::Read(
            ::nfs::net::ParameterLookup::Find(
                text, reinterpret_cast<const char*>(NFS_AT(rdata_008B70C8))),
            server, 0x40, reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel)));

        code = ::nfs::net::RequestCompletionSession::Restart(
            static_cast<::nfs::net::RequestCompletionSession*>(At<void*>(self, 0xf8)), server,
            reinterpret_cast<void*>(static_cast<unsigned>(port)), copied,
            address);
    }

    if (code > 0) {
        ::nfs::Named<CloseFn>(&::nfs::net::ClosePeerSession_790df0)(self);
        return code;
    }

    At<int>(self, 0xfc) = 1;

    void* const channels =
        At<void*>(::nfs::net::LobbyCore::Global(), 0x38);
    const char* const who = ::nfs::frontend::SelectedIdentityStorage(Settings());
    At<void*>(self, 0x108) = ChallengeReplies::Create(
        static_cast<SessionRequestQueue*>(channels), who,
        CodeAddress(0x00792680u), self, 0x1d4c0u);

    void* const target = ::nfs::Named<SingletonObjFn>(&::nfs::frontend::SingletonAt9b4c08)();
    void* const chat = ::nfs::Named<SingletonObjFn>(&::nfs::sweep04::GetSingleton_79a9e0)();
    At<unsigned>(chat, 0x18) = CodeAddress(0x0079d190u);
    At<void*>(chat, 0x1c) = target;
    ::nfs::Named<ClearIconsFn>(&::nfs::net::BuddyCore_clearEAMStatusIcons)();

    ::nfs::ZeroWordsBlock(Bytes(self, 0x55u), 0x28u);
    return 0;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0079e3a0, nfs::net::StartBuddySession_79e3a0);
NFS_DIAGNOSTIC_CODE(0x0079e3a0, nfs::net::StartBuddySession_79e3a0);
