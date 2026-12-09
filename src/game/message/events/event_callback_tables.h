#pragma once

#include "game/message/events/event_key_tree.h"

#include <cstddef>
#include <cstdint>

namespace nfs::message::event_callbacks {

// The callback signatures vary by event and consumer. The table stores a
// code pointer; each dispatch site applies its existing call signature.
using CallbackAddress = void (*)();
inline constexpr unsigned Count = event_keys::SlotCount;
static_assert(sizeof(CallbackAddress) == 4);

struct ParallelCallbacks {
    CallbackAddress slots[Count];
    std::uint32_t padding;
};
static_assert(offsetof(ParallelCallbacks, padding) == 0x284);
static_assert(sizeof(ParallelCallbacks) == 0x288);

struct ScriptCallbacks {
    CallbackAddress slots[Count];
    // The singleton block starts at slots[160]; these are its remaining words.
    CallbackAddress singleton[3];
};
static_assert(offsetof(ScriptCallbacks, singleton) == 0x284);
static_assert(sizeof(ScriptCallbacks) == 0x290);

extern ParallelCallbacks eventRecorderCallbacks __asm__("eventRecorderCallbacks");
extern ParallelCallbacks eventLoaderCallbacks __asm__("eventLoaderCallbacks");
extern ScriptCallbacks eventScriptCallbacks __asm__("eventScriptCallbacks");

enum class Singleton : unsigned { Filter, Record, Item };

inline CallbackAddress SingletonAt(Singleton slot) {
    return eventScriptCallbacks.singleton[static_cast<unsigned>(slot)];
}

}  // namespace nfs::message::event_callbacks
