// Zero-filled .data: hash.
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
#include "game/hash/original_data/objects.h"

#include "game/attrib/keys/predefined_keys.h"

namespace nfs::attrib {

// These startup keys expose all four words to the original-data view.
static_assert(sizeof(StringKey) == 0x10);

NFS_COPY_BSS(0x009121F0)
StringKey NFS_COPY_NAME(englishSoundKey) = {};
NFS_COPY_ALIAS(bss_009121F0, englishSoundKey, 0x0);
NFS_COPY_ALIAS(bss_009121F4, englishSoundKey, 0x4);
NFS_COPY_ALIAS(bss_009121F8, englishSoundKey, 0x8);
NFS_COPY_ALIAS(bss_009121FC, englishSoundKey, 0xc);

NFS_COPY_BSS(0x00912200)
StringKey NFS_COPY_NAME(accelTransSoundKey) = {};
NFS_COPY_ALIAS(bss_00912200, accelTransSoundKey, 0x0);
NFS_COPY_ALIAS(bss_00912204, accelTransSoundKey, 0x4);
NFS_COPY_ALIAS(bss_00912208, accelTransSoundKey, 0x8);
NFS_COPY_ALIAS(bss_0091220C, accelTransSoundKey, 0xc);

NFS_COPY_BSS(0x00912210)
StringKey NFS_COPY_NAME(shiftPatternSoundKey) = {};
NFS_COPY_ALIAS(bss_00912210, shiftPatternSoundKey, 0x0);
NFS_COPY_ALIAS(bss_00912214, shiftPatternSoundKey, 0x4);
NFS_COPY_ALIAS(bss_00912218, shiftPatternSoundKey, 0x8);
NFS_COPY_ALIAS(bss_0091221C, shiftPatternSoundKey, 0xc);

NFS_COPY_BSS(0x00912220)
StringKey NFS_COPY_NAME(engineAudioKey) = {};
NFS_COPY_ALIAS(bss_00912220, engineAudioKey, 0x0);
NFS_COPY_ALIAS(bss_00912224, engineAudioKey, 0x4);
NFS_COPY_ALIAS(bss_00912228, engineAudioKey, 0x8);
NFS_COPY_ALIAS(bss_0091222C, engineAudioKey, 0xc);

NFS_COPY_BSS(0x00912230)
StringKey NFS_COPY_NAME(drivetrainSoundKey) = {};
NFS_COPY_ALIAS(bss_00912230, drivetrainSoundKey, 0x0);
NFS_COPY_ALIAS(bss_00912234, drivetrainSoundKey, 0x4);
NFS_COPY_ALIAS(bss_00912238, drivetrainSoundKey, 0x8);
NFS_COPY_ALIAS(bss_0091223C, drivetrainSoundKey, 0xc);

NFS_COPY_BSS(0x00912240)
StringKey NFS_COPY_NAME(carHitWallSoundKey) = {};
NFS_COPY_ALIAS(bss_00912240, carHitWallSoundKey, 0x0);
NFS_COPY_ALIAS(bss_00912244, carHitWallSoundKey, 0x4);
NFS_COPY_ALIAS(bss_00912248, carHitWallSoundKey, 0x8);
NFS_COPY_ALIAS(bss_0091224C, carHitWallSoundKey, 0xc);

NFS_COPY_BSS(0x00912250)
StringKey NFS_COPY_NAME(licensedMusicKey) = {};
NFS_COPY_ALIAS(bss_00912250, licensedMusicKey, 0x0);
NFS_COPY_ALIAS(bss_00912254, licensedMusicKey, 0x4);
NFS_COPY_ALIAS(bss_00912258, licensedMusicKey, 0x8);
NFS_COPY_ALIAS(bss_0091225C, licensedMusicKey, 0xc);

NFS_COPY_BSS(0x00912260)
StringKey NFS_COPY_NAME(sweetenerSoundKey) = {};
NFS_COPY_ALIAS(bss_00912260, sweetenerSoundKey, 0x0);
NFS_COPY_ALIAS(bss_00912264, sweetenerSoundKey, 0x4);
NFS_COPY_ALIAS(bss_00912268, sweetenerSoundKey, 0x8);
NFS_COPY_ALIAS(bss_0091226C, sweetenerSoundKey, 0xc);

NFS_COPY_BSS(0x00912388)
StringKey NFS_COPY_NAME(audioSystemKey) = {};
NFS_COPY_ALIAS(bss_00912388, audioSystemKey, 0x0);
NFS_COPY_ALIAS(bss_0091238C, audioSystemKey, 0x4);
NFS_COPY_ALIAS(bss_00912390, audioSystemKey, 0x8);
NFS_COPY_ALIAS(bss_00912394, audioSystemKey, 0xc);

NFS_COPY_BSS(0x009123A0)
StringKey NFS_COPY_NAME(musicKey) = {};
NFS_COPY_ALIAS(bss_009123A0, musicKey, 0x0);
NFS_COPY_ALIAS(bss_009123A4, musicKey, 0x4);
NFS_COPY_ALIAS(bss_009123A8, musicKey, 0x8);
NFS_COPY_ALIAS(bss_009123AC, musicKey, 0xc);

NFS_COPY_BSS(0x009123B0)
StringKey NFS_COPY_NAME(turboSfxKey) = {};
NFS_COPY_ALIAS(bss_009123B0, turboSfxKey, 0x0);
NFS_COPY_ALIAS(bss_009123B4, turboSfxKey, 0x4);
NFS_COPY_ALIAS(bss_009123B8, turboSfxKey, 0x8);
NFS_COPY_ALIAS(bss_009123BC, turboSfxKey, 0xc);

NFS_COPY_BSS(0x00912818)
StringKey NFS_COPY_NAME(skidParamsKey) = {};
NFS_COPY_ALIAS(bss_00912818, skidParamsKey, 0x0);
NFS_COPY_ALIAS(bss_0091281C, skidParamsKey, 0x4);
NFS_COPY_ALIAS(bss_00912820, skidParamsKey, 0x8);
NFS_COPY_ALIAS(bss_00912824, skidParamsKey, 0xc);

NFS_COPY_BSS(0x00912830)
StringKey NFS_COPY_NAME(mostWantedSoundKey) = {};
NFS_COPY_ALIAS(bss_00912830, mostWantedSoundKey, 0x0);
NFS_COPY_ALIAS(bss_00912834, mostWantedSoundKey, 0x4);
NFS_COPY_ALIAS(bss_00912838, mostWantedSoundKey, 0x8);
NFS_COPY_ALIAS(bss_0091283C, mostWantedSoundKey, 0xc);

NFS_COPY_BSS(0x0092C518)
StringKey NFS_COPY_NAME(sphereShapeKey) = {};
NFS_COPY_ALIAS(bss_0092C518, sphereShapeKey, 0x0);
NFS_COPY_ALIAS(bss_0092C51C, sphereShapeKey, 0x4);
NFS_COPY_ALIAS(bss_0092C520, sphereShapeKey, 0x8);
NFS_COPY_ALIAS(bss_0092C524, sphereShapeKey, 0xc);

NFS_COPY_BSS(0x0092C540)
StringKey NFS_COPY_NAME(coneShapeKey) = {};
NFS_COPY_ALIAS(bss_0092C540, coneShapeKey, 0x0);
NFS_COPY_ALIAS(bss_0092C544, coneShapeKey, 0x4);
NFS_COPY_ALIAS(bss_0092C548, coneShapeKey, 0x8);
NFS_COPY_ALIAS(bss_0092C54C, coneShapeKey, 0xc);

NFS_COPY_BSS(0x0092C550)
StringKey NFS_COPY_NAME(cylinderShapeKey) = {};
NFS_COPY_ALIAS(bss_0092C550, cylinderShapeKey, 0x0);
NFS_COPY_ALIAS(bss_0092C554, cylinderShapeKey, 0x4);
NFS_COPY_ALIAS(bss_0092C558, cylinderShapeKey, 0x8);
NFS_COPY_ALIAS(bss_0092C55C, cylinderShapeKey, 0xc);

NFS_COPY_BSS(0x0092C628)
StringKey NFS_COPY_NAME(tubeShapeKey) = {};
NFS_COPY_ALIAS(bss_0092C628, tubeShapeKey, 0x0);
NFS_COPY_ALIAS(bss_0092C62C, tubeShapeKey, 0x4);
NFS_COPY_ALIAS(bss_0092C630, tubeShapeKey, 0x8);
NFS_COPY_ALIAS(bss_0092C634, tubeShapeKey, 0xc);

}  // namespace nfs::attrib

namespace nfs::copy {

}  // namespace nfs::copy
