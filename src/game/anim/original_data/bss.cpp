// Zero-filled .data: anim.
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
#include "game/anim/original_data/objects.h"
#include "game/anim/resources/animation_allocator_storage.h"
#include "game/anim/resources/animation_scratch_buffers.h"
#include "game/anim/resources/sized_allocation_freelists.h"

namespace nfs::anim {

NFS_COPY_BSS(0x0091133C)
constinit QuaternionBlendScratch NFS_COPY_NAME(quaternionBlendScratch) = {};
NFS_COPY_ALIAS(bss_0091133C, quaternionBlendScratch, 0x00);
NFS_COPY_ALIAS(bss_00911340, quaternionBlendScratch, 0x04);
NFS_COPY_ALIAS(bss_00911344, quaternionBlendScratch, 0x08);
NFS_COPY_ALIAS(bss_00911348, quaternionBlendScratch, 0x0c);

NFS_COPY_BSS(0x00911760)
constinit unsigned NFS_COPY_NAME(animationPoolCursor) = {};
NFS_COPY_ALIAS(bss_00911760, animationPoolCursor, 0x00);

NFS_COPY_BSS(0x009117D0)
constinit AnimationPoolBaseStorage NFS_COPY_NAME(animationPoolStorage) = {};
NFS_COPY_ALIAS(bss_009117D0, animationPoolStorage, 0x00);

NFS_COPY_BSS(0x009117F0)
constinit AnimationChannelManagerStorage NFS_COPY_NAME(animationChannelManagers) = {};
NFS_COPY_ALIAS(bss_009117F0, animationChannelManagers, 0x00);
NFS_COPY_ALIAS(bss_009117F4, animationChannelManagers, 0x04);

NFS_COPY_BSS(0x00911360)
constinit SizedAllocationFreeListHeads NFS_COPY_NAME(sizedAllocationFreeListHeads) = {};
NFS_COPY_ALIAS(bss_00911360, sizedAllocationFreeListHeads, 0x00);

NFS_COPY_BSS(0x00911800)
AnimationScratchStorage NFS_COPY_NAME(animationScratchStorage) = {};
NFS_COPY_ALIAS(bss_00911800, animationScratchStorage, 0x00);
NFS_COPY_ALIAS(bss_00911804, animationScratchStorage, 0x04);
NFS_COPY_ALIAS(bss_00911808, animationScratchStorage, 0x08);
NFS_COPY_ALIAS(bss_0091180C, animationScratchStorage, 0x0c);
NFS_COPY_ALIAS(bss_00911810, animationScratchStorage, 0x10);
NFS_COPY_ALIAS(bss_00911814, animationScratchStorage, 0x14);
NFS_COPY_ALIAS(bss_00911824, animationScratchStorage, 0x24);
}  // namespace nfs::anim

namespace nfs::copy {

NFS_COPY_BSS(0x0091134C)
float NFS_COPY_NAME(bss_0091134C) = {};

NFS_COPY_BSS(0x00911350)
float NFS_COPY_NAME(bss_00911350) = {};

NFS_COPY_BSS(0x00911354)
float NFS_COPY_NAME(bss_00911354) = {};

NFS_COPY_BSS(0x00911358)
Bss_00911358 NFS_COPY_NAME(bss_00911358) = {};

NFS_COPY_BSS(0x00911764)
Bss_00911764 NFS_COPY_NAME(bss_00911764) = {};

NFS_COPY_BSS(0x009117DC)
NfsCodePtr NFS_COPY_NAME(bss_009117DC) = {};

NFS_COPY_BSS(0x009117E0)
NfsCodePtr NFS_COPY_NAME(bss_009117E0) = {};

NFS_COPY_BSS(0x009117E8)
uint32_t NFS_COPY_NAME(bss_009117E8) = {};

NFS_COPY_BSS(0x009117EC)
uint32_t NFS_COPY_NAME(bss_009117EC) = {};

NFS_COPY_BSS(0x00911E90)
Bss_00911E90 NFS_COPY_NAME(bss_00911E90) = {};

NFS_COPY_BSS(0x009260D4)
uint32_t NFS_COPY_NAME(bss_009260D4) = {};

NFS_COPY_BSS(0x009260D8)
Bss_009260D8 NFS_COPY_NAME(bss_009260D8) = {};

NFS_COPY_BSS(0x009B9E6C)
Bss_009B9E6C NFS_COPY_NAME(bss_009B9E6C) = {};

}  // namespace nfs::copy
