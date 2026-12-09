// Zero-filled .data: attrib.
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
#include "game/attrib/instances/default_value.h"
#include "game/attrib/collections/shared_surface_storage.h"
#include "game/attrib/original_data/objects.h"
#include "game/attrib/legacy/normalised_span_bounds.h"
#include "game/attrib/keys/predefined_keys.h"
#include "game/attrib/keys/reference_key_storage.h"
#include "game/attrib/collections/collection_handle.h"
#include "game/attrib/profiles/licensed_music_storage.h"

namespace nfs::attrib {

NFS_COPY_BSS(0x00988E80)
constinit CollectionHandle NFS_COPY_NAME(sharedSurfaceHandle) = {};
NFS_COPY_ALIAS(bss_00988E80, sharedSurfaceHandle, 0);

}  // namespace nfs::attrib

namespace nfs::attrib {

NFS_COPY_BSS(0x00988E18)
constinit Collection* NFS_COPY_NAME(surfaceFallbackCollection) = {};
NFS_COPY_ALIAS(bss_00988E18, surfaceFallbackCollection, 0);

// Keep each mechanic's four words together. Historical labels still identify
// the fields used by the vehicle code and the original-data checks.
static_assert(sizeof(StringKey) == 0x10);

NFS_COPY_BSS(0x00926188)
StringKey NFS_COPY_NAME(resetMechanicKey) = {};
NFS_COPY_ALIAS(bss_00926188, resetMechanicKey, 0x0);
NFS_COPY_ALIAS(bss_0092618C, resetMechanicKey, 0x4);
NFS_COPY_ALIAS(bss_00926190, resetMechanicKey, 0x8);
NFS_COPY_ALIAS(bss_00926194, resetMechanicKey, 0xc);

NFS_COPY_BSS(0x009261B0)
StringKey NFS_COPY_NAME(inputMechanicKey) = {};
NFS_COPY_ALIAS(bss_009261B0, inputMechanicKey, 0x0);
NFS_COPY_ALIAS(bss_009261B8, inputMechanicKey, 0x8);
NFS_COPY_ALIAS(bss_009261BC, inputMechanicKey, 0xc);

NFS_COPY_BSS(0x0092C560)
StringKey NFS_COPY_NAME(audioMechanicKey) = {};
NFS_COPY_ALIAS(bss_0092C560, audioMechanicKey, 0x0);
NFS_COPY_ALIAS(bss_0092C564, audioMechanicKey, 0x4);
NFS_COPY_ALIAS(bss_0092C568, audioMechanicKey, 0x8);
NFS_COPY_ALIAS(bss_0092C56C, audioMechanicKey, 0xc);

NFS_COPY_BSS(0x0092C588)
StringKey NFS_COPY_NAME(drawMechanicKey) = {};
NFS_COPY_ALIAS(bss_0092C588, drawMechanicKey, 0x0);
NFS_COPY_ALIAS(bss_0092C58C, drawMechanicKey, 0x4);
NFS_COPY_ALIAS(bss_0092C590, drawMechanicKey, 0x8);
NFS_COPY_ALIAS(bss_0092C594, drawMechanicKey, 0xc);

NFS_COPY_BSS(0x0092C598)
StringKey NFS_COPY_NAME(engineMechanicKey) = {};
NFS_COPY_ALIAS(bss_0092C598, engineMechanicKey, 0x0);
NFS_COPY_ALIAS(bss_0092C5A0, engineMechanicKey, 0x8);
NFS_COPY_ALIAS(bss_0092C5A4, engineMechanicKey, 0xc);

NFS_COPY_BSS(0x0092C5C8)
StringKey NFS_COPY_NAME(effectsMechanicKey) = {};
NFS_COPY_ALIAS(bss_0092C5C8, effectsMechanicKey, 0x0);
NFS_COPY_ALIAS(bss_0092C5D0, effectsMechanicKey, 0x8);
NFS_COPY_ALIAS(bss_0092C5D4, effectsMechanicKey, 0xc);

NFS_COPY_BSS(0x0092C5D8)
StringKey NFS_COPY_NAME(rigidBodyMechanicKey) = {};
NFS_COPY_ALIAS(bss_0092C5D8, rigidBodyMechanicKey, 0x0);
NFS_COPY_ALIAS(bss_0092C5DC, rigidBodyMechanicKey, 0x4);
NFS_COPY_ALIAS(bss_0092C5E0, rigidBodyMechanicKey, 0x8);
NFS_COPY_ALIAS(bss_0092C5E4, rigidBodyMechanicKey, 0xc);

NFS_COPY_BSS(0x0092C5E8)
StringKey NFS_COPY_NAME(aiMechanicKey) = {};
NFS_COPY_ALIAS(bss_0092C5E8, aiMechanicKey, 0x0);
NFS_COPY_ALIAS(bss_0092C5EC, aiMechanicKey, 0x4);
NFS_COPY_ALIAS(bss_0092C5F0, aiMechanicKey, 0x8);
NFS_COPY_ALIAS(bss_0092C5F4, aiMechanicKey, 0xc);

NFS_COPY_BSS(0x0092C610)
StringKey NFS_COPY_NAME(damageMechanicKey) = {};
NFS_COPY_ALIAS(bss_0092C610, damageMechanicKey, 0x0);
NFS_COPY_ALIAS(bss_0092C614, damageMechanicKey, 0x4);
NFS_COPY_ALIAS(bss_0092C618, damageMechanicKey, 0x8);
NFS_COPY_ALIAS(bss_0092C61C, damageMechanicKey, 0xc);

NFS_COPY_BSS(0x0092C650)
StringKey NFS_COPY_NAME(suspensionMechanicKey) = {};
NFS_COPY_ALIAS(bss_0092C650, suspensionMechanicKey, 0x0);
NFS_COPY_ALIAS(bss_0092C654, suspensionMechanicKey, 0x4);
NFS_COPY_ALIAS(bss_0092C658, suspensionMechanicKey, 0x8);
NFS_COPY_ALIAS(bss_0092C65C, suspensionMechanicKey, 0xc);

NFS_COPY_BSS(0x0092619C)
NormalisedSpanBounds NFS_COPY_NAME(positiveScaleSpanBounds) = {};
NFS_COPY_ALIAS(bss_0092619C, positiveScaleSpanBounds, 0x00);
NFS_COPY_ALIAS(bss_009261A0, positiveScaleSpanBounds, 0x04);
NFS_COPY_ALIAS(bss_009261A4, positiveScaleSpanBounds, 0x08);

NFS_COPY_BSS(0x0092C578)
NegativeScaleSpanBounds NFS_COPY_NAME(negativeScaleSpanBounds) = {};
NFS_COPY_ALIAS(bss_0092C578, negativeScaleSpanBounds, 0x00);
NFS_COPY_ALIAS(bss_0092C57C, negativeScaleSpanBounds, 0x04);
NFS_COPY_ALIAS(bss_0092C580, negativeScaleSpanBounds, 0x08);

}  // namespace nfs::attrib

namespace nfs::attrib::detail {

// The vector at 0x009123cc is reset and reserved by 0x005ab5f0.
struct LicensedMusicStorageRecord {
    LicensedMusicStorage catalogue;
    unsigned reserved;
};
static_assert(sizeof(LicensedMusicStorageRecord) == 0x14);
NFS_COPY_BSS(0x009123CC)
constinit LicensedMusicStorageRecord NFS_COPY_NAME(licensedMusicStorageRecord) = {};
NFS_COPY_ALIAS(licensedMusicStorage, licensedMusicStorageRecord, 0);
NFS_COPY_ALIAS(bss_009123CC, licensedMusicStorageRecord, 0);

// Startup writers 0x00887c80–0x00887d80 fill these nine adjacent keys.
static_assert(sizeof(contiguousReferenceKeys) == 0x24);
NFS_COPY_BSS(0x0093869C)
constinit ContiguousReferenceKeys NFS_COPY_NAME(contiguousReferenceKeys) = {};
NFS_COPY_ALIAS(bss_0093869C, contiguousReferenceKeys, 0x00);
NFS_COPY_ALIAS(bss_009386A0, contiguousReferenceKeys, 0x04);
NFS_COPY_ALIAS(bss_009386A4, contiguousReferenceKeys, 0x08);
NFS_COPY_ALIAS(bss_009386A8, contiguousReferenceKeys, 0x0c);
NFS_COPY_ALIAS(bss_009386AC, contiguousReferenceKeys, 0x10);
NFS_COPY_ALIAS(bss_009386B0, contiguousReferenceKeys, 0x14);
NFS_COPY_ALIAS(bss_009386B4, contiguousReferenceKeys, 0x18);
NFS_COPY_ALIAS(bss_009386B8, contiguousReferenceKeys, 0x1c);
NFS_COPY_ALIAS(bss_009386BC, contiguousReferenceKeys, 0x20);

}  // namespace nfs::attrib::detail

namespace nfs::copy {

NFS_COPY_BSS(0x009205E0)
constinit DefaultAttributeValueStorage NFS_COPY_NAME(defaultAttributeValueStorage) = {};


NFS_COPY_BSS(0x00913C3C)
uint32_t NFS_COPY_NAME(bss_00913C3C) = {};

NFS_COPY_BSS(0x00913C48)
Bss_00913C48 NFS_COPY_NAME(bss_00913C48) = {};

NFS_COPY_BSS(0x0091C1A0)
Group_0091C1A0 NFS_COPY_NAME(group_0091C1A0) = {};
NFS_COPY_ALIAS(bss_0091C1A0, group_0091C1A0, 0);
NFS_COPY_ALIAS(bss_0091C1A1, group_0091C1A0, 1);

NFS_COPY_BSS(0x0091DCA8)
uint32_t NFS_COPY_NAME(bss_0091DCA8) = {};

NFS_COPY_BSS(0x0091DCAC)
uint32_t NFS_COPY_NAME(bss_0091DCAC) = {};

NFS_COPY_BSS(0x0091DCB0)
Bss_0091DCB0 NFS_COPY_NAME(bss_0091DCB0) = {};

NFS_COPY_BSS(0x0091DD7C)
uint32_t NFS_COPY_NAME(bss_0091DD7C) = {};

NFS_COPY_BSS(0x009258A4)
NfsPtr NFS_COPY_NAME(bss_009258A4) = {};

NFS_COPY_BSS(0x009258A8)
NfsPtr NFS_COPY_NAME(bss_009258A8) = {};

NFS_COPY_BSS(0x009258AC)
NfsPtr NFS_COPY_NAME(bss_009258AC) = {};

NFS_COPY_BSS(0x009258B0)
Bss_009258B0 NFS_COPY_NAME(bss_009258B0) = {};

NFS_COPY_BSS(0x009259C0)
Bss_009259C0 NFS_COPY_NAME(bss_009259C0) = {};

NFS_COPY_BSS(0x00925AEC)
Bss_00925AEC NFS_COPY_NAME(bss_00925AEC) = {};

NFS_COPY_BSS(0x00926184)
Bss_00926184 NFS_COPY_NAME(bss_00926184) = {};

NFS_COPY_BSS(0x0092C758)
Bss_0092C758 NFS_COPY_NAME(bss_0092C758) = {};

NFS_COPY_BSS(0x0092C8F0)
Bss_0092C8F0 NFS_COPY_NAME(bss_0092C8F0) = {};

NFS_COPY_BSS(0x00982A90)
Bss_00982A90 NFS_COPY_NAME(bss_00982A90) = {};

NFS_COPY_BSS(0x009877C0)
Bss_009877C0 NFS_COPY_NAME(bss_009877C0) = {};

NFS_COPY_BSS(0x00988564)
uint32_t NFS_COPY_NAME(bss_00988564) = {};

NFS_COPY_BSS(0x00988E0C)
Bss_00988E0C NFS_COPY_NAME(bss_00988E0C) = {};

NFS_COPY_BSS(0x00988E14)
uint32_t NFS_COPY_NAME(bss_00988E14) = {};

NFS_COPY_BSS(0x00992298)
uint32_t NFS_COPY_NAME(bss_00992298) = {};

NFS_COPY_BSS(0x0099229C)
uint32_t NFS_COPY_NAME(bss_0099229C) = {};

NFS_COPY_BSS(0x009B0960)
uint32_t NFS_COPY_NAME(bss_009B0960) = {};

NFS_COPY_BSS(0x009B0964)
uint32_t NFS_COPY_NAME(bss_009B0964) = {};

}  // namespace nfs::copy
