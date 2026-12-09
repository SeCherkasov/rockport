#include "game/frontend/input/input_event_table.h"

#include "core/original_data/copy.h"

namespace nfs::copy {
NFS_COPY_REF(rdata_0089AD5C);
NFS_COPY_REF(rdata_0089AD50);
NFS_COPY_REF(rdata_0089AD44);
NFS_COPY_REF(rdata_0089AD38);
NFS_COPY_REF(rdata_0089AD28);
NFS_COPY_REF(rdata_0089AD1C);
NFS_COPY_REF(rdata_0089AD10);
NFS_COPY_REF(rdata_0089AD00);
NFS_COPY_REF(rdata_0089ACF0);
NFS_COPY_REF(rdata_0089ACE0);
NFS_COPY_REF(rdata_0089ACD0);
NFS_COPY_REF(rdata_0089ACC0);
NFS_COPY_REF(rdata_0089ACB0);
NFS_COPY_REF(rdata_0089AC9C);
NFS_COPY_REF(rdata_0089AC88);
}  // namespace nfs::copy

namespace nfs::frontend {

constinit FrontendInputEventTable frontendInputEventTable = {
    {0x19u, 0x01u, copy::rdata_0089AD5C_ref, {}},
    {0x1au, 0x02u, copy::rdata_0089AD50_ref, {}},
    {0x1bu, 0x04u, copy::rdata_0089AD44_ref, {}},
    {0x1cu, 0x08u, copy::rdata_0089AD38_ref, {}},
    {0x21u, 0x10u, copy::rdata_0089AD28_ref, {}},
    {0x22u, 0x20u, copy::rdata_0089AD1C_ref, {}},
    {0x23u, 0x20u, copy::rdata_0089AD1C_ref, {}},
    {0x24u, 0x40u, copy::rdata_0089AD10_ref, {}},
    {0x25u, 0x200u, copy::rdata_0089AD00_ref, {}},
    {0x26u, 0x400u, copy::rdata_0089ACF0_ref, {}},
    {0x27u, 0x800u, copy::rdata_0089ACE0_ref, {}},
    {0x28u, 0x1000u, copy::rdata_0089ACD0_ref, {}},
    {0x29u, 0x2000u, copy::rdata_0089ACC0_ref, {}},
    {0x2au, 0x4000u, copy::rdata_0089ACB0_ref, {}},
    {0x2bu, 0x80u, copy::rdata_0089AC9C_ref, {}},
    {0x2cu, 0x100u, copy::rdata_0089AC88_ref, {}}
};

}  // namespace nfs::frontend
