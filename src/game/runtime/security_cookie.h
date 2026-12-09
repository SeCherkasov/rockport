#pragma once
#include <cstddef>

namespace nfs::runtime {
struct __attribute__((may_alias)) CookieEntropyWords {
    unsigned low;
    unsigned high;
};
struct __attribute__((may_alias)) CookieSeedFrame {
    unsigned selectedValue;
    CookieEntropyWords counter;
    unsigned unk_0c;
    unsigned seed;
    CookieEntropyWords fileTime;
};
static_assert(sizeof(CookieEntropyWords) == 8);
static_assert(offsetof(CookieSeedFrame, counter) == 4);
static_assert(offsetof(CookieSeedFrame, seed) == 0x10);
static_assert(offsetof(CookieSeedFrame, fileTime) == 0x14);
static_assert(sizeof(CookieSeedFrame) == 0x1c);

class SecurityCookie final {
public:
    // Native cdecl0. The result is opaque EAX, not the published cookie:
    // an early gate preserves incoming EAX; a zero seed returns counter reply.
    static unsigned Initialize();

private:
    static unsigned InitializeIncoming(volatile CookieSeedFrame* frame,
                                       unsigned timeLow, unsigned timeHigh,
                                       unsigned counterLow, unsigned counterHigh);
    static void FoldTimeAndIdentity(volatile CookieSeedFrame* frame);
    static unsigned FoldCounterAndPublish(volatile CookieSeedFrame* frame);
};
}  // namespace nfs::runtime
