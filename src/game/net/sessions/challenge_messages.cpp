#include "core/original_data/shared/text_tokens.h"
#include "game/net/parameters/parameter_value_reader.h"
#include "game/net/transport/protocol_ascii.h"
#include "game/net/parameters/parameter_lookup.h"
#include "game/net/parameters/escaped_parameter.h"
#include "game/net/parameters/quoted_parameter.h"
#include "game/net/sessions/challenge_replies.h"
#include "game/net/sessions/session_request_queue.h"
#include "game/string/byte_string.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::str {
int ParseInt(const char* text, int fallback);
}
namespace nfs::time {
unsigned TickCount();
}
namespace nfs::net {

int NFS_THISCALL MessageKind_83cf00(void* text);
// These accepted entries receive their owner in ESI (and zero PARM in EDI
// for the first). Their declared results remain void.
void SendMessageText_83d010(const char* peer, const char* reason);
void Publish_83d360();

struct __attribute__((packed, may_alias)) ChallengeMessageArguments {
    void* unused;
    ChallengeReplyMessagePrefix* volatile message;
    ChallengeReplySessionPrefix* volatile session;
};

namespace {
constexpr unsigned kChallengeFlag = 0x1000000;
constexpr unsigned kChallenge = 0x6368616c;
constexpr unsigned kAccept = 0x61637074;
constexpr unsigned kBlock = 0x626c636b;
constexpr unsigned kBusy = 0x62757379;
constexpr unsigned kDecline = 0x6465636c;
constexpr unsigned kCancel = 0x636e636c;
constexpr unsigned kGame = 0x67616d65;
constexpr unsigned kIdle = 0;
constexpr unsigned kChallenging = 1;
constexpr unsigned kChallenged = 2;
enum class ChallengeKind : int { Invite, Decline, Block, Accept, Cancel, Busy };

struct ChallengeMessageText {
    char peer[0x10];
    char received[0x280];
    char outgoing[0x280];
};
struct ChallengeNotice {
    unsigned zero;
    unsigned type;
    unsigned tag;
    unsigned status;
    const char* text;
};
static_assert(sizeof(ChallengeNotice) == 5 * sizeof(unsigned));
using ChallengeNoticeHandler = void(ChallengeReplySessionPrefix*, ChallengeNotice*, void*);

// Physical-only transports for the full EAX observed by the accepted queue
// dispatcher. They do not give these void providers a semantic unsigned result.
__attribute__((naked, noipa)) unsigned CaptureNoticeReply(
    ChallengeNoticeHandler*, ChallengeReplySessionPrefix*, ChallengeNotice*, void*) {
    asm volatile("push 16(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push 16(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push 16(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call *16(%%esp)\n\tadd $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\tret"
        ::: "memory", "cc");
}

__attribute__((naked, noipa)) unsigned CaptureRefusalReply(
    ChallengeReplySessionPrefix*, const char*, const char*) {
    asm volatile("push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_rel_offset esi,0\n\t"
        "push %%edi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_rel_offset edi,0\n\t"
        "sub $12,%%esp\n\t.cfi_adjust_cfa_offset 12\n\t"
        "mov 24(%%esp),%%esi\n\txor %%edi,%%edi\n\t"
        "push 32(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push 32(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[send]\n\tadd $20,%%esp\n\t.cfi_adjust_cfa_offset -20\n\t"
        "pop %%edi\n\t.cfi_restore edi\n\t.cfi_adjust_cfa_offset -4\n\t"
        "pop %%esi\n\t.cfi_restore esi\n\t.cfi_adjust_cfa_offset -4\n\tret"
        :: [send] "i" (&SendMessageText_83d010) : "memory", "cc");
}

__attribute__((naked, noipa)) unsigned CapturePresenceReply(ChallengeReplySessionPrefix*) {
    asm volatile("push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_rel_offset esi,0\n\t"
        "sub $8,%%esp\n\t.cfi_adjust_cfa_offset 8\n\t"
        "mov 16(%%esp),%%esi\n\tcall %P[publish]\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "pop %%esi\n\t.cfi_restore esi\n\t.cfi_adjust_cfa_offset -4\n\tret"
        :: [publish] "i" (&Publish_83d360) : "memory", "cc");
}

const char* Literal(unsigned address) { return reinterpret_cast<const char*>(address); }

bool ReceivePeer(volatile ChallengeReplyMessagePrefix& message,
                 ChallengeMessageText& text, unsigned& flags) {
    const char* const flagLine = static_cast<const char*>(message.payload);
    const char* const flagValue = ::nfs::net::ParameterLookup::Find(
        flagLine, Literal(NFS_AT(rdata_008B7100, 0xc)));
    flags = ParameterValueReader::ParseFlagMask(flagValue, 0u);
    if ((flags & kChallengeFlag) == 0u) return false;

    const char* const nameLine = static_cast<const char*>(message.payload);
    const char* const name = ::nfs::net::ParameterLookup::Find(
        nameLine, Literal(NFS_AT(rdata_008B6F04, 8)));
    ::nfs::net::ParameterValueReader::Read(name, text.peer, sizeof(text.peer), Literal(NFS_AT(sharedZeroSentinel)));
    return true;
}

unsigned RefuseBusy(ChallengeReplySessionPrefix* self, const char* peer) {
    const char* const reason =
        *reinterpret_cast<const char* const volatile*>(NFS_AT(data_0090D32C));
    return CaptureRefusalReply(self, peer, reason);
}

unsigned PublishNotice(ChallengeReplySessionPrefix* self, unsigned tag, const char* text) {
    auto& session = *static_cast<volatile ChallengeReplySessionPrefix*>(self);
    volatile ChallengeNotice notice;
    const unsigned type = session.value_04;
    void* const context = session.handlerContext;
    notice.type = type;
    notice.zero = 0;
    notice.tag = tag;
    notice.status = 0;
    notice.text = text;
    const unsigned handler = session.handler;
    return CaptureNoticeReply(reinterpret_cast<ChallengeNoticeHandler*>(handler), self,
        const_cast<ChallengeNotice*>(&notice), context);
}

unsigned AcceptInvitation(ChallengeReplySessionPrefix* self, char* heldPeer,
                          ChallengeMessageText& text) {
    auto& session = *static_cast<volatile ChallengeReplySessionPrefix*>(self);
    ::nfs::str::bytes::CopyPadded(heldPeer, text.peer, 0xf);
    *static_cast<volatile char*>(heldPeer + 0xf) = 0;
    session.replyState = kChallenged;
    const char* const type = ::nfs::net::ParameterLookup::Find(text.received, Literal(NFS_AT(rdata_008B6F04)));
    session.value_04 = __builtin_bit_cast(unsigned, ::nfs::str::ParseInt(type, 0));
    const unsigned now = ::nfs::time::TickCount();
    const unsigned patience = session.challengePatience;
    const unsigned deadline = now + patience;
    session.challengeDeadline = deadline;
    if (deadline == 0u) session.challengeDeadline = 1u;

    text.outgoing[0] = 0;
    PutEscapedParameter(text.outgoing, sizeof(text.outgoing),
        Literal(NFS_AT(nameFieldToken)), text.peer);
    const char* const parameter = ::nfs::net::ParameterLookup::Find(
        text.received, Literal(NFS_AT(rdata_008B6CE0)));
    PutQuotedParameter(text.outgoing, sizeof(text.outgoing),
        Literal(NFS_AT(rdata_008B6CE0)), parameter);
    return PublishNotice(self, kChallenge, text.outgoing);
}

void ClearExchange(volatile ChallengeReplySessionPrefix& session, char* heldPeer) {
    session.replyState = kIdle;
    *static_cast<volatile char*>(heldPeer) = 0;
}

unsigned CancelExchange(ChallengeReplySessionPrefix* self, char* heldPeer) {
    auto& session = *static_cast<volatile ChallengeReplySessionPrefix*>(self);
    const int pending = session.pending;
    if (pending != -1) {
        void* const sender = session.sender;
        (void)SessionRequestQueue::Cancel(static_cast<SessionRequestQueue*>(sender), pending);
        session.pending = -1;
    }
    const unsigned reply = CapturePresenceReply(self);
    ClearExchange(session, heldPeer);
    return reply;
}

unsigned DecideChallenge(ChallengeReplySessionPrefix* self, char* heldPeer,
                         ChallengeMessageText& text, int kind, unsigned state) {
    auto& session = *static_cast<volatile ChallengeReplySessionPrefix*>(self);
    const auto messageKind = static_cast<ChallengeKind>(kind);
    if (state == kChallenging && messageKind == ChallengeKind::Invite) return RefuseBusy(self, text.peer);
    if (state == kIdle && messageKind == ChallengeKind::Invite)
        return AcceptInvitation(self, heldPeer, text);

    if (state == kChallenging) {
        unsigned tag = 0;
        switch (messageKind) {
        case ChallengeKind::Accept: tag = kAccept; break;
        case ChallengeKind::Block: tag = kBlock; break;
        case ChallengeKind::Busy: tag = kBusy; break;
        case ChallengeKind::Decline: tag = kDecline; break;
        default: break;
        }
        if (tag != 0u) {
            unsigned reply = PublishNotice(self, tag, text.peer);
            if (messageKind == ChallengeKind::Accept) {
                const unsigned type = session.value_04;
                if (type == kGame) return ChallengeReplies::SendChallenge(self, 1u);
                reply = type;
            }
            ClearExchange(session, heldPeer);
            return reply;
        }
    }
    // Cancellation has the same retirement policy for every non-idle state.
    if (state == kIdle || messageKind != ChallengeKind::Cancel)
        return __builtin_bit_cast(unsigned, kind);
    (void)PublishNotice(self, kCancel, text.peer);
    return CancelExchange(self, heldPeer);
}
}  // namespace

unsigned ChallengeReplies::HandleMessageBorrowed(const ChallengeMessageArguments* arguments) {
    ChallengeMessageText text;
    auto* const message = arguments->message;
    auto& incoming = *static_cast<volatile ChallengeReplyMessagePrefix*>(message);
    unsigned flags;
    if (!ReceivePeer(incoming, text, flags)) return flags;

    // Native first consumes the original session cell after peer extraction.
    auto* const self = arguments->session;
    auto& session = *static_cast<volatile ChallengeReplySessionPrefix*>(self);
    char* const heldPeer = reinterpret_cast<char*>(&self->unk_2c);
    if (*static_cast<volatile char*>(heldPeer) != 0 &&
        ::nfs::net::ProtocolAscii::CompareNameClasses(text.peer, heldPeer) != 0)
        return RefuseBusy(self, text.peer);

    const char* const bodyLine = static_cast<const char*>(incoming.payload);
    const char* const body = ::nfs::net::ParameterLookup::Find(
        bodyLine, Literal(NFS_AT(rdata_008B7100, 8)));
    ::nfs::net::ParameterValueReader::Read(body, text.received, sizeof(text.received), Literal(NFS_AT(sharedZeroSentinel)));
    const int kind = MessageKind_83cf00(text.received);
    if (kind == -1) return __builtin_bit_cast(unsigned, kind);
    const unsigned state = session.replyState;
    return DecideChallenge(self, heldPeer, text, kind, state);
}

// Formal cdecl3/void callback; the worker's physical reply is retained for the
// accepted queue dispatcher's EAX capture, without promising a semantic return.
void ChallengeReplies::HandleMessage(void*, ChallengeReplyMessagePrefix*, ChallengeReplySessionPrefix*) {
    asm volatile("lea 4(%%esp),%%eax\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        :: [body] "i" (&ChallengeReplies::HandleMessageBorrowed) : "memory", "cc");
}
}  // namespace nfs::net

NFS_BIND_CODE(0x0083d3d0, nfs::net::ChallengeReplies::HandleMessage);
NFS_DIAGNOSTIC_CODE(0x0083d3d0, nfs::net::ChallengeReplies::HandleMessage);
