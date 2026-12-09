// .rdata: stl.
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
#include "game/stl/original_data/objects.h"
#include "game/stl/original_data/low_rdata.h"
#include "game/runtime/exceptions/exception_type_metadata.h"

namespace nfs::copy {

NFS_COPY_CODE(4402672);
NFS_COPY_CODE(4402752);
NFS_COPY_CODE(4406864);
NFS_COPY_CODE(4406976);
NFS_COPY_CODE(4410320);
NFS_COPY_CODE(8148944);
NFS_COPY_REF(rdata_008C9C44);
NFS_COPY_REF(rdata_008C9F4C);

NFS_COPY_RDATA(0x0089290C)
const Rdata_0089290C NFS_COPY_NAME(rdata_0089290C) = {"vector<T> too long", {}};

NFS_COPY_RDATA(0x008B25C4)
const Rdata_008B25C4 NFS_COPY_NAME(rdata_008B25C4) = {"deque<T> too long", {}};

NFS_COPY_RDATA(0x008C9C00)
const Group_008C9C00 NFS_COPY_NAME(group_008C9C00) = {
    {},
    {
        {}, &::nfs::runtime::nativeExceptionTypeCatalog.exception,
        {0x00000000u, 0xffffffffu, 0x00000000u, 0x0000000cu}, &nfs_code_8148944,
        {}, &::nfs::runtime::nativeExceptionTypeCatalog.logicError,
        {0x00000000u, 0xffffffffu, 0x00000000u, 0x00000028u}, &nfs_code_4406864,
        {}, &::nfs::runtime::nativeExceptionTypeCatalog.lengthError,
        {0x00000000u, 0xffffffffu, 0x00000000u, 0x00000028u}, &nfs_code_4406976,
        0x00000003u,
        {
            rdata_008C9C44_ref + 0x38, rdata_008C9C44_ref + 0x1c,
            rdata_008C9C44_ref
        },
        0x00000000u, &nfs_code_4402672, {}, rdata_008C9C44_ref + 0x54
    }
};
NFS_COPY_ALIAS(rdata_008C9C44, group_008C9C00, 4);

NFS_COPY_RDATA(0x008C9EC8)
const Group_008C9EC8 NFS_COPY_NAME(group_008C9EC8) = {
    {},
    {
        {}, &::nfs::runtime::nativeExceptionTypeCatalog.outOfRange,
        {0x00000000u, 0xffffffffu, 0x00000000u, 0x00000028u}, &nfs_code_4410320,
        0x00000003u,
        {rdata_008C9F4C_ref, rdata_008C9C44_ref + 0x1c, rdata_008C9C44_ref},
        0x00000000u, &nfs_code_4402752, {}, rdata_008C9F4C_ref + 0x1c
    }
};
NFS_COPY_ALIAS(rdata_008C9F4C, group_008C9EC8, 4);

NFS_COPY_RDATA(0x008C9F88)
const Group_008C9F88 NFS_COPY_NAME(group_008C9F88) = {{}};









// 0x008DED18: original string-unwind action and FuncInfo for 0x00682140.
NFS_COPY_CODE(8894016);
NFS_COPY_REF(rdata_008DED18);
NFS_COPY_RDATA(0x008DED18)
const Rdata_008DED18 NFS_COPY_NAME(rdata_008DED18) = {
    -1, &nfs_code_8894016, 0x19930520u, 1,
    rdata_008DED18_ref, 0, nullptr, 0, nullptr
};
NFS_COPY_ALIAS(rdata_008DED20, rdata_008DED18, 8);

using StlPoolTagStorage = char[4];
NFS_COPY_RDATA(0x00890F10)
constinit const StlPoolTagStorage NFS_COPY_NAME(stlPoolTag) = "STL";

}  // namespace nfs::copy
