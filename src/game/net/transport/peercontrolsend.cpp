#include "core/hook.h"
#include "game/net/voice/voice_datagram_endpoint.h"
#include "core/original.h"
#include "game/net/voice/voice_packet_tags.h"

// One of the voice engine's four-byte control datagrams (the payload at
// 0x0090D500), sent to one peer. The only caller, 0x00865490, loads esi
// from its frame and edi from ebp at 0x008654CE..0x008654D2, pushes one
// word ahead of the branch and cleans it itself at 0x008654D9; it reads
// no register the body leaves behind -- edi is reloaded at 0x008654DC.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x00864DD0, 49 bytes. The byte at +0x44 of the engine becomes the fourth
// payload byte (0x0090D503); the payload goes from the engine's endpoint
// (+0x00, read after that store) to the peer; the stack word is stored at
// +0x440 of the peer and bit 0x100 of the engine's +0x24 is cleared.
__attribute__((noipa, force_align_arg_pointer))
unsigned SendPeerControl_864dd0Body(void* engine, void* peer,
                                   const volatile unsigned* stampCell) {
    auto& tags = PacketTags();
    tags.control[3] = At<unsigned char>(engine, 0x44);
    VoiceDatagramEndpoint::Send(
        At<VoiceEndpointState*>(engine, 0x0), static_cast<const VoicePacketPeer*>(peer),
        tags.control, sizeof(tags.control));
    At<unsigned>(peer, 0x440) = *stampCell;
    const unsigned flags = At<unsigned>(engine, 0x24) & 0xfffffeffu;
    At<unsigned>(engine, 0x24) = flags;
    return flags;
}

// The engine in esi, the peer in edi, one stack word; cdecl, bare `ret`.
// Sample the original stamp word after Send and keep the new +0x24 in EAX.
__attribute__((naked)) unsigned SendPeerControl_864dd0(unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tpush %%edi\n\t"
        ".cfi_adjust_cfa_offset 4\n\tpush %%esi\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "lea 12(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -12\n\tret"
        :: [body] "i" (&SendPeerControl_864dd0Body)
        : "eax", "ecx", "edx", "memory", "cc");
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00864dd0, nfs::net::SendPeerControl_864dd0);
NFS_DIAGNOSTIC_CODE(0x00864dd0, nfs::net::SendPeerControl_864dd0);
