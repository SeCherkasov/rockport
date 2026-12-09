// .data: thread.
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
#include "game/thread/original_data/objects.h"
#include "game/thread/thread_entry.h"

namespace nfs::copy {

NFS_COPY_CODE(8306928);

NFS_COPY_DATA(0x00906240)
NfsCodePtr NFS_COPY_NAME(data_00906240) = &thread::NoThreadLifecycleHook;

NFS_COPY_DATA(0x00906244)
Data_00906244 NFS_COPY_NAME(data_00906244) = {&thread::NoThreadLifecycleHook, {}};

NFS_COPY_DATA(0x0090682C)
Data_0090682C NFS_COPY_NAME(data_0090682C) = {
    0xffffffffu, {0x00000010u, 0x00000000u}
};

NFS_COPY_DATA(0x009076BC)
NfsCodePtr NFS_COPY_NAME(data_009076BC) = &nfs_code_8306928;

}  // namespace nfs::copy
