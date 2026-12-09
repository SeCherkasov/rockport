#pragma once

namespace nfs::copy {

struct NetworkClockEpoch { unsigned ticks; unsigned char unk_04[4]; };
using ConfiguredClientAddresses = unsigned[3];
struct ForceClientShutdown { unsigned char enabled; unsigned char unk_01[3]; };
static_assert(sizeof(NetworkClockEpoch) == 8);
static_assert(sizeof(ConfiguredClientAddresses) == 12);
static_assert(sizeof(ForceClientShutdown) == 4);

extern NetworkClockEpoch networkClockEpoch __asm__("networkClockEpoch");
extern ConfiguredClientAddresses configuredClientAddresses __asm__("configuredClientAddresses");
extern unsigned networkServerMode __asm__("networkServerMode");
extern unsigned networkUseLobbies __asm__("networkUseLobbies");
extern unsigned challengeInvitationPending __asm__("challengeInvitationPending");
extern unsigned networkSessionPumpState __asm__("networkSessionPumpState");
extern ForceClientShutdown forceClientShutdown __asm__("forceClientShutdown");
extern unsigned networkSessionEntryCount __asm__("networkSessionEntryCount");

namespace raw {
extern unsigned char networkClockEpoch[] __asm__("networkClockEpoch");
extern unsigned char configuredClientAddresses[] __asm__("configuredClientAddresses");
extern unsigned char networkServerMode[] __asm__("networkServerMode");
extern unsigned char networkUseLobbies[] __asm__("networkUseLobbies");
extern unsigned char challengeInvitationPending[] __asm__("challengeInvitationPending");
extern unsigned char networkSessionPumpState[] __asm__("networkSessionPumpState");
extern unsigned char forceClientShutdown[] __asm__("forceClientShutdown");
extern unsigned char networkSessionEntryCount[] __asm__("networkSessionEntryCount");
}

namespace at {
inline constexpr unsigned networkClockEpoch = 0x009b40d8u;
inline constexpr unsigned configuredClientAddresses = 0x009b40f8u;
inline constexpr unsigned networkServerMode = 0x009b416cu;
inline constexpr unsigned networkUseLobbies = 0x009b4174u;
inline constexpr unsigned challengeInvitationPending = 0x009b41ecu;
inline constexpr unsigned networkSessionPumpState = 0x009b4220u;
inline constexpr unsigned forceClientShutdown = 0x009b4224u;
inline constexpr unsigned networkSessionEntryCount = 0x009b4230u;
}

}  // namespace nfs::copy
