#include "game/net/sessions/challenge_replies.h"
#include "game/string/byte_string.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::time {
unsigned TickCount();
}
namespace nfs::net {
// Accepted sender: self in ESI, parameter text in EDI, peer/tag on the stack.
// Its semantic result is void; Open always returns its own int zero after send.
void SendMessageText_83d010(const char* peer, const char* tag);

struct __attribute__((packed, may_alias)) ChallengeOpeningArguments {
    ChallengeReplySessionPrefix* volatile self;
    const char* volatile name;
    volatile unsigned kind;
    const char* volatile text;
    const char* volatile extra;
};

namespace {
// Borrowed storage beginning at the existing prefix's2C byte. Open proves the
// peer and extra ranges; the intervening local name is the accepted342 slot.
struct __attribute__((may_alias)) ChallengeOpeningText {
    char peer[0x10];
    char localName[0x10];
    unsigned extraWords[0x20];
};
static_assert(offsetof(ChallengeOpeningText, extraWords) == 0x20);
static_assert(sizeof(ChallengeOpeningText) == 0xa0);

__attribute__((naked, noipa)) void SendOpeningText(
    ChallengeReplySessionPrefix*, const char*, const char*, const char*) {
    asm volatile("push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_rel_offset esi,0\n\t"
        "push %%edi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_rel_offset edi,0\n\t"
        "sub $12,%%esp\n\t.cfi_adjust_cfa_offset 12\n\t"
        "mov 24(%%esp),%%esi\n\tmov 36(%%esp),%%edi\n\t"
        "push 32(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push 32(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[send]\n\tadd $20,%%esp\n\t.cfi_adjust_cfa_offset -20\n\t"
        "pop %%edi\n\t.cfi_restore edi\n\t.cfi_adjust_cfa_offset -4\n\t"
        "pop %%esi\n\t.cfi_restore esi\n\t.cfi_adjust_cfa_offset -4\n\tret"
        :: [send] "i" (&SendMessageText_83d010) : "memory", "cc");
}

void PrepareExtra(volatile ChallengeOpeningText& storage, const char* extra) {
    // Forward DWORD stores follow state1 publication. Keep the extra source
    // captured before clearing, even when it aliases these bytes/public words.
    for (unsigned index = 0; index < 0x20u; ++index) storage.extraWords[index] = 0;
    if (extra != nullptr) {
        auto* const destination = reinterpret_cast<char*>(
            const_cast<unsigned*>(storage.extraWords));
        ::nfs::str::bytes::CopyPadded(destination, extra, 0x7f);
    }
}

void StartDeadline(volatile ChallengeReplySessionPrefix& session) {
    const unsigned now = ::nfs::time::TickCount();
    const unsigned patience = session.challengePatience;
    const unsigned deadline = now + patience;
    // Native publishes the wrapped sum, including zero, before its one nudge.
    session.challengeDeadline = deadline;
    if (deadline == 0u) session.challengeDeadline = 1u;
}
}  // namespace

int ChallengeReplies::OpenInvitationBorrowed(const ChallengeOpeningArguments* arguments) {
    auto* const self = arguments->self;
    auto& session = *static_cast<volatile ChallengeReplySessionPrefix*>(self);
    if (session.replyState != 0u) return -1;

    const char* const measuredText = arguments->text;
    if (::nfs::TextLength(measuredText) > 0x200u) return -2;
    const char* const extra = arguments->extra;
    if (extra != nullptr && ::nfs::TextLength(extra) > 0x80u) return -3;

    auto& storage = *reinterpret_cast<volatile ChallengeOpeningText*>(&self->unk_2c);
    session.replyState = 1u;
    PrepareExtra(storage, extra);
    StartDeadline(session);

    // These cells are deliberately not captured with validation arguments:
    // the extra copy and tick callback precede nameS8; name copy precedes kindS12.
    const char* const name = arguments->name;
    ::nfs::str::bytes::CopyPadded(const_cast<char*>(storage.peer), name, 0xf);
    const unsigned kind = arguments->kind;
    storage.peer[0xf] = 0;
    const char* const parameterText = arguments->text;
    session.value_04 = kind;
    const char* const tag =
        *reinterpret_cast<const char* const volatile*>(NFS_AT(data_0090D318));
    SendOpeningText(self, name, tag, parameterText);
    return 0;
}

int ChallengeReplies::OpenInvitation(
    ChallengeReplySessionPrefix*, const char*, unsigned, const char*, const char*) {
    asm volatile("lea 4(%%esp),%%eax\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        :: [body] "i" (&ChallengeReplies::OpenInvitationBorrowed) : "memory", "cc");
}
}  // namespace nfs::net

NFS_BIND_CODE(0x0083d820, nfs::net::ChallengeReplies::OpenInvitation);
NFS_DIAGNOSTIC_CODE(0x0083d820, nfs::net::ChallengeReplies::OpenInvitation);
