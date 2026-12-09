#pragma once

#include <cstddef>

namespace nfs::stl { struct Vector; }

namespace nfs::message {

struct InputMapping;
struct InputQueueEnvironment;

// A borrowed three-word message; each read observes the current bytes.
struct ActionQueueMessageView {
    const void* data;

    unsigned Kind() const;
    unsigned Port() const;
    unsigned Value() const;
};

// Registers the generated queue callbacks and appends their handler IDs.
void RegisterActionQueueCallbacks(stl::Vector& handlers);

// Owns a fixed ring of fifty samples, its input bindings and registration.
struct ActionQueue {
    struct Slot {
        unsigned kind;
        int port;
        unsigned valueBits;
    };

    static ActionQueue* Construct(void* storage, unsigned char flag);
    static ActionQueue* Construct(void* storage, int port, unsigned config,
                                  const void* owner, unsigned char live);
    void Reset();
    // The word returned by PushSample and the count returned by Advance keep
    // the legacy entries' physical EAX result; callers may ignore them.
    unsigned PushSample(ActionQueueMessageView sample);
    bool IsEmpty() const;
    bool IsEnabled() const;
    unsigned char ActiveDevice() const;
    int FormatStatus() const;
    Slot* GetAction();
    const Slot* GetAction() const;
    int Advance();
    // AL indicates acceptance; the native entry also forwards the upper three bytes.
    unsigned Accept(ActionQueueMessageView message);
    unsigned Accept(ActionQueueMessageView message, InputQueueEnvironment&);
    static void Replay();
    void Destroy();
    void Initialize(int port, unsigned config);
    void SetPort(int port);
    void SetConfig(unsigned config, const void* label);
    void SetEnabled(unsigned char wanted);
    void RefreshState();
    void PollInput();
    void PollInput(InputQueueEnvironment&);

    int count;
    int writeCursor;
    int readCursor;
    int capacity;
    Slot slots[50];
    int port;
    unsigned enabled;
    InputMapping* mapping;
    unsigned configurationKey;
    const void* label;
    unsigned identifier;
    unsigned char deviceActive;
    unsigned char liveInput;
    unsigned char pad_282[0x2];
    unsigned lastSampleTime;
    unsigned activeSince;
};

static_assert(sizeof(ActionQueue::Slot) == 12);
static_assert(offsetof(ActionQueue::Slot, kind) == 0);
static_assert(offsetof(ActionQueue::Slot, port) == 4);
static_assert(offsetof(ActionQueue::Slot, valueBits) == 8);
#if defined(__i386__)
static_assert(sizeof(ActionQueue) == 0x28c);
static_assert(offsetof(ActionQueue, slots) == 0x10);
static_assert(offsetof(ActionQueue, port) == 0x268);
static_assert(offsetof(ActionQueue, mapping) == 0x270);
static_assert(offsetof(ActionQueue, label) == 0x278);
static_assert(offsetof(ActionQueue, identifier) == 0x27c);
static_assert(offsetof(ActionQueue, count) == 0x0);
static_assert(offsetof(ActionQueue, writeCursor) == 0x4);
static_assert(offsetof(ActionQueue, readCursor) == 0x8);
static_assert(offsetof(ActionQueue, capacity) == 0xc);
static_assert(offsetof(ActionQueue, enabled) == 0x26c);
static_assert(offsetof(ActionQueue, configurationKey) == 0x274);
static_assert(offsetof(ActionQueue, deviceActive) == 0x280);
static_assert(offsetof(ActionQueue, liveInput) == 0x281);
static_assert(offsetof(ActionQueue, lastSampleTime) == 0x284);
static_assert(offsetof(ActionQueue, activeSince) == 0x288);
#endif

}  // namespace nfs::message
