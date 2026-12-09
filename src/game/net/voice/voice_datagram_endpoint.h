#pragma once
#include <cstddef>

namespace nfs::net {
struct VoicePacketPeer;
struct __attribute__((may_alias)) VoiceEndpointAddress {
    volatile unsigned short family;
    volatile unsigned short port;
    volatile unsigned address;
    volatile unsigned reserved[2];
};
struct __attribute__((may_alias)) VoiceEndpointState {
    volatile int socket;
    VoiceEndpointAddress local;
};
static_assert(sizeof(VoiceEndpointAddress) == 0x10);
static_assert(offsetof(VoiceEndpointAddress, port) == 2);
static_assert(offsetof(VoiceEndpointAddress, address) == 4);
static_assert(offsetof(VoiceEndpointState, local) == 4);
static_assert(sizeof(VoiceEndpointState) == 0x14);

class VoiceDatagramEndpoint final {
public:
    static VoiceEndpointState* Open(int port);
    static void Close(VoiceEndpointState* endpoint);
    // Native cdecl4; zero peer address returns zero, otherwise the full sendto reply.
    __attribute__((naked))
    static int Send(VoiceEndpointState* endpoint, const VoicePacketPeer* peer,
                    const void* payload, int length);
private:
    struct OpenArguments;
    static VoiceEndpointState* OpenIncoming(OpenArguments& arguments);
    struct SendArguments;
    __attribute__((noipa, force_align_arg_pointer))
    static int SendIncoming(SendArguments& arguments);
};
} // namespace nfs::net
