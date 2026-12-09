#define NFS_COPY_DEFINITIONS
#include "game/file/archives/loaded_texture_header_ring.h"
// Zero-filled .data: file.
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

#include "core/original_data/shared/objects.h"
#include "game/file/filesystem/data_location.h"
#include "game/file/archives/archive_resource_storage.h"
#include "game/file/file_storage.h"
#include "game/file/original_data/objects.h"

namespace nfs::file {
namespace detail {

NFS_COPY_BSS(0x00915FB0)
constinit memory::SlotPool* NFS_COPY_NAME(streamingPackPool) = {};
NFS_COPY_ALIAS(bss_00915FB0, streamingPackPool, 0);

NFS_COPY_BSS(0x00916040)
constinit TextureEntry* NFS_COPY_NAME(defaultTextureEntry) = {};
NFS_COPY_ALIAS(bss_00916040, defaultTextureEntry, 0);

}  // namespace detail

NFS_COPY_BSS(0x009173F8)
constinit containers::RingLinks NFS_COPY_NAME(loadedTextureHeaderRing) = {};
NFS_COPY_ALIAS(bss_009173F8, loadedTextureHeaderRing, 0x00);


using GameDataRootPath = char[260];
NFS_COPY_BSS(0x0093DC08)
constinit GameDataRootPath NFS_COPY_NAME(gameDataRootPath) = {};
NFS_COPY_ALIAS(bss_0093DC08, gameDataRootPath, 0x00);
NFS_COPY_ALIAS(bss_0093DC09, gameDataRootPath, 0x01);
NFS_COPY_ALIAS(bss_0093DC0A, gameDataRootPath, 0x02);
NFS_COPY_ALIAS(bss_0093DC0B, gameDataRootPath, 0x03);

static_assert(sizeof(QueuedFileLink) == 8);
static_assert(sizeof(ListNode) == 8);

NFS_COPY_BSS(0x00925858)
constinit int NFS_COPY_NAME(pendingResourceCount) = {};
NFS_COPY_ALIAS(bss_00925858, pendingResourceCount, 0x00);

NFS_COPY_BSS(0x0092585C)
constinit unsigned NFS_COPY_NAME(deferredCallbackCount) = {};
NFS_COPY_ALIAS(bss_0092585C, deferredCallbackCount, 0x00);

NFS_COPY_BSS(0x009258F4)
constinit int NFS_COPY_NAME(queuedFilePriorityThreshold) = {};
NFS_COPY_ALIAS(bss_009258F4, queuedFilePriorityThreshold, 0x00);

NFS_COPY_BSS(0x00925914)
constinit memory::SlotPool* NFS_COPY_NAME(fileRequestPool) = {};
NFS_COPY_ALIAS(bss_00925914, fileRequestPool, 0x00);

NFS_COPY_BSS(0x00925928)
constinit int NFS_COPY_NAME(pendingFileRequests) = {};
NFS_COPY_ALIAS(bss_00925928, pendingFileRequests, 0x00);

NFS_COPY_BSS(0x009259A4)
constinit ListNode NFS_COPY_NAME(resourceFileRing) = {};
NFS_COPY_ALIAS(bss_009259A4, resourceFileRing, 0x00);

NFS_COPY_BSS(0x00925B1C)
constinit QueuedFileLink NFS_COPY_NAME(pendingQueuedFileRing) = {};
NFS_COPY_ALIAS(bss_00925B1C, pendingQueuedFileRing, 0x00);
}  // namespace nfs::file

namespace nfs::copy {

NFS_COPY_BSS(0x009BB13C)
constinit ::nfs::file::FileSystem* NFS_COPY_NAME(bss_009BB13C) = {};

NFS_COPY_BSS(0x00915FAC)
uint32_t NFS_COPY_NAME(bss_00915FAC) = {};

NFS_COPY_BSS(0x00915FBC)
float NFS_COPY_NAME(bss_00915FBC) = {};

NFS_COPY_BSS(0x00915FC0)
float NFS_COPY_NAME(bss_00915FC0) = {};

NFS_COPY_BSS(0x00915FC4)
float NFS_COPY_NAME(bss_00915FC4) = {};

NFS_COPY_BSS(0x00915FC8)
float NFS_COPY_NAME(bss_00915FC8) = {};

NFS_COPY_BSS(0x00915FCC)
float NFS_COPY_NAME(bss_00915FCC) = {};

NFS_COPY_BSS(0x00915FD0)
uint32_t NFS_COPY_NAME(bss_00915FD0) = {};

NFS_COPY_BSS(0x00915FD4)
uint32_t NFS_COPY_NAME(bss_00915FD4) = {};

NFS_COPY_BSS(0x00915FF0)
Bss_00915FF0 NFS_COPY_NAME(bss_00915FF0) = {};

NFS_COPY_BSS(0x009175D0)
Bss_009175D0 NFS_COPY_NAME(bss_009175D0) = {};

NFS_COPY_BSS(0x00925864)
float NFS_COPY_NAME(bss_00925864) = {};

NFS_COPY_BSS(0x00925868)
Bss_00925868 NFS_COPY_NAME(bss_00925868) = {};

NFS_COPY_BSS(0x0092589C)
NfsPtr NFS_COPY_NAME(bss_0092589C) = {};

NFS_COPY_BSS(0x009258E8)
uint32_t NFS_COPY_NAME(bss_009258E8) = {};

NFS_COPY_BSS(0x009258F8)
uint32_t NFS_COPY_NAME(bss_009258F8) = {};

NFS_COPY_BSS(0x00925900)
NfsPtr NFS_COPY_NAME(bss_00925900) = {};

NFS_COPY_BSS(0x00925918)
uint32_t NFS_COPY_NAME(bss_00925918) = {};

NFS_COPY_BSS(0x0092591C)
NfsPtr NFS_COPY_NAME(bss_0092591C) = {};

NFS_COPY_BSS(0x00925920)
NfsPtr NFS_COPY_NAME(bss_00925920) = {};

NFS_COPY_BSS(0x00925924)
uint32_t NFS_COPY_NAME(bss_00925924) = {};

NFS_COPY_BSS(0x0092592C)
Bss_0092592C NFS_COPY_NAME(bss_0092592C) = {};

NFS_COPY_BSS(0x00925994)
Bss_00925994 NFS_COPY_NAME(bss_00925994) = {};

NFS_COPY_BSS(0x0092599C)
Bss_0092599C NFS_COPY_NAME(bss_0092599C) = {};

NFS_COPY_BSS(0x009259B0)
Bss_009259B0 NFS_COPY_NAME(bss_009259B0) = {};

NFS_COPY_BSS(0x00925A90)
Bss_00925A90 NFS_COPY_NAME(bss_00925A90) = {};

NFS_COPY_BSS(0x00925B28)
Bss_00925B28 NFS_COPY_NAME(bss_00925B28) = {};

NFS_COPY_BSS(0x00925F80)
Bss_00925F80 NFS_COPY_NAME(bss_00925F80) = {};

NFS_COPY_BSS(0x009BB108)
uint32_t NFS_COPY_NAME(bss_009BB108) = {};

NFS_COPY_BSS(0x009BB138)
Bss_009BB138 NFS_COPY_NAME(bss_009BB138) = {};

NFS_COPY_BSS(0x009BB140)
uint32_t NFS_COPY_NAME(bss_009BB140) = {};

NFS_COPY_BSS(0x00915180)
uint32_t NFS_COPY_NAME(bss_00915180) = {};

NFS_COPY_BSS(0x00916048)
uint32_t NFS_COPY_NAME(bss_00916048) = {};

NFS_COPY_BSS(0x00925850)
constinit uint32_t NFS_COPY_NAME(bss_00925850) = {};

NFS_COPY_BSS(0x00925860)
constinit uint32_t NFS_COPY_NAME(bss_00925860) = {};

NFS_COPY_BSS(0x00925878)
constinit NfsPtr NFS_COPY_NAME(bss_00925878) = {};

NFS_COPY_BSS(0x00925884)
constinit uint32_t NFS_COPY_NAME(bss_00925884) = {};

static_assert(sizeof(Bss_00925888) == 0x8);
NFS_COPY_BSS(0x00925888)
constinit Bss_00925888 NFS_COPY_NAME(bss_00925888) = {};

static_assert(sizeof(Bss_0092590C) == 0x8);
NFS_COPY_BSS(0x0092590C)
constinit Bss_0092590C NFS_COPY_NAME(bss_0092590C) = {};

}  // namespace nfs::copy
