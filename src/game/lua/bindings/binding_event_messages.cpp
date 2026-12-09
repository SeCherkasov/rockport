#include "game/lua/bindings/binding_event_messages.h"
#include <cstddef>

namespace nfs::message {
unsigned* MNotifyFinished__GetKind(unsigned*);
unsigned* MNotifySpeedTrap__GetKind(unsigned*);
unsigned* MNotifyRacePlacement__GetKind(unsigned*);
unsigned* MSetCopsEnabled__GetKind(unsigned*);
}

namespace nfs::lua {
namespace {
struct __attribute__((may_alias)) EventHeader {
    volatile unsigned kind;
    volatile unsigned unk_04;
    volatile unsigned size;
    volatile unsigned unk_0c;
};
struct __attribute__((may_alias)) FinishedEvent {
    EventHeader header;
    volatile unsigned collection;
};
struct __attribute__((may_alias)) RaceEvent {
    EventHeader header;
    volatile unsigned collection;
    volatile unsigned racer;
    volatile unsigned result;
};
struct __attribute__((may_alias)) CopControlEvent {
    EventHeader header;
    volatile unsigned char enabled;
    unsigned char untouched[3];
};
static_assert(sizeof(EventHeader) == 0x10);
static_assert(sizeof(FinishedEvent) == 0x14);
static_assert(offsetof(FinishedEvent, collection) == 0x10);
static_assert(sizeof(RaceEvent) == 0x1c);
static_assert(offsetof(RaceEvent, racer) == 0x14);
static_assert(offsetof(RaceEvent, result) == 0x18);
static_assert(sizeof(CopControlEvent) == 0x14);
static_assert(offsetof(CopControlEvent, enabled) == 0x10);

// First and third words are held at different points in the header stores;
// the second word stays borrowed until both zero publications complete.
void InitializeRaceEvent(RaceEvent& message, const volatile unsigned* payload,
                         unsigned kind) {
    const unsigned collection = payload[0];
    message.header.kind = kind;
    const unsigned result = payload[2];
    message.header.unk_04 = 0;
    message.header.unk_0c = 0;
    const unsigned racer = payload[1];
    message.racer = racer;
    message.header.size = sizeof(RaceEvent);
    message.collection = collection;
    message.result = result;
}
} // namespace

struct __attribute__((may_alias)) BindingEventMessages::Payload {
    volatile unsigned words[3];
};

void* BindingEventMessages::FinishedBorrowed(void* storage,
                                            const volatile unsigned* payload) {
    unsigned kind;
    message::MNotifyFinished__GetKind(&kind);
    // Native604832 holds collection after GetKind, before any header writes.
    const unsigned collection = *payload;
    auto& event = *static_cast<FinishedEvent*>(storage);
    event.header.kind = kind;
    event.header.unk_04 = 0;
    event.header.unk_0c = 0;
    event.header.size = sizeof(FinishedEvent);
    event.collection = collection;
    return storage;
}
void* BindingEventMessages::RacePlacementBorrowed(void* storage,
                                                 const volatile unsigned* words) {
    return InitializeRacePlacement(storage,
        const_cast<const Payload*>(reinterpret_cast<const volatile Payload*>(words)));
}

void* BindingEventMessages::InitializeSpeedTrap(void* storage, const Payload* payload) {
    unsigned kind;
    message::MNotifySpeedTrap__GetKind(&kind);
    InitializeRaceEvent(*static_cast<RaceEvent*>(storage), payload->words, kind);
    return storage;
}
void* BindingEventMessages::InitializeRacePlacement(void* storage, const Payload* payload) {
    unsigned kind;
    message::MNotifyRacePlacement__GetKind(&kind);
    InitializeRaceEvent(*static_cast<RaceEvent*>(storage), payload->words, kind);
    return storage;
}
void* BindingEventMessages::InitializeCopsEnabled(void* storage, const Payload* payload) {
    unsigned kind;
    message::MSetCopsEnabled__GetKind(&kind);
    const unsigned char enabled = *reinterpret_cast<const volatile unsigned char*>(payload);
    auto& event = *static_cast<CopControlEvent*>(storage);
    event.header.kind = kind;
    event.header.unk_04 = 0;
    event.header.unk_0c = 0;
    event.header.size = sizeof(CopControlEvent);
    event.enabled = enabled;
    return storage;
}
} // namespace nfs::lua
