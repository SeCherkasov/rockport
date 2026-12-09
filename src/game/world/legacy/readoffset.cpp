#include "game/net/quantizers/int_quantizer_descriptor.h"
#include "game/net/legacy/bitstreamrecord.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"


// ReadOffset, zWorld.obj.

namespace nfs::world {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x00732FD0, 48 bytes. Reads an offset of the width at +0x12C of the
// object from the bit stream that arrives in ecx and is passed on untouched
// (0x0078A3A0, thiscall, `ret 0x8`, the word cleared first), and rebases it
// by the object (0x0078A2C0, thiscall on the object, `ret 0x4`: +0x130
// plus the offset). thiscall on the stream, `ret 0x4`, eax from the second
// call.
int NFS_THISCALL ReadOffset_732fd0(void* stream, void* object) {
    unsigned bits = 0;
    ::nfs::net::BitStreamRecord::Read(stream, &bits,
        At<int>(object, 0x12c));
    return reinterpret_cast<const ::nfs::net::IntQuantizerDescriptor144*>(
        object)->Decode(bits);
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00732fd0, nfs::world::ReadOffset_732fd0);
NFS_DIAGNOSTIC_CODE(0x00732fd0, nfs::world::ReadOffset_732fd0);
