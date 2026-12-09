#pragma once
#include "core/original.h"
#include <cstddef>

namespace nfs::copy { struct Bss_009B4C08; }

namespace nfs::net {
// Borrowed message/session prefixes observed by the challenge reply callback;
// neither view establishes the complete object extent or memory ownership.
struct __attribute__((may_alias)) ChallengeReplyMessagePrefix {
    unsigned unk_00[2];
    unsigned word_08;
    unsigned word_0c;
    void* payload;
};
struct __attribute__((may_alias)) ChallengeReplySessionPrefix {
    void* sender;
    unsigned value_04;
    int handlerKeys[3];
    int pending;
    unsigned challengePatience;
    unsigned challengeDeadline;
    unsigned handler;
    void* handlerContext;
    unsigned replyState;
    unsigned char unk_2c;
};
struct __attribute__((may_alias)) ChallengeReplyRecord {
    unsigned zero;
    unsigned sessionValue;
    unsigned word_08;
    unsigned word_0c;
    unsigned word_10;
};
struct __attribute__((may_alias)) ChallengeReplyFrame {
    ChallengeReplyRecord record;
    unsigned unk_14;
    char mode[8];
    unsigned cookie;
};
static_assert(offsetof(ChallengeReplyMessagePrefix, word_08) == 8);
static_assert(offsetof(ChallengeReplyMessagePrefix, word_0c) == 0xc);
static_assert(offsetof(ChallengeReplyMessagePrefix, payload) == 0x10);
static_assert(offsetof(ChallengeReplySessionPrefix, value_04) == 4);
static_assert(offsetof(ChallengeReplySessionPrefix, handlerKeys) == 8);
static_assert(offsetof(ChallengeReplySessionPrefix, pending) == 0x14);
static_assert(offsetof(ChallengeReplySessionPrefix, challengePatience) == 0x18);
static_assert(offsetof(ChallengeReplySessionPrefix, challengeDeadline) == 0x1c);
static_assert(offsetof(ChallengeReplySessionPrefix, handler) == 0x20);
static_assert(offsetof(ChallengeReplySessionPrefix, handlerContext) == 0x24);
static_assert(offsetof(ChallengeReplySessionPrefix, replyState) == 0x28);
static_assert(offsetof(ChallengeReplySessionPrefix, unk_2c) == 0x2c);
static_assert(sizeof(ChallengeReplyRecord) == 0x14);
static_assert(offsetof(ChallengeReplyFrame, mode) == 0x18);
static_assert(offsetof(ChallengeReplyFrame, cookie) == 0x20);
static_assert(sizeof(ChallengeReplyFrame) == 0x24);

class SessionRequestQueue;
struct ChallengeCreationArguments;
struct ChallengeMessageArguments;
struct ChallengeSessionEventArguments;
struct ChallengeCloseArguments;
struct ChallengeOpeningArguments;

class ChallengeReplies {
public:
    static ChallengeReplySessionPrefix* ActiveLobbyInvitation();
    static ChallengeReplySessionPrefix* NFS_THISCALL ReadLobbyInvitation(
        const copy::Bss_009B4C08* lobby) __attribute__((noipa));
    // Creation owns CC bytes, stores all three registration results, and returns
    // their shared borrowed prefix. handler is the notice callback word at20.
    __attribute__((naked, noipa)) static ChallengeReplySessionPrefix* Create(
        SessionRequestQueue* sender, const char* name, unsigned handler,
        void* context, unsigned patience);
    __attribute__((noipa, force_align_arg_pointer)) static void Destroy(ChallengeReplySessionPrefix* self);
    __attribute__((noipa)) static int QueryState(const ChallengeReplySessionPrefix* self);
    // Open an idle invitation: full int -1/-2/-3 for validation failures, zero
    // after send. Late name/kind/text reads use the actual public argument cells.
    __attribute__((naked, noipa)) static int OpenInvitation(
        ChallengeReplySessionPrefix* self, const char* name, unsigned kind,
        const char* text, const char* extra);
    // Invitation decisions retain their existing void contracts. Close reads
    // notify from its public argument cell after the presence callback returns.
    __attribute__((noipa, force_align_arg_pointer)) static void AnswerInvitation(
        ChallengeReplySessionPrefix* self);
    __attribute__((noipa, force_align_arg_pointer)) static void DeclineInvitation(
        ChallengeReplySessionPrefix* self, int reason);
    __attribute__((naked, noipa)) static void CloseExchange(
        ChallengeReplySessionPrefix* self, int notify);
    // Registered cdecl3/void challenge handler. Its raw front retains the
    // physical EAX observed by queue dispatch, without a semantic return value.
    __attribute__((naked, noipa)) static void HandleMessage(
        void* unused, ChallengeReplyMessagePrefix* message, ChallengeReplySessionPrefix* session);
    // Registered cdecl3/void lifecycle callbacks. Raw fronts retain only the
    // physical EAX observed by queue dispatch, not a semantic callback result.
    __attribute__((naked, noipa)) static void HandlePlay(
        void* unused, ChallengeReplyMessagePrefix* message, ChallengeReplySessionPrefix* session);
    __attribute__((naked, noipa)) static void HandleTimer(
        void* unused, void* unusedMessage, ChallengeReplySessionPrefix* session);
    // Send a challenge and return the full wrapped deadline, before its stored
    // zero-to-one nudge. Native entry receives self in ESI and one stack word.
    __attribute__((naked, noipa)) static unsigned SendChallenge(
        ChallengeReplySessionPrefix* self, unsigned key);
    __attribute__((naked, noipa)) static unsigned SendChallengeNative(unsigned key);
    // The sender supplies three cdecl words. The first is unread by this reply.
    static void Dispatch(void* unused, ChallengeReplyMessagePrefix* message,
                         ChallengeReplySessionPrefix* session);
private:
    __attribute__((noipa, force_align_arg_pointer)) static ChallengeReplySessionPrefix* CreateBorrowed(
        const ChallengeCreationArguments* arguments);
    __attribute__((noipa, force_align_arg_pointer)) static unsigned HandleMessageBorrowed(
        const ChallengeMessageArguments* arguments);
    __attribute__((noipa, force_align_arg_pointer)) static unsigned SendChallengeBorrowed(
        ChallengeReplySessionPrefix* self, const volatile unsigned* keyCell);
    __attribute__((noipa, force_align_arg_pointer)) static unsigned HandlePlayBorrowed(
        const ChallengeSessionEventArguments* arguments);
    __attribute__((noipa, force_align_arg_pointer)) static unsigned HandleTimerBorrowed(
        const ChallengeSessionEventArguments* arguments);
    __attribute__((noipa, force_align_arg_pointer)) static void CloseExchangeBorrowed(
        const ChallengeCloseArguments* arguments);
    __attribute__((noipa, force_align_arg_pointer)) static int OpenInvitationBorrowed(
        const ChallengeOpeningArguments* arguments);
    static void ReadMode(volatile ChallengeReplyFrame& frame,
                         volatile ChallengeReplyMessagePrefix& message,
                         volatile ChallengeReplySessionPrefix& session);
    static void InvokeHandler(volatile ChallengeReplyFrame& frame,
                              volatile ChallengeReplyMessagePrefix& message,
                              volatile ChallengeReplySessionPrefix& session,
                              unsigned inner);
    static void ClearReply(volatile ChallengeReplySessionPrefix& session);
    static void CheckFrame(unsigned cookie);
};
}  // namespace nfs::net
