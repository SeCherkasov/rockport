#include "game/net/voice/voice_packet_protocol.h"
#include "core/hook.h"

namespace nfs::net {
__attribute__((naked, noipa)) void VoicePacketProtocol::ReceiveEntry(
    audio::NetworkVoiceEngineState*, const VoicePacketPeer*, VoicePacket*, int) {
    asm volatile("leal 4(%%esp),%%edx\n\tpushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %c[body]\n\t"
        "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
        : : [body] "i"(&ReceiveIncoming) : "memory");
}
__attribute__((naked, noipa)) void VoicePacketProtocol::Greet(
    audio::NetworkVoiceEngineState*, VoicePacket*, const VoicePacketPeer*, int) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&GreetIncoming) : "memory");
}
__attribute__((naked, noipa)) unsigned VoicePacketProtocol::ServiceEntry(
    audio::NetworkVoiceEngineState*, audio::NetworkVoiceSlot*, int) {
    asm volatile("leal 4(%%esp),%%edx\n\tpushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %c[body]\n\t"
        "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
        : : [body] "i"(&ServiceIncoming) : "memory");
}
} // namespace nfs::net

NFS_BIND_CODE(0x008652d0, nfs::net::VoicePacketProtocol::ReceiveEntry);
NFS_DIAGNOSTIC_CODE(0x008652d0, nfs::net::VoicePacketProtocol::ReceiveEntry);
NFS_BIND_CODE(0x00865490, nfs::net::VoicePacketProtocol::ServiceEntry);
NFS_DIAGNOSTIC_CODE(0x00865490, nfs::net::VoicePacketProtocol::ServiceEntry);
NFS_BIND_CODE(0x00865540, nfs::net::VoicePacketProtocol::Greet);
NFS_DIAGNOSTIC_CODE(0x00865540, nfs::net::VoicePacketProtocol::Greet);
NFS_BIND_CODE(0x00865840, nfs::net::VoicePacketProtocol::Pump);
NFS_DIAGNOSTIC_CODE(0x00865840, nfs::net::VoicePacketProtocol::Pump);
