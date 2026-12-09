#include "core/original_data/shared/text_tokens.h"
#include "game/runtime/flow/manager.h"
#include "game/frontend/online/lobbygamesessions.h"
#include "game/net/parameters/parameter_lookup.h"
#include "game/net/rooms/lobbycore.h"
#include "game/net/sessions/pending_request_list.h"
#include "game/net/parameters/escaped_parameter.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {

void NFS_THISCALL ApplyGameFlags_79b3a0(void* self);
void NFS_THISCALL ResetContext_790a30(void* self);
}  // namespace nfs::net
namespace nfs::str {
int ParseInt(const char* text, int fallback);
}  // namespace nfs::str
namespace nfs::sweep49 {
void ReadAccount_845150(void* out, const char* text);
}  // namespace nfs::sweep49



// 0x0079B520 -- 337 bytes, cdecl, three stack words, bare `ret`, and nothing
// deliberate in eax: every path that does not end in a forwarded call falls
// out with whatever was last computed, and MSVC puts no `xor eax,eax` on any
// of them.
//
// Callers: 0x0079B780 and 0x0079C840. The second registers it -- `push esi;
// push 0x79B520; push 0x4` into 0x0078FFB0 -- as the handler for code 4 with
// esi for its context, and the first takes it back out again. So the first
// stack word is the code the dispatcher matched, which the body never looks
// at; the second is the message and the third the context.
//
// Nothing happens at all unless ds:0x925E90 is 3 (0x0079B528). After that the
// fourcc at message+8 chooses one of two arms.
//
// 'tesu' (0x75736574) -- 0x0079B54A. A context whose word at +0x1C is -1 is
// left alone. Otherwise the two words at +0x100 and +0x104 go to -1 and the
// text at message+0x10 is searched for the key "N" at 0x008B6F0C:
//
//   * found: 0x00845150 reads the account out of that text into context+0x1C;
//     [ds:0x91CF90]+0x13C decides what follows -- 1 means 0x0079B3A0, 0 means
//     0x00798800 with a zero, and anything else neither, since the two tests
//     at 0x0079B595 and 0x0079B5AC are separate. Then the function pointer at
//     context+0x14, when there is one, is called with (1, context+0x1C,
//     context+0x18).
//   * not found: the key "I" at 0x008B6FE8 is looked up instead and parsed as
//     a number; only when it equals the word already at context+0x1C does
//     0x00790A30 run.
//
// 'yalp' (0x706C6179) -- 0x0079B607, and only while [ds:0x91CF90]+0x13C is
// zero. A 0x60-byte buffer -- the whole of `sub esp,0x60` -- is zeroed by the
// byte/0x17 words/half word/byte run at 0x0079B61D..0x0079B641, given the
// "NAME" of context+0x44 by 0x0083C880, and handed to 0x00793340 on the
// singleton with the tag 0x7561646D and five zeroes behind it.

namespace nfs::net {
namespace {

// 0x0083A670 -- cdecl, two stack words. Ours:
// ::nfs::net::ParameterLookup::Find.
// 0x00845150 -- cdecl, two stack words. Ours:
// nfs::sweep49::ReadAccount_845150.
using ReadAccountFn = void(void* out, const char* text);
// 0x0079B3A0 -- thiscall, no stack words. Ours:
// nfs::net::ApplyGameFlags_79b3a0.
using ApplyFn = void NFS_THISCALL(void* self);
// 0x00798800 -- thiscall, one stack word, `ret 0x4`. Ours:
// nfs::frontend::LobbyGameSessions::PublishDetails.
// 0x0083ABC0 -- cdecl, two stack words. Ours: nfs::str::ParseInt.
using ParseFn = int(const char* text, int fallback);
// 0x00790A30 -- thiscall, no stack words, bare `ret`. Still the game's.
using ResetFn = void NFS_THISCALL(void* self);
// 0x0083C880 -- cdecl, four stack words. Ours: nfs::net::PutEscapedParameter.
// 0x00794F80 -- cdecl, no arguments. Ours:
// ::nfs::net::LobbyCore::Global.
// PendingRequestList::AllocateAndLink retains the 793340 request packet.
// The pointer the context keeps at +0x14: cdecl, three stack words -- the
// caller takes them off with `add esp,0xc` at 0x0079B5CD.
using NotifyFn = void(int first, void* account, void* second);

constexpr auto kStateWord = NFS_DATA_LOCATION(publishedGameFlow, 0x20);
constexpr auto kStage = NFS_DATA_LOCATION(bss_0091CF90);
constexpr auto kKeyName = NFS_DATA_LOCATION(rdata_008B6F04, 0x8);   // "N"
constexpr auto kKeyIndex = NFS_DATA_LOCATION(rdata_008B6FE0, 0x8);  // "I"
constexpr auto kKeyLabel = NFS_DATA_LOCATION(nameFieldToken);  // "NAME"

constexpr unsigned kUserTag = 0x75736574u;
constexpr unsigned kPlayTag = 0x706c6179u;
constexpr unsigned kQueueTag = 0x7561646du;

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
inline T Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

inline const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

}  // namespace

void HandleUserOrPlayMessage_79b520(int, void* message, void* context) {
    if (Global<int>(NFS_LOCATION_ADDRESS(kStateWord)) != 3) {
        return;
    }

    const unsigned tag = At<unsigned>(message, 8);
    if (tag == kUserTag) {
        void* const account = static_cast<unsigned char*>(context) + 0x1c;
        if (At<int>(context, 0x1c) == -1) {
            return;
        }
        At<int>(context, 0x100) = -1;
        At<int>(context, 0x104) = -1;

        const char* const text = At<const char*>(message, 0x10);
        if (::nfs::net::ParameterLookup::Find(text, Text(NFS_LOCATION_ADDRESS(kKeyName))) !=
            nullptr) {
            ::nfs::Named<ReadAccountFn>(&::nfs::sweep49::ReadAccount_845150)(account, text);

            if (At<int>(Global<void*>(NFS_LOCATION_ADDRESS(kStage)), 0x13c) == 1) {
                ::nfs::Named<ApplyFn>(&::nfs::net::ApplyGameFlags_79b3a0)(context);
            }
            if (At<int>(Global<void*>(NFS_LOCATION_ADDRESS(kStage)), 0x13c) == 0) {
                static_cast<::nfs::frontend::LobbyGameSessions*>(context)->PublishDetails(0u);
            }

            NotifyFn* const notify = At<NotifyFn*>(context, 0x14);
            if (notify != nullptr) {
                notify(1, account, At<void*>(context, 0x18));
            }
            return;
        }

        const int parsed = ::nfs::Named<ParseFn>(&::nfs::str::ParseInt)(
            ::nfs::net::ParameterLookup::Find(text, Text(NFS_LOCATION_ADDRESS(kKeyIndex))), 0);
        if (parsed == At<int>(context, 0x1c)) {
            ::nfs::Named<ResetFn>(&::nfs::net::ResetContext_790a30)(context);
        }
        return;
    }

    if (tag != kPlayTag) {
        return;
    }
    if (At<int>(Global<void*>(NFS_LOCATION_ADDRESS(kStage)), 0x13c) != 0) {
        return;
    }

    // The byte / 0x17 words / half word / byte run at 0x0079B61D. Written as
    // a loop GCC would hand it to memset, where the original makes no call.
    unsigned char request[0x60];
    request[0] = 0;
    ::nfs::FillWords(request + 1, 0u, 0x17u);
    request[0x5d] = 0;
    request[0x5e] = 0;
    request[0x5f] = 0;

    ::nfs::net::PutEscapedParameter(
        reinterpret_cast<char*>(request), 0x60, Text(NFS_LOCATION_ADDRESS(kKeyLabel)),
        static_cast<const char*>(context) + 0x44);

    ::nfs::net::PendingRequestList::AllocateAndLink(
        ::nfs::net::LobbyCore::Global(),
        kQueueTag, request, 0u, nullptr, 0u,
        0u, 0);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0079b520, nfs::net::HandleUserOrPlayMessage_79b520);
NFS_DIAGNOSTIC_CODE(0x0079b520, nfs::net::HandleUserOrPlayMessage_79b520);
