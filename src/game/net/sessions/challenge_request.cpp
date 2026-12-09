#include "game/string/byte_string.h"
#include "game/net/sessions/session_request_queue.h"
#include "game/net/parameters/parameter_text_editor.h"
#include "game/net/parameters/escaped_parameter.h"
#include "game/net/sessions/challenge_replies.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"

namespace nfs::time {
unsigned TickCount();
}
namespace nfs::net {

namespace {
constexpr unsigned kChallenge = 0x6368616c;
constexpr unsigned kExtraTextOffset = 0x4c;

void ComposeChallengeLine(ChallengeReplySessionPrefix* self,
                          const volatile unsigned* keyCell,
                          char (&line)[0x100]) {
    // These are borrowed text starts, not a claim about the full session tail.
    const char* const extra = reinterpret_cast<const char*>(self) + kExtraTextOffset;
    line[0] = 0;
    ::nfs::str::bytes::CopyTerminated(line, sizeof(line), extra);
    PutEscapedParameter(line, sizeof(line),
        reinterpret_cast<const char*>(NFS_AT(rdata_008B6D40)),
        reinterpret_cast<const char*>(&self->unk_2c));

    // Both text providers can change the original public key word.
    const unsigned key = *keyCell;
    ::nfs::net::ParameterTextEditor::PutInteger(line, sizeof(line),
        reinterpret_cast<const char*>(NFS_AT(rdata_008C681C)),
        __builtin_bit_cast(int, key));
}
}  // namespace

unsigned ChallengeReplies::SendChallengeBorrowed(ChallengeReplySessionPrefix* self,
                                                 const volatile unsigned* keyCell) {
    char line[0x100];
    ComposeChallengeLine(self, keyCell, line);

    auto& session = *static_cast<volatile ChallengeReplySessionPrefix*>(self);
    // Sending can deliver a reply reentrantly. Use the sender read after the
    // completed line and keep this same session as the reply callback context.
    void* const sender = session.sender;
    const int pending = SessionRequestQueue::SendRequest(
        static_cast<SessionRequestQueue*>(sender), kChallenge, line,
        SessionRequestQueue::ReplyWith(&ChallengeReplies::Dispatch), self);
    session.pending = pending;

    const unsigned now = ::nfs::time::TickCount();
    const unsigned patience = session.challengePatience;
    const unsigned deadline = now + patience;
    session.challengeDeadline = deadline;
    if (deadline == 0u) session.challengeDeadline = 1u;
    // Only the stored deadline is nudged. The full reply retains wrapped zero.
    return deadline;
}

// Canonical cdecl2 and native ESI1 both borrow the original public key cell.
// No provider sees a copied key until the two text stages have returned.
unsigned ChallengeReplies::SendChallenge(ChallengeReplySessionPrefix*, unsigned) {
    asm volatile("lea 8(%%esp),%%eax\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push 8(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
        :: [body] "i" (&ChallengeReplies::SendChallengeBorrowed) : "memory", "cc");
}

unsigned ChallengeReplies::SendChallengeNative(unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
        :: [body] "i" (&ChallengeReplies::SendChallengeBorrowed) : "memory", "cc");
}
}  // namespace nfs::net

NFS_BIND_CODE(0x0083d2b0, nfs::net::ChallengeReplies::SendChallengeNative);
NFS_DIAGNOSTIC_CODE(0x0083d2b0, nfs::net::ChallengeReplies::SendChallengeNative);
