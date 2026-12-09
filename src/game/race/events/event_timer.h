#pragma once

#include <cstddef>

namespace nfs::race {

// The notification borrows the timer's name, just as MNotifyTimer does. The
// consumer must finish before Update reloads elapsed and period.
struct EventTimerNotification {
    unsigned channel;
    const char* name;
};

struct EventTimerNotificationTarget {
    void* context;
    void (*post)(void* context, const EventTimerNotification& notification);
};

// Save records omit the runtime name hash. Padding and the unused final name
// byte are preserved rather than serialized as newly initialized data.
struct __attribute__((may_alias)) SavedEventTimer {
    float period;
    unsigned char active;
    unsigned char unk_05[3];
    float elapsed;
    char name[0x14];
};

struct __attribute__((may_alias)) EventTimer {
    float period;
    unsigned char active;
    unsigned char unk_05[3];
    float elapsed;
    unsigned nameHash;
    char name[0x14];

    void Initialize();
#if !defined(__x86_64__)
    void Update(float step);
    static EventTimerNotificationTarget LegacyNotificationTarget();
#endif
    void Update(float step, const EventTimerNotificationTarget& target);
    void Load(const SavedEventTimer& source);
    void Save(SavedEventTimer& destination) const;
};

static_assert(sizeof(SavedEventTimer) == 0x20);
static_assert(offsetof(SavedEventTimer, active) == 4);
static_assert(offsetof(SavedEventTimer, elapsed) == 8);
static_assert(offsetof(SavedEventTimer, name) == 0xc);
static_assert(sizeof(EventTimer) == 0x24);
static_assert(offsetof(EventTimer, active) == 4);
static_assert(offsetof(EventTimer, elapsed) == 8);
static_assert(offsetof(EventTimer, nameHash) == 0xc);
static_assert(offsetof(EventTimer, name) == 0x10);

}  // namespace nfs::race
