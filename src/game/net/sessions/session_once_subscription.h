#pragma once
#include <cstddef>
namespace nfs::net {
struct SessionRequestQueue;
struct OnceSubscriptionArguments;
// The native 24-byte owned context registered in one handler slot.
struct __attribute__((packed, may_alias)) SessionOnceSubscription {
    volatile int key;
    volatile unsigned tag;
    volatile unsigned tick;
    volatile unsigned unk_0c;
    volatile unsigned callback;
    volatile unsigned context;

    __attribute__((naked, noipa)) static int Create(
        SessionRequestQueue* session, unsigned kind, unsigned callback, unsigned context);
    // Native 841010 has an EDI owner and three cdecl words, not a thiscall receiver.
    __attribute__((naked, noipa)) static int CreateNative(
        unsigned kind, unsigned callback, unsigned context);
    // Forward physical Free EAX to the dispatcher; no semantic callback reply.
    __attribute__((noipa, force_align_arg_pointer)) static unsigned Complete(
        SessionRequestQueue* session, unsigned* event, SessionOnceSubscription* subscription);
private:
    __attribute__((noipa, force_align_arg_pointer)) static int CreateBorrowed(
        SessionRequestQueue* session, const OnceSubscriptionArguments* arguments);
};
static_assert(sizeof(SessionOnceSubscription) == 0x18 &&
    offsetof(SessionOnceSubscription, callback) == 0x10 &&
    offsetof(SessionOnceSubscription, context) == 0x14);
}  // namespace nfs::net
