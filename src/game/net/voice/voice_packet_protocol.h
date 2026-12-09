#pragma once
#include "game/audio/network/network_voice_engine.h"

namespace nfs::net {
struct __attribute__((may_alias)) VoicePacketPeer {
    volatile unsigned address;
    volatile unsigned port;
};
// The first word is the decoded payload length; the following bytes are wire data.
struct __attribute__((may_alias)) VoicePacket {
    volatile int length;
    volatile unsigned char data[0x404];
};
static_assert(sizeof(VoicePacketPeer) == 8);
static_assert(offsetof(VoicePacket, data) == 4);
static_assert(sizeof(VoicePacket) == 0x408);

class VoicePacketProtocol final {
public:
    static void Receive(audio::NetworkVoiceSlot* voice, audio::NetworkVoiceEngineState* engine,
                        const VoicePacketPeer* sender, VoicePacket* packet, int count);
    static void Greet(audio::NetworkVoiceEngineState* engine, VoicePacket* packet,
                      const VoicePacketPeer* sender, int count);
    static unsigned Service(unsigned tick, audio::NetworkVoiceEngineState* engine,
                            audio::NetworkVoiceSlot* voice, int index);
    static void Pump(audio::NetworkVoiceEngineState* engine);

    // Native entries carry voice/tick in EAX and retain their original stack words.
    static void ReceiveEntry(audio::NetworkVoiceEngineState*, const VoicePacketPeer*, VoicePacket*, int);
    static unsigned ServiceEntry(audio::NetworkVoiceEngineState*, audio::NetworkVoiceSlot*, int);
private:
    struct ReceiveArguments;
    struct GreetArguments;
    struct ServiceArguments;
    static void ReceiveIncoming(audio::NetworkVoiceSlot* voice, ReceiveArguments& arguments);
    static void GreetIncoming(GreetArguments& arguments);
    static unsigned ServiceIncoming(unsigned tick, ServiceArguments& arguments);
};
} // namespace nfs::net
