#include "core/hook.h"
#include "game/runtime/diagnostics/stack_cookie.h"
#include "game/net/voice/voice_datagram_endpoint.h"
#include "core/original.h"
#include "game/net/voice/voice_packet_tags.h"
#include "core/original_data/shared/objects.h"

// Belongs next to net/peercontrolsend.cpp: the other datagram the voice
// pump 0x00865490 sends one peer -- the 25-byte greeting that opens with
// the tag at 0x0090D4F8 (the one datagramdispatch.cpp answers with the
// handshake).

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// 0x007D6CB0, the frame cookie check, the cookie in ecx.

struct __attribute__((may_alias)) GreetingArguments {
    void* volatile owner;
    volatile unsigned time;
};
static_assert(sizeof(GreetingArguments) == 8);
static_assert(offsetof(GreetingArguments, time) == 4);

// 0x00864D30, 123 bytes. The peer entry arrives in esi (`[esi+0x450]` at
// 0x00864D71, esi never written; its address words are what the send
// reads), the owner and the time as the two stack words. cdecl, bare `ret`;
// the caller jumps to 0x008654DC, which loads edi and calls 0x00864E10,
// whose first instruction writes al -- eax is not read back.
//
// 0x00864D33..0x00864D6D: the greeting: the four bytes at 0x0090D4F8 with
//   the last one replaced by the owner's byte at +0x44, the twenty bytes
//   at +0x28 of the owner, and whether the peer's +0x450 is above zero.
// 0x00864D7D..0x00864D8F: sent from the owner's endpoint (+0) to the peer.
// 0x00864D94..0x00864D9C: the time goes to the peer's +0x440.
__attribute__((noipa, force_align_arg_pointer))
unsigned Greet_864d30Body(void* peer, GreetingArguments* arguments) {
    const unsigned cookie = runtime::StackCookie::Capture();
    unsigned char greeting[0x1c];
    At<unsigned>(greeting, 0u) = PacketTags().greeting;
    void* const owner = arguments->owner;
    greeting[3] = At<unsigned char>(owner, 0x44u);
    for (unsigned word = 0; word < 5u; ++word) {
        At<unsigned>(greeting, 4u + word * 4u) =
            At<unsigned>(owner, 0x28u + word * 4u);
    }
    greeting[0x18] = At<int>(peer, 0x450u) > 0 ? 1 : 0;
    VoiceDatagramEndpoint::Send(At<VoiceEndpointState*>(owner, 0u),
        static_cast<const VoicePacketPeer*>(peer), greeting, 0x19);
    const unsigned time = arguments->time;
    At<unsigned>(peer, 0x440u) = time;
    runtime::StackCookie::Check(cookie);
    return time;
}

}  // namespace

__attribute__((naked)) unsigned Greet_864d30(void*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tpush %%esi\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "lea 8(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
        :: [body] "i" (&Greet_864d30Body) : "eax", "ecx", "edx", "memory", "cc");
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00864d30, nfs::net::Greet_864d30);
NFS_DIAGNOSTIC_CODE(0x00864d30, nfs::net::Greet_864d30);
