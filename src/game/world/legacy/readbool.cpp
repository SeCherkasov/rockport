#include "game/net/legacy/bitstreamrecord.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"



// ReadBool, zWorld.obj.

namespace nfs::world {

// 0x00733010, 39 bytes. Reads one bit from the stream that arrives in ecx
// and is passed on untouched (0x0078A3A0, thiscall, `ret 0x8`, the word
// cleared first) and stores whether it was set as a byte. thiscall on the
// stream, `ret 0x4`, the bit word in eax.
unsigned NFS_THISCALL ReadBool_733010(void* stream, unsigned char* out) {
    unsigned bits = 0;
    ::nfs::net::BitStreamRecord::Read(stream, &bits, 1);
    *out = bits != 0 ? 1 : 0;
    return bits;
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00733010, nfs::world::ReadBool_733010);
NFS_DIAGNOSTIC_CODE(0x00733010, nfs::world::ReadBool_733010);
