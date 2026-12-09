#include "game/net/legacy/bitstreamrecord.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"




// WriteFloat, zWorld.obj.

namespace nfs::world {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x00732EF0, 36 bytes. Writes a quantised float to the stream that
// arrives in ecx: the code of the value within the range of the object
// (0x0078A700, thiscall on the object, `ret 0x4`), in +0x12C bits of the
// object (0x0078A310, thiscall on the stream, `ret 0x8`) -- the width is
// pushed before the first call, which leaves it for the second. The value
// travels as a raw word. thiscall on the stream, `ret 0x8`.
using WriteFloat732ef0CodeFn = int NFS_THISCALL(void* self, unsigned value);

void NFS_THISCALL WriteFloat_732ef0(void* stream, unsigned value,
                                    void* object) {
    const int count = At<int>(object, 0x12c);
    const int code =
        ::nfs::CodeAt<WriteFloat732ef0CodeFn>(0x0078a700u)(object, value);
    ::nfs::net::BitStreamRecord::Write(
        stream, static_cast<unsigned>(code), count);
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00732ef0, nfs::world::WriteFloat_732ef0);
NFS_DIAGNOSTIC_CODE(0x00732ef0, nfs::world::WriteFloat_732ef0);
