#include "core/hash.h"
#include "core/original_data/location.h"
#include "game/frontend/original_data/objects.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/widgets/feobject.h"
#include "game/attrib/instances/attrib.h"
#include "game/attrib/database/chunk.h"

// CloneAndStamp, zFEng.obj.

namespace nfs::shape37 {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

// ---------------------------------------------------------------------------
// Shape 2.
// ---------------------------------------------------------------------------

// 0x007C66D0, the C runtime's allocation behind the relay at 0x00652AC0.
using OperatorNewFn = void*(unsigned size);
constexpr unsigned kOperatorNew = 0x007c66d0u;

// Where a vtable pointer goes.
constexpr unsigned kVtableAt = 0x00u;

}  // namespace

// ---------------------------------------------------------------------------
// Shape 2: the virtual clone, in its three variants.
// ---------------------------------------------------------------------------

// Take a block, construct over it, and stamp one vtable in.
template <unsigned Size, auto Vtable>
void* NFS_THISCALL CloneAndStamp(void* self, void* extra) {
    void* const copy = CodeAt<OperatorNewFn>(kOperatorNew)(Size);
    if (copy == nullptr) {
        return nullptr;
    }
    static_cast<::nfs::frontend::FEObject*>(copy)->CopyInitialize(
        self, reinterpret_cast<unsigned>(extra));
    At<unsigned>(copy, kVtableAt) = Vtable.Address();
    return copy;
}

}  // namespace nfs::shape37

NFS_BIND_CODE(0x005c3550, nfs::shape37::CloneAndStamp<0x5cu, NFS_COPY_LOCATION(rdata_008A2DEC, 0x18)>);
NFS_DIAGNOSTIC_CODE(0x005c3550, nfs::shape37::CloneAndStamp<0x5cu, NFS_COPY_LOCATION(rdata_008A2DEC, 0x18)>);
NFS_BIND_CODE(0x005c3ca0, nfs::shape37::CloneAndStamp<0x5cu, NFS_COPY_LOCATION(rdata_008A2DEC, 0x20)>);
NFS_DIAGNOSTIC_CODE(0x005c3ca0, nfs::shape37::CloneAndStamp<0x5cu, NFS_COPY_LOCATION(rdata_008A2DEC, 0x20)>);
