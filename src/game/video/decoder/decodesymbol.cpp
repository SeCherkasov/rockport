#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::video {
int DecodeBit_806f24(void* coder, unsigned probability);
}  // namespace nfs::video



// DecodeSymbol, EA library unit 16.

namespace nfs::video {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x008087F8, 64 bytes. Walks a binary decoding tree of 12-byte nodes from
// node 0: the bit decoded with the node's probability byte +8 (0x00806F24)
// picks +4 or +0; a link with bit 0 clear names the next node in bits 1..7,
// one with bit 0 set ends the walk and bits 1..7 are the answer. The
// original reaches node 0 as ((tree & ~0xFF) >> 1) & 0x7F. cdecl, ret.
using DecodeBit8087f8Fn = int(void* coder, unsigned probability);

unsigned DecodeSymbol_8087f8(void* coder, unsigned char* tree) {
    unsigned link = 0u;
    do {
        unsigned char* const node = tree + ((link >> 1) & 0x7fu) * 12u;
        const int bit =
            ::nfs::Named<DecodeBit8087f8Fn>(&::nfs::video::DecodeBit_806f24)(coder, node[8]);
        link = bit != 0 ? At<unsigned>(node, 0x4) : At<unsigned>(node, 0x0);
    } while ((link & 1u) == 0u);
    return (link >> 1) & 0x7fu;
}

}  // namespace nfs::video

NFS_BIND_CODE(0x008087f8, nfs::video::DecodeSymbol_8087f8);
NFS_DIAGNOSTIC_CODE(0x008087f8, nfs::video::DecodeSymbol_8087f8);
