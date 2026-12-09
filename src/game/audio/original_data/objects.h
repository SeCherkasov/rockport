// The objects of the copy of the original's data owned by `audio`, by
// name: one `extern` declaration per label, of the type its definition has
// in bss.cpp, data.cpp, rdata.cpp, in `nfs::copy`. Code names an object
// here instead of its address in the original: `::nfs::copy::data_008EB1A8`
// for the whole object read with its own type, `NFS_AT(data_008EB290, 0x14)`
// for its address plus an offset (core/original.h). The definitions include
// this header, so a declaration that drifts from its definition does not
// compile. Written by scratchpad/item3/gen_copy.py.
#pragma once

#include "core/original_data/location.h"
#include "game/audio/legacy/csis_handle.h"
#include "game/audio/registry/audio_factory_tag.h"
#include "core/original_data/copy.h"
#include "game/anim/original_data/objects.h"

namespace nfs::copy {

struct AudioGroupRegistryFlagStorage {
    uint8_t open;
    uint8_t suspended;
    uint8_t unk_02[2];
};
static_assert(sizeof(AudioGroupRegistryFlagStorage) == 4);
static_assert(offsetof(AudioGroupRegistryFlagStorage, open) == 0);
static_assert(offsetof(AudioGroupRegistryFlagStorage, suspended) == 1);

extern AudioGroupRegistryFlagStorage group_009C2974 __asm__("group_009C2974");

extern NfsPtr bss_009C29B0 __asm__("bss_009C29B0");
// Csis lookup descriptors compare registry_tag at +4 and entry_tag at +6
// (original 0x0083125E/0x00831283 and 0x0083134D/0x00831372). On a hit,
// the corresponding eight-byte handle receives the runtime table entry at +0
// and its raw DWORD value at +4 (0x008312F0/0x008312F5, 0x008313DF/0x008313E4).
// value also holds the constructor sentinel -3, so it is not a pointer.
struct __attribute__((packed)) Bss_00911814 {
    uint32_t unk_00;
    uint8_t unk_04[12];
};
struct __attribute__((packed)) Bss_00911E98 {
    uint8_t field_00;
    uint8_t unk_01[3];
};
struct __attribute__((packed)) Bss_00911E9C {
    char text[32];
};
struct __attribute__((packed)) Bss_00911EC0 {
    uint8_t field_00;
    uint8_t unk_01[19];
};
struct __attribute__((packed)) Bss_00911ED4 {
    uint32_t field_00[2];
    // Original 0x004D1B21/0x004D1B28 clear these two fixed DWORDs.
    uint32_t field_08[2];
};
using Bss_00911EE4 = uint32_t[3];
struct __attribute__((packed)) Bss_00911F00 {
    uint32_t field_00;
    uint8_t unk_04[12];
};
struct __attribute__((packed)) Bss_00911F10 {
    uint32_t field_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Bss_00911F18 {
    uint32_t field_00;
    uint8_t unk_04[56];
};
struct __attribute__((packed)) Bss_00911F94 {
    uint8_t field_00;
    uint8_t unk_01[3];
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Bss_00911F9C {
    uint8_t field_00;
    uint8_t unk_01[3];
};
struct __attribute__((packed)) Bss_00911FBC {
    NfsPtr field_00;
    uint8_t unk_04[8];
};
struct __attribute__((packed)) Bss_00911FCC {
    uint32_t unk_00;
    uint8_t unk_04[16];
};
struct __attribute__((packed)) Bss_00911FE5 {
    uint8_t field_00;
    uint8_t unk_01[2];
};
struct __attribute__((packed)) Group_00911FE4 {
    uint8_t bss_00911FE4;
    Bss_00911FE5 bss_00911FE5;
};
struct __attribute__((packed)) Bss_00911FFA {
    uint8_t field_00;
    uint8_t unk_01[29];
};
struct __attribute__((packed)) Group_00911FF8 {
    uint8_t bss_00911FF8;
    uint8_t bss_00911FF9;
    Bss_00911FFA bss_00911FFA;
};
struct __attribute__((packed)) Bss_0091205C {
    uint8_t field_00;
    uint8_t unk_01[15];
};
struct __attribute__((packed)) Bss_0091206C {
    uint32_t field_00;
    uint8_t unk_04[8];
};
struct __attribute__((packed)) Bss_0091207C {
    uint32_t field_00;
    uint8_t unk_04[8];
};
struct __attribute__((packed)) Bss_0091208C {
    uint32_t field_00;
    uint8_t unk_04[36];
};
struct __attribute__((packed)) Bss_009120B4 {
    uint32_t field_00;
    uint8_t unk_04[12];
};
struct __attribute__((packed)) Bss_009120C8 {
    NfsPtr field_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Bss_009120D0 {
    uint32_t field_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Bss_009120D8 {
    uint8_t field_00;
    uint8_t unk_01[3];
};
struct __attribute__((packed)) Bss_009120EC {
    uint32_t field_00;
    uint8_t unk_04[16];
};
struct __attribute__((packed)) Bss_00912120 {
    uint32_t field_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Bss_00912138 {
    uint16_t field_00;
    uint8_t unk_02[146];
};
struct __attribute__((packed)) Bss_009121CC {
    uint32_t unk_00;
    uint8_t unk_04[8];
};
// EAXAemsManager: 0x004CD411/0x004D052B release the pointer at +94;
// 0x004CD3C5..0x004CD400 and member 0x004CE820 prove the vector pointers
// at +E0/+E4/+E8. 0x004D0AC9 stores the current bank record pointer at +100.
// 0x004CF9BE stores the vtable; 0x004D05E8..F5 calls +04 with +08.
// 0x004CF9CF/D2 builds the sentinel/count at +A8/+AC. +CC is freed
// by 0x004C692F as a pointer table; +D0 counts its dynamic entries.
// 0x004CF9F9..004CFA26 initializes +D4/+D8/+EC/+F4. +10 is only a
// character prefix (0x004CA6A9); no string capacity is inferred.
// These pointers carry dynamic extents; no fixed pointee lengths are declared.
struct __attribute__((packed)) Bss_00912270 {
    NfsPtr field_00;
    NfsCodePtr field_04;
    NfsPtr field_08;
    uint8_t unk_0C[4];
    char field_10;
    uint8_t unk_11[127];
    int32_t field_90;
    NfsPtr field_94;
    uint32_t field_98;
    int32_t field_9C;
    int32_t field_A0;
    uint32_t unk_A4;
    NfsPtr field_A8;
    uint32_t field_AC;
    uint32_t field_B0;
    uint32_t field_B4;
    uint32_t unk_B8;
    NfsPtr field_BC;
    uint32_t field_C0;
    uint32_t unk_C4;
    uint32_t unk_C8;
    NfsPtr field_CC;
    uint32_t field_D0;
    uint32_t field_D4;
    uint32_t field_D8;
    uint32_t unk_DC;
    NfsPtr field_E0;
    NfsPtr field_E4;
    NfsPtr field_E8;
    uint32_t field_EC;
    int32_t field_F0;
    int32_t field_F4;
    int32_t field_F8;
    NfsPtr field_FC;
    NfsPtr field_100;
    NfsPtr field_104;
    uint32_t field_108;
    uint8_t field_10C;
    uint8_t field_10D;
    uint8_t unk_10E[2];
    uint32_t unk_110[2];
};
struct __attribute__((packed)) Bss_00912398 {
    uint32_t unk_00;
    uint32_t unk_04;
};
struct __attribute__((packed)) Bss_009123E4 {
    uint32_t unk_00;
    uint32_t unk_04;
};
struct __attribute__((packed)) Bss_009123EC_00 {
    uint32_t field_00;
    uint32_t unk_04[89];
};
struct __attribute__((packed)) Bss_009123EC {
    Bss_009123EC_00 field_00[2];
    uint32_t field_2D0;
    uint8_t unk_2D4[344];
};
struct __attribute__((packed)) Bss_00912828 {
    float field_00;
    float field_04;
};
struct __attribute__((packed)) Bss_009142A4 {
    NfsPtr field_00;
    uint32_t unk_04;
};
using Bss_009142AC = uint32_t[2];
struct __attribute__((packed)) Bss_009142B4 {
    uint32_t field_00;
    uint32_t unk_04;
};
using Bss_009142BC = uint32_t[3];
struct __attribute__((packed)) Bss_009142E5 {
    uint8_t field_00;
    uint8_t unk_01[1];
};
struct __attribute__((packed)) Bss_009142E7 {
    uint8_t unk_00;
    uint8_t unk_01[4];
};
struct __attribute__((packed)) Group_009142E4 {
    uint8_t bss_009142E4;
    Bss_009142E5 bss_009142E5;
    Bss_009142E7 bss_009142E7;
};
struct __attribute__((packed)) Bss_009142EC {
    uint8_t unk_00;
    uint8_t unk_01[3];
};
struct __attribute__((packed)) Bss_009142F4 {
    uint32_t field_00;
    uint8_t unk_04[32];
};
struct __attribute__((packed)) Bss_00914318 {
    uint32_t unk_00;
    uint8_t unk_04[8];
};
struct __attribute__((packed)) Bss_00914324 {
    float field_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Bss_00914330 {
    uint32_t unk_00;
    uint8_t unk_04[12];
};
struct __attribute__((packed)) Bss_00914354 {
    uint8_t unk_00;
    uint8_t unk_01[3];
};
struct __attribute__((packed)) Bss_00914360 {
    uint32_t unk_00;
    uint8_t unk_04[8];
};
struct __attribute__((packed)) Bss_0091436C {
    uint32_t unk_00;
    uint8_t unk_04[16];
    uint32_t unk_14;
    uint8_t unk_18[60];
    uint32_t unk_54;
    uint8_t unk_58[56];
};
using Bss_00914414 = uint8_t[8];
struct __attribute__((packed)) Bss_00914424 {
    uint32_t unk_00;
    uint8_t unk_04[8];
};
struct __attribute__((packed)) Bss_00914528 {
    float field_00;
    uint8_t unk_04[12];
    float field_10;
    uint8_t unk_14[4];
};
using Bss_00914540 = uint8_t[4];
struct __attribute__((packed)) Bss_00914548 {
    float field_00;
    uint8_t unk_04[12];
    float field_10;
    uint8_t unk_14[4];
};
struct __attribute__((packed)) Bss_009145B0 {
    NfsPtr field_00;
    NfsPtr tail;
};
struct __attribute__((packed)) Bss_0091474C {
    uint32_t unk_00;
    uint32_t unk_04;
    uint32_t unk_08;
    NfsPtr field_0C;
    uint32_t unk_10;
    uint32_t unk_14;
    uint32_t unk_18;
};
struct __attribute__((packed)) Bss_009147D4 {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_009147DC {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_009147E4 {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_009147EC {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_009147F4 {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_009147FC {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_00914804 {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_0091480C {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_00914814 {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_0091481C {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_00914824 {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_0091482C {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_00914834 {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_0091483C {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_00914844 {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_0091484C {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_00914854 {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_0091485C {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_00914864 {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_0091486C {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_00914874 {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_0091487C {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_00914884 {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_0091488C {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_00914894 {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_0091489C {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_009148A4 {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_009148AC {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_009148B4 {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_009148BC {
    NfsPtr field_00;
    NfsPtr tail;
};
struct __attribute__((packed)) Bss_009148C4 {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_009148CC {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_009148D4 {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_009148F8 {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_0091491C {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_00914924 {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_00914934 {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_0091493C {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_00914944 {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_0091494C {
    NfsPtr field_00;
    NfsPtr tail;
    uint8_t unk_08[4];
};
struct __attribute__((packed)) Bss_00914A28 {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_00914A30 {
    uint32_t unk_00;
    uint32_t unk_04;
    uint32_t unk_08;
    NfsPtr field_0C;
    uint32_t unk_10;
    uint32_t unk_14;
    uint32_t unk_18;
};
struct __attribute__((packed)) Bss_00914A4C {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_00914A54 {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_00914A7C {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_00914A84 {
    uint32_t unk_00;
    uint32_t unk_04;
    uint32_t unk_08;
    NfsPtr field_0C;
    uint32_t unk_10;
    uint32_t unk_14;
    uint32_t unk_18;
};
struct __attribute__((packed)) Bss_00914AB8 {
    uint8_t field_00;
    uint8_t unk_01[3];
};
struct __attribute__((packed)) Bss_00914AE8 {
    uint32_t unk_00;
    uint8_t unk_04[8];
};
struct __attribute__((packed)) Bss_009260A8 {
    uint32_t unk_00;
    uint8_t unk_04[6];
};
struct __attribute__((packed)) Bss_009260B2 {
    uint8_t unk_00;
    uint8_t unk_01[5];
};
struct __attribute__((packed)) Group_009260A8 {
    Bss_009260A8 bss_009260A8;
    Bss_009260B2 bss_009260B2;
};
struct __attribute__((packed)) Bss_0099221C {
    uint32_t unk_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Bss_00992224 {
    uint32_t unk_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Bss_0099223C {
    uint8_t unk_00;
    uint8_t unk_01[3];
};
struct __attribute__((packed)) Bss_00992260 {
    uint16_t field_00;
    uint8_t unk_02[2];
};
struct __attribute__((packed)) Bss_00992264 {
    uint16_t unk_00;
    uint8_t unk_02[6];
};
struct __attribute__((packed)) Bss_009922AC {
    uint32_t unk_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Bss_009922B4 {
    uint32_t field_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Bss_0099230C {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_00992324 {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_0099233C {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_00992344 {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_00992364 {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_00992374 {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_0099238C {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_0099239C {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_009923AC {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_009923B4 {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_009923CC {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_009923D4 {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_009923E4 {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_009923FC {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_0099241C {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_00992444 {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_0099245C {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_00992464 {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_0099247C {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_009924C4 {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_009924CC {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_009924E4 {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_009924F4 {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_009924FC {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_00992504 {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_0099250C {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_00992514 {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_00992524 {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_0099252C {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_0099254C {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_00992554 {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_00992564 {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_0099256C {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_00992574 {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_0099257C {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_0099258C {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_00992594 {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_0099259C {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_009925A4 {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_009925CC {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_009925F4 {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_0099261C {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_00992624 {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_0099262C {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_0099263C {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_00992644 {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_0099264C {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_0099265C {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_0099266C {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_00992680 {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_00992690 {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_009926A0 {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_009926B0 {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_009926B8 {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_009926F4 {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_00992700 {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_00992710 {
    uint32_t unk_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Bss_00993C44 {
    uint32_t unk_00;
    uint32_t unk_04;
    NfsPtr field_08;
    NfsPtr field_0C;
    uint32_t unk_10;
};
struct __attribute__((packed)) Bss_00993C60 {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_00993C68 {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_00993C78 {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_00993C90 {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_00993CA8 {
    NfsPtr entry;
    uint32_t value;
};
struct __attribute__((packed)) Bss_00993CC0 {
    NfsPtr entry;
    uint32_t value;
};
// Physical message prefix used by the variadic formatter at 0x006FF43F.
// Its storage size is not an output bound or a NUL invariant.
struct __attribute__((packed)) Bss_00993CD8 {
    char text_prefix[548];
};
static_assert(sizeof(Bss_00993CD8) == 0x224);
static_assert(offsetof(Bss_00993CD8, text_prefix) == 0x00);
struct __attribute__((packed)) Bss_00993F08 {
    uint32_t unk_00;
    uint32_t unk_04;
    uint32_t unk_08;
    uint32_t unk_0C;
    uint8_t field_10;
    uint8_t unk_11[1];
    uint16_t unk_12;
};
struct __attribute__((packed)) Bss_00993F24 {
    uint8_t unk_00;
    uint8_t unk_01[3];
};
struct __attribute__((packed)) Bss_00993F28 {
    float field_00;
    float field_04;
    float field_08;
};
struct __attribute__((packed)) Bss_009B089C {
    uint32_t unk_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Bss_009C1AC0 {
    uint8_t unk_00;
    uint8_t unk_01[3];
};
struct __attribute__((packed)) Bss_009C1AC8 {
    uint8_t unk_00;
    uint8_t unk_01[3];
};
struct __attribute__((packed)) Bss_009C1AFC {
    uint32_t unk_00;
    uint8_t unk_04[8];
};
struct __attribute__((packed)) Bss_009C1B08 {
    uint8_t unk_00;
    uint8_t unk_01[3];
};
struct __attribute__((packed)) Bss_009C1B0C {
    uint32_t unk_00;
    uint8_t unk_04[24];
};
struct __attribute__((packed)) Bss_009C1B30 {
    uint16_t unk_00;
    uint8_t unk_02[2];
};
struct __attribute__((packed)) Bss_009C1B34 {
    uint32_t unk_00;
    uint8_t unk_04[24];
};
struct __attribute__((packed)) Bss_009C1B60 {
    uint32_t unk_00;
    uint8_t unk_04[4];
};
using Bss_009C1B68 = uint32_t[32];
struct __attribute__((packed)) Bss_009C1BEC {
    NfsPtr field_00;
    uint8_t unk_04[1];
};
struct __attribute__((packed)) Group_009C1BEC {
    Bss_009C1BEC bss_009C1BEC;
    uint8_t bss_009C1BF1;
    uint8_t bss_009C1BF2;
    uint8_t bss_009C1BF3;
};
struct __attribute__((packed)) Bss_009C1C24 {
    uint8_t unk_00;
    uint8_t unk_01[3];
};
struct __attribute__((packed)) Bss_009C1C2C {
    uint8_t unk_00;
    uint8_t unk_01[3];
};
struct __attribute__((packed)) Bss_009C1C40_04 {
    uint16_t field_00;
    uint16_t field_02;
    uint32_t unk_04;
};
struct __attribute__((packed)) Bss_009C1C40 {
    uint32_t field_00;
    Bss_009C1C40_04 field_04[96];
};
struct __attribute__((packed)) Bss_009C1FD8 {
    uint8_t field_00;
    uint8_t unk_01[3];
};
struct __attribute__((packed)) Bss_009C2012 {
    uint8_t unk_00;
    uint8_t unk_01[1];
};
struct __attribute__((packed)) Group_009C2010 {
    uint8_t bss_009C2010;
    uint8_t bss_009C2011;
    Bss_009C2012 bss_009C2012;
};
struct __attribute__((packed)) Bss_009C2018 {
    uint32_t unk_00;
    uint8_t unk_04[4];
};
inline constexpr unsigned kAudioStartupClearWordCount = 26;
using AudioStartupClearWords = unsigned[kAudioStartupClearWordCount];
struct __attribute__((packed)) Bss_009C21FC {
    NfsPtr field_00;
};
static_assert(sizeof(Bss_009C21FC) == 4);
struct __attribute__((packed)) Bss_009C224C {
    uint32_t unk_00;
    uint8_t unk_04[1];
};
struct __attribute__((packed)) Bss_009C2251 {
    uint8_t unk_00;
    uint8_t unk_01[2];
};
struct __attribute__((packed)) Group_009C224C {
    Bss_009C224C bss_009C224C;
    Bss_009C2251 bss_009C2251;
};
struct __attribute__((packed)) Bss_009C2254 {
    uint32_t unk_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Bss_009C225C {
    uint32_t unk_00;
    uint16_t unk_04[4];
};
struct __attribute__((packed)) Bss_009C22E8 {
    uint32_t unk_00;
    uint32_t unk_04;
};
struct __attribute__((packed)) Bss_009C230C {
    uint32_t unk_00;
    uint32_t unk_04;
};
struct __attribute__((packed)) Bss_009C231A {
    uint8_t unk_00;
    uint8_t unk_01[1];
};
struct __attribute__((packed)) Group_009C2318 {
    uint8_t bss_009C2318;
    uint8_t bss_009C2319;
    Bss_009C231A bss_009C231A;
};
struct __attribute__((packed)) Bss_009C231E {
    uint8_t field_00;
    uint8_t unk_01[1];
};
struct __attribute__((packed)) Group_009C231C {
    uint16_t bss_009C231C;
    Bss_009C231E bss_009C231E;
};
struct __attribute__((packed)) Bss_009C2538 {
    uint8_t field_00;
    uint8_t unk_01[3];
};
struct __attribute__((packed)) Bss_009C2540 {
    uint8_t field_00;
    uint8_t unk_01[3];
};
struct __attribute__((packed)) Bss_009C2544 {
    NfsCodePtr field_00;
    uint8_t unk_04[8];
};
struct __attribute__((packed)) Bss_009C299C {
    uint32_t unk_00;
    uint8_t unk_04[8];
};
struct __attribute__((packed)) Bss_009C29D0 {
    uint8_t unk_00;
    uint8_t unk_01[3];
};
struct __attribute__((packed)) Bss_009C29DE {
    uint8_t unk_00;
    uint8_t unk_01[1];
};
struct __attribute__((packed)) Group_009C29DC {
    uint8_t bss_009C29DC;
    uint8_t bss_009C29DD;
    Bss_009C29DE bss_009C29DE;
};
struct __attribute__((packed)) Bss_009C29E0 {
    uint16_t field_00;
    uint8_t unk_02[2];
};
struct __attribute__((packed)) Bss_009C29F0 {
    uint16_t field_00;
    uint8_t unk_02[2];
};
using Bss_009C29F8 = uint32_t[8];
struct __attribute__((packed)) Bss_009C2BFC {
    uint32_t unk_00;
    uint32_t unk_04;
    uint8_t unk_08[4];
};
struct __attribute__((packed)) Bss_009C2C20 {
    uint32_t unk_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Bss_009C3128 {
    uint16_t field_00;
    uint16_t field_02;
    uint16_t field_04;
    uint16_t field_06;
    uint16_t field_08;
    uint16_t field_0A;
    uint16_t field_0C;
    uint16_t field_0E;
    uint16_t field_10;
    uint16_t field_12;
    uint16_t field_14;
    uint16_t field_16;
    uint16_t field_18;
    uint16_t field_1A;
    uint16_t field_1C;
    uint16_t field_1E;
    uint16_t field_20;
    uint16_t field_22;
    uint16_t field_24;
    uint16_t field_26;
    uint16_t field_28;
    uint16_t field_2A;
    uint16_t field_2C;
    uint16_t field_2E;
    uint16_t field_30;
    uint16_t field_32;
    uint16_t field_34;
    uint16_t field_36;
    uint16_t field_38;
    uint16_t field_3A;
    uint16_t field_3C;
    uint16_t field_3E;
    uint16_t field_40;
    uint16_t field_42;
    uint16_t field_44;
    uint16_t field_46;
    uint16_t field_48;
    uint16_t field_4A;
    uint16_t field_4C;
    uint16_t field_4E;
    uint16_t field_50;
    uint16_t field_52;
    uint16_t field_54;
    uint16_t field_56;
    uint16_t field_58;
    uint16_t field_5A;
    uint16_t field_5C;
    uint16_t field_5E;
    uint16_t field_60;
    uint16_t field_62;
    uint16_t field_64;
    uint16_t field_66;
    uint16_t field_68;
    uint16_t field_6A;
    uint16_t field_6C;
    uint16_t field_6E;
    uint16_t field_70;
    uint16_t field_72;
    uint16_t field_74;
    uint16_t field_76;
    uint16_t field_78;
    uint16_t field_7A;
    uint16_t field_7C;
    uint16_t field_7E;
};
struct __attribute__((packed)) Bss_009C31A8 {
    uint32_t field_00;
    uint8_t unk_04[4];
};
// Audio factory tags are read after the registry node payload is loaded:
// 0x004E5794/0x004E5993 read the packed DWORD; 0x004E57EE reads kind at +2,
// 0x004E582C/0x004E5A00 read factory_flags at +3 and mask its low nibble.
// The low 16 bits remain packed (slot/state bits), without C++ bitfields.
// Registry readers follow descriptor +8 as a parent chain and call +12.
// Separate source owners and the extra bytes beyond that prefix are retained.
using Data_008EE698 = ::nfs::audio::AudioFactoryTag;
using Data_008EE6C8 = ::nfs::audio::AudioFactoryTag;
struct __attribute__((packed)) Data_008EE6E8 {
    uint16_t tag_bits;
    uint8_t kind;
    uint8_t factory_flags;
};
using Data_008EE704 = ::nfs::audio::AudioFactoryTag;
using Data_008EE714 = ::nfs::audio::AudioFactoryTag;
using Data_008EE724 = ::nfs::audio::AudioFactoryTag;
using Data_008EE744 = ::nfs::audio::AudioFactoryTag;
using Data_008EE754 = ::nfs::audio::AudioFactoryTag;
struct __attribute__((packed)) Data_008EE76C {
    uint16_t tag_bits;
    uint8_t kind;
    uint8_t factory_flags;
};
using Data_008EE780 = ::nfs::audio::AudioFactoryTag;
using Data_008EE7A0 = ::nfs::audio::AudioFactoryTag;
using Data_008EE7B0 = ::nfs::audio::AudioFactoryTag;
using Data_008EE7C0 = ::nfs::audio::AudioFactoryTag;
using Data_008EE7D8 = ::nfs::audio::AudioFactoryTag;
using Data_008EEA88 = ::nfs::audio::AudioFactoryTag;
using Data_008EEA98 = ::nfs::audio::AudioFactoryTag;
using Data_008EF9C4 = ::nfs::audio::AudioFactoryTag;
using Data_008EF9D4 = ::nfs::audio::AudioFactoryTag;
using Data_008EF9E4 = ::nfs::audio::AudioFactoryTag;
using Data_008EF9F4 = ::nfs::audio::AudioFactoryTag;
using Data_008EFA04 = ::nfs::audio::AudioFactoryTag;
using Data_008EFA14 = ::nfs::audio::AudioFactoryTag;
using Data_008EFA28 = ::nfs::audio::AudioFactoryTag;
using Data_008EFA40 = ::nfs::audio::AudioFactoryTag;
using Data_008EFA54 = ::nfs::audio::AudioFactoryTag;
struct __attribute__((packed)) Data_008EFA68 {
    uint16_t tag_bits;
    uint8_t kind;
    uint8_t factory_flags;
};
struct __attribute__((packed)) Data_008EFA78 {
    uint16_t tag_bits;
    uint8_t kind;
    uint8_t factory_flags;
};
struct __attribute__((packed)) Data_008EFA8C {
    uint16_t tag_bits;
    uint8_t kind;
    uint8_t factory_flags;
};
using Data_008EFA9C = ::nfs::audio::AudioFactoryTag;
using Data_008EFAAC = ::nfs::audio::AudioFactoryTag;
struct __attribute__((packed)) Data_008EFABC {
    uint16_t tag_bits;
    uint8_t kind;
    uint8_t factory_flags;
};
struct __attribute__((packed)) Data_008EFACC {
    uint16_t tag_bits;
    uint8_t kind;
    uint8_t factory_flags;
};
struct __attribute__((packed)) Data_008EFADC {
    uint16_t tag_bits;
    uint8_t kind;
    uint8_t factory_flags;
};
using Data_008EFAEC = ::nfs::audio::AudioFactoryTag;
using Data_008EFAFC = ::nfs::audio::AudioFactoryTag;
using Data_008EFB0C = ::nfs::audio::AudioFactoryTag;
struct __attribute__((packed)) Data_008EFB2C {
    uint16_t tag_bits;
    uint8_t kind;
    uint8_t factory_flags;
};
using Data_008EFB3C = ::nfs::audio::AudioFactoryTag;
using Data_008EFB4C = ::nfs::audio::AudioFactoryTag;
struct __attribute__((packed)) Data_008EFB5C {
    uint16_t tag_bits;
    uint8_t kind;
    uint8_t factory_flags;
};
struct __attribute__((packed)) Data_008EFB6C {
    uint16_t tag_bits;
    uint8_t kind;
    uint8_t factory_flags;
};
struct __attribute__((packed)) Data_008EFB7C {
    uint16_t tag_bits;
    uint8_t kind;
    uint8_t factory_flags;
};
using Data_008EFB8C = ::nfs::audio::AudioFactoryTag;
using Data_008EFB9C = ::nfs::audio::AudioFactoryTag;
using Data_008EFBAC = ::nfs::audio::AudioFactoryTag;
using Data_008EFBBC = ::nfs::audio::AudioFactoryTag;
using Data_008EFBCC = ::nfs::audio::AudioFactoryTag;
using Data_008EFBDC = ::nfs::audio::AudioFactoryTag;
using Data_008EFBFC = ::nfs::audio::AudioFactoryTag;
using Data_008EFC0C = ::nfs::audio::AudioFactoryTag;
using Data_008EFC1C = ::nfs::audio::AudioFactoryTag;
struct __attribute__((packed)) Data_008EFC2C {
    uint16_t tag_bits;
    uint8_t kind;
    uint8_t factory_flags;
};
struct __attribute__((packed)) Data_008EFC3C {
    uint16_t tag_bits;
    uint8_t kind;
    uint8_t factory_flags;
};
struct __attribute__((packed)) Data_008EFC4C {
    uint16_t tag_bits;
    uint8_t kind;
    uint8_t factory_flags;
};
struct __attribute__((packed)) Data_008EFC70 {
    uint16_t tag_bits;
    uint8_t kind;
    uint8_t factory_flags;
};
using Data_008EFC80 = ::nfs::audio::AudioFactoryTag;
struct __attribute__((packed)) Data_008EFCF4 {
    uint16_t tag_bits;
    uint8_t kind;
    uint8_t factory_flags;
};
using Data_008EFD58 = ::nfs::audio::AudioFactoryTag;
struct __attribute__((packed)) Data_008EFD68 {
    uint16_t tag_bits;
    uint8_t kind;
    uint8_t factory_flags;
};
using Data_008EFD84 = ::nfs::audio::AudioFactoryTag;
using Data_008EFD94 = ::nfs::audio::AudioFactoryTag;
using Data_008EFDA4 = ::nfs::audio::AudioFactoryTag;
using Data_008EFDB4 = ::nfs::audio::AudioFactoryTag;
using Data_008EFDC4 = ::nfs::audio::AudioFactoryTag;
struct __attribute__((packed)) Data_008EFDD4 {
    uint16_t tag_bits;
    uint8_t kind;
    uint8_t factory_flags;
};
using Data_008EFDE4 = ::nfs::audio::AudioFactoryTag;
using Data_008EFDF4 = ::nfs::audio::AudioFactoryTag;
struct __attribute__((packed)) Data_008EE558 {
    uint32_t unk_00;
    uint32_t unk_04;
};
struct __attribute__((packed)) Data_008EE568 {
    uint32_t unk_00;
    uint32_t unk_04;
};
struct __attribute__((packed)) Data_008EE570_00 {
    uint32_t field_00[6];
};
using Data_008EE570 = Data_008EE570_00[3];
struct __attribute__((packed)) Data_008EE5BC {
    uint8_t unk_00;
    uint8_t unk_01[3];
};
struct __attribute__((packed)) Data_008EE650 {
    uint32_t unk_00;
    uint32_t unk_04[6];
};
struct __attribute__((packed)) Data_008EE66C {
    uint32_t unk_00;
    uint32_t unk_04[6];
    ::nfs::audio::AudioFactoryTag factoryTag;
};
static_assert(offsetof(Data_008EE66C, factoryTag) == 0x1c);
struct __attribute__((packed)) Data_008EF9B8 {
    NfsPtr field_00;
    uint8_t unk_04[4];
    NfsCodePtr field_08;
};
struct __attribute__((packed)) Data_008EF9C8 {
    NfsPtr field_00;
    NfsPtr parent;
    NfsCodePtr create;
};
struct __attribute__((packed)) Data_008EF9D8 {
    NfsPtr field_00;
    NfsPtr parent;
    NfsCodePtr create;
};
struct __attribute__((packed)) Data_008EF9E8 {
    NfsPtr field_00;
    NfsPtr parent;
    NfsCodePtr create;
};
struct __attribute__((packed)) Data_008EF9F8 {
    NfsPtr field_00;
    NfsPtr parent;
    NfsCodePtr create;
};
struct __attribute__((packed)) Data_008EFA08 {
    NfsPtr field_00;
    NfsPtr parent;
    NfsCodePtr create;
};
struct __attribute__((packed)) Data_008EFA18 {
    NfsPtr field_00;
    NfsPtr parent;
    NfsCodePtr create;
};
struct __attribute__((packed)) Data_008EFA2C {
    NfsPtr field_00;
    NfsPtr parent;
    NfsCodePtr create;
};
struct __attribute__((packed)) Data_008EFA44 {
    NfsPtr field_00;
    NfsPtr parent;
    NfsCodePtr create;
    uint32_t unk_0C;
};
struct __attribute__((packed)) Data_008EFA58 {
    NfsPtr field_00;
    NfsPtr parent;
    NfsCodePtr create;
};
struct __attribute__((packed)) Data_008EFA6C {
    NfsPtr field_00;
    NfsPtr parent;
    NfsCodePtr create;
};
struct __attribute__((packed)) Data_008EFA7C {
    NfsPtr field_00;
    NfsPtr parent;
    NfsCodePtr create;
    uint32_t unk_0C;
};
struct __attribute__((packed)) Data_008EFA90 {
    NfsPtr field_00;
    NfsPtr parent;
    NfsCodePtr create;
};
struct __attribute__((packed)) Data_008EFAA0 {
    NfsPtr field_00;
    NfsPtr parent;
    NfsCodePtr create;
};
struct __attribute__((packed)) Data_008EFAB0 {
    NfsPtr field_00;
    NfsPtr parent;
    NfsCodePtr create;
};
struct __attribute__((packed)) Data_008EFAC0 {
    NfsPtr field_00;
    NfsPtr parent;
    NfsCodePtr create;
};
struct __attribute__((packed)) Data_008EFAD0 {
    NfsPtr field_00;
    NfsPtr parent;
    NfsCodePtr create;
};
struct __attribute__((packed)) Data_008EFAE0 {
    NfsPtr field_00;
    NfsPtr parent;
    NfsCodePtr create;
};
struct __attribute__((packed)) Data_008EFAF0 {
    NfsPtr field_00;
    NfsPtr parent;
    NfsCodePtr create;
};
struct __attribute__((packed)) Data_008EFB00 {
    NfsPtr field_00;
    NfsPtr parent;
    NfsCodePtr create;
};
struct __attribute__((packed)) Data_008EFB10 {
    NfsPtr field_00;
    NfsPtr parent;
    NfsCodePtr create;
    uint32_t unk_0C[4];
};
struct __attribute__((packed)) Data_008EFB30 {
    NfsPtr field_00;
    NfsPtr parent;
    NfsCodePtr create;
};
struct __attribute__((packed)) Data_008EFB40 {
    NfsPtr field_00;
    NfsPtr parent;
    NfsCodePtr create;
};
struct __attribute__((packed)) Data_008EFB50 {
    NfsPtr field_00;
    NfsPtr parent;
    NfsCodePtr create;
};
struct __attribute__((packed)) Data_008EFB60 {
    NfsPtr field_00;
    NfsPtr parent;
    NfsCodePtr create;
};
struct __attribute__((packed)) Data_008EFB70 {
    NfsPtr field_00;
    NfsPtr parent;
    NfsCodePtr create;
};
struct __attribute__((packed)) Data_008EFB80 {
    NfsPtr field_00;
    NfsPtr parent;
    NfsCodePtr create;
};
struct __attribute__((packed)) Data_008EFB90 {
    NfsPtr field_00;
    NfsPtr parent;
    NfsCodePtr create;
};
struct __attribute__((packed)) Data_008EFBA0 {
    NfsPtr field_00;
    NfsPtr parent;
    NfsCodePtr create;
};
struct __attribute__((packed)) Data_008EFBB0 {
    NfsPtr field_00;
    NfsPtr parent;
    NfsCodePtr create;
};
struct __attribute__((packed)) Data_008EFBC0 {
    NfsPtr field_00;
    NfsPtr parent;
    NfsCodePtr create;
};
struct __attribute__((packed)) Data_008EFBD0 {
    NfsPtr field_00;
    NfsPtr parent;
    NfsCodePtr create;
};
struct __attribute__((packed)) Data_008EFBE0 {
    NfsPtr field_00;
    NfsPtr parent;
    NfsCodePtr create;
    ::nfs::audio::AudioFactoryTag factoryTag;
};
static_assert(offsetof(Data_008EFBE0, factoryTag) == 0xc);
struct __attribute__((packed)) Data_008EFBF0 {
    NfsPtr field_00[2];
    NfsCodePtr field_08;
};
struct __attribute__((packed)) Data_008EFC00 {
    NfsPtr field_00;
    NfsPtr parent;
    NfsCodePtr create;
};
struct __attribute__((packed)) Data_008EFC10 {
    NfsPtr field_00;
    NfsPtr parent;
    NfsCodePtr create;
};
struct __attribute__((packed)) Data_008EFC20 {
    NfsPtr field_00;
    NfsPtr parent;
    NfsCodePtr create;
};
struct __attribute__((packed)) Data_008EFC30 {
    NfsPtr field_00;
    NfsPtr parent;
    NfsCodePtr create;
};
struct __attribute__((packed)) Data_008EFC40 {
    NfsPtr field_00;
    NfsPtr parent;
    NfsCodePtr create;
};
struct __attribute__((packed)) Data_008EFC50 {
    NfsPtr field_00;
    NfsPtr parent;
    NfsCodePtr create;
};
struct __attribute__((packed)) Data_008EFC74 {
    NfsPtr field_00;
    NfsPtr parent;
    NfsCodePtr create;
};
struct __attribute__((packed)) Data_008EFC84 {
    NfsPtr field_00;
    NfsPtr parent;
    NfsCodePtr create;
};
using Data_008EFC90 = uint32_t[12];
using Data_008EFCC0 = NfsPtr[12];
struct __attribute__((packed)) Data_008EFCF8 {
    NfsPtr field_00;
    NfsPtr parent;
    NfsCodePtr create;
};
struct __attribute__((packed)) Data_008EFD04 {
    int32_t field_00;
    ::nfs::audio::AudioFactoryTag factoryTag;
};
static_assert(offsetof(Data_008EFD04, factoryTag) == 0x4);
struct __attribute__((packed)) Data_008EFD0C {
    NfsPtr field_00[2];
    NfsCodePtr field_08;
};
static_assert(sizeof(Data_008EFD0C) == 0x0c);
struct __attribute__((packed)) Data_008EFD5C {
    NfsPtr field_00;
    NfsPtr parent;
    NfsCodePtr create;
};
struct __attribute__((packed)) Data_008EFD6C {
    NfsPtr field_00;
    NfsPtr parent;
    NfsCodePtr create;
};
struct __attribute__((packed)) Data_008EFD80 {
    uint8_t unk_00;
    uint8_t unk_01[3];
};
struct __attribute__((packed)) Data_008EFD88 {
    NfsPtr field_00;
    NfsPtr parent;
    NfsCodePtr create;
};
struct __attribute__((packed)) Data_008EFD98 {
    NfsPtr field_00;
    NfsPtr parent;
    NfsCodePtr create;
};
struct __attribute__((packed)) Data_008EFDA8 {
    NfsPtr field_00;
    NfsPtr parent;
    NfsCodePtr create;
};
struct __attribute__((packed)) Data_008EFDB8 {
    NfsPtr field_00;
    NfsPtr parent;
    NfsCodePtr create;
};
struct __attribute__((packed)) Data_008EFDC8 {
    NfsPtr field_00;
    NfsPtr parent;
    NfsCodePtr create;
};
struct __attribute__((packed)) Data_008EFDD8 {
    NfsPtr field_00;
    NfsPtr parent;
    NfsCodePtr create;
};
struct __attribute__((packed)) Data_008EFDE8 {
    NfsPtr field_00;
    NfsPtr parent;
    NfsCodePtr create;
};
struct __attribute__((packed)) Data_008EFDF8 {
    NfsPtr field_00;
    NfsPtr parent;
    NfsCodePtr create;
    uint32_t unk_0C[2];
    NfsPtr field_14;
};
struct __attribute__((packed)) Data_008F0230 {
    const char* name;
    uint16_t registry_tag;
    uint16_t entry_tag;
};
struct __attribute__((packed)) Data_008F0238 {
    const char* name;
    uint16_t registry_tag;
    uint16_t entry_tag;
};
struct __attribute__((packed)) Data_008F0240 {
    const char* name;
    uint16_t registry_tag;
    uint16_t entry_tag;
};
struct __attribute__((packed)) Data_008F0248 {
    const char* name;
    uint16_t registry_tag;
    uint16_t entry_tag;
};
struct __attribute__((packed)) Data_008F0250 {
    const char* name;
    uint16_t registry_tag;
    uint16_t entry_tag;
};
struct __attribute__((packed)) Data_008F0258 {
    const char* name;
    uint16_t registry_tag;
    uint16_t entry_tag;
};
struct __attribute__((packed)) Data_008F0260 {
    const char* name;
    uint16_t registry_tag;
    uint16_t entry_tag;
};
struct __attribute__((packed)) Data_008F0268 {
    const char* name;
    uint16_t registry_tag;
    uint16_t entry_tag;
};
struct __attribute__((packed)) Data_008F0270 {
    const char* name;
    uint16_t registry_tag;
    uint16_t entry_tag;
};
struct __attribute__((packed)) Data_008F0278 {
    const char* name;
    uint16_t registry_tag;
    uint16_t entry_tag;
};
struct __attribute__((packed)) Data_008F0280 {
    const char* name;
    uint16_t registry_tag;
    uint16_t entry_tag;
};
struct __attribute__((packed)) Data_008F0288 {
    const char* name;
    uint16_t registry_tag;
    uint16_t entry_tag;
};
struct __attribute__((packed)) Data_008F0290 {
    const char* name;
    uint16_t registry_tag;
    uint16_t entry_tag;
};
struct __attribute__((packed)) Data_008F0298 {
    const char* name;
    uint16_t registry_tag;
    uint16_t entry_tag;
};
struct __attribute__((packed)) Data_008F02A0 {
    const char* name;
    uint16_t registry_tag;
    uint16_t entry_tag;
};
struct __attribute__((packed)) Data_008F02A8 {
    const char* name;
    uint16_t registry_tag;
    uint16_t entry_tag;
};
struct __attribute__((packed)) Data_008F02B0 {
    const char* name;
    uint16_t registry_tag;
    uint16_t entry_tag;
};
struct __attribute__((packed)) Data_008F02B8 {
    const char* name;
    uint16_t registry_tag;
    uint16_t entry_tag;
};
struct __attribute__((packed)) Data_008F02C0 {
    const char* name;
    uint16_t registry_tag;
    uint16_t entry_tag;
};
struct __attribute__((packed)) Data_008F02C8 {
    const char* name;
    uint16_t registry_tag;
    uint16_t entry_tag;
};
struct __attribute__((packed)) Data_008F02D0 {
    const char* name;
    uint16_t registry_tag;
    uint16_t entry_tag;
};
struct __attribute__((packed)) Data_008F02D8 {
    const char* name;
    uint16_t registry_tag;
    uint16_t entry_tag;
};
struct __attribute__((packed)) Data_008F02E0 {
    const char* name;
    uint16_t registry_tag;
    uint16_t entry_tag;
};
struct __attribute__((packed)) Data_008F02E8 {
    const char* name;
    uint16_t registry_tag;
    uint16_t entry_tag;
};
struct __attribute__((packed)) Data_008F02F0 {
    const char* name;
    uint16_t registry_tag;
    uint16_t entry_tag;
};
struct __attribute__((packed)) Data_008F02F8 {
    const char* name;
    uint16_t registry_tag;
    uint16_t entry_tag;
};
struct __attribute__((packed)) Data_008F0300 {
    const char* name;
    uint16_t registry_tag;
    uint16_t entry_tag;
};
struct __attribute__((packed)) Data_008F0308 {
    const char* name;
    uint16_t registry_tag;
    uint16_t entry_tag;
};
struct __attribute__((packed)) Data_008F0310 {
    const char* name;
    uint16_t registry_tag;
    uint16_t entry_tag;
};
struct __attribute__((packed)) Data_008F0318 {
    const char* name;
    uint16_t registry_tag;
    uint16_t entry_tag;
};
struct __attribute__((packed)) Data_008F0320 {
    const char* name;
    uint16_t registry_tag;
    uint16_t entry_tag;
};
struct __attribute__((packed)) Data_008F0328 {
    const char* name;
    uint16_t registry_tag;
    uint16_t entry_tag;
};
struct __attribute__((packed)) Data_008F0330 {
    const char* name;
    uint16_t registry_tag;
    uint16_t entry_tag;
};
struct __attribute__((packed)) Data_008F0338 {
    const char* name;
    uint16_t registry_tag;
    uint16_t entry_tag;
};
struct __attribute__((packed)) Data_008F0340 {
    const char* name;
    uint16_t registry_tag;
    uint16_t entry_tag;
};
struct __attribute__((packed)) Data_008F0348 {
    const char* name;
    uint16_t registry_tag;
    uint16_t entry_tag;
};
struct __attribute__((packed)) Data_008F0350 {
    const char* name;
    uint16_t registry_tag;
    uint16_t entry_tag;
};
struct __attribute__((packed)) Data_008F0358 {
    const char* name;
    uint16_t registry_tag;
    uint16_t entry_tag;
};
struct __attribute__((packed)) Data_008F0360 {
    const char* name;
    uint16_t registry_tag;
    uint16_t entry_tag;
};
struct __attribute__((packed)) Data_008F0368 {
    const char* name;
    uint16_t registry_tag;
    uint16_t entry_tag;
};
struct __attribute__((packed)) Data_008F0370 {
    const char* name;
    uint16_t registry_tag;
    uint16_t entry_tag;
};
struct __attribute__((packed)) Data_008F0378 {
    const char* name;
    uint16_t registry_tag;
    uint16_t entry_tag;
    uint32_t unk_08[5];
};
struct __attribute__((packed)) Data_008F0394 {
    NfsPtr field_00[8];
    uint32_t unk_20[10];
};
struct __attribute__((packed)) Data_008F2268 {
    char field_00[9];
    uint8_t unk_09[23];
};
struct __attribute__((packed)) Data_009020A0 {
    float field_00;
    uint8_t unk_04[4];
};
using Data_0090BB90 = NfsCodePtr[12];
using Data_0090BBC0 = NfsCodePtr[12];
using Data_0090C540 = uint32_t[10];
using Data_0090C568 = uint32_t[10];
struct __attribute__((packed)) Data_0090D1E1 {
    uint8_t field_00;
    uint8_t unk_01[2];
};
struct __attribute__((packed)) Group_0090D1E0 {
    uint8_t data_0090D1E0;
    Data_0090D1E1 data_0090D1E1;
};
struct __attribute__((packed)) Data_0090D1E4 {
    uint8_t field_00;
    uint8_t unk_01[3];
};
using Data_0090D250 = uint32_t[8];
struct __attribute__((packed)) Data_0090D284 {
    uint8_t unk_00[3];
    char field_03[62];
    uint8_t unk_41[3];
};
using Data_0090D334 = NfsPtr[9];
using Data_0090D4E4 = NfsPtr[3];
struct __attribute__((packed)) Data_0090DB20 {
    uint8_t unk_00;
    uint8_t unk_01[3];
};
struct __attribute__((packed)) Rdata_008948F8 {
    char field_00[19];
    uint8_t field_13;
};
struct __attribute__((packed)) Rdata_008954E0 {
    char field_00[16];
    uint32_t unk_10;
};
struct __attribute__((packed)) Rdata_0089567C {
    char field_00[25];
    uint8_t unk_19[3];
};
struct __attribute__((packed)) Rdata_00895698 {
    char field_00[23];
    uint8_t unk_17[1];
    uint32_t unk_18;
};
using Rdata_008956B4 = char[8];
using Rdata_008956BC = char[8];
struct __attribute__((packed)) Rdata_008959E8 {
    NfsCodePtr field_00[19];
    uint8_t unk_4C[4];
};
struct __attribute__((packed)) Rdata_00895BB0 {
    NfsCodePtr field_00[19];
    uint8_t unk_4C[4];
};
struct __attribute__((packed)) Rdata_00895DD8 {
    char field_00[23];
    uint8_t unk_17[1];
};
using Rdata_00895DF0 = NfsCodePtr[19];
using Rdata_00895EF0 = char[32];
struct __attribute__((packed)) Rdata_00895F30 {
    NfsCodePtr field_00[19];
    uint8_t unk_4C[4];
};
using Rdata_00895F80 = NfsCodePtr[19];
struct __attribute__((packed)) Rdata_00896364_00 {
    uint32_t unk_00;
    uint32_t unk_04;
};
using Rdata_00896364 = Rdata_00896364_00[4];
struct __attribute__((packed)) Rdata_00896384 {
    float field_00;
    uint32_t unk_04[25];
};
using Rdata_00896408 = float[4];
using Rdata_00896418 = uint32_t[5];
struct __attribute__((packed)) Rdata_00896444 {
    float field_00;
    uint8_t unk_04[3];
};
struct __attribute__((packed)) Rdata_0089644B {
    uint8_t unk_00;
    float field_01;
    uint32_t unk_05;
};
struct __attribute__((packed)) Group_00896444 {
    Rdata_00896444 rdata_00896444;
    Rdata_0089644B rdata_0089644B;
};
struct __attribute__((packed)) Rdata_00896454 {
    float field_00;
    uint32_t unk_04[6];
};
struct __attribute__((packed)) Rdata_00896470 {
    float field_00;
    uint32_t unk_04[3];
};
struct __attribute__((packed)) Rdata_00896484 {
    float field_00;
    uint32_t unk_04[6];
};
struct __attribute__((packed)) Rdata_008964A8 {
    float field_00[5];
    uint8_t unk_14[3];
};
struct __attribute__((packed)) Rdata_008964BF {
    char field_00[6];
    uint8_t unk_06[3];
    uint32_t unk_09;
};
struct __attribute__((packed)) Group_008964A8 {
    Rdata_008964A8 rdata_008964A8;
    Rdata_008964BF rdata_008964BF;
};
struct __attribute__((packed)) Rdata_008964CC {
    float field_00;
    uint32_t unk_04;
};
struct __attribute__((packed)) Rdata_008964D4 {
    float field_00[5];
    uint8_t unk_14[2];
};
struct __attribute__((packed)) Rdata_008964EA {
    char field_00[7];
    uint8_t unk_07[3];
    uint32_t unk_0A;
};
struct __attribute__((packed)) Group_008964D4 {
    Rdata_008964D4 rdata_008964D4;
    Rdata_008964EA rdata_008964EA;
};
struct __attribute__((packed)) Rdata_00896500 {
    float field_00[5];
    uint8_t unk_14[3];
};
struct __attribute__((packed)) Rdata_00896517 {
    char field_00[6];
    uint8_t unk_06[3];
    uint32_t unk_09;
};
struct __attribute__((packed)) Group_00896500 {
    Rdata_00896500 rdata_00896500;
    Rdata_00896517 rdata_00896517;
};
using Rdata_00896524 = float[9];
struct __attribute__((packed)) Rdata_0089654C {
    float field_00;
    uint32_t unk_04[3];
};
struct __attribute__((packed)) Rdata_0089655C {
    float field_00;
    uint32_t unk_04;
};
struct __attribute__((packed)) Rdata_00896564 {
    float field_00;
    char field_04[18];
    uint8_t unk_16[2];
};
struct __attribute__((packed)) Rdata_00896710 {
    char field_00[14];
    uint8_t unk_0E[2];
};
using Rdata_00896720 = char[16];
struct __attribute__((packed)) Rdata_00896730 {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_00896740 {
    char field_00[14];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_00896750 {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_00896760 {
    char field_00[14];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_00896770 {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_0089677C {
    char field_00[17];
    uint8_t unk_11[3];
};
struct __attribute__((packed)) Rdata_00896790 {
    char field_00[14];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_008967A0 {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_008967AC {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_008967BC {
    char field_00[14];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_008967CC {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_008967D4 {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_00896800 {
    char field_00[18];
    uint8_t unk_12[2];
};
using Rdata_00896828 = NfsCodePtr[6];
using Rdata_00896860 = NfsCodePtr[6];
struct __attribute__((packed)) Rdata_0089689C {
    char field_00[21];
    uint8_t unk_15[3];
};
struct __attribute__((packed)) Rdata_008968B4 {
    char field_00[22];
    uint8_t unk_16[2];
};
struct __attribute__((packed)) Rdata_008968CC {
    char field_00[22];
    uint8_t unk_16[2];
};
using Rdata_008968E4 = char[16];
struct __attribute__((packed)) Rdata_008968F4 {
    char field_00[19];
    uint8_t unk_13[1];
};
using Rdata_00896908 = char[16];
struct __attribute__((packed)) Rdata_00896918 {
    char field_00[17];
    uint8_t unk_11[3];
};
struct __attribute__((packed)) Rdata_0089692C {
    char field_00[18];
    uint8_t unk_12[2];
};
struct __attribute__((packed)) Rdata_00896940 {
    char field_00[26];
    uint8_t unk_1A[2];
};
using Rdata_0089695C = char[24];
using Rdata_00896974 = char[24];
using Rdata_0089698C = char[20];
struct __attribute__((packed)) Rdata_008969A0 {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_008969D0 {
    char field_00[5];
    uint8_t unk_05[3];
};
using Rdata_008969D8 = char[8];
using Rdata_008969E0 = char[8];
struct __attribute__((packed)) Rdata_008969E8 {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_008969F0 {
    char field_00[19];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_00896A04 {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_00896A14 {
    NfsCodePtr field_00[18];
    uint8_t unk_48[4];
};
using Rdata_00896A60 = NfsCodePtr[21];
using Rdata_00896AC0 = NfsCodePtr[5];
using Rdata_00896AF0 = NfsCodePtr[26];
using Rdata_00896B5C = NfsCodePtr[26];
using Rdata_00896BF0 = NfsCodePtr[22];
struct __attribute__((packed)) Rdata_00896C5C {
    float field_00;
    NfsCodePtr field_04;
};
struct __attribute__((packed)) Rdata_00896C7C {
    char field_00[7];
    uint8_t unk_07[1];
};
using Rdata_00896C84 = NfsCodePtr[13];
using Rdata_00896CBC = NfsCodePtr[27];
using Rdata_00896D2C = NfsCodePtr[14];
using Rdata_00896D74 = NfsCodePtr[13];
using Rdata_00896DB8 = NfsCodePtr[13];
struct __attribute__((packed)) Rdata_00896DEC {
    char field_00[15];
    uint8_t unk_0F[1];
};
using Rdata_00896DFC = NfsCodePtr[31];
using Rdata_00896E84 = char[16];
struct __attribute__((packed)) Rdata_00896E94 {
    char field_00[10];
    uint8_t unk_0A[2];
};
using Rdata_00896EA0 = NfsCodePtr[53];
struct __attribute__((packed)) Rdata_00896F74 {
    char field_00[11];
    uint8_t unk_0B[1];
};
using Rdata_00896F80 = NfsCodePtr[7];
struct __attribute__((packed)) Rdata_00896F9C {
    char field_00[9];
    uint8_t unk_09[3];
};
using Rdata_00896FA8 = NfsCodePtr[64];
struct __attribute__((packed)) Rdata_008970AC {
    float field_00;
    NfsCodePtr field_04[3];
};
struct __attribute__((packed)) Rdata_008970D8 {
    float field_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Rdata_008970F8 {
    NfsCodePtr field_00[17];
    uint8_t unk_44[4];
};
using Rdata_00897140 = NfsCodePtr[17];
using Rdata_00897248 = char[24];
struct __attribute__((packed)) Rdata_00897260 {
    char field_00[19];
    uint8_t field_13;
};
struct __attribute__((packed)) Rdata_00897274 {
    char field_00[14];
    uint8_t field_0E;
    uint8_t field_0F;
};
struct __attribute__((packed)) Rdata_00897298 {
    char field_00[17];
    uint8_t field_11;
    uint8_t field_12;
    uint8_t field_13;
};
struct __attribute__((packed)) Rdata_008972AC {
    char field_00[21];
    uint8_t field_15;
    uint8_t field_16;
    uint8_t field_17;
};
struct __attribute__((packed)) Rdata_008972C4 {
    char field_00[19];
    uint8_t field_13;
};
struct __attribute__((packed)) Rdata_008972D8 {
    char field_00[11];
    uint8_t field_0B;
};
using Rdata_008972E4 = char[16];
struct __attribute__((packed)) Rdata_008972F4 {
    char field_00[14];
    uint8_t field_0E;
    uint8_t field_0F;
};
struct __attribute__((packed)) Rdata_00897304 {
    char field_00[18];
    uint8_t field_12;
    uint8_t field_13;
};
struct __attribute__((packed)) Rdata_0089733C {
    char field_00[22];
    uint8_t field_16;
    uint8_t field_17;
};
struct __attribute__((packed)) Rdata_008973C8 {
    char field_00[22];
    uint8_t field_16;
    uint8_t field_17;
};
struct __attribute__((packed)) Rdata_00897438 {
    char field_00[21];
    uint8_t field_15;
    uint8_t field_16;
    uint8_t field_17;
};
struct __attribute__((packed)) Rdata_00897474 {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_00897480 {
    char field_00[19];
    uint8_t unk_13[1];
};
using Rdata_00897494 = NfsCodePtr[5];
using Rdata_008974AC = NfsCodePtr[14];
struct __attribute__((packed)) Rdata_008974E4 {
    char field_00[13];
    uint8_t unk_0D[7];
};
struct __attribute__((packed)) Rdata_008974F8 {
    NfsCodePtr field_00[17];
    uint8_t unk_44[4];
};
struct __attribute__((packed)) Rdata_00897540 {
    NfsCodePtr field_00[17];
    uint8_t unk_44[4];
};
using Rdata_00897588 = NfsCodePtr[53];
struct __attribute__((packed)) Rdata_0089765C {
    char field_00[14];
    uint8_t unk_0E[2];
    NfsCodePtr field_10;
};
using Rdata_00897708 = char[16];
struct __attribute__((packed)) Rdata_00897718 {
    char field_00[23];
    uint8_t field_17;
};
using Rdata_00897740 = NfsCodePtr[4];
struct __attribute__((packed)) Rdata_008978FC {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_00897908 {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_00897918 {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_00897928 {
    char field_00[15];
    uint8_t unk_0F[1];
    NfsCodePtr field_10;
};
struct __attribute__((packed)) Rdata_0089793C {
    char field_00[13];
    uint8_t field_0D;
    uint8_t field_0E;
    uint8_t field_0F;
};
struct __attribute__((packed)) Rdata_0089794C {
    char field_00[22];
    uint8_t unk_16[2];
};
struct __attribute__((packed)) Rdata_00897964 {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_00897980 {
    char field_00[19];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_00897A54 {
    char field_00[14];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_00897A64 {
    char field_00[14];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_00897A74 {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_00897A80 {
    char field_00[31];
    uint8_t unk_1F[1];
};
struct __attribute__((packed)) Rdata_00897AA0 {
    char field_00[31];
    uint8_t unk_1F[1];
};
struct __attribute__((packed)) Rdata_00897AC0 {
    char field_00[31];
    uint8_t unk_1F[1];
};
using Rdata_00897AE0 = char[28];
struct __attribute__((packed)) Rdata_00897AFC {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_00897B0C {
    char field_00[21];
    uint8_t unk_15[3];
};
struct __attribute__((packed)) Rdata_00897B24 {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_00897B34 {
    char field_00[17];
    uint8_t unk_11[3];
};
using Rdata_00897B48 = char[12];
struct __attribute__((packed)) Rdata_00897B54 {
    char field_00[17];
    uint8_t unk_11[3];
};
using Rdata_00897B68 = char[16];
using Rdata_00897B78 = char[20];
struct __attribute__((packed)) Rdata_00897B8C {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_00897B98 {
    char field_00[9];
    uint8_t unk_09[3];
};
using Rdata_00897BA4 = char[8];
struct __attribute__((packed)) Rdata_00897BAC {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_00897BB8 {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_00897BC4 {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_00897BD4 {
    char field_00[14];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_00897BE4 {
    char field_00[13];
    uint8_t unk_0D[3];
};
using Rdata_00897BF4 = char[8];
using Rdata_00897BFC = char[16];
struct __attribute__((packed)) Rdata_00897C0C {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_00897C1C {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_00897C28 {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_00897C34 {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_00897C40 {
    char field_00[22];
    uint8_t unk_16[2];
};
struct __attribute__((packed)) Rdata_00897C58 {
    char field_00[19];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_00897C6C {
    char field_00[17];
    uint8_t unk_11[3];
};
using Rdata_00897C80 = char[12];
struct __attribute__((packed)) Rdata_00897C8C {
    char field_00[11];
    uint8_t unk_0B[1];
};
using Rdata_00897C98 = char[16];
using Rdata_00897CA8 = char[8];
using Rdata_00897CB0 = char[12];
struct __attribute__((packed)) Rdata_00897CBC {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_00897CC8 {
    char field_00[19];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_00897CDC {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_00897CEC {
    char field_00[15];
    uint8_t unk_0F[1];
};
using Rdata_00897CFC = char[12];
struct __attribute__((packed)) Rdata_00897D08 {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_00897D14 {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_00897D20 {
    char field_00[9];
    uint8_t unk_09[3];
};
using Rdata_00897D30 = char[16];
struct __attribute__((packed)) Rdata_00897D40 {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_00897D4C {
    char field_00[6];
    uint8_t unk_06[6];
    uint32_t unk_0C[8];
};
using Rdata_00897D7C = uint32_t[5];
struct __attribute__((packed)) Rdata_00897D90 {
    float field_00;
    uint32_t unk_04;
};
struct __attribute__((packed)) Rdata_00897D9C {
    float field_00;
    uint32_t unk_04[5];
};
struct __attribute__((packed)) Rdata_00897DB8 {
    float field_00;
    uint32_t unk_04[2];
};
struct __attribute__((packed)) Rdata_00897DC4 {
    float field_00;
    uint32_t unk_04;
};
struct __attribute__((packed)) Rdata_00897DD4 {
    float field_00;
    uint32_t unk_04[2];
};
struct __attribute__((packed)) Rdata_00897DEC {
    float field_00;
    uint32_t unk_04[3];
};
struct __attribute__((packed)) Rdata_00897DFC {
    float field_00;
    uint32_t unk_04[2];
};
struct __attribute__((packed)) Rdata_00897E14 {
    float field_00;
    uint32_t unk_04;
};
struct __attribute__((packed)) Rdata_00897E1C {
    float field_00;
    float field_04;
    uint32_t unk_08[18];
    uint8_t unk_50[20];
    uint32_t unk_64[6];
    uint8_t unk_7C[8];
    uint32_t unk_84[5];
    uint8_t unk_98[116];
    uint32_t unk_10C;
};
struct __attribute__((packed)) Rdata_00897F2C {
    float field_00;
    uint32_t unk_04;
};
struct __attribute__((packed)) Rdata_00897F34 {
    float field_00;
    char field_04[20];
};
struct __attribute__((packed)) Rdata_00897F4C {
    char field_00[18];
    uint8_t unk_12[2];
};
struct __attribute__((packed)) Rdata_00897F60 {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_00897F70 {
    char field_00[19];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_00897F84 {
    char field_00[21];
    uint8_t unk_15[3];
};
struct __attribute__((packed)) Rdata_00897F9C {
    char field_00[19];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_00897FB0 {
    char field_00[18];
    uint8_t unk_12[2];
};
struct __attribute__((packed)) Rdata_00897FC4 {
    char field_00[17];
    uint8_t unk_11[3];
};
struct __attribute__((packed)) Rdata_00897FD8 {
    char field_00[18];
    uint8_t unk_12[2];
};
using Rdata_00897FEC = char[16];
struct __attribute__((packed)) Rdata_00897FFC {
    char field_00[18];
    uint8_t unk_12[2];
};
struct __attribute__((packed)) Rdata_00898010 {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_00898020 {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_0089802C {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_0089803C {
    char field_00[21];
    uint8_t unk_15[3];
};
struct __attribute__((packed)) Rdata_00898054 {
    char field_00[17];
    uint8_t unk_11[3];
};
struct __attribute__((packed)) Rdata_00898068 {
    char field_00[14];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_00898078 {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_00898084 {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_00898094 {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_008980A0 {
    char field_00[14];
    uint8_t field_0E;
    uint8_t field_0F;
};
struct __attribute__((packed)) Rdata_008980B0 {
    char field_00[14];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_008980C0 {
    char field_00[17];
    uint8_t unk_11[3];
};
using Rdata_008980D4 = char[20];
struct __attribute__((packed)) Rdata_008980E8 {
    char field_00[17];
    uint8_t unk_11[3];
};
struct __attribute__((packed)) Rdata_008980FC {
    char field_00[19];
    uint8_t unk_13[1];
};
using Rdata_00898110 = char[20];
struct __attribute__((packed)) Rdata_00898124 {
    char field_00[21];
    uint8_t unk_15[3];
};
struct __attribute__((packed)) Rdata_0089813C {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_0089814C {
    char field_00[14];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_0089815C {
    char field_00[23];
    uint8_t unk_17[1];
};
struct __attribute__((packed)) Rdata_00898174 {
    char field_00[14];
    uint8_t unk_0E[2];
};
using Rdata_00898184 = char[16];
struct __attribute__((packed)) Rdata_00898194 {
    char field_00[18];
    uint8_t unk_12[2];
};
struct __attribute__((packed)) Rdata_008981A8 {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_008981B8 {
    char field_00[17];
    uint8_t unk_11[3];
};
using Rdata_008981CC = char[12];
struct __attribute__((packed)) Rdata_008981D8 {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_008981E8 {
    char field_00[19];
    uint8_t unk_13[1];
};
using Rdata_008981FC = char[20];
struct __attribute__((packed)) Rdata_00898210 {
    char field_00[22];
    uint8_t unk_16[2];
};
struct __attribute__((packed)) Rdata_00898228 {
    char field_00[18];
    uint8_t unk_12[2];
};
using Rdata_0089823C = char[20];
struct __attribute__((packed)) Rdata_00898250 {
    char field_00[22];
    uint8_t unk_16[2];
};
struct __attribute__((packed)) Rdata_00898268 {
    char field_00[23];
    uint8_t unk_17[1];
};
struct __attribute__((packed)) Rdata_00898280 {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_00898290 {
    char field_00[19];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_008982A4 {
    char field_00[17];
    uint8_t unk_11[3];
};
struct __attribute__((packed)) Rdata_008982B8 {
    char field_00[22];
    uint8_t unk_16[2];
};
struct __attribute__((packed)) Rdata_008982D0 {
    char field_00[21];
    uint8_t unk_15[3];
};
struct __attribute__((packed)) Rdata_008982E8 {
    char field_00[17];
    uint8_t unk_11[3];
};
using Rdata_008982FC = char[20];
struct __attribute__((packed)) Rdata_00898310 {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_00898320 {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_00898330 {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_0089833C {
    char field_00[19];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_00898350 {
    char field_00[17];
    uint8_t unk_11[3];
};
struct __attribute__((packed)) Rdata_00898364 {
    char field_00[18];
    uint8_t unk_12[2];
};
struct __attribute__((packed)) Rdata_00898378 {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_00898388 {
    char field_00[15];
    uint8_t unk_0F[1];
};
using Rdata_00898398 = char[12];
struct __attribute__((packed)) Rdata_008983A4 {
    char field_00[17];
    uint8_t unk_11[3];
};
using Rdata_008983B8 = char[12];
struct __attribute__((packed)) Rdata_008983CC {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_008983E8 {
    NfsCodePtr field_00[13];
    uint8_t unk_34[4];
};
struct __attribute__((packed)) Rdata_00898420 {
    NfsCodePtr field_00[17];
    uint8_t unk_44[4];
};
struct __attribute__((packed)) Rdata_00898468 {
    NfsCodePtr field_00[17];
    uint8_t unk_44[4];
};
struct __attribute__((packed)) Rdata_008984B0 {
    NfsCodePtr field_00[17];
    uint8_t unk_44[4];
};
struct __attribute__((packed)) Rdata_008984F8 {
    NfsCodePtr field_00[17];
    uint8_t unk_44[4];
};
struct __attribute__((packed)) Rdata_00898540 {
    NfsCodePtr field_00[17];
    uint8_t unk_44[4];
};
struct __attribute__((packed)) Rdata_00898588 {
    NfsCodePtr field_00[17];
    uint8_t unk_44[4];
};
using Rdata_008985D0 = NfsCodePtr[100];
struct __attribute__((packed)) Rdata_00898770 {
    float field_00;
    char field_04[12];
};
struct __attribute__((packed)) Rdata_00898788 {
    float field_00;
    char field_04[22];
    uint8_t unk_1A[2];
};
struct __attribute__((packed)) Rdata_008987C8 {
    NfsCodePtr field_00[17];
    uint8_t unk_44[4];
};
using Rdata_00898810 = NfsCodePtr[17];
struct __attribute__((packed)) Rdata_00898894 {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_008988A4 {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_00898B08 {
    NfsCodePtr field_00[17];
    uint8_t unk_44[4];
};
using Rdata_00898B50 = NfsCodePtr[18];
struct __attribute__((packed)) Rdata_00898B98 {
    float field_00;
    NfsCodePtr field_04[3];
};
struct __attribute__((packed)) Rdata_00898BA8 {
    char field_00[18];
    uint8_t unk_12[2];
};
using Rdata_00898BBC = NfsCodePtr[117];
struct __attribute__((packed)) Rdata_00898D90 {
    char field_00[18];
    uint8_t unk_12[2];
};
struct __attribute__((packed)) Rdata_00898DA4 {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_00898DB8 {
    char field_00[10];
    uint8_t unk_0A[6];
};
struct __attribute__((packed)) Rdata_00898DD4 {
    char field_00[26];
    uint8_t unk_1A[2];
};
using Rdata_00898DF0 = char[28];
using Rdata_00898E0C = char[28];
struct __attribute__((packed)) Rdata_00898E28 {
    char field_00[25];
    uint8_t unk_19[3];
};
struct __attribute__((packed)) Rdata_00898E44 {
    char field_00[27];
    uint8_t unk_1B[1];
};
struct __attribute__((packed)) Rdata_00898E60 {
    char field_00[27];
    uint8_t unk_1B[1];
};
struct __attribute__((packed)) Rdata_00898E7C {
    char field_00[26];
    uint8_t unk_1A[2];
};
using Rdata_00898E98 = char[28];
using Rdata_00898EB4 = char[28];
struct __attribute__((packed)) Rdata_00898ED0 {
    char field_00[23];
    uint8_t unk_17[1];
};
struct __attribute__((packed)) Rdata_00898EE8 {
    char field_00[25];
    uint8_t unk_19[3];
};
struct __attribute__((packed)) Rdata_00898F04 {
    char field_00[25];
    uint8_t unk_19[3];
};
struct __attribute__((packed)) Rdata_00898F20 {
    char field_00[29];
    uint8_t unk_1D[3];
};
using Rdata_00898F40 = char[28];
using Rdata_00898F5C = char[28];
struct __attribute__((packed)) Rdata_00898F78 {
    char field_00[22];
    uint8_t unk_16[2];
};
using Rdata_00898F90 = char[28];
struct __attribute__((packed)) Rdata_00898FAC {
    char field_00[29];
    uint8_t unk_1D[3];
};
struct __attribute__((packed)) Rdata_00898FCC {
    char field_00[34];
    uint8_t unk_22[2];
};
struct __attribute__((packed)) Rdata_00898FF0 {
    char field_00[30];
    uint8_t unk_1E[2];
};
struct __attribute__((packed)) Rdata_00899010 {
    char field_00[33];
    uint8_t unk_21[3];
};
struct __attribute__((packed)) Rdata_00899034 {
    char field_00[19];
    uint8_t unk_13[1];
};
using Rdata_00899048 = char[32];
struct __attribute__((packed)) Rdata_00899088 {
    float field_00;
    uint8_t unk_04[4];
};
using Rdata_00899090 = NfsCodePtr[20];
struct __attribute__((packed)) Rdata_008990E0 {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_008990EC {
    char field_00[19];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_00899118 {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_00899128 {
    float field_00;
    char field_04[15];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_0089913C {
    float field_00;
    char field_04[16];
};
struct __attribute__((packed)) Rdata_00899150 {
    float field_00;
    char field_04[24];
};
struct __attribute__((packed)) Rdata_0089916C {
    char field_00[27];
    uint8_t unk_1B[1];
};
struct __attribute__((packed)) Rdata_00899188 {
    char field_00[22];
    uint8_t unk_16[2];
};
struct __attribute__((packed)) Rdata_008991A4 {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_008991AC {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_008991C0 {
    float field_00;
    char field_04[8];
};
using Rdata_008991CC = char[24];
struct __attribute__((packed)) Rdata_008991E4 {
    char field_00[27];
    uint8_t unk_1B[1];
};
struct __attribute__((packed)) Rdata_008995C8 {
    NfsCodePtr field_00[17];
    uint8_t unk_44[4];
};
using Rdata_00899610 = NfsCodePtr[17];
using Rdata_00899B20 = NfsCodePtr[16];
using Rdata_00899B68 = char[8];
using Rdata_00899B80 = NfsCodePtr[17];
struct __attribute__((packed)) Rdata_00899BD8 {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_00899BE4 {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_00899BF0 {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_00899BFC {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_00899C04 {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_00899C0C {
    char field_00[9];
    uint8_t unk_09[3];
    uint32_t unk_0C[16];
};
struct __attribute__((packed)) Rdata_008A67BC {
    char field_00[20];
    NfsCodePtr field_14[2];
};
struct __attribute__((packed)) Rdata_008B0EB8 {
    char field_00[27];
    uint8_t unk_1B[1];
};
struct __attribute__((packed)) Rdata_008B0ED4 {
    char field_00[25];
    uint8_t unk_19[3];
};
using Rdata_008B0EF0 = char[24];
struct __attribute__((packed)) Rdata_008B0F08 {
    char field_00[22];
    uint8_t unk_16[2];
};
struct __attribute__((packed)) Rdata_008B0F20 {
    char field_00[23];
    uint8_t unk_17[1];
};
struct __attribute__((packed)) Rdata_008B0F38 {
    char field_00[21];
    uint8_t unk_15[3];
};
struct __attribute__((packed)) Rdata_008B0F50 {
    char field_00[19];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_008B0F64 {
    char field_00[25];
    uint8_t unk_19[3];
};
using Rdata_008B0F80 = char[24];
struct __attribute__((packed)) Rdata_008B0F98 {
    char field_00[21];
    uint8_t unk_15[3];
};
using Rdata_008B0FB0 = char[20];
struct __attribute__((packed)) Rdata_008B0FC4 {
    char field_00[22];
    uint8_t unk_16[2];
};
struct __attribute__((packed)) Rdata_008B0FDC {
    char field_00[23];
    uint8_t unk_17[1];
};
struct __attribute__((packed)) Rdata_008B0FF4 {
    char field_00[26];
    uint8_t unk_1A[2];
};
using Rdata_008B1010 = char[20];
struct __attribute__((packed)) Rdata_008B1024 {
    char field_00[25];
    uint8_t unk_19[3];
};
struct __attribute__((packed)) Rdata_008B1040 {
    char field_00[30];
    uint8_t unk_1E[2];
};
struct __attribute__((packed)) Rdata_008B1060 {
    char field_00[26];
    uint8_t unk_1A[2];
};
using Rdata_008B109C = char[28];
struct __attribute__((packed)) Rdata_008B10D0 {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_008B10DC {
    char field_00[33];
    uint8_t unk_21[3];
};
struct __attribute__((packed)) Rdata_008B11D8 {
    char field_00[19];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_008B13A4 {
    char field_00[22];
    uint8_t unk_16[2];
};
struct __attribute__((packed)) Rdata_008B1480 {
    char field_00[26];
    uint8_t unk_1A[2];
};
using Rdata_008B149C = char[24];
using Rdata_008B14F0 = char[36];
struct __attribute__((packed)) Rdata_008B1514 {
    char field_00[30];
    uint8_t unk_1E[2];
};
using Rdata_008B1534 = char[28];
struct __attribute__((packed)) Rdata_008B15F8 {
    char field_00[31];
    uint8_t unk_1F[1];
};
struct __attribute__((packed)) Rdata_008B1618 {
    char field_00[27];
    uint8_t unk_1B[1];
};
using Rdata_008B1634 = char[28];
using Rdata_008B1670 = char[32];
struct __attribute__((packed)) Rdata_008B1810 {
    char field_00[31];
    uint8_t unk_1F[1];
};
struct __attribute__((packed)) Rdata_008B1830 {
    char field_00[29];
    uint8_t unk_1D[3];
};
struct __attribute__((packed)) Rdata_008B1850 {
    char field_00[26];
    uint8_t unk_1A[2];
};
struct __attribute__((packed)) Rdata_008B186C {
    char field_00[25];
    uint8_t unk_19[3];
};
using Rdata_008B1888 = char[28];
struct __attribute__((packed)) Rdata_008B18A4 {
    char field_00[25];
    uint8_t unk_19[3];
};
struct __attribute__((packed)) Rdata_008B18C0 {
    char field_00[26];
    uint8_t unk_1A[2];
};
struct __attribute__((packed)) Rdata_008B1934 {
    char field_00[27];
    uint8_t unk_1B[1];
};
struct __attribute__((packed)) Rdata_008B1974 {
    char field_00[29];
    uint8_t unk_1D[3];
};
using Rdata_008B1994 = char[28];
using Rdata_008B19B0 = char[32];
struct __attribute__((packed)) Rdata_008B19D0 {
    char field_00[27];
    uint8_t unk_1B[1];
};
struct __attribute__((packed)) Rdata_008B19EC {
    char field_00[26];
    uint8_t unk_1A[2];
};
struct __attribute__((packed)) Rdata_008B1A08 {
    char field_00[17];
    uint8_t unk_11[3];
};
struct __attribute__((packed)) Rdata_008B1A4C {
    char field_00[18];
    uint8_t unk_12[2];
};
struct __attribute__((packed)) Rdata_008B1A60 {
    char field_00[21];
    uint8_t unk_15[3];
};
struct __attribute__((packed)) Rdata_008B1A78 {
    char field_00[17];
    uint8_t unk_11[3];
};
struct __attribute__((packed)) Rdata_008B1AA4 {
    char field_00[23];
    uint8_t unk_17[1];
};
struct __attribute__((packed)) Rdata_008B1AD0 {
    char field_00[17];
    uint8_t unk_11[3];
};
struct __attribute__((packed)) Rdata_008B1AE4 {
    char field_00[26];
    uint8_t unk_1A[2];
};
struct __attribute__((packed)) Rdata_008B1B00 {
    char field_00[23];
    uint8_t unk_17[1];
};
struct __attribute__((packed)) Rdata_008B1B18 {
    char field_00[19];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_008B1B54 {
    char field_00[21];
    uint8_t unk_15[3];
};
struct __attribute__((packed)) Rdata_008B1B6C {
    char field_00[18];
    uint8_t unk_12[2];
};
struct __attribute__((packed)) Rdata_008B1B94 {
    char field_00[23];
    uint8_t unk_17[1];
};
struct __attribute__((packed)) Rdata_008B1BE0 {
    char field_00[23];
    uint8_t unk_17[1];
};
using Rdata_008B1C0C = char[20];
using Rdata_008B1C4C = char[20];
struct __attribute__((packed)) Rdata_008B1C60 {
    char field_00[18];
    uint8_t unk_12[2];
};
struct __attribute__((packed)) Rdata_008B1C74 {
    char field_00[19];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_008B1CCC {
    char field_00[21];
    uint8_t unk_15[3];
};
struct __attribute__((packed)) Rdata_008B1CE4 {
    char field_00[21];
    uint8_t unk_15[3];
};
struct __attribute__((packed)) Rdata_008B1CFC {
    char field_00[29];
    uint8_t unk_1D[7];
};
struct __attribute__((packed)) Rdata_008B1D6C {
    char field_00[23];
    uint8_t unk_17[1];
};
struct __attribute__((packed)) Rdata_008B1D84 {
    float field_00;
    char field_04[15];
    uint8_t unk_13[1];
};
using Rdata_008B21A8 = char[12];
using Rdata_008B21EC = NfsCodePtr[171];
struct __attribute__((packed)) Rdata_008B2498 {
    char field_00[14];
    uint8_t unk_0E[2];
};
using Rdata_008B24A8 = NfsCodePtr[37];
struct __attribute__((packed)) Rdata_008B2558 {
    char field_00[29];
    uint8_t unk_1D[3];
};
struct __attribute__((packed)) Rdata_008B2578 {
    char field_00[25];
    uint8_t unk_19[3];
};
using Rdata_008B2598 = NfsCodePtr[11];
struct __attribute__((packed)) Rdata_008B25D8 {
    char field_00[27];
    uint8_t unk_1B[1];
};
using Rdata_008B25F4 = char[24];
struct __attribute__((packed)) Rdata_008B260C {
    char field_00[26];
    uint8_t unk_1A[2];
};
struct __attribute__((packed)) Rdata_008B2628 {
    char field_00[23];
    uint8_t unk_17[1];
    NfsCodePtr field_18[3];
};
struct __attribute__((packed)) Rdata_008B26A0 {
    char field_00[17];
    uint8_t unk_11[3];
};
struct __attribute__((packed)) Rdata_008B26B4 {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_008B2730 {
    char field_00[21];
    uint8_t unk_15[3];
};
struct __attribute__((packed)) Rdata_008B2748 {
    char field_00[8];
    uint32_t unk_08[5];
};
struct __attribute__((packed)) Rdata_008B56AC {
    char field_00[21];
    uint8_t unk_15[3];
};
struct __attribute__((packed)) Rdata_008B56C4 {
    char field_00[21];
    uint8_t unk_15[3];
};
using Rdata_008B56DC = char[20];
using Rdata_008B56F0 = char[20];
using Rdata_008B5704 = char[20];
using Rdata_008B5718 = char[20];
using Rdata_008B572C = char[20];
using Rdata_008B5740 = char[20];
using Rdata_008B5754 = char[20];
using Rdata_008B5768 = char[20];
using Rdata_008B577C = char[20];
using Rdata_008B5790 = char[20];
struct __attribute__((packed)) Rdata_008C5B88 {
    char field_00[18];
    uint8_t unk_12[2];
};
struct __attribute__((packed)) Rdata_008C5B9C {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_008C5BAC {
    char field_00[18];
    uint8_t unk_12[2];
};
using Rdata_008C5BC0 = char[8];
struct __attribute__((packed)) Rdata_008C5BC8 {
    char field_00[8];
    uint32_t unk_08[2];
};
struct __attribute__((packed)) Rdata_008C5BD8 {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_008C5BE0 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008C5C1C {
    char field_00[31];
    uint8_t unk_1F[1];
};
struct __attribute__((packed)) Rdata_008C5C3C {
    char field_00[21];
    uint8_t unk_15[3];
};
using Rdata_008C5C54 = char[32];
using Rdata_008C5C74 = char[32];
struct __attribute__((packed)) Rdata_008C5C94 {
    float field_00;
    uint32_t unk_04;
    uint32_t unk_08[3];
};
struct __attribute__((packed)) Rdata_008C5DE0 {
    float field_00;
    uint32_t unk_04;
};
struct __attribute__((packed)) Rdata_008C5DE8 {
    NfsCodePtr field_00[43];
    uint8_t unk_AC[4];
};
struct __attribute__((packed)) Rdata_008C5E98 {
    NfsCodePtr field_00[37];
    uint8_t unk_94[4];
};
struct __attribute__((packed)) Rdata_008C5F30 {
    NfsCodePtr field_00[37];
    uint8_t unk_94[4];
};
using Rdata_008C5FD8 = NfsCodePtr[52];
struct __attribute__((packed)) Rdata_008C60A8 {
    char field_00[5];
    uint8_t unk_05[3];
};
using Rdata_008C60B0 = NfsCodePtr[35];
struct __attribute__((packed)) Rdata_008C613C {
    float field_00;
    char field_04[50];
    uint8_t unk_36[2];
};
struct __attribute__((packed)) Rdata_008C6174 {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_008C6180 {
    char field_00[51];
    uint8_t unk_33[1];
};
struct __attribute__((packed)) Rdata_008C61B4 {
    char field_00[39];
    uint8_t unk_27[1];
};
struct __attribute__((packed)) Rdata_008C61DC {
    char field_00[45];
    uint8_t unk_2D[3];
};
struct __attribute__((packed)) Rdata_008C69D0 {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_008C69DC {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_008C69E8 {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_008C69F4 {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_008C6A00 {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_008C6A0C {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_008C6A18 {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_008C6A24 {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_008C6B64 {
    char field_00[7];
    uint8_t unk_07[1];
};
using Rdata_008C8224 = char[8];
struct __attribute__((packed)) Rdata_008C822C {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_008C8234 {
    char field_00[8];
    uint8_t unk_08[4];
};
struct __attribute__((packed)) Rdata_008C8360 {
    char field_00[7];
    uint8_t unk_07;
};
struct __attribute__((packed)) Rdata_008C8440 {
    NfsCodePtr field_00[5];
    uint8_t unk_14[4];
};
struct __attribute__((packed)) Rdata_008C8458 {
    NfsCodePtr field_00[5];
    uint8_t unk_14[4];
};
struct __attribute__((packed)) Group_008CD068 {
    uint8_t removed_00[4];  // с 0x008CD068: снято 36 байт (removed.txt)
};
struct __attribute__((packed)) Group_008CD0D4 {
    uint8_t removed_00[4];  // с 0x008CD0D4: снято 36 байт (removed.txt)
};
struct __attribute__((packed)) Group_008CD140 {
    uint8_t removed_00[8];  // с 0x008CD140: снято 184 байт (removed.txt)
};
struct __attribute__((packed)) Group_008CD21C {
    uint8_t removed_00[4];  // с 0x008CD21C: снято 340 байт (removed.txt)
};
struct __attribute__((packed)) Group_008E2F60 {
    uint8_t removed_00[4];  // с 0x008E2F60: снято 36 байт (removed.txt)
};
struct __attribute__((packed)) Group_008E2F84 {
    uint8_t removed_00[12];  // с 0x008E2F84: снято 4168 байт (removed.txt)
};
extern NFS_COPY_READONLY Rdata_008948F8 rdata_008948F8 __asm__("rdata_008948F8");
extern NFS_COPY_READONLY float rdata_00894B5C __asm__("rdata_00894B5C");
extern NFS_COPY_READONLY float rdata_00894B60 __asm__("rdata_00894B60");
extern NFS_COPY_READONLY Rdata_008954E0 rdata_008954E0 __asm__("rdata_008954E0");
extern NFS_COPY_READONLY Rdata_0089567C rdata_0089567C __asm__("rdata_0089567C");
extern NFS_COPY_READONLY Rdata_00895698 rdata_00895698 __asm__("rdata_00895698");
extern NFS_COPY_READONLY Rdata_008956B4 rdata_008956B4 __asm__("rdata_008956B4");
extern NFS_COPY_READONLY Rdata_008956BC rdata_008956BC __asm__("rdata_008956BC");
extern NFS_COPY_READONLY Rdata_008959E8 rdata_008959E8 __asm__("rdata_008959E8");
extern NFS_COPY_READONLY Rdata_00895BB0 rdata_00895BB0 __asm__("rdata_00895BB0");
extern NFS_COPY_READONLY Rdata_00895DD8 rdata_00895DD8 __asm__("rdata_00895DD8");
extern NFS_COPY_READONLY Rdata_00895DF0 rdata_00895DF0 __asm__("rdata_00895DF0");
extern NFS_COPY_READONLY Rdata_00895EF0 rdata_00895EF0 __asm__("rdata_00895EF0");
extern NFS_COPY_READONLY Rdata_00895F30 rdata_00895F30 __asm__("rdata_00895F30");
extern NFS_COPY_READONLY Rdata_00895F80 rdata_00895F80 __asm__("rdata_00895F80");
extern NFS_COPY_READONLY Rdata_00896364 rdata_00896364 __asm__("rdata_00896364");
extern NFS_COPY_READONLY Rdata_00896384 rdata_00896384 __asm__("rdata_00896384");
extern NFS_COPY_READONLY Rdata_00896408 rdata_00896408 __asm__("rdata_00896408");
extern NFS_COPY_READONLY Rdata_00896418 rdata_00896418 __asm__("rdata_00896418");
extern NFS_COPY_READONLY float rdata_0089643C __asm__("rdata_0089643C");
extern NFS_COPY_READONLY float rdata_00896440 __asm__("rdata_00896440");
extern NFS_COPY_READONLY Rdata_00896444 rdata_00896444 __asm__("rdata_00896444");
extern NFS_COPY_READONLY Rdata_0089644B rdata_0089644B __asm__("rdata_0089644B");
extern NFS_COPY_READONLY Rdata_00896454 rdata_00896454 __asm__("rdata_00896454");
extern NFS_COPY_READONLY Rdata_00896470 rdata_00896470 __asm__("rdata_00896470");
extern NFS_COPY_READONLY float rdata_00896480 __asm__("rdata_00896480");
extern NFS_COPY_READONLY Rdata_00896484 rdata_00896484 __asm__("rdata_00896484");
extern NFS_COPY_READONLY float rdata_008964A0 __asm__("rdata_008964A0");
extern NFS_COPY_READONLY float rdata_008964A4 __asm__("rdata_008964A4");
extern NFS_COPY_READONLY Rdata_008964A8 rdata_008964A8 __asm__("rdata_008964A8");
extern NFS_COPY_READONLY Rdata_008964BF rdata_008964BF __asm__("rdata_008964BF");
extern NFS_COPY_READONLY Rdata_008964CC rdata_008964CC __asm__("rdata_008964CC");
extern NFS_COPY_READONLY Rdata_008964D4 rdata_008964D4 __asm__("rdata_008964D4");
extern NFS_COPY_READONLY Rdata_008964EA rdata_008964EA __asm__("rdata_008964EA");
extern NFS_COPY_READONLY float rdata_008964F8 __asm__("rdata_008964F8");
extern NFS_COPY_READONLY float rdata_008964FC __asm__("rdata_008964FC");
extern NFS_COPY_READONLY Rdata_00896500 rdata_00896500 __asm__("rdata_00896500");
extern NFS_COPY_READONLY Rdata_00896517 rdata_00896517 __asm__("rdata_00896517");
extern NFS_COPY_READONLY Rdata_00896524 rdata_00896524 __asm__("rdata_00896524");
extern NFS_COPY_READONLY float rdata_00896548 __asm__("rdata_00896548");
extern NFS_COPY_READONLY Rdata_0089654C rdata_0089654C __asm__("rdata_0089654C");
extern NFS_COPY_READONLY Rdata_0089655C rdata_0089655C __asm__("rdata_0089655C");
extern NFS_COPY_READONLY Rdata_00896564 rdata_00896564 __asm__("rdata_00896564");
extern NFS_COPY_READONLY Rdata_00896710 rdata_00896710 __asm__("rdata_00896710");
extern NFS_COPY_READONLY Rdata_00896720 rdata_00896720 __asm__("rdata_00896720");
extern NFS_COPY_READONLY Rdata_00896730 rdata_00896730 __asm__("rdata_00896730");
extern NFS_COPY_READONLY Rdata_00896740 rdata_00896740 __asm__("rdata_00896740");
extern NFS_COPY_READONLY Rdata_00896750 rdata_00896750 __asm__("rdata_00896750");
extern NFS_COPY_READONLY Rdata_00896760 rdata_00896760 __asm__("rdata_00896760");
extern NFS_COPY_READONLY Rdata_00896770 rdata_00896770 __asm__("rdata_00896770");
extern NFS_COPY_READONLY Rdata_0089677C rdata_0089677C __asm__("rdata_0089677C");
extern NFS_COPY_READONLY Rdata_00896790 rdata_00896790 __asm__("rdata_00896790");
extern NFS_COPY_READONLY Rdata_008967A0 rdata_008967A0 __asm__("rdata_008967A0");
extern NFS_COPY_READONLY Rdata_008967AC rdata_008967AC __asm__("rdata_008967AC");
extern NFS_COPY_READONLY Rdata_008967BC rdata_008967BC __asm__("rdata_008967BC");
extern NFS_COPY_READONLY Rdata_008967CC rdata_008967CC __asm__("rdata_008967CC");
extern NFS_COPY_READONLY Rdata_008967D4 rdata_008967D4 __asm__("rdata_008967D4");
extern NFS_COPY_READONLY Rdata_00896800 rdata_00896800 __asm__("rdata_00896800");
extern NFS_COPY_READONLY Rdata_00896828 rdata_00896828 __asm__("rdata_00896828");
extern NFS_COPY_READONLY Rdata_00896860 rdata_00896860 __asm__("rdata_00896860");
extern NFS_COPY_READONLY Rdata_0089689C rdata_0089689C __asm__("rdata_0089689C");
extern NFS_COPY_READONLY Rdata_008968B4 rdata_008968B4 __asm__("rdata_008968B4");
extern NFS_COPY_READONLY Rdata_008968CC rdata_008968CC __asm__("rdata_008968CC");
extern NFS_COPY_READONLY Rdata_008968E4 rdata_008968E4 __asm__("rdata_008968E4");
extern NFS_COPY_READONLY Rdata_008968F4 rdata_008968F4 __asm__("rdata_008968F4");
extern NFS_COPY_READONLY Rdata_00896908 rdata_00896908 __asm__("rdata_00896908");
extern NFS_COPY_READONLY Rdata_00896918 rdata_00896918 __asm__("rdata_00896918");
extern NFS_COPY_READONLY Rdata_0089692C rdata_0089692C __asm__("rdata_0089692C");
extern NFS_COPY_READONLY Rdata_00896940 rdata_00896940 __asm__("rdata_00896940");
extern NFS_COPY_READONLY Rdata_0089695C rdata_0089695C __asm__("rdata_0089695C");
extern NFS_COPY_READONLY Rdata_00896974 rdata_00896974 __asm__("rdata_00896974");
extern NFS_COPY_READONLY Rdata_0089698C rdata_0089698C __asm__("rdata_0089698C");
extern NFS_COPY_READONLY Rdata_008969A0 rdata_008969A0 __asm__("rdata_008969A0");
extern NFS_COPY_READONLY Rdata_008969D0 rdata_008969D0 __asm__("rdata_008969D0");
extern NFS_COPY_READONLY Rdata_008969D8 rdata_008969D8 __asm__("rdata_008969D8");
extern NFS_COPY_READONLY Rdata_008969E0 rdata_008969E0 __asm__("rdata_008969E0");
extern NFS_COPY_READONLY Rdata_008969E8 rdata_008969E8 __asm__("rdata_008969E8");
extern NFS_COPY_READONLY Rdata_008969F0 rdata_008969F0 __asm__("rdata_008969F0");
extern NFS_COPY_READONLY Rdata_00896A04 rdata_00896A04 __asm__("rdata_00896A04");
extern NFS_COPY_READONLY Rdata_00896A14 rdata_00896A14 __asm__("rdata_00896A14");
extern NFS_COPY_READONLY Rdata_00896A60 rdata_00896A60 __asm__("rdata_00896A60");
extern NFS_COPY_READONLY Rdata_00896AC0 rdata_00896AC0 __asm__("rdata_00896AC0");
extern NFS_COPY_READONLY float rdata_00896AEC __asm__("rdata_00896AEC");
extern NFS_COPY_READONLY Rdata_00896AF0 rdata_00896AF0 __asm__("rdata_00896AF0");
extern NFS_COPY_READONLY Rdata_00896B5C rdata_00896B5C __asm__("rdata_00896B5C");
extern NFS_COPY_READONLY Rdata_00896BF0 rdata_00896BF0 __asm__("rdata_00896BF0");
extern NFS_COPY_READONLY float rdata_00896C48 __asm__("rdata_00896C48");
extern NFS_COPY_READONLY float rdata_00896C4C __asm__("rdata_00896C4C");
extern NFS_COPY_READONLY float rdata_00896C50 __asm__("rdata_00896C50");
extern NFS_COPY_READONLY float rdata_00896C54 __asm__("rdata_00896C54");
extern NFS_COPY_READONLY float rdata_00896C58 __asm__("rdata_00896C58");
extern NFS_COPY_READONLY Rdata_00896C5C rdata_00896C5C __asm__("rdata_00896C5C");
extern NFS_COPY_READONLY Rdata_00896C7C rdata_00896C7C __asm__("rdata_00896C7C");
extern NFS_COPY_READONLY Rdata_00896C84 rdata_00896C84 __asm__("rdata_00896C84");
extern NFS_COPY_READONLY Rdata_00896CBC rdata_00896CBC __asm__("rdata_00896CBC");
extern NFS_COPY_READONLY Rdata_00896D2C rdata_00896D2C __asm__("rdata_00896D2C");
extern NFS_COPY_READONLY float rdata_00896D64 __asm__("rdata_00896D64");
extern NFS_COPY_READONLY float rdata_00896D6C __asm__("rdata_00896D6C");
extern NFS_COPY_READONLY float rdata_00896D70 __asm__("rdata_00896D70");
extern NFS_COPY_READONLY Rdata_00896D74 rdata_00896D74 __asm__("rdata_00896D74");
extern NFS_COPY_READONLY Rdata_00896DB8 rdata_00896DB8 __asm__("rdata_00896DB8");
extern NFS_COPY_READONLY Rdata_00896DEC rdata_00896DEC __asm__("rdata_00896DEC");
extern NFS_COPY_READONLY Rdata_00896DFC rdata_00896DFC __asm__("rdata_00896DFC");
extern NFS_COPY_READONLY Rdata_00896E84 rdata_00896E84 __asm__("rdata_00896E84");
extern NFS_COPY_READONLY Rdata_00896E94 rdata_00896E94 __asm__("rdata_00896E94");
extern NFS_COPY_READONLY Rdata_00896EA0 rdata_00896EA0 __asm__("rdata_00896EA0");
extern NFS_COPY_READONLY Rdata_00896F74 rdata_00896F74 __asm__("rdata_00896F74");
extern NFS_COPY_READONLY Rdata_00896F80 rdata_00896F80 __asm__("rdata_00896F80");
extern NFS_COPY_READONLY Rdata_00896F9C rdata_00896F9C __asm__("rdata_00896F9C");
extern NFS_COPY_READONLY Rdata_00896FA8 rdata_00896FA8 __asm__("rdata_00896FA8");
extern NFS_COPY_READONLY float rdata_008970A8 __asm__("rdata_008970A8");
extern NFS_COPY_READONLY Rdata_008970AC rdata_008970AC __asm__("rdata_008970AC");
extern NFS_COPY_READONLY float rdata_008970C4 __asm__("rdata_008970C4");
extern NFS_COPY_READONLY float rdata_008970C8 __asm__("rdata_008970C8");
extern NFS_COPY_READONLY Rdata_008970D8 rdata_008970D8 __asm__("rdata_008970D8");
extern NFS_COPY_READONLY NfsDouble rdata_008970E0 __asm__("rdata_008970E0");
extern NFS_COPY_READONLY float rdata_008970E8 __asm__("rdata_008970E8");
extern NFS_COPY_READONLY Rdata_008970F8 rdata_008970F8 __asm__("rdata_008970F8");
extern NFS_COPY_READONLY Rdata_00897140 rdata_00897140 __asm__("rdata_00897140");
extern NFS_COPY_READONLY Rdata_00897248 rdata_00897248 __asm__("rdata_00897248");
extern NFS_COPY_READONLY Rdata_00897260 rdata_00897260 __asm__("rdata_00897260");
extern NFS_COPY_READONLY Rdata_00897274 rdata_00897274 __asm__("rdata_00897274");
extern NFS_COPY_READONLY Rdata_00897298 rdata_00897298 __asm__("rdata_00897298");
extern NFS_COPY_READONLY Rdata_008972AC rdata_008972AC __asm__("rdata_008972AC");
extern NFS_COPY_READONLY Rdata_008972C4 rdata_008972C4 __asm__("rdata_008972C4");
extern NFS_COPY_READONLY Rdata_008972D8 rdata_008972D8 __asm__("rdata_008972D8");
extern NFS_COPY_READONLY Rdata_008972E4 rdata_008972E4 __asm__("rdata_008972E4");
extern NFS_COPY_READONLY Rdata_008972F4 rdata_008972F4 __asm__("rdata_008972F4");
extern NFS_COPY_READONLY Rdata_00897304 rdata_00897304 __asm__("rdata_00897304");
extern NFS_COPY_READONLY Rdata_0089733C rdata_0089733C __asm__("rdata_0089733C");
extern NFS_COPY_READONLY Rdata_008973C8 rdata_008973C8 __asm__("rdata_008973C8");
extern NFS_COPY_READONLY Rdata_00897438 rdata_00897438 __asm__("rdata_00897438");
extern NFS_COPY_READONLY Rdata_00897474 rdata_00897474 __asm__("rdata_00897474");
extern NFS_COPY_READONLY Rdata_00897480 rdata_00897480 __asm__("rdata_00897480");
extern NFS_COPY_READONLY Rdata_00897494 rdata_00897494 __asm__("rdata_00897494");
extern NFS_COPY_READONLY Rdata_008974AC rdata_008974AC __asm__("rdata_008974AC");
extern NFS_COPY_READONLY Rdata_008974E4 rdata_008974E4 __asm__("rdata_008974E4");
extern NFS_COPY_READONLY Rdata_008974F8 rdata_008974F8 __asm__("rdata_008974F8");
extern NFS_COPY_READONLY Rdata_00897540 rdata_00897540 __asm__("rdata_00897540");
extern NFS_COPY_READONLY Rdata_00897588 rdata_00897588 __asm__("rdata_00897588");
extern NFS_COPY_READONLY Rdata_0089765C rdata_0089765C __asm__("rdata_0089765C");
extern NFS_COPY_READONLY float rdata_00897670 __asm__("rdata_00897670");
extern NFS_COPY_READONLY Rdata_00897708 rdata_00897708 __asm__("rdata_00897708");
extern NFS_COPY_READONLY Rdata_00897718 rdata_00897718 __asm__("rdata_00897718");
extern NFS_COPY_READONLY Rdata_00897740 rdata_00897740 __asm__("rdata_00897740");
extern NFS_COPY_READONLY Rdata_008978FC rdata_008978FC __asm__("rdata_008978FC");
extern NFS_COPY_READONLY Rdata_00897908 rdata_00897908 __asm__("rdata_00897908");
extern NFS_COPY_READONLY Rdata_00897918 rdata_00897918 __asm__("rdata_00897918");
extern NFS_COPY_READONLY Rdata_00897928 rdata_00897928 __asm__("rdata_00897928");
extern NFS_COPY_READONLY Rdata_0089793C rdata_0089793C __asm__("rdata_0089793C");
extern NFS_COPY_READONLY Rdata_0089794C rdata_0089794C __asm__("rdata_0089794C");
extern NFS_COPY_READONLY Rdata_00897964 rdata_00897964 __asm__("rdata_00897964");
extern NFS_COPY_READONLY Rdata_00897980 rdata_00897980 __asm__("rdata_00897980");
extern NFS_COPY_READONLY Rdata_00897A54 rdata_00897A54 __asm__("rdata_00897A54");
extern NFS_COPY_READONLY Rdata_00897A64 rdata_00897A64 __asm__("rdata_00897A64");
extern NFS_COPY_READONLY Rdata_00897A74 rdata_00897A74 __asm__("rdata_00897A74");
extern NFS_COPY_READONLY Rdata_00897A80 rdata_00897A80 __asm__("rdata_00897A80");
extern NFS_COPY_READONLY Rdata_00897AA0 rdata_00897AA0 __asm__("rdata_00897AA0");
extern NFS_COPY_READONLY Rdata_00897AC0 rdata_00897AC0 __asm__("rdata_00897AC0");
extern NFS_COPY_READONLY Rdata_00897AE0 rdata_00897AE0 __asm__("rdata_00897AE0");
extern NFS_COPY_READONLY Rdata_00897AFC rdata_00897AFC __asm__("rdata_00897AFC");
extern NFS_COPY_READONLY Rdata_00897B0C rdata_00897B0C __asm__("rdata_00897B0C");
extern NFS_COPY_READONLY Rdata_00897B24 rdata_00897B24 __asm__("rdata_00897B24");
extern NFS_COPY_READONLY Rdata_00897B34 rdata_00897B34 __asm__("rdata_00897B34");
extern NFS_COPY_READONLY Rdata_00897B48 rdata_00897B48 __asm__("rdata_00897B48");
extern NFS_COPY_READONLY Rdata_00897B54 rdata_00897B54 __asm__("rdata_00897B54");
extern NFS_COPY_READONLY Rdata_00897B68 rdata_00897B68 __asm__("rdata_00897B68");
extern NFS_COPY_READONLY Rdata_00897B78 rdata_00897B78 __asm__("rdata_00897B78");
extern NFS_COPY_READONLY Rdata_00897B8C rdata_00897B8C __asm__("rdata_00897B8C");
extern NFS_COPY_READONLY Rdata_00897B98 rdata_00897B98 __asm__("rdata_00897B98");
extern NFS_COPY_READONLY Rdata_00897BA4 rdata_00897BA4 __asm__("rdata_00897BA4");
extern NFS_COPY_READONLY Rdata_00897BAC rdata_00897BAC __asm__("rdata_00897BAC");
extern NFS_COPY_READONLY Rdata_00897BB8 rdata_00897BB8 __asm__("rdata_00897BB8");
extern NFS_COPY_READONLY Rdata_00897BC4 rdata_00897BC4 __asm__("rdata_00897BC4");
extern NFS_COPY_READONLY Rdata_00897BD4 rdata_00897BD4 __asm__("rdata_00897BD4");
extern NFS_COPY_READONLY Rdata_00897BE4 rdata_00897BE4 __asm__("rdata_00897BE4");
extern NFS_COPY_READONLY Rdata_00897BF4 rdata_00897BF4 __asm__("rdata_00897BF4");
extern NFS_COPY_READONLY Rdata_00897BFC rdata_00897BFC __asm__("rdata_00897BFC");
extern NFS_COPY_READONLY Rdata_00897C0C rdata_00897C0C __asm__("rdata_00897C0C");
extern NFS_COPY_READONLY Rdata_00897C1C rdata_00897C1C __asm__("rdata_00897C1C");
extern NFS_COPY_READONLY Rdata_00897C28 rdata_00897C28 __asm__("rdata_00897C28");
extern NFS_COPY_READONLY Rdata_00897C34 rdata_00897C34 __asm__("rdata_00897C34");
extern NFS_COPY_READONLY Rdata_00897C40 rdata_00897C40 __asm__("rdata_00897C40");
extern NFS_COPY_READONLY Rdata_00897C58 rdata_00897C58 __asm__("rdata_00897C58");
extern NFS_COPY_READONLY Rdata_00897C6C rdata_00897C6C __asm__("rdata_00897C6C");
extern NFS_COPY_READONLY Rdata_00897C80 rdata_00897C80 __asm__("rdata_00897C80");
extern NFS_COPY_READONLY Rdata_00897C8C rdata_00897C8C __asm__("rdata_00897C8C");
extern NFS_COPY_READONLY Rdata_00897C98 rdata_00897C98 __asm__("rdata_00897C98");
extern NFS_COPY_READONLY Rdata_00897CA8 rdata_00897CA8 __asm__("rdata_00897CA8");
extern NFS_COPY_READONLY Rdata_00897CB0 rdata_00897CB0 __asm__("rdata_00897CB0");
extern NFS_COPY_READONLY Rdata_00897CBC rdata_00897CBC __asm__("rdata_00897CBC");
extern NFS_COPY_READONLY Rdata_00897CC8 rdata_00897CC8 __asm__("rdata_00897CC8");
extern NFS_COPY_READONLY Rdata_00897CDC rdata_00897CDC __asm__("rdata_00897CDC");
extern NFS_COPY_READONLY Rdata_00897CEC rdata_00897CEC __asm__("rdata_00897CEC");
extern NFS_COPY_READONLY Rdata_00897CFC rdata_00897CFC __asm__("rdata_00897CFC");
extern NFS_COPY_READONLY Rdata_00897D08 rdata_00897D08 __asm__("rdata_00897D08");
extern NFS_COPY_READONLY Rdata_00897D14 rdata_00897D14 __asm__("rdata_00897D14");
extern NFS_COPY_READONLY Rdata_00897D20 rdata_00897D20 __asm__("rdata_00897D20");
extern NFS_COPY_READONLY Rdata_00897D30 rdata_00897D30 __asm__("rdata_00897D30");
extern NFS_COPY_READONLY Rdata_00897D40 rdata_00897D40 __asm__("rdata_00897D40");
extern NFS_COPY_READONLY Rdata_00897D4C rdata_00897D4C __asm__("rdata_00897D4C");
extern NFS_COPY_READONLY Rdata_00897D7C rdata_00897D7C __asm__("rdata_00897D7C");
extern NFS_COPY_READONLY Rdata_00897D90 rdata_00897D90 __asm__("rdata_00897D90");
extern NFS_COPY_READONLY float rdata_00897D98 __asm__("rdata_00897D98");
extern NFS_COPY_READONLY Rdata_00897D9C rdata_00897D9C __asm__("rdata_00897D9C");
extern NFS_COPY_READONLY float rdata_00897DB4 __asm__("rdata_00897DB4");
extern NFS_COPY_READONLY Rdata_00897DB8 rdata_00897DB8 __asm__("rdata_00897DB8");
extern NFS_COPY_READONLY Rdata_00897DC4 rdata_00897DC4 __asm__("rdata_00897DC4");
extern NFS_COPY_READONLY float rdata_00897DCC __asm__("rdata_00897DCC");
extern NFS_COPY_READONLY Rdata_00897DD4 rdata_00897DD4 __asm__("rdata_00897DD4");
extern NFS_COPY_READONLY float rdata_00897DE0 __asm__("rdata_00897DE0");
extern NFS_COPY_READONLY Rdata_00897DEC rdata_00897DEC __asm__("rdata_00897DEC");
extern NFS_COPY_READONLY Rdata_00897DFC rdata_00897DFC __asm__("rdata_00897DFC");
extern NFS_COPY_READONLY float rdata_00897E10 __asm__("rdata_00897E10");
extern NFS_COPY_READONLY Rdata_00897E14 rdata_00897E14 __asm__("rdata_00897E14");
extern NFS_COPY_READONLY Rdata_00897E1C rdata_00897E1C __asm__("rdata_00897E1C");
extern NFS_COPY_READONLY Rdata_00897F2C rdata_00897F2C __asm__("rdata_00897F2C");
extern NFS_COPY_READONLY Rdata_00897F34 rdata_00897F34 __asm__("rdata_00897F34");
extern NFS_COPY_READONLY Rdata_00897F4C rdata_00897F4C __asm__("rdata_00897F4C");
extern NFS_COPY_READONLY Rdata_00897F60 rdata_00897F60 __asm__("rdata_00897F60");
extern NFS_COPY_READONLY Rdata_00897F70 rdata_00897F70 __asm__("rdata_00897F70");
extern NFS_COPY_READONLY Rdata_00897F84 rdata_00897F84 __asm__("rdata_00897F84");
extern NFS_COPY_READONLY Rdata_00897F9C rdata_00897F9C __asm__("rdata_00897F9C");
extern NFS_COPY_READONLY Rdata_00897FB0 rdata_00897FB0 __asm__("rdata_00897FB0");
extern NFS_COPY_READONLY Rdata_00897FC4 rdata_00897FC4 __asm__("rdata_00897FC4");
extern NFS_COPY_READONLY Rdata_00897FD8 rdata_00897FD8 __asm__("rdata_00897FD8");
extern NFS_COPY_READONLY Rdata_00897FEC rdata_00897FEC __asm__("rdata_00897FEC");
extern NFS_COPY_READONLY Rdata_00897FFC rdata_00897FFC __asm__("rdata_00897FFC");
extern NFS_COPY_READONLY Rdata_00898010 rdata_00898010 __asm__("rdata_00898010");
extern NFS_COPY_READONLY Rdata_00898020 rdata_00898020 __asm__("rdata_00898020");
extern NFS_COPY_READONLY Rdata_0089802C rdata_0089802C __asm__("rdata_0089802C");
extern NFS_COPY_READONLY Rdata_0089803C rdata_0089803C __asm__("rdata_0089803C");
extern NFS_COPY_READONLY Rdata_00898054 rdata_00898054 __asm__("rdata_00898054");
extern NFS_COPY_READONLY Rdata_00898068 rdata_00898068 __asm__("rdata_00898068");
extern NFS_COPY_READONLY Rdata_00898078 rdata_00898078 __asm__("rdata_00898078");
extern NFS_COPY_READONLY Rdata_00898084 rdata_00898084 __asm__("rdata_00898084");
extern NFS_COPY_READONLY Rdata_00898094 rdata_00898094 __asm__("rdata_00898094");
extern NFS_COPY_READONLY Rdata_008980A0 rdata_008980A0 __asm__("rdata_008980A0");
extern NFS_COPY_READONLY Rdata_008980B0 rdata_008980B0 __asm__("rdata_008980B0");
extern NFS_COPY_READONLY Rdata_008980C0 rdata_008980C0 __asm__("rdata_008980C0");
extern NFS_COPY_READONLY Rdata_008980D4 rdata_008980D4 __asm__("rdata_008980D4");
extern NFS_COPY_READONLY Rdata_008980E8 rdata_008980E8 __asm__("rdata_008980E8");
extern NFS_COPY_READONLY Rdata_008980FC rdata_008980FC __asm__("rdata_008980FC");
extern NFS_COPY_READONLY Rdata_00898110 rdata_00898110 __asm__("rdata_00898110");
extern NFS_COPY_READONLY Rdata_00898124 rdata_00898124 __asm__("rdata_00898124");
extern NFS_COPY_READONLY Rdata_0089813C rdata_0089813C __asm__("rdata_0089813C");
extern NFS_COPY_READONLY Rdata_0089814C rdata_0089814C __asm__("rdata_0089814C");
extern NFS_COPY_READONLY Rdata_0089815C rdata_0089815C __asm__("rdata_0089815C");
extern NFS_COPY_READONLY Rdata_00898174 rdata_00898174 __asm__("rdata_00898174");
extern NFS_COPY_READONLY Rdata_00898184 rdata_00898184 __asm__("rdata_00898184");
extern NFS_COPY_READONLY Rdata_00898194 rdata_00898194 __asm__("rdata_00898194");
extern NFS_COPY_READONLY Rdata_008981A8 rdata_008981A8 __asm__("rdata_008981A8");
extern NFS_COPY_READONLY Rdata_008981B8 rdata_008981B8 __asm__("rdata_008981B8");
extern NFS_COPY_READONLY Rdata_008981CC rdata_008981CC __asm__("rdata_008981CC");
extern NFS_COPY_READONLY Rdata_008981D8 rdata_008981D8 __asm__("rdata_008981D8");
extern NFS_COPY_READONLY Rdata_008981E8 rdata_008981E8 __asm__("rdata_008981E8");
extern NFS_COPY_READONLY Rdata_008981FC rdata_008981FC __asm__("rdata_008981FC");
extern NFS_COPY_READONLY Rdata_00898210 rdata_00898210 __asm__("rdata_00898210");
extern NFS_COPY_READONLY Rdata_00898228 rdata_00898228 __asm__("rdata_00898228");
extern NFS_COPY_READONLY Rdata_0089823C rdata_0089823C __asm__("rdata_0089823C");
extern NFS_COPY_READONLY Rdata_00898250 rdata_00898250 __asm__("rdata_00898250");
extern NFS_COPY_READONLY Rdata_00898268 rdata_00898268 __asm__("rdata_00898268");
extern NFS_COPY_READONLY Rdata_00898280 rdata_00898280 __asm__("rdata_00898280");
extern NFS_COPY_READONLY Rdata_00898290 rdata_00898290 __asm__("rdata_00898290");
extern NFS_COPY_READONLY Rdata_008982A4 rdata_008982A4 __asm__("rdata_008982A4");
extern NFS_COPY_READONLY Rdata_008982B8 rdata_008982B8 __asm__("rdata_008982B8");
extern NFS_COPY_READONLY Rdata_008982D0 rdata_008982D0 __asm__("rdata_008982D0");
extern NFS_COPY_READONLY Rdata_008982E8 rdata_008982E8 __asm__("rdata_008982E8");
extern NFS_COPY_READONLY Rdata_008982FC rdata_008982FC __asm__("rdata_008982FC");
extern NFS_COPY_READONLY Rdata_00898310 rdata_00898310 __asm__("rdata_00898310");
extern NFS_COPY_READONLY Rdata_00898320 rdata_00898320 __asm__("rdata_00898320");
extern NFS_COPY_READONLY Rdata_00898330 rdata_00898330 __asm__("rdata_00898330");
extern NFS_COPY_READONLY Rdata_0089833C rdata_0089833C __asm__("rdata_0089833C");
extern NFS_COPY_READONLY Rdata_00898350 rdata_00898350 __asm__("rdata_00898350");
extern NFS_COPY_READONLY Rdata_00898364 rdata_00898364 __asm__("rdata_00898364");
extern NFS_COPY_READONLY Rdata_00898378 rdata_00898378 __asm__("rdata_00898378");
extern NFS_COPY_READONLY Rdata_00898388 rdata_00898388 __asm__("rdata_00898388");
extern NFS_COPY_READONLY Rdata_00898398 rdata_00898398 __asm__("rdata_00898398");
extern NFS_COPY_READONLY Rdata_008983A4 rdata_008983A4 __asm__("rdata_008983A4");
extern NFS_COPY_READONLY Rdata_008983B8 rdata_008983B8 __asm__("rdata_008983B8");
extern NFS_COPY_READONLY Rdata_008983CC rdata_008983CC __asm__("rdata_008983CC");
extern NFS_COPY_READONLY Rdata_008983E8 rdata_008983E8 __asm__("rdata_008983E8");
extern NFS_COPY_READONLY Rdata_00898420 rdata_00898420 __asm__("rdata_00898420");
extern NFS_COPY_READONLY Rdata_00898468 rdata_00898468 __asm__("rdata_00898468");
extern NFS_COPY_READONLY Rdata_008984B0 rdata_008984B0 __asm__("rdata_008984B0");
extern NFS_COPY_READONLY Rdata_008984F8 rdata_008984F8 __asm__("rdata_008984F8");
extern NFS_COPY_READONLY Rdata_00898540 rdata_00898540 __asm__("rdata_00898540");
extern NFS_COPY_READONLY Rdata_00898588 rdata_00898588 __asm__("rdata_00898588");
extern NFS_COPY_READONLY Rdata_008985D0 rdata_008985D0 __asm__("rdata_008985D0");
extern NFS_COPY_READONLY Rdata_00898770 rdata_00898770 __asm__("rdata_00898770");
extern NFS_COPY_READONLY float rdata_00898780 __asm__("rdata_00898780");
extern NFS_COPY_READONLY float rdata_00898784 __asm__("rdata_00898784");
extern NFS_COPY_READONLY Rdata_00898788 rdata_00898788 __asm__("rdata_00898788");
extern NFS_COPY_READONLY float rdata_008987A4 __asm__("rdata_008987A4");
extern NFS_COPY_READONLY Rdata_008987C8 rdata_008987C8 __asm__("rdata_008987C8");
extern NFS_COPY_READONLY Rdata_00898810 rdata_00898810 __asm__("rdata_00898810");
extern NFS_COPY_READONLY float rdata_00898854 __asm__("rdata_00898854");
extern NFS_COPY_READONLY Rdata_00898894 rdata_00898894 __asm__("rdata_00898894");
extern NFS_COPY_READONLY Rdata_008988A4 rdata_008988A4 __asm__("rdata_008988A4");
extern NFS_COPY_READONLY Rdata_00898B08 rdata_00898B08 __asm__("rdata_00898B08");
extern NFS_COPY_READONLY Rdata_00898B50 rdata_00898B50 __asm__("rdata_00898B50");
extern NFS_COPY_READONLY Rdata_00898B98 rdata_00898B98 __asm__("rdata_00898B98");
extern NFS_COPY_READONLY Rdata_00898BA8 rdata_00898BA8 __asm__("rdata_00898BA8");
extern NFS_COPY_READONLY Rdata_00898BBC rdata_00898BBC __asm__("rdata_00898BBC");
extern NFS_COPY_READONLY Rdata_00898D90 rdata_00898D90 __asm__("rdata_00898D90");
extern NFS_COPY_READONLY Rdata_00898DA4 rdata_00898DA4 __asm__("rdata_00898DA4");
extern NFS_COPY_READONLY Rdata_00898DB8 rdata_00898DB8 __asm__("rdata_00898DB8");
extern NFS_COPY_READONLY Rdata_00898DD4 rdata_00898DD4 __asm__("rdata_00898DD4");
extern NFS_COPY_READONLY Rdata_00898DF0 rdata_00898DF0 __asm__("rdata_00898DF0");
extern NFS_COPY_READONLY Rdata_00898E0C rdata_00898E0C __asm__("rdata_00898E0C");
extern NFS_COPY_READONLY Rdata_00898E28 rdata_00898E28 __asm__("rdata_00898E28");
extern NFS_COPY_READONLY Rdata_00898E44 rdata_00898E44 __asm__("rdata_00898E44");
extern NFS_COPY_READONLY Rdata_00898E60 rdata_00898E60 __asm__("rdata_00898E60");
extern NFS_COPY_READONLY Rdata_00898E7C rdata_00898E7C __asm__("rdata_00898E7C");
extern NFS_COPY_READONLY Rdata_00898E98 rdata_00898E98 __asm__("rdata_00898E98");
extern NFS_COPY_READONLY Rdata_00898EB4 rdata_00898EB4 __asm__("rdata_00898EB4");
extern NFS_COPY_READONLY Rdata_00898ED0 rdata_00898ED0 __asm__("rdata_00898ED0");
extern NFS_COPY_READONLY Rdata_00898EE8 rdata_00898EE8 __asm__("rdata_00898EE8");
extern NFS_COPY_READONLY Rdata_00898F04 rdata_00898F04 __asm__("rdata_00898F04");
extern NFS_COPY_READONLY Rdata_00898F20 rdata_00898F20 __asm__("rdata_00898F20");
extern NFS_COPY_READONLY Rdata_00898F40 rdata_00898F40 __asm__("rdata_00898F40");
extern NFS_COPY_READONLY Rdata_00898F5C rdata_00898F5C __asm__("rdata_00898F5C");
extern NFS_COPY_READONLY Rdata_00898F78 rdata_00898F78 __asm__("rdata_00898F78");
extern NFS_COPY_READONLY Rdata_00898F90 rdata_00898F90 __asm__("rdata_00898F90");
extern NFS_COPY_READONLY Rdata_00898FAC rdata_00898FAC __asm__("rdata_00898FAC");
extern NFS_COPY_READONLY Rdata_00898FCC rdata_00898FCC __asm__("rdata_00898FCC");
extern NFS_COPY_READONLY Rdata_00898FF0 rdata_00898FF0 __asm__("rdata_00898FF0");
extern NFS_COPY_READONLY Rdata_00899010 rdata_00899010 __asm__("rdata_00899010");
extern NFS_COPY_READONLY Rdata_00899034 rdata_00899034 __asm__("rdata_00899034");
extern NFS_COPY_READONLY Rdata_00899048 rdata_00899048 __asm__("rdata_00899048");
extern NFS_COPY_READONLY float rdata_00899080 __asm__("rdata_00899080");
extern NFS_COPY_READONLY float rdata_00899084 __asm__("rdata_00899084");
extern NFS_COPY_READONLY Rdata_00899088 rdata_00899088 __asm__("rdata_00899088");
extern NFS_COPY_READONLY Rdata_00899090 rdata_00899090 __asm__("rdata_00899090");
extern NFS_COPY_READONLY Rdata_008990E0 rdata_008990E0 __asm__("rdata_008990E0");
extern NFS_COPY_READONLY Rdata_008990EC rdata_008990EC __asm__("rdata_008990EC");
extern NFS_COPY_READONLY Rdata_00899118 rdata_00899118 __asm__("rdata_00899118");
extern NFS_COPY_READONLY Rdata_00899128 rdata_00899128 __asm__("rdata_00899128");
extern NFS_COPY_READONLY Rdata_0089913C rdata_0089913C __asm__("rdata_0089913C");
extern NFS_COPY_READONLY Rdata_00899150 rdata_00899150 __asm__("rdata_00899150");
extern NFS_COPY_READONLY Rdata_0089916C rdata_0089916C __asm__("rdata_0089916C");
extern NFS_COPY_READONLY Rdata_00899188 rdata_00899188 __asm__("rdata_00899188");
extern NFS_COPY_READONLY float rdata_008991A0 __asm__("rdata_008991A0");
extern NFS_COPY_READONLY Rdata_008991A4 rdata_008991A4 __asm__("rdata_008991A4");
extern NFS_COPY_READONLY Rdata_008991AC rdata_008991AC __asm__("rdata_008991AC");
extern NFS_COPY_READONLY float rdata_008991BC __asm__("rdata_008991BC");
extern NFS_COPY_READONLY Rdata_008991C0 rdata_008991C0 __asm__("rdata_008991C0");
extern NFS_COPY_READONLY Rdata_008991CC rdata_008991CC __asm__("rdata_008991CC");
extern NFS_COPY_READONLY Rdata_008991E4 rdata_008991E4 __asm__("rdata_008991E4");
extern NFS_COPY_READONLY Rdata_008995C8 rdata_008995C8 __asm__("rdata_008995C8");
extern NFS_COPY_READONLY Rdata_00899610 rdata_00899610 __asm__("rdata_00899610");
extern NFS_COPY_READONLY Rdata_00899B20 rdata_00899B20 __asm__("rdata_00899B20");
extern NFS_COPY_READONLY Rdata_00899B68 rdata_00899B68 __asm__("rdata_00899B68");
extern NFS_COPY_READONLY Rdata_00899B80 rdata_00899B80 __asm__("rdata_00899B80");
extern NFS_COPY_READONLY Rdata_00899BD8 rdata_00899BD8 __asm__("rdata_00899BD8");
extern NFS_COPY_READONLY Rdata_00899BE4 rdata_00899BE4 __asm__("rdata_00899BE4");
extern NFS_COPY_READONLY Rdata_00899BF0 rdata_00899BF0 __asm__("rdata_00899BF0");
extern NFS_COPY_READONLY Rdata_00899BFC rdata_00899BFC __asm__("rdata_00899BFC");
extern NFS_COPY_READONLY Rdata_00899C04 rdata_00899C04 __asm__("rdata_00899C04");
extern NFS_COPY_READONLY Rdata_00899C0C rdata_00899C0C __asm__("rdata_00899C0C");
extern NFS_COPY_READONLY float rdata_008A0BA4 __asm__("rdata_008A0BA4");
extern NFS_COPY_READONLY Rdata_008A67BC rdata_008A67BC __asm__("rdata_008A67BC");
extern NFS_COPY_READONLY Rdata_008B0EB8 rdata_008B0EB8 __asm__("rdata_008B0EB8");
extern NFS_COPY_READONLY Rdata_008B0ED4 rdata_008B0ED4 __asm__("rdata_008B0ED4");
extern NFS_COPY_READONLY Rdata_008B0EF0 rdata_008B0EF0 __asm__("rdata_008B0EF0");
extern NFS_COPY_READONLY Rdata_008B0F08 rdata_008B0F08 __asm__("rdata_008B0F08");
extern NFS_COPY_READONLY Rdata_008B0F20 rdata_008B0F20 __asm__("rdata_008B0F20");
extern NFS_COPY_READONLY Rdata_008B0F38 rdata_008B0F38 __asm__("rdata_008B0F38");
extern NFS_COPY_READONLY Rdata_008B0F50 rdata_008B0F50 __asm__("rdata_008B0F50");
extern NFS_COPY_READONLY Rdata_008B0F64 rdata_008B0F64 __asm__("rdata_008B0F64");
extern NFS_COPY_READONLY Rdata_008B0F80 rdata_008B0F80 __asm__("rdata_008B0F80");
extern NFS_COPY_READONLY Rdata_008B0F98 rdata_008B0F98 __asm__("rdata_008B0F98");
extern NFS_COPY_READONLY Rdata_008B0FB0 rdata_008B0FB0 __asm__("rdata_008B0FB0");
extern NFS_COPY_READONLY Rdata_008B0FC4 rdata_008B0FC4 __asm__("rdata_008B0FC4");
extern NFS_COPY_READONLY Rdata_008B0FDC rdata_008B0FDC __asm__("rdata_008B0FDC");
extern NFS_COPY_READONLY Rdata_008B0FF4 rdata_008B0FF4 __asm__("rdata_008B0FF4");
extern NFS_COPY_READONLY Rdata_008B1010 rdata_008B1010 __asm__("rdata_008B1010");
extern NFS_COPY_READONLY Rdata_008B1024 rdata_008B1024 __asm__("rdata_008B1024");
extern NFS_COPY_READONLY Rdata_008B1040 rdata_008B1040 __asm__("rdata_008B1040");
extern NFS_COPY_READONLY Rdata_008B1060 rdata_008B1060 __asm__("rdata_008B1060");
extern NFS_COPY_READONLY Rdata_008B109C rdata_008B109C __asm__("rdata_008B109C");
extern NFS_COPY_READONLY Rdata_008B10D0 rdata_008B10D0 __asm__("rdata_008B10D0");
extern NFS_COPY_READONLY Rdata_008B10DC rdata_008B10DC __asm__("rdata_008B10DC");
extern NFS_COPY_READONLY Rdata_008B11D8 rdata_008B11D8 __asm__("rdata_008B11D8");
extern NFS_COPY_READONLY Rdata_008B13A4 rdata_008B13A4 __asm__("rdata_008B13A4");
extern NFS_COPY_READONLY Rdata_008B1480 rdata_008B1480 __asm__("rdata_008B1480");
extern NFS_COPY_READONLY Rdata_008B149C rdata_008B149C __asm__("rdata_008B149C");
extern NFS_COPY_READONLY Rdata_008B14F0 rdata_008B14F0 __asm__("rdata_008B14F0");
extern NFS_COPY_READONLY Rdata_008B1514 rdata_008B1514 __asm__("rdata_008B1514");
extern NFS_COPY_READONLY Rdata_008B1534 rdata_008B1534 __asm__("rdata_008B1534");
extern NFS_COPY_READONLY Rdata_008B15F8 rdata_008B15F8 __asm__("rdata_008B15F8");
extern NFS_COPY_READONLY Rdata_008B1618 rdata_008B1618 __asm__("rdata_008B1618");
extern NFS_COPY_READONLY Rdata_008B1634 rdata_008B1634 __asm__("rdata_008B1634");
extern NFS_COPY_READONLY Rdata_008B1670 rdata_008B1670 __asm__("rdata_008B1670");
extern NFS_COPY_READONLY Rdata_008B1810 rdata_008B1810 __asm__("rdata_008B1810");
extern NFS_COPY_READONLY Rdata_008B1830 rdata_008B1830 __asm__("rdata_008B1830");
extern NFS_COPY_READONLY Rdata_008B1850 rdata_008B1850 __asm__("rdata_008B1850");
extern NFS_COPY_READONLY Rdata_008B186C rdata_008B186C __asm__("rdata_008B186C");
extern NFS_COPY_READONLY Rdata_008B1888 rdata_008B1888 __asm__("rdata_008B1888");
extern NFS_COPY_READONLY Rdata_008B18A4 rdata_008B18A4 __asm__("rdata_008B18A4");
extern NFS_COPY_READONLY Rdata_008B18C0 rdata_008B18C0 __asm__("rdata_008B18C0");
extern NFS_COPY_READONLY Rdata_008B1934 rdata_008B1934 __asm__("rdata_008B1934");
extern NFS_COPY_READONLY Rdata_008B1974 rdata_008B1974 __asm__("rdata_008B1974");
extern NFS_COPY_READONLY Rdata_008B1994 rdata_008B1994 __asm__("rdata_008B1994");
extern NFS_COPY_READONLY Rdata_008B19B0 rdata_008B19B0 __asm__("rdata_008B19B0");
extern NFS_COPY_READONLY Rdata_008B19D0 rdata_008B19D0 __asm__("rdata_008B19D0");
extern NFS_COPY_READONLY Rdata_008B19EC rdata_008B19EC __asm__("rdata_008B19EC");
extern NFS_COPY_READONLY Rdata_008B1A08 rdata_008B1A08 __asm__("rdata_008B1A08");
extern NFS_COPY_READONLY Rdata_008B1A4C rdata_008B1A4C __asm__("rdata_008B1A4C");
extern NFS_COPY_READONLY Rdata_008B1A60 rdata_008B1A60 __asm__("rdata_008B1A60");
extern NFS_COPY_READONLY Rdata_008B1A78 rdata_008B1A78 __asm__("rdata_008B1A78");
extern NFS_COPY_READONLY Rdata_008B1AA4 rdata_008B1AA4 __asm__("rdata_008B1AA4");
extern NFS_COPY_READONLY Rdata_008B1AD0 rdata_008B1AD0 __asm__("rdata_008B1AD0");
extern NFS_COPY_READONLY Rdata_008B1AE4 rdata_008B1AE4 __asm__("rdata_008B1AE4");
extern NFS_COPY_READONLY Rdata_008B1B00 rdata_008B1B00 __asm__("rdata_008B1B00");
extern NFS_COPY_READONLY Rdata_008B1B18 rdata_008B1B18 __asm__("rdata_008B1B18");
extern NFS_COPY_READONLY Rdata_008B1B54 rdata_008B1B54 __asm__("rdata_008B1B54");
extern NFS_COPY_READONLY Rdata_008B1B6C rdata_008B1B6C __asm__("rdata_008B1B6C");
extern NFS_COPY_READONLY Rdata_008B1B94 rdata_008B1B94 __asm__("rdata_008B1B94");
extern NFS_COPY_READONLY Rdata_008B1BE0 rdata_008B1BE0 __asm__("rdata_008B1BE0");
extern NFS_COPY_READONLY Rdata_008B1C0C rdata_008B1C0C __asm__("rdata_008B1C0C");
extern NFS_COPY_READONLY Rdata_008B1C4C rdata_008B1C4C __asm__("rdata_008B1C4C");
extern NFS_COPY_READONLY Rdata_008B1C60 rdata_008B1C60 __asm__("rdata_008B1C60");
extern NFS_COPY_READONLY Rdata_008B1C74 rdata_008B1C74 __asm__("rdata_008B1C74");
extern NFS_COPY_READONLY Rdata_008B1CCC rdata_008B1CCC __asm__("rdata_008B1CCC");
extern NFS_COPY_READONLY Rdata_008B1CE4 rdata_008B1CE4 __asm__("rdata_008B1CE4");
extern NFS_COPY_READONLY Rdata_008B1CFC rdata_008B1CFC __asm__("rdata_008B1CFC");
extern NFS_COPY_READONLY Rdata_008B1D6C rdata_008B1D6C __asm__("rdata_008B1D6C");
extern NFS_COPY_READONLY Rdata_008B1D84 rdata_008B1D84 __asm__("rdata_008B1D84");
extern NFS_COPY_READONLY Rdata_008B21A8 rdata_008B21A8 __asm__("rdata_008B21A8");
extern NFS_COPY_READONLY float rdata_008B21E4 __asm__("rdata_008B21E4");
extern NFS_COPY_READONLY Rdata_008B21EC rdata_008B21EC __asm__("rdata_008B21EC");
extern NFS_COPY_READONLY Rdata_008B2498 rdata_008B2498 __asm__("rdata_008B2498");
extern NFS_COPY_READONLY Rdata_008B24A8 rdata_008B24A8 __asm__("rdata_008B24A8");
extern NFS_COPY_READONLY Rdata_008B2558 rdata_008B2558 __asm__("rdata_008B2558");
extern NFS_COPY_READONLY Rdata_008B2578 rdata_008B2578 __asm__("rdata_008B2578");
extern NFS_COPY_READONLY float rdata_008B2594 __asm__("rdata_008B2594");
extern NFS_COPY_READONLY Rdata_008B2598 rdata_008B2598 __asm__("rdata_008B2598");
extern NFS_COPY_READONLY Rdata_008B25D8 rdata_008B25D8 __asm__("rdata_008B25D8");
extern NFS_COPY_READONLY Rdata_008B25F4 rdata_008B25F4 __asm__("rdata_008B25F4");
extern NFS_COPY_READONLY Rdata_008B260C rdata_008B260C __asm__("rdata_008B260C");
extern NFS_COPY_READONLY Rdata_008B2628 rdata_008B2628 __asm__("rdata_008B2628");
extern NFS_COPY_READONLY Rdata_008B26A0 rdata_008B26A0 __asm__("rdata_008B26A0");
extern NFS_COPY_READONLY Rdata_008B26B4 rdata_008B26B4 __asm__("rdata_008B26B4");
extern NFS_COPY_READONLY Rdata_008B2730 rdata_008B2730 __asm__("rdata_008B2730");
extern NFS_COPY_READONLY Rdata_008B2748 rdata_008B2748 __asm__("rdata_008B2748");
extern NFS_COPY_READONLY Rdata_008B56AC rdata_008B56AC __asm__("rdata_008B56AC");
extern NFS_COPY_READONLY Rdata_008B56C4 rdata_008B56C4 __asm__("rdata_008B56C4");
extern NFS_COPY_READONLY Rdata_008B56DC rdata_008B56DC __asm__("rdata_008B56DC");
extern NFS_COPY_READONLY Rdata_008B56F0 rdata_008B56F0 __asm__("rdata_008B56F0");
extern NFS_COPY_READONLY Rdata_008B5704 rdata_008B5704 __asm__("rdata_008B5704");
extern NFS_COPY_READONLY Rdata_008B5718 rdata_008B5718 __asm__("rdata_008B5718");
extern NFS_COPY_READONLY Rdata_008B572C rdata_008B572C __asm__("rdata_008B572C");
extern NFS_COPY_READONLY Rdata_008B5740 rdata_008B5740 __asm__("rdata_008B5740");
extern NFS_COPY_READONLY Rdata_008B5754 rdata_008B5754 __asm__("rdata_008B5754");
extern NFS_COPY_READONLY Rdata_008B5768 rdata_008B5768 __asm__("rdata_008B5768");
extern NFS_COPY_READONLY Rdata_008B577C rdata_008B577C __asm__("rdata_008B577C");
extern NFS_COPY_READONLY Rdata_008B5790 rdata_008B5790 __asm__("rdata_008B5790");
extern NFS_COPY_READONLY Rdata_008C5B88 rdata_008C5B88 __asm__("rdata_008C5B88");
extern NFS_COPY_READONLY Rdata_008C5B9C rdata_008C5B9C __asm__("rdata_008C5B9C");
extern NFS_COPY_READONLY Rdata_008C5BAC rdata_008C5BAC __asm__("rdata_008C5BAC");
extern NFS_COPY_READONLY Rdata_008C5BC0 rdata_008C5BC0 __asm__("rdata_008C5BC0");
extern NFS_COPY_READONLY Rdata_008C5BC8 rdata_008C5BC8 __asm__("rdata_008C5BC8");
extern NFS_COPY_READONLY Rdata_008C5BD8 rdata_008C5BD8 __asm__("rdata_008C5BD8");
extern NFS_COPY_READONLY Rdata_008C5BE0 rdata_008C5BE0 __asm__("rdata_008C5BE0");
extern NFS_COPY_READONLY float rdata_008C5C18 __asm__("rdata_008C5C18");
extern NFS_COPY_READONLY Rdata_008C5C1C rdata_008C5C1C __asm__("rdata_008C5C1C");
extern NFS_COPY_READONLY Rdata_008C5C3C rdata_008C5C3C __asm__("rdata_008C5C3C");
extern NFS_COPY_READONLY Rdata_008C5C54 rdata_008C5C54 __asm__("rdata_008C5C54");
extern NFS_COPY_READONLY Rdata_008C5C74 rdata_008C5C74 __asm__("rdata_008C5C74");
extern NFS_COPY_READONLY Rdata_008C5C94 rdata_008C5C94 __asm__("rdata_008C5C94");
extern NFS_COPY_READONLY float rdata_008C5DB4 __asm__("rdata_008C5DB4");
extern NFS_COPY_READONLY float rdata_008C5DB8 __asm__("rdata_008C5DB8");
extern NFS_COPY_READONLY Rdata_008C5DE0 rdata_008C5DE0 __asm__("rdata_008C5DE0");
extern NFS_COPY_READONLY Rdata_008C5DE8 rdata_008C5DE8 __asm__("rdata_008C5DE8");
extern NFS_COPY_READONLY Rdata_008C5E98 rdata_008C5E98 __asm__("rdata_008C5E98");
extern NFS_COPY_READONLY Rdata_008C5F30 rdata_008C5F30 __asm__("rdata_008C5F30");
extern NFS_COPY_READONLY NfsDouble rdata_008C5FC8 __asm__("rdata_008C5FC8");
extern NFS_COPY_READONLY NfsDouble rdata_008C5FD0 __asm__("rdata_008C5FD0");
extern NFS_COPY_READONLY Rdata_008C5FD8 rdata_008C5FD8 __asm__("rdata_008C5FD8");
extern NFS_COPY_READONLY Rdata_008C60A8 rdata_008C60A8 __asm__("rdata_008C60A8");
extern NFS_COPY_READONLY Rdata_008C60B0 rdata_008C60B0 __asm__("rdata_008C60B0");
extern NFS_COPY_READONLY Rdata_008C613C rdata_008C613C __asm__("rdata_008C613C");
extern NFS_COPY_READONLY Rdata_008C6174 rdata_008C6174 __asm__("rdata_008C6174");
extern NFS_COPY_READONLY Rdata_008C6180 rdata_008C6180 __asm__("rdata_008C6180");
extern NFS_COPY_READONLY Rdata_008C61B4 rdata_008C61B4 __asm__("rdata_008C61B4");
extern NFS_COPY_READONLY Rdata_008C61DC rdata_008C61DC __asm__("rdata_008C61DC");
extern NFS_COPY_READONLY Rdata_008C69D0 rdata_008C69D0 __asm__("rdata_008C69D0");
extern NFS_COPY_READONLY Rdata_008C69DC rdata_008C69DC __asm__("rdata_008C69DC");
extern NFS_COPY_READONLY Rdata_008C69E8 rdata_008C69E8 __asm__("rdata_008C69E8");
extern NFS_COPY_READONLY Rdata_008C69F4 rdata_008C69F4 __asm__("rdata_008C69F4");
extern NFS_COPY_READONLY Rdata_008C6A00 rdata_008C6A00 __asm__("rdata_008C6A00");
extern NFS_COPY_READONLY Rdata_008C6A0C rdata_008C6A0C __asm__("rdata_008C6A0C");
extern NFS_COPY_READONLY Rdata_008C6A18 rdata_008C6A18 __asm__("rdata_008C6A18");
extern NFS_COPY_READONLY Rdata_008C6A24 rdata_008C6A24 __asm__("rdata_008C6A24");
extern NFS_COPY_READONLY Rdata_008C6B64 rdata_008C6B64 __asm__("rdata_008C6B64");
extern NFS_COPY_READONLY Rdata_008C8224 rdata_008C8224 __asm__("rdata_008C8224");
extern NFS_COPY_READONLY Rdata_008C822C rdata_008C822C __asm__("rdata_008C822C");
extern NFS_COPY_READONLY Rdata_008C8234 rdata_008C8234 __asm__("rdata_008C8234");
extern NFS_COPY_READONLY Rdata_008C8360 rdata_008C8360 __asm__("rdata_008C8360");
extern NFS_COPY_READONLY Rdata_008C8440 rdata_008C8440 __asm__("rdata_008C8440");
extern NFS_COPY_READONLY Rdata_008C8458 rdata_008C8458 __asm__("rdata_008C8458");
extern uint32_t data_008EE4E0 __asm__("data_008EE4E0");
extern Data_008EE558 data_008EE558 __asm__("data_008EE558");
extern NfsPtr data_008EE560 __asm__("data_008EE560");
extern float data_008EE564 __asm__("data_008EE564");
extern Data_008EE568 data_008EE568 __asm__("data_008EE568");
extern Data_008EE570 data_008EE570 __asm__("data_008EE570");
extern float data_008EE5B8 __asm__("data_008EE5B8");
extern Data_008EE5BC data_008EE5BC __asm__("data_008EE5BC");
extern uint32_t data_008EE648 __asm__("data_008EE648");
extern uint32_t data_008EE64C __asm__("data_008EE64C");
extern Data_008EE650 data_008EE650 __asm__("data_008EE650");
extern Data_008EE66C data_008EE66C __asm__("data_008EE66C");
extern Data_008EE698 data_008EE698 __asm__("data_008EE698");
extern float data_008EE6C0 __asm__("data_008EE6C0");
extern uint32_t data_008EE6C4 __asm__("data_008EE6C4");
extern Data_008EE6C8 data_008EE6C8 __asm__("data_008EE6C8");
extern Data_008EE6E8 data_008EE6E8 __asm__("data_008EE6E8");
extern Data_008EE704 data_008EE704 __asm__("data_008EE704");
extern Data_008EE714 data_008EE714 __asm__("data_008EE714");
extern Data_008EE724 data_008EE724 __asm__("data_008EE724");
extern Data_008EE744 data_008EE744 __asm__("data_008EE744");
extern Data_008EE754 data_008EE754 __asm__("data_008EE754");
extern uint32_t data_008EE764 __asm__("data_008EE764");
extern float data_008EE768 __asm__("data_008EE768");
extern Data_008EE76C data_008EE76C __asm__("data_008EE76C");
extern Data_008EE780 data_008EE780 __asm__("data_008EE780");
extern Data_008EE7A0 data_008EE7A0 __asm__("data_008EE7A0");
extern Data_008EE7B0 data_008EE7B0 __asm__("data_008EE7B0");
extern Data_008EE7C0 data_008EE7C0 __asm__("data_008EE7C0");
extern Data_008EE7D8 data_008EE7D8 __asm__("data_008EE7D8");
extern Data_008EEA88 data_008EEA88 __asm__("data_008EEA88");
extern Data_008EEA98 data_008EEA98 __asm__("data_008EEA98");
extern NfsPtr data_008EEB04 __asm__("data_008EEB04");
extern Data_008EF9B8 data_008EF9B8 __asm__("data_008EF9B8");
extern Data_008EF9C4 data_008EF9C4 __asm__("data_008EF9C4");
extern Data_008EF9C8 data_008EF9C8 __asm__("data_008EF9C8");
extern Data_008EF9D4 data_008EF9D4 __asm__("data_008EF9D4");
extern Data_008EF9D8 data_008EF9D8 __asm__("data_008EF9D8");
extern Data_008EF9E4 data_008EF9E4 __asm__("data_008EF9E4");
extern Data_008EF9E8 data_008EF9E8 __asm__("data_008EF9E8");
extern Data_008EF9F4 data_008EF9F4 __asm__("data_008EF9F4");
extern Data_008EF9F8 data_008EF9F8 __asm__("data_008EF9F8");
extern Data_008EFA04 data_008EFA04 __asm__("data_008EFA04");
extern Data_008EFA08 data_008EFA08 __asm__("data_008EFA08");
extern Data_008EFA14 data_008EFA14 __asm__("data_008EFA14");
extern Data_008EFA18 data_008EFA18 __asm__("data_008EFA18");
extern Data_008EFA28 data_008EFA28 __asm__("data_008EFA28");
extern Data_008EFA2C data_008EFA2C __asm__("data_008EFA2C");
extern uint32_t data_008EFA3C __asm__("data_008EFA3C");
extern Data_008EFA40 data_008EFA40 __asm__("data_008EFA40");
extern Data_008EFA44 data_008EFA44 __asm__("data_008EFA44");
extern Data_008EFA54 data_008EFA54 __asm__("data_008EFA54");
extern Data_008EFA58 data_008EFA58 __asm__("data_008EFA58");
extern float data_008EFA64 __asm__("data_008EFA64");
extern Data_008EFA68 data_008EFA68 __asm__("data_008EFA68");
extern Data_008EFA6C data_008EFA6C __asm__("data_008EFA6C");
extern Data_008EFA78 data_008EFA78 __asm__("data_008EFA78");
extern Data_008EFA7C data_008EFA7C __asm__("data_008EFA7C");
extern Data_008EFA8C data_008EFA8C __asm__("data_008EFA8C");
extern Data_008EFA90 data_008EFA90 __asm__("data_008EFA90");
extern Data_008EFA9C data_008EFA9C __asm__("data_008EFA9C");
extern Data_008EFAA0 data_008EFAA0 __asm__("data_008EFAA0");
extern Data_008EFAAC data_008EFAAC __asm__("data_008EFAAC");
extern Data_008EFAB0 data_008EFAB0 __asm__("data_008EFAB0");
extern Data_008EFABC data_008EFABC __asm__("data_008EFABC");
extern Data_008EFAC0 data_008EFAC0 __asm__("data_008EFAC0");
extern Data_008EFACC data_008EFACC __asm__("data_008EFACC");
extern Data_008EFAD0 data_008EFAD0 __asm__("data_008EFAD0");
extern Data_008EFADC data_008EFADC __asm__("data_008EFADC");
extern Data_008EFAE0 data_008EFAE0 __asm__("data_008EFAE0");
extern Data_008EFAEC data_008EFAEC __asm__("data_008EFAEC");
extern Data_008EFAF0 data_008EFAF0 __asm__("data_008EFAF0");
extern Data_008EFAFC data_008EFAFC __asm__("data_008EFAFC");
extern Data_008EFB00 data_008EFB00 __asm__("data_008EFB00");
extern Data_008EFB0C data_008EFB0C __asm__("data_008EFB0C");
extern Data_008EFB10 data_008EFB10 __asm__("data_008EFB10");
extern Data_008EFB2C data_008EFB2C __asm__("data_008EFB2C");
extern Data_008EFB30 data_008EFB30 __asm__("data_008EFB30");
extern Data_008EFB3C data_008EFB3C __asm__("data_008EFB3C");
extern Data_008EFB40 data_008EFB40 __asm__("data_008EFB40");
extern Data_008EFB4C data_008EFB4C __asm__("data_008EFB4C");
extern Data_008EFB50 data_008EFB50 __asm__("data_008EFB50");
extern Data_008EFB5C data_008EFB5C __asm__("data_008EFB5C");
extern Data_008EFB60 data_008EFB60 __asm__("data_008EFB60");
extern Data_008EFB6C data_008EFB6C __asm__("data_008EFB6C");
extern Data_008EFB70 data_008EFB70 __asm__("data_008EFB70");
extern Data_008EFB7C data_008EFB7C __asm__("data_008EFB7C");
extern Data_008EFB80 data_008EFB80 __asm__("data_008EFB80");
extern Data_008EFB8C data_008EFB8C __asm__("data_008EFB8C");
extern Data_008EFB90 data_008EFB90 __asm__("data_008EFB90");
extern Data_008EFB9C data_008EFB9C __asm__("data_008EFB9C");
extern Data_008EFBA0 data_008EFBA0 __asm__("data_008EFBA0");
extern Data_008EFBAC data_008EFBAC __asm__("data_008EFBAC");
extern Data_008EFBB0 data_008EFBB0 __asm__("data_008EFBB0");
extern Data_008EFBBC data_008EFBBC __asm__("data_008EFBBC");
extern Data_008EFBC0 data_008EFBC0 __asm__("data_008EFBC0");
extern Data_008EFBCC data_008EFBCC __asm__("data_008EFBCC");
extern Data_008EFBD0 data_008EFBD0 __asm__("data_008EFBD0");
extern Data_008EFBDC data_008EFBDC __asm__("data_008EFBDC");
extern Data_008EFBE0 data_008EFBE0 __asm__("data_008EFBE0");
extern Data_008EFBF0 data_008EFBF0 __asm__("data_008EFBF0");
extern Data_008EFBFC data_008EFBFC __asm__("data_008EFBFC");
extern Data_008EFC00 data_008EFC00 __asm__("data_008EFC00");
extern Data_008EFC0C data_008EFC0C __asm__("data_008EFC0C");
extern Data_008EFC10 data_008EFC10 __asm__("data_008EFC10");
extern Data_008EFC1C data_008EFC1C __asm__("data_008EFC1C");
extern Data_008EFC20 data_008EFC20 __asm__("data_008EFC20");
extern Data_008EFC2C data_008EFC2C __asm__("data_008EFC2C");
extern Data_008EFC30 data_008EFC30 __asm__("data_008EFC30");
extern Data_008EFC3C data_008EFC3C __asm__("data_008EFC3C");
extern Data_008EFC40 data_008EFC40 __asm__("data_008EFC40");
extern Data_008EFC4C data_008EFC4C __asm__("data_008EFC4C");
extern Data_008EFC50 data_008EFC50 __asm__("data_008EFC50");
extern float data_008EFC5C __asm__("data_008EFC5C");
extern Data_008EFC70 data_008EFC70 __asm__("data_008EFC70");
extern Data_008EFC74 data_008EFC74 __asm__("data_008EFC74");
extern Data_008EFC80 data_008EFC80 __asm__("data_008EFC80");
extern Data_008EFC84 data_008EFC84 __asm__("data_008EFC84");
extern Data_008EFC90 data_008EFC90 __asm__("data_008EFC90");
extern Data_008EFCC0 data_008EFCC0 __asm__("data_008EFCC0");
extern uint32_t data_008EFCF0 __asm__("data_008EFCF0");
extern Data_008EFCF4 data_008EFCF4 __asm__("data_008EFCF4");
extern Data_008EFCF8 data_008EFCF8 __asm__("data_008EFCF8");
extern Data_008EFD04 data_008EFD04 __asm__("data_008EFD04");
extern Data_008EFD0C data_008EFD0C __asm__("data_008EFD0C");
extern Data_008EFD58 data_008EFD58 __asm__("data_008EFD58");
extern Data_008EFD5C data_008EFD5C __asm__("data_008EFD5C");
extern Data_008EFD68 data_008EFD68 __asm__("data_008EFD68");
extern Data_008EFD6C data_008EFD6C __asm__("data_008EFD6C");
extern uint32_t data_008EFD78 __asm__("data_008EFD78");
extern uint32_t data_008EFD7C __asm__("data_008EFD7C");
extern Data_008EFD80 data_008EFD80 __asm__("data_008EFD80");
extern Data_008EFD84 data_008EFD84 __asm__("data_008EFD84");
extern Data_008EFD88 data_008EFD88 __asm__("data_008EFD88");
extern Data_008EFD94 data_008EFD94 __asm__("data_008EFD94");
extern Data_008EFD98 data_008EFD98 __asm__("data_008EFD98");
extern Data_008EFDA4 data_008EFDA4 __asm__("data_008EFDA4");
extern Data_008EFDA8 data_008EFDA8 __asm__("data_008EFDA8");
extern Data_008EFDB4 data_008EFDB4 __asm__("data_008EFDB4");
extern Data_008EFDB8 data_008EFDB8 __asm__("data_008EFDB8");
extern Data_008EFDC4 data_008EFDC4 __asm__("data_008EFDC4");
extern Data_008EFDC8 data_008EFDC8 __asm__("data_008EFDC8");
extern Data_008EFDD4 data_008EFDD4 __asm__("data_008EFDD4");
extern Data_008EFDD8 data_008EFDD8 __asm__("data_008EFDD8");
extern Data_008EFDE4 data_008EFDE4 __asm__("data_008EFDE4");
extern Data_008EFDE8 data_008EFDE8 __asm__("data_008EFDE8");
extern Data_008EFDF4 data_008EFDF4 __asm__("data_008EFDF4");
extern Data_008EFDF8 data_008EFDF8 __asm__("data_008EFDF8");
extern Data_008F0230 data_008F0230 __asm__("data_008F0230");
extern Data_008F0238 data_008F0238 __asm__("data_008F0238");
extern Data_008F0240 data_008F0240 __asm__("data_008F0240");
extern Data_008F0248 data_008F0248 __asm__("data_008F0248");
extern Data_008F0250 data_008F0250 __asm__("data_008F0250");
extern Data_008F0258 data_008F0258 __asm__("data_008F0258");
extern Data_008F0260 data_008F0260 __asm__("data_008F0260");
extern Data_008F0268 data_008F0268 __asm__("data_008F0268");
extern Data_008F0270 data_008F0270 __asm__("data_008F0270");
extern Data_008F0278 data_008F0278 __asm__("data_008F0278");
extern Data_008F0280 data_008F0280 __asm__("data_008F0280");
extern Data_008F0288 data_008F0288 __asm__("data_008F0288");
extern Data_008F0290 data_008F0290 __asm__("data_008F0290");
extern Data_008F0298 data_008F0298 __asm__("data_008F0298");
extern Data_008F02A0 data_008F02A0 __asm__("data_008F02A0");
extern Data_008F02A8 data_008F02A8 __asm__("data_008F02A8");
extern Data_008F02B0 data_008F02B0 __asm__("data_008F02B0");
extern Data_008F02B8 data_008F02B8 __asm__("data_008F02B8");
extern Data_008F02C0 data_008F02C0 __asm__("data_008F02C0");
extern Data_008F02C8 data_008F02C8 __asm__("data_008F02C8");
extern Data_008F02D0 data_008F02D0 __asm__("data_008F02D0");
extern Data_008F02D8 data_008F02D8 __asm__("data_008F02D8");
extern Data_008F02E0 data_008F02E0 __asm__("data_008F02E0");
extern Data_008F02E8 data_008F02E8 __asm__("data_008F02E8");
extern Data_008F02F0 data_008F02F0 __asm__("data_008F02F0");
extern Data_008F02F8 data_008F02F8 __asm__("data_008F02F8");
extern Data_008F0300 data_008F0300 __asm__("data_008F0300");
extern Data_008F0308 data_008F0308 __asm__("data_008F0308");
extern Data_008F0310 data_008F0310 __asm__("data_008F0310");
extern Data_008F0318 data_008F0318 __asm__("data_008F0318");
extern Data_008F0320 data_008F0320 __asm__("data_008F0320");
extern Data_008F0328 data_008F0328 __asm__("data_008F0328");
extern Data_008F0330 data_008F0330 __asm__("data_008F0330");
extern Data_008F0338 data_008F0338 __asm__("data_008F0338");
extern Data_008F0340 data_008F0340 __asm__("data_008F0340");
extern Data_008F0348 data_008F0348 __asm__("data_008F0348");
extern Data_008F0350 data_008F0350 __asm__("data_008F0350");
extern Data_008F0358 data_008F0358 __asm__("data_008F0358");
extern Data_008F0360 data_008F0360 __asm__("data_008F0360");
extern Data_008F0368 data_008F0368 __asm__("data_008F0368");
extern Data_008F0370 data_008F0370 __asm__("data_008F0370");
extern Data_008F0378 data_008F0378 __asm__("data_008F0378");
extern Data_008F0394 data_008F0394 __asm__("data_008F0394");
extern Data_008F2268 data_008F2268 __asm__("data_008F2268");
extern float data_00901BC4 __asm__("data_00901BC4");
extern Data_009020A0 data_009020A0 __asm__("data_009020A0");
extern Data_0090BB90 data_0090BB90 __asm__("data_0090BB90");
extern Data_0090BBC0 data_0090BBC0 __asm__("data_0090BBC0");
extern uint32_t data_0090BCE0 __asm__("data_0090BCE0");
extern uint32_t data_0090BCE4 __asm__("data_0090BCE4");
extern Data_0090C540 data_0090C540 __asm__("data_0090C540");
extern Data_0090C568 data_0090C568 __asm__("data_0090C568");
extern uint8_t data_0090D1E0 __asm__("data_0090D1E0");
extern Data_0090D1E1 data_0090D1E1 __asm__("data_0090D1E1");
extern Data_0090D1E4 data_0090D1E4 __asm__("data_0090D1E4");
extern uint32_t data_0090D24C __asm__("data_0090D24C");
extern Data_0090D250 data_0090D250 __asm__("data_0090D250");
extern uint32_t data_0090D270 __asm__("data_0090D270");
extern uint32_t data_0090D274 __asm__("data_0090D274");
extern uint32_t data_0090D278 __asm__("data_0090D278");
extern uint32_t data_0090D27C __asm__("data_0090D27C");
extern uint32_t data_0090D280 __asm__("data_0090D280");
extern Data_0090D284 data_0090D284 __asm__("data_0090D284");
extern Data_0090D334 data_0090D334 __asm__("data_0090D334");
extern Data_0090D4E4 data_0090D4E4 __asm__("data_0090D4E4");
extern Data_0090DB20 data_0090DB20 __asm__("data_0090DB20");
extern uint32_t bss_0091176C __asm__("bss_0091176C");
extern uint32_t bss_00911770 __asm__("bss_00911770");
extern uint32_t bss_00911774 __asm__("bss_00911774");
extern uint32_t bss_00911778 __asm__("bss_00911778");
extern uint32_t bss_0091177C __asm__("bss_0091177C");
extern uint32_t bss_00911780 __asm__("bss_00911780");
extern uint32_t bss_00911784 __asm__("bss_00911784");
extern uint32_t bss_00911788 __asm__("bss_00911788");
extern uint32_t bss_0091178C __asm__("bss_0091178C");
extern uint32_t bss_00911790 __asm__("bss_00911790");
extern uint32_t bss_00911794 __asm__("bss_00911794");
extern uint32_t bss_00911798 __asm__("bss_00911798");
extern uint32_t bss_0091179C __asm__("bss_0091179C");
extern uint32_t bss_009117A0 __asm__("bss_009117A0");
extern uint32_t bss_009117A4 __asm__("bss_009117A4");
extern uint32_t bss_009117A8 __asm__("bss_009117A8");
extern uint32_t bss_009117AC __asm__("bss_009117AC");
extern uint32_t bss_009117B0 __asm__("bss_009117B0");
extern uint32_t bss_009117B4 __asm__("bss_009117B4");
extern uint32_t bss_009117B8 __asm__("bss_009117B8");
extern uint32_t bss_009117BC __asm__("bss_009117BC");
extern uint32_t bss_009117C0 __asm__("bss_009117C0");
extern uint32_t bss_009117C4 __asm__("bss_009117C4");
extern uint32_t bss_009117C8 __asm__("bss_009117C8");
extern uint32_t bss_009117CC __asm__("bss_009117CC");
extern NfsPtr bss_009117E4 __asm__("bss_009117E4");
extern uint32_t bss_00911804 __asm__("bss_00911804");
extern uint32_t bss_00911808 __asm__("bss_00911808");
extern uint32_t bss_00911810 __asm__("bss_00911810");
extern audio::CsisFunctionHandle bss_009923DC __asm__("bss_009923DC");
extern audio::CsisFunctionHandle bss_009923EC __asm__("bss_009923EC");
extern audio::CsisFunctionHandle bss_009923F4 __asm__("bss_009923F4");
extern audio::CsisFunctionHandle bss_00992404 __asm__("bss_00992404");
extern audio::CsisFunctionHandle bss_0099240C __asm__("bss_0099240C");
extern audio::CsisFunctionHandle bss_00992414 __asm__("bss_00992414");
extern audio::CsisFunctionHandle bss_00992424 __asm__("bss_00992424");
extern audio::CsisFunctionHandle bss_0099242C __asm__("bss_0099242C");
extern audio::CsisFunctionHandle bss_00992434 __asm__("bss_00992434");
extern audio::CsisFunctionHandle bss_0099243C __asm__("bss_0099243C");
extern audio::CsisFunctionHandle bss_0099244C __asm__("bss_0099244C");
extern audio::CsisFunctionHandle bss_00992454 __asm__("bss_00992454");
extern audio::CsisFunctionHandle bss_0099246C __asm__("bss_0099246C");
extern audio::CsisFunctionHandle bss_00992474 __asm__("bss_00992474");
extern audio::CsisFunctionHandle bss_00992484 __asm__("bss_00992484");
extern audio::CsisFunctionHandle bss_0099248C __asm__("bss_0099248C");
extern audio::CsisFunctionHandle bss_00992494 __asm__("bss_00992494");
extern audio::CsisFunctionHandle bss_0099249C __asm__("bss_0099249C");
extern audio::CsisFunctionHandle bss_009924A4 __asm__("bss_009924A4");
extern audio::CsisFunctionHandle bss_009924AC __asm__("bss_009924AC");
extern audio::CsisFunctionHandle bss_009924B4 __asm__("bss_009924B4");
extern audio::CsisFunctionHandle bss_009924BC __asm__("bss_009924BC");
extern audio::CsisFunctionHandle bss_009924D4 __asm__("bss_009924D4");
extern audio::CsisFunctionHandle bss_009924DC __asm__("bss_009924DC");
extern audio::CsisFunctionHandle bss_009924EC __asm__("bss_009924EC");
extern audio::CsisFunctionHandle bss_0099251C __asm__("bss_0099251C");
extern audio::CsisFunctionHandle bss_00992534 __asm__("bss_00992534");
extern audio::CsisFunctionHandle bss_0099253C __asm__("bss_0099253C");
extern audio::CsisFunctionHandle bss_00992544 __asm__("bss_00992544");
extern audio::CsisFunctionHandle bss_0099255C __asm__("bss_0099255C");
extern audio::CsisFunctionHandle bss_00992584 __asm__("bss_00992584");
extern audio::CsisFunctionHandle bss_009925AC __asm__("bss_009925AC");
extern audio::CsisFunctionHandle bss_009925B4 __asm__("bss_009925B4");
extern audio::CsisFunctionHandle bss_009925BC __asm__("bss_009925BC");
extern audio::CsisFunctionHandle bss_009925C4 __asm__("bss_009925C4");
extern audio::CsisFunctionHandle bss_009925D4 __asm__("bss_009925D4");
extern audio::CsisFunctionHandle bss_009925DC __asm__("bss_009925DC");
extern audio::CsisFunctionHandle bss_009925E4 __asm__("bss_009925E4");
extern audio::CsisFunctionHandle bss_009925EC __asm__("bss_009925EC");
extern audio::CsisFunctionHandle bss_009925FC __asm__("bss_009925FC");
extern audio::CsisFunctionHandle bss_00992604 __asm__("bss_00992604");
extern audio::CsisFunctionHandle bss_0099260C __asm__("bss_0099260C");
extern audio::CsisFunctionHandle bss_00992614 __asm__("bss_00992614");
extern audio::CsisFunctionHandle bss_00992634 __asm__("bss_00992634");
extern audio::CsisFunctionHandle bss_00992654 __asm__("bss_00992654");
extern audio::CsisFunctionHandle bss_00992664 __asm__("bss_00992664");
extern audio::CsisFunctionHandle bss_00992678 __asm__("bss_00992678");
extern audio::CsisFunctionHandle bss_00992688 __asm__("bss_00992688");
extern audio::CsisFunctionHandle bss_00992698 __asm__("bss_00992698");
extern audio::CsisFunctionHandle bss_009926A8 __asm__("bss_009926A8");
extern audio::CsisFunctionHandle bss_009926C0 __asm__("bss_009926C0");
extern audio::CsisFunctionHandle bss_009926CC __asm__("bss_009926CC");
extern audio::CsisFunctionHandle bss_009926D8 __asm__("bss_009926D8");
extern audio::CsisFunctionHandle bss_009926E0 __asm__("bss_009926E0");
extern audio::CsisFunctionHandle bss_00992708 __asm__("bss_00992708");
extern audio::CsisFunctionHandle bss_00993C58 __asm__("bss_00993C58");
extern audio::CsisFunctionHandle bss_00993C70 __asm__("bss_00993C70");
extern audio::CsisFunctionHandle bss_00993C80 __asm__("bss_00993C80");
extern audio::CsisFunctionHandle bss_00993C88 __asm__("bss_00993C88");
extern audio::CsisFunctionHandle bss_00993C98 __asm__("bss_00993C98");
extern audio::CsisFunctionHandle bss_00993CA0 __asm__("bss_00993CA0");
extern audio::CsisFunctionHandle bss_00993CB0 __asm__("bss_00993CB0");
extern audio::CsisFunctionHandle bss_00993CB8 __asm__("bss_00993CB8");

extern audio::CsisFunctionHandle bss_00992314 __asm__("bss_00992314");
extern audio::CsisFunctionHandle bss_0099231C __asm__("bss_0099231C");
extern audio::CsisFunctionHandle bss_0099232C __asm__("bss_0099232C");
extern audio::CsisFunctionHandle bss_00992334 __asm__("bss_00992334");
extern audio::CsisFunctionHandle bss_0099234C __asm__("bss_0099234C");
extern audio::CsisFunctionHandle bss_00992354 __asm__("bss_00992354");
extern audio::CsisFunctionHandle bss_0099235C __asm__("bss_0099235C");
extern audio::CsisFunctionHandle bss_0099236C __asm__("bss_0099236C");
extern audio::CsisFunctionHandle bss_0099237C __asm__("bss_0099237C");
extern audio::CsisFunctionHandle bss_00992384 __asm__("bss_00992384");
extern audio::CsisFunctionHandle bss_00992394 __asm__("bss_00992394");
extern audio::CsisFunctionHandle bss_009923A4 __asm__("bss_009923A4");
extern audio::CsisFunctionHandle bss_009923BC __asm__("bss_009923BC");
extern audio::CsisFunctionHandle bss_009923C4 __asm__("bss_009923C4");

extern Bss_00911814 bss_00911814 __asm__("bss_00911814");
extern Bss_00911E98 bss_00911E98 __asm__("bss_00911E98");
extern Bss_00911E9C bss_00911E9C __asm__("bss_00911E9C");
extern NfsPtr bss_00911EBC __asm__("bss_00911EBC");
extern Bss_00911EC0 bss_00911EC0 __asm__("bss_00911EC0");
extern Bss_00911ED4 bss_00911ED4 __asm__("bss_00911ED4");
extern Bss_00911EE4 bss_00911EE4 __asm__("bss_00911EE4");
extern uint32_t bss_00911EF0 __asm__("bss_00911EF0");
extern uint32_t bss_00911EF4 __asm__("bss_00911EF4");
extern uint32_t bss_00911EF8 __asm__("bss_00911EF8");
extern uint32_t bss_00911EFC __asm__("bss_00911EFC");
extern Bss_00911F00 bss_00911F00 __asm__("bss_00911F00");
extern Bss_00911F10 bss_00911F10 __asm__("bss_00911F10");
extern Bss_00911F18 bss_00911F18 __asm__("bss_00911F18");
extern uint32_t bss_00911F54 __asm__("bss_00911F54");
extern NfsPtr bss_00911F58 __asm__("bss_00911F58");
extern uint32_t bss_00911F5C __asm__("bss_00911F5C");
extern NfsPtr bss_00911F60 __asm__("bss_00911F60");
extern NfsPtr bss_00911F64 __asm__("bss_00911F64");
extern NfsPtr bss_00911F68 __asm__("bss_00911F68");
extern NfsPtr bss_00911F6C __asm__("bss_00911F6C");
extern NfsPtr bss_00911F70 __asm__("bss_00911F70");
extern uint32_t bss_00911F74 __asm__("bss_00911F74");
extern uint32_t bss_00911F78 __asm__("bss_00911F78");
extern NfsPtr bss_00911F7C __asm__("bss_00911F7C");
extern uint32_t bss_00911F84 __asm__("bss_00911F84");
extern uint32_t bss_00911F88 __asm__("bss_00911F88");
extern NfsPtr bss_00911F8C __asm__("bss_00911F8C");
extern NfsPtr bss_00911F90 __asm__("bss_00911F90");
extern Bss_00911F94 bss_00911F94 __asm__("bss_00911F94");
extern Bss_00911F9C bss_00911F9C __asm__("bss_00911F9C");
extern uint32_t bss_00911FA0 __asm__("bss_00911FA0");
extern uint32_t bss_00911FA4 __asm__("bss_00911FA4");
extern Bss_00911FBC bss_00911FBC __asm__("bss_00911FBC");
extern uint32_t bss_00911FC8 __asm__("bss_00911FC8");
extern Bss_00911FCC bss_00911FCC __asm__("bss_00911FCC");
extern uint32_t bss_00911FE0 __asm__("bss_00911FE0");
extern uint8_t bss_00911FE4 __asm__("bss_00911FE4");
extern Bss_00911FE5 bss_00911FE5 __asm__("bss_00911FE5");
extern uint8_t bss_00911FF8 __asm__("bss_00911FF8");
extern uint8_t bss_00911FF9 __asm__("bss_00911FF9");
extern Bss_00911FFA bss_00911FFA __asm__("bss_00911FFA");
extern Bss_0091205C bss_0091205C __asm__("bss_0091205C");
extern Bss_0091206C bss_0091206C __asm__("bss_0091206C");
extern uint32_t bss_00912078 __asm__("bss_00912078");
extern Bss_0091207C bss_0091207C __asm__("bss_0091207C");
extern uint32_t bss_00912088 __asm__("bss_00912088");
extern Bss_0091208C bss_0091208C __asm__("bss_0091208C");
extern Bss_009120B4 bss_009120B4 __asm__("bss_009120B4");
extern NfsPtr bss_009120C4 __asm__("bss_009120C4");
extern Bss_009120C8 bss_009120C8 __asm__("bss_009120C8");
extern Bss_009120D0 bss_009120D0 __asm__("bss_009120D0");
extern Bss_009120D8 bss_009120D8 __asm__("bss_009120D8");
extern uint32_t bss_009120DC __asm__("bss_009120DC");
extern uint32_t bss_009120E0 __asm__("bss_009120E0");
extern NfsPtr bss_009120E4 __asm__("bss_009120E4");
extern uint32_t bss_009120E8 __asm__("bss_009120E8");
extern Bss_009120EC bss_009120EC __asm__("bss_009120EC");
extern Bss_00912120 bss_00912120 __asm__("bss_00912120");
extern uint32_t bss_00912128 __asm__("bss_00912128");
extern uint32_t bss_0091212C __asm__("bss_0091212C");
extern NfsPtr bss_00912130 __asm__("bss_00912130");
extern NfsPtr bss_00912134 __asm__("bss_00912134");
extern Bss_00912138 bss_00912138 __asm__("bss_00912138");
extern Bss_009121CC bss_009121CC __asm__("bss_009121CC");
extern Bss_00912270 bss_00912270 __asm__("bss_00912270");
extern Bss_00912398 bss_00912398 __asm__("bss_00912398");
extern uint32_t bss_009123E0 __asm__("bss_009123E0");
extern Bss_009123E4 bss_009123E4 __asm__("bss_009123E4");
extern Bss_009123EC bss_009123EC __asm__("bss_009123EC");
extern uint32_t bss_00912824 __asm__("bss_00912824");
extern Bss_00912828 bss_00912828 __asm__("bss_00912828");
extern uint32_t bss_00913BD8 __asm__("bss_00913BD8");
extern float bss_00913C40 __asm__("bss_00913C40");
extern uint32_t bss_00913C44 __asm__("bss_00913C44");
extern uint32_t bss_00913F30 __asm__("bss_00913F30");
extern uint32_t bss_00913F34 __asm__("bss_00913F34");
extern NfsPtr bss_00914290 __asm__("bss_00914290");
extern NfsPtr bss_00914294 __asm__("bss_00914294");
extern uint32_t bss_00914298 __asm__("bss_00914298");
extern uint32_t bss_0091429C __asm__("bss_0091429C");
extern NfsPtr bss_009142A0 __asm__("bss_009142A0");
extern Bss_009142A4 bss_009142A4 __asm__("bss_009142A4");
extern Bss_009142AC bss_009142AC __asm__("bss_009142AC");
extern Bss_009142B4 bss_009142B4 __asm__("bss_009142B4");
extern Bss_009142BC bss_009142BC __asm__("bss_009142BC");
extern NfsPtr bss_009142D4 __asm__("bss_009142D4");
extern uint8_t bss_009142E4 __asm__("bss_009142E4");
extern Bss_009142E5 bss_009142E5 __asm__("bss_009142E5");
extern Bss_009142E7 bss_009142E7 __asm__("bss_009142E7");
extern Bss_009142EC bss_009142EC __asm__("bss_009142EC");
extern uint32_t bss_009142F0 __asm__("bss_009142F0");
extern Bss_009142F4 bss_009142F4 __asm__("bss_009142F4");
extern Bss_00914318 bss_00914318 __asm__("bss_00914318");
extern Bss_00914324 bss_00914324 __asm__("bss_00914324");
extern NfsPtr bss_0091432C __asm__("bss_0091432C");
extern Bss_00914330 bss_00914330 __asm__("bss_00914330");
extern Bss_00914354 bss_00914354 __asm__("bss_00914354");
extern float bss_00914358 __asm__("bss_00914358");
extern NfsPtr bss_0091435C __asm__("bss_0091435C");
extern Bss_00914360 bss_00914360 __asm__("bss_00914360");
extern Bss_0091436C bss_0091436C __asm__("bss_0091436C");
extern uint32_t bss_009143FC __asm__("bss_009143FC");
extern Bss_00914414 bss_00914414 __asm__("bss_00914414");
extern uint32_t bss_0091441C __asm__("bss_0091441C");
extern uint32_t bss_00914420 __asm__("bss_00914420");
extern Bss_00914424 bss_00914424 __asm__("bss_00914424");
extern float bss_00914524 __asm__("bss_00914524");
extern Bss_00914528 bss_00914528 __asm__("bss_00914528");
extern Bss_00914540 bss_00914540 __asm__("bss_00914540");
extern float bss_00914544 __asm__("bss_00914544");
extern Bss_00914548 bss_00914548 __asm__("bss_00914548");
extern Bss_009145B0 bss_009145B0 __asm__("bss_009145B0");
extern uint32_t bss_009145D8 __asm__("bss_009145D8");
extern uint32_t bss_009145DC __asm__("bss_009145DC");
extern uint32_t bss_009145E0 __asm__("bss_009145E0");
extern uint32_t bss_009145E4 __asm__("bss_009145E4");
extern uint32_t bss_009145E8 __asm__("bss_009145E8");
extern uint32_t bss_009145EC __asm__("bss_009145EC");
extern uint32_t bss_009145F0 __asm__("bss_009145F0");
extern uint32_t bss_009145F4 __asm__("bss_009145F4");
extern Bss_0091474C bss_0091474C __asm__("bss_0091474C");
extern uint32_t bss_00914768 __asm__("bss_00914768");
extern uint32_t bss_0091476C __asm__("bss_0091476C");
extern uint32_t bss_00914770 __asm__("bss_00914770");
extern uint32_t bss_00914774 __asm__("bss_00914774");
extern Bss_009147D4 bss_009147D4 __asm__("bss_009147D4");
extern Bss_009147DC bss_009147DC __asm__("bss_009147DC");
extern Bss_009147E4 bss_009147E4 __asm__("bss_009147E4");
extern Bss_009147EC bss_009147EC __asm__("bss_009147EC");
extern Bss_009147F4 bss_009147F4 __asm__("bss_009147F4");
extern Bss_009147FC bss_009147FC __asm__("bss_009147FC");
extern Bss_00914804 bss_00914804 __asm__("bss_00914804");
extern Bss_0091480C bss_0091480C __asm__("bss_0091480C");
extern Bss_00914814 bss_00914814 __asm__("bss_00914814");
extern Bss_0091481C bss_0091481C __asm__("bss_0091481C");
extern Bss_00914824 bss_00914824 __asm__("bss_00914824");
extern Bss_0091482C bss_0091482C __asm__("bss_0091482C");
extern Bss_00914834 bss_00914834 __asm__("bss_00914834");
extern Bss_0091483C bss_0091483C __asm__("bss_0091483C");
extern Bss_00914844 bss_00914844 __asm__("bss_00914844");
extern Bss_0091484C bss_0091484C __asm__("bss_0091484C");
extern Bss_00914854 bss_00914854 __asm__("bss_00914854");
extern Bss_0091485C bss_0091485C __asm__("bss_0091485C");
extern Bss_00914864 bss_00914864 __asm__("bss_00914864");
extern Bss_0091486C bss_0091486C __asm__("bss_0091486C");
extern Bss_00914874 bss_00914874 __asm__("bss_00914874");
extern Bss_0091487C bss_0091487C __asm__("bss_0091487C");
extern Bss_00914884 bss_00914884 __asm__("bss_00914884");
extern Bss_0091488C bss_0091488C __asm__("bss_0091488C");
extern Bss_00914894 bss_00914894 __asm__("bss_00914894");
extern Bss_0091489C bss_0091489C __asm__("bss_0091489C");
extern Bss_009148A4 bss_009148A4 __asm__("bss_009148A4");
extern Bss_009148AC bss_009148AC __asm__("bss_009148AC");
extern Bss_009148B4 bss_009148B4 __asm__("bss_009148B4");
extern Bss_009148BC bss_009148BC __asm__("bss_009148BC");
extern Bss_009148C4 bss_009148C4 __asm__("bss_009148C4");
extern Bss_009148CC bss_009148CC __asm__("bss_009148CC");
extern Bss_009148D4 bss_009148D4 __asm__("bss_009148D4");
extern Bss_009148F8 bss_009148F8 __asm__("bss_009148F8");
extern Bss_0091491C bss_0091491C __asm__("bss_0091491C");
extern Bss_00914924 bss_00914924 __asm__("bss_00914924");
extern Bss_00914934 bss_00914934 __asm__("bss_00914934");
extern Bss_0091493C bss_0091493C __asm__("bss_0091493C");
extern Bss_00914944 bss_00914944 __asm__("bss_00914944");
extern Bss_0091494C bss_0091494C __asm__("bss_0091494C");
extern Bss_00914A28 bss_00914A28 __asm__("bss_00914A28");
extern Bss_00914A30 bss_00914A30 __asm__("bss_00914A30");
extern Bss_00914A4C bss_00914A4C __asm__("bss_00914A4C");
extern Bss_00914A54 bss_00914A54 __asm__("bss_00914A54");
extern Bss_00914A7C bss_00914A7C __asm__("bss_00914A7C");
extern Bss_00914A84 bss_00914A84 __asm__("bss_00914A84");
extern uint32_t bss_00914AB4 __asm__("bss_00914AB4");
extern Bss_00914AB8 bss_00914AB8 __asm__("bss_00914AB8");
extern uint32_t bss_00914ABC __asm__("bss_00914ABC");
extern uint32_t bss_00914AC0 __asm__("bss_00914AC0");
extern uint32_t bss_00914AC4 __asm__("bss_00914AC4");
extern uint32_t bss_00914AC8 __asm__("bss_00914AC8");
extern uint32_t bss_00914ACC __asm__("bss_00914ACC");
extern uint32_t bss_00914AD0 __asm__("bss_00914AD0");
extern uint32_t bss_00914AD4 __asm__("bss_00914AD4");
extern uint32_t bss_00914AD8 __asm__("bss_00914AD8");
extern uint32_t bss_00914ADC __asm__("bss_00914ADC");
extern uint32_t bss_00914AE0 __asm__("bss_00914AE0");
extern uint32_t bss_00914AE4 __asm__("bss_00914AE4");
extern Bss_00914AE8 bss_00914AE8 __asm__("bss_00914AE8");
extern uint32_t bss_00914AF4 __asm__("bss_00914AF4");
extern float bss_00914AF8 __asm__("bss_00914AF8");
extern uint32_t bss_00914AFC __asm__("bss_00914AFC");
extern uint32_t bss_00914B00 __asm__("bss_00914B00");
extern uint32_t bss_00914B04 __asm__("bss_00914B04");
extern Bss_009260A8 bss_009260A8 __asm__("bss_009260A8");
extern Bss_009260B2 bss_009260B2 __asm__("bss_009260B2");
extern Bss_0099221C bss_0099221C __asm__("bss_0099221C");
extern Bss_00992224 bss_00992224 __asm__("bss_00992224");
extern NfsPtr bss_0099222C __asm__("nisSpeechModuleSlot");
extern uint32_t bss_00992238 __asm__("bss_00992238");
extern Bss_0099223C bss_0099223C __asm__("bss_0099223C");
extern NfsPtr bss_00992240 __asm__("bss_00992240");
extern uint32_t bss_00992248 __asm__("bss_00992248");
extern uint32_t bss_0099224C __asm__("bss_0099224C");
extern float bss_00992250 __asm__("bss_00992250");
extern uint32_t bss_00992254 __asm__("bss_00992254");
extern float bss_00992258 __asm__("bss_00992258");
extern Bss_00992260 bss_00992260 __asm__("bss_00992260");
extern Bss_00992264 bss_00992264 __asm__("bss_00992264");
extern NfsPtr bss_0099226C __asm__("bss_0099226C");
extern NfsPtr bss_00992270 __asm__("bss_00992270");
extern NfsPtr bss_00992274 __asm__("bss_00992274");
extern uint32_t bss_00992278 __asm__("bss_00992278");
extern NfsPtr bss_0099227C __asm__("bss_0099227C");
extern NfsPtr bss_00992280 __asm__("bss_00992280");
extern NfsPtr bss_00992284 __asm__("bss_00992284");
extern NfsPtr bss_00992288 __asm__("bss_00992288");
extern uint32_t bss_0099228C __asm__("bss_0099228C");
extern NfsPtr bss_00992290 __asm__("bss_00992290");
extern uint32_t bss_009922A0 __asm__("bss_009922A0");
extern uint32_t bss_009922A4 __asm__("bss_009922A4");
extern uint32_t bss_009922A8 __asm__("bss_009922A8");
extern Bss_009922AC bss_009922AC __asm__("bss_009922AC");
extern Bss_009922B4 bss_009922B4 __asm__("bss_009922B4");
extern uint32_t bss_009922BC __asm__("bss_009922BC");
extern uint32_t bss_009922C0 __asm__("bss_009922C0");
extern float bss_009922C4 __asm__("bss_009922C4");
extern Bss_0099230C bss_0099230C __asm__("bss_0099230C");
extern Bss_00992324 bss_00992324 __asm__("bss_00992324");
extern Bss_0099233C bss_0099233C __asm__("bss_0099233C");
extern Bss_00992344 bss_00992344 __asm__("bss_00992344");
extern Bss_00992364 bss_00992364 __asm__("bss_00992364");
extern Bss_00992374 bss_00992374 __asm__("bss_00992374");
extern Bss_0099238C bss_0099238C __asm__("bss_0099238C");
extern Bss_0099239C bss_0099239C __asm__("bss_0099239C");
extern Bss_009923AC bss_009923AC __asm__("bss_009923AC");
extern Bss_009923B4 bss_009923B4 __asm__("bss_009923B4");
extern Bss_009923CC bss_009923CC __asm__("bss_009923CC");
extern Bss_009923D4 bss_009923D4 __asm__("bss_009923D4");
extern Bss_009923E4 bss_009923E4 __asm__("bss_009923E4");
extern Bss_009923FC bss_009923FC __asm__("bss_009923FC");
extern Bss_0099241C bss_0099241C __asm__("bss_0099241C");
extern Bss_00992444 bss_00992444 __asm__("bss_00992444");
extern Bss_0099245C bss_0099245C __asm__("bss_0099245C");
extern Bss_00992464 bss_00992464 __asm__("bss_00992464");
extern Bss_0099247C bss_0099247C __asm__("bss_0099247C");
extern Bss_009924C4 bss_009924C4 __asm__("bss_009924C4");
extern Bss_009924CC bss_009924CC __asm__("bss_009924CC");
extern Bss_009924E4 bss_009924E4 __asm__("bss_009924E4");
extern Bss_009924F4 bss_009924F4 __asm__("bss_009924F4");
extern Bss_009924FC bss_009924FC __asm__("bss_009924FC");
extern Bss_00992504 bss_00992504 __asm__("bss_00992504");
extern Bss_0099250C bss_0099250C __asm__("bss_0099250C");
extern Bss_00992514 bss_00992514 __asm__("bss_00992514");
extern Bss_00992524 bss_00992524 __asm__("bss_00992524");
extern Bss_0099252C bss_0099252C __asm__("bss_0099252C");
extern Bss_0099254C bss_0099254C __asm__("bss_0099254C");
extern Bss_00992554 bss_00992554 __asm__("bss_00992554");
extern Bss_00992564 bss_00992564 __asm__("bss_00992564");
extern Bss_0099256C bss_0099256C __asm__("bss_0099256C");
extern Bss_00992574 bss_00992574 __asm__("bss_00992574");
extern Bss_0099257C bss_0099257C __asm__("bss_0099257C");
extern Bss_0099258C bss_0099258C __asm__("bss_0099258C");
extern Bss_00992594 bss_00992594 __asm__("bss_00992594");
extern Bss_0099259C bss_0099259C __asm__("bss_0099259C");
extern Bss_009925A4 bss_009925A4 __asm__("bss_009925A4");
extern Bss_009925CC bss_009925CC __asm__("bss_009925CC");
extern Bss_009925F4 bss_009925F4 __asm__("bss_009925F4");
extern Bss_0099261C bss_0099261C __asm__("bss_0099261C");
extern Bss_00992624 bss_00992624 __asm__("bss_00992624");
extern Bss_0099262C bss_0099262C __asm__("bss_0099262C");
extern Bss_0099263C bss_0099263C __asm__("bss_0099263C");
extern Bss_00992644 bss_00992644 __asm__("bss_00992644");
extern Bss_0099264C bss_0099264C __asm__("bss_0099264C");
extern Bss_0099265C bss_0099265C __asm__("bss_0099265C");
extern Bss_0099266C bss_0099266C __asm__("bss_0099266C");
extern Bss_00992680 bss_00992680 __asm__("bss_00992680");
extern Bss_00992690 bss_00992690 __asm__("bss_00992690");
extern Bss_009926A0 bss_009926A0 __asm__("bss_009926A0");
extern Bss_009926B0 bss_009926B0 __asm__("bss_009926B0");
extern Bss_009926B8 bss_009926B8 __asm__("bss_009926B8");
extern Bss_009926F4 bss_009926F4 __asm__("bss_009926F4");
extern Bss_00992700 bss_00992700 __asm__("bss_00992700");
extern Bss_00992710 bss_00992710 __asm__("bss_00992710");
extern uint32_t bss_009933A4 __asm__("bss_009933A4");
extern Bss_00993C44 bss_00993C44 __asm__("bss_00993C44");
extern Bss_00993C60 bss_00993C60 __asm__("bss_00993C60");
extern Bss_00993C68 bss_00993C68 __asm__("bss_00993C68");
extern Bss_00993C78 bss_00993C78 __asm__("bss_00993C78");
extern Bss_00993C90 bss_00993C90 __asm__("bss_00993C90");
extern Bss_00993CA8 bss_00993CA8 __asm__("bss_00993CA8");
extern Bss_00993CC0 bss_00993CC0 __asm__("bss_00993CC0");
extern Bss_00993CD8 bss_00993CD8 __asm__("bss_00993CD8");
extern Bss_00993F08 bss_00993F08 __asm__("bss_00993F08");
extern uint32_t bss_00993F1C __asm__("bss_00993F1C");
extern uint32_t bss_00993F20 __asm__("bss_00993F20");
extern Bss_00993F24 bss_00993F24 __asm__("bss_00993F24");
extern Bss_00993F28 bss_00993F28 __asm__("bss_00993F28");
extern float bss_00993F34 __asm__("bss_00993F34");
extern float bss_00993F38 __asm__("bss_00993F38");
extern float bss_00993F3C __asm__("bss_00993F3C");
extern uint32_t bss_00993F40 __asm__("bss_00993F40");
extern uint32_t bss_00993F44 __asm__("bss_00993F44");
extern float bss_00993F48 __asm__("bss_00993F48");
extern uint32_t bss_00993F4C __asm__("bss_00993F4C");
extern uint32_t bss_00993F50 __asm__("bss_00993F50");
extern uint32_t bss_00993F54 __asm__("bss_00993F54");
extern uint32_t bss_00993F58 __asm__("bss_00993F58");
extern uint32_t bss_00993F5C __asm__("bss_00993F5C");
extern uint32_t bss_009B0898 __asm__("bss_009B0898");
extern Bss_009B089C bss_009B089C __asm__("bss_009B089C");
extern uint32_t bss_009B3640 __asm__("bss_009B3640");
extern uint32_t bss_009B3644 __asm__("bss_009B3644");
extern uint32_t bss_009B3648 __asm__("bss_009B3648");
extern uint32_t bss_009B364C __asm__("bss_009B364C");
extern uint32_t bss_009B3650 __asm__("bss_009B3650");
extern uint32_t bss_009B3654 __asm__("bss_009B3654");
extern uint32_t bss_009B3658 __asm__("bss_009B3658");
extern uint32_t bss_009B365C __asm__("bss_009B365C");
extern uint32_t bss_009B3660 __asm__("bss_009B3660");
extern uint32_t bss_009B3664 __asm__("bss_009B3664");
extern uint32_t bss_009B3668 __asm__("bss_009B3668");
extern uint32_t bss_009B366C __asm__("bss_009B366C");
extern uint32_t bss_009C1AB4 __asm__("bss_009C1AB4");
extern NfsPtr bss_009C1AB8 __asm__("bss_009C1AB8");
extern uint32_t bss_009C1ABC __asm__("bss_009C1ABC");
extern Bss_009C1AC0 bss_009C1AC0 __asm__("bss_009C1AC0");
extern uint32_t bss_009C1AC4 __asm__("bss_009C1AC4");
extern Bss_009C1AC8 bss_009C1AC8 __asm__("bss_009C1AC8");
extern uint32_t bss_009C1ACC __asm__("bss_009C1ACC");
extern uint32_t bss_009C1AD0 __asm__("bss_009C1AD0");
extern uint32_t bss_009C1AD4 __asm__("bss_009C1AD4");
extern uint32_t bss_009C1AD8 __asm__("bss_009C1AD8");
extern uint32_t bss_009C1ADC __asm__("bss_009C1ADC");
extern NfsCodePtr bss_009C1AE0 __asm__("bss_009C1AE0");
extern NfsPtr bss_009C1AE4 __asm__("bss_009C1AE4");
extern uint32_t bss_009C1AE8 __asm__("bss_009C1AE8");
extern NfsPtr bss_009C1AEC __asm__("bss_009C1AEC");
extern uint32_t bss_009C1AF0 __asm__("bss_009C1AF0");
extern NfsPtr bss_009C1AF4 __asm__("bss_009C1AF4");
extern uint32_t bss_009C1AF8 __asm__("bss_009C1AF8");
extern Bss_009C1AFC bss_009C1AFC __asm__("bss_009C1AFC");
extern Bss_009C1B08 bss_009C1B08 __asm__("bss_009C1B08");
extern Bss_009C1B0C bss_009C1B0C __asm__("bss_009C1B0C");
extern uint32_t bss_009C1B28 __asm__("bss_009C1B28");
extern uint32_t bss_009C1B2C __asm__("bss_009C1B2C");
extern Bss_009C1B30 bss_009C1B30 __asm__("bss_009C1B30");
extern Bss_009C1B34 bss_009C1B34 __asm__("bss_009C1B34");
extern NfsPtr bss_009C1B50 __asm__("bss_009C1B50");
extern uint32_t bss_009C1B58 __asm__("bss_009C1B58");
extern NfsPtr bss_009C1B5C __asm__("bss_009C1B5C");
extern Bss_009C1B60 bss_009C1B60 __asm__("bss_009C1B60");
extern Bss_009C1B68 bss_009C1B68 __asm__("bss_009C1B68");
extern NfsPtr bss_009C1BE8 __asm__("bss_009C1BE8");
extern Bss_009C1BEC bss_009C1BEC __asm__("bss_009C1BEC");
extern uint8_t bss_009C1BF1 __asm__("bss_009C1BF1");
extern uint8_t bss_009C1BF2 __asm__("bss_009C1BF2");
extern uint8_t bss_009C1BF3 __asm__("bss_009C1BF3");
extern uint32_t bss_009C1C10 __asm__("bss_009C1C10");
extern uint32_t bss_009C1C14 __asm__("bss_009C1C14");
extern uint32_t bss_009C1C18 __asm__("bss_009C1C18");
extern NfsCodePtr bss_009C1C1C __asm__("bss_009C1C1C");
extern uint32_t bss_009C1C20 __asm__("bss_009C1C20");
extern Bss_009C1C24 bss_009C1C24 __asm__("bss_009C1C24");
extern uint32_t bss_009C1C28 __asm__("bss_009C1C28");
extern Bss_009C1C2C bss_009C1C2C __asm__("bss_009C1C2C");
extern NfsPtr bss_009C1C30 __asm__("bss_009C1C30");
extern NfsPtr bss_009C1C34 __asm__("bss_009C1C34");
extern uint32_t bss_009C1C38 __asm__("bss_009C1C38");
extern uint32_t bss_009C1C3C __asm__("bss_009C1C3C");
extern Bss_009C1C40 bss_009C1C40 __asm__("bss_009C1C40");
extern Bss_009C1FD8 bss_009C1FD8 __asm__("bss_009C1FD8");
extern uint32_t bss_009C1FDC __asm__("bss_009C1FDC");
extern uint32_t bss_009C1FE0 __asm__("bss_009C1FE0");
extern uint32_t bss_009C1FE4 __asm__("bss_009C1FE4");
extern uint8_t bss_009C2000[12] __asm__("bss_009C2000");
extern float bss_009C200C __asm__("bss_009C200C");
extern uint8_t bss_009C2010 __asm__("bss_009C2010");
extern uint8_t bss_009C2011 __asm__("bss_009C2011");
extern Bss_009C2012 bss_009C2012 __asm__("bss_009C2012");
extern uint32_t bss_009C2014 __asm__("bss_009C2014");
extern Bss_009C2018 bss_009C2018 __asm__("bss_009C2018");
extern uint32_t bss_009C21D4 __asm__("bss_009C21D4");
extern uint32_t bss_009C21D8 __asm__("bss_009C21D8");
extern uint32_t bss_009C21DC __asm__("bss_009C21DC");
extern uint32_t bss_009C21E0 __asm__("bss_009C21E0");
extern uint32_t bss_009C21E4 __asm__("bss_009C21E4");
extern uint32_t bss_009C21E8 __asm__("bss_009C21E8");
extern uint32_t bss_009C21EC __asm__("bss_009C21EC");
extern uint32_t bss_009C21F0 __asm__("bss_009C21F0");
extern uint32_t bss_009C21F8 __asm__("bss_009C21F8");
extern Bss_009C21FC bss_009C21FC __asm__("bss_009C21FC");
extern uint32_t bss_009C2248 __asm__("bss_009C2248");
extern Bss_009C224C bss_009C224C __asm__("bss_009C224C");
extern Bss_009C2251 bss_009C2251 __asm__("bss_009C2251");
extern Bss_009C2254 bss_009C2254 __asm__("bss_009C2254");
extern Bss_009C225C bss_009C225C __asm__("bss_009C225C");
extern uint32_t bss_009C2268 __asm__("bss_009C2268");
extern uint32_t bss_009C2284 __asm__("bss_009C2284");
extern NfsPtr bss_009C22C8 __asm__("bss_009C22C8");
extern NfsPtr bss_009C22CC __asm__("bss_009C22CC");
extern uint32_t bss_009C22D0 __asm__("bss_009C22D0");
extern uint32_t bss_009C22D4 __asm__("bss_009C22D4");
extern uint32_t bss_009C22D8 __asm__("bss_009C22D8");
extern uint32_t bss_009C22DC __asm__("bss_009C22DC");
extern uint32_t bss_009C22E0 __asm__("bss_009C22E0");
extern uint32_t bss_009C22E4 __asm__("bss_009C22E4");
extern Bss_009C22E8 bss_009C22E8 __asm__("bss_009C22E8");
extern uint32_t bss_009C22F0 __asm__("bss_009C22F0");
extern uint32_t bss_009C22F4 __asm__("bss_009C22F4");
extern uint32_t bss_009C22F8 __asm__("bss_009C22F8");
extern uint32_t bss_009C22FC __asm__("bss_009C22FC");
extern NfsPtr bss_009C2300 __asm__("bss_009C2300");
extern NfsPtr bss_009C2304 __asm__("bss_009C2304");
extern uint32_t bss_009C2308 __asm__("bss_009C2308");
extern Bss_009C230C bss_009C230C __asm__("bss_009C230C");
extern NfsCodePtr bss_009C2314 __asm__("bss_009C2314");
extern uint8_t bss_009C2318 __asm__("bss_009C2318");
extern uint8_t bss_009C2319 __asm__("bss_009C2319");
extern Bss_009C231A bss_009C231A __asm__("bss_009C231A");
extern uint16_t bss_009C231C __asm__("bss_009C231C");
extern Bss_009C231E bss_009C231E __asm__("bss_009C231E");
extern uint32_t bss_009C2320 __asm__("bss_009C2320");
extern uint32_t bss_009C2324 __asm__("bss_009C2324");
extern NfsCodePtr bss_009C2524 __asm__("bss_009C2524");
extern NfsCodePtr bss_009C2528 __asm__("bss_009C2528");
extern NfsCodePtr bss_009C252C __asm__("bss_009C252C");
extern NfsCodePtr bss_009C2530 __asm__("bss_009C2530");
extern NfsCodePtr bss_009C2534 __asm__("bss_009C2534");
extern Bss_009C2538 bss_009C2538 __asm__("bss_009C2538");
extern NfsCodePtr bss_009C253C __asm__("bss_009C253C");
extern Bss_009C2540 bss_009C2540 __asm__("bss_009C2540");
extern Bss_009C2544 bss_009C2544 __asm__("bss_009C2544");
extern uint32_t bss_009C2968 __asm__("bss_009C2968");
extern uint32_t bss_009C296C __asm__("bss_009C296C");
extern uint32_t bss_009C2970 __asm__("bss_009C2970");
extern uint32_t bss_009C2978 __asm__("bss_009C2978");
extern uint32_t bss_009C297C __asm__("bss_009C297C");
extern uint32_t bss_009C2984 __asm__("bss_009C2984");
extern uint32_t bss_009C2988 __asm__("bss_009C2988");
extern uint32_t bss_009C298C __asm__("bss_009C298C");
extern uint32_t bss_009C2990 __asm__("bss_009C2990");
extern uint32_t bss_009C2994 __asm__("bss_009C2994");
extern uint32_t bss_009C2998 __asm__("bss_009C2998");
extern Bss_009C299C bss_009C299C __asm__("bss_009C299C");
extern NfsPtr bss_009C29A8 __asm__("bss_009C29A8");
extern NfsPtr bss_009C29AC __asm__("bss_009C29AC");
extern NfsPtr bss_009C29B4 __asm__("bss_009C29B4");
extern uint32_t bss_009C29B8 __asm__("bss_009C29B8");
extern uint32_t bss_009C29BC __asm__("bss_009C29BC");
extern uint32_t bss_009C29C0 __asm__("bss_009C29C0");
extern uint32_t bss_009C29C4 __asm__("bss_009C29C4");
extern uint32_t bss_009C29C8 __asm__("bss_009C29C8");
extern uint32_t bss_009C29CC __asm__("bss_009C29CC");
extern Bss_009C29D0 bss_009C29D0 __asm__("bss_009C29D0");
extern NfsPtr bss_009C29D4 __asm__("bss_009C29D4");
extern NfsPtr bss_009C29D8 __asm__("bss_009C29D8");
extern uint8_t bss_009C29DC __asm__("bss_009C29DC");
extern uint8_t bss_009C29DD __asm__("bss_009C29DD");
extern Bss_009C29DE bss_009C29DE __asm__("bss_009C29DE");
extern Bss_009C29E0 bss_009C29E0 __asm__("bss_009C29E0");
extern NfsPtr bss_009C29E4 __asm__("bss_009C29E4");
extern uint32_t bss_009C29E8 __asm__("bss_009C29E8");
extern uint32_t bss_009C29EC __asm__("bss_009C29EC");
extern Bss_009C29F0 bss_009C29F0 __asm__("bss_009C29F0");
extern uint32_t bss_009C29F4 __asm__("bss_009C29F4");
extern Bss_009C29F8 bss_009C29F8 __asm__("bss_009C29F8");
extern uint32_t bss_009C2A18 __asm__("bss_009C2A18");
extern uint32_t bss_009C2A1C __asm__("bss_009C2A1C");
extern NfsCodePtr bss_009C2BE0 __asm__("bss_009C2BE0");
extern uint32_t bss_009C2BE4 __asm__("bss_009C2BE4");
extern NfsCodePtr bss_009C2BE8 __asm__("bss_009C2BE8");
extern uint32_t bss_009C2BEC __asm__("bss_009C2BEC");
extern NfsCodePtr bss_009C2BF0 __asm__("bss_009C2BF0");
extern uint32_t bss_009C2BF4 __asm__("bss_009C2BF4");
extern uint32_t bss_009C2BF8 __asm__("bss_009C2BF8");
extern Bss_009C2BFC bss_009C2BFC __asm__("bss_009C2BFC");
extern uint32_t bss_009C2C08 __asm__("bss_009C2C08");
extern uint32_t bss_009C2C0C __asm__("bss_009C2C0C");
extern Bss_009C2C20 bss_009C2C20 __asm__("bss_009C2C20");
extern Bss_009C3128 bss_009C3128 __asm__("bss_009C3128");
extern Bss_009C31A8 bss_009C31A8 __asm__("bss_009C31A8");

// The same objects as bytes, for NFS_AT: an address of the object and
// nothing said of its type, as the address was before it had a name.
// A file names an object one way or the other, never both: two
// declarations of one symbol are two objects to GCC.
namespace raw {
extern unsigned char bss_009C2974[] __asm__("bss_009C2974");
extern unsigned char bss_009C2975[] __asm__("bss_009C2975");
extern unsigned char bss_009C29B0[] __asm__("bss_009C29B0");
extern unsigned char bss_009923DC[] __asm__("bss_009923DC");
extern unsigned char bss_009923EC[] __asm__("bss_009923EC");
extern unsigned char bss_009923F4[] __asm__("bss_009923F4");
extern unsigned char bss_00992404[] __asm__("bss_00992404");
extern unsigned char bss_0099240C[] __asm__("bss_0099240C");
extern unsigned char bss_00992414[] __asm__("bss_00992414");
extern unsigned char bss_00992424[] __asm__("bss_00992424");
extern unsigned char bss_0099242C[] __asm__("bss_0099242C");
extern unsigned char bss_00992434[] __asm__("bss_00992434");
extern unsigned char bss_0099243C[] __asm__("bss_0099243C");
extern unsigned char bss_0099244C[] __asm__("bss_0099244C");
extern unsigned char bss_00992454[] __asm__("bss_00992454");
extern unsigned char bss_0099246C[] __asm__("bss_0099246C");
extern unsigned char bss_00992474[] __asm__("bss_00992474");
extern unsigned char bss_00992484[] __asm__("bss_00992484");
extern unsigned char bss_0099248C[] __asm__("bss_0099248C");
extern unsigned char bss_00992494[] __asm__("bss_00992494");
extern unsigned char bss_0099249C[] __asm__("bss_0099249C");
extern unsigned char bss_009924A4[] __asm__("bss_009924A4");
extern unsigned char bss_009924AC[] __asm__("bss_009924AC");
extern unsigned char bss_009924B4[] __asm__("bss_009924B4");
extern unsigned char bss_009924BC[] __asm__("bss_009924BC");
extern unsigned char bss_009924D4[] __asm__("bss_009924D4");
extern unsigned char bss_009924DC[] __asm__("bss_009924DC");
extern unsigned char bss_009924EC[] __asm__("bss_009924EC");
extern unsigned char bss_0099251C[] __asm__("bss_0099251C");
extern unsigned char bss_00992534[] __asm__("bss_00992534");
extern unsigned char bss_0099253C[] __asm__("bss_0099253C");
extern unsigned char bss_00992544[] __asm__("bss_00992544");
extern unsigned char bss_0099255C[] __asm__("bss_0099255C");
extern unsigned char bss_00992584[] __asm__("bss_00992584");
extern unsigned char bss_009925AC[] __asm__("bss_009925AC");
extern unsigned char bss_009925B4[] __asm__("bss_009925B4");
extern unsigned char bss_009925BC[] __asm__("bss_009925BC");
extern unsigned char bss_009925C4[] __asm__("bss_009925C4");
extern unsigned char bss_009925D4[] __asm__("bss_009925D4");
extern unsigned char bss_009925DC[] __asm__("bss_009925DC");
extern unsigned char bss_009925E4[] __asm__("bss_009925E4");
extern unsigned char bss_009925EC[] __asm__("bss_009925EC");
extern unsigned char bss_009925FC[] __asm__("bss_009925FC");
extern unsigned char bss_00992604[] __asm__("bss_00992604");
extern unsigned char bss_0099260C[] __asm__("bss_0099260C");
extern unsigned char bss_00992614[] __asm__("bss_00992614");
extern unsigned char bss_00992634[] __asm__("bss_00992634");
extern unsigned char bss_00992654[] __asm__("bss_00992654");
extern unsigned char bss_00992664[] __asm__("bss_00992664");
extern unsigned char bss_00992678[] __asm__("bss_00992678");
extern unsigned char bss_00992688[] __asm__("bss_00992688");
extern unsigned char bss_00992698[] __asm__("bss_00992698");
extern unsigned char bss_009926A8[] __asm__("bss_009926A8");
extern unsigned char bss_009926C0[] __asm__("bss_009926C0");
extern unsigned char bss_009926CC[] __asm__("bss_009926CC");
extern unsigned char bss_009926D8[] __asm__("bss_009926D8");
extern unsigned char bss_009926E0[] __asm__("bss_009926E0");
extern unsigned char bss_00992708[] __asm__("bss_00992708");
extern unsigned char bss_00993C58[] __asm__("bss_00993C58");
extern unsigned char bss_00993C70[] __asm__("bss_00993C70");
extern unsigned char bss_00993C80[] __asm__("bss_00993C80");
extern unsigned char bss_00993C88[] __asm__("bss_00993C88");
extern unsigned char bss_00993C98[] __asm__("bss_00993C98");
extern unsigned char bss_00993CA0[] __asm__("bss_00993CA0");
extern unsigned char bss_00993CB0[] __asm__("bss_00993CB0");
extern unsigned char bss_00993CB8[] __asm__("bss_00993CB8");
extern unsigned char bss_00992314[] __asm__("bss_00992314");
extern unsigned char bss_0099231C[] __asm__("bss_0099231C");
extern unsigned char bss_0099232C[] __asm__("bss_0099232C");
extern unsigned char bss_00992334[] __asm__("bss_00992334");
extern unsigned char bss_0099234C[] __asm__("bss_0099234C");
extern unsigned char bss_00992354[] __asm__("bss_00992354");
extern unsigned char bss_0099235C[] __asm__("bss_0099235C");
extern unsigned char bss_0099236C[] __asm__("bss_0099236C");
extern unsigned char bss_0099237C[] __asm__("bss_0099237C");
extern unsigned char bss_00992384[] __asm__("bss_00992384");
extern unsigned char bss_00992394[] __asm__("bss_00992394");
extern unsigned char bss_009923A4[] __asm__("bss_009923A4");
extern unsigned char bss_009923BC[] __asm__("bss_009923BC");
extern unsigned char bss_009923C4[] __asm__("bss_009923C4");
extern unsigned char rdata_008948F8[] __asm__("rdata_008948F8");
extern unsigned char rdata_00894B5C[] __asm__("rdata_00894B5C");
extern unsigned char rdata_00894B60[] __asm__("rdata_00894B60");
extern unsigned char rdata_008954E0[] __asm__("rdata_008954E0");
extern unsigned char rdata_0089567C[] __asm__("rdata_0089567C");
extern unsigned char rdata_00895698[] __asm__("rdata_00895698");
extern unsigned char rdata_008956B4[] __asm__("rdata_008956B4");
extern unsigned char rdata_008956BC[] __asm__("rdata_008956BC");
extern unsigned char rdata_008959E8[] __asm__("rdata_008959E8");
extern unsigned char rdata_00895BB0[] __asm__("rdata_00895BB0");
extern unsigned char rdata_00895DD8[] __asm__("rdata_00895DD8");
extern unsigned char rdata_00895DF0[] __asm__("rdata_00895DF0");
extern unsigned char rdata_00895EF0[] __asm__("rdata_00895EF0");
extern unsigned char rdata_00895F30[] __asm__("rdata_00895F30");
extern unsigned char rdata_00895F80[] __asm__("rdata_00895F80");
extern unsigned char rdata_00896364[] __asm__("rdata_00896364");
extern unsigned char rdata_00896384[] __asm__("rdata_00896384");
extern unsigned char rdata_00896408[] __asm__("rdata_00896408");
extern unsigned char rdata_00896418[] __asm__("rdata_00896418");
extern unsigned char rdata_0089643C[] __asm__("rdata_0089643C");
extern unsigned char rdata_00896440[] __asm__("rdata_00896440");
extern unsigned char rdata_00896444[] __asm__("rdata_00896444");
extern unsigned char rdata_0089644B[] __asm__("rdata_0089644B");
extern unsigned char rdata_00896454[] __asm__("rdata_00896454");
extern unsigned char rdata_00896470[] __asm__("rdata_00896470");
extern unsigned char rdata_00896480[] __asm__("rdata_00896480");
extern unsigned char rdata_00896484[] __asm__("rdata_00896484");
extern unsigned char rdata_008964A0[] __asm__("rdata_008964A0");
extern unsigned char rdata_008964A4[] __asm__("rdata_008964A4");
extern unsigned char rdata_008964A8[] __asm__("rdata_008964A8");
extern unsigned char rdata_008964BF[] __asm__("rdata_008964BF");
extern unsigned char rdata_008964CC[] __asm__("rdata_008964CC");
extern unsigned char rdata_008964D4[] __asm__("rdata_008964D4");
extern unsigned char rdata_008964EA[] __asm__("rdata_008964EA");
extern unsigned char rdata_008964F8[] __asm__("rdata_008964F8");
extern unsigned char rdata_008964FC[] __asm__("rdata_008964FC");
extern unsigned char rdata_00896500[] __asm__("rdata_00896500");
extern unsigned char rdata_00896517[] __asm__("rdata_00896517");
extern unsigned char rdata_00896524[] __asm__("rdata_00896524");
extern unsigned char rdata_00896548[] __asm__("rdata_00896548");
extern unsigned char rdata_0089654C[] __asm__("rdata_0089654C");
extern unsigned char rdata_0089655C[] __asm__("rdata_0089655C");
extern unsigned char rdata_00896564[] __asm__("rdata_00896564");
extern unsigned char rdata_00896710[] __asm__("rdata_00896710");
extern unsigned char rdata_00896720[] __asm__("rdata_00896720");
extern unsigned char rdata_00896730[] __asm__("rdata_00896730");
extern unsigned char rdata_00896740[] __asm__("rdata_00896740");
extern unsigned char rdata_00896750[] __asm__("rdata_00896750");
extern unsigned char rdata_00896760[] __asm__("rdata_00896760");
extern unsigned char rdata_00896770[] __asm__("rdata_00896770");
extern unsigned char rdata_0089677C[] __asm__("rdata_0089677C");
extern unsigned char rdata_00896790[] __asm__("rdata_00896790");
extern unsigned char rdata_008967A0[] __asm__("rdata_008967A0");
extern unsigned char rdata_008967AC[] __asm__("rdata_008967AC");
extern unsigned char rdata_008967BC[] __asm__("rdata_008967BC");
extern unsigned char rdata_008967CC[] __asm__("rdata_008967CC");
extern unsigned char rdata_008967D4[] __asm__("rdata_008967D4");
extern unsigned char rdata_00896800[] __asm__("rdata_00896800");
extern unsigned char rdata_00896828[] __asm__("rdata_00896828");
extern unsigned char rdata_00896860[] __asm__("rdata_00896860");
extern unsigned char rdata_0089689C[] __asm__("rdata_0089689C");
extern unsigned char rdata_008968B4[] __asm__("rdata_008968B4");
extern unsigned char rdata_008968CC[] __asm__("rdata_008968CC");
extern unsigned char rdata_008968E4[] __asm__("rdata_008968E4");
extern unsigned char rdata_008968F4[] __asm__("rdata_008968F4");
extern unsigned char rdata_00896908[] __asm__("rdata_00896908");
extern unsigned char rdata_00896918[] __asm__("rdata_00896918");
extern unsigned char rdata_0089692C[] __asm__("rdata_0089692C");
extern unsigned char rdata_00896940[] __asm__("rdata_00896940");
extern unsigned char rdata_0089695C[] __asm__("rdata_0089695C");
extern unsigned char rdata_00896974[] __asm__("rdata_00896974");
extern unsigned char rdata_0089698C[] __asm__("rdata_0089698C");
extern unsigned char rdata_008969A0[] __asm__("rdata_008969A0");
extern unsigned char rdata_008969D0[] __asm__("rdata_008969D0");
extern unsigned char rdata_008969D8[] __asm__("rdata_008969D8");
extern unsigned char rdata_008969E0[] __asm__("rdata_008969E0");
extern unsigned char rdata_008969E8[] __asm__("rdata_008969E8");
extern unsigned char rdata_008969F0[] __asm__("rdata_008969F0");
extern unsigned char rdata_00896A04[] __asm__("rdata_00896A04");
extern unsigned char rdata_00896A14[] __asm__("rdata_00896A14");
extern unsigned char rdata_00896A60[] __asm__("rdata_00896A60");
extern unsigned char rdata_00896AC0[] __asm__("rdata_00896AC0");
extern unsigned char rdata_00896AEC[] __asm__("rdata_00896AEC");
extern unsigned char rdata_00896AF0[] __asm__("rdata_00896AF0");
extern unsigned char rdata_00896B5C[] __asm__("rdata_00896B5C");
extern unsigned char rdata_00896BF0[] __asm__("rdata_00896BF0");
extern unsigned char rdata_00896C48[] __asm__("rdata_00896C48");
extern unsigned char rdata_00896C4C[] __asm__("rdata_00896C4C");
extern unsigned char rdata_00896C50[] __asm__("rdata_00896C50");
extern unsigned char rdata_00896C54[] __asm__("rdata_00896C54");
extern unsigned char rdata_00896C58[] __asm__("rdata_00896C58");
extern unsigned char rdata_00896C5C[] __asm__("rdata_00896C5C");
extern unsigned char rdata_00896C7C[] __asm__("rdata_00896C7C");
extern unsigned char rdata_00896C84[] __asm__("rdata_00896C84");
extern unsigned char rdata_00896CBC[] __asm__("rdata_00896CBC");
extern unsigned char rdata_00896D2C[] __asm__("rdata_00896D2C");
extern unsigned char rdata_00896D64[] __asm__("rdata_00896D64");
extern unsigned char rdata_00896D6C[] __asm__("rdata_00896D6C");
extern unsigned char rdata_00896D70[] __asm__("rdata_00896D70");
extern unsigned char rdata_00896D74[] __asm__("rdata_00896D74");
extern unsigned char rdata_00896DB8[] __asm__("rdata_00896DB8");
extern unsigned char rdata_00896DEC[] __asm__("rdata_00896DEC");
extern unsigned char rdata_00896DFC[] __asm__("rdata_00896DFC");
extern unsigned char rdata_00896E84[] __asm__("rdata_00896E84");
extern unsigned char rdata_00896E94[] __asm__("rdata_00896E94");
extern unsigned char rdata_00896EA0[] __asm__("rdata_00896EA0");
extern unsigned char rdata_00896F74[] __asm__("rdata_00896F74");
extern unsigned char rdata_00896F80[] __asm__("rdata_00896F80");
extern unsigned char rdata_00896F9C[] __asm__("rdata_00896F9C");
extern unsigned char rdata_00896FA8[] __asm__("rdata_00896FA8");
extern unsigned char rdata_008970A8[] __asm__("rdata_008970A8");
extern unsigned char rdata_008970AC[] __asm__("rdata_008970AC");
extern unsigned char rdata_008970C4[] __asm__("rdata_008970C4");
extern unsigned char rdata_008970C8[] __asm__("rdata_008970C8");
extern unsigned char rdata_008970D8[] __asm__("rdata_008970D8");
extern unsigned char rdata_008970E0[] __asm__("rdata_008970E0");
extern unsigned char rdata_008970E8[] __asm__("rdata_008970E8");
extern unsigned char rdata_008970F8[] __asm__("rdata_008970F8");
extern unsigned char rdata_00897140[] __asm__("rdata_00897140");
extern unsigned char rdata_00897248[] __asm__("rdata_00897248");
extern unsigned char rdata_00897260[] __asm__("rdata_00897260");
extern unsigned char rdata_00897274[] __asm__("rdata_00897274");
extern unsigned char rdata_00897298[] __asm__("rdata_00897298");
extern unsigned char rdata_008972AC[] __asm__("rdata_008972AC");
extern unsigned char rdata_008972C4[] __asm__("rdata_008972C4");
extern unsigned char rdata_008972D8[] __asm__("rdata_008972D8");
extern unsigned char rdata_008972E4[] __asm__("rdata_008972E4");
extern unsigned char rdata_008972F4[] __asm__("rdata_008972F4");
extern unsigned char rdata_00897304[] __asm__("rdata_00897304");
extern unsigned char rdata_0089733C[] __asm__("rdata_0089733C");
extern unsigned char rdata_008973C8[] __asm__("rdata_008973C8");
extern unsigned char rdata_00897438[] __asm__("rdata_00897438");
extern unsigned char rdata_00897474[] __asm__("rdata_00897474");
extern unsigned char rdata_00897480[] __asm__("rdata_00897480");
extern unsigned char rdata_00897494[] __asm__("rdata_00897494");
extern unsigned char rdata_008974AC[] __asm__("rdata_008974AC");
extern unsigned char rdata_008974E4[] __asm__("rdata_008974E4");
extern unsigned char rdata_008974F8[] __asm__("rdata_008974F8");
extern unsigned char rdata_00897540[] __asm__("rdata_00897540");
extern unsigned char rdata_00897588[] __asm__("rdata_00897588");
extern unsigned char rdata_0089765C[] __asm__("rdata_0089765C");
extern unsigned char rdata_00897670[] __asm__("rdata_00897670");
extern unsigned char rdata_00897708[] __asm__("rdata_00897708");
extern unsigned char rdata_00897718[] __asm__("rdata_00897718");
extern unsigned char rdata_00897740[] __asm__("rdata_00897740");
extern unsigned char rdata_008978FC[] __asm__("rdata_008978FC");
extern unsigned char rdata_00897908[] __asm__("rdata_00897908");
extern unsigned char rdata_00897918[] __asm__("rdata_00897918");
extern unsigned char rdata_00897928[] __asm__("rdata_00897928");
extern unsigned char rdata_0089793C[] __asm__("rdata_0089793C");
extern unsigned char rdata_0089794C[] __asm__("rdata_0089794C");
extern unsigned char rdata_00897964[] __asm__("rdata_00897964");
extern unsigned char rdata_00897980[] __asm__("rdata_00897980");
extern unsigned char rdata_00897A54[] __asm__("rdata_00897A54");
extern unsigned char rdata_00897A64[] __asm__("rdata_00897A64");
extern unsigned char rdata_00897A74[] __asm__("rdata_00897A74");
extern unsigned char rdata_00897A80[] __asm__("rdata_00897A80");
extern unsigned char rdata_00897AA0[] __asm__("rdata_00897AA0");
extern unsigned char rdata_00897AC0[] __asm__("rdata_00897AC0");
extern unsigned char rdata_00897AE0[] __asm__("rdata_00897AE0");
extern unsigned char rdata_00897AFC[] __asm__("rdata_00897AFC");
extern unsigned char rdata_00897B0C[] __asm__("rdata_00897B0C");
extern unsigned char rdata_00897B24[] __asm__("rdata_00897B24");
extern unsigned char rdata_00897B34[] __asm__("rdata_00897B34");
extern unsigned char rdata_00897B48[] __asm__("rdata_00897B48");
extern unsigned char rdata_00897B54[] __asm__("rdata_00897B54");
extern unsigned char rdata_00897B68[] __asm__("rdata_00897B68");
extern unsigned char rdata_00897B78[] __asm__("rdata_00897B78");
extern unsigned char rdata_00897B8C[] __asm__("rdata_00897B8C");
extern unsigned char rdata_00897B98[] __asm__("rdata_00897B98");
extern unsigned char rdata_00897BA4[] __asm__("rdata_00897BA4");
extern unsigned char rdata_00897BAC[] __asm__("rdata_00897BAC");
extern unsigned char rdata_00897BB8[] __asm__("rdata_00897BB8");
extern unsigned char rdata_00897BC4[] __asm__("rdata_00897BC4");
extern unsigned char rdata_00897BD4[] __asm__("rdata_00897BD4");
extern unsigned char rdata_00897BE4[] __asm__("rdata_00897BE4");
extern unsigned char rdata_00897BF4[] __asm__("rdata_00897BF4");
extern unsigned char rdata_00897BFC[] __asm__("rdata_00897BFC");
extern unsigned char rdata_00897C0C[] __asm__("rdata_00897C0C");
extern unsigned char rdata_00897C1C[] __asm__("rdata_00897C1C");
extern unsigned char rdata_00897C28[] __asm__("rdata_00897C28");
extern unsigned char rdata_00897C34[] __asm__("rdata_00897C34");
extern unsigned char rdata_00897C40[] __asm__("rdata_00897C40");
extern unsigned char rdata_00897C58[] __asm__("rdata_00897C58");
extern unsigned char rdata_00897C6C[] __asm__("rdata_00897C6C");
extern unsigned char rdata_00897C80[] __asm__("rdata_00897C80");
extern unsigned char rdata_00897C8C[] __asm__("rdata_00897C8C");
extern unsigned char rdata_00897C98[] __asm__("rdata_00897C98");
extern unsigned char rdata_00897CA8[] __asm__("rdata_00897CA8");
extern unsigned char rdata_00897CB0[] __asm__("rdata_00897CB0");
extern unsigned char rdata_00897CBC[] __asm__("rdata_00897CBC");
extern unsigned char rdata_00897CC8[] __asm__("rdata_00897CC8");
extern unsigned char rdata_00897CDC[] __asm__("rdata_00897CDC");
extern unsigned char rdata_00897CEC[] __asm__("rdata_00897CEC");
extern unsigned char rdata_00897CFC[] __asm__("rdata_00897CFC");
extern unsigned char rdata_00897D08[] __asm__("rdata_00897D08");
extern unsigned char rdata_00897D14[] __asm__("rdata_00897D14");
extern unsigned char rdata_00897D20[] __asm__("rdata_00897D20");
extern unsigned char rdata_00897D30[] __asm__("rdata_00897D30");
extern unsigned char rdata_00897D40[] __asm__("rdata_00897D40");
extern unsigned char rdata_00897D4C[] __asm__("rdata_00897D4C");
extern unsigned char rdata_00897D7C[] __asm__("rdata_00897D7C");
extern unsigned char rdata_00897D90[] __asm__("rdata_00897D90");
extern unsigned char rdata_00897D98[] __asm__("rdata_00897D98");
extern unsigned char rdata_00897D9C[] __asm__("rdata_00897D9C");
extern unsigned char rdata_00897DB4[] __asm__("rdata_00897DB4");
extern unsigned char rdata_00897DB8[] __asm__("rdata_00897DB8");
extern unsigned char rdata_00897DC4[] __asm__("rdata_00897DC4");
extern unsigned char rdata_00897DCC[] __asm__("rdata_00897DCC");
extern unsigned char rdata_00897DD4[] __asm__("rdata_00897DD4");
extern unsigned char rdata_00897DE0[] __asm__("rdata_00897DE0");
extern unsigned char rdata_00897DEC[] __asm__("rdata_00897DEC");
extern unsigned char rdata_00897DFC[] __asm__("rdata_00897DFC");
extern unsigned char rdata_00897E10[] __asm__("rdata_00897E10");
extern unsigned char rdata_00897E14[] __asm__("rdata_00897E14");
extern unsigned char rdata_00897E1C[] __asm__("rdata_00897E1C");
extern unsigned char rdata_00897F2C[] __asm__("rdata_00897F2C");
extern unsigned char rdata_00897F34[] __asm__("rdata_00897F34");
extern unsigned char rdata_00897F4C[] __asm__("rdata_00897F4C");
extern unsigned char rdata_00897F60[] __asm__("rdata_00897F60");
extern unsigned char rdata_00897F70[] __asm__("rdata_00897F70");
extern unsigned char rdata_00897F84[] __asm__("rdata_00897F84");
extern unsigned char rdata_00897F9C[] __asm__("rdata_00897F9C");
extern unsigned char rdata_00897FB0[] __asm__("rdata_00897FB0");
extern unsigned char rdata_00897FC4[] __asm__("rdata_00897FC4");
extern unsigned char rdata_00897FD8[] __asm__("rdata_00897FD8");
extern unsigned char rdata_00897FEC[] __asm__("rdata_00897FEC");
extern unsigned char rdata_00897FFC[] __asm__("rdata_00897FFC");
extern unsigned char rdata_00898010[] __asm__("rdata_00898010");
extern unsigned char rdata_00898020[] __asm__("rdata_00898020");
extern unsigned char rdata_0089802C[] __asm__("rdata_0089802C");
extern unsigned char rdata_0089803C[] __asm__("rdata_0089803C");
extern unsigned char rdata_00898054[] __asm__("rdata_00898054");
extern unsigned char rdata_00898068[] __asm__("rdata_00898068");
extern unsigned char rdata_00898078[] __asm__("rdata_00898078");
extern unsigned char rdata_00898084[] __asm__("rdata_00898084");
extern unsigned char rdata_00898094[] __asm__("rdata_00898094");
extern unsigned char rdata_008980A0[] __asm__("rdata_008980A0");
extern unsigned char rdata_008980B0[] __asm__("rdata_008980B0");
extern unsigned char rdata_008980C0[] __asm__("rdata_008980C0");
extern unsigned char rdata_008980D4[] __asm__("rdata_008980D4");
extern unsigned char rdata_008980E8[] __asm__("rdata_008980E8");
extern unsigned char rdata_008980FC[] __asm__("rdata_008980FC");
extern unsigned char rdata_00898110[] __asm__("rdata_00898110");
extern unsigned char rdata_00898124[] __asm__("rdata_00898124");
extern unsigned char rdata_0089813C[] __asm__("rdata_0089813C");
extern unsigned char rdata_0089814C[] __asm__("rdata_0089814C");
extern unsigned char rdata_0089815C[] __asm__("rdata_0089815C");
extern unsigned char rdata_00898174[] __asm__("rdata_00898174");
extern unsigned char rdata_00898184[] __asm__("rdata_00898184");
extern unsigned char rdata_00898194[] __asm__("rdata_00898194");
extern unsigned char rdata_008981A8[] __asm__("rdata_008981A8");
extern unsigned char rdata_008981B8[] __asm__("rdata_008981B8");
extern unsigned char rdata_008981CC[] __asm__("rdata_008981CC");
extern unsigned char rdata_008981D8[] __asm__("rdata_008981D8");
extern unsigned char rdata_008981E8[] __asm__("rdata_008981E8");
extern unsigned char rdata_008981FC[] __asm__("rdata_008981FC");
extern unsigned char rdata_00898210[] __asm__("rdata_00898210");
extern unsigned char rdata_00898228[] __asm__("rdata_00898228");
extern unsigned char rdata_0089823C[] __asm__("rdata_0089823C");
extern unsigned char rdata_00898250[] __asm__("rdata_00898250");
extern unsigned char rdata_00898268[] __asm__("rdata_00898268");
extern unsigned char rdata_00898280[] __asm__("rdata_00898280");
extern unsigned char rdata_00898290[] __asm__("rdata_00898290");
extern unsigned char rdata_008982A4[] __asm__("rdata_008982A4");
extern unsigned char rdata_008982B8[] __asm__("rdata_008982B8");
extern unsigned char rdata_008982D0[] __asm__("rdata_008982D0");
extern unsigned char rdata_008982E8[] __asm__("rdata_008982E8");
extern unsigned char rdata_008982FC[] __asm__("rdata_008982FC");
extern unsigned char rdata_00898310[] __asm__("rdata_00898310");
extern unsigned char rdata_00898320[] __asm__("rdata_00898320");
extern unsigned char rdata_00898330[] __asm__("rdata_00898330");
extern unsigned char rdata_0089833C[] __asm__("rdata_0089833C");
extern unsigned char rdata_00898350[] __asm__("rdata_00898350");
extern unsigned char rdata_00898364[] __asm__("rdata_00898364");
extern unsigned char rdata_00898378[] __asm__("rdata_00898378");
extern unsigned char rdata_00898388[] __asm__("rdata_00898388");
extern unsigned char rdata_00898398[] __asm__("rdata_00898398");
extern unsigned char rdata_008983A4[] __asm__("rdata_008983A4");
extern unsigned char rdata_008983B8[] __asm__("rdata_008983B8");
extern unsigned char rdata_008983CC[] __asm__("rdata_008983CC");
extern unsigned char rdata_008983E8[] __asm__("rdata_008983E8");
extern unsigned char rdata_00898420[] __asm__("rdata_00898420");
extern unsigned char rdata_00898468[] __asm__("rdata_00898468");
extern unsigned char rdata_008984B0[] __asm__("rdata_008984B0");
extern unsigned char rdata_008984F8[] __asm__("rdata_008984F8");
extern unsigned char rdata_00898540[] __asm__("rdata_00898540");
extern unsigned char rdata_00898588[] __asm__("rdata_00898588");
extern unsigned char rdata_008985D0[] __asm__("rdata_008985D0");
extern unsigned char rdata_00898770[] __asm__("rdata_00898770");
extern unsigned char rdata_00898780[] __asm__("rdata_00898780");
extern unsigned char rdata_00898784[] __asm__("rdata_00898784");
extern unsigned char rdata_00898788[] __asm__("rdata_00898788");
extern unsigned char rdata_008987A4[] __asm__("rdata_008987A4");
extern unsigned char rdata_008987C8[] __asm__("rdata_008987C8");
extern unsigned char rdata_00898810[] __asm__("rdata_00898810");
extern unsigned char rdata_00898854[] __asm__("rdata_00898854");
extern unsigned char rdata_00898894[] __asm__("rdata_00898894");
extern unsigned char rdata_008988A4[] __asm__("rdata_008988A4");
extern unsigned char rdata_00898B08[] __asm__("rdata_00898B08");
extern unsigned char rdata_00898B50[] __asm__("rdata_00898B50");
extern unsigned char rdata_00898B98[] __asm__("rdata_00898B98");
extern unsigned char rdata_00898BA8[] __asm__("rdata_00898BA8");
extern unsigned char rdata_00898BBC[] __asm__("rdata_00898BBC");
extern unsigned char rdata_00898D90[] __asm__("rdata_00898D90");
extern unsigned char rdata_00898DA4[] __asm__("rdata_00898DA4");
extern unsigned char rdata_00898DB8[] __asm__("rdata_00898DB8");
extern unsigned char rdata_00898DD4[] __asm__("rdata_00898DD4");
extern unsigned char rdata_00898DF0[] __asm__("rdata_00898DF0");
extern unsigned char rdata_00898E0C[] __asm__("rdata_00898E0C");
extern unsigned char rdata_00898E28[] __asm__("rdata_00898E28");
extern unsigned char rdata_00898E44[] __asm__("rdata_00898E44");
extern unsigned char rdata_00898E60[] __asm__("rdata_00898E60");
extern unsigned char rdata_00898E7C[] __asm__("rdata_00898E7C");
extern unsigned char rdata_00898E98[] __asm__("rdata_00898E98");
extern unsigned char rdata_00898EB4[] __asm__("rdata_00898EB4");
extern unsigned char rdata_00898ED0[] __asm__("rdata_00898ED0");
extern unsigned char rdata_00898EE8[] __asm__("rdata_00898EE8");
extern unsigned char rdata_00898F04[] __asm__("rdata_00898F04");
extern unsigned char rdata_00898F20[] __asm__("rdata_00898F20");
extern unsigned char rdata_00898F40[] __asm__("rdata_00898F40");
extern unsigned char rdata_00898F5C[] __asm__("rdata_00898F5C");
extern unsigned char rdata_00898F78[] __asm__("rdata_00898F78");
extern unsigned char rdata_00898F90[] __asm__("rdata_00898F90");
extern unsigned char rdata_00898FAC[] __asm__("rdata_00898FAC");
extern unsigned char rdata_00898FCC[] __asm__("rdata_00898FCC");
extern unsigned char rdata_00898FF0[] __asm__("rdata_00898FF0");
extern unsigned char rdata_00899010[] __asm__("rdata_00899010");
extern unsigned char rdata_00899034[] __asm__("rdata_00899034");
extern unsigned char rdata_00899048[] __asm__("rdata_00899048");
extern unsigned char rdata_00899080[] __asm__("rdata_00899080");
extern unsigned char rdata_00899084[] __asm__("rdata_00899084");
extern unsigned char rdata_00899088[] __asm__("rdata_00899088");
extern unsigned char rdata_00899090[] __asm__("rdata_00899090");
extern unsigned char rdata_008990E0[] __asm__("rdata_008990E0");
extern unsigned char rdata_008990EC[] __asm__("rdata_008990EC");
extern unsigned char rdata_00899118[] __asm__("rdata_00899118");
extern unsigned char rdata_00899128[] __asm__("rdata_00899128");
extern unsigned char rdata_0089913C[] __asm__("rdata_0089913C");
extern unsigned char rdata_00899150[] __asm__("rdata_00899150");
extern unsigned char rdata_0089916C[] __asm__("rdata_0089916C");
extern unsigned char rdata_00899188[] __asm__("rdata_00899188");
extern unsigned char rdata_008991A0[] __asm__("rdata_008991A0");
extern unsigned char rdata_008991A4[] __asm__("rdata_008991A4");
extern unsigned char rdata_008991AC[] __asm__("rdata_008991AC");
extern unsigned char rdata_008991BC[] __asm__("rdata_008991BC");
extern unsigned char rdata_008991C0[] __asm__("rdata_008991C0");
extern unsigned char rdata_008991CC[] __asm__("rdata_008991CC");
extern unsigned char rdata_008991E4[] __asm__("rdata_008991E4");
extern unsigned char rdata_008995C8[] __asm__("rdata_008995C8");
extern unsigned char rdata_00899610[] __asm__("rdata_00899610");
extern unsigned char rdata_00899B20[] __asm__("rdata_00899B20");
extern unsigned char rdata_00899B68[] __asm__("rdata_00899B68");
extern unsigned char rdata_00899B80[] __asm__("rdata_00899B80");
extern unsigned char rdata_00899BD8[] __asm__("rdata_00899BD8");
extern unsigned char rdata_00899BE4[] __asm__("rdata_00899BE4");
extern unsigned char rdata_00899BF0[] __asm__("rdata_00899BF0");
extern unsigned char rdata_00899BFC[] __asm__("rdata_00899BFC");
extern unsigned char rdata_00899C04[] __asm__("rdata_00899C04");
extern unsigned char rdata_00899C0C[] __asm__("rdata_00899C0C");
extern unsigned char rdata_008A0BA4[] __asm__("rdata_008A0BA4");
extern unsigned char rdata_008A67BC[] __asm__("rdata_008A67BC");
extern unsigned char rdata_008B0EB8[] __asm__("rdata_008B0EB8");
extern unsigned char rdata_008B0ED4[] __asm__("rdata_008B0ED4");
extern unsigned char rdata_008B0EF0[] __asm__("rdata_008B0EF0");
extern unsigned char rdata_008B0F08[] __asm__("rdata_008B0F08");
extern unsigned char rdata_008B0F20[] __asm__("rdata_008B0F20");
extern unsigned char rdata_008B0F38[] __asm__("rdata_008B0F38");
extern unsigned char rdata_008B0F50[] __asm__("rdata_008B0F50");
extern unsigned char rdata_008B0F64[] __asm__("rdata_008B0F64");
extern unsigned char rdata_008B0F80[] __asm__("rdata_008B0F80");
extern unsigned char rdata_008B0F98[] __asm__("rdata_008B0F98");
extern unsigned char rdata_008B0FB0[] __asm__("rdata_008B0FB0");
extern unsigned char rdata_008B0FC4[] __asm__("rdata_008B0FC4");
extern unsigned char rdata_008B0FDC[] __asm__("rdata_008B0FDC");
extern unsigned char rdata_008B0FF4[] __asm__("rdata_008B0FF4");
extern unsigned char rdata_008B1010[] __asm__("rdata_008B1010");
extern unsigned char rdata_008B1024[] __asm__("rdata_008B1024");
extern unsigned char rdata_008B1040[] __asm__("rdata_008B1040");
extern unsigned char rdata_008B1060[] __asm__("rdata_008B1060");
extern unsigned char rdata_008B109C[] __asm__("rdata_008B109C");
extern unsigned char rdata_008B10D0[] __asm__("rdata_008B10D0");
extern unsigned char rdata_008B10DC[] __asm__("rdata_008B10DC");
extern unsigned char rdata_008B11D8[] __asm__("rdata_008B11D8");
extern unsigned char rdata_008B13A4[] __asm__("rdata_008B13A4");
extern unsigned char rdata_008B1480[] __asm__("rdata_008B1480");
extern unsigned char rdata_008B149C[] __asm__("rdata_008B149C");
extern unsigned char rdata_008B14F0[] __asm__("rdata_008B14F0");
extern unsigned char rdata_008B1514[] __asm__("rdata_008B1514");
extern unsigned char rdata_008B1534[] __asm__("rdata_008B1534");
extern unsigned char rdata_008B15F8[] __asm__("rdata_008B15F8");
extern unsigned char rdata_008B1618[] __asm__("rdata_008B1618");
extern unsigned char rdata_008B1634[] __asm__("rdata_008B1634");
extern unsigned char rdata_008B1670[] __asm__("rdata_008B1670");
extern unsigned char rdata_008B1810[] __asm__("rdata_008B1810");
extern unsigned char rdata_008B1830[] __asm__("rdata_008B1830");
extern unsigned char rdata_008B1850[] __asm__("rdata_008B1850");
extern unsigned char rdata_008B186C[] __asm__("rdata_008B186C");
extern unsigned char rdata_008B1888[] __asm__("rdata_008B1888");
extern unsigned char rdata_008B18A4[] __asm__("rdata_008B18A4");
extern unsigned char rdata_008B18C0[] __asm__("rdata_008B18C0");
extern unsigned char rdata_008B1934[] __asm__("rdata_008B1934");
extern unsigned char rdata_008B1974[] __asm__("rdata_008B1974");
extern unsigned char rdata_008B1994[] __asm__("rdata_008B1994");
extern unsigned char rdata_008B19B0[] __asm__("rdata_008B19B0");
extern unsigned char rdata_008B19D0[] __asm__("rdata_008B19D0");
extern unsigned char rdata_008B19EC[] __asm__("rdata_008B19EC");
extern unsigned char rdata_008B1A08[] __asm__("rdata_008B1A08");
extern unsigned char rdata_008B1A4C[] __asm__("rdata_008B1A4C");
extern unsigned char rdata_008B1A60[] __asm__("rdata_008B1A60");
extern unsigned char rdata_008B1A78[] __asm__("rdata_008B1A78");
extern unsigned char rdata_008B1AA4[] __asm__("rdata_008B1AA4");
extern unsigned char rdata_008B1AD0[] __asm__("rdata_008B1AD0");
extern unsigned char rdata_008B1AE4[] __asm__("rdata_008B1AE4");
extern unsigned char rdata_008B1B00[] __asm__("rdata_008B1B00");
extern unsigned char rdata_008B1B18[] __asm__("rdata_008B1B18");
extern unsigned char rdata_008B1B54[] __asm__("rdata_008B1B54");
extern unsigned char rdata_008B1B6C[] __asm__("rdata_008B1B6C");
extern unsigned char rdata_008B1B94[] __asm__("rdata_008B1B94");
extern unsigned char rdata_008B1BE0[] __asm__("rdata_008B1BE0");
extern unsigned char rdata_008B1C0C[] __asm__("rdata_008B1C0C");
extern unsigned char rdata_008B1C4C[] __asm__("rdata_008B1C4C");
extern unsigned char rdata_008B1C60[] __asm__("rdata_008B1C60");
extern unsigned char rdata_008B1C74[] __asm__("rdata_008B1C74");
extern unsigned char rdata_008B1CCC[] __asm__("rdata_008B1CCC");
extern unsigned char rdata_008B1CE4[] __asm__("rdata_008B1CE4");
extern unsigned char rdata_008B1CFC[] __asm__("rdata_008B1CFC");
extern unsigned char rdata_008B1D6C[] __asm__("rdata_008B1D6C");
extern unsigned char rdata_008B1D84[] __asm__("rdata_008B1D84");
extern unsigned char rdata_008B21A8[] __asm__("rdata_008B21A8");
extern unsigned char rdata_008B21E4[] __asm__("rdata_008B21E4");
extern unsigned char rdata_008B21EC[] __asm__("rdata_008B21EC");
extern unsigned char rdata_008B2498[] __asm__("rdata_008B2498");
extern unsigned char rdata_008B24A8[] __asm__("rdata_008B24A8");
extern unsigned char rdata_008B2558[] __asm__("rdata_008B2558");
extern unsigned char rdata_008B2578[] __asm__("rdata_008B2578");
extern unsigned char rdata_008B2594[] __asm__("rdata_008B2594");
extern unsigned char rdata_008B2598[] __asm__("rdata_008B2598");
extern unsigned char rdata_008B25D8[] __asm__("rdata_008B25D8");
extern unsigned char rdata_008B25F4[] __asm__("rdata_008B25F4");
extern unsigned char rdata_008B260C[] __asm__("rdata_008B260C");
extern unsigned char rdata_008B2628[] __asm__("rdata_008B2628");
extern unsigned char rdata_008B26A0[] __asm__("rdata_008B26A0");
extern unsigned char rdata_008B26B4[] __asm__("rdata_008B26B4");
extern unsigned char rdata_008B2730[] __asm__("rdata_008B2730");
extern unsigned char rdata_008B2748[] __asm__("rdata_008B2748");
extern unsigned char rdata_008B56AC[] __asm__("rdata_008B56AC");
extern unsigned char rdata_008B56C4[] __asm__("rdata_008B56C4");
extern unsigned char rdata_008B56DC[] __asm__("rdata_008B56DC");
extern unsigned char rdata_008B56F0[] __asm__("rdata_008B56F0");
extern unsigned char rdata_008B5704[] __asm__("rdata_008B5704");
extern unsigned char rdata_008B5718[] __asm__("rdata_008B5718");
extern unsigned char rdata_008B572C[] __asm__("rdata_008B572C");
extern unsigned char rdata_008B5740[] __asm__("rdata_008B5740");
extern unsigned char rdata_008B5754[] __asm__("rdata_008B5754");
extern unsigned char rdata_008B5768[] __asm__("rdata_008B5768");
extern unsigned char rdata_008B577C[] __asm__("rdata_008B577C");
extern unsigned char rdata_008B5790[] __asm__("rdata_008B5790");
extern unsigned char rdata_008C5B88[] __asm__("rdata_008C5B88");
extern unsigned char rdata_008C5B9C[] __asm__("rdata_008C5B9C");
extern unsigned char rdata_008C5BAC[] __asm__("rdata_008C5BAC");
extern unsigned char rdata_008C5BC0[] __asm__("rdata_008C5BC0");
extern unsigned char rdata_008C5BC8[] __asm__("rdata_008C5BC8");
extern unsigned char rdata_008C5BD8[] __asm__("rdata_008C5BD8");
extern unsigned char rdata_008C5BE0[] __asm__("rdata_008C5BE0");
extern unsigned char rdata_008C5C18[] __asm__("rdata_008C5C18");
extern unsigned char rdata_008C5C1C[] __asm__("rdata_008C5C1C");
extern unsigned char rdata_008C5C3C[] __asm__("rdata_008C5C3C");
extern unsigned char rdata_008C5C54[] __asm__("rdata_008C5C54");
extern unsigned char rdata_008C5C74[] __asm__("rdata_008C5C74");
extern unsigned char rdata_008C5C94[] __asm__("rdata_008C5C94");
extern unsigned char rdata_008C5DB4[] __asm__("rdata_008C5DB4");
extern unsigned char rdata_008C5DB8[] __asm__("rdata_008C5DB8");
extern unsigned char rdata_008C5DE0[] __asm__("rdata_008C5DE0");
extern unsigned char rdata_008C5DE8[] __asm__("rdata_008C5DE8");
extern unsigned char rdata_008C5E98[] __asm__("rdata_008C5E98");
extern unsigned char rdata_008C5F30[] __asm__("rdata_008C5F30");
extern unsigned char rdata_008C5FC8[] __asm__("rdata_008C5FC8");
extern unsigned char rdata_008C5FD0[] __asm__("rdata_008C5FD0");
extern unsigned char rdata_008C5FD8[] __asm__("rdata_008C5FD8");
extern unsigned char rdata_008C60A8[] __asm__("rdata_008C60A8");
extern unsigned char rdata_008C60B0[] __asm__("rdata_008C60B0");
extern unsigned char rdata_008C613C[] __asm__("rdata_008C613C");
extern unsigned char rdata_008C6174[] __asm__("rdata_008C6174");
extern unsigned char rdata_008C6180[] __asm__("rdata_008C6180");
extern unsigned char rdata_008C61B4[] __asm__("rdata_008C61B4");
extern unsigned char rdata_008C61DC[] __asm__("rdata_008C61DC");
extern unsigned char rdata_008C69D0[] __asm__("rdata_008C69D0");
extern unsigned char rdata_008C69DC[] __asm__("rdata_008C69DC");
extern unsigned char rdata_008C69E8[] __asm__("rdata_008C69E8");
extern unsigned char rdata_008C69F4[] __asm__("rdata_008C69F4");
extern unsigned char rdata_008C6A00[] __asm__("rdata_008C6A00");
extern unsigned char rdata_008C6A0C[] __asm__("rdata_008C6A0C");
extern unsigned char rdata_008C6A18[] __asm__("rdata_008C6A18");
extern unsigned char rdata_008C6A24[] __asm__("rdata_008C6A24");
extern unsigned char rdata_008C6B64[] __asm__("rdata_008C6B64");
extern unsigned char rdata_008C8224[] __asm__("rdata_008C8224");
extern unsigned char rdata_008C822C[] __asm__("rdata_008C822C");
extern unsigned char rdata_008C8234[] __asm__("rdata_008C8234");
extern unsigned char rdata_008C8360[] __asm__("rdata_008C8360");
extern unsigned char rdata_008C8440[] __asm__("rdata_008C8440");
extern unsigned char rdata_008C8458[] __asm__("rdata_008C8458");
extern unsigned char data_008EE4E0[] __asm__("data_008EE4E0");
extern unsigned char data_008EE558[] __asm__("data_008EE558");
extern unsigned char data_008EE560[] __asm__("data_008EE560");
extern unsigned char data_008EE564[] __asm__("data_008EE564");
extern unsigned char data_008EE568[] __asm__("data_008EE568");
extern unsigned char data_008EE570[] __asm__("data_008EE570");
extern unsigned char data_008EE5B8[] __asm__("data_008EE5B8");
extern unsigned char data_008EE5BC[] __asm__("data_008EE5BC");
extern unsigned char data_008EE648[] __asm__("data_008EE648");
extern unsigned char data_008EE64C[] __asm__("data_008EE64C");
extern unsigned char data_008EE650[] __asm__("data_008EE650");
extern unsigned char data_008EE66C[] __asm__("data_008EE66C");
extern unsigned char data_008EE698[] __asm__("data_008EE698");
extern unsigned char data_008EE6C0[] __asm__("data_008EE6C0");
extern unsigned char data_008EE6C4[] __asm__("data_008EE6C4");
extern unsigned char data_008EE6C8[] __asm__("data_008EE6C8");
extern unsigned char data_008EE6E8[] __asm__("data_008EE6E8");
extern unsigned char data_008EE704[] __asm__("data_008EE704");
extern unsigned char data_008EE714[] __asm__("data_008EE714");
extern unsigned char data_008EE724[] __asm__("data_008EE724");
extern unsigned char data_008EE744[] __asm__("data_008EE744");
extern unsigned char data_008EE754[] __asm__("data_008EE754");
extern unsigned char data_008EE764[] __asm__("data_008EE764");
extern unsigned char data_008EE768[] __asm__("data_008EE768");
extern unsigned char data_008EE76C[] __asm__("data_008EE76C");
extern unsigned char data_008EE780[] __asm__("data_008EE780");
extern unsigned char data_008EE7A0[] __asm__("data_008EE7A0");
extern unsigned char data_008EE7B0[] __asm__("data_008EE7B0");
extern unsigned char data_008EE7C0[] __asm__("data_008EE7C0");
extern unsigned char data_008EE7D8[] __asm__("data_008EE7D8");
extern unsigned char data_008EEA88[] __asm__("data_008EEA88");
extern unsigned char data_008EEA98[] __asm__("data_008EEA98");
extern unsigned char data_008EEB04[] __asm__("data_008EEB04");
extern unsigned char data_008EF9B8[] __asm__("data_008EF9B8");
extern unsigned char data_008EF9C4[] __asm__("data_008EF9C4");
extern unsigned char data_008EF9C8[] __asm__("data_008EF9C8");
extern unsigned char data_008EF9D4[] __asm__("data_008EF9D4");
extern unsigned char data_008EF9D8[] __asm__("data_008EF9D8");
extern unsigned char data_008EF9E4[] __asm__("data_008EF9E4");
extern unsigned char data_008EF9E8[] __asm__("data_008EF9E8");
extern unsigned char data_008EF9F4[] __asm__("data_008EF9F4");
extern unsigned char data_008EF9F8[] __asm__("data_008EF9F8");
extern unsigned char data_008EFA04[] __asm__("data_008EFA04");
extern unsigned char data_008EFA08[] __asm__("data_008EFA08");
extern unsigned char data_008EFA14[] __asm__("data_008EFA14");
extern unsigned char data_008EFA18[] __asm__("data_008EFA18");
extern unsigned char data_008EFA28[] __asm__("data_008EFA28");
extern unsigned char data_008EFA2C[] __asm__("data_008EFA2C");
extern unsigned char data_008EFA3C[] __asm__("data_008EFA3C");
extern unsigned char data_008EFA40[] __asm__("data_008EFA40");
extern unsigned char data_008EFA44[] __asm__("data_008EFA44");
extern unsigned char data_008EFA54[] __asm__("data_008EFA54");
extern unsigned char data_008EFA58[] __asm__("data_008EFA58");
extern unsigned char data_008EFA64[] __asm__("data_008EFA64");
extern unsigned char data_008EFA68[] __asm__("data_008EFA68");
extern unsigned char data_008EFA6C[] __asm__("data_008EFA6C");
extern unsigned char data_008EFA78[] __asm__("data_008EFA78");
extern unsigned char data_008EFA7C[] __asm__("data_008EFA7C");
extern unsigned char data_008EFA8C[] __asm__("data_008EFA8C");
extern unsigned char data_008EFA90[] __asm__("data_008EFA90");
extern unsigned char data_008EFA9C[] __asm__("data_008EFA9C");
extern unsigned char data_008EFAA0[] __asm__("data_008EFAA0");
extern unsigned char data_008EFAAC[] __asm__("data_008EFAAC");
extern unsigned char data_008EFAB0[] __asm__("data_008EFAB0");
extern unsigned char data_008EFABC[] __asm__("data_008EFABC");
extern unsigned char data_008EFAC0[] __asm__("data_008EFAC0");
extern unsigned char data_008EFACC[] __asm__("data_008EFACC");
extern unsigned char data_008EFAD0[] __asm__("data_008EFAD0");
extern unsigned char data_008EFADC[] __asm__("data_008EFADC");
extern unsigned char data_008EFAE0[] __asm__("data_008EFAE0");
extern unsigned char data_008EFAEC[] __asm__("data_008EFAEC");
extern unsigned char data_008EFAF0[] __asm__("data_008EFAF0");
extern unsigned char data_008EFAFC[] __asm__("data_008EFAFC");
extern unsigned char data_008EFB00[] __asm__("data_008EFB00");
extern unsigned char data_008EFB0C[] __asm__("data_008EFB0C");
extern unsigned char data_008EFB10[] __asm__("data_008EFB10");
extern unsigned char data_008EFB2C[] __asm__("data_008EFB2C");
extern unsigned char data_008EFB30[] __asm__("data_008EFB30");
extern unsigned char data_008EFB3C[] __asm__("data_008EFB3C");
extern unsigned char data_008EFB40[] __asm__("data_008EFB40");
extern unsigned char data_008EFB4C[] __asm__("data_008EFB4C");
extern unsigned char data_008EFB50[] __asm__("data_008EFB50");
extern unsigned char data_008EFB5C[] __asm__("data_008EFB5C");
extern unsigned char data_008EFB60[] __asm__("data_008EFB60");
extern unsigned char data_008EFB6C[] __asm__("data_008EFB6C");
extern unsigned char data_008EFB70[] __asm__("data_008EFB70");
extern unsigned char data_008EFB7C[] __asm__("data_008EFB7C");
extern unsigned char data_008EFB80[] __asm__("data_008EFB80");
extern unsigned char data_008EFB8C[] __asm__("data_008EFB8C");
extern unsigned char data_008EFB90[] __asm__("data_008EFB90");
extern unsigned char data_008EFB9C[] __asm__("data_008EFB9C");
extern unsigned char data_008EFBA0[] __asm__("data_008EFBA0");
extern unsigned char data_008EFBAC[] __asm__("data_008EFBAC");
extern unsigned char data_008EFBB0[] __asm__("data_008EFBB0");
extern unsigned char data_008EFBBC[] __asm__("data_008EFBBC");
extern unsigned char data_008EFBC0[] __asm__("data_008EFBC0");
extern unsigned char data_008EFBCC[] __asm__("data_008EFBCC");
extern unsigned char data_008EFBD0[] __asm__("data_008EFBD0");
extern unsigned char data_008EFBDC[] __asm__("data_008EFBDC");
extern unsigned char data_008EFBE0[] __asm__("data_008EFBE0");
extern unsigned char data_008EFBF0[] __asm__("data_008EFBF0");
extern unsigned char data_008EFBFC[] __asm__("data_008EFBFC");
extern unsigned char data_008EFC00[] __asm__("data_008EFC00");
extern unsigned char data_008EFC0C[] __asm__("data_008EFC0C");
extern unsigned char data_008EFC10[] __asm__("data_008EFC10");
extern unsigned char data_008EFC1C[] __asm__("data_008EFC1C");
extern unsigned char data_008EFC20[] __asm__("data_008EFC20");
extern unsigned char data_008EFC2C[] __asm__("data_008EFC2C");
extern unsigned char data_008EFC30[] __asm__("data_008EFC30");
extern unsigned char data_008EFC3C[] __asm__("data_008EFC3C");
extern unsigned char data_008EFC40[] __asm__("data_008EFC40");
extern unsigned char data_008EFC4C[] __asm__("data_008EFC4C");
extern unsigned char data_008EFC50[] __asm__("data_008EFC50");
extern unsigned char data_008EFC5C[] __asm__("data_008EFC5C");
extern unsigned char data_008EFC70[] __asm__("data_008EFC70");
extern unsigned char data_008EFC74[] __asm__("data_008EFC74");
extern unsigned char data_008EFC80[] __asm__("data_008EFC80");
extern unsigned char data_008EFC84[] __asm__("data_008EFC84");
extern unsigned char data_008EFC90[] __asm__("data_008EFC90");
extern unsigned char data_008EFCC0[] __asm__("data_008EFCC0");
extern unsigned char data_008EFCF0[] __asm__("data_008EFCF0");
extern unsigned char data_008EFCF4[] __asm__("data_008EFCF4");
extern unsigned char data_008EFCF8[] __asm__("data_008EFCF8");
extern unsigned char data_008EFD04[] __asm__("data_008EFD04");
extern unsigned char data_008EFD0C[] __asm__("data_008EFD0C");
extern unsigned char data_008EFD58[] __asm__("data_008EFD58");
extern unsigned char data_008EFD5C[] __asm__("data_008EFD5C");
extern unsigned char data_008EFD68[] __asm__("data_008EFD68");
extern unsigned char data_008EFD6C[] __asm__("data_008EFD6C");
extern unsigned char data_008EFD78[] __asm__("data_008EFD78");
extern unsigned char data_008EFD7C[] __asm__("data_008EFD7C");
extern unsigned char data_008EFD80[] __asm__("data_008EFD80");
extern unsigned char data_008EFD84[] __asm__("data_008EFD84");
extern unsigned char data_008EFD88[] __asm__("data_008EFD88");
extern unsigned char data_008EFD94[] __asm__("data_008EFD94");
extern unsigned char data_008EFD98[] __asm__("data_008EFD98");
extern unsigned char data_008EFDA4[] __asm__("data_008EFDA4");
extern unsigned char data_008EFDA8[] __asm__("data_008EFDA8");
extern unsigned char data_008EFDB4[] __asm__("data_008EFDB4");
extern unsigned char data_008EFDB8[] __asm__("data_008EFDB8");
extern unsigned char data_008EFDC4[] __asm__("data_008EFDC4");
extern unsigned char data_008EFDC8[] __asm__("data_008EFDC8");
extern unsigned char data_008EFDD4[] __asm__("data_008EFDD4");
extern unsigned char data_008EFDD8[] __asm__("data_008EFDD8");
extern unsigned char data_008EFDE4[] __asm__("data_008EFDE4");
extern unsigned char data_008EFDE8[] __asm__("data_008EFDE8");
extern unsigned char data_008EFDF4[] __asm__("data_008EFDF4");
extern unsigned char data_008EFDF8[] __asm__("data_008EFDF8");
extern unsigned char data_008F0230[] __asm__("data_008F0230");
extern unsigned char data_008F0238[] __asm__("data_008F0238");
extern unsigned char data_008F0240[] __asm__("data_008F0240");
extern unsigned char data_008F0248[] __asm__("data_008F0248");
extern unsigned char data_008F0250[] __asm__("data_008F0250");
extern unsigned char data_008F0258[] __asm__("data_008F0258");
extern unsigned char data_008F0260[] __asm__("data_008F0260");
extern unsigned char data_008F0268[] __asm__("data_008F0268");
extern unsigned char data_008F0270[] __asm__("data_008F0270");
extern unsigned char data_008F0278[] __asm__("data_008F0278");
extern unsigned char data_008F0280[] __asm__("data_008F0280");
extern unsigned char data_008F0288[] __asm__("data_008F0288");
extern unsigned char data_008F0290[] __asm__("data_008F0290");
extern unsigned char data_008F0298[] __asm__("data_008F0298");
extern unsigned char data_008F02A0[] __asm__("data_008F02A0");
extern unsigned char data_008F02A8[] __asm__("data_008F02A8");
extern unsigned char data_008F02B0[] __asm__("data_008F02B0");
extern unsigned char data_008F02B8[] __asm__("data_008F02B8");
extern unsigned char data_008F02C0[] __asm__("data_008F02C0");
extern unsigned char data_008F02C8[] __asm__("data_008F02C8");
extern unsigned char data_008F02D0[] __asm__("data_008F02D0");
extern unsigned char data_008F02D8[] __asm__("data_008F02D8");
extern unsigned char data_008F02E0[] __asm__("data_008F02E0");
extern unsigned char data_008F02E8[] __asm__("data_008F02E8");
extern unsigned char data_008F02F0[] __asm__("data_008F02F0");
extern unsigned char data_008F02F8[] __asm__("data_008F02F8");
extern unsigned char data_008F0300[] __asm__("data_008F0300");
extern unsigned char data_008F0308[] __asm__("data_008F0308");
extern unsigned char data_008F0310[] __asm__("data_008F0310");
extern unsigned char data_008F0318[] __asm__("data_008F0318");
extern unsigned char data_008F0320[] __asm__("data_008F0320");
extern unsigned char data_008F0328[] __asm__("data_008F0328");
extern unsigned char data_008F0330[] __asm__("data_008F0330");
extern unsigned char data_008F0338[] __asm__("data_008F0338");
extern unsigned char data_008F0340[] __asm__("data_008F0340");
extern unsigned char data_008F0348[] __asm__("data_008F0348");
extern unsigned char data_008F0350[] __asm__("data_008F0350");
extern unsigned char data_008F0358[] __asm__("data_008F0358");
extern unsigned char data_008F0360[] __asm__("data_008F0360");
extern unsigned char data_008F0368[] __asm__("data_008F0368");
extern unsigned char data_008F0370[] __asm__("data_008F0370");
extern unsigned char data_008F0378[] __asm__("data_008F0378");
extern unsigned char data_008F0394[] __asm__("data_008F0394");
extern unsigned char data_008F2268[] __asm__("data_008F2268");
extern unsigned char data_00901BC4[] __asm__("data_00901BC4");
extern unsigned char data_009020A0[] __asm__("data_009020A0");
extern unsigned char data_0090BB90[] __asm__("data_0090BB90");
extern unsigned char data_0090BBC0[] __asm__("data_0090BBC0");
extern unsigned char data_0090BCE0[] __asm__("data_0090BCE0");
extern unsigned char data_0090BCE4[] __asm__("data_0090BCE4");
extern unsigned char data_0090C540[] __asm__("data_0090C540");
extern unsigned char data_0090C568[] __asm__("data_0090C568");
extern unsigned char data_0090D1E0[] __asm__("data_0090D1E0");
extern unsigned char data_0090D1E1[] __asm__("data_0090D1E1");
extern unsigned char data_0090D1E4[] __asm__("data_0090D1E4");
extern unsigned char data_0090D24C[] __asm__("data_0090D24C");
extern unsigned char data_0090D250[] __asm__("data_0090D250");
extern unsigned char data_0090D270[] __asm__("data_0090D270");
extern unsigned char data_0090D274[] __asm__("data_0090D274");
extern unsigned char data_0090D278[] __asm__("data_0090D278");
extern unsigned char data_0090D27C[] __asm__("data_0090D27C");
extern unsigned char data_0090D280[] __asm__("data_0090D280");
extern unsigned char data_0090D284[] __asm__("data_0090D284");
extern unsigned char data_0090D334[] __asm__("data_0090D334");
extern unsigned char data_0090D4E4[] __asm__("data_0090D4E4");
extern unsigned char data_0090DB20[] __asm__("data_0090DB20");
extern unsigned char bss_0091176C[] __asm__("bss_0091176C");
extern unsigned char bss_00911770[] __asm__("bss_00911770");
extern unsigned char bss_00911774[] __asm__("bss_00911774");
extern unsigned char bss_00911778[] __asm__("bss_00911778");
extern unsigned char bss_0091177C[] __asm__("bss_0091177C");
extern unsigned char bss_00911780[] __asm__("bss_00911780");
extern unsigned char bss_00911784[] __asm__("bss_00911784");
extern unsigned char bss_00911788[] __asm__("bss_00911788");
extern unsigned char bss_0091178C[] __asm__("bss_0091178C");
extern unsigned char bss_00911790[] __asm__("bss_00911790");
extern unsigned char bss_00911794[] __asm__("bss_00911794");
extern unsigned char bss_00911798[] __asm__("bss_00911798");
extern unsigned char bss_0091179C[] __asm__("bss_0091179C");
extern unsigned char bss_009117A0[] __asm__("bss_009117A0");
extern unsigned char bss_009117A4[] __asm__("bss_009117A4");
extern unsigned char bss_009117A8[] __asm__("bss_009117A8");
extern unsigned char bss_009117AC[] __asm__("bss_009117AC");
extern unsigned char bss_009117B0[] __asm__("bss_009117B0");
extern unsigned char bss_009117B4[] __asm__("bss_009117B4");
extern unsigned char bss_009117B8[] __asm__("bss_009117B8");
extern unsigned char bss_009117BC[] __asm__("bss_009117BC");
extern unsigned char bss_009117C0[] __asm__("bss_009117C0");
extern unsigned char bss_009117C4[] __asm__("bss_009117C4");
extern unsigned char bss_009117C8[] __asm__("bss_009117C8");
extern unsigned char bss_009117CC[] __asm__("bss_009117CC");
extern unsigned char bss_009117E4[] __asm__("bss_009117E4");
extern unsigned char bss_00911804[] __asm__("bss_00911804");
extern unsigned char bss_00911808[] __asm__("bss_00911808");
extern unsigned char bss_00911810[] __asm__("bss_00911810");
extern unsigned char bss_00911814[] __asm__("bss_00911814");
extern unsigned char bss_00911E98[] __asm__("bss_00911E98");
extern unsigned char bss_00911E9C[] __asm__("bss_00911E9C");
extern unsigned char bss_00911EBC[] __asm__("bss_00911EBC");
extern unsigned char bss_00911EC0[] __asm__("bss_00911EC0");
extern unsigned char bss_00911ED4[] __asm__("bss_00911ED4");
extern unsigned char bss_00911EE4[] __asm__("bss_00911EE4");
extern unsigned char bss_00911EF0[] __asm__("bss_00911EF0");
extern unsigned char bss_00911EF4[] __asm__("bss_00911EF4");
extern unsigned char bss_00911EF8[] __asm__("bss_00911EF8");
extern unsigned char bss_00911EFC[] __asm__("bss_00911EFC");
extern unsigned char bss_00911F00[] __asm__("bss_00911F00");
extern unsigned char bss_00911F10[] __asm__("bss_00911F10");
extern unsigned char bss_00911F18[] __asm__("bss_00911F18");
extern unsigned char bss_00911F54[] __asm__("bss_00911F54");
extern unsigned char bss_00911F58[] __asm__("bss_00911F58");
extern unsigned char bss_00911F5C[] __asm__("bss_00911F5C");
extern unsigned char bss_00911F60[] __asm__("bss_00911F60");
extern unsigned char bss_00911F64[] __asm__("bss_00911F64");
extern unsigned char bss_00911F68[] __asm__("bss_00911F68");
extern unsigned char bss_00911F6C[] __asm__("bss_00911F6C");
extern unsigned char bss_00911F70[] __asm__("bss_00911F70");
extern unsigned char bss_00911F74[] __asm__("bss_00911F74");
extern unsigned char bss_00911F78[] __asm__("bss_00911F78");
extern unsigned char bss_00911F7C[] __asm__("bss_00911F7C");
extern unsigned char bss_00911F84[] __asm__("bss_00911F84");
extern unsigned char bss_00911F88[] __asm__("bss_00911F88");
extern unsigned char bss_00911F8C[] __asm__("bss_00911F8C");
extern unsigned char bss_00911F90[] __asm__("bss_00911F90");
extern unsigned char bss_00911F94[] __asm__("bss_00911F94");
extern unsigned char bss_00911F9C[] __asm__("bss_00911F9C");
extern unsigned char bss_00911FA0[] __asm__("bss_00911FA0");
extern unsigned char bss_00911FA4[] __asm__("bss_00911FA4");
extern unsigned char bss_00911FBC[] __asm__("bss_00911FBC");
extern unsigned char bss_00911FC8[] __asm__("bss_00911FC8");
extern unsigned char bss_00911FCC[] __asm__("bss_00911FCC");
extern unsigned char bss_00911FE0[] __asm__("bss_00911FE0");
extern unsigned char bss_00911FE4[] __asm__("bss_00911FE4");
extern unsigned char bss_00911FE5[] __asm__("bss_00911FE5");
extern unsigned char bss_00911FF8[] __asm__("bss_00911FF8");
extern unsigned char bss_00911FF9[] __asm__("bss_00911FF9");
extern unsigned char bss_00911FFA[] __asm__("bss_00911FFA");
extern unsigned char bss_0091205C[] __asm__("bss_0091205C");
extern unsigned char bss_0091206C[] __asm__("bss_0091206C");
extern unsigned char bss_00912078[] __asm__("bss_00912078");
extern unsigned char bss_0091207C[] __asm__("bss_0091207C");
extern unsigned char bss_00912088[] __asm__("bss_00912088");
extern unsigned char bss_0091208C[] __asm__("bss_0091208C");
extern unsigned char bss_009120B4[] __asm__("bss_009120B4");
extern unsigned char bss_009120C4[] __asm__("bss_009120C4");
extern unsigned char bss_009120C8[] __asm__("bss_009120C8");
extern unsigned char bss_009120D0[] __asm__("bss_009120D0");
extern unsigned char bss_009120D8[] __asm__("bss_009120D8");
extern unsigned char bss_009120DC[] __asm__("bss_009120DC");
extern unsigned char bss_009120E0[] __asm__("bss_009120E0");
extern unsigned char bss_009120E4[] __asm__("bss_009120E4");
extern unsigned char bss_009120E8[] __asm__("bss_009120E8");
extern unsigned char bss_009120EC[] __asm__("bss_009120EC");
extern unsigned char bss_00912120[] __asm__("bss_00912120");
extern unsigned char bss_00912128[] __asm__("bss_00912128");
extern unsigned char bss_0091212C[] __asm__("bss_0091212C");
extern unsigned char bss_00912130[] __asm__("bss_00912130");
extern unsigned char bss_00912134[] __asm__("bss_00912134");
extern unsigned char bss_00912138[] __asm__("bss_00912138");
extern unsigned char bss_009121CC[] __asm__("bss_009121CC");
extern unsigned char bss_00912270[] __asm__("bss_00912270");
extern unsigned char bss_00912398[] __asm__("bss_00912398");
extern unsigned char bss_009123E0[] __asm__("bss_009123E0");
extern unsigned char bss_009123E4[] __asm__("bss_009123E4");
extern unsigned char bss_009123EC[] __asm__("bss_009123EC");
extern unsigned char bss_00912824[] __asm__("bss_00912824");
extern unsigned char bss_00912828[] __asm__("bss_00912828");
extern unsigned char bss_00913BD8[] __asm__("bss_00913BD8");
extern unsigned char bss_00913C40[] __asm__("bss_00913C40");
extern unsigned char bss_00913C44[] __asm__("bss_00913C44");
extern unsigned char bss_00913F30[] __asm__("bss_00913F30");
extern unsigned char bss_00913F34[] __asm__("bss_00913F34");
extern unsigned char bss_00914290[] __asm__("bss_00914290");
extern unsigned char bss_00914294[] __asm__("bss_00914294");
extern unsigned char bss_00914298[] __asm__("bss_00914298");
extern unsigned char bss_0091429C[] __asm__("bss_0091429C");
extern unsigned char bss_009142A0[] __asm__("bss_009142A0");
extern unsigned char bss_009142A4[] __asm__("bss_009142A4");
extern unsigned char bss_009142AC[] __asm__("bss_009142AC");
extern unsigned char bss_009142B4[] __asm__("bss_009142B4");
extern unsigned char bss_009142BC[] __asm__("bss_009142BC");
extern unsigned char bss_009142D4[] __asm__("bss_009142D4");
extern unsigned char bss_009142E4[] __asm__("bss_009142E4");
extern unsigned char bss_009142E5[] __asm__("bss_009142E5");
extern unsigned char bss_009142E7[] __asm__("bss_009142E7");
extern unsigned char bss_009142EC[] __asm__("bss_009142EC");
extern unsigned char bss_009142F0[] __asm__("bss_009142F0");
extern unsigned char bss_009142F4[] __asm__("bss_009142F4");
extern unsigned char bss_00914318[] __asm__("bss_00914318");
extern unsigned char bss_00914324[] __asm__("bss_00914324");
extern unsigned char bss_0091432C[] __asm__("bss_0091432C");
extern unsigned char bss_00914330[] __asm__("bss_00914330");
extern unsigned char bss_00914354[] __asm__("bss_00914354");
extern unsigned char bss_00914358[] __asm__("bss_00914358");
extern unsigned char bss_0091435C[] __asm__("bss_0091435C");
extern unsigned char bss_00914360[] __asm__("bss_00914360");
extern unsigned char bss_0091436C[] __asm__("bss_0091436C");
extern unsigned char bss_009143FC[] __asm__("bss_009143FC");
extern unsigned char bss_00914414[] __asm__("bss_00914414");
extern unsigned char bss_0091441C[] __asm__("bss_0091441C");
extern unsigned char bss_00914420[] __asm__("bss_00914420");
extern unsigned char bss_00914424[] __asm__("bss_00914424");
extern unsigned char bss_00914524[] __asm__("bss_00914524");
extern unsigned char bss_00914528[] __asm__("bss_00914528");
extern unsigned char bss_00914540[] __asm__("bss_00914540");
extern unsigned char bss_00914544[] __asm__("bss_00914544");
extern unsigned char bss_00914548[] __asm__("bss_00914548");
extern unsigned char bss_009145B0[] __asm__("bss_009145B0");
extern unsigned char bss_009145D8[] __asm__("bss_009145D8");
extern unsigned char bss_009145DC[] __asm__("bss_009145DC");
extern unsigned char bss_009145E0[] __asm__("bss_009145E0");
extern unsigned char bss_009145E4[] __asm__("bss_009145E4");
extern unsigned char bss_009145E8[] __asm__("bss_009145E8");
extern unsigned char bss_009145EC[] __asm__("bss_009145EC");
extern unsigned char bss_009145F0[] __asm__("bss_009145F0");
extern unsigned char bss_009145F4[] __asm__("bss_009145F4");
extern unsigned char bss_0091474C[] __asm__("bss_0091474C");
extern unsigned char bss_00914768[] __asm__("bss_00914768");
extern unsigned char bss_0091476C[] __asm__("bss_0091476C");
extern unsigned char bss_00914770[] __asm__("bss_00914770");
extern unsigned char bss_00914774[] __asm__("bss_00914774");
extern unsigned char bss_009147D4[] __asm__("bss_009147D4");
extern unsigned char bss_009147DC[] __asm__("bss_009147DC");
extern unsigned char bss_009147E4[] __asm__("bss_009147E4");
extern unsigned char bss_009147EC[] __asm__("bss_009147EC");
extern unsigned char bss_009147F4[] __asm__("bss_009147F4");
extern unsigned char bss_009147FC[] __asm__("bss_009147FC");
extern unsigned char bss_00914804[] __asm__("bss_00914804");
extern unsigned char bss_0091480C[] __asm__("bss_0091480C");
extern unsigned char bss_00914814[] __asm__("bss_00914814");
extern unsigned char bss_0091481C[] __asm__("bss_0091481C");
extern unsigned char bss_00914824[] __asm__("bss_00914824");
extern unsigned char bss_0091482C[] __asm__("bss_0091482C");
extern unsigned char bss_00914834[] __asm__("bss_00914834");
extern unsigned char bss_0091483C[] __asm__("bss_0091483C");
extern unsigned char bss_00914844[] __asm__("bss_00914844");
extern unsigned char bss_0091484C[] __asm__("bss_0091484C");
extern unsigned char bss_00914854[] __asm__("bss_00914854");
extern unsigned char bss_0091485C[] __asm__("bss_0091485C");
extern unsigned char bss_00914864[] __asm__("bss_00914864");
extern unsigned char bss_0091486C[] __asm__("bss_0091486C");
extern unsigned char bss_00914874[] __asm__("bss_00914874");
extern unsigned char bss_0091487C[] __asm__("bss_0091487C");
extern unsigned char bss_00914884[] __asm__("bss_00914884");
extern unsigned char bss_0091488C[] __asm__("bss_0091488C");
extern unsigned char bss_00914894[] __asm__("bss_00914894");
extern unsigned char bss_0091489C[] __asm__("bss_0091489C");
extern unsigned char bss_009148A4[] __asm__("bss_009148A4");
extern unsigned char bss_009148AC[] __asm__("bss_009148AC");
extern unsigned char bss_009148B4[] __asm__("bss_009148B4");
extern unsigned char bss_009148BC[] __asm__("bss_009148BC");
extern unsigned char bss_009148C4[] __asm__("bss_009148C4");
extern unsigned char bss_009148CC[] __asm__("bss_009148CC");
extern unsigned char bss_009148D4[] __asm__("bss_009148D4");
extern unsigned char bss_009148F8[] __asm__("bss_009148F8");
extern unsigned char bss_0091491C[] __asm__("bss_0091491C");
extern unsigned char bss_00914924[] __asm__("bss_00914924");
extern unsigned char bss_00914934[] __asm__("bss_00914934");
extern unsigned char bss_0091493C[] __asm__("bss_0091493C");
extern unsigned char bss_00914944[] __asm__("bss_00914944");
extern unsigned char bss_0091494C[] __asm__("bss_0091494C");
extern unsigned char bss_00914A28[] __asm__("bss_00914A28");
extern unsigned char bss_00914A30[] __asm__("bss_00914A30");
extern unsigned char bss_00914A4C[] __asm__("bss_00914A4C");
extern unsigned char bss_00914A54[] __asm__("bss_00914A54");
extern unsigned char bss_00914A7C[] __asm__("bss_00914A7C");
extern unsigned char bss_00914A84[] __asm__("bss_00914A84");
extern unsigned char bss_00914AB4[] __asm__("bss_00914AB4");
extern unsigned char bss_00914AB8[] __asm__("bss_00914AB8");
extern unsigned char bss_00914ABC[] __asm__("bss_00914ABC");
extern unsigned char bss_00914AC0[] __asm__("bss_00914AC0");
extern unsigned char bss_00914AC4[] __asm__("bss_00914AC4");
extern unsigned char bss_00914AC8[] __asm__("bss_00914AC8");
extern unsigned char bss_00914ACC[] __asm__("bss_00914ACC");
extern unsigned char bss_00914AD0[] __asm__("bss_00914AD0");
extern unsigned char bss_00914AD4[] __asm__("bss_00914AD4");
extern unsigned char bss_00914AD8[] __asm__("bss_00914AD8");
extern unsigned char bss_00914ADC[] __asm__("bss_00914ADC");
extern unsigned char bss_00914AE0[] __asm__("bss_00914AE0");
extern unsigned char bss_00914AE4[] __asm__("bss_00914AE4");
extern unsigned char bss_00914AE8[] __asm__("bss_00914AE8");
extern unsigned char bss_00914AF4[] __asm__("bss_00914AF4");
extern unsigned char bss_00914AF8[] __asm__("bss_00914AF8");
extern unsigned char bss_00914AFC[] __asm__("bss_00914AFC");
extern unsigned char bss_00914B00[] __asm__("bss_00914B00");
extern unsigned char bss_00914B04[] __asm__("bss_00914B04");
extern unsigned char bss_009260A8[] __asm__("bss_009260A8");
extern unsigned char bss_009260B2[] __asm__("bss_009260B2");
extern unsigned char bss_0099221C[] __asm__("bss_0099221C");
extern unsigned char bss_00992224[] __asm__("bss_00992224");
extern unsigned char bss_0099222C[] __asm__("nisSpeechModuleSlot");
extern unsigned char bss_00992238[] __asm__("bss_00992238");
extern unsigned char bss_0099223C[] __asm__("bss_0099223C");
extern unsigned char bss_00992240[] __asm__("bss_00992240");
extern unsigned char bss_00992248[] __asm__("bss_00992248");
extern unsigned char bss_0099224C[] __asm__("bss_0099224C");
extern unsigned char bss_00992250[] __asm__("bss_00992250");
extern unsigned char bss_00992254[] __asm__("bss_00992254");
extern unsigned char bss_00992258[] __asm__("bss_00992258");
extern unsigned char bss_00992260[] __asm__("bss_00992260");
extern unsigned char bss_00992264[] __asm__("bss_00992264");
extern unsigned char bss_0099226C[] __asm__("bss_0099226C");
extern unsigned char bss_00992270[] __asm__("bss_00992270");
extern unsigned char bss_00992274[] __asm__("bss_00992274");
extern unsigned char bss_00992278[] __asm__("bss_00992278");
extern unsigned char bss_0099227C[] __asm__("bss_0099227C");
extern unsigned char bss_00992280[] __asm__("bss_00992280");
extern unsigned char bss_00992284[] __asm__("bss_00992284");
extern unsigned char bss_00992288[] __asm__("bss_00992288");
extern unsigned char bss_0099228C[] __asm__("bss_0099228C");
extern unsigned char bss_00992290[] __asm__("bss_00992290");
extern unsigned char bss_009922A0[] __asm__("bss_009922A0");
extern unsigned char bss_009922A4[] __asm__("bss_009922A4");
extern unsigned char bss_009922A8[] __asm__("bss_009922A8");
extern unsigned char bss_009922AC[] __asm__("bss_009922AC");
extern unsigned char bss_009922B4[] __asm__("bss_009922B4");
extern unsigned char bss_009922BC[] __asm__("bss_009922BC");
extern unsigned char bss_009922C0[] __asm__("bss_009922C0");
extern unsigned char bss_009922C4[] __asm__("bss_009922C4");
extern unsigned char bss_0099230C[] __asm__("bss_0099230C");
extern unsigned char bss_00992324[] __asm__("bss_00992324");
extern unsigned char bss_0099233C[] __asm__("bss_0099233C");
extern unsigned char bss_00992344[] __asm__("bss_00992344");
extern unsigned char bss_00992364[] __asm__("bss_00992364");
extern unsigned char bss_00992374[] __asm__("bss_00992374");
extern unsigned char bss_0099238C[] __asm__("bss_0099238C");
extern unsigned char bss_0099239C[] __asm__("bss_0099239C");
extern unsigned char bss_009923AC[] __asm__("bss_009923AC");
extern unsigned char bss_009923B4[] __asm__("bss_009923B4");
extern unsigned char bss_009923CC[] __asm__("bss_009923CC");
extern unsigned char bss_009923D4[] __asm__("bss_009923D4");
extern unsigned char bss_009923E4[] __asm__("bss_009923E4");
extern unsigned char bss_009923FC[] __asm__("bss_009923FC");
extern unsigned char bss_0099241C[] __asm__("bss_0099241C");
extern unsigned char bss_00992444[] __asm__("bss_00992444");
extern unsigned char bss_0099245C[] __asm__("bss_0099245C");
extern unsigned char bss_00992464[] __asm__("bss_00992464");
extern unsigned char bss_0099247C[] __asm__("bss_0099247C");
extern unsigned char bss_009924C4[] __asm__("bss_009924C4");
extern unsigned char bss_009924CC[] __asm__("bss_009924CC");
extern unsigned char bss_009924E4[] __asm__("bss_009924E4");
extern unsigned char bss_009924F4[] __asm__("bss_009924F4");
extern unsigned char bss_009924FC[] __asm__("bss_009924FC");
extern unsigned char bss_00992504[] __asm__("bss_00992504");
extern unsigned char bss_0099250C[] __asm__("bss_0099250C");
extern unsigned char bss_00992514[] __asm__("bss_00992514");
extern unsigned char bss_00992524[] __asm__("bss_00992524");
extern unsigned char bss_0099252C[] __asm__("bss_0099252C");
extern unsigned char bss_0099254C[] __asm__("bss_0099254C");
extern unsigned char bss_00992554[] __asm__("bss_00992554");
extern unsigned char bss_00992564[] __asm__("bss_00992564");
extern unsigned char bss_0099256C[] __asm__("bss_0099256C");
extern unsigned char bss_00992574[] __asm__("bss_00992574");
extern unsigned char bss_0099257C[] __asm__("bss_0099257C");
extern unsigned char bss_0099258C[] __asm__("bss_0099258C");
extern unsigned char bss_00992594[] __asm__("bss_00992594");
extern unsigned char bss_0099259C[] __asm__("bss_0099259C");
extern unsigned char bss_009925A4[] __asm__("bss_009925A4");
extern unsigned char bss_009925CC[] __asm__("bss_009925CC");
extern unsigned char bss_009925F4[] __asm__("bss_009925F4");
extern unsigned char bss_0099261C[] __asm__("bss_0099261C");
extern unsigned char bss_00992624[] __asm__("bss_00992624");
extern unsigned char bss_0099262C[] __asm__("bss_0099262C");
extern unsigned char bss_0099263C[] __asm__("bss_0099263C");
extern unsigned char bss_00992644[] __asm__("bss_00992644");
extern unsigned char bss_0099264C[] __asm__("bss_0099264C");
extern unsigned char bss_0099265C[] __asm__("bss_0099265C");
extern unsigned char bss_0099266C[] __asm__("bss_0099266C");
extern unsigned char bss_00992680[] __asm__("bss_00992680");
extern unsigned char bss_00992690[] __asm__("bss_00992690");
extern unsigned char bss_009926A0[] __asm__("bss_009926A0");
extern unsigned char bss_009926B0[] __asm__("bss_009926B0");
extern unsigned char bss_009926B8[] __asm__("bss_009926B8");
extern unsigned char bss_009926F4[] __asm__("bss_009926F4");
extern unsigned char bss_00992700[] __asm__("bss_00992700");
extern unsigned char bss_00992710[] __asm__("bss_00992710");
extern unsigned char bss_009933A4[] __asm__("bss_009933A4");
extern unsigned char bss_00993C44[] __asm__("bss_00993C44");
extern unsigned char bss_00993C60[] __asm__("bss_00993C60");
extern unsigned char bss_00993C68[] __asm__("bss_00993C68");
extern unsigned char bss_00993C78[] __asm__("bss_00993C78");
extern unsigned char bss_00993C90[] __asm__("bss_00993C90");
extern unsigned char bss_00993CA8[] __asm__("bss_00993CA8");
extern unsigned char bss_00993CC0[] __asm__("bss_00993CC0");
extern unsigned char bss_00993CD8[] __asm__("bss_00993CD8");
extern unsigned char bss_00993F08[] __asm__("bss_00993F08");
extern unsigned char bss_00993F1C[] __asm__("bss_00993F1C");
extern unsigned char bss_00993F20[] __asm__("bss_00993F20");
extern unsigned char bss_00993F24[] __asm__("bss_00993F24");
extern unsigned char bss_00993F28[] __asm__("bss_00993F28");
extern unsigned char bss_00993F34[] __asm__("bss_00993F34");
extern unsigned char bss_00993F38[] __asm__("bss_00993F38");
extern unsigned char bss_00993F3C[] __asm__("bss_00993F3C");
extern unsigned char bss_00993F40[] __asm__("bss_00993F40");
extern unsigned char bss_00993F44[] __asm__("bss_00993F44");
extern unsigned char bss_00993F48[] __asm__("bss_00993F48");
extern unsigned char bss_00993F4C[] __asm__("bss_00993F4C");
extern unsigned char bss_00993F50[] __asm__("bss_00993F50");
extern unsigned char bss_00993F54[] __asm__("bss_00993F54");
extern unsigned char bss_00993F58[] __asm__("bss_00993F58");
extern unsigned char bss_00993F5C[] __asm__("bss_00993F5C");
extern unsigned char bss_009B0898[] __asm__("bss_009B0898");
extern unsigned char bss_009B089C[] __asm__("bss_009B089C");
extern unsigned char bss_009B3640[] __asm__("bss_009B3640");
extern unsigned char bss_009B3644[] __asm__("bss_009B3644");
extern unsigned char bss_009B3648[] __asm__("bss_009B3648");
extern unsigned char bss_009B364C[] __asm__("bss_009B364C");
extern unsigned char bss_009B3650[] __asm__("bss_009B3650");
extern unsigned char bss_009B3654[] __asm__("bss_009B3654");
extern unsigned char bss_009B3658[] __asm__("bss_009B3658");
extern unsigned char bss_009B365C[] __asm__("bss_009B365C");
extern unsigned char bss_009B3660[] __asm__("bss_009B3660");
extern unsigned char bss_009B3664[] __asm__("bss_009B3664");
extern unsigned char bss_009B3668[] __asm__("bss_009B3668");
extern unsigned char bss_009B366C[] __asm__("bss_009B366C");
extern unsigned char bss_009C1AB4[] __asm__("bss_009C1AB4");
extern unsigned char bss_009C1AB8[] __asm__("bss_009C1AB8");
extern unsigned char bss_009C1ABC[] __asm__("bss_009C1ABC");
extern unsigned char bss_009C1AC0[] __asm__("bss_009C1AC0");
extern unsigned char bss_009C1AC4[] __asm__("bss_009C1AC4");
extern unsigned char bss_009C1AC8[] __asm__("bss_009C1AC8");
extern unsigned char bss_009C1ACC[] __asm__("bss_009C1ACC");
extern unsigned char bss_009C1AD0[] __asm__("bss_009C1AD0");
extern unsigned char bss_009C1AD4[] __asm__("bss_009C1AD4");
extern unsigned char bss_009C1AD8[] __asm__("bss_009C1AD8");
extern unsigned char bss_009C1ADC[] __asm__("bss_009C1ADC");
extern unsigned char bss_009C1AE0[] __asm__("bss_009C1AE0");
extern unsigned char bss_009C1AE4[] __asm__("bss_009C1AE4");
extern unsigned char bss_009C1AE8[] __asm__("bss_009C1AE8");
extern unsigned char bss_009C1AEC[] __asm__("bss_009C1AEC");
extern unsigned char bss_009C1AF0[] __asm__("bss_009C1AF0");
extern unsigned char bss_009C1AF4[] __asm__("bss_009C1AF4");
extern unsigned char bss_009C1AF8[] __asm__("bss_009C1AF8");
extern unsigned char bss_009C1AFC[] __asm__("bss_009C1AFC");
extern unsigned char bss_009C1B08[] __asm__("bss_009C1B08");
extern unsigned char bss_009C1B0C[] __asm__("bss_009C1B0C");
extern unsigned char bss_009C1B28[] __asm__("bss_009C1B28");
extern unsigned char bss_009C1B2C[] __asm__("bss_009C1B2C");
extern unsigned char bss_009C1B30[] __asm__("bss_009C1B30");
extern unsigned char bss_009C1B34[] __asm__("bss_009C1B34");
extern unsigned char bss_009C1B50[] __asm__("bss_009C1B50");
extern unsigned char bss_009C1B58[] __asm__("bss_009C1B58");
extern unsigned char bss_009C1B5C[] __asm__("bss_009C1B5C");
extern unsigned char bss_009C1B60[] __asm__("bss_009C1B60");
extern unsigned char bss_009C1B68[] __asm__("bss_009C1B68");
extern unsigned char bss_009C1BE8[] __asm__("bss_009C1BE8");
extern unsigned char bss_009C1BEC[] __asm__("bss_009C1BEC");
extern unsigned char bss_009C1BF1[] __asm__("bss_009C1BF1");
extern unsigned char bss_009C1BF2[] __asm__("bss_009C1BF2");
extern unsigned char bss_009C1BF3[] __asm__("bss_009C1BF3");
extern unsigned char bss_009C1C10[] __asm__("bss_009C1C10");
extern unsigned char bss_009C1C14[] __asm__("bss_009C1C14");
extern unsigned char bss_009C1C18[] __asm__("bss_009C1C18");
extern unsigned char bss_009C1C1C[] __asm__("bss_009C1C1C");
extern unsigned char bss_009C1C20[] __asm__("bss_009C1C20");
extern unsigned char bss_009C1C24[] __asm__("bss_009C1C24");
extern unsigned char bss_009C1C28[] __asm__("bss_009C1C28");
extern unsigned char bss_009C1C2C[] __asm__("bss_009C1C2C");
extern unsigned char bss_009C1C30[] __asm__("bss_009C1C30");
extern unsigned char bss_009C1C34[] __asm__("bss_009C1C34");
extern unsigned char bss_009C1C38[] __asm__("bss_009C1C38");
extern unsigned char bss_009C1C3C[] __asm__("bss_009C1C3C");
extern unsigned char bss_009C1C40[] __asm__("bss_009C1C40");
extern unsigned char bss_009C1FD8[] __asm__("bss_009C1FD8");
extern unsigned char bss_009C1FDC[] __asm__("bss_009C1FDC");
extern unsigned char bss_009C1FE0[] __asm__("bss_009C1FE0");
extern unsigned char bss_009C1FE4[] __asm__("bss_009C1FE4");
extern unsigned char bss_009C2000[] __asm__("bss_009C2000");
extern unsigned char bss_009C200C[] __asm__("bss_009C200C");
extern unsigned char bss_009C2010[] __asm__("bss_009C2010");
extern unsigned char bss_009C2011[] __asm__("bss_009C2011");
extern unsigned char bss_009C2012[] __asm__("bss_009C2012");
extern unsigned char bss_009C2014[] __asm__("bss_009C2014");
extern unsigned char bss_009C2018[] __asm__("bss_009C2018");
extern unsigned char bss_009C21D4[] __asm__("bss_009C21D4");
extern unsigned char bss_009C21D8[] __asm__("bss_009C21D8");
extern unsigned char bss_009C21DC[] __asm__("bss_009C21DC");
extern unsigned char bss_009C21E0[] __asm__("bss_009C21E0");
extern unsigned char bss_009C21E4[] __asm__("bss_009C21E4");
extern unsigned char bss_009C21E8[] __asm__("bss_009C21E8");
extern unsigned char bss_009C21EC[] __asm__("bss_009C21EC");
extern unsigned char bss_009C21F0[] __asm__("bss_009C21F0");
extern unsigned char bss_009C21F8[] __asm__("bss_009C21F8");
extern unsigned char bss_009C21FC[] __asm__("bss_009C21FC");
extern unsigned char bss_009C2248[] __asm__("bss_009C2248");
extern unsigned char bss_009C224C[] __asm__("bss_009C224C");
extern unsigned char bss_009C2251[] __asm__("bss_009C2251");
extern unsigned char bss_009C2254[] __asm__("bss_009C2254");
extern unsigned char bss_009C225C[] __asm__("bss_009C225C");
extern unsigned char bss_009C2268[] __asm__("bss_009C2268");
extern unsigned char bss_009C2284[] __asm__("bss_009C2284");
extern unsigned char bss_009C22C8[] __asm__("bss_009C22C8");
extern unsigned char bss_009C22CC[] __asm__("bss_009C22CC");
extern unsigned char bss_009C22D0[] __asm__("bss_009C22D0");
extern unsigned char bss_009C22D4[] __asm__("bss_009C22D4");
extern unsigned char bss_009C22D8[] __asm__("bss_009C22D8");
extern unsigned char bss_009C22DC[] __asm__("bss_009C22DC");
extern unsigned char bss_009C22E0[] __asm__("bss_009C22E0");
extern unsigned char bss_009C22E4[] __asm__("bss_009C22E4");
extern unsigned char bss_009C22E8[] __asm__("bss_009C22E8");
extern unsigned char bss_009C22F0[] __asm__("bss_009C22F0");
extern unsigned char bss_009C22F4[] __asm__("bss_009C22F4");
extern unsigned char bss_009C22F8[] __asm__("bss_009C22F8");
extern unsigned char bss_009C22FC[] __asm__("bss_009C22FC");
extern unsigned char bss_009C2300[] __asm__("bss_009C2300");
extern unsigned char bss_009C2304[] __asm__("bss_009C2304");
extern unsigned char bss_009C2308[] __asm__("bss_009C2308");
extern unsigned char bss_009C230C[] __asm__("bss_009C230C");
extern unsigned char bss_009C2314[] __asm__("bss_009C2314");
extern unsigned char bss_009C2318[] __asm__("bss_009C2318");
extern unsigned char bss_009C2319[] __asm__("bss_009C2319");
extern unsigned char bss_009C231A[] __asm__("bss_009C231A");
extern unsigned char bss_009C231C[] __asm__("bss_009C231C");
extern unsigned char bss_009C231E[] __asm__("bss_009C231E");
extern unsigned char bss_009C2320[] __asm__("bss_009C2320");
extern unsigned char bss_009C2324[] __asm__("bss_009C2324");
extern unsigned char bss_009C2524[] __asm__("bss_009C2524");
extern unsigned char bss_009C2528[] __asm__("bss_009C2528");
extern unsigned char bss_009C252C[] __asm__("bss_009C252C");
extern unsigned char bss_009C2530[] __asm__("bss_009C2530");
extern unsigned char bss_009C2534[] __asm__("bss_009C2534");
extern unsigned char bss_009C2538[] __asm__("bss_009C2538");
extern unsigned char bss_009C253C[] __asm__("bss_009C253C");
extern unsigned char bss_009C2540[] __asm__("bss_009C2540");
extern unsigned char bss_009C2544[] __asm__("bss_009C2544");
extern unsigned char bss_009C2968[] __asm__("bss_009C2968");
extern unsigned char bss_009C296C[] __asm__("bss_009C296C");
extern unsigned char bss_009C2970[] __asm__("bss_009C2970");
extern unsigned char bss_009C2978[] __asm__("bss_009C2978");
extern unsigned char bss_009C297C[] __asm__("bss_009C297C");
extern unsigned char bss_009C2984[] __asm__("bss_009C2984");
extern unsigned char bss_009C2988[] __asm__("bss_009C2988");
extern unsigned char bss_009C298C[] __asm__("bss_009C298C");
extern unsigned char bss_009C2990[] __asm__("bss_009C2990");
extern unsigned char bss_009C2994[] __asm__("bss_009C2994");
extern unsigned char bss_009C2998[] __asm__("bss_009C2998");
extern unsigned char bss_009C299C[] __asm__("bss_009C299C");
extern unsigned char bss_009C29A8[] __asm__("bss_009C29A8");
extern unsigned char bss_009C29AC[] __asm__("bss_009C29AC");
extern unsigned char bss_009C29B4[] __asm__("bss_009C29B4");
extern unsigned char bss_009C29B8[] __asm__("bss_009C29B8");
extern unsigned char bss_009C29BC[] __asm__("bss_009C29BC");
extern unsigned char bss_009C29C0[] __asm__("bss_009C29C0");
extern unsigned char bss_009C29C4[] __asm__("bss_009C29C4");
extern unsigned char bss_009C29C8[] __asm__("bss_009C29C8");
extern unsigned char bss_009C29CC[] __asm__("bss_009C29CC");
extern unsigned char bss_009C29D0[] __asm__("bss_009C29D0");
extern unsigned char bss_009C29D4[] __asm__("bss_009C29D4");
extern unsigned char bss_009C29D8[] __asm__("bss_009C29D8");
extern unsigned char bss_009C29DC[] __asm__("bss_009C29DC");
extern unsigned char bss_009C29DD[] __asm__("bss_009C29DD");
extern unsigned char bss_009C29DE[] __asm__("bss_009C29DE");
extern unsigned char bss_009C29E0[] __asm__("bss_009C29E0");
extern unsigned char bss_009C29E4[] __asm__("bss_009C29E4");
extern unsigned char bss_009C29E8[] __asm__("bss_009C29E8");
extern unsigned char bss_009C29EC[] __asm__("bss_009C29EC");
extern unsigned char bss_009C29F0[] __asm__("bss_009C29F0");
extern unsigned char bss_009C29F4[] __asm__("bss_009C29F4");
extern unsigned char bss_009C29F8[] __asm__("bss_009C29F8");
extern unsigned char bss_009C2A18[] __asm__("bss_009C2A18");
extern unsigned char bss_009C2A1C[] __asm__("bss_009C2A1C");
extern unsigned char bss_009C2BE0[] __asm__("bss_009C2BE0");
extern unsigned char bss_009C2BE4[] __asm__("bss_009C2BE4");
extern unsigned char bss_009C2BE8[] __asm__("bss_009C2BE8");
extern unsigned char bss_009C2BEC[] __asm__("bss_009C2BEC");
extern unsigned char bss_009C2BF0[] __asm__("bss_009C2BF0");
extern unsigned char bss_009C2BF4[] __asm__("bss_009C2BF4");
extern unsigned char bss_009C2BF8[] __asm__("bss_009C2BF8");
extern unsigned char bss_009C2BFC[] __asm__("bss_009C2BFC");
extern unsigned char bss_009C2C08[] __asm__("bss_009C2C08");
extern unsigned char bss_009C2C0C[] __asm__("bss_009C2C0C");
extern unsigned char bss_009C2C20[] __asm__("bss_009C2C20");
extern unsigned char bss_009C3128[] __asm__("bss_009C3128");
extern unsigned char bss_009C31A8[] __asm__("bss_009C31A8");
}  // namespace raw

// The original's address of each label: the label is the address.
namespace at {
inline constexpr unsigned bss_009C2974 = 0x009C2974u;
inline constexpr unsigned bss_009C2975 = 0x009C2975u;
inline constexpr unsigned bss_009C29B0 = 0x009C29B0u;
inline constexpr unsigned bss_009923DC = 0x009923DCu;
inline constexpr unsigned bss_009923EC = 0x009923ECu;
inline constexpr unsigned bss_009923F4 = 0x009923F4u;
inline constexpr unsigned bss_00992404 = 0x00992404u;
inline constexpr unsigned bss_0099240C = 0x0099240Cu;
inline constexpr unsigned bss_00992414 = 0x00992414u;
inline constexpr unsigned bss_00992424 = 0x00992424u;
inline constexpr unsigned bss_0099242C = 0x0099242Cu;
inline constexpr unsigned bss_00992434 = 0x00992434u;
inline constexpr unsigned bss_0099243C = 0x0099243Cu;
inline constexpr unsigned bss_0099244C = 0x0099244Cu;
inline constexpr unsigned bss_00992454 = 0x00992454u;
inline constexpr unsigned bss_0099246C = 0x0099246Cu;
inline constexpr unsigned bss_00992474 = 0x00992474u;
inline constexpr unsigned bss_00992484 = 0x00992484u;
inline constexpr unsigned bss_0099248C = 0x0099248Cu;
inline constexpr unsigned bss_00992494 = 0x00992494u;
inline constexpr unsigned bss_0099249C = 0x0099249Cu;
inline constexpr unsigned bss_009924A4 = 0x009924A4u;
inline constexpr unsigned bss_009924AC = 0x009924ACu;
inline constexpr unsigned bss_009924B4 = 0x009924B4u;
inline constexpr unsigned bss_009924BC = 0x009924BCu;
inline constexpr unsigned bss_009924D4 = 0x009924D4u;
inline constexpr unsigned bss_009924DC = 0x009924DCu;
inline constexpr unsigned bss_009924EC = 0x009924ECu;
inline constexpr unsigned bss_0099251C = 0x0099251Cu;
inline constexpr unsigned bss_00992534 = 0x00992534u;
inline constexpr unsigned bss_0099253C = 0x0099253Cu;
inline constexpr unsigned bss_00992544 = 0x00992544u;
inline constexpr unsigned bss_0099255C = 0x0099255Cu;
inline constexpr unsigned bss_00992584 = 0x00992584u;
inline constexpr unsigned bss_009925AC = 0x009925ACu;
inline constexpr unsigned bss_009925B4 = 0x009925B4u;
inline constexpr unsigned bss_009925BC = 0x009925BCu;
inline constexpr unsigned bss_009925C4 = 0x009925C4u;
inline constexpr unsigned bss_009925D4 = 0x009925D4u;
inline constexpr unsigned bss_009925DC = 0x009925DCu;
inline constexpr unsigned bss_009925E4 = 0x009925E4u;
inline constexpr unsigned bss_009925EC = 0x009925ECu;
inline constexpr unsigned bss_009925FC = 0x009925FCu;
inline constexpr unsigned bss_00992604 = 0x00992604u;
inline constexpr unsigned bss_0099260C = 0x0099260Cu;
inline constexpr unsigned bss_00992614 = 0x00992614u;
inline constexpr unsigned bss_00992634 = 0x00992634u;
inline constexpr unsigned bss_00992654 = 0x00992654u;
inline constexpr unsigned bss_00992664 = 0x00992664u;
inline constexpr unsigned bss_00992678 = 0x00992678u;
inline constexpr unsigned bss_00992688 = 0x00992688u;
inline constexpr unsigned bss_00992698 = 0x00992698u;
inline constexpr unsigned bss_009926A8 = 0x009926A8u;
inline constexpr unsigned bss_009926C0 = 0x009926C0u;
inline constexpr unsigned bss_009926CC = 0x009926CCu;
inline constexpr unsigned bss_009926D8 = 0x009926D8u;
inline constexpr unsigned bss_009926E0 = 0x009926E0u;
inline constexpr unsigned bss_00992708 = 0x00992708u;
inline constexpr unsigned bss_00993C58 = 0x00993C58u;
inline constexpr unsigned bss_00993C70 = 0x00993C70u;
inline constexpr unsigned bss_00993C80 = 0x00993C80u;
inline constexpr unsigned bss_00993C88 = 0x00993C88u;
inline constexpr unsigned bss_00993C98 = 0x00993C98u;
inline constexpr unsigned bss_00993CA0 = 0x00993CA0u;
inline constexpr unsigned bss_00993CB0 = 0x00993CB0u;
inline constexpr unsigned bss_00993CB8 = 0x00993CB8u;
inline constexpr unsigned bss_00992314 = 0x00992314u;
inline constexpr unsigned bss_0099231C = 0x0099231Cu;
inline constexpr unsigned bss_0099232C = 0x0099232Cu;
inline constexpr unsigned bss_00992334 = 0x00992334u;
inline constexpr unsigned bss_0099234C = 0x0099234Cu;
inline constexpr unsigned bss_00992354 = 0x00992354u;
inline constexpr unsigned bss_0099235C = 0x0099235Cu;
inline constexpr unsigned bss_0099236C = 0x0099236Cu;
inline constexpr unsigned bss_0099237C = 0x0099237Cu;
inline constexpr unsigned bss_00992384 = 0x00992384u;
inline constexpr unsigned bss_00992394 = 0x00992394u;
inline constexpr unsigned bss_009923A4 = 0x009923A4u;
inline constexpr unsigned bss_009923BC = 0x009923BCu;
inline constexpr unsigned bss_009923C4 = 0x009923C4u;
inline constexpr unsigned rdata_008948F8 = 0x008948F8u;
inline constexpr unsigned rdata_00894B5C = 0x00894B5Cu;
inline constexpr unsigned rdata_00894B60 = 0x00894B60u;
inline constexpr unsigned rdata_008954E0 = 0x008954E0u;
inline constexpr unsigned rdata_0089567C = 0x0089567Cu;
inline constexpr unsigned rdata_00895698 = 0x00895698u;
inline constexpr unsigned rdata_008956B4 = 0x008956B4u;
inline constexpr unsigned rdata_008956BC = 0x008956BCu;
inline constexpr unsigned rdata_008959E8 = 0x008959E8u;
inline constexpr unsigned rdata_00895BB0 = 0x00895BB0u;
inline constexpr unsigned rdata_00895DD8 = 0x00895DD8u;
inline constexpr unsigned rdata_00895DF0 = 0x00895DF0u;
inline constexpr unsigned rdata_00895EF0 = 0x00895EF0u;
inline constexpr unsigned rdata_00895F30 = 0x00895F30u;
inline constexpr unsigned rdata_00895F80 = 0x00895F80u;
inline constexpr unsigned rdata_00896364 = 0x00896364u;
inline constexpr unsigned rdata_00896384 = 0x00896384u;
inline constexpr unsigned rdata_00896408 = 0x00896408u;
inline constexpr unsigned rdata_00896418 = 0x00896418u;
inline constexpr unsigned rdata_0089643C = 0x0089643Cu;
inline constexpr unsigned rdata_00896440 = 0x00896440u;
inline constexpr unsigned rdata_00896444 = 0x00896444u;
inline constexpr unsigned rdata_0089644B = 0x0089644Bu;
inline constexpr unsigned rdata_00896454 = 0x00896454u;
inline constexpr unsigned rdata_00896470 = 0x00896470u;
inline constexpr unsigned rdata_00896480 = 0x00896480u;
inline constexpr unsigned rdata_00896484 = 0x00896484u;
inline constexpr unsigned rdata_008964A0 = 0x008964A0u;
inline constexpr unsigned rdata_008964A4 = 0x008964A4u;
inline constexpr unsigned rdata_008964A8 = 0x008964A8u;
inline constexpr unsigned rdata_008964BF = 0x008964BFu;
inline constexpr unsigned rdata_008964CC = 0x008964CCu;
inline constexpr unsigned rdata_008964D4 = 0x008964D4u;
inline constexpr unsigned rdata_008964EA = 0x008964EAu;
inline constexpr unsigned rdata_008964F8 = 0x008964F8u;
inline constexpr unsigned rdata_008964FC = 0x008964FCu;
inline constexpr unsigned rdata_00896500 = 0x00896500u;
inline constexpr unsigned rdata_00896517 = 0x00896517u;
inline constexpr unsigned rdata_00896524 = 0x00896524u;
inline constexpr unsigned rdata_00896548 = 0x00896548u;
inline constexpr unsigned rdata_0089654C = 0x0089654Cu;
inline constexpr unsigned rdata_0089655C = 0x0089655Cu;
inline constexpr unsigned rdata_00896564 = 0x00896564u;
inline constexpr unsigned rdata_00896710 = 0x00896710u;
inline constexpr unsigned rdata_00896720 = 0x00896720u;
inline constexpr unsigned rdata_00896730 = 0x00896730u;
inline constexpr unsigned rdata_00896740 = 0x00896740u;
inline constexpr unsigned rdata_00896750 = 0x00896750u;
inline constexpr unsigned rdata_00896760 = 0x00896760u;
inline constexpr unsigned rdata_00896770 = 0x00896770u;
inline constexpr unsigned rdata_0089677C = 0x0089677Cu;
inline constexpr unsigned rdata_00896790 = 0x00896790u;
inline constexpr unsigned rdata_008967A0 = 0x008967A0u;
inline constexpr unsigned rdata_008967AC = 0x008967ACu;
inline constexpr unsigned rdata_008967BC = 0x008967BCu;
inline constexpr unsigned rdata_008967CC = 0x008967CCu;
inline constexpr unsigned rdata_008967D4 = 0x008967D4u;
inline constexpr unsigned rdata_00896800 = 0x00896800u;
inline constexpr unsigned rdata_00896828 = 0x00896828u;
inline constexpr unsigned rdata_00896860 = 0x00896860u;
inline constexpr unsigned rdata_0089689C = 0x0089689Cu;
inline constexpr unsigned rdata_008968B4 = 0x008968B4u;
inline constexpr unsigned rdata_008968CC = 0x008968CCu;
inline constexpr unsigned rdata_008968E4 = 0x008968E4u;
inline constexpr unsigned rdata_008968F4 = 0x008968F4u;
inline constexpr unsigned rdata_00896908 = 0x00896908u;
inline constexpr unsigned rdata_00896918 = 0x00896918u;
inline constexpr unsigned rdata_0089692C = 0x0089692Cu;
inline constexpr unsigned rdata_00896940 = 0x00896940u;
inline constexpr unsigned rdata_0089695C = 0x0089695Cu;
inline constexpr unsigned rdata_00896974 = 0x00896974u;
inline constexpr unsigned rdata_0089698C = 0x0089698Cu;
inline constexpr unsigned rdata_008969A0 = 0x008969A0u;
inline constexpr unsigned rdata_008969D0 = 0x008969D0u;
inline constexpr unsigned rdata_008969D8 = 0x008969D8u;
inline constexpr unsigned rdata_008969E0 = 0x008969E0u;
inline constexpr unsigned rdata_008969E8 = 0x008969E8u;
inline constexpr unsigned rdata_008969F0 = 0x008969F0u;
inline constexpr unsigned rdata_00896A04 = 0x00896A04u;
inline constexpr unsigned rdata_00896A14 = 0x00896A14u;
inline constexpr unsigned rdata_00896A60 = 0x00896A60u;
inline constexpr unsigned rdata_00896AC0 = 0x00896AC0u;
inline constexpr unsigned rdata_00896AEC = 0x00896AECu;
inline constexpr unsigned rdata_00896AF0 = 0x00896AF0u;
inline constexpr unsigned rdata_00896B5C = 0x00896B5Cu;
inline constexpr unsigned rdata_00896BF0 = 0x00896BF0u;
inline constexpr unsigned rdata_00896C48 = 0x00896C48u;
inline constexpr unsigned rdata_00896C4C = 0x00896C4Cu;
inline constexpr unsigned rdata_00896C50 = 0x00896C50u;
inline constexpr unsigned rdata_00896C54 = 0x00896C54u;
inline constexpr unsigned rdata_00896C58 = 0x00896C58u;
inline constexpr unsigned rdata_00896C5C = 0x00896C5Cu;
inline constexpr unsigned rdata_00896C7C = 0x00896C7Cu;
inline constexpr unsigned rdata_00896C84 = 0x00896C84u;
inline constexpr unsigned rdata_00896CBC = 0x00896CBCu;
inline constexpr unsigned rdata_00896D2C = 0x00896D2Cu;
inline constexpr unsigned rdata_00896D64 = 0x00896D64u;
inline constexpr unsigned rdata_00896D6C = 0x00896D6Cu;
inline constexpr unsigned rdata_00896D70 = 0x00896D70u;
inline constexpr unsigned rdata_00896D74 = 0x00896D74u;
inline constexpr unsigned rdata_00896DB8 = 0x00896DB8u;
inline constexpr unsigned rdata_00896DEC = 0x00896DECu;
inline constexpr unsigned rdata_00896DFC = 0x00896DFCu;
inline constexpr unsigned rdata_00896E84 = 0x00896E84u;
inline constexpr unsigned rdata_00896E94 = 0x00896E94u;
inline constexpr unsigned rdata_00896EA0 = 0x00896EA0u;
inline constexpr unsigned rdata_00896F74 = 0x00896F74u;
inline constexpr unsigned rdata_00896F80 = 0x00896F80u;
inline constexpr unsigned rdata_00896F9C = 0x00896F9Cu;
inline constexpr unsigned rdata_00896FA8 = 0x00896FA8u;
inline constexpr unsigned rdata_008970A8 = 0x008970A8u;
inline constexpr unsigned rdata_008970AC = 0x008970ACu;
inline constexpr unsigned rdata_008970C4 = 0x008970C4u;
inline constexpr unsigned rdata_008970C8 = 0x008970C8u;
inline constexpr unsigned rdata_008970D8 = 0x008970D8u;
inline constexpr unsigned rdata_008970E0 = 0x008970E0u;
inline constexpr unsigned rdata_008970E8 = 0x008970E8u;
inline constexpr unsigned rdata_008970F8 = 0x008970F8u;
inline constexpr unsigned rdata_00897140 = 0x00897140u;
inline constexpr unsigned rdata_00897248 = 0x00897248u;
inline constexpr unsigned rdata_00897260 = 0x00897260u;
inline constexpr unsigned rdata_00897274 = 0x00897274u;
inline constexpr unsigned rdata_00897298 = 0x00897298u;
inline constexpr unsigned rdata_008972AC = 0x008972ACu;
inline constexpr unsigned rdata_008972C4 = 0x008972C4u;
inline constexpr unsigned rdata_008972D8 = 0x008972D8u;
inline constexpr unsigned rdata_008972E4 = 0x008972E4u;
inline constexpr unsigned rdata_008972F4 = 0x008972F4u;
inline constexpr unsigned rdata_00897304 = 0x00897304u;
inline constexpr unsigned rdata_0089733C = 0x0089733Cu;
inline constexpr unsigned rdata_008973C8 = 0x008973C8u;
inline constexpr unsigned rdata_00897438 = 0x00897438u;
inline constexpr unsigned rdata_00897474 = 0x00897474u;
inline constexpr unsigned rdata_00897480 = 0x00897480u;
inline constexpr unsigned rdata_00897494 = 0x00897494u;
inline constexpr unsigned rdata_008974AC = 0x008974ACu;
inline constexpr unsigned rdata_008974E4 = 0x008974E4u;
inline constexpr unsigned rdata_008974F8 = 0x008974F8u;
inline constexpr unsigned rdata_00897540 = 0x00897540u;
inline constexpr unsigned rdata_00897588 = 0x00897588u;
inline constexpr unsigned rdata_0089765C = 0x0089765Cu;
inline constexpr unsigned rdata_00897670 = 0x00897670u;
inline constexpr unsigned rdata_00897708 = 0x00897708u;
inline constexpr unsigned rdata_00897718 = 0x00897718u;
inline constexpr unsigned rdata_00897740 = 0x00897740u;
inline constexpr unsigned rdata_008978FC = 0x008978FCu;
inline constexpr unsigned rdata_00897908 = 0x00897908u;
inline constexpr unsigned rdata_00897918 = 0x00897918u;
inline constexpr unsigned rdata_00897928 = 0x00897928u;
inline constexpr unsigned rdata_0089793C = 0x0089793Cu;
inline constexpr unsigned rdata_0089794C = 0x0089794Cu;
inline constexpr unsigned rdata_00897964 = 0x00897964u;
inline constexpr unsigned rdata_00897980 = 0x00897980u;
inline constexpr unsigned rdata_00897A54 = 0x00897A54u;
inline constexpr unsigned rdata_00897A64 = 0x00897A64u;
inline constexpr unsigned rdata_00897A74 = 0x00897A74u;
inline constexpr unsigned rdata_00897A80 = 0x00897A80u;
inline constexpr unsigned rdata_00897AA0 = 0x00897AA0u;
inline constexpr unsigned rdata_00897AC0 = 0x00897AC0u;
inline constexpr unsigned rdata_00897AE0 = 0x00897AE0u;
inline constexpr unsigned rdata_00897AFC = 0x00897AFCu;
inline constexpr unsigned rdata_00897B0C = 0x00897B0Cu;
inline constexpr unsigned rdata_00897B24 = 0x00897B24u;
inline constexpr unsigned rdata_00897B34 = 0x00897B34u;
inline constexpr unsigned rdata_00897B48 = 0x00897B48u;
inline constexpr unsigned rdata_00897B54 = 0x00897B54u;
inline constexpr unsigned rdata_00897B68 = 0x00897B68u;
inline constexpr unsigned rdata_00897B78 = 0x00897B78u;
inline constexpr unsigned rdata_00897B8C = 0x00897B8Cu;
inline constexpr unsigned rdata_00897B98 = 0x00897B98u;
inline constexpr unsigned rdata_00897BA4 = 0x00897BA4u;
inline constexpr unsigned rdata_00897BAC = 0x00897BACu;
inline constexpr unsigned rdata_00897BB8 = 0x00897BB8u;
inline constexpr unsigned rdata_00897BC4 = 0x00897BC4u;
inline constexpr unsigned rdata_00897BD4 = 0x00897BD4u;
inline constexpr unsigned rdata_00897BE4 = 0x00897BE4u;
inline constexpr unsigned rdata_00897BF4 = 0x00897BF4u;
inline constexpr unsigned rdata_00897BFC = 0x00897BFCu;
inline constexpr unsigned rdata_00897C0C = 0x00897C0Cu;
inline constexpr unsigned rdata_00897C1C = 0x00897C1Cu;
inline constexpr unsigned rdata_00897C28 = 0x00897C28u;
inline constexpr unsigned rdata_00897C34 = 0x00897C34u;
inline constexpr unsigned rdata_00897C40 = 0x00897C40u;
inline constexpr unsigned rdata_00897C58 = 0x00897C58u;
inline constexpr unsigned rdata_00897C6C = 0x00897C6Cu;
inline constexpr unsigned rdata_00897C80 = 0x00897C80u;
inline constexpr unsigned rdata_00897C8C = 0x00897C8Cu;
inline constexpr unsigned rdata_00897C98 = 0x00897C98u;
inline constexpr unsigned rdata_00897CA8 = 0x00897CA8u;
inline constexpr unsigned rdata_00897CB0 = 0x00897CB0u;
inline constexpr unsigned rdata_00897CBC = 0x00897CBCu;
inline constexpr unsigned rdata_00897CC8 = 0x00897CC8u;
inline constexpr unsigned rdata_00897CDC = 0x00897CDCu;
inline constexpr unsigned rdata_00897CEC = 0x00897CECu;
inline constexpr unsigned rdata_00897CFC = 0x00897CFCu;
inline constexpr unsigned rdata_00897D08 = 0x00897D08u;
inline constexpr unsigned rdata_00897D14 = 0x00897D14u;
inline constexpr unsigned rdata_00897D20 = 0x00897D20u;
inline constexpr unsigned rdata_00897D30 = 0x00897D30u;
inline constexpr unsigned rdata_00897D40 = 0x00897D40u;
inline constexpr unsigned rdata_00897D4C = 0x00897D4Cu;
inline constexpr unsigned rdata_00897D7C = 0x00897D7Cu;
inline constexpr unsigned rdata_00897D90 = 0x00897D90u;
inline constexpr unsigned rdata_00897D98 = 0x00897D98u;
inline constexpr unsigned rdata_00897D9C = 0x00897D9Cu;
inline constexpr unsigned rdata_00897DB4 = 0x00897DB4u;
inline constexpr unsigned rdata_00897DB8 = 0x00897DB8u;
inline constexpr unsigned rdata_00897DC4 = 0x00897DC4u;
inline constexpr unsigned rdata_00897DCC = 0x00897DCCu;
inline constexpr unsigned rdata_00897DD4 = 0x00897DD4u;
inline constexpr unsigned rdata_00897DE0 = 0x00897DE0u;
inline constexpr unsigned rdata_00897DEC = 0x00897DECu;
inline constexpr unsigned rdata_00897DFC = 0x00897DFCu;
inline constexpr unsigned rdata_00897E10 = 0x00897E10u;
inline constexpr unsigned rdata_00897E14 = 0x00897E14u;
inline constexpr unsigned rdata_00897E1C = 0x00897E1Cu;
inline constexpr unsigned rdata_00897F2C = 0x00897F2Cu;
inline constexpr unsigned rdata_00897F34 = 0x00897F34u;
inline constexpr unsigned rdata_00897F4C = 0x00897F4Cu;
inline constexpr unsigned rdata_00897F60 = 0x00897F60u;
inline constexpr unsigned rdata_00897F70 = 0x00897F70u;
inline constexpr unsigned rdata_00897F84 = 0x00897F84u;
inline constexpr unsigned rdata_00897F9C = 0x00897F9Cu;
inline constexpr unsigned rdata_00897FB0 = 0x00897FB0u;
inline constexpr unsigned rdata_00897FC4 = 0x00897FC4u;
inline constexpr unsigned rdata_00897FD8 = 0x00897FD8u;
inline constexpr unsigned rdata_00897FEC = 0x00897FECu;
inline constexpr unsigned rdata_00897FFC = 0x00897FFCu;
inline constexpr unsigned rdata_00898010 = 0x00898010u;
inline constexpr unsigned rdata_00898020 = 0x00898020u;
inline constexpr unsigned rdata_0089802C = 0x0089802Cu;
inline constexpr unsigned rdata_0089803C = 0x0089803Cu;
inline constexpr unsigned rdata_00898054 = 0x00898054u;
inline constexpr unsigned rdata_00898068 = 0x00898068u;
inline constexpr unsigned rdata_00898078 = 0x00898078u;
inline constexpr unsigned rdata_00898084 = 0x00898084u;
inline constexpr unsigned rdata_00898094 = 0x00898094u;
inline constexpr unsigned rdata_008980A0 = 0x008980A0u;
inline constexpr unsigned rdata_008980B0 = 0x008980B0u;
inline constexpr unsigned rdata_008980C0 = 0x008980C0u;
inline constexpr unsigned rdata_008980D4 = 0x008980D4u;
inline constexpr unsigned rdata_008980E8 = 0x008980E8u;
inline constexpr unsigned rdata_008980FC = 0x008980FCu;
inline constexpr unsigned rdata_00898110 = 0x00898110u;
inline constexpr unsigned rdata_00898124 = 0x00898124u;
inline constexpr unsigned rdata_0089813C = 0x0089813Cu;
inline constexpr unsigned rdata_0089814C = 0x0089814Cu;
inline constexpr unsigned rdata_0089815C = 0x0089815Cu;
inline constexpr unsigned rdata_00898174 = 0x00898174u;
inline constexpr unsigned rdata_00898184 = 0x00898184u;
inline constexpr unsigned rdata_00898194 = 0x00898194u;
inline constexpr unsigned rdata_008981A8 = 0x008981A8u;
inline constexpr unsigned rdata_008981B8 = 0x008981B8u;
inline constexpr unsigned rdata_008981CC = 0x008981CCu;
inline constexpr unsigned rdata_008981D8 = 0x008981D8u;
inline constexpr unsigned rdata_008981E8 = 0x008981E8u;
inline constexpr unsigned rdata_008981FC = 0x008981FCu;
inline constexpr unsigned rdata_00898210 = 0x00898210u;
inline constexpr unsigned rdata_00898228 = 0x00898228u;
inline constexpr unsigned rdata_0089823C = 0x0089823Cu;
inline constexpr unsigned rdata_00898250 = 0x00898250u;
inline constexpr unsigned rdata_00898268 = 0x00898268u;
inline constexpr unsigned rdata_00898280 = 0x00898280u;
inline constexpr unsigned rdata_00898290 = 0x00898290u;
inline constexpr unsigned rdata_008982A4 = 0x008982A4u;
inline constexpr unsigned rdata_008982B8 = 0x008982B8u;
inline constexpr unsigned rdata_008982D0 = 0x008982D0u;
inline constexpr unsigned rdata_008982E8 = 0x008982E8u;
inline constexpr unsigned rdata_008982FC = 0x008982FCu;
inline constexpr unsigned rdata_00898310 = 0x00898310u;
inline constexpr unsigned rdata_00898320 = 0x00898320u;
inline constexpr unsigned rdata_00898330 = 0x00898330u;
inline constexpr unsigned rdata_0089833C = 0x0089833Cu;
inline constexpr unsigned rdata_00898350 = 0x00898350u;
inline constexpr unsigned rdata_00898364 = 0x00898364u;
inline constexpr unsigned rdata_00898378 = 0x00898378u;
inline constexpr unsigned rdata_00898388 = 0x00898388u;
inline constexpr unsigned rdata_00898398 = 0x00898398u;
inline constexpr unsigned rdata_008983A4 = 0x008983A4u;
inline constexpr unsigned rdata_008983B8 = 0x008983B8u;
inline constexpr unsigned rdata_008983CC = 0x008983CCu;
inline constexpr unsigned rdata_008983E8 = 0x008983E8u;
inline constexpr unsigned rdata_00898420 = 0x00898420u;
inline constexpr unsigned rdata_00898468 = 0x00898468u;
inline constexpr unsigned rdata_008984B0 = 0x008984B0u;
inline constexpr unsigned rdata_008984F8 = 0x008984F8u;
inline constexpr unsigned rdata_00898540 = 0x00898540u;
inline constexpr unsigned rdata_00898588 = 0x00898588u;
inline constexpr unsigned rdata_008985D0 = 0x008985D0u;
inline constexpr unsigned rdata_00898770 = 0x00898770u;
inline constexpr unsigned rdata_00898780 = 0x00898780u;
inline constexpr unsigned rdata_00898784 = 0x00898784u;
inline constexpr unsigned rdata_00898788 = 0x00898788u;
inline constexpr unsigned rdata_008987A4 = 0x008987A4u;
inline constexpr unsigned rdata_008987C8 = 0x008987C8u;
inline constexpr unsigned rdata_00898810 = 0x00898810u;
inline constexpr unsigned rdata_00898854 = 0x00898854u;
inline constexpr unsigned rdata_00898894 = 0x00898894u;
inline constexpr unsigned rdata_008988A4 = 0x008988A4u;
inline constexpr unsigned rdata_00898B08 = 0x00898B08u;
inline constexpr unsigned rdata_00898B50 = 0x00898B50u;
inline constexpr unsigned rdata_00898B98 = 0x00898B98u;
inline constexpr unsigned rdata_00898BA8 = 0x00898BA8u;
inline constexpr unsigned rdata_00898BBC = 0x00898BBCu;
inline constexpr unsigned rdata_00898D90 = 0x00898D90u;
inline constexpr unsigned rdata_00898DA4 = 0x00898DA4u;
inline constexpr unsigned rdata_00898DB8 = 0x00898DB8u;
inline constexpr unsigned rdata_00898DD4 = 0x00898DD4u;
inline constexpr unsigned rdata_00898DF0 = 0x00898DF0u;
inline constexpr unsigned rdata_00898E0C = 0x00898E0Cu;
inline constexpr unsigned rdata_00898E28 = 0x00898E28u;
inline constexpr unsigned rdata_00898E44 = 0x00898E44u;
inline constexpr unsigned rdata_00898E60 = 0x00898E60u;
inline constexpr unsigned rdata_00898E7C = 0x00898E7Cu;
inline constexpr unsigned rdata_00898E98 = 0x00898E98u;
inline constexpr unsigned rdata_00898EB4 = 0x00898EB4u;
inline constexpr unsigned rdata_00898ED0 = 0x00898ED0u;
inline constexpr unsigned rdata_00898EE8 = 0x00898EE8u;
inline constexpr unsigned rdata_00898F04 = 0x00898F04u;
inline constexpr unsigned rdata_00898F20 = 0x00898F20u;
inline constexpr unsigned rdata_00898F40 = 0x00898F40u;
inline constexpr unsigned rdata_00898F5C = 0x00898F5Cu;
inline constexpr unsigned rdata_00898F78 = 0x00898F78u;
inline constexpr unsigned rdata_00898F90 = 0x00898F90u;
inline constexpr unsigned rdata_00898FAC = 0x00898FACu;
inline constexpr unsigned rdata_00898FCC = 0x00898FCCu;
inline constexpr unsigned rdata_00898FF0 = 0x00898FF0u;
inline constexpr unsigned rdata_00899010 = 0x00899010u;
inline constexpr unsigned rdata_00899034 = 0x00899034u;
inline constexpr unsigned rdata_00899048 = 0x00899048u;
inline constexpr unsigned rdata_00899080 = 0x00899080u;
inline constexpr unsigned rdata_00899084 = 0x00899084u;
inline constexpr unsigned rdata_00899088 = 0x00899088u;
inline constexpr unsigned rdata_00899090 = 0x00899090u;
inline constexpr unsigned rdata_008990E0 = 0x008990E0u;
inline constexpr unsigned rdata_008990EC = 0x008990ECu;
inline constexpr unsigned rdata_00899118 = 0x00899118u;
inline constexpr unsigned rdata_00899128 = 0x00899128u;
inline constexpr unsigned rdata_0089913C = 0x0089913Cu;
inline constexpr unsigned rdata_00899150 = 0x00899150u;
inline constexpr unsigned rdata_0089916C = 0x0089916Cu;
inline constexpr unsigned rdata_00899188 = 0x00899188u;
inline constexpr unsigned rdata_008991A0 = 0x008991A0u;
inline constexpr unsigned rdata_008991A4 = 0x008991A4u;
inline constexpr unsigned rdata_008991AC = 0x008991ACu;
inline constexpr unsigned rdata_008991BC = 0x008991BCu;
inline constexpr unsigned rdata_008991C0 = 0x008991C0u;
inline constexpr unsigned rdata_008991CC = 0x008991CCu;
inline constexpr unsigned rdata_008991E4 = 0x008991E4u;
inline constexpr unsigned rdata_008995C8 = 0x008995C8u;
inline constexpr unsigned rdata_00899610 = 0x00899610u;
inline constexpr unsigned rdata_00899B20 = 0x00899B20u;
inline constexpr unsigned rdata_00899B68 = 0x00899B68u;
inline constexpr unsigned rdata_00899B80 = 0x00899B80u;
inline constexpr unsigned rdata_00899BD8 = 0x00899BD8u;
inline constexpr unsigned rdata_00899BE4 = 0x00899BE4u;
inline constexpr unsigned rdata_00899BF0 = 0x00899BF0u;
inline constexpr unsigned rdata_00899BFC = 0x00899BFCu;
inline constexpr unsigned rdata_00899C04 = 0x00899C04u;
inline constexpr unsigned rdata_00899C0C = 0x00899C0Cu;
inline constexpr unsigned rdata_008A0BA4 = 0x008A0BA4u;
inline constexpr unsigned rdata_008A67BC = 0x008A67BCu;
inline constexpr unsigned rdata_008B0EB8 = 0x008B0EB8u;
inline constexpr unsigned rdata_008B0ED4 = 0x008B0ED4u;
inline constexpr unsigned rdata_008B0EF0 = 0x008B0EF0u;
inline constexpr unsigned rdata_008B0F08 = 0x008B0F08u;
inline constexpr unsigned rdata_008B0F20 = 0x008B0F20u;
inline constexpr unsigned rdata_008B0F38 = 0x008B0F38u;
inline constexpr unsigned rdata_008B0F50 = 0x008B0F50u;
inline constexpr unsigned rdata_008B0F64 = 0x008B0F64u;
inline constexpr unsigned rdata_008B0F80 = 0x008B0F80u;
inline constexpr unsigned rdata_008B0F98 = 0x008B0F98u;
inline constexpr unsigned rdata_008B0FB0 = 0x008B0FB0u;
inline constexpr unsigned rdata_008B0FC4 = 0x008B0FC4u;
inline constexpr unsigned rdata_008B0FDC = 0x008B0FDCu;
inline constexpr unsigned rdata_008B0FF4 = 0x008B0FF4u;
inline constexpr unsigned rdata_008B1010 = 0x008B1010u;
inline constexpr unsigned rdata_008B1024 = 0x008B1024u;
inline constexpr unsigned rdata_008B1040 = 0x008B1040u;
inline constexpr unsigned rdata_008B1060 = 0x008B1060u;
inline constexpr unsigned rdata_008B109C = 0x008B109Cu;
inline constexpr unsigned rdata_008B10D0 = 0x008B10D0u;
inline constexpr unsigned rdata_008B10DC = 0x008B10DCu;
inline constexpr unsigned rdata_008B11D8 = 0x008B11D8u;
inline constexpr unsigned rdata_008B13A4 = 0x008B13A4u;
inline constexpr unsigned rdata_008B1480 = 0x008B1480u;
inline constexpr unsigned rdata_008B149C = 0x008B149Cu;
inline constexpr unsigned rdata_008B14F0 = 0x008B14F0u;
inline constexpr unsigned rdata_008B1514 = 0x008B1514u;
inline constexpr unsigned rdata_008B1534 = 0x008B1534u;
inline constexpr unsigned rdata_008B15F8 = 0x008B15F8u;
inline constexpr unsigned rdata_008B1618 = 0x008B1618u;
inline constexpr unsigned rdata_008B1634 = 0x008B1634u;
inline constexpr unsigned rdata_008B1670 = 0x008B1670u;
inline constexpr unsigned rdata_008B1810 = 0x008B1810u;
inline constexpr unsigned rdata_008B1830 = 0x008B1830u;
inline constexpr unsigned rdata_008B1850 = 0x008B1850u;
inline constexpr unsigned rdata_008B186C = 0x008B186Cu;
inline constexpr unsigned rdata_008B1888 = 0x008B1888u;
inline constexpr unsigned rdata_008B18A4 = 0x008B18A4u;
inline constexpr unsigned rdata_008B18C0 = 0x008B18C0u;
inline constexpr unsigned rdata_008B1934 = 0x008B1934u;
inline constexpr unsigned rdata_008B1974 = 0x008B1974u;
inline constexpr unsigned rdata_008B1994 = 0x008B1994u;
inline constexpr unsigned rdata_008B19B0 = 0x008B19B0u;
inline constexpr unsigned rdata_008B19D0 = 0x008B19D0u;
inline constexpr unsigned rdata_008B19EC = 0x008B19ECu;
inline constexpr unsigned rdata_008B1A08 = 0x008B1A08u;
inline constexpr unsigned rdata_008B1A4C = 0x008B1A4Cu;
inline constexpr unsigned rdata_008B1A60 = 0x008B1A60u;
inline constexpr unsigned rdata_008B1A78 = 0x008B1A78u;
inline constexpr unsigned rdata_008B1AA4 = 0x008B1AA4u;
inline constexpr unsigned rdata_008B1AD0 = 0x008B1AD0u;
inline constexpr unsigned rdata_008B1AE4 = 0x008B1AE4u;
inline constexpr unsigned rdata_008B1B00 = 0x008B1B00u;
inline constexpr unsigned rdata_008B1B18 = 0x008B1B18u;
inline constexpr unsigned rdata_008B1B54 = 0x008B1B54u;
inline constexpr unsigned rdata_008B1B6C = 0x008B1B6Cu;
inline constexpr unsigned rdata_008B1B94 = 0x008B1B94u;
inline constexpr unsigned rdata_008B1BE0 = 0x008B1BE0u;
inline constexpr unsigned rdata_008B1C0C = 0x008B1C0Cu;
inline constexpr unsigned rdata_008B1C4C = 0x008B1C4Cu;
inline constexpr unsigned rdata_008B1C60 = 0x008B1C60u;
inline constexpr unsigned rdata_008B1C74 = 0x008B1C74u;
inline constexpr unsigned rdata_008B1CCC = 0x008B1CCCu;
inline constexpr unsigned rdata_008B1CE4 = 0x008B1CE4u;
inline constexpr unsigned rdata_008B1CFC = 0x008B1CFCu;
inline constexpr unsigned rdata_008B1D6C = 0x008B1D6Cu;
inline constexpr unsigned rdata_008B1D84 = 0x008B1D84u;
inline constexpr unsigned rdata_008B21A8 = 0x008B21A8u;
inline constexpr unsigned rdata_008B21E4 = 0x008B21E4u;
inline constexpr unsigned rdata_008B21EC = 0x008B21ECu;
inline constexpr unsigned rdata_008B2498 = 0x008B2498u;
inline constexpr unsigned rdata_008B24A8 = 0x008B24A8u;
inline constexpr unsigned rdata_008B2558 = 0x008B2558u;
inline constexpr unsigned rdata_008B2578 = 0x008B2578u;
inline constexpr unsigned rdata_008B2594 = 0x008B2594u;
inline constexpr unsigned rdata_008B2598 = 0x008B2598u;
inline constexpr unsigned rdata_008B25D8 = 0x008B25D8u;
inline constexpr unsigned rdata_008B25F4 = 0x008B25F4u;
inline constexpr unsigned rdata_008B260C = 0x008B260Cu;
inline constexpr unsigned rdata_008B2628 = 0x008B2628u;
inline constexpr unsigned rdata_008B26A0 = 0x008B26A0u;
inline constexpr unsigned rdata_008B26B4 = 0x008B26B4u;
inline constexpr unsigned rdata_008B2730 = 0x008B2730u;
inline constexpr unsigned rdata_008B2748 = 0x008B2748u;
inline constexpr unsigned rdata_008B56AC = 0x008B56ACu;
inline constexpr unsigned rdata_008B56C4 = 0x008B56C4u;
inline constexpr unsigned rdata_008B56DC = 0x008B56DCu;
inline constexpr unsigned rdata_008B56F0 = 0x008B56F0u;
inline constexpr unsigned rdata_008B5704 = 0x008B5704u;
inline constexpr unsigned rdata_008B5718 = 0x008B5718u;
inline constexpr unsigned rdata_008B572C = 0x008B572Cu;
inline constexpr unsigned rdata_008B5740 = 0x008B5740u;
inline constexpr unsigned rdata_008B5754 = 0x008B5754u;
inline constexpr unsigned rdata_008B5768 = 0x008B5768u;
inline constexpr unsigned rdata_008B577C = 0x008B577Cu;
inline constexpr unsigned rdata_008B5790 = 0x008B5790u;
inline constexpr unsigned rdata_008C5B88 = 0x008C5B88u;
inline constexpr unsigned rdata_008C5B9C = 0x008C5B9Cu;
inline constexpr unsigned rdata_008C5BAC = 0x008C5BACu;
inline constexpr unsigned rdata_008C5BC0 = 0x008C5BC0u;
inline constexpr unsigned rdata_008C5BC8 = 0x008C5BC8u;
inline constexpr unsigned rdata_008C5BD8 = 0x008C5BD8u;
inline constexpr unsigned rdata_008C5BE0 = 0x008C5BE0u;
inline constexpr unsigned rdata_008C5C18 = 0x008C5C18u;
inline constexpr unsigned rdata_008C5C1C = 0x008C5C1Cu;
inline constexpr unsigned rdata_008C5C3C = 0x008C5C3Cu;
inline constexpr unsigned rdata_008C5C54 = 0x008C5C54u;
inline constexpr unsigned rdata_008C5C74 = 0x008C5C74u;
inline constexpr unsigned rdata_008C5C94 = 0x008C5C94u;
inline constexpr unsigned rdata_008C5DB4 = 0x008C5DB4u;
inline constexpr unsigned rdata_008C5DB8 = 0x008C5DB8u;
inline constexpr unsigned rdata_008C5DE0 = 0x008C5DE0u;
inline constexpr unsigned rdata_008C5DE8 = 0x008C5DE8u;
inline constexpr unsigned rdata_008C5E98 = 0x008C5E98u;
inline constexpr unsigned rdata_008C5F30 = 0x008C5F30u;
inline constexpr unsigned rdata_008C5FC8 = 0x008C5FC8u;
inline constexpr unsigned rdata_008C5FD0 = 0x008C5FD0u;
inline constexpr unsigned rdata_008C5FD8 = 0x008C5FD8u;
inline constexpr unsigned rdata_008C60A8 = 0x008C60A8u;
inline constexpr unsigned rdata_008C60B0 = 0x008C60B0u;
inline constexpr unsigned rdata_008C613C = 0x008C613Cu;
inline constexpr unsigned rdata_008C6174 = 0x008C6174u;
inline constexpr unsigned rdata_008C6180 = 0x008C6180u;
inline constexpr unsigned rdata_008C61B4 = 0x008C61B4u;
inline constexpr unsigned rdata_008C61DC = 0x008C61DCu;
inline constexpr unsigned rdata_008C69D0 = 0x008C69D0u;
inline constexpr unsigned rdata_008C69DC = 0x008C69DCu;
inline constexpr unsigned rdata_008C69E8 = 0x008C69E8u;
inline constexpr unsigned rdata_008C69F4 = 0x008C69F4u;
inline constexpr unsigned rdata_008C6A00 = 0x008C6A00u;
inline constexpr unsigned rdata_008C6A0C = 0x008C6A0Cu;
inline constexpr unsigned rdata_008C6A18 = 0x008C6A18u;
inline constexpr unsigned rdata_008C6A24 = 0x008C6A24u;
inline constexpr unsigned rdata_008C6B64 = 0x008C6B64u;
inline constexpr unsigned rdata_008C8224 = 0x008C8224u;
inline constexpr unsigned rdata_008C822C = 0x008C822Cu;
inline constexpr unsigned rdata_008C8234 = 0x008C8234u;
inline constexpr unsigned rdata_008C8360 = 0x008C8360u;
inline constexpr unsigned rdata_008C8440 = 0x008C8440u;
inline constexpr unsigned rdata_008C8458 = 0x008C8458u;
inline constexpr unsigned data_008EE4E0 = 0x008EE4E0u;
inline constexpr unsigned data_008EE558 = 0x008EE558u;
inline constexpr unsigned data_008EE560 = 0x008EE560u;
inline constexpr unsigned data_008EE564 = 0x008EE564u;
inline constexpr unsigned data_008EE568 = 0x008EE568u;
inline constexpr unsigned data_008EE570 = 0x008EE570u;
inline constexpr unsigned data_008EE5B8 = 0x008EE5B8u;
inline constexpr unsigned data_008EE5BC = 0x008EE5BCu;
inline constexpr unsigned data_008EE648 = 0x008EE648u;
inline constexpr unsigned data_008EE64C = 0x008EE64Cu;
inline constexpr unsigned data_008EE650 = 0x008EE650u;
inline constexpr unsigned data_008EE66C = 0x008EE66Cu;
inline constexpr unsigned data_008EE698 = 0x008EE698u;
inline constexpr unsigned data_008EE6C0 = 0x008EE6C0u;
inline constexpr unsigned data_008EE6C4 = 0x008EE6C4u;
inline constexpr unsigned data_008EE6C8 = 0x008EE6C8u;
inline constexpr unsigned data_008EE6E8 = 0x008EE6E8u;
inline constexpr unsigned data_008EE704 = 0x008EE704u;
inline constexpr unsigned data_008EE714 = 0x008EE714u;
inline constexpr unsigned data_008EE724 = 0x008EE724u;
inline constexpr unsigned data_008EE744 = 0x008EE744u;
inline constexpr unsigned data_008EE754 = 0x008EE754u;
inline constexpr unsigned data_008EE764 = 0x008EE764u;
inline constexpr unsigned data_008EE768 = 0x008EE768u;
inline constexpr unsigned data_008EE76C = 0x008EE76Cu;
inline constexpr unsigned data_008EE780 = 0x008EE780u;
inline constexpr unsigned data_008EE7A0 = 0x008EE7A0u;
inline constexpr unsigned data_008EE7B0 = 0x008EE7B0u;
inline constexpr unsigned data_008EE7C0 = 0x008EE7C0u;
inline constexpr unsigned data_008EE7D8 = 0x008EE7D8u;
inline constexpr unsigned data_008EEA88 = 0x008EEA88u;
inline constexpr unsigned data_008EEA98 = 0x008EEA98u;
inline constexpr unsigned data_008EEB04 = 0x008EEB04u;
inline constexpr unsigned data_008EF9B8 = 0x008EF9B8u;
inline constexpr unsigned data_008EF9C4 = 0x008EF9C4u;
inline constexpr unsigned data_008EF9C8 = 0x008EF9C8u;
inline constexpr unsigned data_008EF9D4 = 0x008EF9D4u;
inline constexpr unsigned data_008EF9D8 = 0x008EF9D8u;
inline constexpr unsigned data_008EF9E4 = 0x008EF9E4u;
inline constexpr unsigned data_008EF9E8 = 0x008EF9E8u;
inline constexpr unsigned data_008EF9F4 = 0x008EF9F4u;
inline constexpr unsigned data_008EF9F8 = 0x008EF9F8u;
inline constexpr unsigned data_008EFA04 = 0x008EFA04u;
inline constexpr unsigned data_008EFA08 = 0x008EFA08u;
inline constexpr unsigned data_008EFA14 = 0x008EFA14u;
inline constexpr unsigned data_008EFA18 = 0x008EFA18u;
inline constexpr unsigned data_008EFA28 = 0x008EFA28u;
inline constexpr unsigned data_008EFA2C = 0x008EFA2Cu;
inline constexpr unsigned data_008EFA3C = 0x008EFA3Cu;
inline constexpr unsigned data_008EFA40 = 0x008EFA40u;
inline constexpr unsigned data_008EFA44 = 0x008EFA44u;
inline constexpr unsigned data_008EFA54 = 0x008EFA54u;
inline constexpr unsigned data_008EFA58 = 0x008EFA58u;
inline constexpr unsigned data_008EFA64 = 0x008EFA64u;
inline constexpr unsigned data_008EFA68 = 0x008EFA68u;
inline constexpr unsigned data_008EFA6C = 0x008EFA6Cu;
inline constexpr unsigned data_008EFA78 = 0x008EFA78u;
inline constexpr unsigned data_008EFA7C = 0x008EFA7Cu;
inline constexpr unsigned data_008EFA8C = 0x008EFA8Cu;
inline constexpr unsigned data_008EFA90 = 0x008EFA90u;
inline constexpr unsigned data_008EFA9C = 0x008EFA9Cu;
inline constexpr unsigned data_008EFAA0 = 0x008EFAA0u;
inline constexpr unsigned data_008EFAAC = 0x008EFAACu;
inline constexpr unsigned data_008EFAB0 = 0x008EFAB0u;
inline constexpr unsigned data_008EFABC = 0x008EFABCu;
inline constexpr unsigned data_008EFAC0 = 0x008EFAC0u;
inline constexpr unsigned data_008EFACC = 0x008EFACCu;
inline constexpr unsigned data_008EFAD0 = 0x008EFAD0u;
inline constexpr unsigned data_008EFADC = 0x008EFADCu;
inline constexpr unsigned data_008EFAE0 = 0x008EFAE0u;
inline constexpr unsigned data_008EFAEC = 0x008EFAECu;
inline constexpr unsigned data_008EFAF0 = 0x008EFAF0u;
inline constexpr unsigned data_008EFAFC = 0x008EFAFCu;
inline constexpr unsigned data_008EFB00 = 0x008EFB00u;
inline constexpr unsigned data_008EFB0C = 0x008EFB0Cu;
inline constexpr unsigned data_008EFB10 = 0x008EFB10u;
inline constexpr unsigned data_008EFB2C = 0x008EFB2Cu;
inline constexpr unsigned data_008EFB30 = 0x008EFB30u;
inline constexpr unsigned data_008EFB3C = 0x008EFB3Cu;
inline constexpr unsigned data_008EFB40 = 0x008EFB40u;
inline constexpr unsigned data_008EFB4C = 0x008EFB4Cu;
inline constexpr unsigned data_008EFB50 = 0x008EFB50u;
inline constexpr unsigned data_008EFB5C = 0x008EFB5Cu;
inline constexpr unsigned data_008EFB60 = 0x008EFB60u;
inline constexpr unsigned data_008EFB6C = 0x008EFB6Cu;
inline constexpr unsigned data_008EFB70 = 0x008EFB70u;
inline constexpr unsigned data_008EFB7C = 0x008EFB7Cu;
inline constexpr unsigned data_008EFB80 = 0x008EFB80u;
inline constexpr unsigned data_008EFB8C = 0x008EFB8Cu;
inline constexpr unsigned data_008EFB90 = 0x008EFB90u;
inline constexpr unsigned data_008EFB9C = 0x008EFB9Cu;
inline constexpr unsigned data_008EFBA0 = 0x008EFBA0u;
inline constexpr unsigned data_008EFBAC = 0x008EFBACu;
inline constexpr unsigned data_008EFBB0 = 0x008EFBB0u;
inline constexpr unsigned data_008EFBBC = 0x008EFBBCu;
inline constexpr unsigned data_008EFBC0 = 0x008EFBC0u;
inline constexpr unsigned data_008EFBCC = 0x008EFBCCu;
inline constexpr unsigned data_008EFBD0 = 0x008EFBD0u;
inline constexpr unsigned data_008EFBDC = 0x008EFBDCu;
inline constexpr unsigned data_008EFBE0 = 0x008EFBE0u;
inline constexpr unsigned data_008EFBF0 = 0x008EFBF0u;
inline constexpr unsigned data_008EFBFC = 0x008EFBFCu;
inline constexpr unsigned data_008EFC00 = 0x008EFC00u;
inline constexpr unsigned data_008EFC0C = 0x008EFC0Cu;
inline constexpr unsigned data_008EFC10 = 0x008EFC10u;
inline constexpr unsigned data_008EFC1C = 0x008EFC1Cu;
inline constexpr unsigned data_008EFC20 = 0x008EFC20u;
inline constexpr unsigned data_008EFC2C = 0x008EFC2Cu;
inline constexpr unsigned data_008EFC30 = 0x008EFC30u;
inline constexpr unsigned data_008EFC3C = 0x008EFC3Cu;
inline constexpr unsigned data_008EFC40 = 0x008EFC40u;
inline constexpr unsigned data_008EFC4C = 0x008EFC4Cu;
inline constexpr unsigned data_008EFC50 = 0x008EFC50u;
inline constexpr unsigned data_008EFC5C = 0x008EFC5Cu;
inline constexpr unsigned data_008EFC70 = 0x008EFC70u;
inline constexpr unsigned data_008EFC74 = 0x008EFC74u;
inline constexpr unsigned data_008EFC80 = 0x008EFC80u;
inline constexpr unsigned data_008EFC84 = 0x008EFC84u;
inline constexpr unsigned data_008EFC90 = 0x008EFC90u;
inline constexpr unsigned data_008EFCC0 = 0x008EFCC0u;
inline constexpr unsigned data_008EFCF0 = 0x008EFCF0u;
inline constexpr unsigned data_008EFCF4 = 0x008EFCF4u;
inline constexpr unsigned data_008EFCF8 = 0x008EFCF8u;
inline constexpr unsigned data_008EFD04 = 0x008EFD04u;
inline constexpr unsigned data_008EFD0C = 0x008EFD0Cu;
inline constexpr unsigned data_008EFD58 = 0x008EFD58u;
inline constexpr unsigned data_008EFD5C = 0x008EFD5Cu;
inline constexpr unsigned data_008EFD68 = 0x008EFD68u;
inline constexpr unsigned data_008EFD6C = 0x008EFD6Cu;
inline constexpr unsigned data_008EFD78 = 0x008EFD78u;
inline constexpr unsigned data_008EFD7C = 0x008EFD7Cu;
inline constexpr unsigned data_008EFD80 = 0x008EFD80u;
inline constexpr unsigned data_008EFD84 = 0x008EFD84u;
inline constexpr unsigned data_008EFD88 = 0x008EFD88u;
inline constexpr unsigned data_008EFD94 = 0x008EFD94u;
inline constexpr unsigned data_008EFD98 = 0x008EFD98u;
inline constexpr unsigned data_008EFDA4 = 0x008EFDA4u;
inline constexpr unsigned data_008EFDA8 = 0x008EFDA8u;
inline constexpr unsigned data_008EFDB4 = 0x008EFDB4u;
inline constexpr unsigned data_008EFDB8 = 0x008EFDB8u;
inline constexpr unsigned data_008EFDC4 = 0x008EFDC4u;
inline constexpr unsigned data_008EFDC8 = 0x008EFDC8u;
inline constexpr unsigned data_008EFDD4 = 0x008EFDD4u;
inline constexpr unsigned data_008EFDD8 = 0x008EFDD8u;
inline constexpr unsigned data_008EFDE4 = 0x008EFDE4u;
inline constexpr unsigned data_008EFDE8 = 0x008EFDE8u;
inline constexpr unsigned data_008EFDF4 = 0x008EFDF4u;
inline constexpr unsigned data_008EFDF8 = 0x008EFDF8u;
inline constexpr unsigned data_008F0230 = 0x008F0230u;
inline constexpr unsigned data_008F0238 = 0x008F0238u;
inline constexpr unsigned data_008F0240 = 0x008F0240u;
inline constexpr unsigned data_008F0248 = 0x008F0248u;
inline constexpr unsigned data_008F0250 = 0x008F0250u;
inline constexpr unsigned data_008F0258 = 0x008F0258u;
inline constexpr unsigned data_008F0260 = 0x008F0260u;
inline constexpr unsigned data_008F0268 = 0x008F0268u;
inline constexpr unsigned data_008F0270 = 0x008F0270u;
inline constexpr unsigned data_008F0278 = 0x008F0278u;
inline constexpr unsigned data_008F0280 = 0x008F0280u;
inline constexpr unsigned data_008F0288 = 0x008F0288u;
inline constexpr unsigned data_008F0290 = 0x008F0290u;
inline constexpr unsigned data_008F0298 = 0x008F0298u;
inline constexpr unsigned data_008F02A0 = 0x008F02A0u;
inline constexpr unsigned data_008F02A8 = 0x008F02A8u;
inline constexpr unsigned data_008F02B0 = 0x008F02B0u;
inline constexpr unsigned data_008F02B8 = 0x008F02B8u;
inline constexpr unsigned data_008F02C0 = 0x008F02C0u;
inline constexpr unsigned data_008F02C8 = 0x008F02C8u;
inline constexpr unsigned data_008F02D0 = 0x008F02D0u;
inline constexpr unsigned data_008F02D8 = 0x008F02D8u;
inline constexpr unsigned data_008F02E0 = 0x008F02E0u;
inline constexpr unsigned data_008F02E8 = 0x008F02E8u;
inline constexpr unsigned data_008F02F0 = 0x008F02F0u;
inline constexpr unsigned data_008F02F8 = 0x008F02F8u;
inline constexpr unsigned data_008F0300 = 0x008F0300u;
inline constexpr unsigned data_008F0308 = 0x008F0308u;
inline constexpr unsigned data_008F0310 = 0x008F0310u;
inline constexpr unsigned data_008F0318 = 0x008F0318u;
inline constexpr unsigned data_008F0320 = 0x008F0320u;
inline constexpr unsigned data_008F0328 = 0x008F0328u;
inline constexpr unsigned data_008F0330 = 0x008F0330u;
inline constexpr unsigned data_008F0338 = 0x008F0338u;
inline constexpr unsigned data_008F0340 = 0x008F0340u;
inline constexpr unsigned data_008F0348 = 0x008F0348u;
inline constexpr unsigned data_008F0350 = 0x008F0350u;
inline constexpr unsigned data_008F0358 = 0x008F0358u;
inline constexpr unsigned data_008F0360 = 0x008F0360u;
inline constexpr unsigned data_008F0368 = 0x008F0368u;
inline constexpr unsigned data_008F0370 = 0x008F0370u;
inline constexpr unsigned data_008F0378 = 0x008F0378u;
inline constexpr unsigned data_008F0394 = 0x008F0394u;
inline constexpr unsigned data_008F2268 = 0x008F2268u;
inline constexpr unsigned data_00901BC4 = 0x00901BC4u;
inline constexpr unsigned data_009020A0 = 0x009020A0u;
inline constexpr unsigned data_0090BB90 = 0x0090BB90u;
inline constexpr unsigned data_0090BBC0 = 0x0090BBC0u;
inline constexpr unsigned data_0090BCE0 = 0x0090BCE0u;
inline constexpr unsigned data_0090BCE4 = 0x0090BCE4u;
inline constexpr unsigned data_0090C540 = 0x0090C540u;
inline constexpr unsigned data_0090C568 = 0x0090C568u;
inline constexpr unsigned data_0090D1E0 = 0x0090D1E0u;
inline constexpr unsigned data_0090D1E1 = 0x0090D1E1u;
inline constexpr unsigned data_0090D1E4 = 0x0090D1E4u;
inline constexpr unsigned data_0090D24C = 0x0090D24Cu;
inline constexpr unsigned data_0090D250 = 0x0090D250u;
inline constexpr unsigned data_0090D270 = 0x0090D270u;
inline constexpr unsigned data_0090D274 = 0x0090D274u;
inline constexpr unsigned data_0090D278 = 0x0090D278u;
inline constexpr unsigned data_0090D27C = 0x0090D27Cu;
inline constexpr unsigned data_0090D280 = 0x0090D280u;
inline constexpr unsigned data_0090D284 = 0x0090D284u;
inline constexpr unsigned data_0090D334 = 0x0090D334u;
inline constexpr unsigned data_0090D4E4 = 0x0090D4E4u;
inline constexpr unsigned data_0090DB20 = 0x0090DB20u;
inline constexpr unsigned bss_0091176C = 0x0091176Cu;
inline constexpr unsigned bss_00911770 = 0x00911770u;
inline constexpr unsigned bss_00911774 = 0x00911774u;
inline constexpr unsigned bss_00911778 = 0x00911778u;
inline constexpr unsigned bss_0091177C = 0x0091177Cu;
inline constexpr unsigned bss_00911780 = 0x00911780u;
inline constexpr unsigned bss_00911784 = 0x00911784u;
inline constexpr unsigned bss_00911788 = 0x00911788u;
inline constexpr unsigned bss_0091178C = 0x0091178Cu;
inline constexpr unsigned bss_00911790 = 0x00911790u;
inline constexpr unsigned bss_00911794 = 0x00911794u;
inline constexpr unsigned bss_00911798 = 0x00911798u;
inline constexpr unsigned bss_0091179C = 0x0091179Cu;
inline constexpr unsigned bss_009117A0 = 0x009117A0u;
inline constexpr unsigned bss_009117A4 = 0x009117A4u;
inline constexpr unsigned bss_009117A8 = 0x009117A8u;
inline constexpr unsigned bss_009117AC = 0x009117ACu;
inline constexpr unsigned bss_009117B0 = 0x009117B0u;
inline constexpr unsigned bss_009117B4 = 0x009117B4u;
inline constexpr unsigned bss_009117B8 = 0x009117B8u;
inline constexpr unsigned bss_009117BC = 0x009117BCu;
inline constexpr unsigned bss_009117C0 = 0x009117C0u;
inline constexpr unsigned bss_009117C4 = 0x009117C4u;
inline constexpr unsigned bss_009117C8 = 0x009117C8u;
inline constexpr unsigned bss_009117CC = 0x009117CCu;
inline constexpr unsigned bss_009117E4 = 0x009117E4u;
inline constexpr unsigned bss_00911804 = 0x00911804u;
inline constexpr unsigned bss_00911808 = 0x00911808u;
inline constexpr unsigned bss_00911810 = 0x00911810u;
inline constexpr unsigned bss_00911814 = 0x00911814u;
inline constexpr unsigned bss_00911E98 = 0x00911E98u;
inline constexpr unsigned bss_00911E9C = 0x00911E9Cu;
inline constexpr unsigned bss_00911EBC = 0x00911EBCu;
inline constexpr unsigned bss_00911EC0 = 0x00911EC0u;
inline constexpr unsigned bss_00911ED4 = 0x00911ED4u;
inline constexpr unsigned bss_00911EE4 = 0x00911EE4u;
inline constexpr unsigned bss_00911EF0 = 0x00911EF0u;
inline constexpr unsigned bss_00911EF4 = 0x00911EF4u;
inline constexpr unsigned bss_00911EF8 = 0x00911EF8u;
inline constexpr unsigned bss_00911EFC = 0x00911EFCu;
inline constexpr unsigned bss_00911F00 = 0x00911F00u;
inline constexpr unsigned bss_00911F10 = 0x00911F10u;
inline constexpr unsigned bss_00911F18 = 0x00911F18u;
inline constexpr unsigned bss_00911F54 = 0x00911F54u;
inline constexpr unsigned bss_00911F58 = 0x00911F58u;
inline constexpr unsigned bss_00911F5C = 0x00911F5Cu;
inline constexpr unsigned bss_00911F60 = 0x00911F60u;
inline constexpr unsigned bss_00911F64 = 0x00911F64u;
inline constexpr unsigned bss_00911F68 = 0x00911F68u;
inline constexpr unsigned bss_00911F6C = 0x00911F6Cu;
inline constexpr unsigned bss_00911F70 = 0x00911F70u;
inline constexpr unsigned bss_00911F74 = 0x00911F74u;
inline constexpr unsigned bss_00911F78 = 0x00911F78u;
inline constexpr unsigned bss_00911F7C = 0x00911F7Cu;
inline constexpr unsigned bss_00911F84 = 0x00911F84u;
inline constexpr unsigned bss_00911F88 = 0x00911F88u;
inline constexpr unsigned bss_00911F8C = 0x00911F8Cu;
inline constexpr unsigned bss_00911F90 = 0x00911F90u;
inline constexpr unsigned bss_00911F94 = 0x00911F94u;
inline constexpr unsigned bss_00911F9C = 0x00911F9Cu;
inline constexpr unsigned bss_00911FA0 = 0x00911FA0u;
inline constexpr unsigned bss_00911FA4 = 0x00911FA4u;
inline constexpr unsigned bss_00911FBC = 0x00911FBCu;
inline constexpr unsigned bss_00911FC8 = 0x00911FC8u;
inline constexpr unsigned bss_00911FCC = 0x00911FCCu;
inline constexpr unsigned bss_00911FE0 = 0x00911FE0u;
inline constexpr unsigned bss_00911FE4 = 0x00911FE4u;
inline constexpr unsigned bss_00911FE5 = 0x00911FE5u;
inline constexpr unsigned bss_00911FF8 = 0x00911FF8u;
inline constexpr unsigned bss_00911FF9 = 0x00911FF9u;
inline constexpr unsigned bss_00911FFA = 0x00911FFAu;
inline constexpr unsigned bss_0091205C = 0x0091205Cu;
inline constexpr unsigned bss_0091206C = 0x0091206Cu;
inline constexpr unsigned bss_00912078 = 0x00912078u;
inline constexpr unsigned bss_0091207C = 0x0091207Cu;
inline constexpr unsigned bss_00912088 = 0x00912088u;
inline constexpr unsigned bss_0091208C = 0x0091208Cu;
inline constexpr unsigned bss_009120B4 = 0x009120B4u;
inline constexpr unsigned bss_009120C4 = 0x009120C4u;
inline constexpr unsigned bss_009120C8 = 0x009120C8u;
inline constexpr unsigned bss_009120D0 = 0x009120D0u;
inline constexpr unsigned bss_009120D8 = 0x009120D8u;
inline constexpr unsigned bss_009120DC = 0x009120DCu;
inline constexpr unsigned bss_009120E0 = 0x009120E0u;
inline constexpr unsigned bss_009120E4 = 0x009120E4u;
inline constexpr unsigned bss_009120E8 = 0x009120E8u;
inline constexpr unsigned bss_009120EC = 0x009120ECu;
inline constexpr unsigned bss_00912120 = 0x00912120u;
inline constexpr unsigned bss_00912128 = 0x00912128u;
inline constexpr unsigned bss_0091212C = 0x0091212Cu;
inline constexpr unsigned bss_00912130 = 0x00912130u;
inline constexpr unsigned bss_00912134 = 0x00912134u;
inline constexpr unsigned bss_00912138 = 0x00912138u;
inline constexpr unsigned bss_009121CC = 0x009121CCu;
inline constexpr unsigned bss_00912270 = 0x00912270u;
inline constexpr unsigned bss_00912398 = 0x00912398u;
inline constexpr unsigned bss_009123E0 = 0x009123E0u;
inline constexpr unsigned bss_009123E4 = 0x009123E4u;
inline constexpr unsigned bss_009123EC = 0x009123ECu;
inline constexpr unsigned bss_00912824 = 0x00912824u;
inline constexpr unsigned bss_00912828 = 0x00912828u;
inline constexpr unsigned bss_00913BD8 = 0x00913BD8u;
inline constexpr unsigned bss_00913C40 = 0x00913C40u;
inline constexpr unsigned bss_00913C44 = 0x00913C44u;
inline constexpr unsigned bss_00913F30 = 0x00913F30u;
inline constexpr unsigned bss_00913F34 = 0x00913F34u;
inline constexpr unsigned bss_00914290 = 0x00914290u;
inline constexpr unsigned bss_00914294 = 0x00914294u;
inline constexpr unsigned bss_00914298 = 0x00914298u;
inline constexpr unsigned bss_0091429C = 0x0091429Cu;
inline constexpr unsigned bss_009142A0 = 0x009142A0u;
inline constexpr unsigned bss_009142A4 = 0x009142A4u;
inline constexpr unsigned bss_009142AC = 0x009142ACu;
inline constexpr unsigned bss_009142B4 = 0x009142B4u;
inline constexpr unsigned bss_009142BC = 0x009142BCu;
inline constexpr unsigned bss_009142D4 = 0x009142D4u;
inline constexpr unsigned bss_009142E4 = 0x009142E4u;
inline constexpr unsigned bss_009142E5 = 0x009142E5u;
inline constexpr unsigned bss_009142E7 = 0x009142E7u;
inline constexpr unsigned bss_009142EC = 0x009142ECu;
inline constexpr unsigned bss_009142F0 = 0x009142F0u;
inline constexpr unsigned bss_009142F4 = 0x009142F4u;
inline constexpr unsigned bss_00914318 = 0x00914318u;
inline constexpr unsigned bss_00914324 = 0x00914324u;
inline constexpr unsigned bss_0091432C = 0x0091432Cu;
inline constexpr unsigned bss_00914330 = 0x00914330u;
inline constexpr unsigned bss_00914354 = 0x00914354u;
inline constexpr unsigned bss_00914358 = 0x00914358u;
inline constexpr unsigned bss_0091435C = 0x0091435Cu;
inline constexpr unsigned bss_00914360 = 0x00914360u;
inline constexpr unsigned bss_0091436C = 0x0091436Cu;
inline constexpr unsigned bss_009143FC = 0x009143FCu;
inline constexpr unsigned bss_00914414 = 0x00914414u;
inline constexpr unsigned bss_0091441C = 0x0091441Cu;
inline constexpr unsigned bss_00914420 = 0x00914420u;
inline constexpr unsigned bss_00914424 = 0x00914424u;
inline constexpr unsigned bss_00914524 = 0x00914524u;
inline constexpr unsigned bss_00914528 = 0x00914528u;
inline constexpr unsigned bss_00914540 = 0x00914540u;
inline constexpr unsigned bss_00914544 = 0x00914544u;
inline constexpr unsigned bss_00914548 = 0x00914548u;
inline constexpr unsigned bss_009145B0 = 0x009145B0u;
inline constexpr unsigned bss_009145D8 = 0x009145D8u;
inline constexpr unsigned bss_009145DC = 0x009145DCu;
inline constexpr unsigned bss_009145E0 = 0x009145E0u;
inline constexpr unsigned bss_009145E4 = 0x009145E4u;
inline constexpr unsigned bss_009145E8 = 0x009145E8u;
inline constexpr unsigned bss_009145EC = 0x009145ECu;
inline constexpr unsigned bss_009145F0 = 0x009145F0u;
inline constexpr unsigned bss_009145F4 = 0x009145F4u;
inline constexpr unsigned bss_0091474C = 0x0091474Cu;
inline constexpr unsigned bss_00914768 = 0x00914768u;
inline constexpr unsigned bss_0091476C = 0x0091476Cu;
inline constexpr unsigned bss_00914770 = 0x00914770u;
inline constexpr unsigned bss_00914774 = 0x00914774u;
inline constexpr unsigned bss_009147D4 = 0x009147D4u;
inline constexpr unsigned bss_009147DC = 0x009147DCu;
inline constexpr unsigned bss_009147E4 = 0x009147E4u;
inline constexpr unsigned bss_009147EC = 0x009147ECu;
inline constexpr unsigned bss_009147F4 = 0x009147F4u;
inline constexpr unsigned bss_009147FC = 0x009147FCu;
inline constexpr unsigned bss_00914804 = 0x00914804u;
inline constexpr unsigned bss_0091480C = 0x0091480Cu;
inline constexpr unsigned bss_00914814 = 0x00914814u;
inline constexpr unsigned bss_0091481C = 0x0091481Cu;
inline constexpr unsigned bss_00914824 = 0x00914824u;
inline constexpr unsigned bss_0091482C = 0x0091482Cu;
inline constexpr unsigned bss_00914834 = 0x00914834u;
inline constexpr unsigned bss_0091483C = 0x0091483Cu;
inline constexpr unsigned bss_00914844 = 0x00914844u;
inline constexpr unsigned bss_0091484C = 0x0091484Cu;
inline constexpr unsigned bss_00914854 = 0x00914854u;
inline constexpr unsigned bss_0091485C = 0x0091485Cu;
inline constexpr unsigned bss_00914864 = 0x00914864u;
inline constexpr unsigned bss_0091486C = 0x0091486Cu;
inline constexpr unsigned bss_00914874 = 0x00914874u;
inline constexpr unsigned bss_0091487C = 0x0091487Cu;
inline constexpr unsigned bss_00914884 = 0x00914884u;
inline constexpr unsigned bss_0091488C = 0x0091488Cu;
inline constexpr unsigned bss_00914894 = 0x00914894u;
inline constexpr unsigned bss_0091489C = 0x0091489Cu;
inline constexpr unsigned bss_009148A4 = 0x009148A4u;
inline constexpr unsigned bss_009148AC = 0x009148ACu;
inline constexpr unsigned bss_009148B4 = 0x009148B4u;
inline constexpr unsigned bss_009148BC = 0x009148BCu;
inline constexpr unsigned bss_009148C4 = 0x009148C4u;
inline constexpr unsigned bss_009148CC = 0x009148CCu;
inline constexpr unsigned bss_009148D4 = 0x009148D4u;
inline constexpr unsigned bss_009148F8 = 0x009148F8u;
inline constexpr unsigned bss_0091491C = 0x0091491Cu;
inline constexpr unsigned bss_00914924 = 0x00914924u;
inline constexpr unsigned bss_00914934 = 0x00914934u;
inline constexpr unsigned bss_0091493C = 0x0091493Cu;
inline constexpr unsigned bss_00914944 = 0x00914944u;
inline constexpr unsigned bss_0091494C = 0x0091494Cu;
inline constexpr unsigned bss_00914A28 = 0x00914A28u;
inline constexpr unsigned bss_00914A30 = 0x00914A30u;
inline constexpr unsigned bss_00914A4C = 0x00914A4Cu;
inline constexpr unsigned bss_00914A54 = 0x00914A54u;
inline constexpr unsigned bss_00914A7C = 0x00914A7Cu;
inline constexpr unsigned bss_00914A84 = 0x00914A84u;
inline constexpr unsigned bss_00914AB4 = 0x00914AB4u;
inline constexpr unsigned bss_00914AB8 = 0x00914AB8u;
inline constexpr unsigned bss_00914ABC = 0x00914ABCu;
inline constexpr unsigned bss_00914AC0 = 0x00914AC0u;
inline constexpr unsigned bss_00914AC4 = 0x00914AC4u;
inline constexpr unsigned bss_00914AC8 = 0x00914AC8u;
inline constexpr unsigned bss_00914ACC = 0x00914ACCu;
inline constexpr unsigned bss_00914AD0 = 0x00914AD0u;
inline constexpr unsigned bss_00914AD4 = 0x00914AD4u;
inline constexpr unsigned bss_00914AD8 = 0x00914AD8u;
inline constexpr unsigned bss_00914ADC = 0x00914ADCu;
inline constexpr unsigned bss_00914AE0 = 0x00914AE0u;
inline constexpr unsigned bss_00914AE4 = 0x00914AE4u;
inline constexpr unsigned bss_00914AE8 = 0x00914AE8u;
inline constexpr unsigned bss_00914AF4 = 0x00914AF4u;
inline constexpr unsigned bss_00914AF8 = 0x00914AF8u;
inline constexpr unsigned bss_00914AFC = 0x00914AFCu;
inline constexpr unsigned bss_00914B00 = 0x00914B00u;
inline constexpr unsigned bss_00914B04 = 0x00914B04u;
inline constexpr unsigned bss_009260A8 = 0x009260A8u;
inline constexpr unsigned bss_009260B2 = 0x009260B2u;
inline constexpr unsigned bss_0099221C = 0x0099221Cu;
inline constexpr unsigned bss_00992224 = 0x00992224u;
inline constexpr unsigned bss_0099222C = 0x0099222Cu;
inline constexpr unsigned bss_00992238 = 0x00992238u;
inline constexpr unsigned bss_0099223C = 0x0099223Cu;
inline constexpr unsigned bss_00992240 = 0x00992240u;
inline constexpr unsigned bss_00992248 = 0x00992248u;
inline constexpr unsigned bss_0099224C = 0x0099224Cu;
inline constexpr unsigned bss_00992250 = 0x00992250u;
inline constexpr unsigned bss_00992254 = 0x00992254u;
inline constexpr unsigned bss_00992258 = 0x00992258u;
inline constexpr unsigned bss_00992260 = 0x00992260u;
inline constexpr unsigned bss_00992264 = 0x00992264u;
inline constexpr unsigned bss_0099226C = 0x0099226Cu;
inline constexpr unsigned bss_00992270 = 0x00992270u;
inline constexpr unsigned bss_00992274 = 0x00992274u;
inline constexpr unsigned bss_00992278 = 0x00992278u;
inline constexpr unsigned bss_0099227C = 0x0099227Cu;
inline constexpr unsigned bss_00992280 = 0x00992280u;
inline constexpr unsigned bss_00992284 = 0x00992284u;
inline constexpr unsigned bss_00992288 = 0x00992288u;
inline constexpr unsigned bss_0099228C = 0x0099228Cu;
inline constexpr unsigned bss_00992290 = 0x00992290u;
inline constexpr unsigned bss_009922A0 = 0x009922A0u;
inline constexpr unsigned bss_009922A4 = 0x009922A4u;
inline constexpr unsigned bss_009922A8 = 0x009922A8u;
inline constexpr unsigned bss_009922AC = 0x009922ACu;
inline constexpr unsigned bss_009922B4 = 0x009922B4u;
inline constexpr unsigned bss_009922BC = 0x009922BCu;
inline constexpr unsigned bss_009922C0 = 0x009922C0u;
inline constexpr unsigned bss_009922C4 = 0x009922C4u;
inline constexpr unsigned bss_0099230C = 0x0099230Cu;
inline constexpr unsigned bss_00992324 = 0x00992324u;
inline constexpr unsigned bss_0099233C = 0x0099233Cu;
inline constexpr unsigned bss_00992344 = 0x00992344u;
inline constexpr unsigned bss_00992364 = 0x00992364u;
inline constexpr unsigned bss_00992374 = 0x00992374u;
inline constexpr unsigned bss_0099238C = 0x0099238Cu;
inline constexpr unsigned bss_0099239C = 0x0099239Cu;
inline constexpr unsigned bss_009923AC = 0x009923ACu;
inline constexpr unsigned bss_009923B4 = 0x009923B4u;
inline constexpr unsigned bss_009923CC = 0x009923CCu;
inline constexpr unsigned bss_009923D4 = 0x009923D4u;
inline constexpr unsigned bss_009923E4 = 0x009923E4u;
inline constexpr unsigned bss_009923FC = 0x009923FCu;
inline constexpr unsigned bss_0099241C = 0x0099241Cu;
inline constexpr unsigned bss_00992444 = 0x00992444u;
inline constexpr unsigned bss_0099245C = 0x0099245Cu;
inline constexpr unsigned bss_00992464 = 0x00992464u;
inline constexpr unsigned bss_0099247C = 0x0099247Cu;
inline constexpr unsigned bss_009924C4 = 0x009924C4u;
inline constexpr unsigned bss_009924CC = 0x009924CCu;
inline constexpr unsigned bss_009924E4 = 0x009924E4u;
inline constexpr unsigned bss_009924F4 = 0x009924F4u;
inline constexpr unsigned bss_009924FC = 0x009924FCu;
inline constexpr unsigned bss_00992504 = 0x00992504u;
inline constexpr unsigned bss_0099250C = 0x0099250Cu;
inline constexpr unsigned bss_00992514 = 0x00992514u;
inline constexpr unsigned bss_00992524 = 0x00992524u;
inline constexpr unsigned bss_0099252C = 0x0099252Cu;
inline constexpr unsigned bss_0099254C = 0x0099254Cu;
inline constexpr unsigned bss_00992554 = 0x00992554u;
inline constexpr unsigned bss_00992564 = 0x00992564u;
inline constexpr unsigned bss_0099256C = 0x0099256Cu;
inline constexpr unsigned bss_00992574 = 0x00992574u;
inline constexpr unsigned bss_0099257C = 0x0099257Cu;
inline constexpr unsigned bss_0099258C = 0x0099258Cu;
inline constexpr unsigned bss_00992594 = 0x00992594u;
inline constexpr unsigned bss_0099259C = 0x0099259Cu;
inline constexpr unsigned bss_009925A4 = 0x009925A4u;
inline constexpr unsigned bss_009925CC = 0x009925CCu;
inline constexpr unsigned bss_009925F4 = 0x009925F4u;
inline constexpr unsigned bss_0099261C = 0x0099261Cu;
inline constexpr unsigned bss_00992624 = 0x00992624u;
inline constexpr unsigned bss_0099262C = 0x0099262Cu;
inline constexpr unsigned bss_0099263C = 0x0099263Cu;
inline constexpr unsigned bss_00992644 = 0x00992644u;
inline constexpr unsigned bss_0099264C = 0x0099264Cu;
inline constexpr unsigned bss_0099265C = 0x0099265Cu;
inline constexpr unsigned bss_0099266C = 0x0099266Cu;
inline constexpr unsigned bss_00992680 = 0x00992680u;
inline constexpr unsigned bss_00992690 = 0x00992690u;
inline constexpr unsigned bss_009926A0 = 0x009926A0u;
inline constexpr unsigned bss_009926B0 = 0x009926B0u;
inline constexpr unsigned bss_009926B8 = 0x009926B8u;
inline constexpr unsigned bss_009926F4 = 0x009926F4u;
inline constexpr unsigned bss_00992700 = 0x00992700u;
inline constexpr unsigned bss_00992710 = 0x00992710u;
inline constexpr unsigned bss_009933A4 = 0x009933A4u;
inline constexpr unsigned bss_00993C44 = 0x00993C44u;
inline constexpr unsigned bss_00993C60 = 0x00993C60u;
inline constexpr unsigned bss_00993C68 = 0x00993C68u;
inline constexpr unsigned bss_00993C78 = 0x00993C78u;
inline constexpr unsigned bss_00993C90 = 0x00993C90u;
inline constexpr unsigned bss_00993CA8 = 0x00993CA8u;
inline constexpr unsigned bss_00993CC0 = 0x00993CC0u;
inline constexpr unsigned bss_00993CD8 = 0x00993CD8u;
inline constexpr unsigned bss_00993F08 = 0x00993F08u;
inline constexpr unsigned bss_00993F1C = 0x00993F1Cu;
inline constexpr unsigned bss_00993F20 = 0x00993F20u;
inline constexpr unsigned bss_00993F24 = 0x00993F24u;
inline constexpr unsigned bss_00993F28 = 0x00993F28u;
inline constexpr unsigned bss_00993F34 = 0x00993F34u;
inline constexpr unsigned bss_00993F38 = 0x00993F38u;
inline constexpr unsigned bss_00993F3C = 0x00993F3Cu;
inline constexpr unsigned bss_00993F40 = 0x00993F40u;
inline constexpr unsigned bss_00993F44 = 0x00993F44u;
inline constexpr unsigned bss_00993F48 = 0x00993F48u;
inline constexpr unsigned bss_00993F4C = 0x00993F4Cu;
inline constexpr unsigned bss_00993F50 = 0x00993F50u;
inline constexpr unsigned bss_00993F54 = 0x00993F54u;
inline constexpr unsigned bss_00993F58 = 0x00993F58u;
inline constexpr unsigned bss_00993F5C = 0x00993F5Cu;
inline constexpr unsigned bss_009B0898 = 0x009B0898u;
inline constexpr unsigned bss_009B089C = 0x009B089Cu;
inline constexpr unsigned bss_009B3640 = 0x009B3640u;
inline constexpr unsigned bss_009B3644 = 0x009B3644u;
inline constexpr unsigned bss_009B3648 = 0x009B3648u;
inline constexpr unsigned bss_009B364C = 0x009B364Cu;
inline constexpr unsigned bss_009B3650 = 0x009B3650u;
inline constexpr unsigned bss_009B3654 = 0x009B3654u;
inline constexpr unsigned bss_009B3658 = 0x009B3658u;
inline constexpr unsigned bss_009B365C = 0x009B365Cu;
inline constexpr unsigned bss_009B3660 = 0x009B3660u;
inline constexpr unsigned bss_009B3664 = 0x009B3664u;
inline constexpr unsigned bss_009B3668 = 0x009B3668u;
inline constexpr unsigned bss_009B366C = 0x009B366Cu;
inline constexpr unsigned bss_009C1AB4 = 0x009C1AB4u;
inline constexpr unsigned bss_009C1AB8 = 0x009C1AB8u;
inline constexpr unsigned bss_009C1ABC = 0x009C1ABCu;
inline constexpr unsigned bss_009C1AC0 = 0x009C1AC0u;
inline constexpr unsigned bss_009C1AC4 = 0x009C1AC4u;
inline constexpr unsigned bss_009C1AC8 = 0x009C1AC8u;
inline constexpr unsigned bss_009C1ACC = 0x009C1ACCu;
inline constexpr unsigned bss_009C1AD0 = 0x009C1AD0u;
inline constexpr unsigned bss_009C1AD4 = 0x009C1AD4u;
inline constexpr unsigned bss_009C1AD8 = 0x009C1AD8u;
inline constexpr unsigned bss_009C1ADC = 0x009C1ADCu;
inline constexpr unsigned bss_009C1AE0 = 0x009C1AE0u;
inline constexpr unsigned bss_009C1AE4 = 0x009C1AE4u;
inline constexpr unsigned bss_009C1AE8 = 0x009C1AE8u;
inline constexpr unsigned bss_009C1AEC = 0x009C1AECu;
inline constexpr unsigned bss_009C1AF0 = 0x009C1AF0u;
inline constexpr unsigned bss_009C1AF4 = 0x009C1AF4u;
inline constexpr unsigned bss_009C1AF8 = 0x009C1AF8u;
inline constexpr unsigned bss_009C1AFC = 0x009C1AFCu;
inline constexpr unsigned bss_009C1B08 = 0x009C1B08u;
inline constexpr unsigned bss_009C1B0C = 0x009C1B0Cu;
inline constexpr unsigned bss_009C1B28 = 0x009C1B28u;
inline constexpr unsigned bss_009C1B2C = 0x009C1B2Cu;
inline constexpr unsigned bss_009C1B30 = 0x009C1B30u;
inline constexpr unsigned bss_009C1B34 = 0x009C1B34u;
inline constexpr unsigned bss_009C1B50 = 0x009C1B50u;
inline constexpr unsigned bss_009C1B58 = 0x009C1B58u;
inline constexpr unsigned bss_009C1B5C = 0x009C1B5Cu;
inline constexpr unsigned bss_009C1B60 = 0x009C1B60u;
inline constexpr unsigned bss_009C1B68 = 0x009C1B68u;
inline constexpr unsigned bss_009C1BE8 = 0x009C1BE8u;
inline constexpr unsigned bss_009C1BEC = 0x009C1BECu;
inline constexpr unsigned bss_009C1BF1 = 0x009C1BF1u;
inline constexpr unsigned bss_009C1BF2 = 0x009C1BF2u;
inline constexpr unsigned bss_009C1BF3 = 0x009C1BF3u;
inline constexpr unsigned bss_009C1C10 = 0x009C1C10u;
inline constexpr unsigned bss_009C1C14 = 0x009C1C14u;
inline constexpr unsigned bss_009C1C18 = 0x009C1C18u;
inline constexpr unsigned bss_009C1C1C = 0x009C1C1Cu;
inline constexpr unsigned bss_009C1C20 = 0x009C1C20u;
inline constexpr unsigned bss_009C1C24 = 0x009C1C24u;
inline constexpr unsigned bss_009C1C28 = 0x009C1C28u;
inline constexpr unsigned bss_009C1C2C = 0x009C1C2Cu;
inline constexpr unsigned bss_009C1C30 = 0x009C1C30u;
inline constexpr unsigned bss_009C1C34 = 0x009C1C34u;
inline constexpr unsigned bss_009C1C38 = 0x009C1C38u;
inline constexpr unsigned bss_009C1C3C = 0x009C1C3Cu;
inline constexpr unsigned bss_009C1C40 = 0x009C1C40u;
inline constexpr unsigned bss_009C1FD8 = 0x009C1FD8u;
inline constexpr unsigned bss_009C1FDC = 0x009C1FDCu;
inline constexpr unsigned bss_009C1FE0 = 0x009C1FE0u;
inline constexpr unsigned bss_009C1FE4 = 0x009C1FE4u;
inline constexpr unsigned bss_009C2000 = 0x009C2000u;
inline constexpr unsigned bss_009C200C = 0x009C200Cu;
inline constexpr unsigned bss_009C2010 = 0x009C2010u;
inline constexpr unsigned bss_009C2011 = 0x009C2011u;
inline constexpr unsigned bss_009C2012 = 0x009C2012u;
inline constexpr unsigned bss_009C2014 = 0x009C2014u;
inline constexpr unsigned bss_009C2018 = 0x009C2018u;
inline constexpr unsigned bss_009C21D4 = 0x009C21D4u;
inline constexpr unsigned bss_009C21D8 = 0x009C21D8u;
inline constexpr unsigned bss_009C21DC = 0x009C21DCu;
inline constexpr unsigned bss_009C21E0 = 0x009C21E0u;
inline constexpr unsigned bss_009C21E4 = 0x009C21E4u;
inline constexpr unsigned bss_009C21E8 = 0x009C21E8u;
inline constexpr unsigned bss_009C21EC = 0x009C21ECu;
inline constexpr unsigned bss_009C21F0 = 0x009C21F0u;
inline constexpr unsigned bss_009C21F8 = 0x009C21F8u;
inline constexpr unsigned bss_009C21FC = 0x009C21FCu;
inline constexpr unsigned bss_009C2248 = 0x009C2248u;
inline constexpr unsigned bss_009C224C = 0x009C224Cu;
inline constexpr unsigned bss_009C2251 = 0x009C2251u;
inline constexpr unsigned bss_009C2254 = 0x009C2254u;
inline constexpr unsigned bss_009C225C = 0x009C225Cu;
inline constexpr unsigned bss_009C2268 = 0x009C2268u;
inline constexpr unsigned bss_009C2284 = 0x009C2284u;
inline constexpr unsigned bss_009C22C8 = 0x009C22C8u;
inline constexpr unsigned bss_009C22CC = 0x009C22CCu;
inline constexpr unsigned bss_009C22D0 = 0x009C22D0u;
inline constexpr unsigned bss_009C22D4 = 0x009C22D4u;
inline constexpr unsigned bss_009C22D8 = 0x009C22D8u;
inline constexpr unsigned bss_009C22DC = 0x009C22DCu;
inline constexpr unsigned bss_009C22E0 = 0x009C22E0u;
inline constexpr unsigned bss_009C22E4 = 0x009C22E4u;
inline constexpr unsigned bss_009C22E8 = 0x009C22E8u;
inline constexpr unsigned bss_009C22F0 = 0x009C22F0u;
inline constexpr unsigned bss_009C22F4 = 0x009C22F4u;
inline constexpr unsigned bss_009C22F8 = 0x009C22F8u;
inline constexpr unsigned bss_009C22FC = 0x009C22FCu;
inline constexpr unsigned bss_009C2300 = 0x009C2300u;
inline constexpr unsigned bss_009C2304 = 0x009C2304u;
inline constexpr unsigned bss_009C2308 = 0x009C2308u;
inline constexpr unsigned bss_009C230C = 0x009C230Cu;
inline constexpr unsigned bss_009C2314 = 0x009C2314u;
inline constexpr unsigned bss_009C2318 = 0x009C2318u;
inline constexpr unsigned bss_009C2319 = 0x009C2319u;
inline constexpr unsigned bss_009C231A = 0x009C231Au;
inline constexpr unsigned bss_009C231C = 0x009C231Cu;
inline constexpr unsigned bss_009C231E = 0x009C231Eu;
inline constexpr unsigned bss_009C2320 = 0x009C2320u;
inline constexpr unsigned bss_009C2324 = 0x009C2324u;
inline constexpr unsigned bss_009C2524 = 0x009C2524u;
inline constexpr unsigned bss_009C2528 = 0x009C2528u;
inline constexpr unsigned bss_009C252C = 0x009C252Cu;
inline constexpr unsigned bss_009C2530 = 0x009C2530u;
inline constexpr unsigned bss_009C2534 = 0x009C2534u;
inline constexpr unsigned bss_009C2538 = 0x009C2538u;
inline constexpr unsigned bss_009C253C = 0x009C253Cu;
inline constexpr unsigned bss_009C2540 = 0x009C2540u;
inline constexpr unsigned bss_009C2544 = 0x009C2544u;
inline constexpr unsigned bss_009C2968 = 0x009C2968u;
inline constexpr unsigned bss_009C296C = 0x009C296Cu;
inline constexpr unsigned bss_009C2970 = 0x009C2970u;
inline constexpr unsigned bss_009C2978 = 0x009C2978u;
inline constexpr unsigned bss_009C297C = 0x009C297Cu;
inline constexpr unsigned bss_009C2984 = 0x009C2984u;
inline constexpr unsigned bss_009C2988 = 0x009C2988u;
inline constexpr unsigned bss_009C298C = 0x009C298Cu;
inline constexpr unsigned bss_009C2990 = 0x009C2990u;
inline constexpr unsigned bss_009C2994 = 0x009C2994u;
inline constexpr unsigned bss_009C2998 = 0x009C2998u;
inline constexpr unsigned bss_009C299C = 0x009C299Cu;
inline constexpr unsigned bss_009C29A8 = 0x009C29A8u;
inline constexpr unsigned bss_009C29AC = 0x009C29ACu;
inline constexpr unsigned bss_009C29B4 = 0x009C29B4u;
inline constexpr unsigned bss_009C29B8 = 0x009C29B8u;
inline constexpr unsigned bss_009C29BC = 0x009C29BCu;
inline constexpr unsigned bss_009C29C0 = 0x009C29C0u;
inline constexpr unsigned bss_009C29C4 = 0x009C29C4u;
inline constexpr unsigned bss_009C29C8 = 0x009C29C8u;
inline constexpr unsigned bss_009C29CC = 0x009C29CCu;
inline constexpr unsigned bss_009C29D0 = 0x009C29D0u;
inline constexpr unsigned bss_009C29D4 = 0x009C29D4u;
inline constexpr unsigned bss_009C29D8 = 0x009C29D8u;
inline constexpr unsigned bss_009C29DC = 0x009C29DCu;
inline constexpr unsigned bss_009C29DD = 0x009C29DDu;
inline constexpr unsigned bss_009C29DE = 0x009C29DEu;
inline constexpr unsigned bss_009C29E0 = 0x009C29E0u;
inline constexpr unsigned bss_009C29E4 = 0x009C29E4u;
inline constexpr unsigned bss_009C29E8 = 0x009C29E8u;
inline constexpr unsigned bss_009C29EC = 0x009C29ECu;
inline constexpr unsigned bss_009C29F0 = 0x009C29F0u;
inline constexpr unsigned bss_009C29F4 = 0x009C29F4u;
inline constexpr unsigned bss_009C29F8 = 0x009C29F8u;
inline constexpr unsigned bss_009C2A18 = 0x009C2A18u;
inline constexpr unsigned bss_009C2A1C = 0x009C2A1Cu;
inline constexpr unsigned bss_009C2BE0 = 0x009C2BE0u;
inline constexpr unsigned bss_009C2BE4 = 0x009C2BE4u;
inline constexpr unsigned bss_009C2BE8 = 0x009C2BE8u;
inline constexpr unsigned bss_009C2BEC = 0x009C2BECu;
inline constexpr unsigned bss_009C2BF0 = 0x009C2BF0u;
inline constexpr unsigned bss_009C2BF4 = 0x009C2BF4u;
inline constexpr unsigned bss_009C2BF8 = 0x009C2BF8u;
inline constexpr unsigned bss_009C2BFC = 0x009C2BFCu;
inline constexpr unsigned bss_009C2C08 = 0x009C2C08u;
inline constexpr unsigned bss_009C2C0C = 0x009C2C0Cu;
inline constexpr unsigned bss_009C2C20 = 0x009C2C20u;
inline constexpr unsigned bss_009C3128 = 0x009C3128u;
inline constexpr unsigned bss_009C31A8 = 0x009C31A8u;
}  // namespace at

// 0x008E30FC: three Speech constructor unwind entries; FuncInfo at +24.
struct __attribute__((packed)) Rdata_008E30FC {
    struct __attribute__((packed)) UnwindEntry {
        int32_t next_state;
        NfsCodePtr action;
    } unwind[3];
    uint32_t magic;
    int32_t max_state;
    NfsPtr unwind_map;
    uint32_t try_count;
    NfsPtr try_map;
    uint32_t ip_count;
    NfsPtr ip_map;
};
static_assert(sizeof(Rdata_008E30FC) == 52);
static_assert(offsetof(Rdata_008E30FC, magic) == 24);
static_assert(offsetof(Rdata_008E30FC, unwind_map) == 32);
extern NFS_COPY_READONLY Rdata_008E30FC NFS_COPY_NAME(rdata_008E30FC);

}  // namespace nfs::copy

namespace nfs::audio {

inline constexpr auto kAudioGroupRegistryOpen = NFS_COPY_LOCATION(bss_009C2974);
inline constexpr auto kAudioGroupRegistrySuspended = NFS_COPY_LOCATION(bss_009C2975);
inline constexpr auto kAudioGroupRegistrySemaphore = NFS_COPY_LOCATION(bss_009C29B0);

}  // namespace nfs::audio
