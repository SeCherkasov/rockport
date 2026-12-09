#include "game/frontend/widgets/icon_panel_item.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/location.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::frontend {


template <auto Vtable>
void* NFS_THISCALL ConstructFlagged(void* self, unsigned first,
                                    unsigned second, unsigned third) {
    static_cast<::nfs::frontend::IconPanelItem*>(self)->Initialize(first, reinterpret_cast<void*>(second),
                    reinterpret_cast<void*>(third));
    *static_cast<unsigned*>(self) = Vtable.Address();
    *(static_cast<unsigned char*>(self) + 0x45) = 1;
    return self;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00526260, nfs::frontend::ConstructFlagged<NFS_COPY_LOCATION(rdata_0089CC78, 0x10)>);
NFS_DIAGNOSTIC_CODE(0x00526260, nfs::frontend::ConstructFlagged<NFS_COPY_LOCATION(rdata_0089CC78, 0x10)>);
NFS_BIND_CODE(0x00526290, nfs::frontend::ConstructFlagged<NFS_COPY_LOCATION(rdata_0089CC78, 0x18)>);
NFS_DIAGNOSTIC_CODE(0x00526290, nfs::frontend::ConstructFlagged<NFS_COPY_LOCATION(rdata_0089CC78, 0x18)>);
