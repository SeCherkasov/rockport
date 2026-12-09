// Zero-filled .data: ai.
//
// The original's zero-filled tail of .data, one definition per object of the `make
// globals` map, at the place the linker gives it: every object is in its
// own subsection `.obss$0x<address>`, which cmake/win32_layout.ld
// concatenates sorted by name, that is by the original's address, each
// aligned to four as the original laid them out. The symbol is the
// object's label: `nfs_data_N` resolves to it (tools/nfsre/datanames.py),
// and `make datasrc` compares the built executable with the original image
// object by object, a pointer by what it points at. `field_XX` has a type
// the original's own reads prove (tools/nfsre/datatypes.py); `unk_XX` is a
// word or byte nothing proves a type for. Only the self-boot executable
// builds this file: the ASI module reads the same bytes inside speed.exe.

#define NFS_COPY_DEFINITIONS
#include "game/sim/interface_list_storage.h"
#include "game/ai/original_data/objects.h"
#include "game/ai/original_data/manager_publication.h"

namespace nfs::copy {

NFS_COPY_BSS(0x00934CE0)
constinit InterfaceListStorage<0xb0, IdRegistryEntry> NFS_COPY_NAME(pursuitCauseIdRegistry) = {};
NFS_COPY_ALIAS(bss_00934CE0, pursuitCauseIdRegistry, 0);

NFS_COPY_BSS(0x0092FD58)
constinit InterfaceListStorage<0x30> NFS_COPY_NAME(roadBlockRegistry) = {};
NFS_COPY_ALIAS(bss_0092FD58, roadBlockRegistry, 0);

NFS_COPY_BSS(0x0092FD28)
constinit InterfaceListStorage<0x30> NFS_COPY_NAME(pursuitParticipantRegistry) = {};
NFS_COPY_ALIAS(bss_0092FD28, pursuitParticipantRegistry, 0);

NFS_COPY_BSS(0x009203AC)
Bss_009203AC NFS_COPY_NAME(bss_009203AC) = {};

NFS_COPY_BSS(0x009B38CC)
uint32_t NFS_COPY_NAME(bss_009B38CC) = {};

NFS_COPY_BSS(0x0092C674)
constinit ::nfs::sim::RegisteredInterface* NFS_COPY_NAME(trafficManagerListener) = nullptr;
NFS_COPY_ALIAS(bss_0092C674, trafficManagerListener, 0);

NFS_COPY_BSS(0x0092C67C)
constinit ::nfs::ai::CopManagerFace54* NFS_COPY_NAME(copManagerPursuitFace) = nullptr;
NFS_COPY_ALIAS(bss_0092C67C, copManagerPursuitFace, 0);

}  // namespace nfs::copy
