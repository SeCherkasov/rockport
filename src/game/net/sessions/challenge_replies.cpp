#include "game/net/parameters/parameter_lookup.h"
#include "game/runtime/diagnostics/stack_cookie.h"
#include "game/net/parameters/parameter_value_reader.h"
#include "game/net/sessions/challenge_replies.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend { void* SingletonAt9b4c08(); }

namespace nfs::net {
namespace {
using ReplyHandler = void(ChallengeReplySessionPrefix*, ChallengeReplyRecord*, void*);

const unsigned char* Bytes(unsigned address) {
    auto* place = reinterpret_cast<const unsigned char*>(address);
    asm("" : "+r"(place));
    return place;
}
bool SameFiveBytes(const unsigned char* left, const unsigned char* right) {
    return left[0] == right[0] && left[1] == right[1] &&
           left[2] == right[2] && left[3] == right[3] && left[4] == right[4];
}
}

void ChallengeReplies::ReadMode(volatile ChallengeReplyFrame& frame,
                                volatile ChallengeReplyMessagePrefix& message,
                                volatile ChallengeReplySessionPrefix& session) {
    // The eight-byte buffer is intentionally not initialized. Missing fields
    // keep the same provider-defined/unwritten bytes as the physical callback.
    char* const mode = const_cast<char*>(frame.mode);
    void* const pulled = static_cast<void*>(const_cast<char*>(ParameterLookup::Find(
        static_cast<const char*>(message.payload),
        reinterpret_cast<const char*>(NFS_AT(rdata_008C6814)))));
    ::nfs::net::ParameterValueReader::Read(
        static_cast<const char*>(pulled),
        mode,
        5,
        static_cast<const char*>(reinterpret_cast<void*>(NFS_AT(sharedZeroSentinel))));
    const auto* seen = reinterpret_cast<const unsigned char*>(mode);
    if (SameFiveBytes(seen, Bytes(NFS_AT(rdata_008C680C))) ||
        SameFiveBytes(seen, Bytes(NFS_AT(rdata_008C6804)))) {
        session.replyState = 3u;
        return;
    }
    ClearReply(session);
}

void ChallengeReplies::InvokeHandler(volatile ChallengeReplyFrame& frame,
                                     volatile ChallengeReplyMessagePrefix& message,
                                     volatile ChallengeReplySessionPrefix& session,
                                     unsigned inner) {
    frame.record.sessionValue = session.value_04;
    const unsigned wordEight = message.word_08;
    const unsigned wordSixteen = reinterpret_cast<unsigned>(message.payload);
    frame.record.word_0c = inner;
    void* const context = session.handlerContext;
    frame.record.word_08 = wordEight;
    frame.record.zero = 0u;
    frame.record.word_10 = wordSixteen;
    const unsigned handler = session.handler;
    reinterpret_cast<ReplyHandler*>(handler)(
        const_cast<ChallengeReplySessionPrefix*>(&session),
        const_cast<ChallengeReplyRecord*>(&frame.record), context);
}

void ChallengeReplies::ClearReply(volatile ChallengeReplySessionPrefix& session) {
    session.replyState = 0u;
    session.unk_2c = 0u;
}

void ChallengeReplies::CheckFrame(unsigned cookie) {
    runtime::StackCookie::Check(cookie);
}

// 0x0083D1C0, cdecl3/RET0. Message and session are held before the first
// publication. Native has an early raw cookie and normal-path checks, no EH.
void ChallengeReplies::Dispatch(void*, ChallengeReplyMessagePrefix* message,
                                ChallengeReplySessionPrefix* session) {
    ChallengeReplyFrame storage;
    volatile ChallengeReplyFrame& frame = storage;
    frame.cookie = runtime::StackCookie::Capture();
    auto* heldSessionPointer = session;
    auto* heldMessagePointer = message;
    // Keep the consumed input values independently of their incoming homes
    // before publishing pending, including across arbitrary reply callbacks.
    asm volatile("" : "+r"(heldSessionPointer), "+r"(heldMessagePointer) : : "memory");
    auto& heldSession = *static_cast<volatile ChallengeReplySessionPrefix*>(heldSessionPointer);
    auto& heldMessage = *static_cast<volatile ChallengeReplyMessagePrefix*>(heldMessagePointer);
    heldSession.pending = -1;
    const unsigned inner = heldMessage.word_0c;
    if (inner == 0u) {
        ReadMode(frame, heldMessage, heldSession);
        CheckFrame(frame.cookie);
        return;
    }
    InvokeHandler(frame, heldMessage, heldSession, inner);
    // In this branch the original reads its saved cookie before clearing the
    // reply words. The handler may have changed the borrowed session or frame.
    const unsigned cookie = frame.cookie;
    ClearReply(heldSession);
    CheckFrame(cookie);
}

ChallengeReplySessionPrefix* NFS_THISCALL ChallengeReplies::ReadLobbyInvitation(
    const copy::Bss_009B4C08* lobby) {
    static_assert(offsetof(copy::Bss_009B4C08, field_108) == 0x108);
    return static_cast<ChallengeReplySessionPrefix*>(lobby->field_108);
}

ChallengeReplySessionPrefix* ChallengeReplies::ActiveLobbyInvitation() {
    return ReadLobbyInvitation(
        static_cast<const copy::Bss_009B4C08*>(frontend::SingletonAt9b4c08()));
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0083d1c0, nfs::net::ChallengeReplies::Dispatch);
NFS_DIAGNOSTIC_CODE(0x0083d1c0, nfs::net::ChallengeReplies::Dispatch);

NFS_BIND_CODE(0x0078c8d0, nfs::net::ChallengeReplies::ReadLobbyInvitation);
NFS_DIAGNOSTIC_CODE(0x0078c8d0, nfs::net::ChallengeReplies::ReadLobbyInvitation);
