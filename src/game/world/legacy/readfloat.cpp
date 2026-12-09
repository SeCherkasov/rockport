#include "game/net/legacy/bitstreamrecord.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"



// ReadFloat, zWorld.obj.

namespace nfs::world {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x00732F20, 54 bytes. Reads the number of bits the quantiser gives at
// +0x12C (0x0078A3A0, thiscall on this, `ret 0x8`, into a zeroed word),
// maps the code to a float through the quantiser (0x0078A750, thiscall,
// `ret 0x4`, st(0) answer) and stores it rounded through the first
// argument. thiscall, `ret 0x8`.
using Read732f20FloatFn = long double NFS_THISCALL(void* quantiser,
                                                   unsigned code);

void NFS_THISCALL ReadFloat_732f20(void* self, float* out,
                                   void* quantiser) {
    unsigned code = 0;
    ::nfs::net::BitStreamRecord::Read(self, &code,
        At<int>(quantiser, 0x12c));
    *out = ::nfs::CodeAt<Read732f20FloatFn>(0x0078a750u)(quantiser, code);
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00732f20, nfs::world::ReadFloat_732f20);
NFS_DIAGNOSTIC_CODE(0x00732f20, nfs::world::ReadFloat_732f20);
