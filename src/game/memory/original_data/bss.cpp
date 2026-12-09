// Zero-filled .data: memory.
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
#include "game/memory/original_data/objects.h"
#include "game/memory/allocation/memory_allocator.h"
#include "game/containers/linked_list.h"
#include "game/memory/routing/item_registry.h"
#include "game/memory/pools/fast_memory.h"

#include "game/memory/pools/slotpool_manager.h"

namespace nfs::memory::detail {

// The native initializer at 0x00884bc0 links both words to the sentinel.
static_assert(sizeof(containers::RingLinks) == 8);
NFS_COPY_BSS(0x00910EE0)
constinit containers::RingLinks NFS_COPY_NAME(memoryItemRegistrySentinel) = {};
NFS_COPY_ALIAS(bss_00910EE0, memoryItemRegistrySentinel, 0);

}  // namespace nfs::memory::detail

namespace nfs::memory {

NFS_COPY_BSS(0x00910EF4)
constinit MemoryAllocator* NFS_COPY_NAME(publishedSharedAllocator) = {};
NFS_COPY_ALIAS(bss_00910EF4, publishedSharedAllocator, 0x00);

struct SlotPoolManagerStorage {
    SlotPoolManager manager;
    std::uint32_t reserved;
};
static_assert(sizeof(SlotPoolManagerStorage) == 0x10);
static_assert(offsetof(SlotPoolManagerStorage, manager) == 0x00);
static_assert(offsetof(SlotPoolManagerStorage, reserved) == 0x0c);

NFS_COPY_BSS(0x00910EF8)
constinit SlotPoolManagerStorage NFS_COPY_NAME(slotPoolManagerStorage) = {};
NFS_COPY_ALIAS(slotPoolManagerInstance, slotPoolManagerStorage, 0x00);
NFS_COPY_ALIAS(bss_00910EF8, slotPoolManagerStorage, 0x00);
}  // namespace nfs::memory

namespace nfs::memory {
struct StompControlStorage {
    unsigned mode;
    unsigned unk_04[2];
};
static_assert(sizeof(StompControlStorage) == 0xc);

NFS_COPY_BSS(0x0093D90C)
constinit StompControlStorage NFS_COPY_NAME(stompControlStorage) = {};
NFS_COPY_ALIAS(bss_0093D90C, stompControlStorage, 0);
}  // namespace nfs::memory

namespace nfs::copy {

NFS_COPY_BSS(0x00925B30)
constinit memory::FastMem NFS_COPY_NAME(fastMemoryPool) = {};
NFS_COPY_ALIAS(bss_00925B30, fastMemoryPool, 0);

NFS_COPY_BSS(0x0090E640)
uint32_t NFS_COPY_NAME(bss_0090E640) = {};

NFS_COPY_BSS(0x0090E644)
uint32_t NFS_COPY_NAME(bss_0090E644) = {};

NFS_COPY_BSS(0x0090E648)
NfsPtr NFS_COPY_NAME(bss_0090E648) = {};

NFS_COPY_BSS(0x0090E64C)
Bss_0090E64C NFS_COPY_NAME(bss_0090E64C) = {};

NFS_COPY_BSS(0x0090E660)
uint32_t NFS_COPY_NAME(bss_0090E660) = {};

NFS_COPY_BSS(0x0090E670)
uint32_t NFS_COPY_NAME(bss_0090E670) = {};

NFS_COPY_BSS(0x0090E678)
Bss_0090E678 NFS_COPY_NAME(bss_0090E678) = {};

NFS_COPY_BSS(0x0090E680)
uint32_t NFS_COPY_NAME(bss_0090E680) = {};

NFS_COPY_BSS(0x0090E684)
uint32_t NFS_COPY_NAME(bss_0090E684) = {};

NFS_COPY_BSS(0x0090E688)
Bss_0090E688 NFS_COPY_NAME(bss_0090E688) = {};

NFS_COPY_BSS(0x00911008)
Bss_00911008 NFS_COPY_NAME(bss_00911008) = {};

NFS_COPY_BSS(0x0091DFBC)
uint32_t NFS_COPY_NAME(bss_0091DFBC) = {};

NFS_COPY_BSS(0x0091DFC0)
uint32_t NFS_COPY_NAME(bss_0091DFC0) = {};

NFS_COPY_BSS(0x00925EF8)
Bss_00925EF8 NFS_COPY_NAME(bss_00925EF8) = {};

}  // namespace nfs::copy
