// .rdata: memory.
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
#include "game/memory/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::copy {

NFS_COPY_CODE(4590480);
NFS_COPY_CODE(4590496);
NFS_COPY_CODE(4603232);
NFS_COPY_CODE(4610048);
NFS_COPY_CODE(4612496);

NFS_COPY_RDATA(0x00894284)
const Rdata_00894284 NFS_COPY_NAME(rdata_00894284) = {
    "[%*.*f,%*.*f,%*.*f,%*.*f]", {}
};

NFS_COPY_RDATA(0x008942A0)
const Rdata_008942A0 NFS_COPY_NAME(rdata_008942A0) = "[%*.*f,%*.*f,%*.*f]";

NFS_COPY_RDATA(0x008942B4)
const Rdata_008942B4 NFS_COPY_NAME(rdata_008942B4) = {"[%*.*f,%*.*f]", {}};

NFS_COPY_RDATA(0x008942C8)
const NfsDouble NFS_COPY_NAME(rdata_008942C8) = 5.0;

NFS_COPY_RDATA(0x008942D0)
const NfsDouble NFS_COPY_NAME(rdata_008942D0) = 10.0;

NFS_COPY_RDATA(0x008942F0)
const Rdata_008942F0 NFS_COPY_NAME(rdata_008942F0) = {
    &nfs_code_4612496, &nfs_code_4610048, &nfs_code_4590480, &nfs_code_4590496,
    &nfs_code_4603232
};

NFS_COPY_RDATA(0x00894308)
const Rdata_00894308 NFS_COPY_NAME(rdata_00894308) = {
    "    %5d        0x%08x %7d   %s", {}
};

NFS_COPY_RDATA(0x00894328)
const Rdata_00894328 NFS_COPY_NAME(rdata_00894328) = {
    "     *************** FREE    %6d **************\012", {}
};

NFS_COPY_RDATA(0x0089435C)
const Rdata_0089435C NFS_COPY_NAME(rdata_0089435C) = {
    "=========================================================\012", {}
};

NFS_COPY_RDATA(0x00894398)
const Rdata_00894398 NFS_COPY_NAME(rdata_00894398) = {
    "AllocationNumber Address      Size    Debug Text (& Line)\012", {}
};

NFS_COPY_RDATA(0x008943D4)
const Rdata_008943D4 NFS_COPY_NAME(rdata_008943D4) = {
    "\012MemoryPool: \"%s\"\012", {}
};

NFS_COPY_RDATA(0x00894468)
const Rdata_00894468 NFS_COPY_NAME(rdata_00894468) = {"Main Pool", {}};

NFS_COPY_RDATA(0x008944C8)
const Rdata_008944C8 NFS_COPY_NAME(rdata_008944C8) =
    "ERROR:  Out of memory in pool %s allocating %s (size = %d).  Largest possible = %d  Total = %d\012";

NFS_COPY_RDATA(0x00894558)
const Rdata_00894558 NFS_COPY_NAME(rdata_00894558) = "Persistent Pool";

NFS_COPY_RDATA(0x00894568)
const Rdata_00894568 NFS_COPY_NAME(rdata_00894568) = {
    "bPNode SlotPool", {0x40490fdbu, 0x40c90fdbu, 0x3e22f983u}
};

NFS_COPY_RDATA(0x008A3534)
const Rdata_008A3534 NFS_COPY_NAME(rdata_008A3534) = {
    "Out of Fastmem memory\012", {}
};

NFS_COPY_RDATA(0x008A8A04)
const Rdata_008A8A04 NFS_COPY_NAME(rdata_008A8A04) = {"%d %s(%d)", {}};

NFS_COPY_CODE(4604704);
NFS_COPY_CODE(4597328);
NFS_COPY_CODE(4597360);
NFS_COPY_CODE(4597216);
NFS_COPY_CODE(4604736);
NFS_COPY_CODE(4597728);
NFS_COPY_CODE(4575872);

using ItemOwnerLifetimeDispatchTables = Rdata_00894264;
NFS_COPY_RDATA(0x00894264)
const ItemOwnerLifetimeDispatchTables NFS_COPY_NAME(itemOwnerLifetimeDispatchTables) = {
    &nfs_code_4604704, &nfs_code_4597328, &nfs_code_4597360, &nfs_code_4597216,
    &nfs_code_4604736, &nfs_code_4597328, &nfs_code_4597728, &nfs_code_4575872
};
NFS_COPY_ALIAS(rdata_00894264, itemOwnerLifetimeDispatchTables, 0);

}  // namespace nfs::copy
