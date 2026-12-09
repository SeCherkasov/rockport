#include "game/net/sessions/reporting_session.h"
#include "game/audio/network/network_voice_engine.h"
#include "game/net/transport/peer_lookup_controller.h"
#include "game/string/byte_string.h"
#include "core/hook.h"

namespace nfs::net {
namespace {
using Word = unsigned __attribute__((may_alias));

volatile Word& PropertyWord(unsigned owner, unsigned offset) {
    return *reinterpret_cast<volatile Word*>(owner + offset);
}
}

int ReportingSession::SetPropertyIncoming(const volatile unsigned* input) {
    // Borrow the original five-word packet: each tag reads only its inputs,
    // in the witnessed order. The fourth word is never used.
    const unsigned tag = input[1];
    switch (tag) {
    case 0x6175746fu: { // auto
        const unsigned value = input[2];
        const unsigned owner = input[0];
        PropertyWord(owner, 0x180) = value;
        return 0;
    }
    case 0x63626670u: { // cbfp
        const unsigned owner = input[0];
        const unsigned pointer = input[4];
        PropertyWord(owner, 0) = pointer;
        return 0;
    }
    case 0x63627570u: { // cbup
        const unsigned pointer = input[4];
        const unsigned owner = input[0];
        PropertyWord(owner, 4) = pointer;
        return 0;
    }
    case 0x64697374u: { // dist: the native signed upper bound admits negatives.
        const unsigned owner = input[0];
        const int index = static_cast<int>(input[2]);
        if (index >= static_cast<int>(PropertyWord(owner, 0x190))) return -1;
        const unsigned pointer = input[4];
        PropertyWord(owner, 0x238u + static_cast<unsigned>(index) * 0xb0u) = pointer;
        return 0;
    }
    case 0x64737276u: { // dsrv
        const char* const source = reinterpret_cast<const char*>(input[4]);
        const unsigned owner = input[0];
        str::bytes::CopyPaddedTerminated(reinterpret_cast<char*>(owner + 0x3cu), source, 0x30u);
        return 0;
    }
    case 0x6474696du: { // dtim
        const unsigned owner = input[0];
        void* const timer = reinterpret_cast<void*>(PropertyWord(owner, 0x38));
        const unsigned value = input[2];
        PropertyWord(owner, 0xe0) = value;
        if (timer != nullptr) {
            const unsigned capacity = PropertyWord(owner, 0x194);
            int span = static_cast<int>(capacity * value);
            if (span > 60000) span = 60000;
            PeerLookupController::SetProperty(timer, 0x74696d65u,
                static_cast<unsigned>(span));
        }
        return 0;
    }
    case 0x6c627566u: { // lbuf
        const unsigned owner = input[0];
        const unsigned value = input[2];
        PropertyWord(owner, 0x30) = value;
        return 0;
    }
    case 0x6d696e70u: { // minp
        const unsigned value = input[2];
        const unsigned owner = input[0];
        PropertyWord(owner, 0xe4) = value;
        return 0;
    }
    case 0x6d6e676cu: { // mngl
        const unsigned value = input[2];
        const unsigned owner = input[0];
        PropertyWord(owner, 0x174) = value;
        return 0;
    }
    case 0x6d6f7574u: { // mout
        const unsigned owner = input[0];
        const unsigned value = input[2];
        PropertyWord(owner, 0xe8) = value;
        return 0;
    }
    case 0x6d776964u: { // mwid shares the same physical field.
        const unsigned value = input[2];
        const unsigned owner = input[0];
        PropertyWord(owner, 0xe8) = value;
        return 0;
    }
    case 0x70656572u: { // peer
        const unsigned value = input[2];
        const unsigned owner = input[0];
        PropertyWord(owner, 0x178) = value;
        return 0;
    }
    case 0x74696d65u: { // time
        const unsigned owner = input[0];
        const int value = static_cast<int>(input[2]);
        PropertyWord(owner, 0xdc) = static_cast<unsigned>(value);
        auto* const clock = reinterpret_cast<audio::NetworkVoiceEngineState*>(PropertyWord(owner, 0x6c));
        if (clock != nullptr) audio::NetworkVoiceEngine::SetProperty(clock, 0x74696d65u, value);
        return 0;
    }
    case 0x74797065u: { // type writes a DWORD, including the two bytes after kind.
        const unsigned owner = input[0];
        const unsigned value = input[2];
        PropertyWord(owner, 0x2c) = value;
        return 0;
    }
    default:
        return -1;
    }
}

int ReportingSession::SetProperty(ReportingSession*, unsigned, int, unsigned, void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&SetPropertyIncoming) : "memory");
}

int ReportingSession::ReadPropertyIncoming(const volatile unsigned* input) {
    const unsigned tag = input[1];
    switch (tag) {
    case 0x63626670u: // cbfp
    case 0x63627570u: { // cbup
        const unsigned output = input[2];
        if (output == 0) return -1;
        if (__builtin_bit_cast(int, input[3]) < 4) return -1;
        const unsigned owner = input[0];
        const unsigned value = PropertyWord(owner, tag == 0x63626670u ? 0u : 4u);
        PropertyWord(output, 0) = value;
        return 0;
    }
    case 0x6474696du: // dtim
        return __builtin_bit_cast(int, PropertyWord(input[0], 0xe0));
    case 0x696e676du: // ingm
        return PropertyWord(input[0], 0x18c) != 0 ? 1 : 0;
    case 0x6c627566u: // lbuf
        return __builtin_bit_cast(int, PropertyWord(input[0], 0x30));
    case 0x6d696e70u: // minp
        return __builtin_bit_cast(int, PropertyWord(input[0], 0xe4));
    case 0x6d6e676cu: // mngl
        return __builtin_bit_cast(int, PropertyWord(input[0], 0x174));
    case 0x6d6f7574u: // mout
    case 0x6d776964u: // mwid
        return __builtin_bit_cast(int, PropertyWord(input[0], 0xe8));
    case 0x70656572u: // peer
        return __builtin_bit_cast(int, PropertyWord(input[0], 0x178));
    case 0x73657373u: { // sess: size, owner, output are read in native order.
        const unsigned capacity = input[3];
        const unsigned owner = input[0];
        const unsigned output = input[2];
        str::bytes::CopyPaddedTerminated(reinterpret_cast<char*>(output),
            reinterpret_cast<const char*>(owner + 0xf0u), capacity);
        return 0;
    }
    case 0x74797065u: // type reads the full DWORD, not just kind's low WORD.
        return __builtin_bit_cast(int, PropertyWord(input[0], 0x2c));
    default:
        return -1;
    }
}

int ReportingSession::ReadProperty(ReportingSession*, unsigned, void*, int) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&ReadPropertyIncoming) : "memory");
}
} // namespace nfs::net

NFS_BIND_CODE(0x0085cf40, nfs::net::ReportingSession::SetProperty);
NFS_DIAGNOSTIC_CODE(0x0085cf40, nfs::net::ReportingSession::SetProperty);
NFS_BIND_CODE(0x0085ce10, nfs::net::ReportingSession::ReadProperty);
NFS_DIAGNOSTIC_CODE(0x0085ce10, nfs::net::ReportingSession::ReadProperty);
