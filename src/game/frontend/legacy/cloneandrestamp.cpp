#include "core/hash.h"
#include "core/original_data/location.h"
#include "game/frontend/original_data/objects.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/widgets/feobject.h"
#include "game/attrib/instances/attrib.h"
#include "game/attrib/database/chunk.h"

// CloneAndRestamp, zFEng.obj.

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

// The one member the middle class of the hierarchy copies for itself.
constexpr unsigned kMemberAt = 0x5cu;

// Where a vtable pointer goes.
constexpr unsigned kVtableAt = 0x00u;

}  // namespace

// The same again, with the derived class's vtable put in over the middle
// class's once that class's member has been copied.
template <unsigned Size, auto FirstVtable, auto SecondVtable>
void* NFS_THISCALL CloneAndRestamp(void* self, void* extra) {
    void* const copy = CodeAt<OperatorNewFn>(kOperatorNew)(Size);
    if (copy == nullptr) {
        return nullptr;
    }
    static_cast<::nfs::frontend::FEObject*>(copy)->CopyInitialize(
        self, reinterpret_cast<unsigned>(extra));
    At<unsigned>(copy, kVtableAt) = FirstVtable.Address();
    At<unsigned>(copy, kMemberAt) = At<unsigned>(self, kMemberAt);
    At<unsigned>(copy, kVtableAt) = SecondVtable.Address();
    return copy;
}

}  // namespace nfs::shape37

NFS_BIND_CODE(0x005c4590,
            nfs::shape37::CloneAndRestamp<0x60u, NFS_COPY_LOCATION(rdata_008A2DEC, 0x48), NFS_COPY_LOCATION(rdata_008A2DEC, 0x58)>);
NFS_DIAGNOSTIC_CODE(0x005c4590,
            nfs::shape37::CloneAndRestamp<0x60u, NFS_COPY_LOCATION(rdata_008A2DEC, 0x48), NFS_COPY_LOCATION(rdata_008A2DEC, 0x58)>);
NFS_BIND_CODE(0x005c4600,
            nfs::shape37::CloneAndRestamp<0x60u, NFS_COPY_LOCATION(rdata_008A2DEC, 0x48), NFS_COPY_LOCATION(rdata_008A2DEC, 0x60)>);
NFS_DIAGNOSTIC_CODE(0x005c4600,
            nfs::shape37::CloneAndRestamp<0x60u, NFS_COPY_LOCATION(rdata_008A2DEC, 0x48), NFS_COPY_LOCATION(rdata_008A2DEC, 0x60)>);
