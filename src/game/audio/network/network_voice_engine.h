#pragma once
#include <cstddef>

namespace nfs::audio {
struct __attribute__((may_alias)) NetworkVoiceName { volatile unsigned words[5]; };
struct __attribute__((may_alias)) NetworkVoiceSlot {
    volatile unsigned peerAddress;
    volatile unsigned peerPort;
    unsigned char unk08[8];
    NetworkVoiceName name;
    volatile unsigned unk24;
    volatile int active;
    unsigned unk2c;
    volatile unsigned epoch;
    unsigned char unk34[0x410];
    volatile unsigned startedAt;
    unsigned char unk448[0x14];
};
struct __attribute__((may_alias)) NetworkVoiceEngineState {
    void* volatile endpoint;
    unsigned char unk04[0x0c];
    volatile int voiceCount;
    NetworkVoiceSlot* volatile voices;
    unsigned char unk18[0x0c];
    volatile unsigned frameSamples;
    NetworkVoiceName defaultName;
    volatile int localPort;
    volatile int timeout;
    volatile int running;
    void* volatile device;
    volatile unsigned threadId;
    unsigned char section[0x18];
    volatile int runState;
    void* volatile thread;
    unsigned unk70;
};
static_assert(sizeof(NetworkVoiceName) == 0x14);
static_assert(offsetof(NetworkVoiceSlot, name) == 0x10);
static_assert(offsetof(NetworkVoiceSlot, active) == 0x28);
static_assert(offsetof(NetworkVoiceSlot, epoch) == 0x30);
static_assert(offsetof(NetworkVoiceSlot, startedAt) == 0x444);
static_assert(sizeof(NetworkVoiceSlot) == 0x45c);
static_assert(offsetof(NetworkVoiceEngineState, voiceCount) == 0x10);
static_assert(offsetof(NetworkVoiceEngineState, voices) == 0x14);
static_assert(offsetof(NetworkVoiceEngineState, frameSamples) == 0x24);
static_assert(offsetof(NetworkVoiceEngineState, defaultName) == 0x28);
static_assert(offsetof(NetworkVoiceEngineState, localPort) == 0x3c);
static_assert(offsetof(NetworkVoiceEngineState, timeout) == 0x40);
static_assert(offsetof(NetworkVoiceEngineState, running) == 0x44);
static_assert(offsetof(NetworkVoiceEngineState, device) == 0x48);
static_assert(offsetof(NetworkVoiceEngineState, threadId) == 0x4c);
static_assert(offsetof(NetworkVoiceEngineState, section) == 0x50);
static_assert(offsetof(NetworkVoiceEngineState, runState) == 0x68);
static_assert(offsetof(NetworkVoiceEngineState, thread) == 0x6c);
static_assert(sizeof(NetworkVoiceEngineState) == 0x74);

class NetworkVoiceEngine final {
public:
    static void Run(NetworkVoiceEngineState* engine);
    static NetworkVoiceEngineState* Create(int voices);
    static void Stop(NetworkVoiceEngineState* engine);
    static int ClearStorage(NetworkVoiceEngineState* engine);
    static int StartLocked(NetworkVoiceEngineState* engine, int slot,
                           const void* name, unsigned address, int port, int localPort);
    static int GetProperty(NetworkVoiceEngineState* engine, unsigned tag, int index);
    static void ReleaseVoices(NetworkVoiceEngineState* engine, int slot);
    static int ApplyVoiceMask(NetworkVoiceEngineState* engine, unsigned mask);
    static unsigned ReadVoiceState(NetworkVoiceEngineState* engine, int slot);
    static void ReleaseVoice(NetworkVoiceEngineState* engine, NetworkVoiceSlot* voice, int slot);
    static void ReleaseVoicesLocked(NetworkVoiceEngineState* engine, int slot);
    static void ReleaseVoiceEntry(int slot); // Original engine in ESI and voice in EBX.
    static int SetProperty(NetworkVoiceEngineState* engine, unsigned tag, int value);
    static int AllocateVoices(NetworkVoiceEngineState* engine, const void* name, int count);
    static NetworkVoiceSlot* FindSlot(NetworkVoiceEngineState* engine, int slot, const char* name);
    static int Start(NetworkVoiceEngineState* engine, int slot,
                     const void* name, unsigned address, int port, int localPort);
private:
    typedef unsigned ControlWord __attribute__((may_alias));
    static unsigned long long QueryIncoming(volatile ControlWord* input);
    static void ReleaseIncoming(const volatile ControlWord* input);
    static void ReleaseVoiceIncoming(NetworkVoiceEngineState* engine, NetworkVoiceSlot* voice,
                                     const volatile ControlWord* index);
    static void ReleaseLockedIncoming(const volatile ControlWord* input);
    static void StopIncoming(const volatile ControlWord* input);
    static int ApplyVoiceMaskIncoming(const volatile ControlWord* input);
    static unsigned ReadVoiceStateIncoming(const volatile ControlWord* input);
    struct CreateArguments;
    struct AllocateArguments;
    struct StartArguments;
    static NetworkVoiceEngineState* CreateIncoming(CreateArguments& arguments);
    static int AllocateIncoming(AllocateArguments& arguments);
    static int StartLockedIncoming(StartArguments& arguments);
    static int StartIncoming(StartArguments& arguments);
};
} // namespace nfs::audio
