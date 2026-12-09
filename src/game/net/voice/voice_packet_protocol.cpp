#include "game/net/voice/voice_packet_protocol.h"
#include "game/audio/voices/voice_channel_feed.h"
#include "core/original.h"
#include "game/net/voice/voice_packet_tags.h"

namespace nfs::net {
int Dispatch_865600(void* engine);
}
namespace nfs::time { unsigned TickCount(); }

namespace nfs::net {
namespace voice_packet_detail {
constinit VoicePacketTags packetTags = {
    0x00624f43u, 0x00435344u, {'P', 'N', 'G', 0}, 0x0043494du
};
}  // namespace voice_packet_detail

struct __attribute__((may_alias)) VoicePacketProtocol::ReceiveArguments {
    audio::NetworkVoiceEngineState* volatile engine;
    const VoicePacketPeer* volatile sender;
    VoicePacket* volatile packet;
    volatile int count;
};
struct __attribute__((may_alias)) VoicePacketProtocol::GreetArguments {
    audio::NetworkVoiceEngineState* volatile engine;
    VoicePacket* volatile packet;
    const VoicePacketPeer* volatile sender;
    volatile int count;
};
struct __attribute__((may_alias)) VoicePacketProtocol::ServiceArguments {
    audio::NetworkVoiceEngineState* volatile engine;
    audio::NetworkVoiceSlot* volatile voice;
    volatile int index;
};

namespace {
using Word = unsigned __attribute__((may_alias));
using Handler = void(void*, VoicePacket*, void*);
// Views add only fields established by this protocol, leaving accepted engine/slot layouts intact.
struct __attribute__((may_alias)) ProtocolEngine {
    void* volatile endpoint;
    Handler* volatile handler;
    unsigned unk08;
    void* volatile context;
    volatile int voiceCount;
    audio::NetworkVoiceSlot* volatile voices;
    unsigned unk18;
    volatile unsigned receiveMask;
    volatile unsigned servicedMask;
    unsigned frameSamples;
    audio::NetworkVoiceName name;
    int localPort;
    volatile int timeout;
    volatile int running;
};
struct __attribute__((may_alias)) ProtocolVoice {
    volatile unsigned address;
    volatile unsigned port;
    volatile unsigned senderAddress;
    volatile unsigned senderPort;
    audio::NetworkVoiceName name;
    volatile unsigned flags;
    volatile int state;
    unsigned unk2c;
    volatile unsigned epoch;
    unsigned char unk34[0x40c];
    volatile unsigned lastControl;
    volatile unsigned lastPacket;
    unsigned unk448[2];
    volatile unsigned packetCount;
    volatile unsigned byteCount;
    volatile unsigned remoteVoice;
};
static_assert(sizeof(ProtocolEngine) == 0x48);
static_assert(offsetof(ProtocolEngine, handler) == 4);
static_assert(offsetof(ProtocolEngine, context) == 0x0c);
static_assert(offsetof(ProtocolEngine, receiveMask) == 0x1c);
static_assert(offsetof(ProtocolEngine, servicedMask) == 0x20);
static_assert(offsetof(ProtocolEngine, timeout) == offsetof(audio::NetworkVoiceEngineState, timeout));
static_assert(offsetof(ProtocolEngine, running) == offsetof(audio::NetworkVoiceEngineState, running));
static_assert(offsetof(ProtocolVoice, name) == offsetof(audio::NetworkVoiceSlot, name));
static_assert(offsetof(ProtocolVoice, flags) == 0x24);
static_assert(offsetof(ProtocolVoice, state) == offsetof(audio::NetworkVoiceSlot, active));
static_assert(offsetof(ProtocolVoice, lastControl) == 0x440);
static_assert(offsetof(ProtocolVoice, lastPacket) == 0x444);
static_assert(offsetof(ProtocolVoice, packetCount) == 0x450);
static_assert(offsetof(ProtocolVoice, byteCount) == 0x454);
static_assert(offsetof(ProtocolVoice, remoteVoice) == 0x458);
static_assert(sizeof(ProtocolVoice) == sizeof(audio::NetworkVoiceSlot));
ProtocolEngine& View(audio::NetworkVoiceEngineState* engine) {
    return *reinterpret_cast<ProtocolEngine*>(engine);
}
ProtocolVoice& View(audio::NetworkVoiceSlot* voice) {
    return *reinterpret_cast<ProtocolVoice*>(voice);
}
audio::NetworkVoiceSlot* Advance(audio::NetworkVoiceSlot* voice, unsigned bytes) {
    return reinterpret_cast<audio::NetworkVoiceSlot*>(reinterpret_cast<unsigned>(voice) + bytes);
}
bool SameKind(const volatile unsigned char* kind, const volatile void* address) {
    const auto* const tag = static_cast<const volatile unsigned char*>(address);
    for (unsigned i = 0; i != 3; ++i) {
        const unsigned char first = kind[i];
        const unsigned char second = tag[i];
        if (first != second) return false;
    }
    return true;
}
bool SameName(const volatile unsigned char* packetName, const audio::NetworkVoiceName& name) {
    const auto* next = reinterpret_cast<const volatile unsigned char*>(&name);
    for (;;) {
        const unsigned char first = *packetName;
        const unsigned char second = *next;
        if (first != second) return false;
        if (first == 0) return true;
        ++packetName;
        ++next;
    }
}
void CopyPacketName(audio::NetworkVoiceName& name, const volatile unsigned char* source) {
    const auto* words = reinterpret_cast<const volatile Word*>(source);
    name.words[0] = words[0];
    name.words[1] = words[1];
    name.words[2] = words[2];
    name.words[3] = words[3];
    name.words[4] = words[4];
}
// Existing register-provider contracts, with local unwind information for each save/forward.
__attribute__((naked, noipa)) void MarkLive(void*, int, void*) {
    asm volatile("pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-8\n\t"
        "movl 8(%%esp),%%eax\n\tmovl 12(%%esp),%%ecx\n\tmovl 16(%%esp),%%esi\n\t"
        "movl " NFS_ASM_IMM(0) ",%%edx\n\tcall *%%edx\n\t"
        "popl %%esi\n\t.cfi_restore 6\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : "i"(0x008650a0u) : "memory");
    __builtin_unreachable();
}
__attribute__((naked, noipa)) void SendGreeting(void*, unsigned, void*) {
    asm volatile("pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-8\n\t"
        "movl 16(%%esp),%%esi\n\t"
        "pushl 12(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl 12(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "movl " NFS_ASM_IMM(0) ",%%eax\n\tcall *%%eax\n\t"
        "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "popl %%esi\n\t.cfi_restore 6\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : "i"(0x00864d30u) : "memory");
    __builtin_unreachable();
}
__attribute__((naked, noipa)) void SendControl(unsigned, void*, void*) {
    asm volatile("pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-8\n\t"
        "pushl %%edi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 7,-12\n\t"
        "movl 16(%%esp),%%esi\n\tmovl 20(%%esp),%%edi\n\t"
        "pushl 12(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "movl " NFS_ASM_IMM(0) ",%%eax\n\tcall *%%eax\n\t"
        "addl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\t"
        "popl %%edi\n\t.cfi_restore 7\n\t.cfi_adjust_cfa_offset -4\n\t"
        "popl %%esi\n\t.cfi_restore 6\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : "i"(0x00864dd0u) : "memory");
    __builtin_unreachable();
}
} // namespace

void VoicePacketProtocol::Receive(audio::NetworkVoiceSlot* voice,
    audio::NetworkVoiceEngineState* engine, const VoicePacketPeer* sender,
    VoicePacket* packet, int count) {
    ReceiveArguments arguments{engine, sender, packet, count};
    ReceiveIncoming(voice, arguments);
}

void VoicePacketProtocol::ReceiveIncoming(audio::NetworkVoiceSlot* voice, ReceiveArguments& arguments) {
    static_assert(sizeof(ReceiveArguments) == 16);
    static_assert(offsetof(ReceiveArguments, sender) == 4);
    static_assert(offsetof(ReceiveArguments, packet) == 8);
    auto& peer = View(voice);
    const unsigned base = reinterpret_cast<unsigned>(arguments.engine->voices);
    const int index = static_cast<int>(reinterpret_cast<unsigned>(voice) - base) / 0x45c;
    const unsigned now = ::nfs::time::TickCount();
    const unsigned count = static_cast<unsigned>(arguments.count);
    const unsigned bytes = peer.byteCount;
    const unsigned packets = peer.packetCount + 1u;
    const unsigned oldPort = peer.port;
    peer.byteCount = bytes + count;
    const auto* const sender = arguments.sender;
    peer.packetCount = packets;
    const unsigned newPort = sender->port;
    if (oldPort != newPort) {
        peer.port = newPort;
        peer.packetCount = 0;
    }

    auto* const packet = arguments.packet;
    const auto* const kind = packet->data;
    if (SameKind(kind, &PacketTags().greeting)) {
        CopyPacketName(peer.name, kind + 4);
        peer.remoteVoice = kind[3];
        if (kind[0x18] != 0 && peer.state == 1) MarkLive(voice, index, arguments.engine);
        return;
    }
    if (SameKind(kind, PacketTags().control)) {
        if (peer.state == 1) {
            MarkLive(voice, index, arguments.engine);
            peer.remoteVoice = arguments.packet->data[3];
        }
        const unsigned flags = peer.flags & 0xfffffff5u;
        const unsigned remoteVoice = peer.remoteVoice;
        peer.flags = flags;
        if (remoteVoice != 0 && arguments.engine->running != 0) peer.flags = flags | 4u;
        peer.lastPacket = now;
        return;
    }
    if (SameKind(kind, &PacketTags().microphone)) {
        auto* const heldEngine = arguments.engine;
        if (peer.state == 1) MarkLive(voice, index, heldEngine);
        peer.flags = peer.flags | 0x0eu;
        peer.lastPacket = now;
        auto& owner = View(heldEngine);
        if ((owner.receiveMask & (1u << (static_cast<unsigned>(index) & 31u))) != 0) {
            void* const context = owner.context;
            auto* const currentPacket = arguments.packet;
            auto* const handler = owner.handler;
            handler(&peer.name, currentPacket, context);
        }
        return;
    }
    if (SameKind(kind, &PacketTags().disconnect)) {
        auto* const engine = arguments.engine;
        audio::NetworkVoiceEngine::ReleaseVoices(engine, index);
    }
}

void VoicePacketProtocol::GreetIncoming(GreetArguments& arguments) {
    static_assert(sizeof(GreetArguments) == 16);
    static_assert(offsetof(GreetArguments, packet) == 4);
    static_assert(offsetof(GreetArguments, sender) == 8);
    auto* const initialEngine = arguments.engine;
    const int count = initialEngine->voiceCount;
    if (count <= 0) return;
    auto* voice = initialEngine->voices;
    for (int index = 0; index < count;
         index = static_cast<int>(static_cast<unsigned>(index) + 1u), voice = Advance(voice, 0x45cu)) {
        if (!SameName(arguments.packet->data + 4, voice->name)) continue;
        const auto* const sender = arguments.sender;
        auto& peer = View(voice);
        peer.senderAddress = sender->address;
        peer.senderPort = sender->port;
        // The native tail transfer swaps original S+8/S+12, then Receive sees that same record.
        auto* const packet = arguments.packet;
        arguments.sender = reinterpret_cast<const VoicePacketPeer*>(packet);
        arguments.packet = reinterpret_cast<VoicePacket*>(const_cast<VoicePacketPeer*>(sender));
        ReceiveIncoming(voice, reinterpret_cast<ReceiveArguments&>(arguments));
        return;
    }
}

unsigned VoicePacketProtocol::Service(unsigned tick, audio::NetworkVoiceEngineState* engine,
    audio::NetworkVoiceSlot* voice, int index) {
    ServiceArguments arguments{engine, voice, index};
    return ServiceIncoming(tick, arguments);
}

unsigned VoicePacketProtocol::ServiceIncoming(unsigned tick, ServiceArguments& arguments) {
    static_assert(sizeof(ServiceArguments) == 12);
    static_assert(offsetof(ServiceArguments, voice) == 4);
    static_assert(offsetof(ServiceArguments, index) == 8);
    auto* const voice = arguments.voice;
    auto& peer = View(voice);
    const int state = peer.state;
    if (state == 0) return 0;
    if (tick - peer.lastControl > 0x1f4u) {
        auto* const engine = arguments.engine;
        if (state == 1) SendGreeting(engine, tick, voice);
        else SendControl(tick, engine, voice);
    }
    auto* const flushEngine = arguments.engine;
    ::nfs::audio::VoiceChannelFeed::Flush(tick, 0u, voice, flushEngine);
    const int limit = peer.state == 2 ? arguments.engine->timeout : 0x2710;
    if (static_cast<int>(tick - peer.lastPacket) > limit) {
        const int index = arguments.index;
        auto* const engine = arguments.engine;
        audio::NetworkVoiceEngine::ReleaseVoices(engine, index);
    }
    const auto* const flags = reinterpret_cast<const volatile unsigned char*>(&peer.flags);
    if ((*flags & 2u) == 0) return 0;
    const int index = arguments.index;
    return 1u << (static_cast<unsigned>(index) & 31u);
}

void VoicePacketProtocol::Pump(audio::NetworkVoiceEngineState* engine) {
    while (Dispatch_865600(engine) > 0) {}
    const unsigned tick = ::nfs::time::TickCount();
    unsigned offset = 0;
    int index = 0;
    while (index < engine->voiceCount) {
        auto* const voice = Advance(engine->voices, offset);
        const unsigned flags = Service(tick, engine, voice, index);
        auto& owner = View(engine);
        owner.servicedMask = owner.servicedMask | flags;
        index = static_cast<int>(static_cast<unsigned>(index) + 1u);
        offset += 0x45cu;
    }
}
} // namespace nfs::net
