#pragma once

#include <cstddef>
#include <cstdint>

namespace nfs::net {

// The control datagram's final byte is updated before each send.
struct VoicePacketTags {
    std::uint32_t greeting;
    std::uint32_t disconnect;
    unsigned char control[4];
    std::uint32_t microphone;
};
static_assert(sizeof(VoicePacketTags) == 0x10);
static_assert(offsetof(VoicePacketTags, disconnect) == 0x4);
static_assert(offsetof(VoicePacketTags, control) == 0x8);
static_assert(offsetof(VoicePacketTags, microphone) == 0xc);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
namespace voice_packet_detail {
extern VoicePacketTags packetTags;
}  // namespace voice_packet_detail
#endif

inline VoicePacketTags& PacketTags() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return voice_packet_detail::packetTags;
#else
    return *reinterpret_cast<VoicePacketTags*>(0x0090d4f8u);
#endif
}

}  // namespace nfs::net
