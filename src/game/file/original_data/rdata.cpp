// .rdata: file.
//
// The original's .rdata, one definition per object of the `make
// globals` map, at the place the linker gives it: every object is in its
// own subsection `.ordata$0x<address>`, which cmake/win32_layout.ld
// concatenates sorted by name, that is by the original's address, each
// aligned to four as the original laid them out. The symbol is the
// object's label: `nfs_data_N` resolves to it (tools/nfsre/datanames.py),
// and `make datasrc` compares the built executable with the original image
// object by object, a pointer by what it points at. `field_XX` has a type
// the original's own reads prove (tools/nfsre/datatypes.py); `unk_XX` is a
// word or byte nothing proves a type for. Only the self-boot executable
// builds this file: the ASI module reads the same bytes inside speed.exe.

#define NFS_COPY_DEFINITIONS
#include "game/file/original_data/objects.h"
#include "game/file/filesystem/file_driver.h"
#include "core/original_data/shared/objects.h"

namespace nfs::file {

using BigFileHeaderFormat = char[20];
NFS_COPY_RDATA(0x008C220C)
const BigFileHeaderFormat NFS_COPY_NAME(bigFileHeaderFormat) = "BigFile Header (%s)";
NFS_COPY_ALIAS(rdata_008C220C, bigFileHeaderFormat, 0);

}  // namespace nfs::file

namespace nfs::copy {

NFS_COPY_CODE(6598640);
NFS_COPY_CODE(6598656);
NFS_COPY_CODE(6607296);
NFS_COPY_CODE(6607312);
NFS_COPY_CODE(6607360);
NFS_COPY_CODE(6607424);
NFS_COPY_CODE(6607488);
NFS_COPY_CODE(6607696);
NFS_COPY_CODE(6607712);
NFS_COPY_CODE(6607760);
NFS_COPY_CODE(6607776);
NFS_COPY_CODE(6625728);
NFS_COPY_CODE(6663280);
NFS_COPY_CODE(6663328);
NFS_COPY_CODE(6663504);
NFS_COPY_CODE(6668288);

NFS_COPY_RDATA(0x008938A0)
const Rdata_008938A0 NFS_COPY_NAME(rdata_008938A0) = {"NISMemory", {}};

NFS_COPY_RDATA(0x00896C64)
const Rdata_00896C64 NFS_COPY_NAME(rdata_00896C64) =
    "sound\\NISRevData\\%s.bin";

NFS_COPY_RDATA(0x00899C58)
const float NFS_COPY_NAME(rdata_00899C58) = 2.78f;

NFS_COPY_RDATA(0x00899C5C)
const float NFS_COPY_NAME(rdata_00899C5C) = 8.0f;

NFS_COPY_RDATA(0x00899DF0)
const Rdata_00899DF0 NFS_COPY_NAME(rdata_00899DF0) = {" - Compressed", {}};

NFS_COPY_RDATA(0x00899E00)
const Rdata_00899E00 NFS_COPY_NAME(rdata_00899E00) = {"%s: StrmHdrRes", {}};

NFS_COPY_RDATA(0x00899E18)
const Rdata_00899E18 NFS_COPY_NAME(rdata_00899E18) = "%s: StrmHdrChks";

NFS_COPY_RDATA(0x00899E28)
const Rdata_00899E28 NFS_COPY_NAME(rdata_00899E28) = {
    "DEFAULT",
    {
        0x00000008u, 0x00000000u, 0x40490fdbu, 0x40c90fdbu, 0x3e22f983u,
        0x358637bdu, 0x40490fdbu, 0x43000000u, 0x41700000u, 0x3f800000u,
        0x3f900000u, 0x3f800000u, 0x3f800000u
    }
};

NFS_COPY_RDATA(0x0089B39C)
const Rdata_0089B39C NFS_COPY_NAME(rdata_0089B39C) = {"%sMOVIES\\%s%s%s%s", {}};

NFS_COPY_RDATA(0x0089B3B0)
const Rdata_0089B3B0 NFS_COPY_NAME(rdata_0089B3B0) = {".vp6", {}, 0x0073255fu};

NFS_COPY_RDATA(0x0089B3BC)
const Rdata_0089B3BC NFS_COPY_NAME(rdata_0089B3BC) = {"_pal", {}};

NFS_COPY_RDATA(0x0089B3C4)
const Rdata_0089B3C4 NFS_COPY_NAME(rdata_0089B3C4) = {"_ntsc", {}};

NFS_COPY_RDATA(0x0089B6B0)
const Rdata_0089B6B0 NFS_COPY_NAME(rdata_0089B6B0) = {".loc", {}};

NFS_COPY_RDATA(0x0089B6B8)
const Rdata_0089B6B8 NFS_COPY_NAME(rdata_0089B6B8) = "ENGLISH.loc";

NFS_COPY_RDATA(0x0089B6C4)
const Rdata_0089B6C4 NFS_COPY_NAME(rdata_0089B6C4) = {
    "memcard/LOCALE_", 0x00000000u
};

NFS_COPY_RDATA(0x008A0704)
const Rdata_008A0704 NFS_COPY_NAME(rdata_008A0704) = {"Client%d", {}};

NFS_COPY_RDATA(0x008A0710)
const Rdata_008A0710 NFS_COPY_NAME(rdata_008A0710) = "TheHost";

NFS_COPY_RDATA(0x008A85D8)
const Rdata_008A85D8 NFS_COPY_NAME(rdata_008A85D8) = "JOYLOG_CHANNEL_NONE";

NFS_COPY_RDATA(0x008A85EC)
const Rdata_008A85EC NFS_COPY_NAME(rdata_008A85EC) = "BCHUNK_NULL";

NFS_COPY_RDATA(0x008A8920)
const Rdata_008A8920 NFS_COPY_NAME(rdata_008A8920) = {"gFastMem", {}};

NFS_COPY_RDATA(0x008A89C8)
const Rdata_008A89C8 NFS_COPY_NAME(rdata_008A89C8) = {"XENON", {}};

NFS_COPY_RDATA(0x008A8A24)
const Rdata_008A8A24 NFS_COPY_NAME(rdata_008A8A24) = {
    &nfs_code_6663280, &nfs_code_6607360, &nfs_code_6607424, &nfs_code_6663328,
    &nfs_code_6663504, &nfs_code_6607488, &nfs_code_6607696, &nfs_code_6607712,
    &nfs_code_6607760, &nfs_code_6607776, &nfs_code_6607296, &nfs_code_6607312,
    &nfs_code_6598640, &nfs_code_6598656
};

NFS_COPY_RDATA(0x008A8A5C)
const Rdata_008A8A5C NFS_COPY_NAME(rdata_008A8A5C) = {"discu:", {}};

NFS_COPY_RDATA(0x008A8A64)
const Rdata_008A8A64 NFS_COPY_NAME(rdata_008A8A64) = {
    "OpenDisculatorFileSlotPool", {}
};

NFS_COPY_RDATA(0x008A8A80)
const Rdata_008A8A80 NFS_COPY_NAME(rdata_008A8A80) = {
    "bFile System", {}, {&nfs_code_6668288, &nfs_code_6625728}
};

NFS_COPY_RDATA(0x008A8C38)
const Rdata_008A8C38 NFS_COPY_NAME(rdata_008A8C38) = {
    "Uncategorized Allocations,,%s,%d\015\012", {}
};

NFS_COPY_RDATA(0x008A8C5C)
const Rdata_008A8C5C NFS_COPY_NAME(rdata_008A8C5C) = {
    "Uncategorized Allocations", {}
};

NFS_COPY_RDATA(0x008A8C78)
const Rdata_008A8C78 NFS_COPY_NAME(rdata_008A8C78) = {
    "%s,%s,%s,%d\015\012", {}
};

NFS_COPY_RDATA(0x008A8C88)
const Rdata_008A8C88 NFS_COPY_NAME(rdata_008A8C88) = {
    "Track Streaming Buffer", {}
};

NFS_COPY_RDATA(0x008A8CA0)
const Rdata_008A8CA0 NFS_COPY_NAME(rdata_008A8CA0) = "Allocations";

NFS_COPY_RDATA(0x008A8CAC)
const Rdata_008A8CAC NFS_COPY_NAME(rdata_008A8CAC) = {"HEADING:", {}};

NFS_COPY_RDATA(0x008A8CB8)
const Rdata_008A8CB8 NFS_COPY_NAME(rdata_008A8CB8) = "IGNORE:";

NFS_COPY_RDATA(0x008A8CC0)
const Rdata_008A8CC0 NFS_COPY_NAME(rdata_008A8CC0) = "Unnamed Allocations";

NFS_COPY_RDATA(0x008A8CD4)
const Rdata_008A8CD4 NFS_COPY_NAME(rdata_008A8CD4) = {"Misc", {}};

NFS_COPY_RDATA(0x008A8DD8)
const Rdata_008A8DD8 NFS_COPY_NAME(rdata_008A8DD8) = {
    "ENTRY: \"%s\"  %7d   \"%s\"\012", {}
};

NFS_COPY_RDATA(0x008A8EE0)
const Rdata_008A8EE0 NFS_COPY_NAME(rdata_008A8EE0) = {"CARS\\", {}};

NFS_COPY_RDATA(0x008A8EE8)
const Rdata_008A8EE8 NFS_COPY_NAME(rdata_008A8EE8) = {"%s%d.BIN", {}};

NFS_COPY_RDATA(0x008A8F90)
const Rdata_008A8F90 NFS_COPY_NAME(rdata_008A8F90) = {"NFS\\ZZDATA", {}};

NFS_COPY_RDATA(0x008A8F9C)
const Rdata_008A8F9C NFS_COPY_NAME(rdata_008A8F9C) = {"NFS\\ZDIR.BIN", {}};

NFS_COPY_RDATA(0x008A9260)
const uint32_t NFS_COPY_NAME(rdata_008A9260) = 0x00000001u;

NFS_COPY_RDATA(0x008AEBB8)
const Rdata_008AEBB8 NFS_COPY_NAME(rdata_008AEBB8) = "bin.dat";

NFS_COPY_RDATA(0x008AEBC0)
const Rdata_008AEBC0 NFS_COPY_NAME(rdata_008AEBC0) = {"%c:\\", {}};

NFS_COPY_RDATA(0x008AF66C)
const Rdata_008AF66C NFS_COPY_NAME(rdata_008AF66C) = {
    "Please insert Disc 2", {}
};

NFS_COPY_RDATA(0x008AF684)
const Rdata_008AF684 NFS_COPY_NAME(rdata_008AF684) = {
    "Need For Speed Most Wanted", {}
};

NFS_COPY_RDATA(0x008C20AC)
const Rdata_008C20AC NFS_COPY_NAME(rdata_008C20AC) = "File System";

NFS_COPY_RDATA(0x008C20C0)
const Rdata_008C20C0 NFS_COPY_NAME(rdata_008C20C0) = {"C_TMP00_.DAT", {}};

NFS_COPY_RDATA(0x008C20D0)
const Rdata_008C20D0 NFS_COPY_NAME(rdata_008C20D0) = {"cache.dat", {}};

NFS_COPY_RDATA(0x008C20DC)
const Rdata_008C20DC NFS_COPY_NAME(rdata_008C20DC) = "FCache Info";

NFS_COPY_RDATA(0x008C20E8)
const Rdata_008C20E8 NFS_COPY_NAME(rdata_008C20E8) = {
    "d:\\packages\\realcore\\6.24.00\\source\\file\\cmn\\prefetch.cpp", {}
};

NFS_COPY_RDATA(0x008C21D0)
const Rdata_008C21D0 NFS_COPY_NAME(rdata_008C21D0) = {
    "d:\\packages\\realcore\\6.24.00\\source\\file\\cmn\\hlsfile.cpp", {}
};

NFS_COPY_RDATA(0x008C81AC)
const Rdata_008C81AC NFS_COPY_NAME(rdata_008C81AC) = {"ASYNCFILE BUF", {}};

NFS_COPY_RDATA(0x008C81BC)
const Rdata_008C81BC NFS_COPY_NAME(rdata_008C81BC) = {
    "d:\\packages\\realcore\\6.24.00\\source\\file\\cmn\\hlafile.cpp", {}
};

NFS_COPY_RDATA(0x008C81F8)
const Rdata_008C81F8 NFS_COPY_NAME(rdata_008C81F8) = {"ASYNCFILE", {}};

// Queued file allocation label and host-file driver interface.
NFS_COPY_CODE(6598544);
NFS_COPY_CODE(6598560);
NFS_COPY_CODE(6598592);
NFS_COPY_CODE(8322897);
NFS_COPY_CODE(8322929);
NFS_COPY_CODE(8323204);
NFS_COPY_CODE(8323214);
NFS_COPY_CODE(8323245);
NFS_COPY_CODE(8323276);
NFS_COPY_CODE(8323319);
NFS_COPY_CODE(8323339);
NFS_COPY_CODE(8323361);

NFS_COPY_RDATA(0x008C2124)
const Rdata_008C2124 NFS_COPY_NAME(rdata_008C2124) = {
    "Queued File",
    {
        &nfs_code_8322897, &nfs_code_6598544, &nfs_code_6598560,
        &nfs_code_8322929, &nfs_code_8323204, &nfs_code_8323214,
        &nfs_code_8323245, &nfs_code_8323276, &nfs_code_8323319,
        &nfs_code_6598592, &nfs_code_8323339, &nfs_code_8323361,
        &nfs_code_6598640, &nfs_code_6598656
    }
};

NFS_COPY_RDATA(0x00899E10)
const Rdata_00899E10 NFS_COPY_NAME(rdata_00899E10) = {"<null>", {}};

NFS_COPY_CODE(6656624);
NFS_COPY_CODE(8147456);
NFS_COPY_CODE(6598576);
NFS_COPY_CODE(6598608);
NFS_COPY_CODE(6598624);

NFS_COPY_RDATA(0x008A894C)
const NfsCodePtr rdata_008A894C[14] __asm__("rdata_008A894C") = {
    &nfs_code_6656624, &nfs_code_6598544, &nfs_code_6598560, &nfs_code_8147456,
    &nfs_code_8147456, &nfs_code_8147456, &nfs_code_6598576, &nfs_code_8147456,
    &nfs_code_8147456, &nfs_code_6598592, &nfs_code_6598608, &nfs_code_6598624,
    &nfs_code_6598640, &nfs_code_6598656,
};

NFS_COPY_RDATA(0x00899D28)
const char rdata_00899D28[24] __asm__("rdata_00899D28") = "eStreamingPackSlotPool";

NFS_COPY_RDATA(0x00899D40)
const Rdata_00899D40 NFS_COPY_NAME(rdata_00899D40) = {"LanguageMemoryPool", {}};

NFS_COPY_CODE(8310732);
NFS_COPY_CODE(8311969);

NFS_COPY_RDATA(0x008C1FA4)
const NfsCodePtr rdata_008C1FA4[4] __asm__("rdata_008C1FA4") = {
    &nfs_code_8310732,
    &nfs_code_8147456,
    &nfs_code_8147456,
    &nfs_code_8311969,
};

NFS_COPY_CODE(8316485);
NFS_COPY_CODE(8315626);
NFS_COPY_CODE(8315629);
NFS_COPY_CODE(8315641);

NFS_COPY_RDATA(0x008C1FB4)
const NfsCodePtr rdata_008C1FB4[14] __asm__("rdata_008C1FB4") = {
    &nfs_code_8316485,
    &nfs_code_6598544,
    &nfs_code_6598560,
    reinterpret_cast<NfsCodePtr>(&::nfs::file::FileDriver::RefuseOpen),
    &nfs_code_8315626,
    &nfs_code_8315629,
    &nfs_code_6598576,
    reinterpret_cast<NfsCodePtr>(&::nfs::file::FileDriver::ZeroSeek),
    &nfs_code_8315641,
    &nfs_code_6598592,
    &nfs_code_6598608,
    &nfs_code_6598624,
    &nfs_code_6598640,
    &nfs_code_6598656,
};

NFS_COPY_RDATA(0x008A17C8)
const Rdata_008A17C8 NFS_COPY_NAME(gameDataProbeMarkerName) = {"foobar", {}};
NFS_COPY_ALIAS(rdata_008A17C8, gameDataProbeMarkerName, 0);

}  // namespace nfs::copy
