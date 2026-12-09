#pragma once
#include <cstddef>

namespace nfs::net {
// Borrowed messaging-session prefix, distinct from the connection ChatSession.
// No allocation size or meaning is assigned to the unobserved tail.
struct ChatMessageSession {
    unsigned char unknown00[8];
    void* volatile channel;
    unsigned char unknown0c[4];
    int volatile answer;
    unsigned char unknown14[0x24];
    int volatile state;
    unsigned char unknown3c[0x6c];
    unsigned volatile bodyLimit;
    unsigned char unknownac[4];
    void* volatile sendContext;
    unsigned char unknownb4[8];
    int volatile expectAnswer;

    // cdecl five words; full signed send reply, including -2/-4 guard replies.
    static int Send(ChatMessageSession*, const char* user, const char* body,
                    void* callback, void* context);
    static const char* HostName(const void* channel);
private:
    struct Arguments;
    struct Composition;
    bool IsBlocked(const char* user);
    void ComposeUser(Composition&, const char* user);
    void ComposeBody(Composition&, Arguments&);
    int Dispatch(Composition&, const char* user);
    void PublishReply(int reply, void* callback);
    friend struct ChatMessageEntries;
};
static_assert(offsetof(ChatMessageSession, channel) == 8);
static_assert(offsetof(ChatMessageSession, answer) == 0x10);
static_assert(offsetof(ChatMessageSession, state) == 0x38);
static_assert(offsetof(ChatMessageSession, bodyLimit) == 0xa8);
static_assert(offsetof(ChatMessageSession, sendContext) == 0xb0);
static_assert(offsetof(ChatMessageSession, expectAnswer) == 0xbc);
} // namespace nfs::net
