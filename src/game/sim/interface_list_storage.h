#pragma once


namespace nfs::copy {

// These registries keep fixed-size backing storage after the policy-array
// header. The capacity in the header is initialized by each policy.
struct IdRegistryEntry { unsigned id; void* object; };
static_assert(sizeof(IdRegistryEntry) == 8);

template <unsigned Size, class Entry = void*>
struct InterfaceListStorage {
    void* vtable;
    void* data;
    unsigned capacity;
    unsigned count;
    Entry inlineElements[(Size - 0x10) / sizeof(Entry)];
};
static_assert(sizeof(InterfaceListStorage<0x30>) == 0x30);
static_assert(sizeof(InterfaceListStorage<0x18>) == 0x18);
static_assert(sizeof(InterfaceListStorage<0x80>) == 0x80);
using InterfaceListLayout = InterfaceListStorage<0x30>;
static_assert(__builtin_offsetof(InterfaceListLayout, data) == 4);
static_assert(__builtin_offsetof(InterfaceListLayout, count) == 12);

extern InterfaceListStorage<0x30> pursuitParticipantRegistry __asm__("pursuitParticipantRegistry");
extern InterfaceListStorage<0x30> roadBlockRegistry __asm__("roadBlockRegistry");
extern InterfaceListStorage<0x18> loadReceiverRegistry __asm__("loadReceiverRegistry");
extern InterfaceListStorage<0x80> vehicleCacheMembershipRegistry __asm__("vehicleCacheMembershipRegistry");
extern InterfaceListStorage<0x150, IdRegistryEntry> activityIdRegistry __asm__("activityIdRegistry");
extern InterfaceListStorage<0x47d0, IdRegistryEntry> carModelIdRegistry __asm__("carModelIdRegistry");
extern InterfaceListStorage<0xb0, IdRegistryEntry> pursuitCauseIdRegistry __asm__("pursuitCauseIdRegistry");

namespace raw {
extern unsigned char pursuitParticipantRegistry[] __asm__("pursuitParticipantRegistry");
extern unsigned char roadBlockRegistry[] __asm__("roadBlockRegistry");
extern unsigned char loadReceiverRegistry[] __asm__("loadReceiverRegistry");
extern unsigned char vehicleCacheMembershipRegistry[] __asm__("vehicleCacheMembershipRegistry");
extern unsigned char activityIdRegistry[] __asm__("activityIdRegistry");
extern unsigned char carModelIdRegistry[] __asm__("carModelIdRegistry");
extern unsigned char pursuitCauseIdRegistry[] __asm__("pursuitCauseIdRegistry");
}

namespace at {
inline constexpr unsigned pursuitParticipantRegistry = 0x0092fd28u;
inline constexpr unsigned roadBlockRegistry = 0x0092fd58u;
inline constexpr unsigned loadReceiverRegistry = 0x0092fd88u;
inline constexpr unsigned vehicleCacheMembershipRegistry = 0x0092fda0u;
inline constexpr unsigned activityIdRegistry = 0x009303c0u;
inline constexpr unsigned carModelIdRegistry = 0x00930510u;
inline constexpr unsigned pursuitCauseIdRegistry = 0x00934ce0u;
}

}  // namespace nfs::copy
