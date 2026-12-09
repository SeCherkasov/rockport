#include "game/frontend/storage/owning_list.h"
#include "game/memory/scalar_deleting_storage.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/legacy/beb70_feminlist.h"
#include "game/frontend/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
}  // namespace nfs::frontend



// Destroy, zFEng.obj.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x005BEB70, 73 bytes. FEMinList destructor: the list at +0xC gets its
// vtable 0x008A2C18 and is purged (0x005B3B20, thiscall, bare `ret`),
// then vtable 0x008A2C14 goes to +0x0. The EH frame only unwinds.
// Thiscall, bare `ret`.
void NFS_THISCALL Destroy_5beb70(void* self) {
    auto* const feminlist = static_cast<::nfs::frontend::BEB70_FEMinList*>(self);
    void* const list = static_cast<unsigned char*>(self) + 0xc;
    At<unsigned>(list, 0x0) = NFS_AT(rdata_008A2C14, 0x4);
    ::nfs::frontend::FEOwningList::Clear(
        reinterpret_cast<::nfs::frontend::FEOwningList*>(list));
    feminlist->field_0 = NFS_AT(rdata_008A2C14);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005beb70, nfs::frontend::Destroy_5beb70);
NFS_DIAGNOSTIC_CODE(0x005beb70, nfs::frontend::Destroy_5beb70);
NFS_BIND_CODE(0x005beb50,
            nfs::memory::DeleteOwnedStorage<0x005beb50,
                &nfs::frontend::Destroy_5beb70>);
NFS_DIAGNOSTIC_CODE(0x005beb50,
            nfs::memory::DeleteOwnedStorage<0x005beb50,
                &nfs::frontend::Destroy_5beb70>);
