#define NFS_COPY_DEFINITIONS
#include "game/video/original_data/legacy_av_player_slot.h"
#include "game/video/playback/movie_playback_state.h"
// Zero-filled .data: video.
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

#include "game/video/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::copy {

NFS_COPY_BSS(0x009BDD58)
constinit LegacyAvPlayerSlot NFS_COPY_NAME(legacyAvPlayerSlot) = {};
NFS_COPY_ALIAS(bss_009BDD58, legacyAvPlayerSlot, 0);

}  // namespace nfs::copy

namespace nfs::video {

NFS_COPY_BSS(0x0091CB10)
constinit MoviePlaybackState NFS_COPY_NAME(moviePlaybackState) = {};
NFS_COPY_ALIAS(group_0091CB10, moviePlaybackState, 0x00);
NFS_COPY_ALIAS(bss_0091CB10, moviePlaybackState, 0x00);
NFS_COPY_ALIAS(bss_0091CB15, moviePlaybackState, 0x05);

}  // namespace nfs::video

namespace nfs::copy {

NFS_COPY_BSS(0x00983E40)
constinit MovieTextureBinding NFS_COPY_NAME(bss_00983E40) = {};

NFS_COPY_BSS(0x009BDDE0)
NfsU64 NFS_COPY_NAME(bss_009BDDE0) = {};

NFS_COPY_BSS(0x009BDDE8)
Bss_009BDDE8 NFS_COPY_NAME(bss_009BDDE8) = {};

NFS_COPY_BSS(0x009BEDF8)
uint32_t NFS_COPY_NAME(bss_009BEDF8) = {};

NFS_COPY_BSS(0x009BEDFC)
uint32_t NFS_COPY_NAME(bss_009BEDFC) = {};

NFS_COPY_BSS(0x009BEE00)
NfsU64 NFS_COPY_NAME(bss_009BEE00) = {};

NFS_COPY_BSS(0x009BEE08)
Bss_009BEE08 NFS_COPY_NAME(bss_009BEE08) = {};

NFS_COPY_BSS(0x009BFE18)
uint32_t NFS_COPY_NAME(bss_009BFE18) = {};

NFS_COPY_BSS(0x009BFE1C)
uint32_t NFS_COPY_NAME(bss_009BFE1C) = {};

NFS_COPY_BSS(0x009BFE20)
Bss_009BFE20 NFS_COPY_NAME(bss_009BFE20) = {};

NFS_COPY_BSS(0x009BFE28)
Bss_009BFE28 NFS_COPY_NAME(bss_009BFE28) = {};

NFS_COPY_BSS(0x009C0A30)
Bss_009C0A30 NFS_COPY_NAME(bss_009C0A30) = {};

NFS_COPY_BSS(0x009C123C)
uint32_t NFS_COPY_NAME(bss_009C123C) = {};

NFS_COPY_BSS(0x009C1948)
NfsPtr NFS_COPY_NAME(bss_009C1948) = {};

NFS_COPY_BSS(0x009C1AB0)
uint32_t NFS_COPY_NAME(bss_009C1AB0) = {};

NFS_COPY_BSS(0x009C67E4)
uint32_t NFS_COPY_NAME(bss_009C67E4) = {};

NFS_COPY_BSS(0x009C67E8)
NfsPtr NFS_COPY_NAME(bss_009C67E8) = {};

NFS_COPY_BSS(0x009C67EC)
uint32_t NFS_COPY_NAME(bss_009C67EC) = {};

NFS_COPY_BSS(0x009C67F0)
Bss_009C67F0 NFS_COPY_NAME(bss_009C67F0) = {};

NFS_COPY_BSS(0x009C6800)
Bss_009C6800 NFS_COPY_NAME(bss_009C6800) = {};

NFS_COPY_BSS(0x009C6808)
NfsCodePtr NFS_COPY_NAME(bss_009C6808) = {};

NFS_COPY_BSS(0x009C680C)
NfsCodePtr NFS_COPY_NAME(bss_009C680C) = {};

NFS_COPY_BSS(0x009C6810)
NfsCodePtr NFS_COPY_NAME(bss_009C6810) = {};

NFS_COPY_BSS(0x009C6814)
uint32_t NFS_COPY_NAME(bss_009C6814) = {};

NFS_COPY_BSS(0x009C6818)
NfsCodePtr NFS_COPY_NAME(bss_009C6818) = {};

NFS_COPY_BSS(0x009C681C)
NfsCodePtr NFS_COPY_NAME(bss_009C681C) = {};

NFS_COPY_BSS(0x009C6820)
uint32_t NFS_COPY_NAME(bss_009C6820) = {};

NFS_COPY_BSS(0x009C6824)
Bss_009C6824 NFS_COPY_NAME(bss_009C6824) = {};

NFS_COPY_BSS(0x009C6944)
static uint32_t vp6TransformTableGap[7] = {};

NFS_COPY_BSS(0x009C6A64)
NfsCodePtr NFS_COPY_NAME(bss_009C6A64) = {};

NFS_COPY_BSS(0x009C6A68)
NfsCodePtr NFS_COPY_NAME(bss_009C6A68) = {};

NFS_COPY_BSS(0x009C6A6C)
Bss_009C6A6C NFS_COPY_NAME(bss_009C6A6C) = {};

NFS_COPY_BSS(0x009C6A74)
NfsCodePtr NFS_COPY_NAME(bss_009C6A74) = {};

// Keep the opaque 0x1c-byte prefix and the previous dispatch alignment residue.
NFS_COPY_BSS(0x009C6AE4)
static unsigned char vp6DecoderRoutineTail[0x1c + 0x0c] = {};

NFS_COPY_BSS(0x009C6E00)
Bss_009C6E00 NFS_COPY_NAME(bss_009C6E00) = {};

NFS_COPY_BSS(0x00982D18)
constinit NfsPtr NFS_COPY_NAME(bss_00982D18) = {};

}  // namespace nfs::copy
