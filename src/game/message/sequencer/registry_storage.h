#pragma once

namespace nfs::message {

struct EventSequencerSystem;

namespace detail {

inline constexpr unsigned kSequencerRegistryCapacity = 1024;
using SequencerRegistrySlots = EventSequencerSystem*[kSequencerRegistryCapacity];
static_assert(sizeof(SequencerRegistrySlots) == 0x1000);
static_assert(alignof(SequencerRegistrySlots) == 4);
static_assert(sizeof(unsigned) == 4);
static_assert(sizeof(float) == 4);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern SequencerRegistrySlots eventSequencerSystems __asm__("eventSequencerSystems");
extern unsigned eventSequencerCount __asm__("eventSequencerCount");
extern float eventSequencerClock __asm__("eventSequencerClock");
#endif

}  // namespace detail

[[gnu::always_inline]] inline EventSequencerSystem** RegisteredSequencerSystems() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return detail::eventSequencerSystems;
#else
    return reinterpret_cast<EventSequencerSystem**>(0x0091e148u);
#endif
}

[[gnu::always_inline]] inline unsigned& RegisteredSequencerCount() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return detail::eventSequencerCount;
#else
    return *reinterpret_cast<unsigned*>(0x009203a4u);
#endif
}

[[gnu::always_inline]] inline float& SequencerClock() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return detail::eventSequencerClock;
#else
    return *reinterpret_cast<float*>(0x009203a8u);
#endif
}

}  // namespace nfs::message
