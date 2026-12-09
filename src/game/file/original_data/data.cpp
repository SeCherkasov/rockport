// .data: file.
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
#include "game/file/archives/chunk_clear_gate.h"
#include "game/file/original_data/objects.h"

namespace nfs::copy {

NFS_COPY_REF(rdata_008C03C6);
NFS_COPY_REF(rdata_008C20C0);
NFS_COPY_REF(rdata_008C20D0);

NFS_COPY_DATA(0x008EC310)
Data_008EC310 NFS_COPY_NAME(data_008EC310) = {0x00004e20u, 0x00000000u};

// Car loading temporarily overrides the priority inherited by new stream requests.
NFS_COPY_DATA(0x008F815C)
constinit uint32_t NFS_COPY_NAME(defaultStreamingPriority) = 5u;
NFS_COPY_ALIAS(data_008F815C, defaultStreamingPriority, 0);

NFS_COPY_DATA(0x008F8160)
Data_008F8160 NFS_COPY_NAME(data_008F8160) = {0x01, {0x00, 0x00, 0x00}};

NFS_COPY_DATA(0x008F8164)
uint32_t NFS_COPY_NAME(data_008F8164) = 0x00000001u;

NFS_COPY_DATA(0x008F8168)
uint32_t NFS_COPY_NAME(data_008F8168) = 0x00000001u;

NFS_COPY_DATA(0x008F945C)
Data_008F945C NFS_COPY_NAME(data_008F945C) = {0x41, {0x00, 0x00, 0x00}};

NFS_COPY_DATA(0x009018BC)
uint32_t NFS_COPY_NAME(data_009018BC) = 0x00000001u;

NFS_COPY_DATA(0x00905D58)
Data_00905D58 NFS_COPY_NAME(data_00905D58) = {"online.cfg", {}};

// The settings packet ends before this DWORD.
NFS_COPY_DATA(0x00907728)
static uint32_t fileSettingsSuffix = 0x00000002u;

NFS_COPY_DATA(0x0090772C)
Data_0090772C NFS_COPY_NAME(data_0090772C) = {0x00000080u, 0x00000000u};

NFS_COPY_DATA(0x00907734)
NfsPtr NFS_COPY_NAME(data_00907734) = rdata_008C20D0_ref;

NFS_COPY_DATA(0x00907738)
Data_00907738 NFS_COPY_NAME(data_00907738) = {rdata_008C20C0_ref, {}};

// The neighboring copy callback belongs to Memory. This table contains only
// DirectInput effect GUID pointers.
using DirectInputEffectGuids = NfsPtr[12];
NFS_COPY_DATA(0x00907FB0)
DirectInputEffectGuids NFS_COPY_NAME(data_00907FB0) = {
    rdata_008C03C6_ref + 0xc6, rdata_008C03C6_ref + 0xb6,
    rdata_008C03C6_ref + 0x16, rdata_008C03C6_ref + 0xa6,
    rdata_008C03C6_ref + 0x96, rdata_008C03C6_ref + 0x86,
    rdata_008C03C6_ref + 0x76, rdata_008C03C6_ref + 0x66,
    rdata_008C03C6_ref + 0x56, rdata_008C03C6_ref + 0x46,
    rdata_008C03C6_ref + 0x36, rdata_008C03C6_ref + 0x26
};

}  // namespace nfs::copy

namespace nfs::file {

NFS_COPY_DATA(0x008F7DD4)
constinit std::uint32_t NFS_COPY_NAME(chunkClearMask) = 1u;
NFS_COPY_ALIAS(data_008F7DD4, chunkClearMask, 0);

}  // namespace nfs::file
