// .data: init.
//
// The original's .data, one definition per object of the `make
// globals` map, at the place the linker gives it: every object is in its
// own subsection `.odata$0x<address>`, which cmake/win32_layout.ld
// concatenates sorted by name, that is by the original's address, each
// aligned to four as the original laid them out. The symbol is the
// object's label: `nfs_data_N` resolves to it (tools/nfsre/datanames.py),
// and `make datasrc` compares the built executable with the original image
// object by object, a pointer by what it points at. `field_XX` has a type
// the original's own reads prove (tools/nfsre/datatypes.py); `unk_XX` is a
// word or byte nothing proves a type for. Only the self-boot executable
// builds this file: the ASI module reads the same bytes inside speed.exe.

#define NFS_COPY_DEFINITIONS
#include "game/init/build_identity_storage.h"
#include "game/init/loader_storage.h"
#include "game/init/original_data/objects.h"

namespace nfs::init {

NFS_COPY_DATA(0x008F8334)
constinit world::RegionLoader NFS_COPY_NAME(initRegionLoader) = {
    {}, 0x9b35fe3au, nullptr, nullptr, nullptr, nullptr,
};
NFS_COPY_ALIAS(data_008F8334, initRegionLoader, 0);

NFS_COPY_DATA(0x008F834C)
constinit TrackLoaderStorage NFS_COPY_NAME(initTrackLoaderStorage) = {
    {0u, 0x6c0f87bfu}, {}, {0x3e99999au, 0u},
};
NFS_COPY_ALIAS(data_008F834C, initTrackLoaderStorage, 0);

}  // namespace nfs::init

namespace nfs::copy {

NFS_COPY_REF(rdata_008A927C);
NFS_COPY_REF(rdata_00890978);

NFS_COPY_DATA(0x008F8694)
constinit BuildIdentityRecord NFS_COPY_NAME(buildIdentityRecord) = {0x0002f5dau, {rdata_008A927C_ref, rdata_00890978_ref, rdata_00890978_ref}};
NFS_COPY_ALIAS(data_008F8694, buildIdentityRecord, 0);

NFS_COPY_DATA(0x008F7EF0)
uint32_t NFS_COPY_NAME(data_008F7EF0) = 0x0000c350u;

NFS_COPY_DATA(0x008F7EF4)
uint32_t NFS_COPY_NAME(data_008F7EF4) = 0x00000001u;

using BuildIdentityFlagBytes = uint8_t[4];

NFS_COPY_DATA(0x008F8718)
BuildIdentityFlagBytes NFS_COPY_NAME(data_008F8718) = {1};

NFS_COPY_DATA(0x00905D50)
Data_00905D50 NFS_COPY_NAME(data_00905D50) = {
    0x01, {0x00, 0x00, 0x00}, 0x00000000u
};

NFS_COPY_DATA(0x00905E00)
Data_00905E00 NFS_COPY_NAME(data_00905E00) = {
    0x00000001u, {0x00800000u, 0x7e800000u, 0x3c000000u}
};

NFS_COPY_DATA(0x0090D9D4)
float NFS_COPY_NAME(data_0090D9D4) = 0.0f;

NFS_COPY_DATA(0x0090D9D8)
Data_0090D9D8 NFS_COPY_NAME(data_0090D9D8) = {0x00, {}};

NFS_COPY_DATA(0x00905DF8)
uint32_t NFS_COPY_NAME(data_00905DF8) = 0x00000e4au;

}  // namespace nfs::copy
