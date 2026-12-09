#include "game/memory/runtime_memory.h"
#include "game/memory/scalar_deleting_storage.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/legacy/class_008a2c78.h"
#include "game/frontend/original_data/objects.h"



// StepDownVtables, zFEng.obj.

namespace nfs::frontend {
namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}
// 0x00652B10 is a relay onto the block release: it reads its argument out of
// its own first stack word, so the call site is cdecl.

}  // namespace

// 0x005B0630. Step the object down through its three vtables, giving back the
// block at +0x20 on the way past the first and the one at +0xC on the way past
// the second. The first release has no guard of its own -- the relay at
// 0x00652B10 carries it -- and the second one does, so both are written the
// way the original writes them.
void NFS_THISCALL StepDownVtables_5b0630(void* self) {
    auto* const obj = static_cast<::nfs::frontend::Class_008A2C78*>(self);
    void* const first = obj->field_20;
    obj->field_0 = NFS_AT(rdata_008A2C68, 0x10);
    ::nfs::memory::runtime::Release(first);

    void* const second = At<void*>(self, 0xc);
    obj->field_0 = NFS_AT(rdata_008A2C14, 0x18);
    if (second != nullptr) {
        ::nfs::memory::runtime::Release(second);
    }
    obj->field_0 = NFS_AT(rdata_008A2C14);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005b0630, nfs::frontend::StepDownVtables_5b0630);
NFS_DIAGNOSTIC_CODE(0x005b0630, nfs::frontend::StepDownVtables_5b0630);
NFS_BIND_CODE(0x005b0610,
            nfs::memory::DeleteOwnedStorage<0x005b0610,
                &nfs::frontend::StepDownVtables_5b0630>);
NFS_DIAGNOSTIC_CODE(0x005b0610,
            nfs::memory::DeleteOwnedStorage<0x005b0610,
                &nfs::frontend::StepDownVtables_5b0630>);
