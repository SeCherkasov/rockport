#include "game/frontend/widgets/icon_panel_item.h"
#include "core/hook.h"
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

NFS_BIND_CODE(0x0051acc0, nfs::frontend::ConstructFlagged<NFS_COPY_LOCATION(rdata_0089B890, 0x964)>);
NFS_DIAGNOSTIC_CODE(0x0051acc0, nfs::frontend::ConstructFlagged<NFS_COPY_LOCATION(rdata_0089B890, 0x964)>);
NFS_BIND_CODE(0x0051fee0, nfs::frontend::ConstructFlagged<NFS_COPY_LOCATION(rdata_0089C428)>);
NFS_DIAGNOSTIC_CODE(0x0051fee0, nfs::frontend::ConstructFlagged<NFS_COPY_LOCATION(rdata_0089C428)>);
NFS_BIND_CODE(0x00520010, nfs::frontend::ConstructFlagged<NFS_COPY_LOCATION(rdata_0089C428, 0x20)>);
NFS_DIAGNOSTIC_CODE(0x00520010, nfs::frontend::ConstructFlagged<NFS_COPY_LOCATION(rdata_0089C428, 0x20)>);
NFS_BIND_CODE(0x00520070, nfs::frontend::ConstructFlagged<NFS_COPY_LOCATION(rdata_0089C428, 0x30)>);
NFS_DIAGNOSTIC_CODE(0x00520070, nfs::frontend::ConstructFlagged<NFS_COPY_LOCATION(rdata_0089C428, 0x30)>);
NFS_BIND_CODE(0x005200a0, nfs::frontend::ConstructFlagged<NFS_COPY_LOCATION(rdata_0089C428, 0x38)>);
NFS_DIAGNOSTIC_CODE(0x005200a0, nfs::frontend::ConstructFlagged<NFS_COPY_LOCATION(rdata_0089C428, 0x38)>);
NFS_BIND_CODE(0x00521d10, nfs::frontend::ConstructFlagged<NFS_COPY_LOCATION(rdata_0089C9EC, 0xc)>);
NFS_DIAGNOSTIC_CODE(0x00521d10, nfs::frontend::ConstructFlagged<NFS_COPY_LOCATION(rdata_0089C9EC, 0xc)>);
NFS_BIND_CODE(0x00521d80, nfs::frontend::ConstructFlagged<NFS_COPY_LOCATION(rdata_0089C9EC, 0x14)>);
NFS_DIAGNOSTIC_CODE(0x00521d80, nfs::frontend::ConstructFlagged<NFS_COPY_LOCATION(rdata_0089C9EC, 0x14)>);
NFS_BIND_CODE(0x00521df0, nfs::frontend::ConstructFlagged<NFS_COPY_LOCATION(rdata_0089C9EC, 0x1c)>);
NFS_DIAGNOSTIC_CODE(0x00521df0, nfs::frontend::ConstructFlagged<NFS_COPY_LOCATION(rdata_0089C9EC, 0x1c)>);
NFS_BIND_CODE(0x00526200, nfs::frontend::ConstructFlagged<NFS_COPY_LOCATION(rdata_0089CC78)>);
NFS_DIAGNOSTIC_CODE(0x00526200, nfs::frontend::ConstructFlagged<NFS_COPY_LOCATION(rdata_0089CC78)>);
NFS_BIND_CODE(0x00526230, nfs::frontend::ConstructFlagged<NFS_COPY_LOCATION(rdata_0089CC78, 0x8)>);
NFS_DIAGNOSTIC_CODE(0x00526230, nfs::frontend::ConstructFlagged<NFS_COPY_LOCATION(rdata_0089CC78, 0x8)>);
