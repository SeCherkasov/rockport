#pragma once

#include <cstddef>

namespace nfs::message {

using EventArenaWord = unsigned __attribute__((may_alias));

struct FrameEventArenaStorage {
    EventArenaWord allocationBase;
    EventArenaWord allocationCursor;
    EventArenaWord retirementCursor;
    EventArenaWord unk_0C;
    EventArenaWord disposingEvent;
};
static_assert(sizeof(FrameEventArenaStorage) == 0x14);
static_assert(alignof(FrameEventArenaStorage) == 4);
static_assert(offsetof(FrameEventArenaStorage, allocationCursor) == 0x04);
static_assert(offsetof(FrameEventArenaStorage, retirementCursor) == 0x08);
static_assert(offsetof(FrameEventArenaStorage, unk_0C) == 0x0c);
static_assert(offsetof(FrameEventArenaStorage, disposingEvent) == 0x10);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern FrameEventArenaStorage frameEventArena __asm__("frameEventArena");
#endif

[[gnu::always_inline]] inline FrameEventArenaStorage& FrameEventArena() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return frameEventArena;
#else
    return *reinterpret_cast<FrameEventArenaStorage*>(0x0092038cu);
#endif
}

[[gnu::always_inline]] inline unsigned EventArenaCursorAddress() {
    return reinterpret_cast<unsigned>(&FrameEventArena().allocationCursor);
}
[[gnu::always_inline]] inline unsigned EventArenaRetirementAddress() {
    return reinterpret_cast<unsigned>(&FrameEventArena().retirementCursor);
}

struct EventArenaCursorLocation {
    [[gnu::always_inline]] static inline unsigned Address() { return EventArenaCursorAddress(); }
};
struct EventArenaRetirementLocation {
    [[gnu::always_inline]] static inline unsigned Address() { return EventArenaRetirementAddress(); }
};
inline constexpr EventArenaCursorLocation kEventArenaCursor;
inline constexpr EventArenaRetirementLocation kEventArenaRetirement;

}  // namespace nfs::message
