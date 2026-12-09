#include "core/original_data/shared/online_mixed_operands.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original_data/location.h"
#include "core/original_data/shared/objects.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::leaf {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// mov eax,ecx / mov [eax],V / mov [eax+Off],arg / ret 4
template <auto Vtable, unsigned Off>
void* NFS_THISCALL InitVtableAnd(void* self, unsigned value) {
    At<unsigned>(self, 0) = Vtable.Address();
    At<unsigned>(self, Off) = value;
    return self;
}

}  // namespace nfs::leaf

NFS_BIND_CODE(0x00514c10, nfs::leaf::InitVtableAnd<NFS_COPY_LOCATION(loadedObjectVisitorTable), 0x4u>);
NFS_DIAGNOSTIC_CODE(0x00514c10, nfs::leaf::InitVtableAnd<NFS_COPY_LOCATION(loadedObjectVisitorTable), 0x4u>);
NFS_BIND_CODE(0x00523150, nfs::leaf::InitVtableAnd<NFS_COPY_LOCATION(rdata_0089CAA0, 0x38), 0xcu>);
NFS_DIAGNOSTIC_CODE(0x00523150, nfs::leaf::InitVtableAnd<NFS_COPY_LOCATION(rdata_0089CAA0, 0x38), 0xcu>);
NFS_BIND_CODE(0x005247d0, nfs::leaf::InitVtableAnd<NFS_COPY_LOCATION(rdata_0089CBF0, 0x18), 0x4u>);
NFS_DIAGNOSTIC_CODE(0x005247d0, nfs::leaf::InitVtableAnd<NFS_COPY_LOCATION(rdata_0089CBF0, 0x18), 0x4u>);
