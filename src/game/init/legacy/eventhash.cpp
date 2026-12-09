#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"

// EventHash, zMain.obj.

namespace nfs::init {
// 0x00627CE0. Answers the attribute hash that goes with one event, and 0 for
// every event that has none.
//
// The argument is the event record: word 0 is a kind and has to be exactly 1,
// word 1 is the identifier. The original then subtracts 14, refuses anything
// past 0xC5 unsigned -- which is the same as refusing everything outside
// 14..205 -- and goes through a byte index table at 0x00627F20 into a jump
// table at 0x00627E4C. Fifty-two of the fifty-three entries do nothing but load
// a constant into eax and return; the fifty-third is the shared `xor eax,eax`
// that every unlisted identifier lands on.
//
// Written here as the switch it is. The index and jump tables are the
// compiler's own way of spelling that switch and are not referred to by
// address; GCC builds whatever it prefers from the same case list.
//
// Several runs of identifiers map to consecutive hashes -- 59..67 to
// 0x59B163BB..C3, 71..73 and 75..77 and 79..83 into the 0x74A5E7Dx family -- so
// the identifiers were laid out to match a run of attribute names; the gaps in
// those runs are real, and the missing identifiers answer 0.
//
// cdecl, one pointer argument, and the answer is the whole point of the call.
unsigned EventHash_627ce0(const unsigned* event) {
    if (event[0] != 1u) {
        return 0u;
    }
    switch (event[1]) {
        case 14:  return 0x8b9759f5u;
        case 15:  return 0x8fde18fbu;
        case 28:  return 0xf47a1f24u;
        case 29:  return 0xcbd7bef1u;
        case 42:  return 0xe771b94eu;
        case 54:  return 0xf570ad14u;
        case 56:  return 0x8b9cd6f1u;
        case 57:  return 0xffbe6990u;
        case 58:  return 0xf770e262u;
        case 59:  return 0x59b163bbu;
        case 60:  return 0x59b163bcu;
        case 61:  return 0x59b163bdu;
        case 62:  return 0x59b163beu;
        case 63:  return 0x59b163bfu;
        case 64:  return 0x59b163c0u;
        case 65:  return 0x59b163c1u;
        case 66:  return 0x59b163c2u;
        case 67:  return 0x59b163c3u;
        case 68:  return 0x8fdddb4bu;
        case 69:  return 0x74a3f1ddu;
        case 70:  return 0xf6a9e3b3u;
        case 71:  return 0x74a5e7e0u;
        case 72:  return 0x74a5e7e1u;
        case 73:  return 0x74a5e7e2u;
        case 75:  return 0x74a5e7ddu;
        case 76:  return 0x74a5e7deu;
        case 77:  return 0x74a5e7dfu;
        case 79:  return 0x74a5e7dau;
        case 80:  return 0x74a5e7dbu;
        case 81:  return 0x74a5e7dcu;
        case 82:  return 0x74a5e7d9u;
        case 83:  return 0x4cd46553u;
        case 87:  return 0x8fdddb4cu;
        case 88:  return 0x8fdddb4du;
        case 100: return 0x8fdddb4eu;
        case 101: return 0x8fdddb4fu;
        case 102: return 0x8fdddb50u;
        case 156: return 0xa4406307u;
        case 157: return 0x5562bc37u;
        case 181: return 0xd41b2c39u;
        case 184: return 0x8ba02137u;
        case 197: return 0xff803d82u;
        case 199: return 0x8b9ae10du;
        case 200: return 0x59b165c9u;
        case 201: return 0xff895c70u;
        case 203: return 0x8b9ce72fu;
        case 205: return 0xffa894a2u;
        case 207: return 0x8fdddadbu;
        case 208: return 0x8b98b0dcu;
        case 209: return 0x8b9e0243u;
        case 210: return 0xe01dbd99u;
        case 211: return 0xd3cd3f77u;
        default:  return 0u;
    }
}

}  // namespace nfs::init

NFS_BIND_CODE(0x00627ce0, nfs::init::EventHash_627ce0);
NFS_DIAGNOSTIC_CODE(0x00627ce0, nfs::init::EventHash_627ce0);
