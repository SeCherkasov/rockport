#include "game/net/sessions/challenge_replies.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::net {
// Accepted provider entries retain their ESI-owner convention; message text
// receives EDI=0 here. Their public results remain void and are not captured.
void Publish_83d360();
void SendMessageText_83d010(const char* peer, const char* reason);

struct __attribute__((packed, may_alias)) ChallengeCloseArguments {
    ChallengeReplySessionPrefix* volatile self;
    volatile int notify;
};

namespace {
constexpr unsigned kAwaitingReply = 2u;
constexpr unsigned kGame = 0x67616d65u;

__attribute__((naked, noipa)) void SendDecision(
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

const char* DecisionText(unsigned address) {
    return *reinterpret_cast<const char* const volatile*>(address);
}

char* PeerName(ChallengeReplySessionPrefix* self) {
    return reinterpret_cast<char*>(&self->unk_2c);
}
}  // namespace

void ChallengeReplies::AnswerInvitation(ChallengeReplySessionPrefix* self) {
    auto& session = *static_cast<volatile ChallengeReplySessionPrefix*>(self);
    if (session.replyState != kAwaitingReply) return;

    if (session.value_04 == kGame) (void)SendChallenge(self, 0u);
    // The challenge sender may change the message pointer or session type.
    const char* const message = DecisionText(NFS_AT(data_0090D324));
    char* const heldName = PeerName(self);
    SendDecision(self, heldName, message);
    if (session.value_04 != kGame) {
        session.replyState = 0;
        *static_cast<volatile char*>(heldName) = 0;
    }
}

void ChallengeReplies::DeclineInvitation(ChallengeReplySessionPrefix* self, int reason) {
    auto& session = *static_cast<volatile ChallengeReplySessionPrefix*>(self);
    if (session.replyState != kAwaitingReply) return;

    char* const heldName = PeerName(self);
    const char* const message = reason == 1 ? DecisionText(NFS_AT(data_0090D32C))
                                          : DecisionText(NFS_AT(data_0090D31C));
    SendDecision(self, heldName, message);
    // Decline clears the byte before the state; Accept/Close do the reverse.
    *static_cast<volatile char*>(heldName) = 0;
    session.replyState = 0;
}

void ChallengeReplies::CloseExchangeBorrowed(const ChallengeCloseArguments* arguments) {
    auto* const self = arguments->self;
    auto& session = *static_cast<volatile ChallengeReplySessionPrefix*>(self);
    if (session.replyState == 0u) return;

    session.challengeDeadline = 0;
    PublishPresence(self);
    // Presence may change the actual public notify cell. Retain self, but read
    // that word only after the callback, as at native83D958.
    if (arguments->notify != 0) {
        const char* const message = DecisionText(NFS_AT(data_0090D328));
        SendDecision(self, PeerName(self), message);
    }
    session.replyState = 0;
    session.unk_2c = 0;
}

void ChallengeReplies::CloseExchange(ChallengeReplySessionPrefix*, int) {
    asm volatile("lea 4(%%esp),%%eax\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        :: [body] "i" (&ChallengeReplies::CloseExchangeBorrowed) : "memory", "cc");
}
}  // namespace nfs::net

NFS_BIND_CODE(0x0083d8f0, nfs::net::ChallengeReplies::AnswerInvitation);
NFS_DIAGNOSTIC_CODE(0x0083d8f0, nfs::net::ChallengeReplies::AnswerInvitation);
NFS_BIND_CODE(0x0083d940, nfs::net::ChallengeReplies::CloseExchange);
NFS_DIAGNOSTIC_CODE(0x0083d940, nfs::net::ChallengeReplies::CloseExchange);
NFS_BIND_CODE(0x0083d9c0, nfs::net::ChallengeReplies::DeclineInvitation);
NFS_DIAGNOSTIC_CODE(0x0083d9c0, nfs::net::ChallengeReplies::DeclineInvitation);
