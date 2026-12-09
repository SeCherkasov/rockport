#pragma once
#include <cstddef>

namespace nfs::audio {
struct __attribute__((may_alias)) VoiceMixRingState {
    volatile int cursor;
    volatile int sampleCount;
    int* volatile halves[2];
    volatile unsigned ready[2];
    volatile unsigned unk_18[2];
};
#if defined(__i386__)
static_assert(offsetof(VoiceMixRingState, sampleCount) == 4);
static_assert(offsetof(VoiceMixRingState, halves) == 8);
static_assert(offsetof(VoiceMixRingState, ready) == 0x10);
static_assert(offsetof(VoiceMixRingState, unk_18) == 0x18);
static_assert(sizeof(VoiceMixRingState) == 0x20);
#endif

struct VoiceMixRingServices {
    void* context;
    void* (*allocate)(void*, unsigned);
    void (*release)(void*, void*);
};
#if defined(__x86_64__)
void SetVoiceMixRingServices(const VoiceMixRingServices&);
#else
VoiceMixRingServices OriginalVoiceMixRingServices();
#endif

class VoiceMixRing final {
public:
    static VoiceMixRingState* Create(int samples);
    static void Release(VoiceMixRingState* ring);
    static int Drain(VoiceMixRingState* ring, void* output);
private:
    typedef unsigned ArgumentWord __attribute__((may_alias));
    static VoiceMixRingState* CreateIncoming(const volatile ArgumentWord* input);
    static int DrainIncoming(const volatile ArgumentWord* input);
#if defined(__x86_64__)
    static int DrainNative(VoiceMixRingState*, void*);
#endif
};
} // namespace nfs::audio
