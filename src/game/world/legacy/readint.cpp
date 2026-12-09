#include "game/net/quantizers/int_quantizer_descriptor.h"
#include "game/net/legacy/bitstreamrecord.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"


// ReadInt, zWorld.obj.

namespace nfs::world {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace


// 0x00732F90 reads a code at the descriptor width and stores its decoded
// integer as a full word. thiscall, `ret 0x8`.
void NFS_THISCALL ReadInt_732f90(void* self, unsigned* out,
                                 void* quantiser) {
    unsigned code = 0;
    ::nfs::net::BitStreamRecord::Read(self, &code,
        At<int>(quantiser, 0x12c));
    *out = reinterpret_cast<const ::nfs::net::IntQuantizerDescriptor144*>(
        quantiser)->Decode(code);
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00732f90, nfs::world::ReadInt_732f90);
NFS_DIAGNOSTIC_CODE(0x00732f90, nfs::world::ReadInt_732f90);
