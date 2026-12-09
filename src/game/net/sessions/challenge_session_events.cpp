#include "game/net/sessions/challenge_replies.h"
#include <bit>
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::time {
unsigned TickCount();
}
namespace nfs::net {
// Accepted provider entries: self in ESI, and zero in EDI for SendMessageText.
// Their public results remain void; only the final message reply is transported.
void Publish_83d360();
void SendMessageText_83d010(const char* peer, const char* reason);

struct __attribute__((packed, may_alias)) ChallengeSessionEventArguments {
    void* unused;
    ChallengeReplyMessagePrefix* volatile message;
    ChallengeReplySessionPrefix* volatile session;
};

namespace {
constexpr unsigned kPlay = 0x706c6179u;
constexpr unsigned kTimeout = 0x74696d65u;
constexpr unsigned kPlaying = 4u;
using NoticeHandler = void(ChallengeReplySessionPrefix*, ChallengeReplyRecord*, void*);

// These two transports retain physical EAX for the accepted queue dispatcher.
// Neither changes the semantic void signature of the underlying callback.
__attribute__((naked, noipa)) unsigned CaptureNoticeReply(
    NoticeHandler*, ChallengeReplySessionPrefix*, ChallengeReplyRecord*, void*) {
    asm volatile("push 16(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push 16(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push 16(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call *16(%%esp)\n\tadd $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\tret"
        ::: "memory", "cc");
}

__attribute__((naked, noipa)) unsigned CaptureEndMessageReply(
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

__attribute__((naked, noipa)) void PublishPresence(ChallengeReplySessionPrefix*) {
    asm volatile("push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_rel_offset esi,0\n\t"
        "sub $8,%%esp\n\t.cfi_adjust_cfa_offset 8\n\t"
        "mov 16(%%esp),%%esi\n\tcall %P[publish]\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "pop %%esi\n\t.cfi_restore esi\n\t.cfi_adjust_cfa_offset -4\n\tret"
        :: [publish] "i" (&Publish_83d360) : "memory", "cc");
}

unsigned PublishPlay(ChallengeReplySessionPrefix* self, unsigned payload) {
    auto& session = *static_cast<volatile ChallengeReplySessionPrefix*>(self);
    volatile ChallengeReplyRecord notice;
    const unsigned type = session.value_04;
    notice.zero = 0;
    notice.word_0c = 0;
    void* const context = session.handlerContext;
    notice.word_08 = kPlay;
    notice.sessionValue = type;
    notice.word_10 = payload;
    const unsigned handler = session.handler;
    return CaptureNoticeReply(reinterpret_cast<NoticeHandler*>(handler), self,
        const_cast<ChallengeReplyRecord*>(&notice), context);
}

void PublishTimeout(ChallengeReplySessionPrefix* self) {
    auto& session = *static_cast<volatile ChallengeReplySessionPrefix*>(self);
    // Timer captures context before type; the play path does the reverse.
    void* const context = session.handlerContext;
    const unsigned type = session.value_04;
    volatile ChallengeReplyRecord notice;
    notice.zero = 0;
    notice.sessionValue = type;
    notice.word_08 = kTimeout;
    notice.word_0c = 0;
    notice.word_10 = 0;
    const unsigned handler = session.handler;
    reinterpret_cast<NoticeHandler*>(handler)(self,
        const_cast<ChallengeReplyRecord*>(&notice), context);
}

unsigned EndTimedOutSession(ChallengeReplySessionPrefix* self) {
    auto& session = *static_cast<volatile ChallengeReplySessionPrefix*>(self);
    session.challengeDeadline = 0;
    PublishPresence(self);
    const char* const message =
        *reinterpret_cast<const char* const volatile*>(NFS_AT(data_0090D328));
    char* const heldName = reinterpret_cast<char*>(&self->unk_2c);
    const unsigned reply = CaptureEndMessageReply(self, heldName, message);
    *static_cast<volatile char*>(heldName) = 0;
    session.replyState = 0;
    return reply;
}
}  // namespace

unsigned ChallengeReplies::HandlePlayBorrowed(const ChallengeSessionEventArguments* arguments) {
    auto* const message = arguments->message;
    const unsigned eventReply = reinterpret_cast<unsigned>(message);
    auto& event = *static_cast<volatile ChallengeReplyMessagePrefix*>(message);
    if (event.word_08 != kPlay) return eventReply;

    auto* const self = arguments->session;
    auto& session = *static_cast<volatile ChallengeReplySessionPrefix*>(self);
    if (session.replyState != 3u) return eventReply;

    // Payload is captured before either notice type or context is read.
    const unsigned payload = reinterpret_cast<unsigned>(event.payload);
    const unsigned reply = PublishPlay(self, payload);
    session.replyState = kPlaying;
    return reply;
}

unsigned ChallengeReplies::HandleTimerBorrowed(const ChallengeSessionEventArguments* arguments) {
    auto* const self = arguments->session;
    auto& session = *static_cast<volatile ChallengeReplySessionPrefix*>(self);
    const unsigned initialState = session.replyState;
    if (initialState == 0u || initialState == kPlaying) session.challengeDeadline = 0;
    if (session.challengeDeadline == 0u) return initialState;

    const unsigned now = ::nfs::time::TickCount();
    const unsigned deadline = session.challengeDeadline;
    const unsigned remaining = deadline - now;
    if (std::bit_cast<int>(remaining) >= 0) return now;

    PublishTimeout(self);
    const unsigned after = session.replyState;
    if (after == 0u) return after;
    return EndTimedOutSession(self);
}

void ChallengeReplies::HandlePlay(void*, ChallengeReplyMessagePrefix*, ChallengeReplySessionPrefix*) {
    asm volatile("lea 4(%%esp),%%eax\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        :: [body] "i" (&ChallengeReplies::HandlePlayBorrowed) : "memory", "cc");
}

void ChallengeReplies::HandleTimer(void*, void*, ChallengeReplySessionPrefix*) {
    asm volatile("lea 4(%%esp),%%eax\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        :: [body] "i" (&ChallengeReplies::HandleTimerBorrowed) : "memory", "cc");
}
}  // namespace nfs::net

NFS_BIND_CODE(0x0083d780, nfs::net::ChallengeReplies::HandlePlay);
NFS_DIAGNOSTIC_CODE(0x0083d780, nfs::net::ChallengeReplies::HandlePlay);
NFS_BIND_CODE(0x0083da30, nfs::net::ChallengeReplies::HandleTimer);
NFS_DIAGNOSTIC_CODE(0x0083da30, nfs::net::ChallengeReplies::HandleTimer);
