// .rdata: string.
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

#include "game/string/small_decimal_text.h"
#include "game/string/line_endings.h"

#define NFS_COPY_DEFINITIONS
#include "game/string/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::copy {

NFS_COPY_RDATA(0x008B74D4)
const Rdata_008B74D4 NFS_COPY_NAME(rdata_008B74D4) = "NEXTGEN";

NFS_COPY_RDATA(0x008B74DC)
const Rdata_008B74DC NFS_COPY_NAME(rdata_008B74DC) = "CURRGEN";

using SingleCharacterFormatStorage = char[4];
NFS_COPY_RDATA(0x008A0D7C)
const SingleCharacterFormatStorage NFS_COPY_NAME(singleCharacterFormat) = "%c";

}  // namespace nfs::copy

namespace nfs::str {

NFS_COPY_RDATA(0x008A04F0)
const SmallDecimalText NFS_COPY_NAME(string_small_decimal_text) = {-120.0f, "3", "2", "1"};
NFS_COPY_ALIAS(rdata_008A04F0, string_small_decimal_text, 0);

}  // namespace nfs::str

namespace nfs::str::bytes {

NFS_COPY_RDATA(0x008AF2D8)
const CarriageReturnLineFeed NFS_COPY_NAME(carriageReturnLineFeed) = "\r\n";
NFS_COPY_ALIAS(rdata_008AF2D8, carriageReturnLineFeed, 0);

}  // namespace nfs::str::bytes
