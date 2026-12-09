// .data: net.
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

#include "game/net/transport/session_message_names.h"

#define NFS_COPY_DEFINITIONS
#include "game/net/original_data/objects.h"

namespace nfs::copy {

NFS_COPY_CODE(8793460);
NFS_COPY_REF(rdata_00890978);
NFS_COPY_REF(sharedSingleLetterB);
NFS_COPY_REF(singleLetterR);
NFS_COPY_REF(rdata_008B6D24);
NFS_COPY_REF(rdata_008B6F04);
NFS_COPY_REF(rdata_008C276C);
NFS_COPY_REF(rdata_008C6824);
NFS_COPY_REF(rdata_008C6DE4);
NFS_COPY_REF(rdata_008C6DF4);
NFS_COPY_REF(rdata_008C6E04);
NFS_COPY_REF(rdata_008C6E0C);
NFS_COPY_REF(rdata_008C6E24);
NFS_COPY_REF(rdata_008C6E34);
NFS_COPY_REF(rdata_008C6E48);
NFS_COPY_REF(rdata_008C6E54);
NFS_COPY_REF(rdata_008C6E60);
NFS_COPY_REF(rdata_008C6E70);
NFS_COPY_REF(rdata_008C6E78);
NFS_COPY_REF(rdata_008C6E80);
NFS_COPY_REF(rdata_008C7640);
NFS_COPY_REF(rdata_008C8210);
NFS_COPY_REF(rdata_008C8218);

NFS_COPY_DATA(0x00905DC4)
Data_00905DC4 NFS_COPY_NAME(data_00905DC4) = {"NFS-2006", {}};

NFS_COPY_DATA(0x00905DD0)
Data_00905DD0 NFS_COPY_NAME(data_00905DD0) = {"/PC/", {}};

NFS_COPY_DATA(0x00905DD8)
uint32_t NFS_COPY_NAME(data_00905DD8) = 0xffffffffu;

NFS_COPY_DATA(0x00905DDC)
uint32_t NFS_COPY_NAME(data_00905DDC) = 0xffffffffu;

NFS_COPY_DATA(0x00905DE0)
uint32_t NFS_COPY_NAME(data_00905DE0) = 0xbf800000u;

NFS_COPY_DATA(0x00905DE4)
uint32_t NFS_COPY_NAME(data_00905DE4) = 0xffffffffu;

NFS_COPY_DATA(0x00905DFC)
uint32_t NFS_COPY_NAME(data_00905DFC) = 0xffffffffu;

NFS_COPY_DATA(0x00905E10)
uint32_t NFS_COPY_NAME(data_00905E10) = 0x00000001u;

NFS_COPY_DATA(0x00905E14)
uint32_t NFS_COPY_NAME(data_00905E14) = 0x00000001u;

NFS_COPY_DATA(0x00905E18)
Group_00905E18 NFS_COPY_NAME(group_00905E18) = {0x01, {0x01, {0x00, 0x00}, {}}};
NFS_COPY_ALIAS(data_00905E18, group_00905E18, 0);
NFS_COPY_ALIAS(data_00905E19, group_00905E18, 1);

NFS_COPY_DATA(0x0090D2D0)
Data_0090D2D0 NFS_COPY_NAME(data_0090D2D0) = {
    "enonrebdtliftsmissimngolkcolvrsremitnwodcsidvedchsadtespssapyeki\012", {}
};

NFS_COPY_DATA(0x0090D314)
uint32_t NFS_COPY_NAME(data_0090D314) = 0x00000001u;

NFS_COPY_DATA(0x0090D330)
NfsPtr NFS_COPY_NAME(data_0090D330) = rdata_008C6824_ref;

NFS_COPY_DATA(0x0090D358)
uint32_t NFS_COPY_NAME(data_0090D358) = 0x00100000u;

NFS_COPY_DATA(0x0090D35C)
uint32_t NFS_COPY_NAME(data_0090D35C) = 0x02000000u;

NFS_COPY_DATA(0x0090D360)
Data_0090D360 NFS_COPY_NAME(data_0090D360) = {
    0x61646475u, 0x64656c75u, 0x73656e64u, 0x75736572u
};

NFS_COPY_DATA(0x0090D370)
Data_0090D370 NFS_COPY_NAME(data_0090D370) = {
    rdata_008C6E80_ref, rdata_008C6E78_ref, rdata_008C6E70_ref,
    rdata_008C6E60_ref + 0xc, rdata_008C6E60_ref + 0x8, rdata_008B6D24_ref,
    rdata_008C6E60_ref
};

NFS_COPY_DATA(0x0090D38C)
Data_0090D38C NFS_COPY_NAME(data_0090D38C) = {
    {
        rdata_008C276C_ref + 0x8, rdata_008B6F04_ref + 0x8, rdata_00890978_ref,
        sharedSingleLetterB_ref, singleLetterR_ref,
        rdata_008C6E54_ref + 0x8
    },
    {0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u},
    {
        rdata_008C6E54_ref, rdata_008C6E48_ref, rdata_008C6E34_ref,
        rdata_008C6E24_ref, rdata_008C6E0C_ref, rdata_008C6E04_ref,
        rdata_008C6DF4_ref, rdata_008C6DE4_ref, rdata_00890978_ref
    }
};

NFS_COPY_DATA(0x0090D3D8)
uint32_t NFS_COPY_NAME(data_0090D3D8) = 0xffffffffu;

NFS_COPY_DATA(0x0090D3DC)
uint32_t NFS_COPY_NAME(data_0090D3DC) = 0xffffffffu;

NFS_COPY_DATA(0x0090D3E0)
uint32_t NFS_COPY_NAME(data_0090D3E0) = 0xffffffffu;

NFS_COPY_DATA(0x0090D3E4)
uint32_t NFS_COPY_NAME(data_0090D3E4) = 0x20000000u;

NFS_COPY_DATA(0x0090D4CC)
NfsPtr NFS_COPY_NAME(data_0090D4CC) = rdata_008C7640_ref;

NFS_COPY_DATA(0x0090D4D0)
Data_0090D4D0 NFS_COPY_NAME(data_0090D4D0) = {
    0x00000001u, 0x00000002u, 0x00000000u, 0x00000000u
};

NFS_COPY_DATA(0x0090D4E0)
NfsCodePtr NFS_COPY_NAME(data_0090D4E0) = &nfs_code_8793460;

NFS_COPY_DATA(0x0090D4F0)
Data_0090D4F0 NFS_COPY_NAME(data_0090D4F0) = {
    rdata_008C8218_ref, rdata_008C8210_ref
};

}  // namespace nfs::copy

namespace nfs::net {
namespace message_names_detail {
extern const char challenge[] __asm__("rdata_008C67F4");
extern const char decline[] __asm__("rdata_008C67EC");
extern const char block[] __asm__("rdata_008C67E4");
extern const char accept[] __asm__("rdata_008C67DC");
extern const char cancel[] __asm__("rdata_008C67D4");
extern const char busy[] __asm__("rdata_008C67CC");
}  // namespace message_names_detail

NFS_COPY_DATA(0x0090D318)
SessionMessageNameTable sessionMessageNameTable = {
    message_names_detail::challenge, message_names_detail::decline,
    message_names_detail::block, message_names_detail::accept,
    message_names_detail::cancel, message_names_detail::busy
};

// Direct slot readers and diagnostics retain the original pointer-cell identities.
NFS_COPY_ALIAS(data_0090D318, session_message_names, 0x00);
NFS_COPY_ALIAS(data_0090D31C, session_message_names, 0x04);
NFS_COPY_ALIAS(data_0090D320, session_message_names, 0x08);
NFS_COPY_ALIAS(data_0090D324, session_message_names, 0x0c);
NFS_COPY_ALIAS(data_0090D328, session_message_names, 0x10);
NFS_COPY_ALIAS(data_0090D32C, session_message_names, 0x14);

}  // namespace nfs::net
