// The objects of the copy of the original's data owned by `shared`, by
// name: one `extern` declaration per label, of the type its definition has
// in bss.cpp, data.cpp, rdata.cpp, in `nfs::copy`. Code names an object
// here instead of its address in the original: `::nfs::copy::data_008EB1A8`
// for the whole object read with its own type, `NFS_AT(data_008EB290, 0x14)`
// for its address plus an offset (core/original.h). The definitions include
// this header, so a declaration that drifts from its definition does not
// compile. Written by scratchpad/item3/gen_copy.py.
#pragma once

#include "game/audio/registry/audio_factory_tag.h"
#include "core/original_data/copy.h"
#include "core/original_data/shared/numeric_primitives.h"
#include "platform/win32/original_data/objects.h"

namespace nfs::copy {
// Csis lookup descriptors compare registry_tag at +4 and entry_tag at +6
// (original 0x0083125E/0x00831283 and 0x0083134D/0x00831372). On a hit,
// the corresponding eight-byte handle receives the runtime table entry at +0
// and its raw DWORD value at +4 (0x008312F0/0x008312F5, 0x008313DF/0x008313E4).
// value also holds the constructor sentinel -3, so it is not a pointer.
struct __attribute__((packed)) Bss_00910EE0 {
    uint32_t unk_00;
    NfsPtr field_04;
};
struct __attribute__((packed)) Bss_00910EF8 {
    uint32_t field_00;
    NfsPtr field_04;
    NfsPtr field_08;
    uint8_t unk_0C[4];
};
struct __attribute__((packed)) Bss_0091102C {
    uint32_t unk_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Bss_00911056 {
    uint8_t unk_00;
    uint8_t unk_01[1];
};
struct __attribute__((packed)) Group_00911054 {
    uint8_t bss_00911054;
    uint8_t bss_00911055;
    Bss_00911056 bss_00911056;
};
struct __attribute__((packed)) Bss_009110A1 {
    uint8_t field_00;
    uint8_t unk_01[14];
};
struct __attribute__((packed)) Group_009110A0 {
    uint8_t bss_009110A0;
    Bss_009110A1 bss_009110A1;
};
struct __attribute__((packed)) Bss_009112FC {
    NfsPtr field_00;
    NfsPtr field_04;
    uint32_t unk_08;
    uint32_t field_0C;
    uint8_t unk_10[8];
};
using Bss_00911360 = uint32_t[256];
struct __attribute__((packed)) Bss_009117D0 {
    uint32_t field_00;
    uint8_t unk_04[8];
};
struct __attribute__((packed)) Bss_00911FA8 {
    NfsPtr field_00;
    uint8_t unk_04[16];
};
struct __attribute__((packed)) Bss_00912018 {
    uint32_t field_00;
    uint8_t unk_04[8];
};
struct __attribute__((packed)) Bss_00912100 {
    NfsPtr field_00;
    uint8_t unk_04[28];
};
struct __attribute__((packed)) Bss_009123CC {
    uint32_t unk_00;
    NfsPtr field_04;
    NfsPtr field_08;
    uint32_t unk_0C;
    uint8_t unk_10[4];
};
struct __attribute__((packed)) Bss_00913DB0 {
    NfsPtr field_00;
    NfsPtr field_04;
    uint32_t unk_08;
    uint32_t field_0C;
    uint8_t unk_10[80];
};
struct __attribute__((packed)) Bss_00913E10 {
    NfsPtr field_00;
    NfsPtr field_04;
    uint32_t unk_08;
    uint32_t field_0C;
    uint8_t unk_10[80];
};
struct __attribute__((packed)) Bss_00913E70 {
    NfsPtr field_00;
    NfsPtr field_04;
    uint32_t unk_08;
    uint32_t field_0C;
    uint8_t unk_10[80];
};
using Bss_009142C8 = float[2];
struct __attribute__((packed)) Bss_009142DC {
    float field_00;
    uint8_t unk_04[4];
};
using Bss_00914520 = uint8_t[4];
struct __attribute__((packed)) Bss_00914560_00 {
    float field_00;
    float field_04;
    float field_08;
    uint32_t unk_0C;
};
using Bss_00914560 = Bss_00914560_00[2];
// 0x004D5D40 FSTP stores a float; 0x006206A0 reads the same float.
struct __attribute__((packed)) Bss_00914588 {
    float field_00;
    uint8_t unk_04[12];
    float field_10;
    uint8_t unk_14[20];
};
static_assert(sizeof(Bss_00914588) == 0x28);
static_assert(offsetof(Bss_00914588, field_10) == 0x10);
struct __attribute__((packed)) Bss_00914614 {
    NfsPtr field_00;
    NfsPtr field_04;
    uint32_t unk_08;
    uint32_t field_0C;
    uint8_t unk_10[32];
};
struct __attribute__((packed)) Bss_00914660 {
    NfsPtr field_00;
    NfsPtr field_04;
    uint32_t unk_08;
    uint32_t unk_0C;
    uint8_t unk_10[192];
};
struct __attribute__((packed)) Bss_009147A4 {
    NfsPtr field_00;
    NfsPtr field_04;
    uint32_t unk_08;
    uint32_t field_0C;
    uint8_t unk_10[32];
};
struct __attribute__((packed)) Bss_00914958 {
    NfsPtr field_00;
    NfsPtr field_04;
    uint32_t unk_08;
    uint32_t field_0C;
    uint8_t unk_10[192];
};
struct __attribute__((packed)) Bss_00914B08 {
    NfsPtr field_00;
    NfsPtr field_04;
    uint32_t unk_08;
    uint32_t field_0C;
    uint8_t unk_10[72];
};
struct __attribute__((packed)) Bss_00915F88 {
    uint32_t unk_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Bss_0091606C {
    uint8_t unk_00;
    uint8_t unk_01[51];
};
struct __attribute__((packed)) Bss_009173F8 {
    NfsPtr field_00;
    NfsPtr field_04;
};
struct __attribute__((packed)) Bss_00917400 {
    NfsPtr field_00;
    NfsPtr field_04;
    uint8_t unk_08[168];
};
struct __attribute__((packed)) Bss_00919620 {
    uint32_t unk_00;
    uint32_t unk_04;
    uint8_t unk_08[24];
};
struct __attribute__((packed)) Bss_00919650 {
    // 0x00505FEF stores platform pointer returned by 0x006BE9E0.
    NfsPtr field_00;
    uint32_t field_04;
    uint8_t field_08;
    uint8_t unk_09[3];
    float field_0C;
    uint8_t unk_10[8];
    // 0x00505FD9 writes 1.0f; runtime eView already uses this float slot.
    float field_18;
    uint8_t unk_1C[8];
    uint32_t field_24;
    uint8_t unk_28[24];
    NfsPtr field_40;
    // Original 0x00483C90 compares this list head with its own address.
    NfsPtr field_44;
    // Constructor 0x00505FB4 sets the previous link to the +44 sentinel.
    NfsPtr field_48;
    uint32_t field_4C;
    uint32_t field_50;
    uint32_t field_54;
    uint8_t unk_58[4];
    uint32_t unk_5C;
    NfsPtr field_60;
    NfsPtr field_64;
    NfsPtr field_68;
    NfsPtr field_6C;
};
static_assert(sizeof(Bss_00919650) == 0x70);
static_assert(offsetof(Bss_00919650, field_18) == 0x18);
static_assert(offsetof(Bss_00919650, field_24) == 0x24);
static_assert(offsetof(Bss_00919650, field_48) == 0x48);
static_assert(offsetof(Bss_00919650, field_08) == 0x08);
static_assert(offsetof(Bss_00919650, field_40) == 0x40);
static_assert(offsetof(Bss_00919650, field_44) == 0x44);
static_assert(offsetof(Bss_00919650, field_60) == 0x60);
static_assert(offsetof(Bss_00919650, field_6C) == 0x6C);
struct __attribute__((packed)) Bss_009196C0 {
    NfsPtr field_00;
    uint32_t field_04;
    uint8_t field_08;
    uint8_t unk_09[15];
    uint32_t field_18_bits;
    uint8_t unk_1C[8];
    uint32_t field_24;
    uint8_t unk_28[24];
    NfsPtr field_40;
    NfsPtr field_44;
    NfsPtr field_48;
    uint8_t unk_4C[24];
    NfsPtr field_64;
    NfsPtr field_68;
    uint32_t field_6C_bits;
};
static_assert(sizeof(Bss_009196C0) == 0x70);
static_assert(offsetof(Bss_009196C0, field_00) == 0x00);
static_assert(offsetof(Bss_009196C0, field_04) == 0x04);
static_assert(offsetof(Bss_009196C0, field_18_bits) == 0x18);
static_assert(offsetof(Bss_009196C0, field_24) == 0x24);
static_assert(offsetof(Bss_009196C0, field_6C_bits) == 0x6C);
static_assert(sizeof(Bss_009196C0) == 0x70);
static_assert(offsetof(Bss_009196C0, field_08) == 0x08);
static_assert(offsetof(Bss_009196C0, field_44) == 0x44);
static_assert(offsetof(Bss_009196C0, field_48) == 0x48);
static_assert(offsetof(Bss_009196C0, field_64) == 0x64);
struct __attribute__((packed)) Bss_00919730 {
    NfsPtr field_00;
    uint32_t field_04;
    uint8_t field_08;
    uint8_t unk_09[3];
    float field_0C;
    uint8_t unk_10[8];
    uint32_t field_18_bits;
    uint8_t unk_1C[8];
    uint32_t field_24;
    uint8_t unk_28[24];
    NfsPtr field_40;
    NfsPtr field_44;
    NfsPtr field_48;
    uint8_t unk_4C[8];
    uint32_t field_54;
    uint8_t unk_58[4];
    uint32_t unk_5C;
    NfsPtr field_60;
    uint32_t field_64_bits;
    NfsPtr field_68;
};
static_assert(sizeof(Bss_00919730) == 0x6C);
static_assert(offsetof(Bss_00919730, field_18_bits) == 0x18);
static_assert(offsetof(Bss_00919730, field_24) == 0x24);
static_assert(offsetof(Bss_00919730, field_48) == 0x48);
static_assert(offsetof(Bss_00919730, field_64_bits) == 0x64);
static_assert(sizeof(Bss_00919730) == 0x6C);
static_assert(offsetof(Bss_00919730, field_08) == 0x08);
static_assert(offsetof(Bss_00919730, field_40) == 0x40);
static_assert(offsetof(Bss_00919730, field_44) == 0x44);
static_assert(offsetof(Bss_00919730, field_60) == 0x60);
static_assert(offsetof(Bss_00919730, field_68) == 0x68);
struct __attribute__((packed)) Bss_00919CD8 {
    uint32_t unk_00;
    uint8_t unk_04[228];
    uint32_t unk_E8;
    uint8_t unk_EC[4];
};
struct __attribute__((packed)) Bss_00919E20_00 {
    NfsPtr field_00;
    uint32_t unk_04;
    uint32_t unk_08;
    uint32_t unk_0C;
    uint32_t unk_10;
    uint32_t unk_14;
    uint8_t unk_18;
    uint8_t unk_19[3];
    uint32_t unk_1C[13];
    uint32_t unk_50;
    uint32_t unk_54;
    uint32_t unk_58[6];
};
struct __attribute__((packed)) Bss_00919E20 {
    Bss_00919E20_00 field_00[5];
    uint32_t unk_230;
    uint8_t unk_234[4];
};
// Suffix of the summary copied over 0x0091C340 by 0x0054C8C8.
// 0x0054C889/0x0054C8CA copy at most 16 bytes of the name here; this
// prefix does not prove the full name capacity or a NUL terminator.
// 0x008372F0 writes at most 100 bytes at summary +0x7C (strncpy may omit NUL),
// and 0x00513CFA -> 0x00837340 bounds the text at summary +0x17C to 256.
struct __attribute__((packed)) Bss_0091C39C {
    char name_prefix[16];
    uint8_t unk_10[16];
    char text_20[100];
    uint8_t unk_84[156];
    char text_120[256];
    uint8_t unk_220[3];
};
using Bss_0091C5BF = uint8_t[1];
struct __attribute__((packed)) Group_0091C39C {
    Bss_0091C39C bss_0091C39C;
    Bss_0091C5BF bss_0091C5BF;
};
struct __attribute__((packed)) Bss_0091CA58 {
    uint8_t field_00;
    uint8_t unk_01[3];
};
struct __attribute__((packed)) Bss_0091CA90 {
    uint32_t unk_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Bss_0091CB10 {
    NfsPtr field_00;
    uint8_t unk_04[1];
};
struct __attribute__((packed)) Bss_0091CB15 {
    uint8_t unk_00;
    uint8_t unk_01[2];
};
struct __attribute__((packed)) Group_0091CB10 {
    Bss_0091CB10 bss_0091CB10;
    Bss_0091CB15 bss_0091CB15;
};
struct __attribute__((packed)) Bss_0091CB20 {
    NfsPtr field_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Bss_0091CF28 {
    uint8_t unk_00;
    uint8_t unk_01[3];
};
struct __attribute__((packed)) Bss_0091CF58 {
    uint8_t unk_00;
    uint8_t unk_01[3];
};
struct __attribute__((packed)) Bss_0091CF90 {
    NfsPtr field_00;
    uint8_t unk_04[1];
};
struct __attribute__((packed)) Bss_0091CF95 {
    uint8_t unk_00;
    uint8_t unk_01[2];
};
struct __attribute__((packed)) Group_0091CF90 {
    Bss_0091CF90 bss_0091CF90;
    Bss_0091CF95 bss_0091CF95;
};
struct __attribute__((packed)) Bss_0091D3D8 {
    uint32_t unk_00;
    float field_04;
    int32_t field_08;
    int32_t field_0C;
    int32_t field_10;
    int32_t field_14;
    int32_t field_18;
    int32_t field_1C;
    int32_t field_20;
    uint32_t unk_24;
    uint32_t field_28;
    uint32_t unk_2C[32];
};
struct __attribute__((packed)) Bss_0091E0C8 {
    NfsPtr field_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Bss_0091E148 {
    NfsPtr field_00;
    uint32_t unk_04[1023];
};
struct __attribute__((packed)) Bss_0091F1E0 {
    NfsPtr field_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Bss_0091F3FC {
    uint32_t unk_00;
    uint8_t unk_04[24];
};
struct __attribute__((packed)) Bss_0091F430_04 {
    uint32_t unk_00;
    uint32_t unk_04;
    uint32_t unk_08;
    uint32_t unk_0C;
    uint32_t unk_10;
    uint32_t unk_14;
    uint32_t unk_18;
    uint32_t unk_1C[6];
};
struct __attribute__((packed)) Bss_0091F430 {
    uint32_t unk_00;
    Bss_0091F430_04 field_04[75];
    uint32_t unk_F40;
    uint32_t unk_F44;
    uint32_t unk_F48;
    uint32_t unk_F4C;
    uint32_t unk_F50;
    uint32_t unk_F54;
    uint8_t unk_F58[1];
};
struct __attribute__((packed)) Bss_0092038A {
    uint8_t unk_00;
    uint8_t unk_01[1];
};
struct __attribute__((packed)) Bss_009205C0 {
    uint32_t field_00;
    uint8_t unk_04[28];
    float field_20;
    float field_24;
    uint32_t unk_28;
    NfsPtr field_2C;
    uint32_t field_30;
    uint32_t unk_34;
    uint8_t unk_38[2024];
};
struct __attribute__((packed)) Bss_00925888 {
    uint32_t unk_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Bss_009258EC {
    NfsPtr field_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Bss_0092590C {
    uint32_t field_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Bss_009259A4 {
    NfsPtr field_00;
    NfsPtr field_04;
};
// 0x0064C1D0/64C270 stores/reads the first shaker direction X.
struct __attribute__((packed)) Bss_00925B08 {
    NfsPtr field_00;
    // Original 65C873 loads the tail; 65C878 stores the allocated node.
    NfsPtr field_04;
};
static_assert(offsetof(Bss_00925B08, field_00) == 0);
static_assert(offsetof(Bss_00925B08, field_04) == 4);
static_assert(sizeof(Bss_00925B08) == 8);
struct __attribute__((packed)) Bss_00925B1C {
    NfsPtr field_00;
    NfsPtr field_04;
};
struct __attribute__((packed)) Bss_00925B30 {
    NfsPtr field_00;
    uint32_t unk_04[62];
    NfsPtr field_FC;
    NfsPtr field_100;
    uint32_t field_104;
    uint32_t field_108;
    uint8_t field_10C;
    uint8_t unk_10D[3];
    NfsPtr field_110;
    uint32_t field_114;
    uint32_t field_118;
    uint32_t unk_11C[132];
};
static_assert(offsetof(Bss_00925B30, field_100) == 0x100);
static_assert(offsetof(Bss_00925B30, field_104) == 0x104);
static_assert(offsetof(Bss_00925B30, field_108) == 0x108);
static_assert(offsetof(Bss_00925B30, field_10C) == 0x10C);
static_assert(offsetof(Bss_00925B30, unk_10D) == 0x10D);
static_assert(offsetof(Bss_00925B30, field_110) == 0x110);
static_assert(offsetof(Bss_00925B30, field_114) == 0x114);
static_assert(offsetof(Bss_00925B30, field_118) == 0x118);
static_assert(sizeof(Bss_00925B30) == 0x32C);
struct __attribute__((packed)) Bss_00925E70 {
    NfsPtr field_00;
    NfsPtr field_04;
    NfsPtr field_08;
    NfsPtr field_0C;
    uint8_t unk_10[4];
    uint8_t field_14;
    uint8_t unk_15[3];
    uint32_t unk_18;
    uint32_t unk_1C;
    uint32_t field_20;
};
static_assert(offsetof(Bss_00925E70, field_00) == 0x00);
static_assert(offsetof(Bss_00925E70, field_04) == 0x04);
static_assert(offsetof(Bss_00925E70, field_08) == 0x08);
static_assert(offsetof(Bss_00925E70, field_0C) == 0x0C);
static_assert(offsetof(Bss_00925E70, field_14) == 0x14);
static_assert(offsetof(Bss_00925E70, field_20) == 0x20);
static_assert(sizeof(Bss_00925E70) == 0x24);
// 0x006EA07A passes this name to StringHash32; 0x00667460 hands it to
// Joylog::AddOrGetData, which writes bytes and a trailing NUL.
// The physical storage is sixteen bytes; no writer length bound is inferred.
struct __attribute__((packed)) Bss_00926068 {
    char text[16];
};
static_assert(sizeof(Bss_00926068) == 0x10);
static_assert(offsetof(Bss_00926068, text) == 0);
struct __attribute__((packed)) Bss_009260C0 {
    uint32_t unk_00;
    uint8_t unk_04[16];
};
struct __attribute__((packed)) Bss_00926127 {
    uint8_t unk_00;
    uint8_t unk_01[1];
};
struct __attribute__((packed)) Bss_00926129 {
    uint8_t unk_00;
    uint8_t unk_01[2];
};
struct __attribute__((packed)) Group_00926124 {
    uint8_t retiredAvailabilityOverridePadding;
    uint8_t bss_00926125;
    uint8_t bss_00926126;
    Bss_00926127 bss_00926127;
    Bss_00926129 bss_00926129;
};
static_assert(sizeof(Group_00926124) == 8);
static_assert(offsetof(Group_00926124, bss_00926125) == 1);
static_assert(offsetof(Group_00926124, bss_00926126) == 2);
static_assert(offsetof(Group_00926124, bss_00926127) == 3);
static_assert(offsetof(Group_00926124, bss_00926129) == 5);
struct __attribute__((packed)) Bss_00926134 {
    uint8_t unk_00;
    uint8_t unk_01[11];
};
struct __attribute__((packed)) Bss_00926144 {
    uint32_t unk_00;
    uint8_t unk_04[8];
};
struct __attribute__((packed)) Bss_009261B0 {
    uint32_t unk_00;
    uint32_t unk_04;
};
struct __attribute__((packed)) Bss_0092C4E4 {
    uint32_t unk_00;
    NfsPtr field_04;
    uint32_t unk_08;
};
struct __attribute__((packed)) Bss_0092C598 {
    uint32_t unk_00;
    uint32_t unk_04;
};
// 0x00683550 initializes both links to self; caller 0x00887BD0 uses this head.
struct __attribute__((packed)) Bss_0092C5B8 {
    NfsPtr field_00;
    NfsPtr field_04;
};
static_assert(offsetof(Bss_0092C5B8, field_00) == 0x00);
static_assert(offsetof(Bss_0092C5B8, field_04) == 0x04);
static_assert(sizeof(Bss_0092C5B8) == 8);
struct __attribute__((packed)) Bss_0092C5C8 {
    uint32_t unk_00;
    uint32_t unk_04;
};
struct __attribute__((packed)) Bss_0092C8F8 {
    NfsPtr field_00;
    NfsPtr field_04;
    uint32_t unk_08;
    uint32_t field_0C;
    uint8_t unk_10[384];
};
// The initializer at 0x00680CC0 constructs ten 0x60-byte vector records.
// The 0x00430910 constructor writes the vtable and clears begin/capacity/size;
// the vector reserve and indexed-removal bodies use those same three words.
struct __attribute__((packed)) Bss_WordVector16 {
    NfsPtr vtable_00;
    NfsPtr field_04;
    uint32_t field_08;
    uint32_t field_0C;
};
struct __attribute__((packed)) Bss_0092D0D8 {
    NfsPtr field_00;
    NfsPtr field_04;
    uint32_t unk_08;
    uint32_t field_0C;
    uint8_t unk_10[640];
};
static_assert(sizeof(Bss_WordVector16) == 0x10);
static_assert(offsetof(Bss_WordVector16, field_04) == 0x04);
static_assert(offsetof(Bss_WordVector16, field_08) == 0x08);
static_assert(offsetof(Bss_WordVector16, field_0C) == 0x0C);
struct __attribute__((packed)) Bss_0092D938 {
    NfsPtr field_00;
    NfsPtr field_04;
    uint32_t unk_08;
    uint32_t field_0C;
    uint8_t unk_10[9184];
};
struct __attribute__((packed)) Bss_0092FD28 {
    NfsPtr field_00;
    NfsPtr field_04;
    uint32_t unk_08;
    uint32_t field_0C;
    uint8_t unk_10[32];
};
struct __attribute__((packed)) Bss_0092FD58 {
    NfsPtr field_00;
    NfsPtr field_04;
    uint32_t unk_08;
    uint32_t field_0C;
    uint8_t unk_10[32];
};
struct __attribute__((packed)) Bss_0092FD88 {
    NfsPtr field_00;
    NfsPtr field_04;
    uint32_t unk_08;
    uint32_t field_0C;
    uint8_t unk_10[8];
};
struct __attribute__((packed)) Bss_0092FDA0 {
    NfsPtr field_00;
    NfsPtr field_04;
    uint32_t unk_08;
    uint32_t field_0C;
    uint8_t unk_10[112];
};
// The constructors at 0x0067F9B0 and 0x0067FA00 initialize the two
// adjacent global vectors. Their shared helper 0x0041C080 compares +0x0C
// against +0x08, writes the requested capacity to +0x08, and counts each
// restored 8-byte record at +0x0C. The backing tail does not establish capacity.
struct __attribute__((packed)) Bss_0092FEB0 {
    NfsPtr field_00;
    NfsPtr field_04;
    uint32_t capacity_08;
    uint32_t count_0C;
    uint8_t unk_10[1280];
};
static_assert(offsetof(Bss_0092FEB0, capacity_08) == 0x08);
static_assert(offsetof(Bss_0092FEB0, count_0C) == 0x0C);
// 0x008872B0 passes this owner to 0x0067FA00, which reserves 0x28
// entries through the same helper and uses the same capacity/count words.
struct __attribute__((packed)) Bss_009303C0 {
    NfsPtr field_00;
    NfsPtr field_04;
    uint32_t capacity_08;
    uint32_t count_0C;
    uint8_t unk_10[320];
};
static_assert(offsetof(Bss_009303C0, capacity_08) == 0x08);
static_assert(offsetof(Bss_009303C0, count_0C) == 0x0C);
struct __attribute__((packed)) Bss_00930510 {
    NfsPtr field_00;
    NfsPtr field_04;
    uint32_t unk_08;
    uint32_t unk_0C;
    uint8_t unk_10[18368];
};
struct __attribute__((packed)) Bss_00934CE0 {
    NfsPtr field_00;
    NfsPtr field_04;
    uint32_t unk_08;
    uint32_t unk_0C;
    uint8_t unk_10[160];
};
struct __attribute__((packed)) Bss_00934D90 {
    uint32_t unk_00;
    uint32_t unk_04;
    uint32_t unk_08;
    uint32_t field_0C;
    uint8_t unk_10[1280];
    uint32_t unk_510;
    uint32_t unk_514;
    uint32_t unk_518;
    uint32_t field_51C;
    uint8_t unk_520[1280];
    uint32_t field_A20;
    uint8_t unk_A24[4];
};
struct __attribute__((packed)) Bss_009357B8 {
    NfsPtr field_00;
    NfsPtr field_04;
    uint32_t unk_08;
    uint32_t field_0C;
    uint8_t unk_10[640];
    uint32_t field_290;
    uint8_t unk_294[6908];
};
struct __attribute__((packed)) Bss_009377D0 {
    uint32_t field_00;
    uint8_t unk_04[32];
};
struct __attribute__((packed)) Bss_00938670 {
    uint32_t field_00;
    uint32_t unk_04;
    uint8_t unk_08[4];
};
struct __attribute__((packed)) Bss_009386C0_48 {
    uint32_t unk_00;
    uint32_t unk_04;
    uint32_t unk_08;
    uint32_t unk_0C[41];
};
struct __attribute__((packed)) Bss_009386C0 {
    uint32_t unk_00;
    uint8_t unk_04[4];
    uint32_t field_08;
    uint8_t unk_0C[60];
    Bss_009386C0_48 field_48[63];
    uint32_t unk_2B98;
    uint32_t unk_2B9C;
    uint32_t unk_2BA0;
    uint8_t unk_2BA4[100];
};
struct __attribute__((packed)) Bss_0093B2C8 {
    uint32_t unk_00;
    uint8_t unk_04[4];
    uint32_t field_08;
    uint8_t unk_0C[6140];
};
struct __attribute__((packed)) Bss_0093CC5C {
    uint32_t unk_00;
    uint32_t unk_04;
};
struct __attribute__((packed)) Bss_0093D908 {
    uint32_t unk_00;
    uint8_t unk_04[12];
};
static_assert(sizeof(Bss_0093D908) == 0x10);
using Bss_0093DC08 = uint8_t[1];
struct __attribute__((packed)) Bss_0093DC0B {
    uint8_t unk_00;
    uint8_t unk_01[256];
};
struct __attribute__((packed)) Group_0093DC08 {
    Bss_0093DC08 bss_0093DC08;
    uint8_t bss_0093DC09;
    uint8_t bss_0093DC0A;
    Bss_0093DC0B bss_0093DC0B;
};
struct __attribute__((packed)) Bss_00982910 {
    uint32_t unk_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Bss_00982918 {
    int64_t field_00;
    uint8_t unk_08[64];
};
struct __attribute__((packed)) Bss_00982AC4 {
    NfsPtr field_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Bss_00982BDC {
    NfsPtr field_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Bss_00982C08 {
    uint32_t unk_00;
    uint8_t unk_04[8];
};
struct __attribute__((packed)) Bss_00982C40 {
    uint8_t unk_00;
    uint8_t unk_01[3];
};
struct __attribute__((packed)) Bss_00982D28 {
    uint32_t unk_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Bss_009877CC {
    uint8_t field_00;
    uint8_t unk_01[3];
    uint8_t unk_04[24];
};
struct __attribute__((packed)) Bss_00987AF0 {
    NfsPtr field_00;
    NfsPtr field_04;
};
struct __attribute__((packed)) Bss_00987FC0 {
    uint32_t unk_00;
    float field_04;
    float field_08;
    uint32_t unk_0C;
    uint32_t unk_10;
    float field_14;
    float field_18;
    uint32_t unk_1C;
    uint32_t unk_20;
    float field_24;
    float field_28;
    float field_2C;
    float field_30;
    float field_34;
    float field_38;
    uint32_t unk_3C;
};
struct __attribute__((packed)) Bss_00988574 {
    uint16_t unk_00;
    uint8_t unk_02[2];
    uint32_t unk_04;
    uint8_t unk_08[60];
};
struct __attribute__((packed)) Bss_009885C8 {
    NfsPtr field_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Bss_00988E80 {
    uint32_t unk_00;
    NfsPtr field_04;
    NfsPtr field_08;
    uint32_t unk_0C;
    uint8_t field_10;
    uint8_t unk_11[1];
    uint16_t unk_12;
};
struct __attribute__((packed)) Bss_00988F20 {
    uint32_t unk_00;
    uint32_t unk_04;
    uint32_t unk_08;
    uint32_t field_0C;
    uint8_t unk_10[320];
    uint32_t unk_150;
    uint32_t unk_154;
    uint32_t unk_158;
    uint32_t field_15C;
    uint8_t unk_160[320];
    uint32_t field_2A0;
    uint8_t unk_2A4[4];
};
struct __attribute__((packed)) Bss_00989270 {
    uint32_t unk_00;
    uint32_t unk_04;
    uint32_t unk_08;
    uint32_t field_0C;
    uint8_t unk_10[1024];
    uint32_t unk_410;
    uint8_t unk_414[17340];
    uint32_t unk_47D0;
    uint32_t unk_47D4;
    uint32_t unk_47D8;
    uint32_t field_47DC;
    uint8_t unk_47E0[18368];
    uint32_t field_8FA0;
    uint8_t unk_8FA4[8];
};
struct __attribute__((packed)) Bss_00992244 {
    uint8_t unk_00;
    uint8_t unk_01[3];
};
// 0x0070D1C6/DC stores the primary/table vtable addresses at +00/+18.
// 0x008892E5 builds this cache through 0x0070D1A0. 0x0070F500
// stores the heap block, its byte count and free-memory result at +8/+C/+10.
// 0x007029C0 allocates capacity * 16 bytes for the dynamic slots at +1C;
// 0x00705980 reads the occupancy at +24. Flags +28 are a full DWORD:
// 0x0070F6A6 and 0x00710109..16 read/mask/write all four bytes.
struct __attribute__((packed)) Bss_009922C8 {
    NfsPtr field_00;
    NfsPtr field_04;
    NfsPtr field_08;
    uint32_t field_0C;
    int32_t field_10;
    NfsPtr field_14;
    NfsPtr field_18;
    NfsPtr field_1C;
    uint32_t field_20;
    uint32_t field_24;
    uint32_t field_28;
};
struct __attribute__((packed)) Bss_00992718 {
    NfsPtr field_00;
    NfsPtr field_04;
    uint32_t unk_08;
    uint32_t unk_0C;
    uint8_t unk_10[3168];
    uint32_t unk_C70;
    uint8_t unk_C74[4];
};
struct __attribute__((packed)) Bss_00993390 {
    NfsPtr field_00;
    uint32_t unk_04;
    NfsPtr field_08;
    NfsPtr field_0C;
    NfsPtr field_10;
};
struct __attribute__((packed)) Bss_009933A8 {
    uint32_t unk_00;
    NfsPtr field_04;
    NfsPtr field_08;
    NfsPtr field_0C;
    NfsPtr field_10;
};
struct __attribute__((packed)) Bss_009933BC {
    uint32_t unk_00;
    NfsPtr field_04;
    NfsPtr field_08;
    NfsPtr field_0C;
    NfsPtr field_10;
};
struct __attribute__((packed)) Bss_009933D0 {
    uint32_t unk_00;
    NfsPtr field_04;
    NfsPtr field_08;
    NfsPtr field_0C;
};
struct __attribute__((packed)) Bss_009933E0 {
    uint32_t unk_00;
    uint32_t unk_04;
    NfsPtr field_08;
    uint32_t field_0C;
};
struct __attribute__((packed)) Bss_009933F0 {
    uint32_t unk_00;
    NfsPtr field_04;
    uint32_t unk_08;
    uint32_t unk_0C;
    uint8_t unk_10[2112];
    uint32_t unk_850;
};
struct __attribute__((packed)) Bss_00993CC8 {
    NfsPtr field_00;
    uint8_t unk_04[12];
};
struct __attribute__((packed)) Bss_009A3A70 {
    uint32_t field_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Bss_009A3B48 {
    float field_00;
    uint8_t unk_04[4];
};
using Bss_009AB258 = uint8_t[2];
struct __attribute__((packed)) Group_009AB258 {
    Bss_009AB258 bss_009AB258;
    uint16_t bss_009AB25A;
};
using Bss_009AB470 = uint8_t[2];
struct __attribute__((packed)) Group_009AB470 {
    Bss_009AB470 bss_009AB470;
    uint16_t bss_009AB472;
};
struct __attribute__((packed)) Bss_009AE8B0_98 {
    uint32_t unk_00[13];
};
struct __attribute__((packed)) Bss_009AE8B0 {
    uint32_t unk_00[38];
    Bss_009AE8B0_98 field_98[5];
    uint32_t unk_19C[9];
};
using Bss_009B08B8 = uint32_t[12];
struct __attribute__((packed)) Bss_009B0904 {
    uint8_t unk_00;
    uint8_t unk_01[3];
};
struct __attribute__((packed)) Bss_009B0950 {
    NfsPtr field_00;
    uint8_t unk_04[12];
};
struct __attribute__((packed)) Bss_009B0978 {
    uint8_t unk_00;
    uint8_t unk_01[3];
};
struct __attribute__((packed)) Bss_009B09A0 {
    float field_00;
    uint8_t unk_04[12];
};
struct __attribute__((packed)) Bss_009B09F4 {
    uint32_t unk_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Bss_009B0A74 {
    uint8_t unk_00;
    uint8_t unk_01[3];
};
struct __attribute__((packed)) Bss_009B0A7C {
    NfsPtr field_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Bss_009B0BC0 {
    // The list initializer and FindHeliPoly read the intrusive head link at +0.
    NfsPtr field_00;
    NfsPtr field_04;
};
struct __attribute__((packed)) Bss_009B0C68 {
    float field_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Bss_009B0C78 {
    float field_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Bss_009B0F90 {
    NfsPtr field_00;
    NfsPtr field_04;
};
struct __attribute__((packed)) Bss_009B0FA0_80 {
    float field_00[2];
    uint32_t unk_08;
    float field_0C;
};
// A second view of the existing +0x80 storage, not a new array extent.
// 0x00735398/0x007356FC access byte +0x105. 0x00755206/0x00755236
// read/write DWORD +0x108, whose value comes from the signed _ftol result.
// 0x00741C19/2A/86/92 load/store the tick words +0xC8/+0xCC.
// 0x00755140 accesses float +0x10C; 0x00761B30 clears bytes +0x110,
// +0x118/+0x119. 0x00735960 clears +0x111/+0x112; +0x114 is a DWORD
// ticker in 0x00761B30. This view does not bound any dynamic access.
// These fields overlap the older record view and must not move its slots.
struct __attribute__((packed)) Group_009B0FA0_80 {
    uint8_t unk_00[72];
    uint32_t field_48;
    uint32_t field_4C;
    uint8_t unk_50[53];
    uint8_t field_85;
    uint8_t unk_86[2];
    int32_t field_88;
    float field_8C;
    uint8_t field_90;
    uint8_t field_91;
    uint8_t field_92;
    uint8_t unk_93;
    int32_t field_94;
    uint8_t field_98;
    uint8_t field_99;
};
struct __attribute__((packed)) Bss_009B0FA0 {
    uint32_t field_00;
    NfsPtr field_04;
    // 0x00735AD0 loads racer pointers at +8 with stride four;
    // 0x00755140 and 0x00761B30 walk exactly four slots.
    NfsPtr field_08[4];
    uint8_t field_18;
    uint8_t field_19;
    uint8_t unk_1A;
    uint8_t unk_1B[1];
    uint32_t field_1C[2];
    uint32_t unk_24;
    uint32_t field_28;
    // 0x00761B30 tests +0x2C as a byte, independently of +0x34 floats.
    uint8_t field_2C;
    uint8_t unk_2D[3];
    // 0x00735992 stores the tick DWORD; 0x007359FE forwards it to
    // 0x0045CE70, which subtracts modulo 2^32 before unsigned conversion.
    uint32_t field_30;
    float field_34[4];
    // 0x007359A5 stores a DWORD; 0x00735A35 loads it before unsigned DIV.
    uint32_t field_44;
    // 0x00741360 clears eight separate DWORDs, then byte +0x68.
    uint32_t field_48;
    uint32_t field_4C;
    uint32_t field_50;
    uint32_t field_54;
    uint32_t field_58;
    uint32_t field_5C;
    uint32_t field_60;
    uint32_t field_64;
    uint8_t field_68;
    uint8_t unk_69[3];
    // 0x00761B30 passes +0x6C/+0x70 to the timer helper and writes
    // 0xFA0/0x4E20 there; +0x7C is compared and subtracted as a DWORD.
    uint32_t field_6C;
    uint32_t field_70;
    uint32_t field_74;
    uint32_t field_78;
    uint32_t field_7C;
    union {
        Bss_009B0FA0_80 field_80[359];
        Group_009B0FA0_80 fixed_80;
    };
    uint32_t unk_16F0[2];
};
static_assert(offsetof(Bss_009B0FA0, field_08) == 0x08);
static_assert(offsetof(Bss_009B0FA0, field_19) == 0x19);
static_assert(offsetof(Bss_009B0FA0, field_30) == 0x30);
static_assert(offsetof(Bss_009B0FA0, field_34) == 0x34);
static_assert(offsetof(Bss_009B0FA0, field_44) == 0x44);
static_assert(offsetof(Bss_009B0FA0, field_48) == 0x48);
static_assert(offsetof(Bss_009B0FA0, field_68) == 0x68);
static_assert(offsetof(Bss_009B0FA0, field_6C) == 0x6C);
static_assert(offsetof(Bss_009B0FA0, field_80) == 0x80);
static_assert(offsetof(Bss_009B0FA0, fixed_80) +
              offsetof(Group_009B0FA0_80, field_85) == 0x105);
static_assert(offsetof(Bss_009B0FA0, fixed_80) +
              offsetof(Group_009B0FA0_80, field_88) == 0x108);
static_assert(offsetof(Bss_009B0FA0, field_74) == 0x74);
static_assert(offsetof(Bss_009B0FA0, fixed_80) +
              offsetof(Group_009B0FA0_80, field_48) == 0xC8);
static_assert(offsetof(Bss_009B0FA0, fixed_80) +
              offsetof(Group_009B0FA0_80, field_4C) == 0xCC);
static_assert(offsetof(Bss_009B0FA0, fixed_80) +
              offsetof(Group_009B0FA0_80, field_8C) == 0x10C);
static_assert(offsetof(Bss_009B0FA0, fixed_80) +
              offsetof(Group_009B0FA0_80, field_90) == 0x110);
static_assert(offsetof(Bss_009B0FA0, fixed_80) +
              offsetof(Group_009B0FA0_80, field_91) == 0x111);
static_assert(offsetof(Bss_009B0FA0, fixed_80) +
              offsetof(Group_009B0FA0_80, field_92) == 0x112);
static_assert(offsetof(Bss_009B0FA0, fixed_80) +
              offsetof(Group_009B0FA0_80, field_94) == 0x114);
static_assert(offsetof(Bss_009B0FA0, fixed_80) +
              offsetof(Group_009B0FA0_80, field_98) == 0x118);
static_assert(offsetof(Bss_009B0FA0, fixed_80) +
              offsetof(Group_009B0FA0_80, field_99) == 0x119);
static_assert(sizeof(Bss_009B0FA0) == 0x16F8);
struct __attribute__((packed)) Bss_009B26A8_14 {
    NfsPtr first;
    uint32_t count;
};
// 0x00756900 initializes eleven groups of three pointer/count pairs,
// from +0x14 through +0x118. 0x00756A90 selects a pair by level (0..2)
// with stride eight and stores a part pointer before incrementing its count.
// The bytes after the last pair are not covered by that constructor.
struct __attribute__((packed)) Bss_009B26A8 {
    NfsPtr next;
    NfsPtr previous;
    uint32_t table_count;
    uint32_t part_count;
    uint32_t payload_bytes;
    Bss_009B26A8_14 buckets[33];
    uint8_t unk_11C[12];
};
static_assert(sizeof(Bss_009B26A8_14) == 8);
static_assert(offsetof(Bss_009B26A8, next) == 0x00);
static_assert(offsetof(Bss_009B26A8, previous) == 0x04);
static_assert(offsetof(Bss_009B26A8, table_count) == 0x08);
static_assert(offsetof(Bss_009B26A8, part_count) == 0x0C);
static_assert(offsetof(Bss_009B26A8, payload_bytes) == 0x10);
static_assert(offsetof(Bss_009B26A8, buckets) == 0x14);
static_assert(sizeof(Bss_009B26A8) == 0x128);
struct __attribute__((packed)) Bss_009B27EC {
    NfsPtr field_00;
    NfsPtr field_04;
};
struct __attribute__((packed)) Bss_009B2BF4 {
    NfsPtr field_00;
    NfsPtr field_04;
    uint8_t unk_08[4];
};
// Original 0x0073AAA6 jumps through +0 after passing the context at +4.
// 0x00757250 initializes seven self-linked pointer pairs at +28..+5C;
// 0x0073A420 stores the two loading-mode DWORDs at +08 and +10.
// 0x0075C550 releases the counted pointer slots at +6C and the pool at +60;
// only the first slot is declared while its capacity remains unproven.
// 0x0075B7EB supplies 512-count slots at +B0 to 0x00753060, whose
// 0x00753130..0x00753143 initializes the remainder of that pointer table.
struct __attribute__((packed)) Bss_009B2C00 {
    NfsCodePtr field_00;
    NfsPtr field_04;
    uint32_t field_08;
    uint32_t field_0C;
    uint32_t field_10;
    uint32_t field_14;
    float field_18;
    uint32_t field_1C;
    uint32_t field_20;
    uint32_t field_24;
    NfsPtr field_28;
    NfsPtr field_2C;
    NfsPtr field_30;
    NfsPtr field_34;
    NfsPtr field_38;
    NfsPtr field_3C;
    NfsPtr field_40;
    NfsPtr field_44;
    NfsPtr field_48;
    NfsPtr field_4C;
    NfsPtr field_50;
    NfsPtr field_54;
    NfsPtr field_58;
    NfsPtr field_5C;
    NfsPtr field_60;
    uint32_t field_64;
    int32_t field_68;
    NfsPtr field_6C;
    uint8_t unk_70[60];
    int32_t field_AC;
    NfsPtr field_B0[512];
};
static_assert(offsetof(Bss_009B2C00, field_14) == 0x14);
static_assert(offsetof(Bss_009B2C00, field_58) == 0x58);
static_assert(offsetof(Bss_009B2C00, field_6C) == 0x6C);
static_assert(offsetof(Bss_009B2C00, field_AC) == 0xAC);
static_assert(offsetof(Bss_009B2C00, field_B0) == 0xB0);
static_assert(sizeof(Bss_009B2C00) == 0x8B0);
struct __attribute__((packed)) Bss_009B3830 {
    uint8_t field_00;
    uint8_t field_01;
    uint8_t unk_02[2];
    uint32_t unk_04[15];
};
struct __attribute__((packed)) Bss_009B40D8 {
    uint32_t field_00;
    uint8_t unk_04[4];
};
using Bss_009B40F8 = uint32_t[3];
struct __attribute__((packed)) Bss_009B41C9 {
    uint8_t unk_00;
    uint8_t unk_01[2];
};
struct __attribute__((packed)) Group_009B41C8 {
    uint8_t bss_009B41C8;
    Bss_009B41C9 bss_009B41C9;
};
struct __attribute__((packed)) Bss_009B4224 {
    uint8_t field_00;
    uint8_t unk_01[3];
};
struct __attribute__((packed)) Bss_009B441C {
    uint32_t unk_00;
    NfsCriticalSection32 critical_section;
};
using Bss_009B4438 = uint32_t[2];
struct __attribute__((packed)) Bss_009B4584 {
    uint32_t unk_00;
    uint8_t unk_04[32];
};
struct __attribute__((packed)) Bss_009B9E64 {
    uint8_t unk_00;
    uint8_t unk_01[3];
};
struct __attribute__((packed)) Bss_009B9EC0 {
    uint32_t field_00;  // Mode copied by 0x007C37C5; numeric selectors use it.
    NfsPtr field_04;
    uint32_t field_08;  // Embedded handle +0: opaque third argument copied at 0x00452388.
    NfsPtr field_0C;
    NfsPtr field_10;
    uint32_t field_14;  // Embedded handle +0xC: opaque second argument copied at 0x0045239B.
    uint8_t field_18;
    uint8_t field_19;  // High flags byte; 0x0045239E writes the WORD at handle+0x10.
    uint16_t field_1A;
    int16_t field_1C[139];  // 0x0056F2C0..0x0056F2E1: signed WORD, 139 entries.
    uint8_t unk_132[2];
    uint32_t field_134[7];  // 0x0067F861..0x0067F8F3: seven DWORD levels.
    uint32_t field_150;  // Separate bit mask (0x007B5B44/0x007B5B5C).
    float field_154[21];  // Record+0x138: 0x005762F0..0x00576313 reads 3 x 7 floats.
    uint32_t field_1A8;  // Record+0x18C: cached tuning row index (0x00565BF0).
    uint32_t field_1AC;  // Record+0x190: name hash (0x0056F3FF).
    uint8_t field_1B0;  // Record+0x194: byte sentinel (0x00581C5B).
    uint8_t unk_1B1[3];
    NfsPtr field_1B4;  // Intrusive ring next link (0x007BAB8D).
    NfsPtr field_1B8;  // The same ring's previous link (0x007B59AB).
    uint32_t field_1BC;
    NfsPtr field_1C0;
    uint32_t unk_1C4;
};
static_assert(offsetof(Bss_009B9EC0, field_00) == 0x0);
static_assert(offsetof(Bss_009B9EC0, field_08) == 0x8);
static_assert(offsetof(Bss_009B9EC0, field_0C) == 0xC);
static_assert(offsetof(Bss_009B9EC0, field_10) == 0x10);
static_assert(offsetof(Bss_009B9EC0, field_14) == 0x14);
static_assert(offsetof(Bss_009B9EC0, field_1A) == 0x1A);
static_assert(offsetof(Bss_009B9EC0, field_18) == 0x18);
static_assert(offsetof(Bss_009B9EC0, field_19) == 0x19);
static_assert(offsetof(Bss_009B9EC0, field_1C) == 0x1C);
static_assert(offsetof(Bss_009B9EC0, field_134) == 0x134);
static_assert(offsetof(Bss_009B9EC0, field_154) == 0x154);
static_assert(offsetof(Bss_009B9EC0, field_1A8) == 0x1A8);
static_assert(offsetof(Bss_009B9EC0, field_1AC) == 0x1AC);
static_assert(offsetof(Bss_009B9EC0, field_1B0) == 0x1B0);
static_assert(offsetof(Bss_009B9EC0, field_1B4) == 0x1B4);
static_assert(offsetof(Bss_009B9EC0, field_1C0) == 0x1C0);
static_assert(sizeof(Bss_009B9EC0) == 0x1C8);
struct __attribute__((packed)) Bss_009BDD58 {
    NfsPtr field_00;
    uint8_t unk_04[4];
    uint32_t unk_08;
    uint8_t unk_0C[124];
};
struct __attribute__((packed)) Data_008EB33C {
    float field_00;
    uint32_t unk_04;
};
struct __attribute__((packed)) Data_008EC4E0 {
    uint32_t unk_00;
    uint32_t unk_04;
};
// The label keeps a raw DWORD alias without rounding its 13-byte storage.
#pragma pack(push, 1)
struct __attribute__((packed)) Data_008EE320 {
    // Original 0x0047F310 stores allocated group pointers at +0..+0x0C.
    NfsPtr field_00;
    NfsPtr field_04;
    NfsPtr field_08;
    NfsPtr field_0C;
    NfsPtr field_10;
    int32_t field_14;
    int32_t field_18;
    int32_t field_1C;
    int32_t field_20;
    NfsPtr field_24;
    // Signed tests: 0x0046E760, 0x004786E0 and 0x0047B364.
    int32_t field_28;
    uint8_t unk_2C[24];
    uint32_t unk_44;
    uint8_t unk_48[8];
    float field_50;
    float field_54;
    float field_58;
    uint8_t unk_5C[4];
    // Hash result at 0x0046E2E9; 13-byte CopyN at 0x0046E2EC.
    uint32_t field_60;
    union {
        char field_64[13];
        uint32_t unk_64;
    };
    // Separate forced terminator (0x0046E2F1), not a read-span proof.
    char field_71;
    // Bit 1 of a frame flag, narrowed to a byte at 0x00482676.
    uint8_t field_72;
    uint8_t unk_73[1];
    // Original DWORD sentinel store at 0x00885019; raw bits, no signed role inferred.
    uint32_t field_74;
    uint8_t field_78;
    uint8_t unk_79[7];
};
static_assert(offsetof(Data_008EE320, field_08) == 0x08);
static_assert(offsetof(Data_008EE320, field_28) == 0x28);
static_assert(offsetof(Data_008EE320, field_60) == 0x60);
static_assert(offsetof(Data_008EE320, field_64) == 0x64);
static_assert(offsetof(Data_008EE320, field_71) == 0x71);
static_assert(offsetof(Data_008EE320, field_72) == 0x72);
static_assert(offsetof(Data_008EE320, field_74) == 0x74);
static_assert(offsetof(Data_008EE320, field_78) == 0x78);
static_assert(sizeof(Data_008EE320) == 0x80);
#pragma pack(pop)
struct __attribute__((packed)) Data_008EE3A4 {
    uint32_t unk_00;
    NfsPtr field_04;
};
struct __attribute__((packed)) Data_008EE42C {
    uint32_t unk_00;
    uint32_t unk_04;
    uint32_t unk_08;
    uint8_t unk_0C[12];
    uint32_t unk_18[8];
    uint8_t unk_38[32];
    uint32_t unk_58[4];
    uint8_t unk_68[24];
    uint32_t unk_80[2];
};
struct __attribute__((packed)) Data_008EE4D4 {
    NfsCodePtr field_00;
    uint32_t unk_04;
};
struct __attribute__((packed)) Data_008EE4E4 {
    uint8_t unk_00;
    uint8_t unk_01[3];
};
struct __attribute__((packed)) Data_008EF998 {
    uint32_t field_00;
    uint32_t unk_04[2];
    ::nfs::audio::AudioFactoryTag factoryTag;
};
static_assert(offsetof(Data_008EF998, factoryTag) == 0xc);
struct __attribute__((packed)) Data_008EFA38 {
    uint8_t unk_00;
    uint8_t unk_01[3];
};
struct __attribute__((packed)) Data_008F2260 {
    float field_00;
    uint32_t unk_04;
};
struct __attribute__((packed)) Data_008F2A28 {
    char field_00[5];
    uint8_t unk_05[7];
    uint32_t unk_0C[30];
    uint8_t unk_84[4];
};
static_assert(sizeof(Data_008F2A28) == 0x88);
// 0x005178B0 walks the 38 rows from +0x04 as string pointer/ID pairs.
struct __attribute__((packed)) Data_008F3814_Row {
    NfsPtr string;
    uint32_t id;
};
struct __attribute__((packed)) Data_008F3814 {
    uint32_t unk_00;
    Data_008F3814_Row rows[38];
};
static_assert(offsetof(Data_008F3814_Row, string) == 0x00);
static_assert(offsetof(Data_008F3814_Row, id) == 0x04);
static_assert(sizeof(Data_008F3814_Row) == 0x08);
static_assert(offsetof(Data_008F3814, rows) == 0x04);
static_assert(sizeof(Data_008F3814) == 0x134);
struct __attribute__((packed)) Data_008F3F38 {
    uint8_t unk_00;
    uint8_t unk_01[3];
    uint32_t unk_04;
};
// Physical host text prefix: Copy at 0x0078ACC5 writes BYTEs through this
// record. This view does not imply a capacity bound or a NUL invariant.
struct __attribute__((packed)) Data_008F42C8 {
    char text_prefix[32];
};
static_assert(sizeof(Data_008F42C8) == 0x20);
static_assert(offsetof(Data_008F42C8, text_prefix) == 0x00);
struct __attribute__((packed)) Data_008F42E8 {
    uint16_t unk_00;
    uint8_t unk_02[2];
};
struct __attribute__((packed)) Data_008F5F40 {
    NfsCodePtr field_00[80];
    uint32_t unk_140;
};
using Data_008F6C80 = char[0x100];
struct __attribute__((packed)) Data_008F7CF0 {
    uint32_t unk_00[14];
    NfsPtr attributeTypeHandlers[7];
    uint32_t unk_54[2];
    uint8_t unk_5C[16];
    uint32_t unk_6C[8];
    uint8_t unk_8C[32];
    uint32_t unk_AC[4];
    uint8_t unk_BC[24];
    uint32_t unk_D4[2];
};
static_assert(offsetof(Data_008F7CF0, attributeTypeHandlers) == 0x38);
static_assert(sizeof(Data_008F7CF0) == 0xdc);
struct __attribute__((packed)) Data_008F8334 {
    uint32_t unk_00;
    uint32_t unk_04;
    uint32_t unk_08;
    uint32_t unk_0C;
    uint32_t unk_10;
    uint32_t unk_14;
};
struct __attribute__((packed)) Data_008F834C {
    uint32_t unk_00;
    uint32_t unk_04;
    uint8_t unk_08[20];
    uint32_t unk_1C[2];
};
struct __attribute__((packed)) Data_008F8508 {
    float field_00;
    char field_04[17];
    uint8_t unk_15[3];
};
struct __attribute__((packed)) Data_008F8694 {
    uint32_t unk_00;
    NfsPtr field_04[3];
};
struct __attribute__((packed)) Data_008F86EC {
    uint8_t unk_00;
    uint8_t unk_01[3];
    uint32_t unk_04;
};
struct __attribute__((packed)) Data_008F870C {
    uint32_t unk_00;
    uint32_t unk_04[2];
};
using Data_008F8718 = uint8_t[4];
struct __attribute__((packed)) Data_008F876C {
    float field_00;
    uint32_t unk_04[12];
    uint32_t unk_34;
    NfsPtr field_38;
};
struct __attribute__((packed)) Data_008F87A8 {
    uint32_t unk_00;
    uint32_t unk_04;
    uint32_t unk_08;
    uint32_t unk_0C;
    uint32_t unk_10;
    uint32_t unk_14;
    NfsPtr field_18;
    uint32_t unk_1C;
    uint32_t unk_20;
    uint32_t unk_24;
    uint32_t unk_28;
    uint32_t unk_2C;
    uint32_t unk_30;
    NfsPtr field_34;
    uint32_t unk_38;
    uint32_t unk_3C;
    uint32_t unk_40;
    uint32_t unk_44;
    uint32_t unk_48;
    uint32_t unk_4C;
    NfsPtr field_50;
    uint32_t unk_54;
    uint32_t unk_58;
    uint32_t unk_5C;
    uint32_t unk_60;
    uint32_t unk_64;
    uint32_t unk_68;
    NfsPtr field_6C;
    uint32_t unk_70;
    uint32_t unk_74;
    uint32_t unk_78;
    uint32_t unk_7C;
    uint32_t unk_80;
    uint32_t unk_84;
    NfsPtr field_88;
    uint32_t unk_8C;
    uint32_t unk_90;
    uint32_t unk_94;
    uint32_t unk_98;
    uint32_t unk_9C;
    uint32_t unk_A0;
    NfsPtr field_A4;
    uint32_t unk_A8;
    uint32_t unk_AC;
    uint32_t unk_B0;
    uint32_t unk_B4;
    uint32_t unk_B8;
    uint32_t unk_BC;
    uint8_t unk_C0[4];
    uint32_t unk_C4;
    uint32_t unk_C8;
    uint32_t unk_CC;
    uint32_t unk_D0;
    uint32_t unk_D4;
    uint32_t unk_D8[2];
    uint32_t unk_E0;
    uint32_t unk_E4;
};
static_assert(sizeof(Data_008F87A8) == 0xe8);
struct __attribute__((packed)) Data_008F8DD4 {
    float field_00;
    uint32_t unk_04[2];
};
static_assert(sizeof(Data_008F8DD4) == 0xc);
// BYTE SETE/SETNE writes and zero test; not a C++ bool domain.
struct __attribute__((packed)) Data_008F9B28 {
    uint8_t field_00;
    uint8_t unk_01[3];
};
static_assert(offsetof(Data_008F9B28, field_00) == 0);
static_assert(sizeof(Data_008F9B28) == 4);
struct __attribute__((packed)) Data_008FBC8C {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Data_00901748 {
    NfsPtr field_00;
    uint32_t unk_04[2];
    uint8_t unk_0C[12];
    float field_18;
    float field_1C;
    float field_20;
    uint8_t unk_24[16];
    uint32_t unk_34;
    uint8_t unk_38[8];
    uint32_t unk_40;
    uint8_t unk_44[8];
};
struct __attribute__((packed)) Data_009017AC {
    uint32_t unk_00;
    uint32_t unk_04;
    uint32_t unk_08;
};
struct __attribute__((packed)) Data_00901828 {
    uint32_t unk_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Data_00901830 {
    uint32_t field_00;
    uint8_t unk_04[4];
    uint32_t unk_08[2];
};
struct __attribute__((packed)) Data_009018A0 {
    int32_t field_00;
    uint8_t unk_04[4];
    uint32_t unk_08;
};
struct __attribute__((packed)) Data_009032F0 {
    float field_00;
    uint32_t unk_04[6];
};
struct __attribute__((packed)) Data_00903320 {
    uint32_t unk_00;
    uint32_t unk_04;
};
struct __attribute__((packed)) Data_00903328 {
    uint32_t unk_00;
    uint32_t unk_04[9];
    uint8_t unk_28[8];
    uint32_t unk_30[9];
    uint8_t unk_54[8];
};
struct __attribute__((packed)) Data_00903554_04 {
    float field_00;
    float field_04;
    uint32_t unk_08;
    uint32_t unk_0C;
};
struct __attribute__((packed)) Data_00903554 {
    uint32_t unk_00;
    Data_00903554_04 field_04[16];
};
struct __attribute__((packed)) Data_009053C8 {
    float field_00;
    uint32_t unk_04;
};
struct __attribute__((packed)) Data_00905958 {
    uint32_t unk_00;
    uint32_t unk_04;
};
struct __attribute__((packed)) Data_0090D5E8 {
    uint8_t unk_00;
    uint8_t unk_01[3];
};
struct __attribute__((packed)) Data_0090D5EC {
    uint32_t unk_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Data_0090DA10 {
    uint8_t unk_00;
    uint8_t unk_01[3];
};
struct __attribute__((packed)) Data_0090DAC4 {
    // 0x0044CC10 installs the vtable and initializes the ring at +4.
    NfsPtr field_00;
    // 0x0044CC10 links both ring ends to this anchor; 0x0044A670 walks +4.
    NfsPtr field_04;
    // 0x0044CC10 initializes the other ring link at +8.
    NfsPtr field_08;
    // 0x0044CC10 clears +0x0C; 0x0044E3C0/0x0044FB40 read and clear it.
    NfsPtr field_0C;
};
static_assert(sizeof(Data_0090DAC4) == 16);
static_assert(offsetof(Data_0090DAC4, field_04) == 4);
static_assert(offsetof(Data_0090DAC4, field_08) == 8);
static_assert(offsetof(Data_0090DAC4, field_0C) == 12);
struct __attribute__((packed)) Data_0090DD40 {
    float field_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Rdata_00890634 {
    float field_00;
    uint32_t unk_04[4];
};
using Rdata_0089096C = SharedUnitAndBaseInterface;
struct __attribute__((packed)) Rdata_00890BF0 {
    float field_00;
    NfsCodePtr field_04;
};
struct Rdata_00890BF8 {
    float field_00;
};
struct __attribute__((packed)) Rdata_00890D20 {
    char field_00[17];
    uint8_t unk_11[3];
};
struct __attribute__((packed)) Rdata_00890D34 {
    float field_00;
    NfsCodePtr field_04;
};
struct __attribute__((packed)) Rdata_00890D44 {
    float field_00;
    char field_04[11];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_00890DD8 {
    float field_00;
    NfsCodePtr field_04[2];
};
struct __attribute__((packed)) Rdata_00890E58_00 {
    float field_00[3];
};
using Rdata_00890E58 = Rdata_00890E58_00[5];
struct __attribute__((packed)) Rdata_00890E98 {
    float field_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Rdata_00890EAC {
    float field_00;
    char field_04[13];
    uint8_t field_11;
    uint8_t field_12;
    uint8_t field_13;
    NfsCodePtr field_14;
};
struct __attribute__((packed)) Rdata_00890EC8 {
    NfsCodePtr field_00[18];
    uint32_t unk_48;
};
using Rdata_00890F18 = NfsCodePtr[29];
using Rdata_00890FC0 = char[8];
struct Rdata_00890FC8 {
    float field_00;
};
struct __attribute__((packed)) Rdata_00891120 {
    char field_00[26];
    uint8_t field_1A;
    uint8_t field_1B;
};
struct __attribute__((packed)) Rdata_00891184 {
    float field_00;
    char field_04[18];
    uint8_t unk_16[2];
};
struct __attribute__((packed)) Rdata_008911A0 {
    float field_00;
    char field_04[4];
};
using Rdata_008911A8 = char[12];
using Rdata_00891230 = char[8];
struct __attribute__((packed)) Rdata_00891238 {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_00891240 {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_0089124C {
    char field_00[14];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_008912E4 {
    char field_00[9];
    uint8_t unk_09[3];
};
using Rdata_0089157C = NfsCodePtr[12];
struct __attribute__((packed)) Rdata_008915D0 {
    char field_00[11];
    uint8_t unk_0B[1];
};
using Rdata_008915DC = char[8];
struct __attribute__((packed)) Rdata_008915E4 {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_00891660 {
    float field_00;
    char field_04[13];
    uint8_t unk_11[3];
};
struct __attribute__((packed)) Rdata_0089169C {
    char field_00[17];
    uint8_t unk_11[3];
};
struct __attribute__((packed)) Rdata_008916D8 {
    NfsCodePtr field_00[81];
    uint8_t unk_144[4];
};
using Rdata_00891820 = NfsCodePtr[36];
struct __attribute__((packed)) Rdata_008918B0 {
    char field_00[13];
    uint8_t unk_0D[3];
};
using Rdata_008918C0 = char[8];
using Rdata_008918D8 = NfsCodePtr[43];
using Rdata_00891F18 = NfsCodePtr[196];
struct __attribute__((packed)) Rdata_00892228 {
    char field_00[17];
    uint8_t unk_11[3];
};
using Rdata_0089223C = NfsCodePtr[431];
using Rdata_00892B68 = NfsCodePtr[5];
struct __attribute__((packed)) Rdata_00892B7C {
    char field_00[19];
    uint8_t field_13;
};
struct __attribute__((packed)) Rdata_00892B90 {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_00892B98 {
    char field_00[18];
    uint8_t field_12;
    uint8_t field_13;
};
struct __attribute__((packed)) Rdata_00892BB8 {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_00892E94 {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_00892EF0 {
    char field_00[15];
    uint8_t field_0F;
};
struct __attribute__((packed)) Rdata_00892FC4 {
    float field_00;
    char field_04[14];
    uint8_t unk_12[2];
};
struct __attribute__((packed)) Rdata_00892FE8 {
    char field_00[15];
    uint8_t field_0F;
};
struct Rdata_008933D4 {
    float field_00;
};
struct __attribute__((packed)) Rdata_008933DC {
    char field_00[11];
    uint8_t unk_0B[1];
};
using Rdata_008934E4 = NfsCodePtr[9];
using Rdata_00893544 = NfsCodePtr[22];
using Rdata_008936E8 = NfsCodePtr[10];
struct Rdata_00893718 {
    float field_00;
};
struct __attribute__((packed)) Rdata_00893724 {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_0089372C {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_00893734 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_0089373C {
    char field_00[19];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_00893750 {
    char field_00[19];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_00893764 {
    char field_00[19];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_00893778 {
    char field_00[19];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_008938E0 {
    double field_00;
    char field_08[32];
};
struct __attribute__((packed)) Rdata_00893980 {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_0089398C {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_00893998 {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_008939A4 {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_008939B0 {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_008939BC {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_008939C8 {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_008939D4 {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_008939E0 {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_008939EC {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_008939F8 {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_00893A04 {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_00893A10 {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_00893A1C {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_00893A28 {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_00893A34 {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_00893A40 {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_00893A4C {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_00893A58 {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_00893A64 {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_00893A70 {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_00893A7C {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_00893A88 {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_00893A94 {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_00893AA0 {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_00893AAC {
    char field_00[10];
    uint8_t unk_0A[2];
};
using Rdata_00893AB8 = char[16];
struct __attribute__((packed)) Rdata_00893AD0 {
    char field_00[12];
    NfsCodePtr field_0C[2];
};
struct __attribute__((packed)) Rdata_00893B40 {
    char field_00[5];
    uint8_t unk_05[3];
};
using Rdata_00893C2C = NfsCodePtr[17];
struct __attribute__((packed)) Rdata_00893CCC {
    char field_00[19];
    uint8_t field_13;
    uint8_t field_14;
    uint8_t field_15;
    uint8_t field_16;
    uint8_t field_17;
    uint8_t field_18[4];
    NfsCodePtr field_1C;
};
struct __attribute__((packed)) Rdata_008941C8 {
    char field_00[7];
    uint8_t unk_07[1];
};
using Rdata_00894264 = NfsCodePtr[8];
struct __attribute__((packed)) Rdata_00894594 {
    float field_00;
    uint32_t unk_04[7];
};
struct __attribute__((packed)) Rdata_00894820 {
    float field_00;
    uint32_t unk_04;
    uint8_t unk_08[8];
    uint32_t unk_10[43];
    uint8_t unk_BC[3];
};
struct __attribute__((packed)) Rdata_008948DF {
    char field_00[22];
    uint8_t unk_16[3];
};
struct __attribute__((packed)) Group_00894820 {
    Rdata_00894820 rdata_00894820;
    Rdata_008948DF rdata_008948DF;
};
struct __attribute__((packed)) Rdata_00894940 {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_00894958 {
    float field_00;
    char field_04[10];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_00894968 {
    float field_00;
    NfsCodePtr field_04[9];
};
struct __attribute__((packed)) Rdata_00894AE4 {
    float field_00;
    char field_04[16];
};
struct __attribute__((packed)) Rdata_00894B18 {
    float field_00;
    char field_04[4];
};
struct __attribute__((packed)) Rdata_00894B20 {
    char field_00[11];
    uint8_t unk_0B[1];
};
using Rdata_00894B74 = NfsCodePtr[39];
struct __attribute__((packed)) Rdata_00894C1C {
    float field_00;
    char field_04[14];
    uint8_t field_12;
    uint8_t field_13;
};
struct __attribute__((packed)) Rdata_00894C34 {
    float field_00;
    NfsCodePtr field_04[14];
};
using Rdata_00894C84 = NfsCodePtr[14];
using Rdata_00894CBC = char[12];
struct __attribute__((packed)) Rdata_00894D58 {
    float field_00;
    uint8_t unk_04[4];
};
using Rdata_00894E00 = NfsCodePtr[54];
struct __attribute__((packed)) Rdata_00894FE8 {
    char field_00[17];
    uint8_t field_11;
    uint8_t field_12;
    uint8_t field_13;
};
struct __attribute__((packed)) Rdata_00895018 {
    float field_00;
    char field_04[9];
    uint8_t unk_0D[3];
};
using Rdata_008950CC = NfsCodePtr[14];
using Rdata_00895120 = NfsCodePtr[51];
using Rdata_00895204 = NfsCodePtr[9];
struct __attribute__((packed)) Rdata_00895228 {
    char field_00[14];
    uint8_t field_0E;
    uint8_t field_0F;
};
struct __attribute__((packed)) Rdata_00895298 {
    float field_00;
    NfsCodePtr field_04[12];
};
struct __attribute__((packed)) Rdata_008952E0 {
    char field_00[13];
    uint8_t unk_0D[3];
    NfsCodePtr field_10;
};
struct __attribute__((packed)) Rdata_00895310 {
    char field_00[18];
    uint8_t unk_12[2];
};
struct __attribute__((packed)) Rdata_008953C4 {
    uint8_t field_00;
    uint8_t field_01;
    uint8_t unk_02[2];
};
struct __attribute__((packed)) Rdata_008953EC {
    float field_00;
    uint32_t unk_04;
};
struct __attribute__((packed)) Rdata_008953F4 {
    float field_00;
    uint32_t unk_04;
    NfsCodePtr field_08;
};
struct __attribute__((packed)) Rdata_00895400 {
    float field_00;
    NfsCodePtr field_04;
};
struct __attribute__((packed)) Rdata_008954F8 {
    float field_00;
    uint32_t unk_04;
};
struct __attribute__((packed)) Rdata_0089551C {
    float field_00;
    NfsCodePtr field_04;
    uint8_t unk_08[4];
};
using Rdata_00895528 = NfsCodePtr[30];
struct __attribute__((packed)) Rdata_008957C8 {
    NfsCodePtr field_00[19];
    uint8_t unk_4C[4];
};
struct __attribute__((packed)) Rdata_00895818 {
    NfsCodePtr field_00[19];
    uint8_t unk_4C[4];
};
using Rdata_00895908 = NfsCodePtr[55];
struct __attribute__((packed)) Rdata_00895B20 {
    NfsCodePtr field_00[35];
    uint8_t unk_8C[4];
};
using Rdata_00895C00 = NfsCodePtr[16];
using Rdata_00895C98 = NfsCodePtr[67];
using Rdata_008967E4 = NfsCodePtr[7];
struct __attribute__((packed)) Rdata_008969B0 {
    char field_00[6];
    uint8_t unk_06[2];
    NfsCodePtr field_08;
};
struct __attribute__((packed)) Rdata_008969BC {
    float field_00;
    char field_04[12];
    uint32_t unk_10;
};
struct __attribute__((packed)) Rdata_00896AD4 {
    char field_00[13];
    uint8_t unk_0D[3];
    NfsCodePtr field_10[2];
};
struct __attribute__((packed)) Rdata_00896E78 {
    char field_00[11];
    uint8_t unk_0B[1];
};
using Rdata_008970CC = float;
struct __attribute__((packed)) Rdata_008970F0 {
    float field_00;
    uint8_t unk_04[4];
};
using Rdata_00897188 = float;
using Rdata_008971A8 = char[24];
using Rdata_008971C0 = char[20];
struct __attribute__((packed)) Rdata_008971D4 {
    char field_00[17];
    uint8_t field_11;
    uint8_t field_12;
    uint8_t field_13;
};
struct __attribute__((packed)) Rdata_008971E8 {
    char field_00[21];
    uint8_t field_15;
    uint8_t field_16;
    uint8_t field_17;
};
struct __attribute__((packed)) Rdata_00897200 {
    char field_00[15];
    uint8_t field_0F;
};
struct __attribute__((packed)) Rdata_00897210 {
    char field_00[21];
    uint8_t field_15;
    uint8_t field_16;
    uint8_t field_17;
};
struct __attribute__((packed)) Rdata_00897228 {
    char field_00[30];
    uint8_t field_1E;
    uint8_t field_1F;
};
struct __attribute__((packed)) Rdata_00897284 {
    char field_00[19];
    uint8_t field_13;
};
struct __attribute__((packed)) Rdata_00897318 {
    char field_00[18];
    uint8_t field_12;
    uint8_t field_13;
};
struct __attribute__((packed)) Rdata_0089732C {
    char field_00[15];
    uint8_t field_0F;
};
struct __attribute__((packed)) Rdata_00897354 {
    char field_00[22];
    uint8_t field_16;
    uint8_t field_17;
};
struct __attribute__((packed)) Rdata_0089736C {
    char field_00[17];
    uint8_t field_11;
    uint8_t field_12;
    uint8_t field_13;
};
struct __attribute__((packed)) Rdata_00897380 {
    char field_00[19];
    uint8_t field_13;
};
struct __attribute__((packed)) Rdata_00897394 {
    char field_00[29];
    uint8_t field_1D;
    uint8_t field_1E;
    uint8_t field_1F;
};
struct __attribute__((packed)) Rdata_008973B4 {
    char field_00[19];
    uint8_t field_13;
};
struct __attribute__((packed)) Rdata_008973E0 {
    char field_00[17];
    uint8_t field_11;
    uint8_t field_12;
    uint8_t field_13;
};
using Rdata_008973F4 = char[16];
struct __attribute__((packed)) Rdata_00897404 {
    char field_00[15];
    uint8_t field_0F;
};
using Rdata_00897414 = char[12];
struct __attribute__((packed)) Rdata_00897420 {
    char field_00[22];
    uint8_t field_16;
    uint8_t field_17;
};
struct __attribute__((packed)) Rdata_00897450 {
    char field_00[18];
    uint8_t field_12;
    uint8_t field_13;
};
struct __attribute__((packed)) Rdata_00897464 {
    char field_00[15];
    uint8_t field_0F;
};
using Rdata_00897764 = NfsCodePtr[34];
using Rdata_00897A04 = char[8];
struct __attribute__((packed)) Rdata_00897E08 {
    float field_00;
    uint32_t unk_04;
};
struct __attribute__((packed)) Rdata_00898760 {
    float field_00;
};
struct __attribute__((packed)) Rdata_008987A8 {
    double field_00;
};
struct __attribute__((packed)) Rdata_00898858 {
    float field_00;
    char field_04[5];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_00898864 {
    float field_00;
};
struct __attribute__((packed)) Rdata_00898A54 {
    char field_00[14];
    uint8_t unk_0E[1];
    uint8_t unk_0F;
};
struct __attribute__((packed)) Rdata_00898A64 {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_00898A7C {
    char field_00[11];
    uint8_t unk_0B[1];
};
using Rdata_00898DB0 = char[8];
struct __attribute__((packed)) Rdata_00898DC8 {
    double field_00;
};
struct __attribute__((packed)) Rdata_0089906C {
    float field_00;
    char field_04[16];
};
using Rdata_00899100 = float;
struct __attribute__((packed)) Rdata_00899200 {
    NfsCodePtr field_00[191];
    uint8_t unk_2FC[4];
};
struct __attribute__((packed)) Rdata_00899500 {
    NfsCodePtr field_00[49];
    uint8_t unk_C4[4];
};
struct __attribute__((packed)) Rdata_00899654 {
    char field_00[14];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_00899664 {
    NfsCodePtr field_00[302];
    uint8_t unk_4B8[4];
};
struct __attribute__((packed)) Rdata_00899B60 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_00899B70 {
    char field_00[11];
    uint8_t unk_0B[5];
};
using Rdata_00899C94 = float;
struct __attribute__((packed)) Rdata_00899CA8 {
    char field_00[7];
    uint8_t field_07;
};
struct __attribute__((packed)) Rdata_00899D24 {
    float field_00;
};
struct __attribute__((packed)) Rdata_00899D40 {
    char field_00[19];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_00899D6C {
    float field_00;
    char field_04[20];
};
struct __attribute__((packed)) Rdata_00899DDC {
    float field_00;
    char field_04[14];
    uint8_t unk_12[2];
};
struct __attribute__((packed)) Rdata_00899E10 {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_0089A7A0 {
    char field_00[22];
    uint8_t unk_16[2];
};
struct __attribute__((packed)) Rdata_0089A7B8 {
    char field_00[22];
    uint8_t unk_16[2];
};
struct __attribute__((packed)) Rdata_0089A7D0 {
    char field_00[22];
    uint8_t unk_16[2];
};
struct __attribute__((packed)) Rdata_0089A7E8 {
    char field_00[22];
    uint8_t unk_16[2];
};
struct __attribute__((packed)) Rdata_0089A800 {
    char field_00[22];
    uint8_t unk_16[2];
};
using Rdata_0089A818 = char[28];
struct __attribute__((packed)) Rdata_0089A834 {
    char field_00[22];
    uint8_t unk_16[2];
};
struct __attribute__((packed)) Rdata_0089A84C {
    char field_00[23];
    uint8_t unk_17[1];
};
struct __attribute__((packed)) Rdata_0089A864 {
    char field_00[23];
    uint8_t unk_17[1];
};
struct __attribute__((packed)) Rdata_0089A87C {
    char field_00[22];
    uint8_t unk_16[2];
};
struct __attribute__((packed)) Rdata_0089A894 {
    char field_00[29];
    uint8_t unk_1D[3];
};
struct __attribute__((packed)) Rdata_0089A8B4 {
    char field_00[22];
    uint8_t unk_16[2];
};
struct __attribute__((packed)) Rdata_0089A8CC {
    char field_00[23];
    uint8_t unk_17[1];
};
using Rdata_0089A8E4 = char[20];
using Rdata_0089A8F8 = char[20];
using Rdata_0089A90C = char[20];
using Rdata_0089A920 = char[20];
using Rdata_0089A934 = char[20];
using Rdata_0089A948 = char[20];
using Rdata_0089A95C = char[20];
using Rdata_0089A970 = char[20];
using Rdata_0089A984 = char[20];
using Rdata_0089A998 = char[20];
using Rdata_0089A9AC = char[20];
using Rdata_0089A9C0 = char[20];
using Rdata_0089A9D4 = char[20];
using Rdata_0089A9E8 = char[20];
using Rdata_0089A9FC = char[20];
struct __attribute__((packed)) Rdata_0089AA1C {
    char field_00[26];
    uint8_t unk_1A[2];
};
using Rdata_0089AA38 = char[24];
struct __attribute__((packed)) Rdata_0089AA50 {
    char field_00[23];
    uint8_t unk_17[1];
};
struct __attribute__((packed)) Rdata_0089AA68 {
    char field_00[26];
    uint8_t unk_1A[2];
};
struct __attribute__((packed)) Rdata_0089AA84 {
    char field_00[23];
    uint8_t unk_17[1];
};
struct __attribute__((packed)) Rdata_0089AA9C {
    char field_00[19];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_0089AAB0 {
    char field_00[14];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_0089AAC0 {
    char field_00[21];
    uint8_t unk_15[2];
    uint8_t unk_17;
};
struct __attribute__((packed)) Rdata_0089AAD8 {
    char field_00[21];
    uint8_t unk_15[3];
};
struct __attribute__((packed)) Rdata_0089AC80 {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_0089AE20 {
    char field_00[16];
    uint32_t unk_10[2];
};
using Rdata_0089B018 = char[16];
struct __attribute__((packed)) Rdata_0089B028 {
    char field_00[17];
    uint8_t unk_11[3];
    uint32_t unk_14[2];
};
struct __attribute__((packed)) Rdata_0089B0C8 {
    char field_00[7];
    uint8_t field_07;
};
struct __attribute__((packed)) Rdata_0089B340 {
    char field_00[10];
    uint8_t unk_0A[2];
    NfsCodePtr field_0C;
    uint8_t field_10;
    uint8_t field_11;
    uint8_t unk_12[2];
};
struct __attribute__((packed)) Rdata_0089B378 {
    NfsCodePtr field_00[8];
    uint32_t unk_20;
};
struct __attribute__((packed)) Rdata_0089B628 {
    char field_00[19];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_0089B63C {
    char field_00[19];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_0089B650 {
    char field_00[14];
    uint8_t unk_0E[2];
};
using Rdata_0089B6D8 = uint32_t[2];
struct __attribute__((packed)) Rdata_0089C2BC {
    NfsCodePtr field_00[5];
    uint32_t unk_14;
};
struct __attribute__((packed)) Rdata_0089D1F0 {
    char field_00[17];
    uint8_t unk_11[3];
};
struct __attribute__((packed)) Rdata_0089D5A0 {
    char field_00[18];
    uint8_t field_12;
    uint8_t field_13;
};
struct __attribute__((packed)) Rdata_0089D5B4 {
    char field_00[7];
    uint8_t field_07;
};
struct __attribute__((packed)) Rdata_0089D5BC {
    char field_00[25];
    uint8_t field_19;
    uint8_t field_1A;
    uint8_t field_1B;
};
struct __attribute__((packed)) Rdata_0089D5D8 {
    char field_00[14];
    uint8_t field_0E;
    uint8_t field_0F;
};
struct __attribute__((packed)) Rdata_0089D5E8 {
    char field_00[29];
    uint8_t field_1D;
    uint8_t field_1E;
    uint8_t field_1F;
};
struct __attribute__((packed)) Rdata_0089D608 {
    char field_00[18];
    uint8_t field_12;
    uint8_t field_13;
};
struct __attribute__((packed)) Rdata_0089D61C {
    char field_00[26];
    uint8_t field_1A;
    uint8_t field_1B;
};
struct __attribute__((packed)) Rdata_0089D638 {
    char field_00[15];
    uint8_t field_0F;
};
struct __attribute__((packed)) Rdata_0089D648 {
    char field_00[29];
    uint8_t field_1D;
    uint8_t field_1E;
    uint8_t field_1F;
};
struct __attribute__((packed)) Rdata_0089D668 {
    char field_00[30];
    uint8_t field_1E;
    uint8_t field_1F;
};
using Rdata_0089D688 = char[24];
struct __attribute__((packed)) Rdata_0089D6A0 {
    char field_00[25];
    uint8_t field_19;
    uint8_t field_1A;
    uint8_t field_1B;
};
struct __attribute__((packed)) Rdata_0089D6BC {
    char field_00[14];
    uint8_t field_0E;
    uint8_t field_0F;
};
struct __attribute__((packed)) Rdata_0089D6CC {
    char field_00[26];
    uint8_t field_1A;
    uint8_t field_1B;
};
struct __attribute__((packed)) Rdata_0089D748 {
    char field_00[25];
    uint8_t unk_19[3];
    uint32_t unk_1C;
};
struct __attribute__((packed)) Rdata_0089D8D4 {
    float field_00;
    char field_04[15];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_0089D998 {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_0089DA48 {
    char field_00[5];
    uint8_t unk_05[3];
};
using Rdata_0089DB64 = NfsCodePtr[8];
struct __attribute__((packed)) Rdata_0089DB94 {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_0089DCC8 {
    float field_00;
    uint8_t field_04;
    uint8_t unk_05;
    uint8_t unk_06[2];
    uint8_t field_08;
    uint8_t field_09;
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_0089DD80 {
    char field_00[31];
    uint8_t unk_1F[1];
    uint8_t field_20;
    uint8_t unk_21;
    uint8_t unk_22[2];
};
struct __attribute__((packed)) Rdata_0089DDE4 {
    char field_00[9];
    uint8_t unk_09[3];
    uint32_t unk_0C;
};
struct __attribute__((packed)) Rdata_0089E17C {
    char field_00[22];
    uint8_t unk_16[2];
};
struct __attribute__((packed)) Rdata_0089E228 {
    char field_00[6];
    uint8_t unk_06[2];
    NfsCodePtr field_08;
};
using Rdata_0089E264 = char[12];
using Rdata_0089E270 = char[12];
struct __attribute__((packed)) Rdata_0089E2C4 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_0089E2CC {
    char field_00[12];
    uint32_t unk_0C;
    NfsCodePtr field_10[3];
};
struct __attribute__((packed)) Rdata_0089E38C {
    char field_00[5];
    uint8_t unk_05[3];
    uint32_t unk_08;
};
struct __attribute__((packed)) Rdata_0089E3A8 {
    char field_00[27];
    uint8_t unk_1B[1];
};
struct __attribute__((packed)) Rdata_0089E778 {
    char field_00[21];
    uint8_t unk_15[3];
};
struct __attribute__((packed)) Rdata_0089E808 {
    char field_00[22];
    uint8_t unk_16[2];
};
struct __attribute__((packed)) Rdata_0089E98C {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_0089E994 {
    char field_00[9];
    uint8_t unk_09[3];
};
using Rdata_0089E9A8 = char[8];
struct __attribute__((packed)) Rdata_0089E9B0 {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_0089E9B8 {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_0089E9C0 {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_0089E9C8 {
    char field_00[7];
    uint8_t unk_07[1];
};
using Rdata_0089E9D0 = char[8];
struct __attribute__((packed)) Rdata_0089E9D8 {
    char field_00[7];
    uint8_t unk_07[1];
};
using Rdata_0089E9E0 = char[12];
struct __attribute__((packed)) Rdata_0089EB60 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_0089EBF8 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_0089F018 {
    char field_00[17];
    uint8_t unk_11[3];
};
struct __attribute__((packed)) Rdata_0089F1C0 {
    char field_00[18];
    uint8_t unk_12[2];
};
struct __attribute__((packed)) Rdata_0089F6FC {
    uint8_t field_00;
    uint8_t unk_01[3];
    uint32_t unk_04;
};
struct __attribute__((packed)) Rdata_0089FC00 {
    char field_00[17];
    uint8_t unk_11[3];
};
struct __attribute__((packed)) Rdata_008A0488 {
    char field_00[7];
    uint8_t field_07;
};
struct __attribute__((packed)) Rdata_008A0498 {
    char field_00[8];
    uint8_t field_08;
    uint8_t field_09;
    uint8_t field_0A;
    uint8_t field_0B;
};
struct __attribute__((packed)) Rdata_008A04F0 {
    float field_00;
    uint32_t unk_04;
    uint32_t unk_08;
    uint32_t unk_0C;
};
struct __attribute__((packed)) Rdata_008A051C {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008A0534 {
    float field_00;
    char field_04[16];
};
struct __attribute__((packed)) Rdata_008A055C {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_008A05C4 {
    float field_00;
    char field_04[8];
};
using Rdata_008A06D4 = char[8];
struct __attribute__((packed)) Rdata_008A06FC {
    char field_00[7];
    uint8_t field_07;
};
struct __attribute__((packed)) Rdata_008A0D64 {
    float field_00;
    char field_04[9];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_008A0D78 {
    float field_00;
    char field_04[3];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_008A0DA4 {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_008A0DAC {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008A0DBC {
    float field_00;
    char field_04[19];
    uint8_t unk_17[1];
};
struct __attribute__((packed)) Rdata_008A0E9C {
    float field_00;
    char field_04[15];
    uint8_t unk_13[1];
};
using Rdata_008A0EC4 = char[8];
struct __attribute__((packed)) Rdata_008A1044 {
    char field_00[17];
    uint8_t unk_11[3];
};
struct __attribute__((packed)) Rdata_008A1584 {
    char field_00[9];
    uint8_t field_09;
    uint8_t field_0A;
    uint8_t field_0B;
    NfsCodePtr field_0C[3];
};
struct __attribute__((packed)) Rdata_008A17C8 {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_008A1DC0 {
    char field_00[6];
    uint8_t unk_06[2];
};
using Rdata_008A1E80 = NfsCodePtr[14];
struct __attribute__((packed)) Rdata_008A26E0 {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_008A2784 {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_008A2790 {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_008A2EF0 {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_008A2FDC {
    uint32_t unk_00;
    uint32_t unk_04;
    uint8_t unk_08[12];
    uint32_t unk_14;
    uint8_t unk_18[12];
    uint32_t unk_24;
    uint8_t unk_28[36];
};
struct __attribute__((packed)) Rdata_008A3028 {
    uint32_t unk_00;
    uint32_t unk_04;
    uint32_t unk_08;
    uint8_t unk_0C[4];
    uint32_t unk_10;
    uint32_t unk_14;
    uint32_t unk_18;
    uint8_t unk_1C[4];
    uint32_t unk_20;
    uint32_t unk_24;
    uint32_t unk_28;
    uint8_t unk_2C[16];
    uint32_t unk_3C;
    uint8_t unk_40[64];
};
struct __attribute__((packed)) Rdata_008A3878 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008A3A3C {
    char field_00[17];
    uint8_t unk_11;
    uint8_t unk_12;
    uint8_t unk_13;
};
struct __attribute__((packed)) Rdata_008A3A7C {
    char field_00[7];
    uint8_t unk_07[1];
    NfsCodePtr field_08[2];
};
struct __attribute__((packed)) Rdata_008A3A8C {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_008A3AD0 {
    char field_00[14];
    uint8_t unk_0E[2];
    NfsCodePtr field_10[2];
};
struct __attribute__((packed)) Rdata_008A3AE8 {
    char field_00[5];
    uint8_t unk_05[3];
};
using Rdata_008A3FB4 = char[8];
struct __attribute__((packed)) Rdata_008A4750 {
    char field_00[9];
    uint8_t unk_09[2];
    uint8_t field_0B;
};
struct __attribute__((packed)) Rdata_008A475C {
    char field_00[19];
    uint8_t field_13;
};
struct __attribute__((packed)) Rdata_008A47F8 {
    char field_00[28];
    uint8_t unk_1C[3];
    uint8_t field_1F[5];
};
struct __attribute__((packed)) Rdata_008A535C {
    char field_00[9];
    uint8_t unk_09[2];
    uint8_t field_0B;
};
struct __attribute__((packed)) Rdata_008A53BC {
    float field_00;
    uint32_t unk_04;
    NfsPtr field_08[8];
    uint32_t unk_28[13];
};
using Rdata_008A56BC = char[12];
struct __attribute__((packed)) Rdata_008A56C8 {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_008A56D4 {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_008A56E0 {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_008A56EC {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_008A56F8 {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_008A5704 {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_008A5710 {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_008A571C {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_008A5728 {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_008A5734 {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_008A5740 {
    char field_00[11];
    uint8_t unk_0B[1];
};
using Rdata_008A574C = char[8];
struct __attribute__((packed)) Rdata_008A5754 {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_008A5760 {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_008A576C {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_008A5778 {
    char field_00[10];
    uint8_t unk_0A[2];
};
using Rdata_008A5784 = char[12];
struct __attribute__((packed)) Rdata_008A5790 {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_008A579C {
    char field_00[15];
    uint8_t unk_0F[1];
};
using Rdata_008A57AC = char[8];
using Rdata_008A57B4 = char[8];
using Rdata_008A57BC = char[12];
using Rdata_008A57C8 = char[12];
struct __attribute__((packed)) Rdata_008A57D4 {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_008A57E0 {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_008A57EC {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_008A57F4 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008A57FC {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008A5804 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008A580C {
    char field_00[5];
    uint8_t unk_05[3];
};
using Rdata_008A5814 = char[28];
struct __attribute__((packed)) Rdata_008A5830 {
    char field_00[23];
    uint8_t unk_17[1];
};
struct __attribute__((packed)) Rdata_008A5848 {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_008A5858 {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_008A5868 {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_008A5878 {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_008A5888 {
    char field_00[13];
    uint8_t unk_0D[3];
};
using Rdata_008A5898 = char[16];
using Rdata_008A58A8 = char[16];
using Rdata_008A58B8 = char[16];
struct __attribute__((packed)) Rdata_008A58C8 {
    char field_00[17];
    uint8_t unk_11[3];
};
struct __attribute__((packed)) Rdata_008A58DC {
    char field_00[17];
    uint8_t unk_11[3];
};
struct __attribute__((packed)) Rdata_008A58F0 {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_008A5900 {
    char field_00[19];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_008A5914 {
    char field_00[19];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_008A5928 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008A5930 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008A5938 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008A5940 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008A5948 {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_008A5958 {
    char field_00[13];
    uint8_t unk_0D[3];
};
using Rdata_008A5968 = char[16];
struct __attribute__((packed)) Rdata_008A5978 {
    char field_00[15];
    uint8_t unk_0F[1];
};
using Rdata_008A5988 = char[20];
using Rdata_008A599C = char[20];
struct __attribute__((packed)) Rdata_008A59B0 {
    char field_00[18];
    uint8_t unk_12[2];
};
struct __attribute__((packed)) Rdata_008A59C4 {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_008A59D4 {
    char field_00[18];
    uint8_t unk_12[2];
};
using Rdata_008A59E8 = char[20];
struct __attribute__((packed)) Rdata_008A59FC {
    char field_00[22];
    uint8_t unk_16[2];
};
using Rdata_008A5A14 = char[16];
using Rdata_008A5A24 = char[24];
struct __attribute__((packed)) Rdata_008A5A3C {
    char field_00[22];
    uint8_t unk_16[2];
};
struct __attribute__((packed)) Rdata_008A5A54 {
    char field_00[23];
    uint8_t unk_17[1];
};
struct __attribute__((packed)) Rdata_008A5A6C {
    char field_00[22];
    uint8_t unk_16[2];
};
struct __attribute__((packed)) Rdata_008A5A84 {
    char field_00[18];
    uint8_t unk_12[2];
};
using Rdata_008A5A98 = char[16];
struct __attribute__((packed)) Rdata_008A6244 {
    char field_00[19];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_008A6258 {
    char field_00[18];
    uint8_t unk_12[2];
};
using Rdata_008A626C = char[20];
struct __attribute__((packed)) Rdata_008A6280 {
    char field_00[19];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_008A6294 {
    char field_00[19];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_008A62A8 {
    char field_00[23];
    uint8_t unk_17[1];
};
struct __attribute__((packed)) Rdata_008A62C0 {
    char field_00[23];
    uint8_t unk_17[1];
};
using Rdata_008A66F8 = NfsCodePtr[4];
using Rdata_008A6738 = NfsCodePtr[6];
struct __attribute__((packed)) Rdata_008A67FC {
    char field_00[10];
    uint8_t unk_0A[2];
    NfsCodePtr field_0C[2];
};
struct __attribute__((packed)) Rdata_008A6810 {
    char field_00[16];
    NfsCodePtr field_10[2];
};
struct __attribute__((packed)) Rdata_008A6834 {
    char field_00[14];
    uint8_t unk_0E[2];
    NfsCodePtr field_10[2];
};
struct __attribute__((packed)) Rdata_008A6864 {
    char field_00[13];
    uint8_t unk_0D[3];
    NfsCodePtr field_10[2];
};
struct __attribute__((packed)) Rdata_008A687C {
    char field_00[17];
    uint8_t unk_11[3];
    NfsCodePtr field_14[2];
};
struct __attribute__((packed)) Rdata_008A68C0 {
    char field_00[11];
    uint8_t unk_0B[1];
    NfsCodePtr field_0C[2];
};
struct __attribute__((packed)) Rdata_008A68D4 {
    char field_00[17];
    uint8_t unk_11[3];
    NfsCodePtr field_14[2];
};
struct __attribute__((packed)) Rdata_008A68F0 {
    char field_00[19];
    uint8_t unk_13[1];
    NfsCodePtr field_14[2];
};
struct __attribute__((packed)) Rdata_008A690C {
    char field_00[13];
    uint8_t unk_0D[3];
    NfsCodePtr field_10[2];
};
struct __attribute__((packed)) Rdata_008A6948 {
    char field_00[13];
    uint8_t unk_0D[3];
    NfsCodePtr field_10[2];
};
struct __attribute__((packed)) Rdata_008A6960 {
    char field_00[17];
    uint8_t unk_11[3];
    NfsCodePtr field_14[2];
};
struct __attribute__((packed)) Rdata_008A69F8 {
    char field_00[20];
    NfsCodePtr field_14[2];
};
using Rdata_008A6A7C = char[16];
struct __attribute__((packed)) Rdata_008A6AE8 {
    char field_00[16];
    NfsCodePtr field_10[2];
};
struct __attribute__((packed)) Rdata_008A6B64 {
    char field_00[10];
    uint8_t unk_0A[2];
    NfsCodePtr field_0C[2];
};
struct __attribute__((packed)) Rdata_008A6B78 {
    char field_00[23];
    uint8_t unk_17[1];
    NfsCodePtr field_18[2];
};
using Rdata_008A6BF8 = NfsCodePtr[15];
struct __attribute__((packed)) Rdata_008A6CF0 {
    char field_00[18];
    uint8_t unk_12[2];
    NfsCodePtr field_14[2];
};
struct __attribute__((packed)) Rdata_008A6D60 {
    char field_00[13];
    uint8_t unk_0D[3];
    NfsCodePtr field_10[2];
};
struct __attribute__((packed)) Rdata_008A6D90 {
    char field_00[20];
    NfsCodePtr field_14[2];
};
struct __attribute__((packed)) Rdata_008A6DAC {
    char field_00[11];
    uint8_t unk_0B[1];
    NfsCodePtr field_0C[2];
};
struct __attribute__((packed)) Rdata_008A6DD4 {
    char field_00[15];
    uint8_t unk_0F[1];
    NfsCodePtr field_10[2];
};
struct __attribute__((packed)) Rdata_008A6E00 {
    char field_00[17];
    uint8_t unk_11[3];
    NfsCodePtr field_14[2];
};
struct __attribute__((packed)) Rdata_008A6E1C {
    char field_00[10];
    uint8_t unk_0A[2];
    NfsCodePtr field_0C[2];
};
struct __attribute__((packed)) Rdata_008A6E54 {
    char field_00[7];
    uint8_t unk_07[1];
    NfsCodePtr field_08[2];
};
struct __attribute__((packed)) Rdata_008A6F18 {
    char field_00[14];
    uint8_t unk_0E[2];
    NfsCodePtr field_10[2];
};
struct __attribute__((packed)) Rdata_008A6F30 {
    char field_00[11];
    uint8_t unk_0B[1];
    NfsCodePtr field_0C[2];
};
struct __attribute__((packed)) Rdata_008A6F44 {
    char field_00[11];
    uint8_t unk_0B[1];
    NfsCodePtr field_0C[2];
};
struct __attribute__((packed)) Rdata_008A6F84 {
    char field_00[11];
    uint8_t unk_0B[1];
    NfsCodePtr field_0C[2];
};
struct __attribute__((packed)) Rdata_008A6FB8 {
    char field_00[10];
    uint8_t unk_0A[2];
    NfsCodePtr field_0C[2];
};
struct __attribute__((packed)) Rdata_008A7000 {
    char field_00[13];
    uint8_t unk_0D[3];
    NfsCodePtr field_10[2];
};
struct __attribute__((packed)) Rdata_008A7030 {
    char field_00[9];
    uint8_t unk_09[3];
    NfsCodePtr field_0C[2];
};
struct __attribute__((packed)) Rdata_008A7044 {
    char field_00[13];
    uint8_t unk_0D[3];
    NfsCodePtr field_10[2];
};
struct __attribute__((packed)) Rdata_008A709C {
    char field_00[16];
    NfsCodePtr field_10[2];
};
struct __attribute__((packed)) Rdata_008A70F8 {
    char field_00[21];
    uint8_t unk_15[3];
    NfsCodePtr field_18[2];
};
struct __attribute__((packed)) Rdata_008A7118 {
    char field_00[7];
    uint8_t unk_07[1];
    NfsCodePtr field_08[2];
};
struct __attribute__((packed)) Rdata_008A7128 {
    char field_00[15];
    uint8_t unk_0F[1];
    NfsCodePtr field_10[2];
};
struct __attribute__((packed)) Rdata_008A7164 {
    char field_00[16];
    NfsCodePtr field_10[2];
};
struct __attribute__((packed)) Rdata_008A7194 {
    char field_00[20];
    NfsCodePtr field_14[2];
};
struct __attribute__((packed)) Rdata_008A71EC {
    char field_00[21];
    uint8_t unk_15[3];
    NfsCodePtr field_18[2];
};
struct __attribute__((packed)) Rdata_008A7230 {
    char field_00[10];
    uint8_t unk_0A[2];
    NfsCodePtr field_0C[2];
};
struct __attribute__((packed)) Rdata_008A72D0 {
    char field_00[12];
    NfsCodePtr field_0C[2];
};
struct __attribute__((packed)) Rdata_008A72F0 {
    char field_00[8];
    NfsCodePtr field_08[2];
};
struct __attribute__((packed)) Rdata_008A7314 {
    char field_00[24];
    NfsCodePtr field_18[2];
};
struct __attribute__((packed)) Rdata_008A736C {
    char field_00[12];
    NfsCodePtr field_0C[2];
};
struct __attribute__((packed)) Rdata_008A7380 {
    char field_00[16];
    NfsCodePtr field_10[2];
};
struct __attribute__((packed)) Rdata_008A73B8 {
    char field_00[13];
    uint8_t unk_0D[3];
    NfsCodePtr field_10[2];
};
struct __attribute__((packed)) Rdata_008A7400 {
    char field_00[14];
    uint8_t unk_0E[2];
    NfsCodePtr field_10[2];
};
struct __attribute__((packed)) Rdata_008A7478 {
    char field_00[12];
    NfsCodePtr field_0C[2];
};
struct __attribute__((packed)) Rdata_008A749C {
    char field_00[15];
    uint8_t unk_0F[1];
    NfsCodePtr field_10[2];
};
struct __attribute__((packed)) Rdata_008A7500 {
    char field_00[19];
    uint8_t unk_13[1];
    NfsCodePtr field_14[2];
};
struct __attribute__((packed)) Rdata_008A7554 {
    char field_00[9];
    uint8_t unk_09[3];
    NfsCodePtr field_0C[2];
};
struct __attribute__((packed)) Rdata_008A7584 {
    char field_00[10];
    uint8_t unk_0A[2];
    NfsCodePtr field_0C[2];
};
struct __attribute__((packed)) Rdata_008A7598 {
    char field_00[14];
    uint8_t unk_0E[2];
    NfsCodePtr field_10[2];
};
struct __attribute__((packed)) Rdata_008A75B0 {
    char field_00[16];
    NfsCodePtr field_10[2];
};
struct __attribute__((packed)) Rdata_008A75D8 {
    char field_00[16];
    NfsCodePtr field_10[2];
};
struct __attribute__((packed)) Rdata_008A75F0 {
    char field_00[18];
    uint8_t unk_12[2];
    NfsCodePtr field_14[2];
};
struct __attribute__((packed)) Rdata_008A7620 {
    char field_00[5];
    uint8_t unk_05[3];
    NfsCodePtr field_08[2];
};
struct __attribute__((packed)) Rdata_008A7630 {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_008A7654 {
    char field_00[6];
    uint8_t unk_06[2];
    NfsCodePtr field_08[2];
};
struct __attribute__((packed)) Rdata_008A7664 {
    char field_00[11];
    uint8_t unk_0B[1];
    NfsCodePtr field_0C[2];
};
struct __attribute__((packed)) Rdata_008A7678 {
    char field_00[15];
    uint8_t unk_0F[1];
    NfsCodePtr field_10[2];
};
struct __attribute__((packed)) Rdata_008A76D8 {
    char field_00[18];
    uint8_t unk_12[2];
    NfsCodePtr field_14[2];
};
struct __attribute__((packed)) Rdata_008A76F4 {
    char field_00[14];
    uint8_t unk_0E[2];
    NfsCodePtr field_10[2];
};
using Rdata_008A7A6C = NfsCodePtr[12];
using Rdata_008A7B00 = NfsCodePtr[16];
using Rdata_008A7B9C = NfsCodePtr[29];
struct __attribute__((packed)) Rdata_008A7C18 {
    char field_00[6];
    uint8_t unk_06[2];
};
using Rdata_008A7C20 = NfsCodePtr[28];
struct __attribute__((packed)) Rdata_008A7C9C {
    char field_00[10];
    uint8_t unk_0A[2];
    NfsCodePtr field_0C[2];
};
using Rdata_008A7CB0 = char[8];
struct __attribute__((packed)) Rdata_008A7D78 {
    char field_00[6];
    uint8_t unk_06[2];
};
using Rdata_008A7D98 = NfsCodePtr[4];
struct __attribute__((packed)) Rdata_008A7DB8 {
    char field_00[11];
    uint8_t unk_0B[1];
};
using Rdata_008A7DC4 = NfsCodePtr[6];
using Rdata_008A7DE4 = float;
struct __attribute__((packed)) Rdata_008A87A8 {
    float field_00;
    char field_04[26];
    uint8_t unk_1E[2];
};
struct __attribute__((packed)) Rdata_008A8884 {
    char field_00[8];
    uint32_t unk_08;
    uint32_t unk_0C;
    uint32_t unk_10;
    uint32_t unk_14;
    uint32_t unk_18;
    uint32_t unk_1C;
    uint32_t unk_20;
    uint32_t unk_24;
    uint32_t unk_28;
    uint32_t unk_2C;
    uint32_t unk_30;
    uint8_t field_34;
    uint8_t field_35;
    uint8_t unk_36[2];
    uint32_t unk_38;
    uint32_t unk_3C;
    uint32_t unk_40;
    uint32_t unk_44;
    uint32_t unk_48;
    uint32_t unk_4C;
    uint32_t unk_50;
    uint32_t unk_54;
    uint32_t unk_58;
    uint32_t unk_5C;
    uint32_t unk_60;
    uint32_t unk_64;
    uint32_t unk_68;
    uint32_t unk_6C;
    uint32_t unk_70;
    uint8_t field_74;
    uint8_t unk_75;
    uint8_t unk_76[2];
};
struct __attribute__((packed)) Rdata_008A8910 {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_008A8984 {
    char field_00[19];
    uint8_t unk_13[1];
    NfsCodePtr field_14[2];
};
struct __attribute__((packed)) Rdata_008A89E4 {
    float field_00;
    char field_04[28];
};
using Rdata_008A8AA0 = char[8];
struct __attribute__((packed)) Rdata_008A8AE8 {
    float field_00;
};
static_assert(sizeof(Rdata_008A8AE8) == 4);
struct __attribute__((packed)) Rdata_008A8EF4 {
    float field_00;
    char field_04[20];
};
struct __attribute__((packed)) Rdata_008A922C {
    char field_00[14];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_008A927C {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_008A92D4 {
    float field_00;
    uint32_t unk_04[12];
    uint8_t unk_34[24];
    uint32_t unk_4C[4];
};
using Rdata_008A93A0 = NfsCodePtr[15];
using Rdata_008A93EC = NfsCodePtr[11];
using Rdata_008A9478 = NfsCodePtr[6];
struct __attribute__((packed)) Rdata_008A94A0 {
    char field_00[14];
    uint8_t unk_0E[2];
    NfsCodePtr field_10;
};
struct __attribute__((packed)) Rdata_008A94E4 {
    char field_00[19];
    uint8_t unk_13[1];
    NfsCodePtr field_14[2];
};
using Rdata_008A9DD8 = NfsCodePtr[285];
using Rdata_008AA27C = char[12];
struct __attribute__((packed)) Rdata_008AA518 {
    NfsCodePtr field_00[71];
    uint8_t unk_11C[4];
};
using Rdata_008AA638 = NfsCodePtr[113];
struct __attribute__((packed)) Rdata_008AAA10 {
    char field_00[10];
    uint8_t unk_0A[2];
    uint32_t unk_0C;
};
struct __attribute__((packed)) Rdata_008AABD8 {
    float field_00;
    uint32_t unk_04;
};
struct __attribute__((packed)) Rdata_008AABE0 {
    float field_00;
    uint32_t unk_04[4];
};
struct __attribute__((packed)) Rdata_008AAC20 {
    float field_00;
    uint32_t unk_04[7];
};
using Rdata_008AB250 = NfsCodePtr[69];
struct __attribute__((packed)) Rdata_008AB388 {
    float field_00;
    char field_04[9];
    uint8_t unk_0D[3];
    NfsCodePtr field_10[2];
};
struct __attribute__((packed)) Rdata_008AC148 {
    NfsCodePtr field_00[49];
    uint8_t unk_C4[4];
};
using Rdata_008ADE98 = char[16];
using Rdata_008AE830 = float;
struct __attribute__((packed)) Rdata_008AE8F8 {
    float field_00;
    char field_04[17];
    uint8_t unk_15[3];
    uint32_t unk_18;
};
struct __attribute__((packed)) Rdata_008AEB6C {
    char field_00[5];
    uint8_t unk_05[3];
};
using Rdata_008AEB74 = char[8];
using Rdata_008AEB7C = char[48];
struct __attribute__((packed)) Rdata_008AF2B8 {
    float field_00;
    float field_04;
};
struct __attribute__((packed)) Rdata_008AF2C8 {
    float field_00;
    uint8_t unk_04[4];
};
using Rdata_008AF2D0 = NfsDouble;
using Rdata_008AF58C = char[56];
struct __attribute__((packed)) Rdata_008AF5CC {
    char field_00[5];
    uint8_t unk_05[3];
    uint8_t field_08;
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_008AF994 {
    float field_00;
    char field_04[7];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_008AF9F4 {
    float field_00;
    char field_04[11];
    uint8_t unk_0F[1];
};
using Rdata_008AFB58 = float;
struct __attribute__((packed)) Rdata_008AFB80 {
    char field_00[41];
    uint8_t unk_29[7];
};
struct __attribute__((packed)) Rdata_008AFFE8 {
    float field_00;
    char field_04[17];
    uint8_t unk_15[3];
};
struct __attribute__((packed)) Rdata_008B00C0 {
    float field_00;
    char field_04[13];
    uint8_t unk_11[3];
};
using Rdata_008B03CC = NfsCodePtr[19];
using Rdata_008B0478 = char[8];
using Rdata_008B0590 = NfsCodePtr[23];
struct __attribute__((packed)) Rdata_008B05F4 {
    char field_00[9];
    uint8_t unk_09[3];
    NfsCodePtr field_0C[2];
};
struct __attribute__((packed)) Rdata_008B0648 {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_008B0654 {
    char field_00[17];
    uint8_t unk_11[3];
};
using Rdata_008B06E8 = NfsCodePtr[23];
struct __attribute__((packed)) Rdata_008B08B8 {
    NfsCodePtr field_00[149];
    uint8_t unk_254[4];
};
struct __attribute__((packed)) Rdata_008B0D60 {
    NfsCodePtr field_00[48];
    uint32_t unk_C0[12];
};
struct __attribute__((packed)) Rdata_008B0E78 {
    float field_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Rdata_008B144C {
    char field_00[22];
    uint8_t unk_16[2];
};
struct __attribute__((packed)) Rdata_008B1550 {
    char field_00[26];
    uint8_t unk_1A[2];
};
struct __attribute__((packed)) Rdata_008B15DC {
    char field_00[27];
    uint8_t unk_1B[1];
};
struct __attribute__((packed)) Rdata_008B170C {
    char field_00[29];
    uint8_t unk_1D[3];
};
using Rdata_008B1CC0 = char[12];
using Rdata_008B1D98 = NfsCodePtr[118];
struct __attribute__((packed)) Rdata_008B264C {
    char field_00[10];
    uint8_t unk_0A[2];
    NfsCodePtr field_0C;
};
struct __attribute__((packed)) Rdata_008B268C {
    float field_00;
};
struct __attribute__((packed)) Rdata_008B2A08 {
    float field_00;
    char field_04[10];
    uint8_t unk_0E[2];
};
using Rdata_008B2A54 = char[8];
struct __attribute__((packed)) Rdata_008B2AEC {
    float field_00;
    char field_04[13];
    uint8_t unk_11[3];
};
struct __attribute__((packed)) Rdata_008B2C0C {
    float field_00;
    uint32_t unk_04[2];
};
struct __attribute__((packed)) Rdata_008B2E60 {
    float field_00;
    uint32_t unk_04;
    uint8_t unk_08[8];
    uint32_t unk_10[4];
    uint8_t unk_20[12];
};
struct __attribute__((packed)) Rdata_008B2F58 {
    float field_00;
    uint32_t unk_04;
};
struct __attribute__((packed)) Rdata_008B426C {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_008B46EC {
    char field_00[6];
    uint8_t unk_06[2];
};
using Rdata_008B474C = float;
using Rdata_008B47C0 = NfsCodePtr[12];
using Rdata_008B480C = NfsCodePtr[6];
using Rdata_008B48C0 = float;
using Rdata_008B4904 = char[12];
struct __attribute__((packed)) Rdata_008B493C {
    float field_00;
    char field_04[4];
};
struct __attribute__((packed)) Rdata_008B4C2C {
    char field_00[6];
    uint8_t unk_06[2];
    uint32_t unk_08;
};
struct __attribute__((packed)) Rdata_008B4CBC {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008B4CF4 {
    char field_00[6];
    uint8_t unk_06[2];
};
using Rdata_008B4D94 = char[8];
struct __attribute__((packed)) Rdata_008B5024 {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_008B5064 {
    char field_00[18];
    uint8_t unk_12[2];
};
using Rdata_008B5170 = NfsCodePtr[20];
using Rdata_008B5228 = NfsCodePtr[27];
struct __attribute__((packed)) Rdata_008B5A90 {
    float field_00;
    uint32_t unk_04;
};
struct __attribute__((packed)) Rdata_008B5B18 {
    float field_00;
    uint8_t unk_04[3];
};
struct __attribute__((packed)) Rdata_008B5B1F {
    char field_00[11];
    uint8_t unk_0B[2];
};
struct __attribute__((packed)) Group_008B5B18 {
    Rdata_008B5B18 rdata_008B5B18;
    Rdata_008B5B1F rdata_008B5B1F;
};
using Rdata_008B5D54 = NfsCodePtr[20];
struct __attribute__((packed)) Rdata_008B68CC {
    char field_00[15];
    uint8_t unk_0F[1];
    uint8_t field_10;
    uint8_t field_11;
    uint8_t unk_12[2];
    uint8_t field_14;
    uint8_t field_15;
    uint8_t unk_16[2];
    uint8_t field_18;
    uint8_t field_19;
    uint8_t unk_1A[2];
    uint8_t field_1C;
    uint8_t field_1D;
    uint8_t unk_1E[2];
    uint8_t field_20;
    uint8_t field_21;
    uint8_t unk_22[2];
};
using Rdata_008B68F0 = NfsCodePtr[22];
struct __attribute__((packed)) Rdata_008B7180 {
    float field_00;
    uint8_t unk_04[8];
    uint32_t unk_0C;
    uint8_t unk_10[12];
};
struct __attribute__((packed)) Rdata_008B719C {
    float field_00;
    uint8_t unk_04[8];
};
struct __attribute__((packed)) Rdata_008B71A8 {
    float field_00;
    uint8_t unk_04[24];
    uint32_t unk_1C;
    uint8_t unk_20[16];
};
struct __attribute__((packed)) Rdata_008B71E0 {
    float field_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Rdata_008B9214 {
    char field_00[13];
    uint8_t unk_0D[7];
    uint32_t unk_14;
    NfsCodePtr field_18[2];
    uint8_t unk_20[12];
};
using Rdata_008C18B0 = char[56];
struct __attribute__((packed)) Rdata_008C1950 {
    char field_00[14];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_008C1C30 {
    char field_00[55];
    uint8_t unk_37[1];
};
struct __attribute__((packed)) Rdata_008C1F40 {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_008C1F98 {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_008C2124 {
    char field_00[12];
    NfsCodePtr field_0C[14];
};
struct __attribute__((packed)) Rdata_008C220C {
    char field_00[20];
    NfsCodePtr field_14[99];
};
struct __attribute__((packed)) Rdata_008C2740 {
    char field_00[6];
    uint8_t unk_06[2];
    uint8_t field_08;
    uint8_t unk_09;
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_008C276C {
    char field_00[6];
    uint8_t unk_06[2];
    uint32_t unk_08;
    uint8_t field_0C;
    uint8_t unk_0D;
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_008C279C {
    float field_00;
    NfsCodePtr field_04[13];
};
struct __attribute__((packed)) Rdata_008C5CA8 {
    float field_00;
    uint32_t unk_04[35];
    uint8_t unk_90[2];
    uint8_t field_92;
    uint8_t unk_93;
    uint32_t unk_94;
    uint8_t field_98;
    uint8_t unk_99[5];
    uint8_t field_9E;
    uint8_t unk_9F;
    uint32_t unk_A0;
    uint8_t field_A4;
    uint8_t unk_A5[5];
    uint8_t field_AA;
    uint8_t unk_AB;
    uint32_t unk_AC;
    uint8_t field_B0;
    uint8_t unk_B1[5];
    uint8_t field_B6;
    uint8_t unk_B7;
    uint32_t unk_B8;
};
struct __attribute__((packed)) Rdata_008C620C {
    char field_00[10];
    uint8_t unk_0A[2];
    NfsCodePtr field_0C[8];
    uint32_t unk_2C[7];
};
struct __attribute__((packed)) Rdata_008C67CC {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_008C67F4 {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_008C6A38 {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_008C6B50 {
    char field_00[13];
    uint8_t unk_0D[3];
    uint8_t field_10;
    uint8_t unk_11;
    uint8_t unk_12[2];
};
extern NFS_COPY_READONLY Rdata_00890634 rdata_00890634 __asm__("rdata_00890634");
extern NFS_COPY_READONLY float rdata_00890958 __asm__("rdata_00890958");
extern NFS_COPY_READONLY float rdata_0089095C __asm__("rdata_0089095C");
extern NFS_COPY_READONLY float rdata_00890960 __asm__("rdata_00890960");
extern NFS_COPY_READONLY float rdata_00890964 __asm__("rdata_00890964");
extern NFS_COPY_READONLY float rdata_00890968 __asm__("rdata_00890968");
extern NFS_COPY_READONLY Rdata_0089096C rdata_0089096C __asm__("rdata_0089096C");
extern NFS_COPY_READONLY float rdata_00890974 __asm__("rdata_00890974");
extern NFS_COPY_READONLY uint32_t rdata_00890978 __asm__("rdata_00890978");
extern NFS_COPY_READONLY float rdata_00890980 __asm__("rdata_00890980");
extern NFS_COPY_READONLY float rdata_00890984 __asm__("rdata_00890984");
extern NFS_COPY_READONLY float rdata_00890BF0 __asm__("rdata_00890BF0");
extern NFS_COPY_READONLY Rdata_00890BF8 rdata_00890BF8 __asm__("rdata_00890BF8");
extern NFS_COPY_READONLY float rdata_00890CD4 __asm__("rdata_00890CD4");
extern NFS_COPY_READONLY Rdata_00890D20 rdata_00890D20 __asm__("rdata_00890D20");
extern NFS_COPY_READONLY Rdata_00890D34 rdata_00890D34 __asm__("rdata_00890D34");
extern NFS_COPY_READONLY float rdata_00890D3C __asm__("rdata_00890D3C");
extern NFS_COPY_READONLY float rdata_00890D44 __asm__("rdata_00890D44");
extern NFS_COPY_READONLY float rdata_00890D60 __asm__("rdata_00890D60");
extern NFS_COPY_READONLY float rdata_00890DA4 __asm__("rdata_00890DA4");
extern NFS_COPY_READONLY float rdata_00890DA8 __asm__("rdata_00890DA8");
extern NFS_COPY_READONLY float rdata_00890DAC __asm__("rdata_00890DAC");
extern NFS_COPY_READONLY float rdata_00890DB8 __asm__("rdata_00890DB8");
extern NFS_COPY_READONLY float rdata_00890DBC __asm__("rdata_00890DBC");
extern NFS_COPY_READONLY float rdata_00890DC0 __asm__("rdata_00890DC0");
extern NFS_COPY_READONLY float rdata_00890DC4 __asm__("rdata_00890DC4");
extern NFS_COPY_READONLY float rdata_00890DCC __asm__("rdata_00890DCC");
extern NFS_COPY_READONLY float rdata_00890DD0 __asm__("rdata_00890DD0");
extern NFS_COPY_READONLY float rdata_00890DD8 __asm__("rdata_00890DD8");
extern NFS_COPY_READONLY float rdata_00890DE4 __asm__("rdata_00890DE4");
extern NFS_COPY_READONLY float rdata_00890DFC __asm__("rdata_00890DFC");
extern NFS_COPY_READONLY float rdata_00890E04 __asm__("rdata_00890E04");
extern NFS_COPY_READONLY Rdata_00890E58 rdata_00890E58 __asm__("rdata_00890E58");
extern NFS_COPY_READONLY float rdata_00890E94 __asm__("rdata_00890E94");
extern NFS_COPY_READONLY Rdata_00890E98 rdata_00890E98 __asm__("rdata_00890E98");
extern NFS_COPY_READONLY float rdata_00890EA8 __asm__("rdata_00890EA8");
extern NFS_COPY_READONLY float rdata_00890EAC __asm__("rdata_00890EAC");
extern NFS_COPY_READONLY NfsCodePtr rdata_00890EC8[18] __asm__("rdata_00890EC8");
extern NFS_COPY_READONLY float rdata_00890F14 __asm__("rdata_00890F14");
extern NFS_COPY_READONLY Rdata_00890F18 rdata_00890F18 __asm__("rdata_00890F18");
extern NFS_COPY_READONLY Rdata_00890FC0 rdata_00890FC0 __asm__("rdata_00890FC0");
extern NFS_COPY_READONLY Rdata_00890FC8 rdata_00890FC8 __asm__("rdata_00890FC8");
extern NFS_COPY_READONLY float rdata_00891034 __asm__("rdata_00891034");
extern NFS_COPY_READONLY float rdata_00891040 __asm__("rdata_00891040");
extern NFS_COPY_READONLY float rdata_00891044 __asm__("rdata_00891044");
extern NFS_COPY_READONLY float rdata_00891048 __asm__("rdata_00891048");
extern NFS_COPY_READONLY float rdata_0089104C __asm__("rdata_0089104C");
extern NFS_COPY_READONLY float rdata_00891050 __asm__("rdata_00891050");
extern NFS_COPY_READONLY float rdata_00891054 __asm__("rdata_00891054");
extern NFS_COPY_READONLY float rdata_00891058 __asm__("rdata_00891058");
extern NFS_COPY_READONLY float rdata_0089105C __asm__("rdata_0089105C");
extern NFS_COPY_READONLY float rdata_00891060 __asm__("rdata_00891060");
extern NFS_COPY_READONLY float rdata_00891064 __asm__("rdata_00891064");
extern NFS_COPY_READONLY float rdata_00891068 __asm__("rdata_00891068");
extern NFS_COPY_READONLY float rdata_00891078 __asm__("rdata_00891078");
extern NFS_COPY_READONLY float rdata_0089107C __asm__("rdata_0089107C");
extern NFS_COPY_READONLY float rdata_008910BC __asm__("rdata_008910BC");
extern NFS_COPY_READONLY float rdata_008910C4 __asm__("rdata_008910C4");
extern NFS_COPY_READONLY float rdata_008910CC __asm__("rdata_008910CC");
extern NFS_COPY_READONLY float rdata_008910D0 __asm__("rdata_008910D0");
extern NFS_COPY_READONLY float rdata_008910DC __asm__("rdata_008910DC");
extern NFS_COPY_READONLY float rdata_008910E8 __asm__("rdata_008910E8");
extern NFS_COPY_READONLY float rdata_008910EC __asm__("rdata_008910EC");
extern NFS_COPY_READONLY float rdata_008910F0 __asm__("rdata_008910F0");
extern NFS_COPY_READONLY float rdata_008910F8 __asm__("rdata_008910F8");
extern NFS_COPY_READONLY float rdata_00891108 __asm__("rdata_00891108");
extern NFS_COPY_READONLY Rdata_00891120 rdata_00891120 __asm__("rdata_00891120");
extern NFS_COPY_READONLY Rdata_00891184 rdata_00891184 __asm__("rdata_00891184");
extern NFS_COPY_READONLY float rdata_0089119C __asm__("rdata_0089119C");
extern NFS_COPY_READONLY Rdata_008911A0 rdata_008911A0 __asm__("rdata_008911A0");
extern NFS_COPY_READONLY Rdata_008911A8 rdata_008911A8 __asm__("rdata_008911A8");
extern NFS_COPY_READONLY float rdata_0089120C __asm__("rdata_0089120C");
extern NFS_COPY_READONLY float rdata_00891214 __asm__("rdata_00891214");
extern NFS_COPY_READONLY Rdata_00891230 rdata_00891230 __asm__("rdata_00891230");
extern NFS_COPY_READONLY Rdata_00891238 rdata_00891238 __asm__("rdata_00891238");
extern NFS_COPY_READONLY Rdata_00891240 rdata_00891240 __asm__("rdata_00891240");
extern NFS_COPY_READONLY Rdata_0089124C rdata_0089124C __asm__("rdata_0089124C");
extern NFS_COPY_READONLY Rdata_008912E4 rdata_008912E4 __asm__("rdata_008912E4");
extern NFS_COPY_READONLY Rdata_0089157C rdata_0089157C __asm__("rdata_0089157C");
extern NFS_COPY_READONLY Rdata_008915D0 rdata_008915D0 __asm__("rdata_008915D0");
extern NFS_COPY_READONLY Rdata_008915DC rdata_008915DC __asm__("rdata_008915DC");
extern NFS_COPY_READONLY Rdata_008915E4 rdata_008915E4 __asm__("rdata_008915E4");
extern NFS_COPY_READONLY float rdata_00891608 __asm__("rdata_00891608");
extern NFS_COPY_READONLY float rdata_00891654 __asm__("rdata_00891654");
extern NFS_COPY_READONLY Rdata_00891660 rdata_00891660 __asm__("rdata_00891660");
extern NFS_COPY_READONLY Rdata_0089169C rdata_0089169C __asm__("rdata_0089169C");
extern NFS_COPY_READONLY Rdata_008916D8 rdata_008916D8 __asm__("rdata_008916D8");
extern NFS_COPY_READONLY Rdata_00891820 rdata_00891820 __asm__("rdata_00891820");
extern NFS_COPY_READONLY Rdata_008918B0 rdata_008918B0 __asm__("rdata_008918B0");
extern NFS_COPY_READONLY Rdata_008918C0 rdata_008918C0 __asm__("rdata_008918C0");
extern NFS_COPY_READONLY Rdata_008918D8 rdata_008918D8 __asm__("rdata_008918D8");
extern NFS_COPY_READONLY Rdata_00891F18 rdata_00891F18 __asm__("rdata_00891F18");
extern NFS_COPY_READONLY Rdata_00892228 rdata_00892228 __asm__("rdata_00892228");
extern NFS_COPY_READONLY Rdata_0089223C rdata_0089223C __asm__("rdata_0089223C");
extern NFS_COPY_READONLY float rdata_00892B64 __asm__("rdata_00892B64");
extern NFS_COPY_READONLY Rdata_00892B68 rdata_00892B68 __asm__("rdata_00892B68");
extern NFS_COPY_READONLY Rdata_00892B7C rdata_00892B7C __asm__("rdata_00892B7C");
extern NFS_COPY_READONLY Rdata_00892B90 rdata_00892B90 __asm__("rdata_00892B90");
extern NFS_COPY_READONLY Rdata_00892B98 rdata_00892B98 __asm__("rdata_00892B98");
extern NFS_COPY_READONLY Rdata_00892BB8 rdata_00892BB8 __asm__("rdata_00892BB8");
extern NFS_COPY_READONLY Rdata_00892E94 rdata_00892E94 __asm__("rdata_00892E94");
extern NFS_COPY_READONLY Rdata_00892EF0 rdata_00892EF0 __asm__("rdata_00892EF0");
extern NFS_COPY_READONLY float rdata_00892FA4 __asm__("rdata_00892FA4");
extern NFS_COPY_READONLY float rdata_00892FA8 __asm__("rdata_00892FA8");
extern NFS_COPY_READONLY float rdata_00892FAC __asm__("rdata_00892FAC");
extern NFS_COPY_READONLY Rdata_00892FC4 rdata_00892FC4 __asm__("rdata_00892FC4");
extern NFS_COPY_READONLY Rdata_00892FE8 rdata_00892FE8 __asm__("rdata_00892FE8");
extern NFS_COPY_READONLY Rdata_008933D4 rdata_008933D4 __asm__("rdata_008933D4");
extern NFS_COPY_READONLY Rdata_008933DC rdata_008933DC __asm__("rdata_008933DC");
extern NFS_COPY_READONLY float rdata_008934E0 __asm__("rdata_008934E0");
extern NFS_COPY_READONLY Rdata_008934E4 rdata_008934E4 __asm__("rdata_008934E4");
extern NFS_COPY_READONLY Rdata_00893544 rdata_00893544 __asm__("rdata_00893544");
extern NFS_COPY_READONLY Rdata_008936E8 rdata_008936E8 __asm__("rdata_008936E8");
extern NFS_COPY_READONLY float rdata_00893710 __asm__("rdata_00893710");
extern NFS_COPY_READONLY Rdata_00893718 rdata_00893718 __asm__("rdata_00893718");
extern NFS_COPY_READONLY Rdata_00893724 rdata_00893724 __asm__("rdata_00893724");
extern NFS_COPY_READONLY Rdata_0089372C rdata_0089372C __asm__("rdata_0089372C");
extern NFS_COPY_READONLY Rdata_00893734 rdata_00893734 __asm__("rdata_00893734");
extern NFS_COPY_READONLY Rdata_0089373C rdata_0089373C __asm__("rdata_0089373C");
extern NFS_COPY_READONLY Rdata_00893750 rdata_00893750 __asm__("rdata_00893750");
extern NFS_COPY_READONLY Rdata_00893764 rdata_00893764 __asm__("rdata_00893764");
extern NFS_COPY_READONLY Rdata_00893778 rdata_00893778 __asm__("rdata_00893778");
extern NFS_COPY_READONLY Rdata_008938E0 rdata_008938E0 __asm__("rdata_008938E0");
extern NFS_COPY_READONLY Rdata_00893980 rdata_00893980 __asm__("rdata_00893980");
extern NFS_COPY_READONLY Rdata_0089398C rdata_0089398C __asm__("rdata_0089398C");
extern NFS_COPY_READONLY Rdata_00893998 rdata_00893998 __asm__("rdata_00893998");
extern NFS_COPY_READONLY Rdata_008939A4 rdata_008939A4 __asm__("rdata_008939A4");
extern NFS_COPY_READONLY Rdata_008939B0 rdata_008939B0 __asm__("rdata_008939B0");
extern NFS_COPY_READONLY Rdata_008939BC rdata_008939BC __asm__("rdata_008939BC");
extern NFS_COPY_READONLY Rdata_008939C8 rdata_008939C8 __asm__("rdata_008939C8");
extern NFS_COPY_READONLY Rdata_008939D4 rdata_008939D4 __asm__("rdata_008939D4");
extern NFS_COPY_READONLY Rdata_008939E0 rdata_008939E0 __asm__("rdata_008939E0");
extern NFS_COPY_READONLY Rdata_008939EC rdata_008939EC __asm__("rdata_008939EC");
extern NFS_COPY_READONLY Rdata_008939F8 rdata_008939F8 __asm__("rdata_008939F8");
extern NFS_COPY_READONLY Rdata_00893A04 rdata_00893A04 __asm__("rdata_00893A04");
extern NFS_COPY_READONLY Rdata_00893A10 rdata_00893A10 __asm__("rdata_00893A10");
extern NFS_COPY_READONLY Rdata_00893A1C rdata_00893A1C __asm__("rdata_00893A1C");
extern NFS_COPY_READONLY Rdata_00893A28 rdata_00893A28 __asm__("rdata_00893A28");
extern NFS_COPY_READONLY Rdata_00893A34 rdata_00893A34 __asm__("rdata_00893A34");
extern NFS_COPY_READONLY Rdata_00893A40 rdata_00893A40 __asm__("rdata_00893A40");
extern NFS_COPY_READONLY Rdata_00893A4C rdata_00893A4C __asm__("rdata_00893A4C");
extern NFS_COPY_READONLY Rdata_00893A58 rdata_00893A58 __asm__("rdata_00893A58");
extern NFS_COPY_READONLY Rdata_00893A64 rdata_00893A64 __asm__("rdata_00893A64");
extern NFS_COPY_READONLY Rdata_00893A70 rdata_00893A70 __asm__("rdata_00893A70");
extern NFS_COPY_READONLY Rdata_00893A7C rdata_00893A7C __asm__("rdata_00893A7C");
extern NFS_COPY_READONLY Rdata_00893A88 rdata_00893A88 __asm__("rdata_00893A88");
extern NFS_COPY_READONLY Rdata_00893A94 rdata_00893A94 __asm__("rdata_00893A94");
extern NFS_COPY_READONLY Rdata_00893AA0 rdata_00893AA0 __asm__("rdata_00893AA0");
extern NFS_COPY_READONLY Rdata_00893AAC rdata_00893AAC __asm__("rdata_00893AAC");
extern NFS_COPY_READONLY Rdata_00893AB8 rdata_00893AB8 __asm__("rdata_00893AB8");
extern NFS_COPY_READONLY Rdata_00893AD0 rdata_00893AD0 __asm__("rdata_00893AD0");
extern NFS_COPY_READONLY Rdata_00893B40 rdata_00893B40 __asm__("rdata_00893B40");
extern NFS_COPY_READONLY Rdata_00893C2C rdata_00893C2C __asm__("rdata_00893C2C");
extern NFS_COPY_READONLY Rdata_00893CCC rdata_00893CCC __asm__("rdata_00893CCC");
extern NFS_COPY_READONLY Rdata_008941C8 rdata_008941C8 __asm__("rdata_008941C8");
extern NFS_COPY_READONLY float rdata_008941F0 __asm__("rdata_008941F0");
extern NFS_COPY_READONLY float rdata_008941F4 __asm__("rdata_008941F4");
extern NFS_COPY_READONLY uint32_t rdata_008941F8 __asm__("rdata_008941F8");
extern NFS_COPY_READONLY float rdata_00894200 __asm__("rdata_00894200");
extern NFS_COPY_READONLY float rdata_00894210 __asm__("rdata_00894210");
extern NFS_COPY_READONLY float rdata_00894228 __asm__("rdata_00894228");
extern NFS_COPY_READONLY Rdata_00894264 rdata_00894264 __asm__("rdata_00894264");
extern NFS_COPY_READONLY NfsDouble rdata_008942E0 __asm__("rdata_008942E0");
extern NFS_COPY_READONLY NfsDouble rdata_008942E8 __asm__("rdata_008942E8");
extern NFS_COPY_READONLY uint32_t rdata_00894304 __asm__("rdata_00894304");
extern NFS_COPY_READONLY Rdata_00894594 rdata_00894594 __asm__("rdata_00894594");
extern NFS_COPY_READONLY float rdata_0089481C __asm__("rdata_0089481C");
extern NFS_COPY_READONLY Rdata_00894820 rdata_00894820 __asm__("rdata_00894820");
extern NFS_COPY_READONLY Rdata_008948DF rdata_008948DF __asm__("rdata_008948DF");
extern NFS_COPY_READONLY Rdata_00894940 rdata_00894940 __asm__("rdata_00894940");
extern NFS_COPY_READONLY Rdata_00894958 rdata_00894958 __asm__("rdata_00894958");
extern NFS_COPY_READONLY Rdata_00894968 rdata_00894968 __asm__("rdata_00894968");
extern NFS_COPY_READONLY Rdata_00894AE4 rdata_00894AE4 __asm__("rdata_00894AE4");
extern NFS_COPY_READONLY Rdata_00894B18 rdata_00894B18 __asm__("rdata_00894B18");
extern NFS_COPY_READONLY Rdata_00894B20 rdata_00894B20 __asm__("rdata_00894B20");
extern NFS_COPY_READONLY float rdata_00894B38 __asm__("rdata_00894B38");
extern NFS_COPY_READONLY float rdata_00894B58 __asm__("rdata_00894B58");
extern NFS_COPY_READONLY float rdata_00894B64 __asm__("rdata_00894B64");
extern NFS_COPY_READONLY float rdata_00894B68 __asm__("rdata_00894B68");
extern NFS_COPY_READONLY Rdata_00894B74 rdata_00894B74 __asm__("rdata_00894B74");
extern NFS_COPY_READONLY Rdata_00894C1C rdata_00894C1C __asm__("rdata_00894C1C");
extern NFS_COPY_READONLY float rdata_00894C30 __asm__("rdata_00894C30");
extern NFS_COPY_READONLY Rdata_00894C34 rdata_00894C34 __asm__("rdata_00894C34");
extern NFS_COPY_READONLY Rdata_00894C84 rdata_00894C84 __asm__("rdata_00894C84");
extern NFS_COPY_READONLY Rdata_00894CBC rdata_00894CBC __asm__("rdata_00894CBC");
extern NFS_COPY_READONLY Rdata_00894D58 rdata_00894D58 __asm__("rdata_00894D58");
extern NFS_COPY_READONLY Rdata_00894E00 rdata_00894E00 __asm__("rdata_00894E00");
extern NFS_COPY_READONLY float rdata_00894ED8 __asm__("rdata_00894ED8");
extern NFS_COPY_READONLY Rdata_00894FE8 rdata_00894FE8 __asm__("rdata_00894FE8");
extern NFS_COPY_READONLY Rdata_00895018 rdata_00895018 __asm__("rdata_00895018");
extern NFS_COPY_READONLY float rdata_00895074 __asm__("rdata_00895074");
extern NFS_COPY_READONLY float rdata_00895084 __asm__("rdata_00895084");
extern NFS_COPY_READONLY Rdata_008950CC rdata_008950CC __asm__("rdata_008950CC");
extern NFS_COPY_READONLY Rdata_00895120 rdata_00895120 __asm__("rdata_00895120");
extern NFS_COPY_READONLY Rdata_00895204 rdata_00895204 __asm__("rdata_00895204");
extern NFS_COPY_READONLY Rdata_00895228 rdata_00895228 __asm__("rdata_00895228");
extern NFS_COPY_READONLY float rdata_0089528C __asm__("rdata_0089528C");
extern NFS_COPY_READONLY Rdata_00895298 rdata_00895298 __asm__("rdata_00895298");
extern NFS_COPY_READONLY Rdata_008952E0 rdata_008952E0 __asm__("rdata_008952E0");
extern NFS_COPY_READONLY Rdata_00895310 rdata_00895310 __asm__("rdata_00895310");
extern NFS_COPY_READONLY Rdata_008953C4 rdata_008953C4 __asm__("rdata_008953C4");
extern NFS_COPY_READONLY Rdata_008953EC rdata_008953EC __asm__("rdata_008953EC");
extern NFS_COPY_READONLY Rdata_008953F4 rdata_008953F4 __asm__("rdata_008953F4");
extern NFS_COPY_READONLY Rdata_00895400 rdata_00895400 __asm__("rdata_00895400");
extern NFS_COPY_READONLY float rdata_008954F4 __asm__("rdata_008954F4");
extern NFS_COPY_READONLY Rdata_008954F8 rdata_008954F8 __asm__("rdata_008954F8");
extern NFS_COPY_READONLY float rdata_00895500 __asm__("rdata_00895500");
extern NFS_COPY_READONLY Rdata_0089551C rdata_0089551C __asm__("rdata_0089551C");
extern NFS_COPY_READONLY Rdata_00895528 rdata_00895528 __asm__("rdata_00895528");
extern NFS_COPY_READONLY float rdata_008957BC __asm__("rdata_008957BC");
extern NFS_COPY_READONLY float rdata_008957C0 __asm__("rdata_008957C0");
extern NFS_COPY_READONLY Rdata_008957C8 rdata_008957C8 __asm__("rdata_008957C8");
extern NFS_COPY_READONLY Rdata_00895818 rdata_00895818 __asm__("rdata_00895818");
extern NFS_COPY_READONLY Rdata_00895908 rdata_00895908 __asm__("rdata_00895908");
extern NFS_COPY_READONLY float rdata_008959E4 __asm__("rdata_008959E4");
extern NFS_COPY_READONLY float rdata_00895B14 __asm__("rdata_00895B14");
extern NFS_COPY_READONLY Rdata_00895B20 rdata_00895B20 __asm__("rdata_00895B20");
extern NFS_COPY_READONLY Rdata_00895C00 rdata_00895C00 __asm__("rdata_00895C00");
extern NFS_COPY_READONLY float rdata_00895C40 __asm__("rdata_00895C40");
extern NFS_COPY_READONLY Rdata_00895C98 rdata_00895C98 __asm__("rdata_00895C98");
extern NFS_COPY_READONLY float rdata_008967E0 __asm__("rdata_008967E0");
extern NFS_COPY_READONLY Rdata_008967E4 rdata_008967E4 __asm__("rdata_008967E4");
extern NFS_COPY_READONLY Rdata_008969B0 rdata_008969B0 __asm__("rdata_008969B0");
extern NFS_COPY_READONLY Rdata_008969BC rdata_008969BC __asm__("rdata_008969BC");
extern NFS_COPY_READONLY float rdata_00896AB4 __asm__("rdata_00896AB4");
extern NFS_COPY_READONLY float rdata_00896AB8 __asm__("rdata_00896AB8");
extern NFS_COPY_READONLY float rdata_00896ABC __asm__("rdata_00896ABC");
extern NFS_COPY_READONLY Rdata_00896AD4 rdata_00896AD4 __asm__("rdata_00896AD4");
extern NFS_COPY_READONLY float rdata_00896B58 __asm__("rdata_00896B58");
extern NFS_COPY_READONLY float rdata_00896CB8 __asm__("rdata_00896CB8");
extern NFS_COPY_READONLY float rdata_00896D28 __asm__("rdata_00896D28");
extern NFS_COPY_READONLY Rdata_00896E78 rdata_00896E78 __asm__("rdata_00896E78");
extern NFS_COPY_READONLY float rdata_008970BC __asm__("rdata_008970BC");
extern NFS_COPY_READONLY float rdata_008970C0 __asm__("rdata_008970C0");
extern NFS_COPY_READONLY Rdata_008970CC rdata_008970CC __asm__("rdata_008970CC");
extern NFS_COPY_READONLY float rdata_008970EC __asm__("rdata_008970EC");
extern NFS_COPY_READONLY Rdata_008970F0 rdata_008970F0 __asm__("rdata_008970F0");
extern NFS_COPY_READONLY Rdata_00897188 rdata_00897188 __asm__("rdata_00897188");
extern NFS_COPY_READONLY Rdata_008971A8 rdata_008971A8 __asm__("rdata_008971A8");
extern NFS_COPY_READONLY Rdata_008971C0 rdata_008971C0 __asm__("rdata_008971C0");
extern NFS_COPY_READONLY Rdata_008971D4 rdata_008971D4 __asm__("rdata_008971D4");
extern NFS_COPY_READONLY Rdata_008971E8 rdata_008971E8 __asm__("rdata_008971E8");
extern NFS_COPY_READONLY Rdata_00897200 rdata_00897200 __asm__("rdata_00897200");
extern NFS_COPY_READONLY Rdata_00897210 rdata_00897210 __asm__("rdata_00897210");
extern NFS_COPY_READONLY Rdata_00897228 rdata_00897228 __asm__("rdata_00897228");
extern NFS_COPY_READONLY Rdata_00897284 rdata_00897284 __asm__("rdata_00897284");
extern NFS_COPY_READONLY Rdata_00897318 rdata_00897318 __asm__("rdata_00897318");
extern NFS_COPY_READONLY Rdata_0089732C rdata_0089732C __asm__("rdata_0089732C");
extern NFS_COPY_READONLY Rdata_00897354 rdata_00897354 __asm__("rdata_00897354");
extern NFS_COPY_READONLY Rdata_0089736C rdata_0089736C __asm__("rdata_0089736C");
extern NFS_COPY_READONLY Rdata_00897380 rdata_00897380 __asm__("rdata_00897380");
extern NFS_COPY_READONLY Rdata_00897394 rdata_00897394 __asm__("rdata_00897394");
extern NFS_COPY_READONLY Rdata_008973B4 rdata_008973B4 __asm__("rdata_008973B4");
extern NFS_COPY_READONLY Rdata_008973E0 rdata_008973E0 __asm__("rdata_008973E0");
extern NFS_COPY_READONLY Rdata_008973F4 rdata_008973F4 __asm__("rdata_008973F4");
extern NFS_COPY_READONLY Rdata_00897404 rdata_00897404 __asm__("rdata_00897404");
extern NFS_COPY_READONLY Rdata_00897414 rdata_00897414 __asm__("rdata_00897414");
extern NFS_COPY_READONLY Rdata_00897420 rdata_00897420 __asm__("rdata_00897420");
extern NFS_COPY_READONLY Rdata_00897450 rdata_00897450 __asm__("rdata_00897450");
extern NFS_COPY_READONLY Rdata_00897464 rdata_00897464 __asm__("rdata_00897464");
extern NFS_COPY_READONLY float rdata_00897674 __asm__("rdata_00897674");
extern NFS_COPY_READONLY Rdata_00897764 rdata_00897764 __asm__("rdata_00897764");
extern NFS_COPY_READONLY Rdata_00897A04 rdata_00897A04 __asm__("rdata_00897A04");
extern NFS_COPY_READONLY float rdata_00897D78 __asm__("rdata_00897D78");
extern NFS_COPY_READONLY float rdata_00897DD0 __asm__("rdata_00897DD0");
extern NFS_COPY_READONLY Rdata_00897E08 rdata_00897E08 __asm__("rdata_00897E08");
extern NFS_COPY_READONLY Rdata_00898760 rdata_00898760 __asm__("rdata_00898760");
extern NFS_COPY_READONLY Rdata_008987A8 rdata_008987A8 __asm__("rdata_008987A8");
extern NFS_COPY_READONLY Rdata_00898858 rdata_00898858 __asm__("rdata_00898858");
extern NFS_COPY_READONLY Rdata_00898864 rdata_00898864 __asm__("rdata_00898864");
extern NFS_COPY_READONLY Rdata_00898A54 rdata_00898A54 __asm__("rdata_00898A54");
extern NFS_COPY_READONLY Rdata_00898A64 rdata_00898A64 __asm__("rdata_00898A64");
extern NFS_COPY_READONLY Rdata_00898A7C rdata_00898A7C __asm__("rdata_00898A7C");
extern NFS_COPY_READONLY Rdata_00898DB0 rdata_00898DB0 __asm__("rdata_00898DB0");
extern NFS_COPY_READONLY Rdata_00898DC8 rdata_00898DC8 __asm__("rdata_00898DC8");
extern NFS_COPY_READONLY float rdata_00899068 __asm__("rdata_00899068");
extern NFS_COPY_READONLY Rdata_0089906C rdata_0089906C __asm__("rdata_0089906C");
extern NFS_COPY_READONLY Rdata_00899100 rdata_00899100 __asm__("rdata_00899100");
extern NFS_COPY_READONLY float rdata_00899124 __asm__("rdata_00899124");
extern NFS_COPY_READONLY Rdata_00899200 rdata_00899200 __asm__("rdata_00899200");
extern NFS_COPY_READONLY Rdata_00899500 rdata_00899500 __asm__("rdata_00899500");
extern NFS_COPY_READONLY Rdata_00899654 rdata_00899654 __asm__("rdata_00899654");
extern NFS_COPY_READONLY Rdata_00899664 rdata_00899664 __asm__("rdata_00899664");
extern NFS_COPY_READONLY Rdata_00899B60 rdata_00899B60 __asm__("rdata_00899B60");
extern NFS_COPY_READONLY Rdata_00899B70 rdata_00899B70 __asm__("rdata_00899B70");
extern NFS_COPY_READONLY Rdata_00899C94 rdata_00899C94 __asm__("rdata_00899C94");
extern NFS_COPY_READONLY Rdata_00899CA8 rdata_00899CA8 __asm__("rdata_00899CA8");
extern NFS_COPY_READONLY Rdata_00899D24 rdata_00899D24 __asm__("rdata_00899D24");
extern NFS_COPY_READONLY Rdata_00899D40 rdata_00899D40 __asm__("rdata_00899D40");
extern NFS_COPY_READONLY Rdata_00899D6C rdata_00899D6C __asm__("rdata_00899D6C");
extern NFS_COPY_READONLY float rdata_00899DD0 __asm__("rdata_00899DD0");
extern NFS_COPY_READONLY float rdata_00899DD4 __asm__("rdata_00899DD4");
extern NFS_COPY_READONLY float rdata_00899DD8 __asm__("rdata_00899DD8");
extern NFS_COPY_READONLY Rdata_00899DDC rdata_00899DDC __asm__("rdata_00899DDC");
extern NFS_COPY_READONLY Rdata_00899E10 rdata_00899E10 __asm__("rdata_00899E10");
extern NFS_COPY_READONLY Rdata_0089A7A0 rdata_0089A7A0 __asm__("rdata_0089A7A0");
extern NFS_COPY_READONLY Rdata_0089A7B8 rdata_0089A7B8 __asm__("rdata_0089A7B8");
extern NFS_COPY_READONLY Rdata_0089A7D0 rdata_0089A7D0 __asm__("rdata_0089A7D0");
extern NFS_COPY_READONLY Rdata_0089A7E8 rdata_0089A7E8 __asm__("rdata_0089A7E8");
extern NFS_COPY_READONLY Rdata_0089A800 rdata_0089A800 __asm__("rdata_0089A800");
extern NFS_COPY_READONLY Rdata_0089A818 rdata_0089A818 __asm__("rdata_0089A818");
extern NFS_COPY_READONLY Rdata_0089A834 rdata_0089A834 __asm__("rdata_0089A834");
extern NFS_COPY_READONLY Rdata_0089A84C rdata_0089A84C __asm__("rdata_0089A84C");
extern NFS_COPY_READONLY Rdata_0089A864 rdata_0089A864 __asm__("rdata_0089A864");
extern NFS_COPY_READONLY Rdata_0089A87C rdata_0089A87C __asm__("rdata_0089A87C");
extern NFS_COPY_READONLY Rdata_0089A894 rdata_0089A894 __asm__("rdata_0089A894");
extern NFS_COPY_READONLY Rdata_0089A8B4 rdata_0089A8B4 __asm__("rdata_0089A8B4");
extern NFS_COPY_READONLY Rdata_0089A8CC rdata_0089A8CC __asm__("rdata_0089A8CC");
extern NFS_COPY_READONLY Rdata_0089A8E4 rdata_0089A8E4 __asm__("rdata_0089A8E4");
extern NFS_COPY_READONLY Rdata_0089A8F8 rdata_0089A8F8 __asm__("rdata_0089A8F8");
extern NFS_COPY_READONLY Rdata_0089A90C rdata_0089A90C __asm__("rdata_0089A90C");
extern NFS_COPY_READONLY Rdata_0089A920 rdata_0089A920 __asm__("rdata_0089A920");
extern NFS_COPY_READONLY Rdata_0089A934 rdata_0089A934 __asm__("rdata_0089A934");
extern NFS_COPY_READONLY Rdata_0089A948 rdata_0089A948 __asm__("rdata_0089A948");
extern NFS_COPY_READONLY Rdata_0089A95C rdata_0089A95C __asm__("rdata_0089A95C");
extern NFS_COPY_READONLY Rdata_0089A970 rdata_0089A970 __asm__("rdata_0089A970");
extern NFS_COPY_READONLY Rdata_0089A984 rdata_0089A984 __asm__("rdata_0089A984");
extern NFS_COPY_READONLY Rdata_0089A998 rdata_0089A998 __asm__("rdata_0089A998");
extern NFS_COPY_READONLY Rdata_0089A9AC rdata_0089A9AC __asm__("rdata_0089A9AC");
extern NFS_COPY_READONLY Rdata_0089A9C0 rdata_0089A9C0 __asm__("rdata_0089A9C0");
extern NFS_COPY_READONLY Rdata_0089A9D4 rdata_0089A9D4 __asm__("rdata_0089A9D4");
extern NFS_COPY_READONLY Rdata_0089A9E8 rdata_0089A9E8 __asm__("rdata_0089A9E8");
extern NFS_COPY_READONLY Rdata_0089A9FC rdata_0089A9FC __asm__("rdata_0089A9FC");
extern NFS_COPY_READONLY Rdata_0089AA1C rdata_0089AA1C __asm__("rdata_0089AA1C");
extern NFS_COPY_READONLY Rdata_0089AA38 rdata_0089AA38 __asm__("rdata_0089AA38");
extern NFS_COPY_READONLY Rdata_0089AA50 rdata_0089AA50 __asm__("rdata_0089AA50");
extern NFS_COPY_READONLY Rdata_0089AA68 rdata_0089AA68 __asm__("rdata_0089AA68");
extern NFS_COPY_READONLY Rdata_0089AA84 rdata_0089AA84 __asm__("rdata_0089AA84");
extern NFS_COPY_READONLY Rdata_0089AA9C rdata_0089AA9C __asm__("rdata_0089AA9C");
extern NFS_COPY_READONLY Rdata_0089AAB0 rdata_0089AAB0 __asm__("rdata_0089AAB0");
extern NFS_COPY_READONLY Rdata_0089AAC0 rdata_0089AAC0 __asm__("rdata_0089AAC0");
extern NFS_COPY_READONLY Rdata_0089AAD8 rdata_0089AAD8 __asm__("rdata_0089AAD8");
extern NFS_COPY_READONLY Rdata_0089AC80 rdata_0089AC80 __asm__("rdata_0089AC80");
extern NFS_COPY_READONLY Rdata_0089AE20 rdata_0089AE20 __asm__("rdata_0089AE20");
extern NFS_COPY_READONLY Rdata_0089B018 rdata_0089B018 __asm__("rdata_0089B018");
extern NFS_COPY_READONLY Rdata_0089B028 rdata_0089B028 __asm__("rdata_0089B028");
extern NFS_COPY_READONLY float rdata_0089B050 __asm__("rdata_0089B050");
extern NFS_COPY_READONLY Rdata_0089B0C8 rdata_0089B0C8 __asm__("rdata_0089B0C8");
extern NFS_COPY_READONLY Rdata_0089B340 rdata_0089B340 __asm__("rdata_0089B340");
extern NFS_COPY_READONLY Rdata_0089B378 rdata_0089B378 __asm__("rdata_0089B378");
extern NFS_COPY_READONLY Rdata_0089B628 rdata_0089B628 __asm__("rdata_0089B628");
extern NFS_COPY_READONLY Rdata_0089B63C rdata_0089B63C __asm__("rdata_0089B63C");
extern NFS_COPY_READONLY Rdata_0089B650 rdata_0089B650 __asm__("rdata_0089B650");
extern NFS_COPY_READONLY Rdata_0089B6D8 rdata_0089B6D8 __asm__("rdata_0089B6D8");
extern NFS_COPY_READONLY Rdata_0089C2BC rdata_0089C2BC __asm__("rdata_0089C2BC");
extern NFS_COPY_READONLY Rdata_0089D1F0 rdata_0089D1F0 __asm__("rdata_0089D1F0");
extern NFS_COPY_READONLY Rdata_0089D5A0 rdata_0089D5A0 __asm__("rdata_0089D5A0");
extern NFS_COPY_READONLY Rdata_0089D5B4 rdata_0089D5B4 __asm__("rdata_0089D5B4");
extern NFS_COPY_READONLY Rdata_0089D5BC rdata_0089D5BC __asm__("rdata_0089D5BC");
extern NFS_COPY_READONLY Rdata_0089D5D8 rdata_0089D5D8 __asm__("rdata_0089D5D8");
extern NFS_COPY_READONLY Rdata_0089D5E8 rdata_0089D5E8 __asm__("rdata_0089D5E8");
extern NFS_COPY_READONLY Rdata_0089D608 rdata_0089D608 __asm__("rdata_0089D608");
extern NFS_COPY_READONLY Rdata_0089D61C rdata_0089D61C __asm__("rdata_0089D61C");
extern NFS_COPY_READONLY Rdata_0089D638 rdata_0089D638 __asm__("rdata_0089D638");
extern NFS_COPY_READONLY Rdata_0089D648 rdata_0089D648 __asm__("rdata_0089D648");
extern NFS_COPY_READONLY Rdata_0089D668 rdata_0089D668 __asm__("rdata_0089D668");
extern NFS_COPY_READONLY Rdata_0089D688 rdata_0089D688 __asm__("rdata_0089D688");
extern NFS_COPY_READONLY Rdata_0089D6A0 rdata_0089D6A0 __asm__("rdata_0089D6A0");
extern NFS_COPY_READONLY Rdata_0089D6BC rdata_0089D6BC __asm__("rdata_0089D6BC");
extern NFS_COPY_READONLY Rdata_0089D6CC rdata_0089D6CC __asm__("rdata_0089D6CC");
extern NFS_COPY_READONLY Rdata_0089D748 rdata_0089D748 __asm__("rdata_0089D748");
extern NFS_COPY_READONLY float rdata_0089D8D0 __asm__("rdata_0089D8D0");
extern NFS_COPY_READONLY Rdata_0089D8D4 rdata_0089D8D4 __asm__("rdata_0089D8D4");
extern NFS_COPY_READONLY Rdata_0089D998 rdata_0089D998 __asm__("rdata_0089D998");
extern NFS_COPY_READONLY Rdata_0089DA48 rdata_0089DA48 __asm__("rdata_0089DA48");
extern NFS_COPY_READONLY Rdata_0089DB64 rdata_0089DB64 __asm__("rdata_0089DB64");
extern NFS_COPY_READONLY Rdata_0089DB94 rdata_0089DB94 __asm__("rdata_0089DB94");
extern NFS_COPY_READONLY Rdata_0089DCC8 rdata_0089DCC8 __asm__("rdata_0089DCC8");
extern NFS_COPY_READONLY Rdata_0089DD80 rdata_0089DD80 __asm__("rdata_0089DD80");
extern NFS_COPY_READONLY Rdata_0089DDE4 rdata_0089DDE4 __asm__("rdata_0089DDE4");
extern NFS_COPY_READONLY Rdata_0089E17C rdata_0089E17C __asm__("rdata_0089E17C");
extern NFS_COPY_READONLY Rdata_0089E228 rdata_0089E228 __asm__("rdata_0089E228");
extern NFS_COPY_READONLY Rdata_0089E264 rdata_0089E264 __asm__("rdata_0089E264");
extern NFS_COPY_READONLY Rdata_0089E270 rdata_0089E270 __asm__("rdata_0089E270");
extern NFS_COPY_READONLY Rdata_0089E2C4 rdata_0089E2C4 __asm__("rdata_0089E2C4");
extern NFS_COPY_READONLY Rdata_0089E2CC rdata_0089E2CC __asm__("rdata_0089E2CC");
extern NFS_COPY_READONLY Rdata_0089E38C rdata_0089E38C __asm__("rdata_0089E38C");
extern NFS_COPY_READONLY Rdata_0089E3A8 rdata_0089E3A8 __asm__("rdata_0089E3A8");
extern NFS_COPY_READONLY Rdata_0089E778 rdata_0089E778 __asm__("rdata_0089E778");
extern NFS_COPY_READONLY Rdata_0089E808 rdata_0089E808 __asm__("rdata_0089E808");
extern NFS_COPY_READONLY Rdata_0089E98C rdata_0089E98C __asm__("rdata_0089E98C");
extern NFS_COPY_READONLY Rdata_0089E994 rdata_0089E994 __asm__("rdata_0089E994");
extern NFS_COPY_READONLY Rdata_0089E9A8 rdata_0089E9A8 __asm__("rdata_0089E9A8");
extern NFS_COPY_READONLY Rdata_0089E9B0 rdata_0089E9B0 __asm__("rdata_0089E9B0");
extern NFS_COPY_READONLY Rdata_0089E9B8 rdata_0089E9B8 __asm__("rdata_0089E9B8");
extern NFS_COPY_READONLY Rdata_0089E9C0 rdata_0089E9C0 __asm__("rdata_0089E9C0");
extern NFS_COPY_READONLY Rdata_0089E9C8 rdata_0089E9C8 __asm__("rdata_0089E9C8");
extern NFS_COPY_READONLY Rdata_0089E9D0 rdata_0089E9D0 __asm__("rdata_0089E9D0");
extern NFS_COPY_READONLY Rdata_0089E9D8 rdata_0089E9D8 __asm__("rdata_0089E9D8");
extern NFS_COPY_READONLY Rdata_0089E9E0 rdata_0089E9E0 __asm__("rdata_0089E9E0");
extern NFS_COPY_READONLY Rdata_0089EB60 rdata_0089EB60 __asm__("rdata_0089EB60");
extern NFS_COPY_READONLY NfsDouble rdata_0089EB88 __asm__("rdata_0089EB88");
extern NFS_COPY_READONLY Rdata_0089EBF8 rdata_0089EBF8 __asm__("rdata_0089EBF8");
extern NFS_COPY_READONLY Rdata_0089F018 rdata_0089F018 __asm__("rdata_0089F018");
extern NFS_COPY_READONLY Rdata_0089F1C0 rdata_0089F1C0 __asm__("rdata_0089F1C0");
extern NFS_COPY_READONLY float rdata_0089F250 __asm__("rdata_0089F250");
extern NFS_COPY_READONLY Rdata_0089F6FC rdata_0089F6FC __asm__("rdata_0089F6FC");
extern NFS_COPY_READONLY Rdata_0089FC00 rdata_0089FC00 __asm__("rdata_0089FC00");
extern NFS_COPY_READONLY float rdata_008A0294 __asm__("rdata_008A0294");
extern NFS_COPY_READONLY float rdata_008A0298 __asm__("rdata_008A0298");
extern NFS_COPY_READONLY Rdata_008A0488 rdata_008A0488 __asm__("rdata_008A0488");
extern NFS_COPY_READONLY Rdata_008A0498 rdata_008A0498 __asm__("rdata_008A0498");
extern NFS_COPY_READONLY Rdata_008A04F0 rdata_008A04F0 __asm__("rdata_008A04F0");
extern NFS_COPY_READONLY Rdata_008A051C rdata_008A051C __asm__("rdata_008A051C");
extern NFS_COPY_READONLY Rdata_008A0534 rdata_008A0534 __asm__("rdata_008A0534");
extern NFS_COPY_READONLY Rdata_008A055C rdata_008A055C __asm__("rdata_008A055C");
extern NFS_COPY_READONLY Rdata_008A05C4 rdata_008A05C4 __asm__("rdata_008A05C4");
extern NFS_COPY_READONLY Rdata_008A06D4 rdata_008A06D4 __asm__("rdata_008A06D4");
extern NFS_COPY_READONLY Rdata_008A06FC rdata_008A06FC __asm__("rdata_008A06FC");
extern NFS_COPY_READONLY float rdata_008A0718 __asm__("rdata_008A0718");
extern NFS_COPY_READONLY Rdata_008A0D64 rdata_008A0D64 __asm__("rdata_008A0D64");
extern NFS_COPY_READONLY Rdata_008A0D78 rdata_008A0D78 __asm__("rdata_008A0D78");
extern NFS_COPY_READONLY Rdata_008A0DA4 rdata_008A0DA4 __asm__("rdata_008A0DA4");
extern NFS_COPY_READONLY Rdata_008A0DAC rdata_008A0DAC __asm__("rdata_008A0DAC");
extern NFS_COPY_READONLY Rdata_008A0DBC rdata_008A0DBC __asm__("rdata_008A0DBC");
extern NFS_COPY_READONLY float rdata_008A0E50 __asm__("rdata_008A0E50");
extern NFS_COPY_READONLY Rdata_008A0E9C rdata_008A0E9C __asm__("rdata_008A0E9C");
extern NFS_COPY_READONLY Rdata_008A0EC4 rdata_008A0EC4 __asm__("rdata_008A0EC4");
extern NFS_COPY_READONLY Rdata_008A1044 rdata_008A1044 __asm__("rdata_008A1044");
extern NFS_COPY_READONLY Rdata_008A1584 rdata_008A1584 __asm__("rdata_008A1584");
extern NFS_COPY_READONLY Rdata_008A17C8 rdata_008A17C8 __asm__("rdata_008A17C8");
extern NFS_COPY_READONLY Rdata_008A1DC0 rdata_008A1DC0 __asm__("rdata_008A1DC0");
extern NFS_COPY_READONLY Rdata_008A1E80 rdata_008A1E80 __asm__("rdata_008A1E80");
extern NFS_COPY_READONLY Rdata_008A26E0 rdata_008A26E0 __asm__("rdata_008A26E0");
extern NFS_COPY_READONLY Rdata_008A2784 rdata_008A2784 __asm__("rdata_008A2784");
extern NFS_COPY_READONLY Rdata_008A2790 rdata_008A2790 __asm__("rdata_008A2790");
extern NFS_COPY_READONLY Rdata_008A2EF0 rdata_008A2EF0 __asm__("rdata_008A2EF0");
extern NFS_COPY_READONLY float rdata_008A2FB4 __asm__("rdata_008A2FB4");
extern NFS_COPY_READONLY float rdata_008A2FB8 __asm__("rdata_008A2FB8");
extern NFS_COPY_READONLY float rdata_008A2FBC __asm__("rdata_008A2FBC");
extern NFS_COPY_READONLY uint32_t rdata_008A2FC0 __asm__("rdata_008A2FC0");
extern NFS_COPY_READONLY uint32_t rdata_008A2FC4 __asm__("rdata_008A2FC4");
extern NFS_COPY_READONLY uint32_t rdata_008A2FC8 __asm__("rdata_008A2FC8");
extern NFS_COPY_READONLY uint32_t rdata_008A2FCC __asm__("rdata_008A2FCC");
extern NFS_COPY_READONLY uint32_t rdata_008A2FD0 __asm__("rdata_008A2FD0");
extern NFS_COPY_READONLY uint32_t rdata_008A2FD4 __asm__("rdata_008A2FD4");
extern NFS_COPY_READONLY uint32_t rdata_008A2FD8 __asm__("rdata_008A2FD8");
extern NFS_COPY_READONLY Rdata_008A2FDC rdata_008A2FDC __asm__("rdata_008A2FDC");
extern NFS_COPY_READONLY Rdata_008A3028 rdata_008A3028 __asm__("rdata_008A3028");
extern NFS_COPY_READONLY float rdata_008A3624 __asm__("rdata_008A3624");
extern NFS_COPY_READONLY float rdata_008A3874 __asm__("rdata_008A3874");
extern NFS_COPY_READONLY Rdata_008A3878 rdata_008A3878 __asm__("rdata_008A3878");
extern NFS_COPY_READONLY Rdata_008A3A3C rdata_008A3A3C __asm__("rdata_008A3A3C");
extern NFS_COPY_READONLY Rdata_008A3A7C rdata_008A3A7C __asm__("rdata_008A3A7C");
extern NFS_COPY_READONLY Rdata_008A3A8C rdata_008A3A8C __asm__("rdata_008A3A8C");
extern NFS_COPY_READONLY Rdata_008A3AD0 rdata_008A3AD0 __asm__("rdata_008A3AD0");
extern NFS_COPY_READONLY Rdata_008A3AE8 rdata_008A3AE8 __asm__("rdata_008A3AE8");
extern NFS_COPY_READONLY Rdata_008A3FB4 rdata_008A3FB4 __asm__("rdata_008A3FB4");
extern NFS_COPY_READONLY Rdata_008A4750 rdata_008A4750 __asm__("rdata_008A4750");
extern NFS_COPY_READONLY Rdata_008A475C rdata_008A475C __asm__("rdata_008A475C");
extern NFS_COPY_READONLY Rdata_008A47F8 rdata_008A47F8 __asm__("rdata_008A47F8");
extern NFS_COPY_READONLY Rdata_008A535C rdata_008A535C __asm__("rdata_008A535C");
extern NFS_COPY_READONLY Rdata_008A53BC rdata_008A53BC __asm__("rdata_008A53BC");
extern NFS_COPY_READONLY Rdata_008A56BC rdata_008A56BC __asm__("rdata_008A56BC");
extern NFS_COPY_READONLY Rdata_008A56C8 rdata_008A56C8 __asm__("rdata_008A56C8");
extern NFS_COPY_READONLY Rdata_008A56D4 rdata_008A56D4 __asm__("rdata_008A56D4");
extern NFS_COPY_READONLY Rdata_008A56E0 rdata_008A56E0 __asm__("rdata_008A56E0");
extern NFS_COPY_READONLY Rdata_008A56EC rdata_008A56EC __asm__("rdata_008A56EC");
extern NFS_COPY_READONLY Rdata_008A56F8 rdata_008A56F8 __asm__("rdata_008A56F8");
extern NFS_COPY_READONLY Rdata_008A5704 rdata_008A5704 __asm__("rdata_008A5704");
extern NFS_COPY_READONLY Rdata_008A5710 rdata_008A5710 __asm__("rdata_008A5710");
extern NFS_COPY_READONLY Rdata_008A571C rdata_008A571C __asm__("rdata_008A571C");
extern NFS_COPY_READONLY Rdata_008A5728 rdata_008A5728 __asm__("rdata_008A5728");
extern NFS_COPY_READONLY Rdata_008A5734 rdata_008A5734 __asm__("rdata_008A5734");
extern NFS_COPY_READONLY Rdata_008A5740 rdata_008A5740 __asm__("rdata_008A5740");
extern NFS_COPY_READONLY Rdata_008A574C rdata_008A574C __asm__("rdata_008A574C");
extern NFS_COPY_READONLY Rdata_008A5754 rdata_008A5754 __asm__("rdata_008A5754");
extern NFS_COPY_READONLY Rdata_008A5760 rdata_008A5760 __asm__("rdata_008A5760");
extern NFS_COPY_READONLY Rdata_008A576C rdata_008A576C __asm__("rdata_008A576C");
extern NFS_COPY_READONLY Rdata_008A5778 rdata_008A5778 __asm__("rdata_008A5778");
extern NFS_COPY_READONLY Rdata_008A5784 rdata_008A5784 __asm__("rdata_008A5784");
extern NFS_COPY_READONLY Rdata_008A5790 rdata_008A5790 __asm__("rdata_008A5790");
extern NFS_COPY_READONLY Rdata_008A579C rdata_008A579C __asm__("rdata_008A579C");
extern NFS_COPY_READONLY Rdata_008A57AC rdata_008A57AC __asm__("rdata_008A57AC");
extern NFS_COPY_READONLY Rdata_008A57B4 rdata_008A57B4 __asm__("rdata_008A57B4");
extern NFS_COPY_READONLY Rdata_008A57BC rdata_008A57BC __asm__("rdata_008A57BC");
extern NFS_COPY_READONLY Rdata_008A57C8 rdata_008A57C8 __asm__("rdata_008A57C8");
extern NFS_COPY_READONLY Rdata_008A57D4 rdata_008A57D4 __asm__("rdata_008A57D4");
extern NFS_COPY_READONLY Rdata_008A57E0 rdata_008A57E0 __asm__("rdata_008A57E0");
extern NFS_COPY_READONLY Rdata_008A57EC rdata_008A57EC __asm__("rdata_008A57EC");
extern NFS_COPY_READONLY Rdata_008A57F4 rdata_008A57F4 __asm__("rdata_008A57F4");
extern NFS_COPY_READONLY Rdata_008A57FC rdata_008A57FC __asm__("rdata_008A57FC");
extern NFS_COPY_READONLY Rdata_008A5804 rdata_008A5804 __asm__("rdata_008A5804");
extern NFS_COPY_READONLY Rdata_008A580C rdata_008A580C __asm__("rdata_008A580C");
extern NFS_COPY_READONLY Rdata_008A5814 rdata_008A5814 __asm__("rdata_008A5814");
extern NFS_COPY_READONLY Rdata_008A5830 rdata_008A5830 __asm__("rdata_008A5830");
extern NFS_COPY_READONLY Rdata_008A5848 rdata_008A5848 __asm__("rdata_008A5848");
extern NFS_COPY_READONLY Rdata_008A5858 rdata_008A5858 __asm__("rdata_008A5858");
extern NFS_COPY_READONLY Rdata_008A5868 rdata_008A5868 __asm__("rdata_008A5868");
extern NFS_COPY_READONLY Rdata_008A5878 rdata_008A5878 __asm__("rdata_008A5878");
extern NFS_COPY_READONLY Rdata_008A5888 rdata_008A5888 __asm__("rdata_008A5888");
extern NFS_COPY_READONLY Rdata_008A5898 rdata_008A5898 __asm__("rdata_008A5898");
extern NFS_COPY_READONLY Rdata_008A58A8 rdata_008A58A8 __asm__("rdata_008A58A8");
extern NFS_COPY_READONLY Rdata_008A58B8 rdata_008A58B8 __asm__("rdata_008A58B8");
extern NFS_COPY_READONLY Rdata_008A58C8 rdata_008A58C8 __asm__("rdata_008A58C8");
extern NFS_COPY_READONLY Rdata_008A58DC rdata_008A58DC __asm__("rdata_008A58DC");
extern NFS_COPY_READONLY Rdata_008A58F0 rdata_008A58F0 __asm__("rdata_008A58F0");
extern NFS_COPY_READONLY Rdata_008A5900 rdata_008A5900 __asm__("rdata_008A5900");
extern NFS_COPY_READONLY Rdata_008A5914 rdata_008A5914 __asm__("rdata_008A5914");
extern NFS_COPY_READONLY Rdata_008A5928 rdata_008A5928 __asm__("rdata_008A5928");
extern NFS_COPY_READONLY Rdata_008A5930 rdata_008A5930 __asm__("rdata_008A5930");
extern NFS_COPY_READONLY Rdata_008A5938 rdata_008A5938 __asm__("rdata_008A5938");
extern NFS_COPY_READONLY Rdata_008A5940 rdata_008A5940 __asm__("rdata_008A5940");
extern NFS_COPY_READONLY Rdata_008A5948 rdata_008A5948 __asm__("rdata_008A5948");
extern NFS_COPY_READONLY Rdata_008A5958 rdata_008A5958 __asm__("rdata_008A5958");
extern NFS_COPY_READONLY Rdata_008A5968 rdata_008A5968 __asm__("rdata_008A5968");
extern NFS_COPY_READONLY Rdata_008A5978 rdata_008A5978 __asm__("rdata_008A5978");
extern NFS_COPY_READONLY Rdata_008A5988 rdata_008A5988 __asm__("rdata_008A5988");
extern NFS_COPY_READONLY Rdata_008A599C rdata_008A599C __asm__("rdata_008A599C");
extern NFS_COPY_READONLY Rdata_008A59B0 rdata_008A59B0 __asm__("rdata_008A59B0");
extern NFS_COPY_READONLY Rdata_008A59C4 rdata_008A59C4 __asm__("rdata_008A59C4");
extern NFS_COPY_READONLY Rdata_008A59D4 rdata_008A59D4 __asm__("rdata_008A59D4");
extern NFS_COPY_READONLY Rdata_008A59E8 rdata_008A59E8 __asm__("rdata_008A59E8");
extern NFS_COPY_READONLY Rdata_008A59FC rdata_008A59FC __asm__("rdata_008A59FC");
extern NFS_COPY_READONLY Rdata_008A5A14 rdata_008A5A14 __asm__("rdata_008A5A14");
extern NFS_COPY_READONLY Rdata_008A5A24 rdata_008A5A24 __asm__("rdata_008A5A24");
extern NFS_COPY_READONLY Rdata_008A5A3C rdata_008A5A3C __asm__("rdata_008A5A3C");
extern NFS_COPY_READONLY Rdata_008A5A54 rdata_008A5A54 __asm__("rdata_008A5A54");
extern NFS_COPY_READONLY Rdata_008A5A6C rdata_008A5A6C __asm__("rdata_008A5A6C");
extern NFS_COPY_READONLY Rdata_008A5A84 rdata_008A5A84 __asm__("rdata_008A5A84");
extern NFS_COPY_READONLY Rdata_008A5A98 rdata_008A5A98 __asm__("rdata_008A5A98");
extern NFS_COPY_READONLY Rdata_008A6244 rdata_008A6244 __asm__("rdata_008A6244");
extern NFS_COPY_READONLY Rdata_008A6258 rdata_008A6258 __asm__("rdata_008A6258");
extern NFS_COPY_READONLY Rdata_008A626C rdata_008A626C __asm__("rdata_008A626C");
extern NFS_COPY_READONLY Rdata_008A6280 rdata_008A6280 __asm__("rdata_008A6280");
extern NFS_COPY_READONLY Rdata_008A6294 rdata_008A6294 __asm__("rdata_008A6294");
extern NFS_COPY_READONLY Rdata_008A62A8 rdata_008A62A8 __asm__("rdata_008A62A8");
extern NFS_COPY_READONLY Rdata_008A62C0 rdata_008A62C0 __asm__("rdata_008A62C0");
extern NFS_COPY_READONLY Rdata_008A66F8 rdata_008A66F8 __asm__("rdata_008A66F8");
extern NFS_COPY_READONLY Rdata_008A6738 rdata_008A6738 __asm__("rdata_008A6738");
extern NFS_COPY_READONLY Rdata_008A67FC rdata_008A67FC __asm__("rdata_008A67FC");
extern NFS_COPY_READONLY Rdata_008A6810 rdata_008A6810 __asm__("rdata_008A6810");
extern NFS_COPY_READONLY Rdata_008A6834 rdata_008A6834 __asm__("rdata_008A6834");
extern NFS_COPY_READONLY Rdata_008A6864 rdata_008A6864 __asm__("rdata_008A6864");
extern NFS_COPY_READONLY Rdata_008A687C rdata_008A687C __asm__("rdata_008A687C");
extern NFS_COPY_READONLY Rdata_008A68C0 rdata_008A68C0 __asm__("rdata_008A68C0");
extern NFS_COPY_READONLY Rdata_008A68D4 rdata_008A68D4 __asm__("rdata_008A68D4");
extern NFS_COPY_READONLY Rdata_008A68F0 rdata_008A68F0 __asm__("rdata_008A68F0");
extern NFS_COPY_READONLY Rdata_008A690C rdata_008A690C __asm__("rdata_008A690C");
extern NFS_COPY_READONLY Rdata_008A6948 rdata_008A6948 __asm__("rdata_008A6948");
extern NFS_COPY_READONLY Rdata_008A6960 rdata_008A6960 __asm__("rdata_008A6960");
extern NFS_COPY_READONLY Rdata_008A69F8 rdata_008A69F8 __asm__("rdata_008A69F8");
extern NFS_COPY_READONLY Rdata_008A6A7C rdata_008A6A7C __asm__("rdata_008A6A7C");
extern NFS_COPY_READONLY Rdata_008A6AE8 rdata_008A6AE8 __asm__("rdata_008A6AE8");
extern NFS_COPY_READONLY Rdata_008A6B64 rdata_008A6B64 __asm__("rdata_008A6B64");
extern NFS_COPY_READONLY Rdata_008A6B78 rdata_008A6B78 __asm__("rdata_008A6B78");
extern NFS_COPY_READONLY Rdata_008A6BF8 rdata_008A6BF8 __asm__("rdata_008A6BF8");
extern NFS_COPY_READONLY Rdata_008A6CF0 rdata_008A6CF0 __asm__("rdata_008A6CF0");
extern NFS_COPY_READONLY Rdata_008A6D60 rdata_008A6D60 __asm__("rdata_008A6D60");
extern NFS_COPY_READONLY Rdata_008A6D90 rdata_008A6D90 __asm__("rdata_008A6D90");
extern NFS_COPY_READONLY Rdata_008A6DAC rdata_008A6DAC __asm__("rdata_008A6DAC");
extern NFS_COPY_READONLY Rdata_008A6DD4 rdata_008A6DD4 __asm__("rdata_008A6DD4");
extern NFS_COPY_READONLY Rdata_008A6E00 rdata_008A6E00 __asm__("rdata_008A6E00");
extern NFS_COPY_READONLY Rdata_008A6E1C rdata_008A6E1C __asm__("rdata_008A6E1C");
extern NFS_COPY_READONLY Rdata_008A6E54 rdata_008A6E54 __asm__("rdata_008A6E54");
extern NFS_COPY_READONLY Rdata_008A6F18 rdata_008A6F18 __asm__("rdata_008A6F18");
extern NFS_COPY_READONLY Rdata_008A6F30 rdata_008A6F30 __asm__("rdata_008A6F30");
extern NFS_COPY_READONLY Rdata_008A6F44 rdata_008A6F44 __asm__("rdata_008A6F44");
extern NFS_COPY_READONLY Rdata_008A6F84 rdata_008A6F84 __asm__("rdata_008A6F84");
extern NFS_COPY_READONLY Rdata_008A6FB8 rdata_008A6FB8 __asm__("rdata_008A6FB8");
extern NFS_COPY_READONLY Rdata_008A7000 rdata_008A7000 __asm__("rdata_008A7000");
extern NFS_COPY_READONLY Rdata_008A7030 rdata_008A7030 __asm__("rdata_008A7030");
extern NFS_COPY_READONLY Rdata_008A7044 rdata_008A7044 __asm__("rdata_008A7044");
extern NFS_COPY_READONLY Rdata_008A709C rdata_008A709C __asm__("rdata_008A709C");
extern NFS_COPY_READONLY Rdata_008A70F8 rdata_008A70F8 __asm__("rdata_008A70F8");
extern NFS_COPY_READONLY Rdata_008A7118 rdata_008A7118 __asm__("rdata_008A7118");
extern NFS_COPY_READONLY Rdata_008A7128 rdata_008A7128 __asm__("rdata_008A7128");
extern NFS_COPY_READONLY Rdata_008A7164 rdata_008A7164 __asm__("rdata_008A7164");
extern NFS_COPY_READONLY Rdata_008A7194 rdata_008A7194 __asm__("rdata_008A7194");
extern NFS_COPY_READONLY Rdata_008A71EC rdata_008A71EC __asm__("rdata_008A71EC");
extern NFS_COPY_READONLY Rdata_008A7230 rdata_008A7230 __asm__("rdata_008A7230");
extern NFS_COPY_READONLY Rdata_008A72D0 rdata_008A72D0 __asm__("rdata_008A72D0");
extern NFS_COPY_READONLY Rdata_008A72F0 rdata_008A72F0 __asm__("rdata_008A72F0");
extern NFS_COPY_READONLY Rdata_008A7314 rdata_008A7314 __asm__("rdata_008A7314");
extern NFS_COPY_READONLY Rdata_008A736C rdata_008A736C __asm__("rdata_008A736C");
extern NFS_COPY_READONLY Rdata_008A7380 rdata_008A7380 __asm__("rdata_008A7380");
extern NFS_COPY_READONLY Rdata_008A73B8 rdata_008A73B8 __asm__("rdata_008A73B8");
extern NFS_COPY_READONLY Rdata_008A7400 rdata_008A7400 __asm__("rdata_008A7400");
extern NFS_COPY_READONLY Rdata_008A7478 rdata_008A7478 __asm__("rdata_008A7478");
extern NFS_COPY_READONLY Rdata_008A749C rdata_008A749C __asm__("rdata_008A749C");
extern NFS_COPY_READONLY Rdata_008A7500 rdata_008A7500 __asm__("rdata_008A7500");
extern NFS_COPY_READONLY Rdata_008A7554 rdata_008A7554 __asm__("rdata_008A7554");
extern NFS_COPY_READONLY Rdata_008A7584 rdata_008A7584 __asm__("rdata_008A7584");
extern NFS_COPY_READONLY Rdata_008A7598 rdata_008A7598 __asm__("rdata_008A7598");
extern NFS_COPY_READONLY Rdata_008A75B0 rdata_008A75B0 __asm__("rdata_008A75B0");
extern NFS_COPY_READONLY Rdata_008A75D8 rdata_008A75D8 __asm__("rdata_008A75D8");
extern NFS_COPY_READONLY Rdata_008A75F0 rdata_008A75F0 __asm__("rdata_008A75F0");
extern NFS_COPY_READONLY Rdata_008A7620 rdata_008A7620 __asm__("rdata_008A7620");
extern NFS_COPY_READONLY Rdata_008A7630 rdata_008A7630 __asm__("rdata_008A7630");
extern NFS_COPY_READONLY Rdata_008A7654 rdata_008A7654 __asm__("rdata_008A7654");
extern NFS_COPY_READONLY Rdata_008A7664 rdata_008A7664 __asm__("rdata_008A7664");
extern NFS_COPY_READONLY Rdata_008A7678 rdata_008A7678 __asm__("rdata_008A7678");
extern NFS_COPY_READONLY Rdata_008A76D8 rdata_008A76D8 __asm__("rdata_008A76D8");
extern NFS_COPY_READONLY Rdata_008A76F4 rdata_008A76F4 __asm__("rdata_008A76F4");
extern NFS_COPY_READONLY Rdata_008A7A6C rdata_008A7A6C __asm__("rdata_008A7A6C");
extern NFS_COPY_READONLY Rdata_008A7B00 rdata_008A7B00 __asm__("rdata_008A7B00");
extern NFS_COPY_READONLY Rdata_008A7B9C rdata_008A7B9C __asm__("rdata_008A7B9C");
extern NFS_COPY_READONLY Rdata_008A7C18 rdata_008A7C18 __asm__("rdata_008A7C18");
extern NFS_COPY_READONLY Rdata_008A7C20 rdata_008A7C20 __asm__("rdata_008A7C20");
extern NFS_COPY_READONLY Rdata_008A7C9C rdata_008A7C9C __asm__("rdata_008A7C9C");
extern NFS_COPY_READONLY Rdata_008A7CB0 rdata_008A7CB0 __asm__("rdata_008A7CB0");
extern NFS_COPY_READONLY Rdata_008A7D78 rdata_008A7D78 __asm__("rdata_008A7D78");
extern NFS_COPY_READONLY Rdata_008A7D98 rdata_008A7D98 __asm__("rdata_008A7D98");
extern NFS_COPY_READONLY Rdata_008A7DB8 rdata_008A7DB8 __asm__("rdata_008A7DB8");
extern NFS_COPY_READONLY Rdata_008A7DC4 rdata_008A7DC4 __asm__("rdata_008A7DC4");
extern NFS_COPY_READONLY float rdata_008A7DDC __asm__("rdata_008A7DDC");
extern NFS_COPY_READONLY Rdata_008A7DE4 rdata_008A7DE4 __asm__("rdata_008A7DE4");
extern NFS_COPY_READONLY Rdata_008A87A8 rdata_008A87A8 __asm__("rdata_008A87A8");
extern NFS_COPY_READONLY Rdata_008A8884 rdata_008A8884 __asm__("rdata_008A8884");
extern NFS_COPY_READONLY Rdata_008A8910 rdata_008A8910 __asm__("rdata_008A8910");
extern NFS_COPY_READONLY Rdata_008A8984 rdata_008A8984 __asm__("rdata_008A8984");
extern NFS_COPY_READONLY Rdata_008A89E4 rdata_008A89E4 __asm__("rdata_008A89E4");
extern NFS_COPY_READONLY Rdata_008A8AA0 rdata_008A8AA0 __asm__("rdata_008A8AA0");
extern NFS_COPY_READONLY Rdata_008A8AE8 rdata_008A8AE8 __asm__("rdata_008A8AE8");
extern NFS_COPY_READONLY float rdata_008A8DB4 __asm__("rdata_008A8DB4");
extern NFS_COPY_READONLY Rdata_008A8EF4 rdata_008A8EF4 __asm__("rdata_008A8EF4");
extern NFS_COPY_READONLY Rdata_008A922C rdata_008A922C __asm__("rdata_008A922C");
extern NFS_COPY_READONLY Rdata_008A927C rdata_008A927C __asm__("rdata_008A927C");
extern NFS_COPY_READONLY Rdata_008A92D4 rdata_008A92D4 __asm__("rdata_008A92D4");
extern NFS_COPY_READONLY float rdata_008A9388 __asm__("rdata_008A9388");
extern NFS_COPY_READONLY float rdata_008A938C __asm__("rdata_008A938C");
extern NFS_COPY_READONLY float rdata_008A9390 __asm__("rdata_008A9390");
extern NFS_COPY_READONLY float rdata_008A9398 __asm__("rdata_008A9398");
extern NFS_COPY_READONLY float rdata_008A939C __asm__("rdata_008A939C");
extern NFS_COPY_READONLY Rdata_008A93A0 rdata_008A93A0 __asm__("rdata_008A93A0");
extern NFS_COPY_READONLY Rdata_008A93EC rdata_008A93EC __asm__("rdata_008A93EC");
extern NFS_COPY_READONLY Rdata_008A9478 rdata_008A9478 __asm__("rdata_008A9478");
extern NFS_COPY_READONLY Rdata_008A94A0 rdata_008A94A0 __asm__("rdata_008A94A0");
extern NFS_COPY_READONLY Rdata_008A94E4 rdata_008A94E4 __asm__("rdata_008A94E4");
extern NFS_COPY_READONLY float rdata_008A9500 __asm__("rdata_008A9500");
extern NFS_COPY_READONLY Rdata_008A9DD8 rdata_008A9DD8 __asm__("rdata_008A9DD8");
extern NFS_COPY_READONLY Rdata_008AA27C rdata_008AA27C __asm__("rdata_008AA27C");
extern NFS_COPY_READONLY Rdata_008AA518 rdata_008AA518 __asm__("rdata_008AA518");
extern NFS_COPY_READONLY Rdata_008AA638 rdata_008AA638 __asm__("rdata_008AA638");
extern NFS_COPY_READONLY Rdata_008AAA10 rdata_008AAA10 __asm__("rdata_008AAA10");
extern NFS_COPY_READONLY Rdata_008AABD8 rdata_008AABD8 __asm__("rdata_008AABD8");
extern NFS_COPY_READONLY Rdata_008AABE0 rdata_008AABE0 __asm__("rdata_008AABE0");
extern NFS_COPY_READONLY float rdata_008AAC1C __asm__("rdata_008AAC1C");
extern NFS_COPY_READONLY Rdata_008AAC20 rdata_008AAC20 __asm__("rdata_008AAC20");
extern NFS_COPY_READONLY float rdata_008AAC74 __asm__("rdata_008AAC74");
extern NFS_COPY_READONLY float rdata_008AAE88 __asm__("rdata_008AAE88");
extern NFS_COPY_READONLY float rdata_008AAE8C __asm__("rdata_008AAE8C");
extern NFS_COPY_READONLY float rdata_008AB22C __asm__("rdata_008AB22C");
extern NFS_COPY_READONLY float rdata_008AB230 __asm__("rdata_008AB230");
extern NFS_COPY_READONLY float rdata_008AB238 __asm__("rdata_008AB238");
extern NFS_COPY_READONLY Rdata_008AB250 rdata_008AB250 __asm__("rdata_008AB250");
extern NFS_COPY_READONLY Rdata_008AB388 rdata_008AB388 __asm__("rdata_008AB388");
extern NFS_COPY_READONLY float rdata_008AB69C __asm__("rdata_008AB69C");
extern NFS_COPY_READONLY float rdata_008ABABC __asm__("rdata_008ABABC");
extern NFS_COPY_READONLY Rdata_008AC148 rdata_008AC148 __asm__("rdata_008AC148");
extern NFS_COPY_READONLY Rdata_008ADE98 rdata_008ADE98 __asm__("rdata_008ADE98");
extern NFS_COPY_READONLY float rdata_008AE820 __asm__("rdata_008AE820");
extern NFS_COPY_READONLY Rdata_008AE830 rdata_008AE830 __asm__("rdata_008AE830");
extern NFS_COPY_READONLY Rdata_008AE8F8 rdata_008AE8F8 __asm__("rdata_008AE8F8");
extern NFS_COPY_READONLY Rdata_008AEB6C rdata_008AEB6C __asm__("rdata_008AEB6C");
extern NFS_COPY_READONLY Rdata_008AEB74 rdata_008AEB74 __asm__("rdata_008AEB74");
extern NFS_COPY_READONLY Rdata_008AEB7C rdata_008AEB7C __asm__("rdata_008AEB7C");
extern NFS_COPY_READONLY Rdata_008AF2B8 rdata_008AF2B8 __asm__("rdata_008AF2B8");
extern NFS_COPY_READONLY float rdata_008AF2C0 __asm__("rdata_008AF2C0");
extern NFS_COPY_READONLY float rdata_008AF2C4 __asm__("rdata_008AF2C4");
extern NFS_COPY_READONLY Rdata_008AF2C8 rdata_008AF2C8 __asm__("rdata_008AF2C8");
extern NFS_COPY_READONLY Rdata_008AF2D0 rdata_008AF2D0 __asm__("rdata_008AF2D0");
extern NFS_COPY_READONLY Rdata_008AF58C rdata_008AF58C __asm__("rdata_008AF58C");
extern NFS_COPY_READONLY Rdata_008AF5CC rdata_008AF5CC __asm__("rdata_008AF5CC");
extern NFS_COPY_READONLY Rdata_008AF994 rdata_008AF994 __asm__("rdata_008AF994");
extern NFS_COPY_READONLY float rdata_008AF9F0 __asm__("rdata_008AF9F0");
extern NFS_COPY_READONLY Rdata_008AF9F4 rdata_008AF9F4 __asm__("rdata_008AF9F4");
extern NFS_COPY_READONLY Rdata_008AFB58 rdata_008AFB58 __asm__("rdata_008AFB58");
extern NFS_COPY_READONLY Rdata_008AFB80 rdata_008AFB80 __asm__("rdata_008AFB80");
extern NFS_COPY_READONLY Rdata_008AFFE8 rdata_008AFFE8 __asm__("rdata_008AFFE8");
extern NFS_COPY_READONLY Rdata_008B00C0 rdata_008B00C0 __asm__("rdata_008B00C0");
extern NFS_COPY_READONLY NfsDouble rdata_008B0148 __asm__("rdata_008B0148");
extern NFS_COPY_READONLY NfsDouble rdata_008B0150 __asm__("rdata_008B0150");
extern NFS_COPY_READONLY NfsDouble rdata_008B0158 __asm__("rdata_008B0158");
extern NFS_COPY_READONLY NfsDouble rdata_008B0160 __asm__("rdata_008B0160");
extern NFS_COPY_READONLY NfsDouble rdata_008B0168 __asm__("rdata_008B0168");
extern NFS_COPY_READONLY NfsDouble rdata_008B0170 __asm__("rdata_008B0170");
extern NFS_COPY_READONLY Rdata_008B03CC rdata_008B03CC __asm__("rdata_008B03CC");
extern NFS_COPY_READONLY Rdata_008B0478 rdata_008B0478 __asm__("rdata_008B0478");
extern NFS_COPY_READONLY Rdata_008B0590 rdata_008B0590 __asm__("rdata_008B0590");
extern NFS_COPY_READONLY Rdata_008B05F4 rdata_008B05F4 __asm__("rdata_008B05F4");
extern NFS_COPY_READONLY Rdata_008B0648 rdata_008B0648 __asm__("rdata_008B0648");
extern NFS_COPY_READONLY Rdata_008B0654 rdata_008B0654 __asm__("rdata_008B0654");
extern NFS_COPY_READONLY Rdata_008B06E8 rdata_008B06E8 __asm__("rdata_008B06E8");
extern NFS_COPY_READONLY Rdata_008B08B8 rdata_008B08B8 __asm__("rdata_008B08B8");
extern NFS_COPY_READONLY Rdata_008B0D60 rdata_008B0D60 __asm__("rdata_008B0D60");
extern NFS_COPY_READONLY float rdata_008B0E5C __asm__("rdata_008B0E5C");
extern NFS_COPY_READONLY float rdata_008B0E70 __asm__("rdata_008B0E70");
extern NFS_COPY_READONLY Rdata_008B0E78 rdata_008B0E78 __asm__("rdata_008B0E78");
extern NFS_COPY_READONLY Rdata_008B144C rdata_008B144C __asm__("rdata_008B144C");
extern NFS_COPY_READONLY Rdata_008B1550 rdata_008B1550 __asm__("rdata_008B1550");
extern NFS_COPY_READONLY Rdata_008B15DC rdata_008B15DC __asm__("rdata_008B15DC");
extern NFS_COPY_READONLY Rdata_008B170C rdata_008B170C __asm__("rdata_008B170C");
extern NFS_COPY_READONLY Rdata_008B1CC0 rdata_008B1CC0 __asm__("rdata_008B1CC0");
extern NFS_COPY_READONLY Rdata_008B1D98 rdata_008B1D98 __asm__("rdata_008B1D98");
extern NFS_COPY_READONLY float rdata_008B21E8 __asm__("rdata_008B21E8");
extern NFS_COPY_READONLY Rdata_008B264C rdata_008B264C __asm__("rdata_008B264C");
extern NFS_COPY_READONLY Rdata_008B268C rdata_008B268C __asm__("rdata_008B268C");
extern NFS_COPY_READONLY Rdata_008B2A08 rdata_008B2A08 __asm__("rdata_008B2A08");
extern NFS_COPY_READONLY Rdata_008B2A54 rdata_008B2A54 __asm__("rdata_008B2A54");
extern NFS_COPY_READONLY Rdata_008B2AEC rdata_008B2AEC __asm__("rdata_008B2AEC");
extern NFS_COPY_READONLY Rdata_008B2C0C rdata_008B2C0C __asm__("rdata_008B2C0C");
extern NFS_COPY_READONLY Rdata_008B2E60 rdata_008B2E60 __asm__("rdata_008B2E60");
extern NFS_COPY_READONLY Rdata_008B2F58 rdata_008B2F58 __asm__("rdata_008B2F58");
extern NFS_COPY_READONLY Rdata_008B426C rdata_008B426C __asm__("rdata_008B426C");
extern NFS_COPY_READONLY char rdata_008B46D8[4] __asm__("rdata_008B46D8");
extern NFS_COPY_READONLY Rdata_008B46EC rdata_008B46EC __asm__("rdata_008B46EC");
extern NFS_COPY_READONLY Rdata_008B474C rdata_008B474C __asm__("rdata_008B474C");
extern NFS_COPY_READONLY Rdata_008B47C0 rdata_008B47C0 __asm__("rdata_008B47C0");
extern NFS_COPY_READONLY Rdata_008B480C rdata_008B480C __asm__("rdata_008B480C");
extern NFS_COPY_READONLY Rdata_008B48C0 rdata_008B48C0 __asm__("rdata_008B48C0");
extern NFS_COPY_READONLY Rdata_008B4904 rdata_008B4904 __asm__("rdata_008B4904");
extern NFS_COPY_READONLY Rdata_008B493C rdata_008B493C __asm__("rdata_008B493C");
extern NFS_COPY_READONLY Rdata_008B4C2C rdata_008B4C2C __asm__("rdata_008B4C2C");
extern NFS_COPY_READONLY Rdata_008B4CBC rdata_008B4CBC __asm__("rdata_008B4CBC");
extern NFS_COPY_READONLY Rdata_008B4CF4 rdata_008B4CF4 __asm__("rdata_008B4CF4");
extern NFS_COPY_READONLY Rdata_008B4D94 rdata_008B4D94 __asm__("rdata_008B4D94");
extern NFS_COPY_READONLY Rdata_008B5024 rdata_008B5024 __asm__("rdata_008B5024");
extern NFS_COPY_READONLY Rdata_008B5064 rdata_008B5064 __asm__("rdata_008B5064");
extern NFS_COPY_READONLY Rdata_008B5170 rdata_008B5170 __asm__("rdata_008B5170");
extern NFS_COPY_READONLY Rdata_008B5228 rdata_008B5228 __asm__("rdata_008B5228");
extern NFS_COPY_READONLY float rdata_008B5A0C __asm__("rdata_008B5A0C");
extern NFS_COPY_READONLY Rdata_008B5A90 rdata_008B5A90 __asm__("rdata_008B5A90");
extern NFS_COPY_READONLY Rdata_008B5B18 rdata_008B5B18 __asm__("rdata_008B5B18");
extern NFS_COPY_READONLY Rdata_008B5B1F rdata_008B5B1F __asm__("rdata_008B5B1F");
extern NFS_COPY_READONLY float rdata_008B5B30 __asm__("rdata_008B5B30");
extern NFS_COPY_READONLY Rdata_008B5D54 rdata_008B5D54 __asm__("rdata_008B5D54");
extern NFS_COPY_READONLY Rdata_008B68CC rdata_008B68CC __asm__("rdata_008B68CC");
extern NFS_COPY_READONLY Rdata_008B68F0 rdata_008B68F0 __asm__("rdata_008B68F0");
extern NFS_COPY_READONLY Rdata_008B7180 rdata_008B7180 __asm__("rdata_008B7180");
extern NFS_COPY_READONLY Rdata_008B719C rdata_008B719C __asm__("rdata_008B719C");
extern NFS_COPY_READONLY Rdata_008B71A8 rdata_008B71A8 __asm__("rdata_008B71A8");
extern NFS_COPY_READONLY float rdata_008B71D8 __asm__("rdata_008B71D8");
extern NFS_COPY_READONLY float rdata_008B71DC __asm__("rdata_008B71DC");
extern NFS_COPY_READONLY Rdata_008B71E0 rdata_008B71E0 __asm__("rdata_008B71E0");
extern NFS_COPY_READONLY Rdata_008B9214 rdata_008B9214 __asm__("rdata_008B9214");
extern NFS_COPY_READONLY Rdata_008C18B0 rdata_008C18B0 __asm__("rdata_008C18B0");
extern NFS_COPY_READONLY Rdata_008C1950 rdata_008C1950 __asm__("rdata_008C1950");
extern NFS_COPY_READONLY Rdata_008C1C30 rdata_008C1C30 __asm__("rdata_008C1C30");
extern NFS_COPY_READONLY Rdata_008C1F40 rdata_008C1F40 __asm__("rdata_008C1F40");
extern NFS_COPY_READONLY Rdata_008C1F98 rdata_008C1F98 __asm__("rdata_008C1F98");
extern NFS_COPY_READONLY Rdata_008C2124 rdata_008C2124 __asm__("rdata_008C2124");
extern NFS_COPY_READONLY Rdata_008C220C rdata_008C220C __asm__("rdata_008C220C");
extern NFS_COPY_READONLY Rdata_008C2740 rdata_008C2740 __asm__("rdata_008C2740");
extern NFS_COPY_READONLY Rdata_008C276C rdata_008C276C __asm__("rdata_008C276C");
extern NFS_COPY_READONLY Rdata_008C279C rdata_008C279C __asm__("rdata_008C279C");
extern NFS_COPY_READONLY NfsDouble rdata_008C38A0 __asm__("rdata_008C38A0");
extern NFS_COPY_READONLY NfsDouble rdata_008C38A8 __asm__("rdata_008C38A8");
extern NFS_COPY_READONLY NfsDouble rdata_008C38B0 __asm__("rdata_008C38B0");
extern NFS_COPY_READONLY Rdata_008C5CA8 rdata_008C5CA8 __asm__("rdata_008C5CA8");
extern NFS_COPY_READONLY Rdata_008C620C rdata_008C620C __asm__("rdata_008C620C");
extern NFS_COPY_READONLY Rdata_008C67CC rdata_008C67CC __asm__("rdata_008C67CC");
extern NFS_COPY_READONLY Rdata_008C67F4 rdata_008C67F4 __asm__("rdata_008C67F4");
extern NFS_COPY_READONLY Rdata_008C6A38 rdata_008C6A38 __asm__("rdata_008C6A38");
extern NFS_COPY_READONLY Rdata_008C6B50 rdata_008C6B50 __asm__("rdata_008C6B50");
extern Data_008EB33C data_008EB33C __asm__("data_008EB33C");
extern Data_008EC4E0 data_008EC4E0 __asm__("data_008EC4E0");
extern Data_008EE320 data_008EE320 __asm__("data_008EE320");
extern Data_008EE3A4 data_008EE3A4 __asm__("data_008EE3A4");
extern Data_008EE42C data_008EE42C __asm__("data_008EE42C");
extern NfsCodePtr data_008EE4D0 __asm__("data_008EE4D0");
extern Data_008EE4D4 data_008EE4D4 __asm__("data_008EE4D4");
extern Data_008EE4E4 data_008EE4E4 __asm__("data_008EE4E4");
extern Data_008EF998 data_008EF998 __asm__("data_008EF998");
extern Data_008EFA38 data_008EFA38 __asm__("data_008EFA38");
extern Data_008F2260 data_008F2260 __asm__("data_008F2260");
extern NfsPtr data_008F23E8 __asm__("data_008F23E8");
extern Data_008F2A28 data_008F2A28 __asm__("data_008F2A28");
extern NfsPtr data_008F32B0 __asm__("data_008F32B0");
extern Data_008F3814 data_008F3814 __asm__("data_008F3814");
extern uint32_t data_008F3C44 __asm__("data_008F3C44");
extern Data_008F3F38 data_008F3F38 __asm__("data_008F3F38");
extern uint32_t data_008F42C4 __asm__("data_008F42C4");
extern Data_008F42C8 data_008F42C8 __asm__("data_008F42C8");
extern Data_008F42E8 data_008F42E8 __asm__("data_008F42E8");
extern Data_008F5F40 data_008F5F40 __asm__("data_008F5F40");
extern Data_008F6C80 data_008F6C80 __asm__("data_008F6C80");
extern uint32_t data_008F7DD4 __asm__("data_008F7DD4");
extern uint32_t data_008F815C __asm__("data_008F815C");
extern uint32_t data_008F82F0 __asm__("data_008F82F0");
extern int32_t data_008F82F4 __asm__("data_008F82F4");
extern float data_008F8304 __asm__("data_008F8304");
extern float data_008F8308 __asm__("data_008F8308");
extern uint32_t data_008F830C __asm__("data_008F830C");
extern int32_t data_008F8310 __asm__("data_008F8310");
extern uint32_t data_008F8314 __asm__("data_008F8314");
extern Data_008F8334 data_008F8334 __asm__("data_008F8334");
extern Data_008F834C data_008F834C __asm__("data_008F834C");
extern Data_008F8508 data_008F8508 __asm__("data_008F8508");
extern Data_008F8694 data_008F8694 __asm__("data_008F8694");
extern uint32_t data_008F86E4 __asm__("data_008F86E4");
extern Data_008F86EC data_008F86EC __asm__("data_008F86EC");
extern uint32_t data_008F86F8 __asm__("data_008F86F8");
extern uint32_t data_008F86FC __asm__("data_008F86FC");
extern uint32_t data_008F8700 __asm__("data_008F8700");
extern uint32_t data_008F8704 __asm__("data_008F8704");
extern uint32_t data_008F8708 __asm__("data_008F8708");
extern Data_008F870C data_008F870C __asm__("data_008F870C");
extern Data_008F8718 data_008F8718 __asm__("data_008F8718");
extern Data_008F876C data_008F876C __asm__("data_008F876C");
extern Data_008F87A8 data_008F87A8 __asm__("data_008F87A8");
extern NfsPtr data_008F8AA8 __asm__("data_008F8AA8");
extern float data_008F8AB0 __asm__("data_008F8AB0");
extern float data_008F8DCC __asm__("data_008F8DCC");
extern float data_008F8DD0 __asm__("data_008F8DD0");
extern Data_008F8DD4 data_008F8DD4 __asm__("data_008F8DD4");
extern float data_008F9B0C __asm__("data_008F9B0C");
extern Data_008F9B28 data_008F9B28 __asm__("data_008F9B28");
extern float data_008FAE40 __asm__("data_008FAE40");
extern float data_008FAE64 __asm__("data_008FAE64");
extern float data_008FAE68 __asm__("data_008FAE68");
extern uint32_t data_008FAE6C __asm__("data_008FAE6C");
extern uint32_t data_008FB574 __asm__("data_008FB574");
extern Data_008FBC8C data_008FBC8C __asm__("data_008FBC8C");
extern uint32_t data_008FBD18 __asm__("data_008FBD18");
extern Data_00901748 data_00901748 __asm__("data_00901748");
extern Data_009017AC data_009017AC __asm__("data_009017AC");
extern uint32_t data_009017B8 __asm__("data_009017B8");
extern uint32_t data_009017BC __asm__("data_009017BC");
extern uint32_t data_009017D0 __asm__("data_009017D0");
extern uint32_t data_009017D4 __asm__("data_009017D4");
extern uint32_t data_009017DC __asm__("data_009017DC");
extern uint32_t data_009017E8 __asm__("data_009017E8");
extern uint32_t data_009017EC __asm__("data_009017EC");
extern uint32_t data_009017F4 __asm__("data_009017F4");
extern uint32_t data_009017F8 __asm__("data_009017F8");
extern uint32_t data_009017FC __asm__("data_009017FC");
extern uint32_t data_00901808 __asm__("data_00901808");
extern uint32_t data_00901810 __asm__("data_00901810");
extern uint32_t data_00901818 __asm__("data_00901818");
extern uint32_t data_0090181C __asm__("data_0090181C");
extern uint32_t data_00901820 __asm__("data_00901820");
extern uint32_t data_00901824 __asm__("data_00901824");
extern Data_00901828 data_00901828 __asm__("data_00901828");
extern Data_00901830 data_00901830 __asm__("data_00901830");
extern int32_t data_00901840 __asm__("data_00901840");
extern uint32_t data_00901844 __asm__("data_00901844");
extern int32_t data_0090185C __asm__("data_0090185C");
extern int32_t data_0090187C __asm__("data_0090187C");
extern uint32_t data_00901880 __asm__("data_00901880");
extern uint32_t data_00901884 __asm__("data_00901884");
extern int32_t data_00901890 __asm__("data_00901890");
extern uint32_t data_00901898 __asm__("data_00901898");
extern Data_009018A0 data_009018A0 __asm__("data_009018A0");
extern uint32_t data_009018B0 __asm__("data_009018B0");
extern int32_t data_009018B8 __asm__("data_009018B8");
extern float data_00901B1C __asm__("data_00901B1C");
extern float data_00901BC0 __asm__("data_00901BC0");
extern uint32_t data_00901BC8 __asm__("data_00901BC8");
extern uint32_t data_00902144 __asm__("data_00902144");
extern uint32_t data_00903160 __asm__("data_00903160");
extern Data_009032F0 data_009032F0 __asm__("data_009032F0");
extern Data_00903320 data_00903320 __asm__("data_00903320");
extern Data_00903328 data_00903328 __asm__("data_00903328");
extern float data_00903534 __asm__("data_00903534");
extern float data_00903538 __asm__("data_00903538");
extern int32_t data_0090353C __asm__("data_0090353C");
extern float data_00903548 __asm__("data_00903548");
extern Data_00903554 data_00903554 __asm__("data_00903554");
extern float data_00903658 __asm__("data_00903658");
extern uint32_t data_00903690 __asm__("data_00903690");
extern uint32_t data_00904A00 __asm__("data_00904A00");
extern float data_00904A68 __asm__("data_00904A68");
extern float data_00904B3C __asm__("data_00904B3C");
extern float data_00904B40 __asm__("data_00904B40");
extern Data_009053C8 data_009053C8 __asm__("data_009053C8");
extern NfsPtr data_00905800 __asm__("data_00905800");
extern Data_00905958 data_00905958 __asm__("data_00905958");
extern float data_00905CE4 __asm__("data_00905CE4");
extern uint32_t data_00905DF8 __asm__("data_00905DF8");
extern NfsPtr data_00905E9C __asm__("data_00905E9C");
extern uint32_t data_00906980 __asm__("data_00906980");
extern NfsCodePtr data_00907FA8 __asm__("data_00907FA8");
extern NfsCodePtr data_00909E54 __asm__("data_00909E54");
extern NfsCodePtr data_00909E58 __asm__("data_00909E58");
extern uint32_t data_00909E5C __asm__("data_00909E5C");
extern NfsPtr data_0090D318 __asm__("data_0090D318");
extern NfsPtr data_0090D32C __asm__("data_0090D32C");
extern Data_0090D5E8 data_0090D5E8 __asm__("data_0090D5E8");
extern Data_0090D5EC data_0090D5EC __asm__("data_0090D5EC");
extern uint32_t data_0090D8C8 __asm__("data_0090D8C8");
extern NfsPtr data_0090D8E8 __asm__("data_0090D8E8");
extern NfsPtr data_0090D9D0 __asm__("data_0090D9D0");
extern NfsPtr data_0090D9E4 __asm__("data_0090D9E4");
extern Data_0090DA10 data_0090DA10 __asm__("data_0090DA10");
extern uint32_t data_0090DA14 __asm__("data_0090DA14");
extern uint32_t data_0090DA18 __asm__("data_0090DA18");
extern uint32_t data_0090DA1C __asm__("data_0090DA1C");
extern uint32_t data_0090DA20 __asm__("data_0090DA20");
extern uint32_t data_0090DA24 __asm__("data_0090DA24");
extern Data_0090DAC4 data_0090DAC4 __asm__("data_0090DAC4");
extern uint32_t data_0090DB3C __asm__("data_0090DB3C");
extern NfsPtr data_0090DCBC __asm__("data_0090DCBC");
extern Data_0090DD40 data_0090DD40 __asm__("data_0090DD40");
extern uint32_t bss_0090E630 __asm__("bss_0090E630");
extern uint32_t bss_0090E634 __asm__("bss_0090E634");
extern uint32_t bss_0090E63C __asm__("bss_0090E63C");
extern Bss_00910EE0 bss_00910EE0 __asm__("bss_00910EE0");
extern uint32_t bss_00910EF4 __asm__("bss_00910EF4");
extern Bss_00910EF8 bss_00910EF8 __asm__("bss_00910EF8");
extern uint32_t bss_00911020 __asm__("bss_00911020");
extern uint32_t bss_00911024 __asm__("bss_00911024");
extern Bss_0091102C bss_0091102C __asm__("bss_0091102C");
extern NfsPtr bss_00911050 __asm__("bss_00911050");
extern uint8_t bss_00911054 __asm__("bss_00911054");
extern uint8_t bss_00911055 __asm__("bss_00911055");
extern Bss_00911056 bss_00911056 __asm__("bss_00911056");
extern uint32_t bss_00911098 __asm__("bss_00911098");
extern uint32_t bss_0091109C __asm__("bss_0091109C");
extern uint8_t bss_009110A0 __asm__("bss_009110A0");
extern Bss_009110A1 bss_009110A1 __asm__("bss_009110A1");
extern Bss_009112FC bss_009112FC __asm__("bss_009112FC");
extern float bss_0091133C __asm__("bss_0091133C");
extern Bss_00911360 bss_00911360 __asm__("bss_00911360");
extern NfsPtr bss_00911760 __asm__("bss_00911760");
extern uint32_t bss_00911768 __asm__("bss_00911768");
extern Bss_009117D0 bss_009117D0 __asm__("bss_009117D0");
extern NfsPtr bss_009117F0 __asm__("bss_009117F0");
extern NfsPtr bss_009117F4 __asm__("bss_009117F4");
extern NfsPtr bss_00911800 __asm__("bss_00911800");
extern NfsPtr bss_0091180C __asm__("bss_0091180C");
extern uint32_t bss_00911824 __asm__("bss_00911824");
extern NfsPtr bss_00911F80 __asm__("bss_00911F80");
extern Bss_00911FA8 bss_00911FA8 __asm__("bss_00911FA8");
extern Bss_00912018 bss_00912018 __asm__("bss_00912018");
extern Bss_00912100 bss_00912100 __asm__("bss_00912100");
extern Bss_009123CC bss_009123CC __asm__("bss_009123CC");
extern Bss_00913DB0 bss_00913DB0 __asm__("bss_00913DB0");
extern Bss_00913E10 bss_00913E10 __asm__("bss_00913E10");
extern Bss_00913E70 bss_00913E70 __asm__("bss_00913E70");
extern uint32_t bss_00914260 __asm__("bss_00914260");
extern uint32_t bss_00914264 __asm__("bss_00914264");
extern uint32_t bss_00914268 __asm__("bss_00914268");
extern uint32_t bss_0091426C __asm__("bss_0091426C");
extern uint32_t bss_00914270 __asm__("bss_00914270");
extern uint32_t bss_00914274 __asm__("bss_00914274");
extern uint32_t bss_00914278 __asm__("bss_00914278");
extern uint32_t bss_0091427C __asm__("bss_0091427C");
extern uint32_t bss_00914280 __asm__("bss_00914280");
extern uint32_t bss_00914284 __asm__("bss_00914284");
extern uint32_t bss_00914288 __asm__("bss_00914288");
extern uint32_t bss_0091428C __asm__("bss_0091428C");
extern Bss_009142C8 bss_009142C8 __asm__("bss_009142C8");
extern NfsPtr bss_009142D0 __asm__("bss_009142D0");
extern float bss_009142D8 __asm__("bss_009142D8");
extern Bss_009142DC bss_009142DC __asm__("bss_009142DC");
extern Bss_00914520 bss_00914520 __asm__("bss_00914520");
extern Bss_00914560 bss_00914560 __asm__("bss_00914560");
extern uint32_t bss_00914580 __asm__("bss_00914580");
extern float bss_00914584 __asm__("bss_00914584");
extern Bss_00914588 bss_00914588 __asm__("bss_00914588");
extern Bss_00914614 bss_00914614 __asm__("bss_00914614");
extern Bss_00914660 bss_00914660 __asm__("bss_00914660");
extern Bss_009147A4 bss_009147A4 __asm__("bss_009147A4");
extern Bss_00914958 bss_00914958 __asm__("bss_00914958");
extern Bss_00914B08 bss_00914B08 __asm__("bss_00914B08");
extern uint32_t bss_00915110 __asm__("bss_00915110");
extern uint32_t bss_00915180 __asm__("bss_00915180");
extern NfsPtr bss_00915F84 __asm__("bss_00915F84");
extern Bss_00915F88 bss_00915F88 __asm__("bss_00915F88");
extern uint32_t bss_00915F94 __asm__("bss_00915F94");
extern uint32_t bss_00915F98 __asm__("bss_00915F98");
extern NfsPtr bss_00915FB0 __asm__("bss_00915FB0");
extern NfsPtr bss_00915FB4 __asm__("bss_00915FB4");
extern uint32_t bss_00915FD8 __asm__("bss_00915FD8");
extern uint32_t bss_00915FE0 __asm__("bss_00915FE0");
extern uint32_t bss_00915FE4 __asm__("bss_00915FE4");
extern uint32_t bss_00916040 __asm__("bss_00916040");
extern NfsPtr bss_00916044 __asm__("bss_00916044");
extern uint32_t bss_00916048 __asm__("bss_00916048");
extern NfsPtr bss_00916054 __asm__("bss_00916054");
extern uint32_t bss_00916058 __asm__("bss_00916058");
extern uint32_t bss_0091605C __asm__("bss_0091605C");
extern NfsPtr bss_00916064 __asm__("bss_00916064");
extern NfsPtr bss_00916068 __asm__("bss_00916068");
extern Bss_0091606C bss_0091606C __asm__("bss_0091606C");
extern Bss_009173F8 bss_009173F8 __asm__("bss_009173F8");
extern Bss_00917400 bss_00917400 __asm__("bss_00917400");
extern Bss_00919620 bss_00919620 __asm__("bss_00919620");
extern Bss_00919650 bss_00919650 __asm__("bss_00919650");
extern Bss_009196C0 bss_009196C0 __asm__("bss_009196C0");
extern Bss_00919730 bss_00919730 __asm__("bss_00919730");
extern Bss_00919CD8 bss_00919CD8 __asm__("bss_00919CD8");
extern Bss_00919E20 bss_00919E20 __asm__("bss_00919E20");
extern NfsPtr bss_0091C398 __asm__("online_player_summary_record");
extern Bss_0091C39C bss_0091C39C __asm__("online_player_summary_text");
extern Bss_0091C5BF bss_0091C5BF __asm__("online_player_summary_trailing_byte");
extern NfsPtr bss_0091CA4C __asm__("bss_0091CA4C");
extern Bss_0091CA58 bss_0091CA58 __asm__("bss_0091CA58");
extern uint32_t bss_0091CA60 __asm__("bss_0091CA60");
extern uint32_t bss_0091CA8C __asm__("bss_0091CA8C");
extern Bss_0091CA90 bss_0091CA90 __asm__("bss_0091CA90");
extern NfsPtr bss_0091CAD0 __asm__("bss_0091CAD0");
extern NfsPtr bss_0091CADC __asm__("bss_0091CADC");
extern uint32_t bss_0091CAE4 __asm__("bss_0091CAE4");
extern Bss_0091CB10 bss_0091CB10 __asm__("bss_0091CB10");
extern Bss_0091CB15 bss_0091CB15 __asm__("bss_0091CB15");
extern Bss_0091CB20 bss_0091CB20 __asm__("bss_0091CB20");
extern float bss_0091CEF8 __asm__("bss_0091CEF8");
extern float bss_0091CF04 __asm__("bss_0091CF04");
extern Bss_0091CF28 bss_0091CF28 __asm__("bss_0091CF28");
extern float bss_0091CF38 __asm__("bss_0091CF38");
extern float bss_0091CF3C __asm__("bss_0091CF3C");
extern Bss_0091CF58 bss_0091CF58 __asm__("bss_0091CF58");
extern Bss_0091CF90 bss_0091CF90 __asm__("bss_0091CF90");
extern Bss_0091CF95 bss_0091CF95 __asm__("bss_0091CF95");
extern Bss_0091D3D8 bss_0091D3D8 __asm__("bss_0091D3D8");
extern uint32_t bss_0091DDBC __asm__("bss_0091DDBC");
extern Bss_0091E0C8 bss_0091E0C8 __asm__("bss_0091E0C8");
extern NfsPtr bss_0091E0D0 __asm__("bss_0091E0D0");
extern NfsPtr bss_0091E0D8 __asm__("bss_0091E0D8");
extern Bss_0091E148 bss_0091E148 __asm__("bss_0091E148");
extern NfsPtr bss_0091F150 __asm__("bss_0091F150");
extern NfsPtr bss_0091F1D8 __asm__("bss_0091F1D8");
extern Bss_0091F1E0 bss_0091F1E0 __asm__("bss_0091F1E0");
extern uint32_t bss_0091F1E8 __asm__("bss_0091F1E8");
extern Bss_0091F3FC bss_0091F3FC __asm__("bss_0091F3FC");
extern NfsPtr bss_0091F418 __asm__("bss_0091F418");
extern uint32_t bss_0091F41C __asm__("bss_0091F41C");
extern Bss_0091F430 bss_0091F430 __asm__("bss_0091F430");
extern uint8_t bss_00920389 __asm__("bss_00920389");
extern Bss_0092038A bss_0092038A __asm__("bss_0092038A");
extern NfsPtr bss_0092038C __asm__("bss_0092038C");
extern NfsPtr bss_00920390 __asm__("bss_00920390");
extern NfsPtr bss_00920394 __asm__("bss_00920394");
extern uint32_t bss_009203A4 __asm__("bss_009203A4");
extern float bss_009203A8 __asm__("bss_009203A8");
extern NfsPtr bss_009203B0 __asm__("bss_009203B0");
extern NfsPtr bss_009203B4 __asm__("bss_009203B4");
extern NfsPtr bss_009203C4 __asm__("bss_009203C4");
extern Bss_009205C0 bss_009205C0 __asm__("bss_009205C0");
extern uint32_t bss_009257EC __asm__("bss_009257EC");
extern uint32_t bss_00925850 __asm__("bss_00925850");
extern uint32_t bss_00925858 __asm__("bss_00925858");
extern uint32_t bss_0092585C __asm__("bss_0092585C");
extern uint32_t bss_00925860 __asm__("bss_00925860");
extern NfsPtr bss_00925878 __asm__("bss_00925878");
extern uint32_t bss_00925884 __asm__("bss_00925884");
extern Bss_00925888 bss_00925888 __asm__("bss_00925888");
extern uint32_t bss_00925890 __asm__("bss_00925890");
extern uint32_t bss_00925894 __asm__("bss_00925894");
extern uint32_t bss_00925898 __asm__("bss_00925898");
extern uint32_t bss_009258D4 __asm__("bss_009258D4");
extern uint32_t bss_009258D8 __asm__("bss_009258D8");
extern NfsPtr bss_009258DC __asm__("bss_009258DC");
extern NfsPtr bss_009258E0 __asm__("bss_009258E0");
extern uint32_t bss_009258E4 __asm__("bss_009258E4");
extern Bss_009258EC bss_009258EC __asm__("bss_009258EC");
extern uint32_t bss_009258F4 __asm__("bss_009258F4");
extern Bss_0092590C bss_0092590C __asm__("bss_0092590C");
extern NfsPtr bss_00925914 __asm__("bss_00925914");
extern uint32_t bss_00925928 __asm__("bss_00925928");
extern uint32_t bss_0092595C __asm__("bss_0092595C");
extern uint32_t bss_00925968 __asm__("bss_00925968");
extern float bss_00925970 __asm__("bss_00925970");
extern NfsPtr bss_00925980 __asm__("bss_00925980");
extern float bss_00925990 __asm__("bss_00925990");
extern Bss_009259A4 bss_009259A4 __asm__("bss_009259A4");
extern float bss_009259BC __asm__("bss_009259BC");
extern int32_t bss_00925AE8 __asm__("bss_00925AE8");
extern Bss_00925B08 bss_00925B08 __asm__("bss_00925B08");
extern int32_t bss_00925B14 __asm__("bss_00925B14");
extern Bss_00925B1C bss_00925B1C __asm__("bss_00925B1C");
extern Bss_00925B30 bss_00925B30 __asm__("bss_00925B30");
extern Bss_00925E70 bss_00925E70 __asm__("bss_00925E70");
extern uint32_t bss_00926060 __asm__("bss_00926060");
extern uint32_t bss_00926064 __asm__("bss_00926064");
extern Bss_00926068 bss_00926068 __asm__("bss_00926068");
extern uint32_t bss_00926080 __asm__("bss_00926080");
extern uint32_t bss_00926084 __asm__("bss_00926084");
extern uint32_t bss_00926088 __asm__("bss_00926088");
extern uint32_t bss_0092608C __asm__("bss_0092608C");
extern int32_t bss_00926090 __asm__("bss_00926090");
extern uint32_t bss_00926094 __asm__("bss_00926094");
extern uint32_t bss_00926098 __asm__("bss_00926098");
extern Bss_009260C0 bss_009260C0 __asm__("bss_009260C0");
extern uint32_t bss_00926110 __asm__("bss_00926110");
extern uint8_t bss_00926125 __asm__("bss_00926125");
extern uint8_t bss_00926126 __asm__("bss_00926126");
extern Bss_00926127 bss_00926127 __asm__("bss_00926127");
extern Bss_00926129 bss_00926129 __asm__("bss_00926129");
extern Bss_00926134 bss_00926134 __asm__("bss_00926134");
extern uint32_t bss_00926140 __asm__("bss_00926140");
extern Bss_00926144 bss_00926144 __asm__("bss_00926144");
extern uint32_t bss_00926188 __asm__("bss_00926188");
extern uint32_t bss_0092618C __asm__("bss_0092618C");
extern float bss_0092619C __asm__("bss_0092619C");
extern Bss_009261B0 bss_009261B0 __asm__("bss_009261B0");
extern uint32_t bss_009261B8 __asm__("bss_009261B8");
extern Bss_0092C4E4 bss_0092C4E4 __asm__("bss_0092C4E4");
extern uint32_t bss_0092C4F0 __asm__("bss_0092C4F0");
extern uint32_t bss_0092C504 __asm__("bss_0092C504");
extern uint32_t bss_0092C52C __asm__("bss_0092C52C");
extern uint32_t bss_0092C560 __asm__("bss_0092C560");
extern uint32_t bss_0092C564 __asm__("bss_0092C564");
extern float bss_0092C578 __asm__("bss_0092C578");
extern uint32_t bss_0092C588 __asm__("bss_0092C588");
extern Bss_0092C598 bss_0092C598 __asm__("bss_0092C598");
extern uint32_t bss_0092C5A0 __asm__("bss_0092C5A0");
extern Bss_0092C5B8 bss_0092C5B8 __asm__("bss_0092C5B8");
extern Bss_0092C5C8 bss_0092C5C8 __asm__("bss_0092C5C8");
extern uint32_t bss_0092C5D0 __asm__("bss_0092C5D0");
extern uint32_t bss_0092C5D8 __asm__("bss_0092C5D8");
extern uint32_t bss_0092C5DC __asm__("bss_0092C5DC");
extern uint32_t bss_0092C5E0 __asm__("bss_0092C5E0");
extern uint32_t bss_0092C5E8 __asm__("bss_0092C5E8");
extern uint32_t bss_0092C5EC __asm__("bss_0092C5EC");
extern uint32_t bss_0092C5F0 __asm__("bss_0092C5F0");
extern uint32_t bss_0092C610 __asm__("bss_0092C610");
extern uint32_t bss_0092C614 __asm__("bss_0092C614");
extern uint32_t bss_0092C650 __asm__("bss_0092C650");
extern uint32_t bss_0092C654 __asm__("bss_0092C654");
extern uint32_t bss_0092C658 __asm__("bss_0092C658");
extern NfsPtr bss_0092C660 __asm__("bss_0092C660");
extern NfsPtr bss_0092C668 __asm__("bss_0092C668");
extern NfsPtr bss_0092C66C __asm__("bss_0092C66C");
extern NfsPtr bss_0092C678 __asm__("bss_0092C678");
extern Bss_0092C8F8 bss_0092C8F8 __asm__("bss_0092C8F8");
extern Bss_0092D0D8 bss_0092D0D8 __asm__("bss_0092D0D8");
extern Bss_0092D938 bss_0092D938 __asm__("bss_0092D938");
extern Bss_0092FD28 bss_0092FD28 __asm__("bss_0092FD28");
extern Bss_0092FD58 bss_0092FD58 __asm__("bss_0092FD58");
extern Bss_0092FD88 bss_0092FD88 __asm__("bss_0092FD88");
extern Bss_0092FDA0 bss_0092FDA0 __asm__("bss_0092FDA0");
extern Bss_0092FEB0 bss_0092FEB0 __asm__("bss_0092FEB0");
extern Bss_009303C0 bss_009303C0 __asm__("bss_009303C0");
extern Bss_00930510 bss_00930510 __asm__("bss_00930510");
extern Bss_00934CE0 bss_00934CE0 __asm__("bss_00934CE0");
extern Bss_00934D90 bss_00934D90 __asm__("bss_00934D90");
extern Bss_009357B8 bss_009357B8 __asm__("bss_009357B8");
extern uint32_t bss_009377C8 __asm__("bss_009377C8");
extern Bss_009377D0 bss_009377D0 __asm__("bss_009377D0");
extern float bss_00937800 __asm__("bss_00937800");
extern uint32_t bss_00938364 __asm__("bss_00938364");
extern Bss_00938670 bss_00938670 __asm__("bss_00938670");
extern uint32_t bss_009386AC __asm__("bss_009386AC");
extern Bss_009386C0 bss_009386C0 __asm__("bss_009386C0");
extern Bss_0093B2C8 bss_0093B2C8 __asm__("bss_0093B2C8");
extern Bss_0093CC5C bss_0093CC5C __asm__("bss_0093CC5C");
extern Bss_0093D908 bss_0093D908 __asm__("bss_0093D908");
extern uint32_t bss_0093DBEC __asm__("bss_0093DBEC");
extern Bss_0093DC08 bss_0093DC08 __asm__("bss_0093DC08");
extern uint8_t bss_0093DC09 __asm__("bss_0093DC09");
extern uint8_t bss_0093DC0A __asm__("bss_0093DC0A");
extern Bss_0093DC0B bss_0093DC0B __asm__("bss_0093DC0B");
extern NfsPtr bss_00982900 __asm__("bss_00982900");
extern Bss_00982910 bss_00982910 __asm__("bss_00982910");
extern Bss_00982918 bss_00982918 __asm__("bss_00982918");
extern uint32_t bss_009829FC __asm__("bss_009829FC");
extern NfsPtr bss_00982A24 __asm__("bss_00982A24");
extern NfsPtr bss_00982A28 __asm__("bss_00982A28");
extern NfsPtr bss_00982A2C __asm__("bss_00982A2C");
extern Bss_00982AC4 bss_00982AC4 __asm__("bss_00982AC4");
extern NfsPtr bss_00982ACC __asm__("bss_00982ACC");
extern uint32_t bss_00982AD0 __asm__("bss_00982AD0");
extern NfsPtr bss_00982AF0 __asm__("bss_00982AF0");
extern uint32_t bss_00982B3C __asm__("bss_00982B3C");
extern uint32_t bss_00982B78 __asm__("bss_00982B78");
extern uint32_t bss_00982B9C __asm__("bss_00982B9C");
extern uint32_t bss_00982BA0 __asm__("bss_00982BA0");
extern NfsPtr bss_00982BD8 __asm__("bss_00982BD8");
extern Bss_00982BDC bss_00982BDC __asm__("bss_00982BDC");
extern int32_t bss_00982BE4 __asm__("bss_00982BE4");
extern int32_t bss_00982BE8 __asm__("bss_00982BE8");
extern uint32_t bss_00982BEC __asm__("bss_00982BEC");
extern uint32_t bss_00982BF0 __asm__("bss_00982BF0");
extern uint32_t bss_00982BF4 __asm__("bss_00982BF4");
extern uint32_t bss_00982BF8 __asm__("bss_00982BF8");
extern int32_t bss_00982C00 __asm__("bss_00982C00");
extern Bss_00982C08 bss_00982C08 __asm__("bss_00982C08");
extern uint32_t bss_00982C14 __asm__("bss_00982C14");
extern Bss_00982C40 bss_00982C40 __asm__("bss_00982C40");
extern float bss_00982C74 __asm__("bss_00982C74");
extern int32_t bss_00982C78 __asm__("bss_00982C78");
extern NfsPtr bss_00982C80 __asm__("bss_00982C80");
extern NfsPtr bss_00982D10 __asm__("bss_00982D10");
extern NfsPtr bss_00982D14 __asm__("bss_00982D14");
extern NfsPtr bss_00982D18 __asm__("bss_00982D18");
extern uint32_t bss_00982D24 __asm__("bss_00982D24");
extern Bss_00982D28 bss_00982D28 __asm__("bss_00982D28");
extern Bss_009877CC bss_009877CC __asm__("bss_009877CC");
extern Bss_00987AF0 bss_00987AF0 __asm__("bss_00987AF0");
extern Bss_00987FC0 bss_00987FC0 __asm__("bss_00987FC0");
extern Bss_00988574 bss_00988574 __asm__("bss_00988574");
extern Bss_009885C8 bss_009885C8 __asm__("bss_009885C8");
extern NfsPtr bss_009885D0 __asm__("bss_009885D0");
extern float bss_009885D8 __asm__("bss_009885D8");
extern NfsPtr bss_009885E0 __asm__("bss_009885E0");
extern uint32_t bss_00988E04 __asm__("bss_00988E04");
extern NfsPtr bss_00988E18 __asm__("bss_00988E18");
extern Bss_00988E80 bss_00988E80 __asm__("bss_00988E80");
extern NfsPtr bss_00988EC4 __asm__("bss_00988EC4");
extern NfsPtr bss_00988ECC __asm__("bss_00988ECC");
extern Bss_00988F20 bss_00988F20 __asm__("bss_00988F20");
extern Bss_00989270 bss_00989270 __asm__("bss_00989270");
extern NfsPtr bss_00992230 __asm__("pursuitSpeechModuleSlot");
extern uint32_t bss_00992234 __asm__("bss_00992234");
extern Bss_00992244 bss_00992244 __asm__("bss_00992244");
extern NfsPtr bss_0099225C __asm__("bss_0099225C");
extern Bss_009922C8 bss_009922C8 __asm__("bss_009922C8");
extern Bss_00992718 bss_00992718 __asm__("bss_00992718");
extern Bss_00993390 bss_00993390 __asm__("bss_00993390");
extern Bss_009933A8 bss_009933A8 __asm__("bss_009933A8");
extern Bss_009933BC bss_009933BC __asm__("bss_009933BC");
extern Bss_009933D0 bss_009933D0 __asm__("bss_009933D0");
extern Bss_009933E0 bss_009933E0 __asm__("bss_009933E0");
extern Bss_009933F0 bss_009933F0 __asm__("bss_009933F0");
extern Bss_00993CC8 bss_00993CC8 __asm__("bss_00993CC8");
extern NfsPtr bss_009A39F4 __asm__("bss_009A39F4");
extern NfsPtr bss_009A3A20 __asm__("bss_009A3A20");
extern uint32_t bss_009A3A48 __asm__("bss_009A3A48");
extern uint32_t bss_009A3A64 __asm__("bss_009A3A64");
extern Bss_009A3A70 bss_009A3A70 __asm__("bss_009A3A70");
extern float bss_009A3B40 __asm__("bss_009A3B40");
extern float bss_009A3B44 __asm__("bss_009A3B44");
extern Bss_009A3B48 bss_009A3B48 __asm__("bss_009A3B48");
extern Bss_009AB258 bss_009AB258 __asm__("bss_009AB258");
extern uint16_t bss_009AB25A __asm__("bss_009AB25A");
extern Bss_009AB470 bss_009AB470 __asm__("bss_009AB470");
extern uint16_t bss_009AB472 __asm__("bss_009AB472");
extern Bss_009AE8B0 bss_009AE8B0 __asm__("bss_009AE8B0");
extern NfsPtr bss_009B0858 __asm__("bss_009B0858");
extern uint32_t bss_009B0894 __asm__("bss_009B0894");
extern uint32_t bss_009B08A8 __asm__("bss_009B08A8");
extern Bss_009B08B8 bss_009B08B8 __asm__("bss_009B08B8");
extern uint32_t bss_009B08E8 __asm__("bss_009B08E8");
extern NfsCodePtr bss_009B08EC __asm__("bss_009B08EC");
extern uint32_t bss_009B08F0 __asm__("bss_009B08F0");
extern uint32_t bss_009B08F4 __asm__("bss_009B08F4");
extern Bss_009B0904 bss_009B0904 __asm__("bss_009B0904");
extern NfsPtr bss_009B091C __asm__("bss_009B091C");
extern Bss_009B0950 bss_009B0950 __asm__("bss_009B0950");
extern Bss_009B0978 bss_009B0978 __asm__("bss_009B0978");
extern float bss_009B097C __asm__("bss_009B097C");
extern float bss_009B0980 __asm__("bss_009B0980");
extern float bss_009B0984 __asm__("bss_009B0984");
extern Bss_009B09A0 bss_009B09A0 __asm__("bss_009B09A0");
extern uint32_t bss_009B09B0 __asm__("bss_009B09B0");
extern uint32_t bss_009B09BC __asm__("bss_009B09BC");
extern uint32_t bss_009B09C4 __asm__("bss_009B09C4");
extern uint32_t bss_009B09C8 __asm__("bss_009B09C8");
extern NfsPtr bss_009B09D4 __asm__("bss_009B09D4");
extern uint32_t bss_009B09D8 __asm__("bss_009B09D8");
extern uint32_t bss_009B09E0 __asm__("bss_009B09E0");
extern uint32_t bss_009B09EC __asm__("bss_009B09EC");
extern NfsPtr bss_009B09F0 __asm__("bss_009B09F0");
extern Bss_009B09F4 bss_009B09F4 __asm__("bss_009B09F4");
extern uint32_t bss_009B09FC __asm__("bss_009B09FC");
extern NfsPtr bss_009B0A2C __asm__("bss_009B0A2C");
extern Bss_009B0A74 bss_009B0A74 __asm__("bss_009B0A74");
extern NfsPtr bss_009B0A78 __asm__("bss_009B0A78");
extern Bss_009B0A7C bss_009B0A7C __asm__("bss_009B0A7C");
extern Bss_009B0BC0 bss_009B0BC0 __asm__("bss_009B0BC0");
extern float bss_009B0C60 __asm__("bss_009B0C60");
extern float bss_009B0C64 __asm__("bss_009B0C64");
extern Bss_009B0C68 bss_009B0C68 __asm__("bss_009B0C68");
extern float bss_009B0C70 __asm__("bss_009B0C70");
extern float bss_009B0C74 __asm__("bss_009B0C74");
extern Bss_009B0C78 bss_009B0C78 __asm__("bss_009B0C78");
extern Bss_009B0F90 bss_009B0F90 __asm__("bss_009B0F90");
extern Bss_009B0FA0 bss_009B0FA0 __asm__("bss_009B0FA0");
extern Bss_009B26A8 bss_009B26A8 __asm__("bss_009B26A8");
extern Bss_009B27EC bss_009B27EC __asm__("bss_009B27EC");
extern Bss_009B2BF4 bss_009B2BF4 __asm__("bss_009B2BF4");
extern Bss_009B2C00 bss_009B2C00 __asm__("bss_009B2C00");
extern uint32_t bss_009B3540 __asm__("bss_009B3540");
extern uint32_t bss_009B3674 __asm__("bss_009B3674");
extern Bss_009B3830 bss_009B3830 __asm__("bss_009B3830");
extern NfsPtr bss_009B3904 __asm__("bss_009B3904");
extern NfsPtr bss_009B3918 __asm__("bss_009B3918");
extern float bss_009B3A14 __asm__("bss_009B3A14");
extern Bss_009B40D8 bss_009B40D8 __asm__("bss_009B40D8");
extern Bss_009B40F8 bss_009B40F8 __asm__("bss_009B40F8");
extern uint32_t bss_009B416C __asm__("bss_009B416C");
extern uint32_t bss_009B4174 __asm__("bss_009B4174");
extern uint8_t bss_009B41C8 __asm__("bss_009B41C8");
extern Bss_009B41C9 bss_009B41C9 __asm__("bss_009B41C9");
extern uint32_t bss_009B41EC __asm__("bss_009B41EC");
extern uint32_t bss_009B4220 __asm__("bss_009B4220");
extern Bss_009B4224 bss_009B4224 __asm__("bss_009B4224");
extern uint32_t bss_009B4230 __asm__("bss_009B4230");
extern Bss_009B441C bss_009B441C __asm__("bss_009B441C");
extern Bss_009B4438 bss_009B4438 __asm__("bss_009B4438");
extern Bss_009B4584 bss_009B4584 __asm__("bss_009B4584");
extern Bss_009B9E64 bss_009B9E64 __asm__("bss_009B9E64");
extern NfsPtr bss_009B9E7C __asm__("bss_009B9E7C");
extern Bss_009B9EC0 bss_009B9EC0 __asm__("bss_009B9EC0");
extern Bss_009BDD58 bss_009BDD58 __asm__("bss_009BDD58");
extern float bss_009C1B54 __asm__("bss_009C1B54");
extern uint32_t bss_009C21F4 __asm__("bss_009C21F4");
extern uint32_t bss_009C2980 __asm__("bss_009C2980");

// The same objects as bytes, for NFS_AT: an address of the object and
// nothing said of its type, as the address was before it had a name.
// A file names an object one way or the other, never both: two
// declarations of one symbol are two objects to GCC.
namespace raw {
extern unsigned char rdata_00890634[] __asm__("rdata_00890634");
extern unsigned char rdata_00890958[] __asm__("rdata_00890958");
extern unsigned char rdata_0089095C[] __asm__("rdata_0089095C");
extern unsigned char rdata_00890960[] __asm__("rdata_00890960");
extern unsigned char rdata_00890964[] __asm__("rdata_00890964");
extern unsigned char rdata_00890968[] __asm__("rdata_00890968");
extern unsigned char rdata_0089096C[] __asm__("rdata_0089096C");
extern unsigned char rdata_00890974[] __asm__("rdata_00890974");
extern unsigned char rdata_00890978[] __asm__("rdata_00890978");
extern unsigned char rdata_00890980[] __asm__("rdata_00890980");
extern unsigned char rdata_00890984[] __asm__("rdata_00890984");
extern unsigned char rdata_00890BF0[] __asm__("rdata_00890BF0");
extern unsigned char rdata_00890BF8[] __asm__("rdata_00890BF8");
extern unsigned char rdata_00890CD4[] __asm__("rdata_00890CD4");
extern unsigned char rdata_00890D20[] __asm__("rdata_00890D20");
extern unsigned char rdata_00890D34[] __asm__("rdata_00890D34");
extern unsigned char rdata_00890D3C[] __asm__("rdata_00890D3C");
extern unsigned char rdata_00890D44[] __asm__("rdata_00890D44");
extern unsigned char rdata_00890D60[] __asm__("rdata_00890D60");
extern unsigned char rdata_00890DA4[] __asm__("rdata_00890DA4");
extern unsigned char rdata_00890DA8[] __asm__("rdata_00890DA8");
extern unsigned char rdata_00890DAC[] __asm__("rdata_00890DAC");
extern unsigned char rdata_00890DB8[] __asm__("rdata_00890DB8");
extern unsigned char rdata_00890DBC[] __asm__("rdata_00890DBC");
extern unsigned char rdata_00890DC0[] __asm__("rdata_00890DC0");
extern unsigned char rdata_00890DC4[] __asm__("rdata_00890DC4");
extern unsigned char rdata_00890DCC[] __asm__("rdata_00890DCC");
extern unsigned char rdata_00890DD0[] __asm__("rdata_00890DD0");
extern unsigned char rdata_00890DD8[] __asm__("rdata_00890DD8");
extern unsigned char rdata_00890DE4[] __asm__("rdata_00890DE4");
extern unsigned char rdata_00890DFC[] __asm__("rdata_00890DFC");
extern unsigned char rdata_00890E04[] __asm__("rdata_00890E04");
extern unsigned char rdata_00890E58[] __asm__("rdata_00890E58");
extern unsigned char rdata_00890E94[] __asm__("rdata_00890E94");
extern unsigned char rdata_00890E98[] __asm__("rdata_00890E98");
extern unsigned char rdata_00890EA8[] __asm__("rdata_00890EA8");
extern unsigned char rdata_00890EAC[] __asm__("rdata_00890EAC");
extern unsigned char rdata_00890EC8[] __asm__("rdata_00890EC8");
extern unsigned char rdata_00890F14[] __asm__("rdata_00890F14");
extern unsigned char rdata_00890F18[] __asm__("rdata_00890F18");
extern unsigned char rdata_00890FC0[] __asm__("rdata_00890FC0");
extern unsigned char rdata_00890FC8[] __asm__("rdata_00890FC8");
extern unsigned char rdata_00891034[] __asm__("rdata_00891034");
extern unsigned char rdata_00891040[] __asm__("rdata_00891040");
extern unsigned char rdata_00891044[] __asm__("rdata_00891044");
extern unsigned char rdata_00891048[] __asm__("rdata_00891048");
extern unsigned char rdata_0089104C[] __asm__("rdata_0089104C");
extern unsigned char rdata_00891050[] __asm__("rdata_00891050");
extern unsigned char rdata_00891054[] __asm__("rdata_00891054");
extern unsigned char rdata_00891058[] __asm__("rdata_00891058");
extern unsigned char rdata_0089105C[] __asm__("rdata_0089105C");
extern unsigned char rdata_00891060[] __asm__("rdata_00891060");
extern unsigned char rdata_00891064[] __asm__("rdata_00891064");
extern unsigned char rdata_00891068[] __asm__("rdata_00891068");
extern unsigned char rdata_00891078[] __asm__("rdata_00891078");
extern unsigned char rdata_0089107C[] __asm__("rdata_0089107C");
extern unsigned char rdata_008910BC[] __asm__("rdata_008910BC");
extern unsigned char rdata_008910C4[] __asm__("rdata_008910C4");
extern unsigned char rdata_008910CC[] __asm__("rdata_008910CC");
extern unsigned char rdata_008910D0[] __asm__("rdata_008910D0");
extern unsigned char rdata_008910DC[] __asm__("rdata_008910DC");
extern unsigned char rdata_008910E8[] __asm__("rdata_008910E8");
extern unsigned char rdata_008910EC[] __asm__("rdata_008910EC");
extern unsigned char rdata_008910F0[] __asm__("rdata_008910F0");
extern unsigned char rdata_008910F8[] __asm__("rdata_008910F8");
extern unsigned char rdata_00891108[] __asm__("rdata_00891108");
extern unsigned char rdata_00891120[] __asm__("rdata_00891120");
extern unsigned char rdata_00891184[] __asm__("rdata_00891184");
extern unsigned char rdata_0089119C[] __asm__("rdata_0089119C");
extern unsigned char rdata_008911A0[] __asm__("rdata_008911A0");
extern unsigned char rdata_008911A8[] __asm__("rdata_008911A8");
extern unsigned char rdata_0089120C[] __asm__("rdata_0089120C");
extern unsigned char rdata_00891214[] __asm__("rdata_00891214");
extern unsigned char rdata_00891230[] __asm__("rdata_00891230");
extern unsigned char rdata_00891238[] __asm__("rdata_00891238");
extern unsigned char rdata_00891240[] __asm__("rdata_00891240");
extern unsigned char rdata_0089124C[] __asm__("rdata_0089124C");
extern unsigned char rdata_008912E4[] __asm__("rdata_008912E4");
extern unsigned char rdata_0089157C[] __asm__("rdata_0089157C");
extern unsigned char rdata_008915D0[] __asm__("rdata_008915D0");
extern unsigned char rdata_008915DC[] __asm__("rdata_008915DC");
extern unsigned char rdata_008915E4[] __asm__("rdata_008915E4");
extern unsigned char rdata_00891608[] __asm__("rdata_00891608");
extern unsigned char rdata_00891654[] __asm__("rdata_00891654");
extern unsigned char rdata_00891660[] __asm__("rdata_00891660");
extern unsigned char rdata_0089169C[] __asm__("rdata_0089169C");
extern unsigned char rdata_008916D8[] __asm__("rdata_008916D8");
extern unsigned char rdata_00891820[] __asm__("rdata_00891820");
extern unsigned char rdata_008918B0[] __asm__("rdata_008918B0");
extern unsigned char rdata_008918C0[] __asm__("rdata_008918C0");
extern unsigned char rdata_008918D8[] __asm__("rdata_008918D8");
extern unsigned char rdata_00891F18[] __asm__("rdata_00891F18");
extern unsigned char rdata_00892228[] __asm__("rdata_00892228");
extern unsigned char rdata_0089223C[] __asm__("rdata_0089223C");
extern unsigned char rdata_00892B64[] __asm__("rdata_00892B64");
extern unsigned char rdata_00892B68[] __asm__("rdata_00892B68");
extern unsigned char rdata_00892B7C[] __asm__("rdata_00892B7C");
extern unsigned char rdata_00892B90[] __asm__("rdata_00892B90");
extern unsigned char rdata_00892B98[] __asm__("rdata_00892B98");
extern unsigned char rdata_00892BB8[] __asm__("rdata_00892BB8");
extern unsigned char rdata_00892E94[] __asm__("rdata_00892E94");
extern unsigned char rdata_00892EF0[] __asm__("rdata_00892EF0");
extern unsigned char rdata_00892FA4[] __asm__("rdata_00892FA4");
extern unsigned char rdata_00892FA8[] __asm__("rdata_00892FA8");
extern unsigned char rdata_00892FAC[] __asm__("rdata_00892FAC");
extern unsigned char rdata_00892FC4[] __asm__("rdata_00892FC4");
extern unsigned char rdata_00892FE8[] __asm__("rdata_00892FE8");
extern unsigned char rdata_008933D4[] __asm__("rdata_008933D4");
extern unsigned char rdata_008933DC[] __asm__("rdata_008933DC");
extern unsigned char rdata_008934E0[] __asm__("rdata_008934E0");
extern unsigned char rdata_008934E4[] __asm__("rdata_008934E4");
extern unsigned char rdata_00893544[] __asm__("rdata_00893544");
extern unsigned char rdata_008936E8[] __asm__("rdata_008936E8");
extern unsigned char rdata_00893710[] __asm__("rdata_00893710");
extern unsigned char rdata_00893718[] __asm__("rdata_00893718");
extern unsigned char rdata_00893724[] __asm__("rdata_00893724");
extern unsigned char rdata_0089372C[] __asm__("rdata_0089372C");
extern unsigned char rdata_00893734[] __asm__("rdata_00893734");
extern unsigned char rdata_0089373C[] __asm__("rdata_0089373C");
extern unsigned char rdata_00893750[] __asm__("rdata_00893750");
extern unsigned char rdata_00893764[] __asm__("rdata_00893764");
extern unsigned char rdata_00893778[] __asm__("rdata_00893778");
extern unsigned char rdata_008938E0[] __asm__("rdata_008938E0");
extern unsigned char rdata_00893980[] __asm__("rdata_00893980");
extern unsigned char rdata_0089398C[] __asm__("rdata_0089398C");
extern unsigned char rdata_00893998[] __asm__("rdata_00893998");
extern unsigned char rdata_008939A4[] __asm__("rdata_008939A4");
extern unsigned char rdata_008939B0[] __asm__("rdata_008939B0");
extern unsigned char rdata_008939BC[] __asm__("rdata_008939BC");
extern unsigned char rdata_008939C8[] __asm__("rdata_008939C8");
extern unsigned char rdata_008939D4[] __asm__("rdata_008939D4");
extern unsigned char rdata_008939E0[] __asm__("rdata_008939E0");
extern unsigned char rdata_008939EC[] __asm__("rdata_008939EC");
extern unsigned char rdata_008939F8[] __asm__("rdata_008939F8");
extern unsigned char rdata_00893A04[] __asm__("rdata_00893A04");
extern unsigned char rdata_00893A10[] __asm__("rdata_00893A10");
extern unsigned char rdata_00893A1C[] __asm__("rdata_00893A1C");
extern unsigned char rdata_00893A28[] __asm__("rdata_00893A28");
extern unsigned char rdata_00893A34[] __asm__("rdata_00893A34");
extern unsigned char rdata_00893A40[] __asm__("rdata_00893A40");
extern unsigned char rdata_00893A4C[] __asm__("rdata_00893A4C");
extern unsigned char rdata_00893A58[] __asm__("rdata_00893A58");
extern unsigned char rdata_00893A64[] __asm__("rdata_00893A64");
extern unsigned char rdata_00893A70[] __asm__("rdata_00893A70");
extern unsigned char rdata_00893A7C[] __asm__("rdata_00893A7C");
extern unsigned char rdata_00893A88[] __asm__("rdata_00893A88");
extern unsigned char rdata_00893A94[] __asm__("rdata_00893A94");
extern unsigned char rdata_00893AA0[] __asm__("rdata_00893AA0");
extern unsigned char rdata_00893AAC[] __asm__("rdata_00893AAC");
extern unsigned char rdata_00893AB8[] __asm__("rdata_00893AB8");
extern unsigned char rdata_00893AD0[] __asm__("rdata_00893AD0");
extern unsigned char rdata_00893B40[] __asm__("rdata_00893B40");
extern unsigned char rdata_00893C2C[] __asm__("rdata_00893C2C");
extern unsigned char rdata_00893CCC[] __asm__("rdata_00893CCC");
extern unsigned char rdata_008941C8[] __asm__("rdata_008941C8");
extern unsigned char rdata_008941F0[] __asm__("rdata_008941F0");
extern unsigned char rdata_008941F4[] __asm__("rdata_008941F4");
extern unsigned char rdata_008941F8[] __asm__("rdata_008941F8");
extern unsigned char rdata_00894200[] __asm__("rdata_00894200");
extern unsigned char rdata_00894210[] __asm__("rdata_00894210");
extern unsigned char rdata_00894228[] __asm__("rdata_00894228");
extern unsigned char rdata_00894264[] __asm__("rdata_00894264");
extern unsigned char rdata_008942E0[] __asm__("rdata_008942E0");
extern unsigned char rdata_008942E8[] __asm__("rdata_008942E8");
extern unsigned char rdata_00894304[] __asm__("rdata_00894304");
extern unsigned char rdata_00894594[] __asm__("rdata_00894594");
extern unsigned char rdata_0089481C[] __asm__("rdata_0089481C");
extern unsigned char rdata_00894820[] __asm__("rdata_00894820");
extern unsigned char rdata_008948DF[] __asm__("rdata_008948DF");
extern unsigned char rdata_00894940[] __asm__("rdata_00894940");
extern unsigned char rdata_00894958[] __asm__("rdata_00894958");
extern unsigned char rdata_00894968[] __asm__("rdata_00894968");
extern unsigned char rdata_00894AE4[] __asm__("rdata_00894AE4");
extern unsigned char rdata_00894B18[] __asm__("rdata_00894B18");
extern unsigned char rdata_00894B20[] __asm__("rdata_00894B20");
extern unsigned char rdata_00894B38[] __asm__("rdata_00894B38");
extern unsigned char rdata_00894B58[] __asm__("rdata_00894B58");
extern unsigned char rdata_00894B64[] __asm__("rdata_00894B64");
extern unsigned char rdata_00894B68[] __asm__("rdata_00894B68");
extern unsigned char rdata_00894B74[] __asm__("rdata_00894B74");
extern unsigned char rdata_00894C1C[] __asm__("rdata_00894C1C");
extern unsigned char rdata_00894C30[] __asm__("rdata_00894C30");
extern unsigned char rdata_00894C34[] __asm__("rdata_00894C34");
extern unsigned char rdata_00894C84[] __asm__("rdata_00894C84");
extern unsigned char rdata_00894CBC[] __asm__("rdata_00894CBC");
extern unsigned char rdata_00894D58[] __asm__("rdata_00894D58");
extern unsigned char rdata_00894E00[] __asm__("rdata_00894E00");
extern unsigned char rdata_00894ED8[] __asm__("rdata_00894ED8");
extern unsigned char rdata_00894FE8[] __asm__("rdata_00894FE8");
extern unsigned char rdata_00895018[] __asm__("rdata_00895018");
extern unsigned char rdata_00895074[] __asm__("rdata_00895074");
extern unsigned char rdata_00895084[] __asm__("rdata_00895084");
extern unsigned char rdata_008950CC[] __asm__("rdata_008950CC");
extern unsigned char rdata_00895120[] __asm__("rdata_00895120");
extern unsigned char rdata_00895204[] __asm__("rdata_00895204");
extern unsigned char rdata_00895228[] __asm__("rdata_00895228");
extern unsigned char rdata_0089528C[] __asm__("rdata_0089528C");
extern unsigned char rdata_00895298[] __asm__("rdata_00895298");
extern unsigned char rdata_008952E0[] __asm__("rdata_008952E0");
extern unsigned char rdata_00895310[] __asm__("rdata_00895310");
extern unsigned char rdata_008953C4[] __asm__("rdata_008953C4");
extern unsigned char rdata_008953EC[] __asm__("rdata_008953EC");
extern unsigned char rdata_008953F4[] __asm__("rdata_008953F4");
extern unsigned char rdata_00895400[] __asm__("rdata_00895400");
extern unsigned char rdata_008954F4[] __asm__("rdata_008954F4");
extern unsigned char rdata_008954F8[] __asm__("rdata_008954F8");
extern unsigned char rdata_00895500[] __asm__("rdata_00895500");
extern unsigned char rdata_0089551C[] __asm__("rdata_0089551C");
extern unsigned char rdata_00895528[] __asm__("rdata_00895528");
extern unsigned char rdata_008957BC[] __asm__("rdata_008957BC");
extern unsigned char rdata_008957C0[] __asm__("rdata_008957C0");
extern unsigned char rdata_008957C8[] __asm__("rdata_008957C8");
extern unsigned char rdata_00895818[] __asm__("rdata_00895818");
extern unsigned char rdata_00895908[] __asm__("rdata_00895908");
extern unsigned char rdata_008959E4[] __asm__("rdata_008959E4");
extern unsigned char rdata_00895B14[] __asm__("rdata_00895B14");
extern unsigned char rdata_00895B20[] __asm__("rdata_00895B20");
extern unsigned char rdata_00895C00[] __asm__("rdata_00895C00");
extern unsigned char rdata_00895C40[] __asm__("rdata_00895C40");
extern unsigned char rdata_00895C98[] __asm__("rdata_00895C98");
extern unsigned char rdata_008967E0[] __asm__("rdata_008967E0");
extern unsigned char rdata_008967E4[] __asm__("rdata_008967E4");
extern unsigned char rdata_008969B0[] __asm__("rdata_008969B0");
extern unsigned char rdata_008969BC[] __asm__("rdata_008969BC");
extern unsigned char rdata_00896AB4[] __asm__("rdata_00896AB4");
extern unsigned char rdata_00896AB8[] __asm__("rdata_00896AB8");
extern unsigned char rdata_00896ABC[] __asm__("rdata_00896ABC");
extern unsigned char rdata_00896AD4[] __asm__("rdata_00896AD4");
extern unsigned char rdata_00896B58[] __asm__("rdata_00896B58");
extern unsigned char rdata_00896CB8[] __asm__("rdata_00896CB8");
extern unsigned char rdata_00896D28[] __asm__("rdata_00896D28");
extern unsigned char rdata_00896E78[] __asm__("rdata_00896E78");
extern unsigned char rdata_008970BC[] __asm__("rdata_008970BC");
extern unsigned char rdata_008970C0[] __asm__("rdata_008970C0");
extern unsigned char rdata_008970CC[] __asm__("rdata_008970CC");
extern unsigned char rdata_008970EC[] __asm__("rdata_008970EC");
extern unsigned char rdata_008970F0[] __asm__("rdata_008970F0");
extern unsigned char rdata_00897188[] __asm__("rdata_00897188");
extern unsigned char rdata_008971A8[] __asm__("rdata_008971A8");
extern unsigned char rdata_008971C0[] __asm__("rdata_008971C0");
extern unsigned char rdata_008971D4[] __asm__("rdata_008971D4");
extern unsigned char rdata_008971E8[] __asm__("rdata_008971E8");
extern unsigned char rdata_00897200[] __asm__("rdata_00897200");
extern unsigned char rdata_00897210[] __asm__("rdata_00897210");
extern unsigned char rdata_00897228[] __asm__("rdata_00897228");
extern unsigned char rdata_00897284[] __asm__("rdata_00897284");
extern unsigned char rdata_00897318[] __asm__("rdata_00897318");
extern unsigned char rdata_0089732C[] __asm__("rdata_0089732C");
extern unsigned char rdata_00897354[] __asm__("rdata_00897354");
extern unsigned char rdata_0089736C[] __asm__("rdata_0089736C");
extern unsigned char rdata_00897380[] __asm__("rdata_00897380");
extern unsigned char rdata_00897394[] __asm__("rdata_00897394");
extern unsigned char rdata_008973B4[] __asm__("rdata_008973B4");
extern unsigned char rdata_008973E0[] __asm__("rdata_008973E0");
extern unsigned char rdata_008973F4[] __asm__("rdata_008973F4");
extern unsigned char rdata_00897404[] __asm__("rdata_00897404");
extern unsigned char rdata_00897414[] __asm__("rdata_00897414");
extern unsigned char rdata_00897420[] __asm__("rdata_00897420");
extern unsigned char rdata_00897450[] __asm__("rdata_00897450");
extern unsigned char rdata_00897464[] __asm__("rdata_00897464");
extern unsigned char rdata_00897674[] __asm__("rdata_00897674");
extern unsigned char rdata_00897764[] __asm__("rdata_00897764");
extern unsigned char rdata_00897A04[] __asm__("rdata_00897A04");
extern unsigned char rdata_00897D78[] __asm__("rdata_00897D78");
extern unsigned char rdata_00897DD0[] __asm__("rdata_00897DD0");
extern unsigned char rdata_00897E08[] __asm__("rdata_00897E08");
extern unsigned char rdata_00898760[] __asm__("rdata_00898760");
extern unsigned char rdata_008987A8[] __asm__("rdata_008987A8");
extern unsigned char rdata_00898858[] __asm__("rdata_00898858");
extern unsigned char rdata_00898864[] __asm__("rdata_00898864");
extern unsigned char rdata_00898A54[] __asm__("rdata_00898A54");
extern unsigned char rdata_00898A64[] __asm__("rdata_00898A64");
extern unsigned char rdata_00898A7C[] __asm__("rdata_00898A7C");
extern unsigned char rdata_00898DB0[] __asm__("rdata_00898DB0");
extern unsigned char rdata_00898DC8[] __asm__("rdata_00898DC8");
extern unsigned char rdata_00899068[] __asm__("rdata_00899068");
extern unsigned char rdata_0089906C[] __asm__("rdata_0089906C");
extern unsigned char rdata_00899100[] __asm__("rdata_00899100");
extern unsigned char rdata_00899124[] __asm__("rdata_00899124");
extern unsigned char rdata_00899200[] __asm__("rdata_00899200");
extern unsigned char rdata_00899500[] __asm__("rdata_00899500");
extern unsigned char rdata_00899654[] __asm__("rdata_00899654");
extern unsigned char rdata_00899664[] __asm__("rdata_00899664");
extern unsigned char rdata_00899B60[] __asm__("rdata_00899B60");
extern unsigned char rdata_00899B70[] __asm__("rdata_00899B70");
extern unsigned char rdata_00899C94[] __asm__("rdata_00899C94");
extern unsigned char rdata_00899CA8[] __asm__("rdata_00899CA8");
extern unsigned char rdata_00899D24[] __asm__("rdata_00899D24");
extern unsigned char rdata_00899D40[] __asm__("rdata_00899D40");
extern unsigned char rdata_00899D6C[] __asm__("rdata_00899D6C");
extern unsigned char rdata_00899DD0[] __asm__("rdata_00899DD0");
extern unsigned char rdata_00899DD4[] __asm__("rdata_00899DD4");
extern unsigned char rdata_00899DD8[] __asm__("rdata_00899DD8");
extern unsigned char rdata_00899DDC[] __asm__("rdata_00899DDC");
extern unsigned char rdata_00899E10[] __asm__("rdata_00899E10");
extern unsigned char rdata_0089A7A0[] __asm__("rdata_0089A7A0");
extern unsigned char rdata_0089A7B8[] __asm__("rdata_0089A7B8");
extern unsigned char rdata_0089A7D0[] __asm__("rdata_0089A7D0");
extern unsigned char rdata_0089A7E8[] __asm__("rdata_0089A7E8");
extern unsigned char rdata_0089A800[] __asm__("rdata_0089A800");
extern unsigned char rdata_0089A818[] __asm__("rdata_0089A818");
extern unsigned char rdata_0089A834[] __asm__("rdata_0089A834");
extern unsigned char rdata_0089A84C[] __asm__("rdata_0089A84C");
extern unsigned char rdata_0089A864[] __asm__("rdata_0089A864");
extern unsigned char rdata_0089A87C[] __asm__("rdata_0089A87C");
extern unsigned char rdata_0089A894[] __asm__("rdata_0089A894");
extern unsigned char rdata_0089A8B4[] __asm__("rdata_0089A8B4");
extern unsigned char rdata_0089A8CC[] __asm__("rdata_0089A8CC");
extern unsigned char rdata_0089A8E4[] __asm__("rdata_0089A8E4");
extern unsigned char rdata_0089A8F8[] __asm__("rdata_0089A8F8");
extern unsigned char rdata_0089A90C[] __asm__("rdata_0089A90C");
extern unsigned char rdata_0089A920[] __asm__("rdata_0089A920");
extern unsigned char rdata_0089A934[] __asm__("rdata_0089A934");
extern unsigned char rdata_0089A948[] __asm__("rdata_0089A948");
extern unsigned char rdata_0089A95C[] __asm__("rdata_0089A95C");
extern unsigned char rdata_0089A970[] __asm__("rdata_0089A970");
extern unsigned char rdata_0089A984[] __asm__("rdata_0089A984");
extern unsigned char rdata_0089A998[] __asm__("rdata_0089A998");
extern unsigned char rdata_0089A9AC[] __asm__("rdata_0089A9AC");
extern unsigned char rdata_0089A9C0[] __asm__("rdata_0089A9C0");
extern unsigned char rdata_0089A9D4[] __asm__("rdata_0089A9D4");
extern unsigned char rdata_0089A9E8[] __asm__("rdata_0089A9E8");
extern unsigned char rdata_0089A9FC[] __asm__("rdata_0089A9FC");
extern unsigned char rdata_0089AA1C[] __asm__("rdata_0089AA1C");
extern unsigned char rdata_0089AA38[] __asm__("rdata_0089AA38");
extern unsigned char rdata_0089AA50[] __asm__("rdata_0089AA50");
extern unsigned char rdata_0089AA68[] __asm__("rdata_0089AA68");
extern unsigned char rdata_0089AA84[] __asm__("rdata_0089AA84");
extern unsigned char rdata_0089AA9C[] __asm__("rdata_0089AA9C");
extern unsigned char rdata_0089AAB0[] __asm__("rdata_0089AAB0");
extern unsigned char rdata_0089AAC0[] __asm__("rdata_0089AAC0");
extern unsigned char rdata_0089AAD8[] __asm__("rdata_0089AAD8");
extern unsigned char rdata_0089AC80[] __asm__("rdata_0089AC80");
extern unsigned char rdata_0089AE20[] __asm__("rdata_0089AE20");
extern unsigned char rdata_0089B018[] __asm__("rdata_0089B018");
extern unsigned char rdata_0089B028[] __asm__("rdata_0089B028");
extern unsigned char rdata_0089B050[] __asm__("rdata_0089B050");
extern unsigned char rdata_0089B0C8[] __asm__("rdata_0089B0C8");
extern unsigned char rdata_0089B340[] __asm__("rdata_0089B340");
extern unsigned char rdata_0089B378[] __asm__("rdata_0089B378");
extern unsigned char rdata_0089B628[] __asm__("rdata_0089B628");
extern unsigned char rdata_0089B63C[] __asm__("rdata_0089B63C");
extern unsigned char rdata_0089B650[] __asm__("rdata_0089B650");
extern unsigned char rdata_0089B6D8[] __asm__("rdata_0089B6D8");
extern unsigned char rdata_0089C2BC[] __asm__("rdata_0089C2BC");
extern unsigned char rdata_0089D1F0[] __asm__("rdata_0089D1F0");
extern unsigned char rdata_0089D5A0[] __asm__("rdata_0089D5A0");
extern unsigned char rdata_0089D5B4[] __asm__("rdata_0089D5B4");
extern unsigned char rdata_0089D5BC[] __asm__("rdata_0089D5BC");
extern unsigned char rdata_0089D5D8[] __asm__("rdata_0089D5D8");
extern unsigned char rdata_0089D5E8[] __asm__("rdata_0089D5E8");
extern unsigned char rdata_0089D608[] __asm__("rdata_0089D608");
extern unsigned char rdata_0089D61C[] __asm__("rdata_0089D61C");
extern unsigned char rdata_0089D638[] __asm__("rdata_0089D638");
extern unsigned char rdata_0089D648[] __asm__("rdata_0089D648");
extern unsigned char rdata_0089D668[] __asm__("rdata_0089D668");
extern unsigned char rdata_0089D688[] __asm__("rdata_0089D688");
extern unsigned char rdata_0089D6A0[] __asm__("rdata_0089D6A0");
extern unsigned char rdata_0089D6BC[] __asm__("rdata_0089D6BC");
extern unsigned char rdata_0089D6CC[] __asm__("rdata_0089D6CC");
extern unsigned char rdata_0089D748[] __asm__("rdata_0089D748");
extern unsigned char rdata_0089D8D0[] __asm__("rdata_0089D8D0");
extern unsigned char rdata_0089D8D4[] __asm__("rdata_0089D8D4");
extern unsigned char rdata_0089D998[] __asm__("rdata_0089D998");
extern unsigned char rdata_0089DA48[] __asm__("rdata_0089DA48");
extern unsigned char rdata_0089DB64[] __asm__("rdata_0089DB64");
extern unsigned char rdata_0089DB94[] __asm__("rdata_0089DB94");
extern unsigned char rdata_0089DCC8[] __asm__("rdata_0089DCC8");
extern unsigned char rdata_0089DD80[] __asm__("rdata_0089DD80");
extern unsigned char rdata_0089DDE4[] __asm__("rdata_0089DDE4");
extern unsigned char rdata_0089E17C[] __asm__("rdata_0089E17C");
extern unsigned char rdata_0089E228[] __asm__("rdata_0089E228");
extern unsigned char rdata_0089E264[] __asm__("rdata_0089E264");
extern unsigned char rdata_0089E270[] __asm__("rdata_0089E270");
extern unsigned char rdata_0089E2C4[] __asm__("rdata_0089E2C4");
extern unsigned char rdata_0089E2CC[] __asm__("rdata_0089E2CC");
extern unsigned char rdata_0089E38C[] __asm__("rdata_0089E38C");
extern unsigned char rdata_0089E3A8[] __asm__("rdata_0089E3A8");
extern unsigned char rdata_0089E778[] __asm__("rdata_0089E778");
extern unsigned char rdata_0089E808[] __asm__("rdata_0089E808");
extern unsigned char rdata_0089E98C[] __asm__("rdata_0089E98C");
extern unsigned char rdata_0089E994[] __asm__("rdata_0089E994");
extern unsigned char rdata_0089E9A8[] __asm__("rdata_0089E9A8");
extern unsigned char rdata_0089E9B0[] __asm__("rdata_0089E9B0");
extern unsigned char rdata_0089E9B8[] __asm__("rdata_0089E9B8");
extern unsigned char rdata_0089E9C0[] __asm__("rdata_0089E9C0");
extern unsigned char rdata_0089E9C8[] __asm__("rdata_0089E9C8");
extern unsigned char rdata_0089E9D0[] __asm__("rdata_0089E9D0");
extern unsigned char rdata_0089E9D8[] __asm__("rdata_0089E9D8");
extern unsigned char rdata_0089E9E0[] __asm__("rdata_0089E9E0");
extern unsigned char rdata_0089EB60[] __asm__("rdata_0089EB60");
extern unsigned char rdata_0089EB88[] __asm__("rdata_0089EB88");
extern unsigned char rdata_0089EBF8[] __asm__("rdata_0089EBF8");
extern unsigned char rdata_0089F018[] __asm__("rdata_0089F018");
extern unsigned char rdata_0089F1C0[] __asm__("rdata_0089F1C0");
extern unsigned char rdata_0089F250[] __asm__("rdata_0089F250");
extern unsigned char rdata_0089F6FC[] __asm__("rdata_0089F6FC");
extern unsigned char rdata_0089FC00[] __asm__("rdata_0089FC00");
extern unsigned char rdata_008A0294[] __asm__("rdata_008A0294");
extern unsigned char rdata_008A0298[] __asm__("rdata_008A0298");
extern unsigned char rdata_008A0488[] __asm__("rdata_008A0488");
extern unsigned char rdata_008A0498[] __asm__("rdata_008A0498");
extern unsigned char rdata_008A04F0[] __asm__("rdata_008A04F0");
extern unsigned char rdata_008A051C[] __asm__("rdata_008A051C");
extern unsigned char rdata_008A0534[] __asm__("rdata_008A0534");
extern unsigned char rdata_008A055C[] __asm__("rdata_008A055C");
extern unsigned char rdata_008A05C4[] __asm__("rdata_008A05C4");
extern unsigned char rdata_008A06D4[] __asm__("rdata_008A06D4");
extern unsigned char rdata_008A06FC[] __asm__("rdata_008A06FC");
extern unsigned char rdata_008A0718[] __asm__("rdata_008A0718");
extern unsigned char rdata_008A0D64[] __asm__("rdata_008A0D64");
extern unsigned char rdata_008A0D78[] __asm__("rdata_008A0D78");
extern unsigned char rdata_008A0DA4[] __asm__("rdata_008A0DA4");
extern unsigned char rdata_008A0DAC[] __asm__("rdata_008A0DAC");
extern unsigned char rdata_008A0DBC[] __asm__("rdata_008A0DBC");
extern unsigned char rdata_008A0E50[] __asm__("rdata_008A0E50");
extern unsigned char rdata_008A0E9C[] __asm__("rdata_008A0E9C");
extern unsigned char rdata_008A0EC4[] __asm__("rdata_008A0EC4");
extern unsigned char rdata_008A1044[] __asm__("rdata_008A1044");
extern unsigned char rdata_008A1584[] __asm__("rdata_008A1584");
extern unsigned char rdata_008A17C8[] __asm__("rdata_008A17C8");
extern unsigned char rdata_008A1DC0[] __asm__("rdata_008A1DC0");
extern unsigned char rdata_008A1E80[] __asm__("rdata_008A1E80");
extern unsigned char rdata_008A26E0[] __asm__("rdata_008A26E0");
extern unsigned char rdata_008A2784[] __asm__("rdata_008A2784");
extern unsigned char rdata_008A2790[] __asm__("rdata_008A2790");
extern unsigned char rdata_008A2EF0[] __asm__("rdata_008A2EF0");
extern unsigned char rdata_008A2FB4[] __asm__("rdata_008A2FB4");
extern unsigned char rdata_008A2FB8[] __asm__("rdata_008A2FB8");
extern unsigned char rdata_008A2FBC[] __asm__("rdata_008A2FBC");
extern unsigned char rdata_008A2FC0[] __asm__("rdata_008A2FC0");
extern unsigned char rdata_008A2FC4[] __asm__("rdata_008A2FC4");
extern unsigned char rdata_008A2FC8[] __asm__("rdata_008A2FC8");
extern unsigned char rdata_008A2FCC[] __asm__("rdata_008A2FCC");
extern unsigned char rdata_008A2FD0[] __asm__("rdata_008A2FD0");
extern unsigned char rdata_008A2FD4[] __asm__("rdata_008A2FD4");
extern unsigned char rdata_008A2FD8[] __asm__("rdata_008A2FD8");
extern unsigned char rdata_008A2FDC[] __asm__("rdata_008A2FDC");
extern unsigned char rdata_008A3028[] __asm__("rdata_008A3028");
extern unsigned char rdata_008A3624[] __asm__("rdata_008A3624");
extern unsigned char rdata_008A3874[] __asm__("rdata_008A3874");
extern unsigned char rdata_008A3878[] __asm__("rdata_008A3878");
extern unsigned char rdata_008A3A3C[] __asm__("rdata_008A3A3C");
extern unsigned char rdata_008A3A7C[] __asm__("rdata_008A3A7C");
extern unsigned char rdata_008A3A8C[] __asm__("rdata_008A3A8C");
extern unsigned char rdata_008A3AD0[] __asm__("rdata_008A3AD0");
extern unsigned char rdata_008A3AE8[] __asm__("rdata_008A3AE8");
extern unsigned char rdata_008A3FB4[] __asm__("rdata_008A3FB4");
extern unsigned char rdata_008A4750[] __asm__("rdata_008A4750");
extern unsigned char rdata_008A475C[] __asm__("rdata_008A475C");
extern unsigned char rdata_008A47F8[] __asm__("rdata_008A47F8");
extern unsigned char rdata_008A535C[] __asm__("rdata_008A535C");
extern unsigned char rdata_008A53BC[] __asm__("rdata_008A53BC");
extern unsigned char rdata_008A56BC[] __asm__("rdata_008A56BC");
extern unsigned char rdata_008A56C8[] __asm__("rdata_008A56C8");
extern unsigned char rdata_008A56D4[] __asm__("rdata_008A56D4");
extern unsigned char rdata_008A56E0[] __asm__("rdata_008A56E0");
extern unsigned char rdata_008A56EC[] __asm__("rdata_008A56EC");
extern unsigned char rdata_008A56F8[] __asm__("rdata_008A56F8");
extern unsigned char rdata_008A5704[] __asm__("rdata_008A5704");
extern unsigned char rdata_008A5710[] __asm__("rdata_008A5710");
extern unsigned char rdata_008A571C[] __asm__("rdata_008A571C");
extern unsigned char rdata_008A5728[] __asm__("rdata_008A5728");
extern unsigned char rdata_008A5734[] __asm__("rdata_008A5734");
extern unsigned char rdata_008A5740[] __asm__("rdata_008A5740");
extern unsigned char rdata_008A574C[] __asm__("rdata_008A574C");
extern unsigned char rdata_008A5754[] __asm__("rdata_008A5754");
extern unsigned char rdata_008A5760[] __asm__("rdata_008A5760");
extern unsigned char rdata_008A576C[] __asm__("rdata_008A576C");
extern unsigned char rdata_008A5778[] __asm__("rdata_008A5778");
extern unsigned char rdata_008A5784[] __asm__("rdata_008A5784");
extern unsigned char rdata_008A5790[] __asm__("rdata_008A5790");
extern unsigned char rdata_008A579C[] __asm__("rdata_008A579C");
extern unsigned char rdata_008A57AC[] __asm__("rdata_008A57AC");
extern unsigned char rdata_008A57B4[] __asm__("rdata_008A57B4");
extern unsigned char rdata_008A57BC[] __asm__("rdata_008A57BC");
extern unsigned char rdata_008A57C8[] __asm__("rdata_008A57C8");
extern unsigned char rdata_008A57D4[] __asm__("rdata_008A57D4");
extern unsigned char rdata_008A57E0[] __asm__("rdata_008A57E0");
extern unsigned char rdata_008A57EC[] __asm__("rdata_008A57EC");
extern unsigned char rdata_008A57F4[] __asm__("rdata_008A57F4");
extern unsigned char rdata_008A57FC[] __asm__("rdata_008A57FC");
extern unsigned char rdata_008A5804[] __asm__("rdata_008A5804");
extern unsigned char rdata_008A580C[] __asm__("rdata_008A580C");
extern unsigned char rdata_008A5814[] __asm__("rdata_008A5814");
extern unsigned char rdata_008A5830[] __asm__("rdata_008A5830");
extern unsigned char rdata_008A5848[] __asm__("rdata_008A5848");
extern unsigned char rdata_008A5858[] __asm__("rdata_008A5858");
extern unsigned char rdata_008A5868[] __asm__("rdata_008A5868");
extern unsigned char rdata_008A5878[] __asm__("rdata_008A5878");
extern unsigned char rdata_008A5888[] __asm__("rdata_008A5888");
extern unsigned char rdata_008A5898[] __asm__("rdata_008A5898");
extern unsigned char rdata_008A58A8[] __asm__("rdata_008A58A8");
extern unsigned char rdata_008A58B8[] __asm__("rdata_008A58B8");
extern unsigned char rdata_008A58C8[] __asm__("rdata_008A58C8");
extern unsigned char rdata_008A58DC[] __asm__("rdata_008A58DC");
extern unsigned char rdata_008A58F0[] __asm__("rdata_008A58F0");
extern unsigned char rdata_008A5900[] __asm__("rdata_008A5900");
extern unsigned char rdata_008A5914[] __asm__("rdata_008A5914");
extern unsigned char rdata_008A5928[] __asm__("rdata_008A5928");
extern unsigned char rdata_008A5930[] __asm__("rdata_008A5930");
extern unsigned char rdata_008A5938[] __asm__("rdata_008A5938");
extern unsigned char rdata_008A5940[] __asm__("rdata_008A5940");
extern unsigned char rdata_008A5948[] __asm__("rdata_008A5948");
extern unsigned char rdata_008A5958[] __asm__("rdata_008A5958");
extern unsigned char rdata_008A5968[] __asm__("rdata_008A5968");
extern unsigned char rdata_008A5978[] __asm__("rdata_008A5978");
extern unsigned char rdata_008A5988[] __asm__("rdata_008A5988");
extern unsigned char rdata_008A599C[] __asm__("rdata_008A599C");
extern unsigned char rdata_008A59B0[] __asm__("rdata_008A59B0");
extern unsigned char rdata_008A59C4[] __asm__("rdata_008A59C4");
extern unsigned char rdata_008A59D4[] __asm__("rdata_008A59D4");
extern unsigned char rdata_008A59E8[] __asm__("rdata_008A59E8");
extern unsigned char rdata_008A59FC[] __asm__("rdata_008A59FC");
extern unsigned char rdata_008A5A14[] __asm__("rdata_008A5A14");
extern unsigned char rdata_008A5A24[] __asm__("rdata_008A5A24");
extern unsigned char rdata_008A5A3C[] __asm__("rdata_008A5A3C");
extern unsigned char rdata_008A5A54[] __asm__("rdata_008A5A54");
extern unsigned char rdata_008A5A6C[] __asm__("rdata_008A5A6C");
extern unsigned char rdata_008A5A84[] __asm__("rdata_008A5A84");
extern unsigned char rdata_008A5A98[] __asm__("rdata_008A5A98");
extern unsigned char rdata_008A6244[] __asm__("rdata_008A6244");
extern unsigned char rdata_008A6258[] __asm__("rdata_008A6258");
extern unsigned char rdata_008A626C[] __asm__("rdata_008A626C");
extern unsigned char rdata_008A6280[] __asm__("rdata_008A6280");
extern unsigned char rdata_008A6294[] __asm__("rdata_008A6294");
extern unsigned char rdata_008A62A8[] __asm__("rdata_008A62A8");
extern unsigned char rdata_008A62C0[] __asm__("rdata_008A62C0");
extern unsigned char rdata_008A66F8[] __asm__("rdata_008A66F8");
extern unsigned char rdata_008A6738[] __asm__("rdata_008A6738");
extern unsigned char rdata_008A67FC[] __asm__("rdata_008A67FC");
extern unsigned char rdata_008A6810[] __asm__("rdata_008A6810");
extern unsigned char rdata_008A6834[] __asm__("rdata_008A6834");
extern unsigned char rdata_008A6864[] __asm__("rdata_008A6864");
extern unsigned char rdata_008A687C[] __asm__("rdata_008A687C");
extern unsigned char rdata_008A68C0[] __asm__("rdata_008A68C0");
extern unsigned char rdata_008A68D4[] __asm__("rdata_008A68D4");
extern unsigned char rdata_008A68F0[] __asm__("rdata_008A68F0");
extern unsigned char rdata_008A690C[] __asm__("rdata_008A690C");
extern unsigned char rdata_008A6948[] __asm__("rdata_008A6948");
extern unsigned char rdata_008A6960[] __asm__("rdata_008A6960");
extern unsigned char rdata_008A69F8[] __asm__("rdata_008A69F8");
extern unsigned char rdata_008A6A7C[] __asm__("rdata_008A6A7C");
extern unsigned char rdata_008A6AE8[] __asm__("rdata_008A6AE8");
extern unsigned char rdata_008A6B64[] __asm__("rdata_008A6B64");
extern unsigned char rdata_008A6B78[] __asm__("rdata_008A6B78");
extern unsigned char rdata_008A6BF8[] __asm__("rdata_008A6BF8");
extern unsigned char rdata_008A6CF0[] __asm__("rdata_008A6CF0");
extern unsigned char rdata_008A6D60[] __asm__("rdata_008A6D60");
extern unsigned char rdata_008A6D90[] __asm__("rdata_008A6D90");
extern unsigned char rdata_008A6DAC[] __asm__("rdata_008A6DAC");
extern unsigned char rdata_008A6DD4[] __asm__("rdata_008A6DD4");
extern unsigned char rdata_008A6E00[] __asm__("rdata_008A6E00");
extern unsigned char rdata_008A6E1C[] __asm__("rdata_008A6E1C");
extern unsigned char rdata_008A6E54[] __asm__("rdata_008A6E54");
extern unsigned char rdata_008A6F18[] __asm__("rdata_008A6F18");
extern unsigned char rdata_008A6F30[] __asm__("rdata_008A6F30");
extern unsigned char rdata_008A6F44[] __asm__("rdata_008A6F44");
extern unsigned char rdata_008A6F84[] __asm__("rdata_008A6F84");
extern unsigned char rdata_008A6FB8[] __asm__("rdata_008A6FB8");
extern unsigned char rdata_008A7000[] __asm__("rdata_008A7000");
extern unsigned char rdata_008A7030[] __asm__("rdata_008A7030");
extern unsigned char rdata_008A7044[] __asm__("rdata_008A7044");
extern unsigned char rdata_008A709C[] __asm__("rdata_008A709C");
extern unsigned char rdata_008A70F8[] __asm__("rdata_008A70F8");
extern unsigned char rdata_008A7118[] __asm__("rdata_008A7118");
extern unsigned char rdata_008A7128[] __asm__("rdata_008A7128");
extern unsigned char rdata_008A7164[] __asm__("rdata_008A7164");
extern unsigned char rdata_008A7194[] __asm__("rdata_008A7194");
extern unsigned char rdata_008A71EC[] __asm__("rdata_008A71EC");
extern unsigned char rdata_008A7230[] __asm__("rdata_008A7230");
extern unsigned char rdata_008A72D0[] __asm__("rdata_008A72D0");
extern unsigned char rdata_008A72F0[] __asm__("rdata_008A72F0");
extern unsigned char rdata_008A7314[] __asm__("rdata_008A7314");
extern unsigned char rdata_008A736C[] __asm__("rdata_008A736C");
extern unsigned char rdata_008A7380[] __asm__("rdata_008A7380");
extern unsigned char rdata_008A73B8[] __asm__("rdata_008A73B8");
extern unsigned char rdata_008A7400[] __asm__("rdata_008A7400");
extern unsigned char rdata_008A7478[] __asm__("rdata_008A7478");
extern unsigned char rdata_008A749C[] __asm__("rdata_008A749C");
extern unsigned char rdata_008A7500[] __asm__("rdata_008A7500");
extern unsigned char rdata_008A7554[] __asm__("rdata_008A7554");
extern unsigned char rdata_008A7584[] __asm__("rdata_008A7584");
extern unsigned char rdata_008A7598[] __asm__("rdata_008A7598");
extern unsigned char rdata_008A75B0[] __asm__("rdata_008A75B0");
extern unsigned char rdata_008A75D8[] __asm__("rdata_008A75D8");
extern unsigned char rdata_008A75F0[] __asm__("rdata_008A75F0");
extern unsigned char rdata_008A7620[] __asm__("rdata_008A7620");
extern unsigned char rdata_008A7630[] __asm__("rdata_008A7630");
extern unsigned char rdata_008A7654[] __asm__("rdata_008A7654");
extern unsigned char rdata_008A7664[] __asm__("rdata_008A7664");
extern unsigned char rdata_008A7678[] __asm__("rdata_008A7678");
extern unsigned char rdata_008A76D8[] __asm__("rdata_008A76D8");
extern unsigned char rdata_008A76F4[] __asm__("rdata_008A76F4");
extern unsigned char rdata_008A7A6C[] __asm__("rdata_008A7A6C");
extern unsigned char rdata_008A7B00[] __asm__("rdata_008A7B00");
extern unsigned char rdata_008A7B9C[] __asm__("rdata_008A7B9C");
extern unsigned char rdata_008A7C18[] __asm__("rdata_008A7C18");
extern unsigned char rdata_008A7C20[] __asm__("rdata_008A7C20");
extern unsigned char rdata_008A7C9C[] __asm__("rdata_008A7C9C");
extern unsigned char rdata_008A7CB0[] __asm__("rdata_008A7CB0");
extern unsigned char rdata_008A7D78[] __asm__("rdata_008A7D78");
extern unsigned char rdata_008A7D98[] __asm__("rdata_008A7D98");
extern unsigned char rdata_008A7DB8[] __asm__("rdata_008A7DB8");
extern unsigned char rdata_008A7DC4[] __asm__("rdata_008A7DC4");
extern unsigned char rdata_008A7DDC[] __asm__("rdata_008A7DDC");
extern unsigned char rdata_008A7DE4[] __asm__("rdata_008A7DE4");
extern unsigned char rdata_008A87A8[] __asm__("rdata_008A87A8");
extern unsigned char rdata_008A8884[] __asm__("rdata_008A8884");
extern unsigned char rdata_008A8910[] __asm__("rdata_008A8910");
extern unsigned char rdata_008A8984[] __asm__("rdata_008A8984");
extern unsigned char rdata_008A89E4[] __asm__("rdata_008A89E4");
extern unsigned char rdata_008A8AA0[] __asm__("rdata_008A8AA0");
extern unsigned char rdata_008A8AE8[] __asm__("rdata_008A8AE8");
extern unsigned char rdata_008A8DB4[] __asm__("rdata_008A8DB4");
extern unsigned char rdata_008A8EF4[] __asm__("rdata_008A8EF4");
extern unsigned char rdata_008A922C[] __asm__("rdata_008A922C");
extern unsigned char rdata_008A927C[] __asm__("rdata_008A927C");
extern unsigned char rdata_008A92D4[] __asm__("rdata_008A92D4");
extern unsigned char rdata_008A9388[] __asm__("rdata_008A9388");
extern unsigned char rdata_008A938C[] __asm__("rdata_008A938C");
extern unsigned char rdata_008A9390[] __asm__("rdata_008A9390");
extern unsigned char rdata_008A9398[] __asm__("rdata_008A9398");
extern unsigned char rdata_008A939C[] __asm__("rdata_008A939C");
extern unsigned char rdata_008A93A0[] __asm__("rdata_008A93A0");
extern unsigned char rdata_008A93EC[] __asm__("rdata_008A93EC");
extern unsigned char rdata_008A9478[] __asm__("rdata_008A9478");
extern unsigned char rdata_008A94A0[] __asm__("rdata_008A94A0");
extern unsigned char rdata_008A94E4[] __asm__("rdata_008A94E4");
extern unsigned char rdata_008A9500[] __asm__("rdata_008A9500");
extern unsigned char rdata_008A9DD8[] __asm__("rdata_008A9DD8");
extern unsigned char rdata_008AA27C[] __asm__("rdata_008AA27C");
extern unsigned char rdata_008AA518[] __asm__("rdata_008AA518");
extern unsigned char rdata_008AA638[] __asm__("rdata_008AA638");
extern unsigned char rdata_008AAA10[] __asm__("rdata_008AAA10");
extern unsigned char rdata_008AABD8[] __asm__("rdata_008AABD8");
extern unsigned char rdata_008AABE0[] __asm__("rdata_008AABE0");
extern unsigned char rdata_008AAC1C[] __asm__("rdata_008AAC1C");
extern unsigned char rdata_008AAC20[] __asm__("rdata_008AAC20");
extern unsigned char rdata_008AAC74[] __asm__("rdata_008AAC74");
extern unsigned char rdata_008AAE88[] __asm__("rdata_008AAE88");
extern unsigned char rdata_008AAE8C[] __asm__("rdata_008AAE8C");
extern unsigned char rdata_008AB22C[] __asm__("rdata_008AB22C");
extern unsigned char rdata_008AB230[] __asm__("rdata_008AB230");
extern unsigned char rdata_008AB238[] __asm__("rdata_008AB238");
extern unsigned char rdata_008AB250[] __asm__("rdata_008AB250");
extern unsigned char rdata_008AB388[] __asm__("rdata_008AB388");
extern unsigned char rdata_008AB69C[] __asm__("rdata_008AB69C");
extern unsigned char rdata_008ABABC[] __asm__("rdata_008ABABC");
extern unsigned char rdata_008AC148[] __asm__("rdata_008AC148");
extern unsigned char rdata_008ADE98[] __asm__("rdata_008ADE98");
extern unsigned char rdata_008AE820[] __asm__("rdata_008AE820");
extern unsigned char rdata_008AE830[] __asm__("rdata_008AE830");
extern unsigned char rdata_008AE8F8[] __asm__("rdata_008AE8F8");
extern unsigned char rdata_008AEB6C[] __asm__("rdata_008AEB6C");
extern unsigned char rdata_008AEB74[] __asm__("rdata_008AEB74");
extern unsigned char rdata_008AEB7C[] __asm__("rdata_008AEB7C");
extern unsigned char rdata_008AF2B8[] __asm__("rdata_008AF2B8");
extern unsigned char rdata_008AF2C0[] __asm__("rdata_008AF2C0");
extern unsigned char rdata_008AF2C4[] __asm__("rdata_008AF2C4");
extern unsigned char rdata_008AF2C8[] __asm__("rdata_008AF2C8");
extern unsigned char rdata_008AF2D0[] __asm__("rdata_008AF2D0");
extern unsigned char rdata_008AF58C[] __asm__("rdata_008AF58C");
extern unsigned char rdata_008AF5CC[] __asm__("rdata_008AF5CC");
extern unsigned char rdata_008AF994[] __asm__("rdata_008AF994");
extern unsigned char rdata_008AF9F0[] __asm__("rdata_008AF9F0");
extern unsigned char rdata_008AF9F4[] __asm__("rdata_008AF9F4");
extern unsigned char rdata_008AFB58[] __asm__("rdata_008AFB58");
extern unsigned char rdata_008AFB80[] __asm__("rdata_008AFB80");
extern unsigned char rdata_008AFFE8[] __asm__("rdata_008AFFE8");
extern unsigned char rdata_008B00C0[] __asm__("rdata_008B00C0");
extern unsigned char rdata_008B0148[] __asm__("rdata_008B0148");
extern unsigned char rdata_008B0150[] __asm__("rdata_008B0150");
extern unsigned char rdata_008B0158[] __asm__("rdata_008B0158");
extern unsigned char rdata_008B0160[] __asm__("rdata_008B0160");
extern unsigned char rdata_008B0168[] __asm__("rdata_008B0168");
extern unsigned char rdata_008B0170[] __asm__("rdata_008B0170");
extern unsigned char rdata_008B03CC[] __asm__("rdata_008B03CC");
extern unsigned char rdata_008B0478[] __asm__("rdata_008B0478");
extern unsigned char rdata_008B0590[] __asm__("rdata_008B0590");
extern unsigned char rdata_008B05F4[] __asm__("rdata_008B05F4");
extern unsigned char rdata_008B0648[] __asm__("rdata_008B0648");
extern unsigned char rdata_008B0654[] __asm__("rdata_008B0654");
extern unsigned char rdata_008B06E8[] __asm__("rdata_008B06E8");
extern unsigned char rdata_008B08B8[] __asm__("rdata_008B08B8");
extern unsigned char rdata_008B0D60[] __asm__("rdata_008B0D60");
extern unsigned char rdata_008B0E5C[] __asm__("rdata_008B0E5C");
extern unsigned char rdata_008B0E70[] __asm__("rdata_008B0E70");
extern unsigned char rdata_008B0E78[] __asm__("rdata_008B0E78");
extern unsigned char rdata_008B144C[] __asm__("rdata_008B144C");
extern unsigned char rdata_008B1550[] __asm__("rdata_008B1550");
extern unsigned char rdata_008B15DC[] __asm__("rdata_008B15DC");
extern unsigned char rdata_008B170C[] __asm__("rdata_008B170C");
extern unsigned char rdata_008B1CC0[] __asm__("rdata_008B1CC0");
extern unsigned char rdata_008B1D98[] __asm__("rdata_008B1D98");
extern unsigned char rdata_008B21E8[] __asm__("rdata_008B21E8");
extern unsigned char rdata_008B264C[] __asm__("rdata_008B264C");
extern unsigned char rdata_008B268C[] __asm__("rdata_008B268C");
extern unsigned char rdata_008B2A08[] __asm__("rdata_008B2A08");
extern unsigned char rdata_008B2A54[] __asm__("rdata_008B2A54");
extern unsigned char rdata_008B2AEC[] __asm__("rdata_008B2AEC");
extern unsigned char rdata_008B2C0C[] __asm__("rdata_008B2C0C");
extern unsigned char rdata_008B2E60[] __asm__("rdata_008B2E60");
extern unsigned char rdata_008B2F58[] __asm__("rdata_008B2F58");
extern unsigned char rdata_008B426C[] __asm__("rdata_008B426C");
extern unsigned char rdata_008B46D8[] __asm__("rdata_008B46D8");
extern unsigned char rdata_008B46EC[] __asm__("rdata_008B46EC");
extern unsigned char rdata_008B474C[] __asm__("rdata_008B474C");
extern unsigned char rdata_008B47C0[] __asm__("rdata_008B47C0");
extern unsigned char rdata_008B480C[] __asm__("rdata_008B480C");
extern unsigned char rdata_008B48C0[] __asm__("rdata_008B48C0");
extern unsigned char rdata_008B4904[] __asm__("rdata_008B4904");
extern unsigned char rdata_008B493C[] __asm__("rdata_008B493C");
extern unsigned char rdata_008B4C2C[] __asm__("rdata_008B4C2C");
extern unsigned char rdata_008B4CBC[] __asm__("rdata_008B4CBC");
extern unsigned char rdata_008B4CF4[] __asm__("rdata_008B4CF4");
extern unsigned char rdata_008B4D94[] __asm__("rdata_008B4D94");
extern unsigned char rdata_008B5024[] __asm__("rdata_008B5024");
extern unsigned char rdata_008B5064[] __asm__("rdata_008B5064");
extern unsigned char rdata_008B5170[] __asm__("rdata_008B5170");
extern unsigned char rdata_008B5228[] __asm__("rdata_008B5228");
extern unsigned char rdata_008B5A0C[] __asm__("rdata_008B5A0C");
extern unsigned char rdata_008B5A90[] __asm__("rdata_008B5A90");
extern unsigned char rdata_008B5B18[] __asm__("rdata_008B5B18");
extern unsigned char rdata_008B5B1F[] __asm__("rdata_008B5B1F");
extern unsigned char rdata_008B5B30[] __asm__("rdata_008B5B30");
extern unsigned char rdata_008B5D54[] __asm__("rdata_008B5D54");
extern unsigned char rdata_008B68CC[] __asm__("rdata_008B68CC");
extern unsigned char rdata_008B68F0[] __asm__("rdata_008B68F0");
extern unsigned char rdata_008B7180[] __asm__("rdata_008B7180");
extern unsigned char rdata_008B719C[] __asm__("rdata_008B719C");
extern unsigned char rdata_008B71A8[] __asm__("rdata_008B71A8");
extern unsigned char rdata_008B71D8[] __asm__("rdata_008B71D8");
extern unsigned char rdata_008B71DC[] __asm__("rdata_008B71DC");
extern unsigned char rdata_008B71E0[] __asm__("rdata_008B71E0");
extern unsigned char rdata_008B9214[] __asm__("rdata_008B9214");
extern unsigned char rdata_008C18B0[] __asm__("rdata_008C18B0");
extern unsigned char rdata_008C1950[] __asm__("rdata_008C1950");
extern unsigned char rdata_008C1C30[] __asm__("rdata_008C1C30");
extern unsigned char rdata_008C1F40[] __asm__("rdata_008C1F40");
extern unsigned char rdata_008C1F98[] __asm__("rdata_008C1F98");
extern unsigned char rdata_008C2124[] __asm__("rdata_008C2124");
extern unsigned char rdata_008C220C[] __asm__("rdata_008C220C");
extern unsigned char rdata_008C2740[] __asm__("rdata_008C2740");
extern unsigned char rdata_008C276C[] __asm__("rdata_008C276C");
extern unsigned char rdata_008C279C[] __asm__("rdata_008C279C");
extern unsigned char rdata_008C38A0[] __asm__("rdata_008C38A0");
extern unsigned char rdata_008C38A8[] __asm__("rdata_008C38A8");
extern unsigned char rdata_008C38B0[] __asm__("rdata_008C38B0");
extern unsigned char rdata_008C5CA8[] __asm__("rdata_008C5CA8");
extern unsigned char rdata_008C620C[] __asm__("rdata_008C620C");
extern unsigned char rdata_008C67CC[] __asm__("rdata_008C67CC");
extern unsigned char rdata_008C67F4[] __asm__("rdata_008C67F4");
extern unsigned char rdata_008C6A38[] __asm__("rdata_008C6A38");
extern unsigned char rdata_008C6B50[] __asm__("rdata_008C6B50");
extern unsigned char data_008EB33C[] __asm__("data_008EB33C");
extern unsigned char data_008EC4E0[] __asm__("data_008EC4E0");
extern unsigned char data_008EE320[] __asm__("data_008EE320");
extern unsigned char data_008EE3A4[] __asm__("data_008EE3A4");
extern unsigned char data_008EE42C[] __asm__("data_008EE42C");
extern unsigned char data_008EE4D0[] __asm__("data_008EE4D0");
extern unsigned char data_008EE4D4[] __asm__("data_008EE4D4");
extern unsigned char data_008EE4E4[] __asm__("data_008EE4E4");
extern unsigned char data_008EF998[] __asm__("data_008EF998");
extern unsigned char data_008EFA38[] __asm__("data_008EFA38");
extern unsigned char data_008F2260[] __asm__("data_008F2260");
extern unsigned char data_008F23E8[] __asm__("data_008F23E8");
extern unsigned char data_008F2A28[] __asm__("data_008F2A28");
extern unsigned char data_008F32B0[] __asm__("data_008F32B0");
extern unsigned char data_008F3814[] __asm__("data_008F3814");
extern unsigned char data_008F3C44[] __asm__("data_008F3C44");
extern unsigned char data_008F3F38[] __asm__("data_008F3F38");
extern unsigned char data_008F42C4[] __asm__("data_008F42C4");
extern unsigned char data_008F42C8[] __asm__("data_008F42C8");
extern unsigned char data_008F42E8[] __asm__("data_008F42E8");
extern unsigned char data_008F5F40[] __asm__("data_008F5F40");
extern unsigned char data_008F6C80[] __asm__("data_008F6C80");
extern unsigned char data_008F7DD4[] __asm__("data_008F7DD4");
extern unsigned char data_008F815C[] __asm__("data_008F815C");
extern unsigned char data_008F82F0[] __asm__("data_008F82F0");
extern unsigned char data_008F82F4[] __asm__("data_008F82F4");
extern unsigned char data_008F8304[] __asm__("data_008F8304");
extern unsigned char data_008F8308[] __asm__("data_008F8308");
extern unsigned char data_008F830C[] __asm__("data_008F830C");
extern unsigned char data_008F8310[] __asm__("data_008F8310");
extern unsigned char data_008F8314[] __asm__("data_008F8314");
extern unsigned char data_008F8334[] __asm__("data_008F8334");
extern unsigned char data_008F834C[] __asm__("data_008F834C");
extern unsigned char data_008F8508[] __asm__("data_008F8508");
extern unsigned char data_008F8694[] __asm__("data_008F8694");
extern unsigned char data_008F86E4[] __asm__("data_008F86E4");
extern unsigned char data_008F86EC[] __asm__("data_008F86EC");
extern unsigned char data_008F86F8[] __asm__("data_008F86F8");
extern unsigned char data_008F86FC[] __asm__("data_008F86FC");
extern unsigned char data_008F8700[] __asm__("data_008F8700");
extern unsigned char data_008F8704[] __asm__("data_008F8704");
extern unsigned char data_008F8708[] __asm__("data_008F8708");
extern unsigned char data_008F870C[] __asm__("data_008F870C");
extern unsigned char data_008F8718[] __asm__("data_008F8718");
extern unsigned char data_008F876C[] __asm__("data_008F876C");
extern unsigned char data_008F87A8[] __asm__("data_008F87A8");
extern unsigned char data_008F8AA8[] __asm__("data_008F8AA8");
extern unsigned char data_008F8AB0[] __asm__("data_008F8AB0");
extern unsigned char data_008F8DCC[] __asm__("data_008F8DCC");
extern unsigned char data_008F8DD0[] __asm__("data_008F8DD0");
extern unsigned char data_008F8DD4[] __asm__("data_008F8DD4");
extern unsigned char data_008F9B0C[] __asm__("data_008F9B0C");
extern unsigned char data_008F9B28[] __asm__("data_008F9B28");
extern unsigned char data_008FAE40[] __asm__("data_008FAE40");
extern unsigned char data_008FAE64[] __asm__("data_008FAE64");
extern unsigned char data_008FAE68[] __asm__("data_008FAE68");
extern unsigned char data_008FAE6C[] __asm__("data_008FAE6C");
extern unsigned char data_008FB574[] __asm__("data_008FB574");
extern unsigned char data_008FBC8C[] __asm__("data_008FBC8C");
extern unsigned char data_008FBD18[] __asm__("data_008FBD18");
extern unsigned char data_00901748[] __asm__("data_00901748");
extern unsigned char data_009017AC[] __asm__("data_009017AC");
extern unsigned char data_009017B8[] __asm__("data_009017B8");
extern unsigned char data_009017BC[] __asm__("data_009017BC");
extern unsigned char data_009017D0[] __asm__("data_009017D0");
extern unsigned char data_009017D4[] __asm__("data_009017D4");
extern unsigned char data_009017DC[] __asm__("data_009017DC");
extern unsigned char data_009017E8[] __asm__("data_009017E8");
extern unsigned char data_009017EC[] __asm__("data_009017EC");
extern unsigned char data_009017F4[] __asm__("data_009017F4");
extern unsigned char data_009017F8[] __asm__("data_009017F8");
extern unsigned char data_009017FC[] __asm__("data_009017FC");
extern unsigned char data_00901808[] __asm__("data_00901808");
extern unsigned char data_00901810[] __asm__("data_00901810");
extern unsigned char data_00901818[] __asm__("data_00901818");
extern unsigned char data_0090181C[] __asm__("data_0090181C");
extern unsigned char data_00901820[] __asm__("data_00901820");
extern unsigned char data_00901824[] __asm__("data_00901824");
extern unsigned char data_00901828[] __asm__("data_00901828");
extern unsigned char data_00901830[] __asm__("data_00901830");
extern unsigned char data_00901840[] __asm__("data_00901840");
extern unsigned char data_00901844[] __asm__("data_00901844");
extern unsigned char data_0090185C[] __asm__("data_0090185C");
extern unsigned char data_0090187C[] __asm__("data_0090187C");
extern unsigned char data_00901880[] __asm__("data_00901880");
extern unsigned char data_00901884[] __asm__("data_00901884");
extern unsigned char data_00901890[] __asm__("data_00901890");
extern unsigned char data_00901898[] __asm__("data_00901898");
extern unsigned char data_009018A0[] __asm__("data_009018A0");
extern unsigned char data_009018B0[] __asm__("data_009018B0");
extern unsigned char data_009018B8[] __asm__("data_009018B8");
extern unsigned char data_00901B1C[] __asm__("data_00901B1C");
extern unsigned char data_00901BC0[] __asm__("data_00901BC0");
extern unsigned char data_00901BC8[] __asm__("data_00901BC8");
extern unsigned char data_00902144[] __asm__("data_00902144");
extern unsigned char data_00903160[] __asm__("data_00903160");
extern unsigned char data_009032F0[] __asm__("data_009032F0");
extern unsigned char data_00903320[] __asm__("data_00903320");
extern unsigned char data_00903328[] __asm__("data_00903328");
extern unsigned char data_00903534[] __asm__("data_00903534");
extern unsigned char data_00903538[] __asm__("data_00903538");
extern unsigned char data_0090353C[] __asm__("data_0090353C");
extern unsigned char data_00903548[] __asm__("data_00903548");
extern unsigned char data_00903554[] __asm__("data_00903554");
extern unsigned char data_00903658[] __asm__("data_00903658");
extern unsigned char data_00903690[] __asm__("data_00903690");
extern unsigned char data_00904A00[] __asm__("data_00904A00");
extern unsigned char data_00904A68[] __asm__("data_00904A68");
extern unsigned char data_00904B3C[] __asm__("data_00904B3C");
extern unsigned char data_00904B40[] __asm__("data_00904B40");
extern unsigned char data_009053C8[] __asm__("data_009053C8");
extern unsigned char data_00905800[] __asm__("data_00905800");
extern unsigned char data_00905958[] __asm__("data_00905958");
extern unsigned char data_00905CE4[] __asm__("data_00905CE4");
extern unsigned char data_00905DF8[] __asm__("data_00905DF8");
extern unsigned char data_00905E9C[] __asm__("data_00905E9C");
extern unsigned char data_00906980[] __asm__("data_00906980");
extern unsigned char data_00907FA8[] __asm__("data_00907FA8");
extern unsigned char data_00909E54[] __asm__("data_00909E54");
extern unsigned char data_00909E58[] __asm__("data_00909E58");
extern unsigned char data_00909E5C[] __asm__("data_00909E5C");
extern unsigned char data_0090D318[] __asm__("data_0090D318");
extern unsigned char data_0090D32C[] __asm__("data_0090D32C");
extern unsigned char data_0090D5E8[] __asm__("data_0090D5E8");
extern unsigned char data_0090D5EC[] __asm__("data_0090D5EC");
extern unsigned char data_0090D8C8[] __asm__("data_0090D8C8");
extern unsigned char data_0090D8E8[] __asm__("data_0090D8E8");
extern unsigned char data_0090D9D0[] __asm__("data_0090D9D0");
extern unsigned char data_0090D9E4[] __asm__("data_0090D9E4");
extern unsigned char data_0090DA10[] __asm__("data_0090DA10");
extern unsigned char data_0090DA14[] __asm__("data_0090DA14");
extern unsigned char data_0090DA18[] __asm__("data_0090DA18");
extern unsigned char data_0090DA1C[] __asm__("data_0090DA1C");
extern unsigned char data_0090DA20[] __asm__("data_0090DA20");
extern unsigned char data_0090DA24[] __asm__("data_0090DA24");
extern unsigned char data_0090DAC4[] __asm__("data_0090DAC4");
extern unsigned char data_0090DB3C[] __asm__("data_0090DB3C");
extern unsigned char data_0090DCBC[] __asm__("data_0090DCBC");
extern unsigned char data_0090DD40[] __asm__("data_0090DD40");
extern unsigned char bss_0090E630[] __asm__("bss_0090E630");
extern unsigned char bss_0090E634[] __asm__("bss_0090E634");
extern unsigned char bss_0090E63C[] __asm__("bss_0090E63C");
extern unsigned char bss_00910EE0[] __asm__("bss_00910EE0");
extern unsigned char bss_00910EF4[] __asm__("bss_00910EF4");
extern unsigned char bss_00910EF8[] __asm__("bss_00910EF8");
extern unsigned char bss_00911020[] __asm__("bss_00911020");
extern unsigned char bss_00911024[] __asm__("bss_00911024");
extern unsigned char bss_0091102C[] __asm__("bss_0091102C");
extern unsigned char bss_00911050[] __asm__("bss_00911050");
extern unsigned char bss_00911054[] __asm__("bss_00911054");
extern unsigned char bss_00911055[] __asm__("bss_00911055");
extern unsigned char bss_00911056[] __asm__("bss_00911056");
extern unsigned char bss_00911098[] __asm__("bss_00911098");
extern unsigned char bss_0091109C[] __asm__("bss_0091109C");
extern unsigned char bss_009110A0[] __asm__("bss_009110A0");
extern unsigned char bss_009110A1[] __asm__("bss_009110A1");
extern unsigned char bss_009112FC[] __asm__("bss_009112FC");
extern unsigned char bss_0091133C[] __asm__("bss_0091133C");
extern unsigned char bss_00911360[] __asm__("bss_00911360");
extern unsigned char bss_00911760[] __asm__("bss_00911760");
extern unsigned char bss_00911768[] __asm__("bss_00911768");
extern unsigned char bss_009117D0[] __asm__("bss_009117D0");
extern unsigned char bss_009117F0[] __asm__("bss_009117F0");
extern unsigned char bss_009117F4[] __asm__("bss_009117F4");
extern unsigned char bss_00911800[] __asm__("bss_00911800");
extern unsigned char bss_0091180C[] __asm__("bss_0091180C");
extern unsigned char bss_00911824[] __asm__("bss_00911824");
extern unsigned char bss_00911F80[] __asm__("bss_00911F80");
extern unsigned char bss_00911FA8[] __asm__("bss_00911FA8");
extern unsigned char bss_00912018[] __asm__("bss_00912018");
extern unsigned char bss_00912100[] __asm__("bss_00912100");
extern unsigned char bss_009123CC[] __asm__("bss_009123CC");
extern unsigned char bss_00913DB0[] __asm__("bss_00913DB0");
extern unsigned char bss_00913E10[] __asm__("bss_00913E10");
extern unsigned char bss_00913E70[] __asm__("bss_00913E70");
extern unsigned char bss_00914260[] __asm__("bss_00914260");
extern unsigned char bss_00914264[] __asm__("bss_00914264");
extern unsigned char bss_00914268[] __asm__("bss_00914268");
extern unsigned char bss_0091426C[] __asm__("bss_0091426C");
extern unsigned char bss_00914270[] __asm__("bss_00914270");
extern unsigned char bss_00914274[] __asm__("bss_00914274");
extern unsigned char bss_00914278[] __asm__("bss_00914278");
extern unsigned char bss_0091427C[] __asm__("bss_0091427C");
extern unsigned char bss_00914280[] __asm__("bss_00914280");
extern unsigned char bss_00914284[] __asm__("bss_00914284");
extern unsigned char bss_00914288[] __asm__("bss_00914288");
extern unsigned char bss_0091428C[] __asm__("bss_0091428C");
extern unsigned char bss_009142C8[] __asm__("bss_009142C8");
extern unsigned char bss_009142D0[] __asm__("bss_009142D0");
extern unsigned char bss_009142D8[] __asm__("bss_009142D8");
extern unsigned char bss_009142DC[] __asm__("bss_009142DC");
extern unsigned char bss_00914520[] __asm__("bss_00914520");
extern unsigned char bss_00914560[] __asm__("bss_00914560");
extern unsigned char bss_00914580[] __asm__("bss_00914580");
extern unsigned char bss_00914584[] __asm__("bss_00914584");
extern unsigned char bss_00914588[] __asm__("bss_00914588");
extern unsigned char bss_00914614[] __asm__("bss_00914614");
extern unsigned char bss_00914660[] __asm__("bss_00914660");
extern unsigned char bss_009147A4[] __asm__("bss_009147A4");
extern unsigned char bss_00914958[] __asm__("bss_00914958");
extern unsigned char bss_00914B08[] __asm__("bss_00914B08");
extern unsigned char bss_00915110[] __asm__("bss_00915110");
extern unsigned char bss_00915180[] __asm__("bss_00915180");
extern unsigned char bss_00915F84[] __asm__("bss_00915F84");
extern unsigned char bss_00915F88[] __asm__("bss_00915F88");
extern unsigned char bss_00915F94[] __asm__("bss_00915F94");
extern unsigned char bss_00915F98[] __asm__("bss_00915F98");
extern unsigned char bss_00915FB0[] __asm__("bss_00915FB0");
extern unsigned char bss_00915FB4[] __asm__("bss_00915FB4");
extern unsigned char bss_00915FD8[] __asm__("bss_00915FD8");
extern unsigned char bss_00915FE0[] __asm__("bss_00915FE0");
extern unsigned char bss_00915FE4[] __asm__("bss_00915FE4");
extern unsigned char bss_00916040[] __asm__("bss_00916040");
extern unsigned char bss_00916044[] __asm__("bss_00916044");
extern unsigned char bss_00916048[] __asm__("bss_00916048");
extern unsigned char bss_00916054[] __asm__("bss_00916054");
extern unsigned char bss_00916058[] __asm__("bss_00916058");
extern unsigned char bss_0091605C[] __asm__("bss_0091605C");
extern unsigned char bss_00916064[] __asm__("bss_00916064");
extern unsigned char bss_00916068[] __asm__("bss_00916068");
extern unsigned char bss_0091606C[] __asm__("bss_0091606C");
extern unsigned char bss_009173F8[] __asm__("bss_009173F8");
extern unsigned char bss_00917400[] __asm__("bss_00917400");
extern unsigned char bss_00919620[] __asm__("bss_00919620");
extern unsigned char bss_00919650[] __asm__("bss_00919650");
extern unsigned char bss_009196C0[] __asm__("bss_009196C0");
extern unsigned char bss_00919730[] __asm__("bss_00919730");
extern unsigned char bss_00919CD8[] __asm__("bss_00919CD8");
extern unsigned char bss_00919E20[] __asm__("bss_00919E20");
extern unsigned char bss_0091C398[] __asm__("online_player_summary_record");
extern unsigned char bss_0091C39C[] __asm__("online_player_summary_text");
extern unsigned char bss_0091C5BF[] __asm__("online_player_summary_trailing_byte");
extern unsigned char bss_0091CA4C[] __asm__("bss_0091CA4C");
extern unsigned char bss_0091CA58[] __asm__("bss_0091CA58");
extern unsigned char bss_0091CA60[] __asm__("bss_0091CA60");
extern unsigned char bss_0091CA8C[] __asm__("bss_0091CA8C");
extern unsigned char bss_0091CA90[] __asm__("bss_0091CA90");
extern unsigned char bss_0091CAD0[] __asm__("bss_0091CAD0");
extern unsigned char bss_0091CADC[] __asm__("bss_0091CADC");
extern unsigned char bss_0091CAE4[] __asm__("bss_0091CAE4");
extern unsigned char bss_0091CB10[] __asm__("bss_0091CB10");
extern unsigned char bss_0091CB15[] __asm__("bss_0091CB15");
extern unsigned char bss_0091CB20[] __asm__("bss_0091CB20");
extern unsigned char bss_0091CEF8[] __asm__("bss_0091CEF8");
extern unsigned char bss_0091CF04[] __asm__("bss_0091CF04");
extern unsigned char bss_0091CF28[] __asm__("bss_0091CF28");
extern unsigned char bss_0091CF38[] __asm__("bss_0091CF38");
extern unsigned char bss_0091CF3C[] __asm__("bss_0091CF3C");
extern unsigned char bss_0091CF58[] __asm__("bss_0091CF58");
extern unsigned char bss_0091CF90[] __asm__("bss_0091CF90");
extern unsigned char bss_0091CF95[] __asm__("bss_0091CF95");
extern unsigned char bss_0091D3D8[] __asm__("bss_0091D3D8");
extern unsigned char bss_0091DDBC[] __asm__("bss_0091DDBC");
extern unsigned char bss_0091E0C8[] __asm__("bss_0091E0C8");
extern unsigned char bss_0091E0D0[] __asm__("bss_0091E0D0");
extern unsigned char bss_0091E0D8[] __asm__("bss_0091E0D8");
extern unsigned char bss_0091E148[] __asm__("bss_0091E148");
extern unsigned char bss_0091F150[] __asm__("bss_0091F150");
extern unsigned char bss_0091F1D8[] __asm__("bss_0091F1D8");
extern unsigned char bss_0091F1E0[] __asm__("bss_0091F1E0");
extern unsigned char bss_0091F1E8[] __asm__("bss_0091F1E8");
extern unsigned char bss_0091F3FC[] __asm__("bss_0091F3FC");
extern unsigned char bss_0091F418[] __asm__("bss_0091F418");
extern unsigned char bss_0091F41C[] __asm__("bss_0091F41C");
extern unsigned char bss_0091F430[] __asm__("bss_0091F430");
extern unsigned char bss_00920389[] __asm__("bss_00920389");
extern unsigned char bss_0092038A[] __asm__("bss_0092038A");
extern unsigned char bss_0092038C[] __asm__("bss_0092038C");
extern unsigned char bss_00920390[] __asm__("bss_00920390");
extern unsigned char bss_00920394[] __asm__("bss_00920394");
extern unsigned char bss_009203A4[] __asm__("bss_009203A4");
extern unsigned char bss_009203A8[] __asm__("bss_009203A8");
extern unsigned char bss_009203B0[] __asm__("bss_009203B0");
extern unsigned char bss_009203B4[] __asm__("bss_009203B4");
extern unsigned char bss_009203C4[] __asm__("bss_009203C4");
extern unsigned char bss_009205C0[] __asm__("bss_009205C0");
extern unsigned char bss_009257EC[] __asm__("bss_009257EC");
extern unsigned char bss_00925850[] __asm__("bss_00925850");
extern unsigned char bss_00925858[] __asm__("bss_00925858");
extern unsigned char bss_0092585C[] __asm__("bss_0092585C");
extern unsigned char bss_00925860[] __asm__("bss_00925860");
extern unsigned char bss_00925878[] __asm__("bss_00925878");
extern unsigned char bss_00925884[] __asm__("bss_00925884");
extern unsigned char bss_00925888[] __asm__("bss_00925888");
extern unsigned char bss_00925890[] __asm__("bss_00925890");
extern unsigned char bss_00925894[] __asm__("bss_00925894");
extern unsigned char bss_00925898[] __asm__("bss_00925898");
extern unsigned char bss_009258D4[] __asm__("bss_009258D4");
extern unsigned char bss_009258D8[] __asm__("bss_009258D8");
extern unsigned char bss_009258DC[] __asm__("bss_009258DC");
extern unsigned char bss_009258E0[] __asm__("bss_009258E0");
extern unsigned char bss_009258E4[] __asm__("bss_009258E4");
extern unsigned char bss_009258EC[] __asm__("bss_009258EC");
extern unsigned char bss_009258F4[] __asm__("bss_009258F4");
extern unsigned char bss_0092590C[] __asm__("bss_0092590C");
extern unsigned char bss_00925914[] __asm__("bss_00925914");
extern unsigned char bss_00925928[] __asm__("bss_00925928");
extern unsigned char bss_0092595C[] __asm__("bss_0092595C");
extern unsigned char bss_00925968[] __asm__("bss_00925968");
extern unsigned char bss_00925970[] __asm__("bss_00925970");
extern unsigned char bss_00925980[] __asm__("bss_00925980");
extern unsigned char bss_00925990[] __asm__("bss_00925990");
extern unsigned char bss_009259A4[] __asm__("bss_009259A4");
extern unsigned char bss_009259BC[] __asm__("bss_009259BC");
extern unsigned char bss_00925AE8[] __asm__("bss_00925AE8");
extern unsigned char bss_00925B08[] __asm__("bss_00925B08");
extern unsigned char bss_00925B14[] __asm__("bss_00925B14");
extern unsigned char bss_00925B1C[] __asm__("bss_00925B1C");
extern unsigned char bss_00925B30[] __asm__("bss_00925B30");
extern unsigned char bss_00925E70[] __asm__("bss_00925E70");
extern unsigned char bss_00926060[] __asm__("bss_00926060");
extern unsigned char bss_00926064[] __asm__("bss_00926064");
extern unsigned char bss_00926068[] __asm__("bss_00926068");
extern unsigned char bss_00926080[] __asm__("bss_00926080");
extern unsigned char bss_00926084[] __asm__("bss_00926084");
extern unsigned char bss_00926088[] __asm__("bss_00926088");
extern unsigned char bss_0092608C[] __asm__("bss_0092608C");
extern unsigned char bss_00926090[] __asm__("bss_00926090");
extern unsigned char bss_00926094[] __asm__("bss_00926094");
extern unsigned char bss_00926098[] __asm__("bss_00926098");
extern unsigned char bss_009260C0[] __asm__("bss_009260C0");
extern unsigned char bss_00926110[] __asm__("bss_00926110");
extern unsigned char bss_00926125[] __asm__("bss_00926125");
extern unsigned char bss_00926126[] __asm__("bss_00926126");
extern unsigned char bss_00926127[] __asm__("bss_00926127");
extern unsigned char bss_00926129[] __asm__("bss_00926129");
extern unsigned char bss_00926134[] __asm__("bss_00926134");
extern unsigned char bss_00926140[] __asm__("bss_00926140");
extern unsigned char bss_00926144[] __asm__("bss_00926144");
extern unsigned char bss_00926188[] __asm__("bss_00926188");
extern unsigned char bss_0092618C[] __asm__("bss_0092618C");
extern unsigned char bss_0092619C[] __asm__("bss_0092619C");
extern unsigned char bss_009261B0[] __asm__("bss_009261B0");
extern unsigned char bss_009261B8[] __asm__("bss_009261B8");
extern unsigned char bss_0092C4E4[] __asm__("bss_0092C4E4");
extern unsigned char bss_0092C4F0[] __asm__("bss_0092C4F0");
extern unsigned char bss_0092C504[] __asm__("bss_0092C504");
extern unsigned char bss_0092C52C[] __asm__("bss_0092C52C");
extern unsigned char bss_0092C560[] __asm__("bss_0092C560");
extern unsigned char bss_0092C564[] __asm__("bss_0092C564");
extern unsigned char bss_0092C578[] __asm__("bss_0092C578");
extern unsigned char bss_0092C588[] __asm__("bss_0092C588");
extern unsigned char bss_0092C598[] __asm__("bss_0092C598");
extern unsigned char bss_0092C5A0[] __asm__("bss_0092C5A0");
extern unsigned char bss_0092C5B8[] __asm__("bss_0092C5B8");
extern unsigned char bss_0092C5C8[] __asm__("bss_0092C5C8");
extern unsigned char bss_0092C5D0[] __asm__("bss_0092C5D0");
extern unsigned char bss_0092C5D8[] __asm__("bss_0092C5D8");
extern unsigned char bss_0092C5DC[] __asm__("bss_0092C5DC");
extern unsigned char bss_0092C5E0[] __asm__("bss_0092C5E0");
extern unsigned char bss_0092C5E8[] __asm__("bss_0092C5E8");
extern unsigned char bss_0092C5EC[] __asm__("bss_0092C5EC");
extern unsigned char bss_0092C5F0[] __asm__("bss_0092C5F0");
extern unsigned char bss_0092C610[] __asm__("bss_0092C610");
extern unsigned char bss_0092C614[] __asm__("bss_0092C614");
extern unsigned char bss_0092C650[] __asm__("bss_0092C650");
extern unsigned char bss_0092C654[] __asm__("bss_0092C654");
extern unsigned char bss_0092C658[] __asm__("bss_0092C658");
extern unsigned char bss_0092C660[] __asm__("bss_0092C660");
extern unsigned char bss_0092C668[] __asm__("bss_0092C668");
extern unsigned char bss_0092C66C[] __asm__("bss_0092C66C");
extern unsigned char bss_0092C674[] __asm__("bss_0092C674");
extern unsigned char bss_0092C678[] __asm__("bss_0092C678");
extern unsigned char bss_0092C67C[] __asm__("bss_0092C67C");
extern unsigned char bss_0092C8F8[] __asm__("bss_0092C8F8");
extern unsigned char bss_0092D0D8[] __asm__("bss_0092D0D8");
extern unsigned char bss_0092D938[] __asm__("bss_0092D938");
extern unsigned char bss_0092FD28[] __asm__("bss_0092FD28");
extern unsigned char bss_0092FD58[] __asm__("bss_0092FD58");
extern unsigned char bss_0092FD88[] __asm__("bss_0092FD88");
extern unsigned char bss_0092FDA0[] __asm__("bss_0092FDA0");
extern unsigned char bss_0092FEB0[] __asm__("bss_0092FEB0");
extern unsigned char bss_009303C0[] __asm__("bss_009303C0");
extern unsigned char bss_00930510[] __asm__("bss_00930510");
extern unsigned char bss_00934CE0[] __asm__("bss_00934CE0");
extern unsigned char bss_00934D90[] __asm__("bss_00934D90");
extern unsigned char bss_009357B8[] __asm__("bss_009357B8");
extern unsigned char bss_009377C8[] __asm__("bss_009377C8");
extern unsigned char bss_009377D0[] __asm__("bss_009377D0");
extern unsigned char bss_00937800[] __asm__("bss_00937800");
extern unsigned char bss_00938364[] __asm__("bss_00938364");
extern unsigned char bss_00938670[] __asm__("bss_00938670");
extern unsigned char bss_009386AC[] __asm__("bss_009386AC");
extern unsigned char bss_009386C0[] __asm__("bss_009386C0");
extern unsigned char bss_0093B2C8[] __asm__("bss_0093B2C8");
extern unsigned char bss_0093CC5C[] __asm__("bss_0093CC5C");
extern unsigned char bss_0093D908[] __asm__("bss_0093D908");
extern unsigned char bss_0093DBEC[] __asm__("bss_0093DBEC");
extern unsigned char bss_0093DC08[] __asm__("bss_0093DC08");
extern unsigned char bss_0093DC09[] __asm__("bss_0093DC09");
extern unsigned char bss_0093DC0A[] __asm__("bss_0093DC0A");
extern unsigned char bss_0093DC0B[] __asm__("bss_0093DC0B");
extern unsigned char bss_00982900[] __asm__("bss_00982900");
extern unsigned char bss_00982910[] __asm__("bss_00982910");
extern unsigned char bss_00982918[] __asm__("bss_00982918");
extern unsigned char bss_009829FC[] __asm__("bss_009829FC");
extern unsigned char bss_00982A24[] __asm__("bss_00982A24");
extern unsigned char bss_00982A28[] __asm__("bss_00982A28");
extern unsigned char bss_00982A2C[] __asm__("bss_00982A2C");
extern unsigned char bss_00982AC4[] __asm__("bss_00982AC4");
extern unsigned char bss_00982ACC[] __asm__("bss_00982ACC");
extern unsigned char bss_00982AD0[] __asm__("bss_00982AD0");
extern unsigned char bss_00982AF0[] __asm__("bss_00982AF0");
extern unsigned char bss_00982B3C[] __asm__("bss_00982B3C");
extern unsigned char bss_00982B78[] __asm__("bss_00982B78");
extern unsigned char bss_00982B9C[] __asm__("bss_00982B9C");
extern unsigned char bss_00982BA0[] __asm__("bss_00982BA0");
extern unsigned char bss_00982BD8[] __asm__("bss_00982BD8");
extern unsigned char bss_00982BDC[] __asm__("bss_00982BDC");
extern unsigned char bss_00982BE4[] __asm__("bss_00982BE4");
extern unsigned char bss_00982BE8[] __asm__("bss_00982BE8");
extern unsigned char bss_00982BEC[] __asm__("bss_00982BEC");
extern unsigned char bss_00982BF0[] __asm__("bss_00982BF0");
extern unsigned char bss_00982BF4[] __asm__("bss_00982BF4");
extern unsigned char bss_00982BF8[] __asm__("bss_00982BF8");
extern unsigned char bss_00982C00[] __asm__("bss_00982C00");
extern unsigned char bss_00982C08[] __asm__("bss_00982C08");
extern unsigned char bss_00982C14[] __asm__("bss_00982C14");
extern unsigned char bss_00982C40[] __asm__("bss_00982C40");
extern unsigned char bss_00982C74[] __asm__("bss_00982C74");
extern unsigned char bss_00982C78[] __asm__("bss_00982C78");
extern unsigned char bss_00982C80[] __asm__("bss_00982C80");
extern unsigned char bss_00982D10[] __asm__("bss_00982D10");
extern unsigned char bss_00982D14[] __asm__("bss_00982D14");
extern unsigned char bss_00982D18[] __asm__("bss_00982D18");
extern unsigned char bss_00982D24[] __asm__("bss_00982D24");
extern unsigned char bss_00982D28[] __asm__("bss_00982D28");
extern unsigned char bss_009877CC[] __asm__("bss_009877CC");
extern unsigned char bss_00987AF0[] __asm__("bss_00987AF0");
extern unsigned char bss_00987FC0[] __asm__("bss_00987FC0");
extern unsigned char bss_00988574[] __asm__("bss_00988574");
extern unsigned char bss_009885C8[] __asm__("bss_009885C8");
extern unsigned char bss_009885D0[] __asm__("bss_009885D0");
extern unsigned char bss_009885D8[] __asm__("bss_009885D8");
extern unsigned char bss_009885E0[] __asm__("bss_009885E0");
extern unsigned char bss_00988E04[] __asm__("bss_00988E04");
extern unsigned char bss_00988E18[] __asm__("bss_00988E18");
extern unsigned char bss_00988E80[] __asm__("bss_00988E80");
extern unsigned char bss_00988EC4[] __asm__("bss_00988EC4");
extern unsigned char bss_00988ECC[] __asm__("bss_00988ECC");
extern unsigned char bss_00988F20[] __asm__("bss_00988F20");
extern unsigned char bss_00989270[] __asm__("bss_00989270");
extern unsigned char bss_00992230[] __asm__("pursuitSpeechModuleSlot");
extern unsigned char bss_00992234[] __asm__("bss_00992234");
extern unsigned char bss_00992244[] __asm__("bss_00992244");
extern unsigned char bss_0099225C[] __asm__("bss_0099225C");
extern unsigned char bss_009922C8[] __asm__("bss_009922C8");
extern unsigned char bss_00992718[] __asm__("bss_00992718");
extern unsigned char bss_00993390[] __asm__("bss_00993390");
extern unsigned char bss_009933A8[] __asm__("bss_009933A8");
extern unsigned char bss_009933BC[] __asm__("bss_009933BC");
extern unsigned char bss_009933D0[] __asm__("bss_009933D0");
extern unsigned char bss_009933E0[] __asm__("bss_009933E0");
extern unsigned char bss_009933F0[] __asm__("bss_009933F0");
extern unsigned char bss_00993CC8[] __asm__("bss_00993CC8");
extern unsigned char bss_009A39F4[] __asm__("bss_009A39F4");
extern unsigned char bss_009A3A20[] __asm__("bss_009A3A20");
extern unsigned char bss_009A3A48[] __asm__("bss_009A3A48");
extern unsigned char bss_009A3A64[] __asm__("bss_009A3A64");
extern unsigned char bss_009A3A70[] __asm__("bss_009A3A70");
extern unsigned char bss_009A3B40[] __asm__("bss_009A3B40");
extern unsigned char bss_009A3B44[] __asm__("bss_009A3B44");
extern unsigned char bss_009A3B48[] __asm__("bss_009A3B48");
extern unsigned char bss_009AB258[] __asm__("bss_009AB258");
extern unsigned char bss_009AB25A[] __asm__("bss_009AB25A");
extern unsigned char bss_009AB470[] __asm__("bss_009AB470");
extern unsigned char bss_009AB472[] __asm__("bss_009AB472");
extern unsigned char bss_009AE8B0[] __asm__("bss_009AE8B0");
extern unsigned char bss_009B0858[] __asm__("bss_009B0858");
extern unsigned char bss_009B0894[] __asm__("bss_009B0894");
extern unsigned char bss_009B08A8[] __asm__("bss_009B08A8");
extern unsigned char bss_009B08B8[] __asm__("bss_009B08B8");
extern unsigned char bss_009B08E8[] __asm__("bss_009B08E8");
extern unsigned char bss_009B08EC[] __asm__("bss_009B08EC");
extern unsigned char bss_009B08F0[] __asm__("bss_009B08F0");
extern unsigned char bss_009B08F4[] __asm__("bss_009B08F4");
extern unsigned char bss_009B0904[] __asm__("bss_009B0904");
extern unsigned char bss_009B091C[] __asm__("bss_009B091C");
extern unsigned char bss_009B0950[] __asm__("bss_009B0950");
extern unsigned char bss_009B0978[] __asm__("bss_009B0978");
extern unsigned char bss_009B097C[] __asm__("bss_009B097C");
extern unsigned char bss_009B0980[] __asm__("bss_009B0980");
extern unsigned char bss_009B0984[] __asm__("bss_009B0984");
extern unsigned char bss_009B09A0[] __asm__("bss_009B09A0");
extern unsigned char bss_009B09B0[] __asm__("bss_009B09B0");
extern unsigned char bss_009B09BC[] __asm__("bss_009B09BC");
extern unsigned char bss_009B09C4[] __asm__("bss_009B09C4");
extern unsigned char bss_009B09C8[] __asm__("bss_009B09C8");
extern unsigned char bss_009B09D4[] __asm__("bss_009B09D4");
extern unsigned char bss_009B09D8[] __asm__("bss_009B09D8");
extern unsigned char bss_009B09E0[] __asm__("bss_009B09E0");
extern unsigned char bss_009B09EC[] __asm__("bss_009B09EC");
extern unsigned char bss_009B09F0[] __asm__("bss_009B09F0");
extern unsigned char bss_009B09F4[] __asm__("bss_009B09F4");
extern unsigned char bss_009B09FC[] __asm__("bss_009B09FC");
extern unsigned char bss_009B0A2C[] __asm__("bss_009B0A2C");
extern unsigned char bss_009B0A74[] __asm__("bss_009B0A74");
extern unsigned char bss_009B0A78[] __asm__("bss_009B0A78");
extern unsigned char bss_009B0A7C[] __asm__("bss_009B0A7C");
extern unsigned char bss_009B0BC0[] __asm__("bss_009B0BC0");
extern unsigned char bss_009B0C60[] __asm__("bss_009B0C60");
extern unsigned char bss_009B0C64[] __asm__("bss_009B0C64");
extern unsigned char bss_009B0C68[] __asm__("bss_009B0C68");
extern unsigned char bss_009B0C70[] __asm__("bss_009B0C70");
extern unsigned char bss_009B0C74[] __asm__("bss_009B0C74");
extern unsigned char bss_009B0C78[] __asm__("bss_009B0C78");
extern unsigned char bss_009B0F90[] __asm__("bss_009B0F90");
extern unsigned char bss_009B0FA0[] __asm__("bss_009B0FA0");
extern unsigned char bss_009B26A8[] __asm__("bss_009B26A8");
extern unsigned char bss_009B27EC[] __asm__("bss_009B27EC");
extern unsigned char bss_009B2BF4[] __asm__("bss_009B2BF4");
extern unsigned char bss_009B2C00[] __asm__("bss_009B2C00");
extern unsigned char bss_009B3540[] __asm__("bss_009B3540");
extern unsigned char bss_009B3674[] __asm__("bss_009B3674");
extern unsigned char bss_009B3830[] __asm__("bss_009B3830");
extern unsigned char bss_009B3904[] __asm__("bss_009B3904");
extern unsigned char bss_009B3918[] __asm__("bss_009B3918");
extern unsigned char bss_009B3A14[] __asm__("bss_009B3A14");
extern unsigned char bss_009B40D8[] __asm__("bss_009B40D8");
extern unsigned char bss_009B40F8[] __asm__("bss_009B40F8");
extern unsigned char bss_009B416C[] __asm__("bss_009B416C");
extern unsigned char bss_009B4174[] __asm__("bss_009B4174");
extern unsigned char bss_009B41C8[] __asm__("bss_009B41C8");
extern unsigned char bss_009B41C9[] __asm__("bss_009B41C9");
extern unsigned char bss_009B41EC[] __asm__("bss_009B41EC");
extern unsigned char bss_009B4220[] __asm__("bss_009B4220");
extern unsigned char bss_009B4224[] __asm__("bss_009B4224");
extern unsigned char bss_009B4230[] __asm__("bss_009B4230");
extern unsigned char bss_009B441C[] __asm__("bss_009B441C");
extern unsigned char bss_009B4438[] __asm__("bss_009B4438");
extern unsigned char bss_009B4584[] __asm__("bss_009B4584");
extern unsigned char bss_009B9E64[] __asm__("bss_009B9E64");
extern unsigned char bss_009B9E7C[] __asm__("bss_009B9E7C");
extern unsigned char bss_009B9EC0[] __asm__("bss_009B9EC0");
extern unsigned char bss_009BDD58[] __asm__("bss_009BDD58");
extern unsigned char bss_009C1B54[] __asm__("bss_009C1B54");
extern unsigned char bss_009C21F4[] __asm__("bss_009C21F4");
extern unsigned char bss_009C2980[] __asm__("bss_009C2980");
}  // namespace raw

// The original's address of each label: the label is the address.
namespace at {
inline constexpr unsigned rdata_00890634 = 0x00890634u;
inline constexpr unsigned rdata_00890958 = 0x00890958u;
inline constexpr unsigned rdata_0089095C = 0x0089095Cu;
inline constexpr unsigned rdata_00890960 = 0x00890960u;
inline constexpr unsigned rdata_00890964 = 0x00890964u;
inline constexpr unsigned rdata_00890968 = 0x00890968u;
inline constexpr unsigned rdata_0089096C = 0x0089096Cu;
inline constexpr unsigned rdata_00890974 = 0x00890974u;
inline constexpr unsigned rdata_00890978 = 0x00890978u;
inline constexpr unsigned rdata_00890980 = 0x00890980u;
inline constexpr unsigned rdata_00890984 = 0x00890984u;
inline constexpr unsigned rdata_00890BF0 = 0x00890BF0u;
inline constexpr unsigned rdata_00890BF8 = 0x00890BF8u;
inline constexpr unsigned rdata_00890CD4 = 0x00890CD4u;
inline constexpr unsigned rdata_00890D20 = 0x00890D20u;
inline constexpr unsigned rdata_00890D34 = 0x00890D34u;
inline constexpr unsigned rdata_00890D3C = 0x00890D3Cu;
inline constexpr unsigned rdata_00890D44 = 0x00890D44u;
inline constexpr unsigned rdata_00890D60 = 0x00890D60u;
inline constexpr unsigned rdata_00890DA4 = 0x00890DA4u;
inline constexpr unsigned rdata_00890DA8 = 0x00890DA8u;
inline constexpr unsigned rdata_00890DAC = 0x00890DACu;
inline constexpr unsigned rdata_00890DB8 = 0x00890DB8u;
inline constexpr unsigned rdata_00890DBC = 0x00890DBCu;
inline constexpr unsigned rdata_00890DC0 = 0x00890DC0u;
inline constexpr unsigned rdata_00890DC4 = 0x00890DC4u;
inline constexpr unsigned rdata_00890DCC = 0x00890DCCu;
inline constexpr unsigned rdata_00890DD0 = 0x00890DD0u;
inline constexpr unsigned rdata_00890DD8 = 0x00890DD8u;
inline constexpr unsigned rdata_00890DE4 = 0x00890DE4u;
inline constexpr unsigned rdata_00890DFC = 0x00890DFCu;
inline constexpr unsigned rdata_00890E04 = 0x00890E04u;
inline constexpr unsigned rdata_00890E58 = 0x00890E58u;
inline constexpr unsigned rdata_00890E94 = 0x00890E94u;
inline constexpr unsigned rdata_00890E98 = 0x00890E98u;
inline constexpr unsigned rdata_00890EA8 = 0x00890EA8u;
inline constexpr unsigned rdata_00890EAC = 0x00890EACu;
inline constexpr unsigned rdata_00890EC8 = 0x00890EC8u;
inline constexpr unsigned rdata_00890F14 = 0x00890F14u;
inline constexpr unsigned rdata_00890F18 = 0x00890F18u;
inline constexpr unsigned rdata_00890FC0 = 0x00890FC0u;
inline constexpr unsigned rdata_00890FC8 = 0x00890FC8u;
inline constexpr unsigned rdata_00891034 = 0x00891034u;
inline constexpr unsigned rdata_00891040 = 0x00891040u;
inline constexpr unsigned rdata_00891044 = 0x00891044u;
inline constexpr unsigned rdata_00891048 = 0x00891048u;
inline constexpr unsigned rdata_0089104C = 0x0089104Cu;
inline constexpr unsigned rdata_00891050 = 0x00891050u;
inline constexpr unsigned rdata_00891054 = 0x00891054u;
inline constexpr unsigned rdata_00891058 = 0x00891058u;
inline constexpr unsigned rdata_0089105C = 0x0089105Cu;
inline constexpr unsigned rdata_00891060 = 0x00891060u;
inline constexpr unsigned rdata_00891064 = 0x00891064u;
inline constexpr unsigned rdata_00891068 = 0x00891068u;
inline constexpr unsigned rdata_00891078 = 0x00891078u;
inline constexpr unsigned rdata_0089107C = 0x0089107Cu;
inline constexpr unsigned rdata_008910BC = 0x008910BCu;
inline constexpr unsigned rdata_008910C4 = 0x008910C4u;
inline constexpr unsigned rdata_008910CC = 0x008910CCu;
inline constexpr unsigned rdata_008910D0 = 0x008910D0u;
inline constexpr unsigned rdata_008910DC = 0x008910DCu;
inline constexpr unsigned rdata_008910E8 = 0x008910E8u;
inline constexpr unsigned rdata_008910EC = 0x008910ECu;
inline constexpr unsigned rdata_008910F0 = 0x008910F0u;
inline constexpr unsigned rdata_008910F8 = 0x008910F8u;
inline constexpr unsigned rdata_00891108 = 0x00891108u;
inline constexpr unsigned rdata_00891120 = 0x00891120u;
inline constexpr unsigned rdata_00891184 = 0x00891184u;
inline constexpr unsigned rdata_0089119C = 0x0089119Cu;
inline constexpr unsigned rdata_008911A0 = 0x008911A0u;
inline constexpr unsigned rdata_008911A8 = 0x008911A8u;
inline constexpr unsigned rdata_0089120C = 0x0089120Cu;
inline constexpr unsigned rdata_00891214 = 0x00891214u;
inline constexpr unsigned rdata_00891230 = 0x00891230u;
inline constexpr unsigned rdata_00891238 = 0x00891238u;
inline constexpr unsigned rdata_00891240 = 0x00891240u;
inline constexpr unsigned rdata_0089124C = 0x0089124Cu;
inline constexpr unsigned rdata_008912E4 = 0x008912E4u;
inline constexpr unsigned rdata_0089157C = 0x0089157Cu;
inline constexpr unsigned rdata_008915D0 = 0x008915D0u;
inline constexpr unsigned rdata_008915DC = 0x008915DCu;
inline constexpr unsigned rdata_008915E4 = 0x008915E4u;
inline constexpr unsigned rdata_00891608 = 0x00891608u;
inline constexpr unsigned rdata_00891654 = 0x00891654u;
inline constexpr unsigned rdata_00891660 = 0x00891660u;
inline constexpr unsigned rdata_0089169C = 0x0089169Cu;
inline constexpr unsigned rdata_008916D8 = 0x008916D8u;
inline constexpr unsigned rdata_00891820 = 0x00891820u;
inline constexpr unsigned rdata_008918B0 = 0x008918B0u;
inline constexpr unsigned rdata_008918C0 = 0x008918C0u;
inline constexpr unsigned rdata_008918D8 = 0x008918D8u;
inline constexpr unsigned rdata_00891F18 = 0x00891F18u;
inline constexpr unsigned rdata_00892228 = 0x00892228u;
inline constexpr unsigned rdata_0089223C = 0x0089223Cu;
inline constexpr unsigned rdata_00892B64 = 0x00892B64u;
inline constexpr unsigned rdata_00892B68 = 0x00892B68u;
inline constexpr unsigned rdata_00892B7C = 0x00892B7Cu;
inline constexpr unsigned rdata_00892B90 = 0x00892B90u;
inline constexpr unsigned rdata_00892B98 = 0x00892B98u;
inline constexpr unsigned rdata_00892BB8 = 0x00892BB8u;
inline constexpr unsigned rdata_00892E94 = 0x00892E94u;
inline constexpr unsigned rdata_00892EF0 = 0x00892EF0u;
inline constexpr unsigned rdata_00892FA4 = 0x00892FA4u;
inline constexpr unsigned rdata_00892FA8 = 0x00892FA8u;
inline constexpr unsigned rdata_00892FAC = 0x00892FACu;
inline constexpr unsigned rdata_00892FC4 = 0x00892FC4u;
inline constexpr unsigned rdata_00892FE8 = 0x00892FE8u;
inline constexpr unsigned rdata_008933D4 = 0x008933D4u;
inline constexpr unsigned rdata_008933DC = 0x008933DCu;
inline constexpr unsigned rdata_008934E0 = 0x008934E0u;
inline constexpr unsigned rdata_008934E4 = 0x008934E4u;
inline constexpr unsigned rdata_00893544 = 0x00893544u;
inline constexpr unsigned rdata_008936E8 = 0x008936E8u;
inline constexpr unsigned rdata_00893710 = 0x00893710u;
inline constexpr unsigned rdata_00893718 = 0x00893718u;
inline constexpr unsigned rdata_00893724 = 0x00893724u;
inline constexpr unsigned rdata_0089372C = 0x0089372Cu;
inline constexpr unsigned rdata_00893734 = 0x00893734u;
inline constexpr unsigned rdata_0089373C = 0x0089373Cu;
inline constexpr unsigned rdata_00893750 = 0x00893750u;
inline constexpr unsigned rdata_00893764 = 0x00893764u;
inline constexpr unsigned rdata_00893778 = 0x00893778u;
inline constexpr unsigned rdata_008938E0 = 0x008938E0u;
inline constexpr unsigned rdata_00893980 = 0x00893980u;
inline constexpr unsigned rdata_0089398C = 0x0089398Cu;
inline constexpr unsigned rdata_00893998 = 0x00893998u;
inline constexpr unsigned rdata_008939A4 = 0x008939A4u;
inline constexpr unsigned rdata_008939B0 = 0x008939B0u;
inline constexpr unsigned rdata_008939BC = 0x008939BCu;
inline constexpr unsigned rdata_008939C8 = 0x008939C8u;
inline constexpr unsigned rdata_008939D4 = 0x008939D4u;
inline constexpr unsigned rdata_008939E0 = 0x008939E0u;
inline constexpr unsigned rdata_008939EC = 0x008939ECu;
inline constexpr unsigned rdata_008939F8 = 0x008939F8u;
inline constexpr unsigned rdata_00893A04 = 0x00893A04u;
inline constexpr unsigned rdata_00893A10 = 0x00893A10u;
inline constexpr unsigned rdata_00893A1C = 0x00893A1Cu;
inline constexpr unsigned rdata_00893A28 = 0x00893A28u;
inline constexpr unsigned rdata_00893A34 = 0x00893A34u;
inline constexpr unsigned rdata_00893A40 = 0x00893A40u;
inline constexpr unsigned rdata_00893A4C = 0x00893A4Cu;
inline constexpr unsigned rdata_00893A58 = 0x00893A58u;
inline constexpr unsigned rdata_00893A64 = 0x00893A64u;
inline constexpr unsigned rdata_00893A70 = 0x00893A70u;
inline constexpr unsigned rdata_00893A7C = 0x00893A7Cu;
inline constexpr unsigned rdata_00893A88 = 0x00893A88u;
inline constexpr unsigned rdata_00893A94 = 0x00893A94u;
inline constexpr unsigned rdata_00893AA0 = 0x00893AA0u;
inline constexpr unsigned rdata_00893AAC = 0x00893AACu;
inline constexpr unsigned rdata_00893AB8 = 0x00893AB8u;
inline constexpr unsigned rdata_00893AD0 = 0x00893AD0u;
inline constexpr unsigned rdata_00893B40 = 0x00893B40u;
inline constexpr unsigned rdata_00893C2C = 0x00893C2Cu;
inline constexpr unsigned rdata_00893CCC = 0x00893CCCu;
inline constexpr unsigned rdata_008941C8 = 0x008941C8u;
inline constexpr unsigned rdata_008941F0 = 0x008941F0u;
inline constexpr unsigned rdata_008941F4 = 0x008941F4u;
inline constexpr unsigned rdata_008941F8 = 0x008941F8u;
inline constexpr unsigned rdata_00894200 = 0x00894200u;
inline constexpr unsigned rdata_00894210 = 0x00894210u;
inline constexpr unsigned rdata_00894228 = 0x00894228u;
inline constexpr unsigned rdata_00894264 = 0x00894264u;
inline constexpr unsigned rdata_008942E0 = 0x008942E0u;
inline constexpr unsigned rdata_008942E8 = 0x008942E8u;
inline constexpr unsigned rdata_00894304 = 0x00894304u;
inline constexpr unsigned rdata_00894594 = 0x00894594u;
inline constexpr unsigned rdata_0089481C = 0x0089481Cu;
inline constexpr unsigned rdata_00894820 = 0x00894820u;
inline constexpr unsigned rdata_008948DF = 0x008948DFu;
inline constexpr unsigned rdata_00894940 = 0x00894940u;
inline constexpr unsigned rdata_00894958 = 0x00894958u;
inline constexpr unsigned rdata_00894968 = 0x00894968u;
inline constexpr unsigned rdata_00894AE4 = 0x00894AE4u;
inline constexpr unsigned rdata_00894B18 = 0x00894B18u;
inline constexpr unsigned rdata_00894B20 = 0x00894B20u;
inline constexpr unsigned rdata_00894B38 = 0x00894B38u;
inline constexpr unsigned rdata_00894B58 = 0x00894B58u;
inline constexpr unsigned rdata_00894B64 = 0x00894B64u;
inline constexpr unsigned rdata_00894B68 = 0x00894B68u;
inline constexpr unsigned rdata_00894B74 = 0x00894B74u;
inline constexpr unsigned rdata_00894C1C = 0x00894C1Cu;
inline constexpr unsigned rdata_00894C30 = 0x00894C30u;
inline constexpr unsigned rdata_00894C34 = 0x00894C34u;
inline constexpr unsigned rdata_00894C84 = 0x00894C84u;
inline constexpr unsigned rdata_00894CBC = 0x00894CBCu;
inline constexpr unsigned rdata_00894D58 = 0x00894D58u;
inline constexpr unsigned rdata_00894E00 = 0x00894E00u;
inline constexpr unsigned rdata_00894ED8 = 0x00894ED8u;
inline constexpr unsigned rdata_00894FE8 = 0x00894FE8u;
inline constexpr unsigned rdata_00895018 = 0x00895018u;
inline constexpr unsigned rdata_00895074 = 0x00895074u;
inline constexpr unsigned rdata_00895084 = 0x00895084u;
inline constexpr unsigned rdata_008950CC = 0x008950CCu;
inline constexpr unsigned rdata_00895120 = 0x00895120u;
inline constexpr unsigned rdata_00895204 = 0x00895204u;
inline constexpr unsigned rdata_00895228 = 0x00895228u;
inline constexpr unsigned rdata_0089528C = 0x0089528Cu;
inline constexpr unsigned rdata_00895298 = 0x00895298u;
inline constexpr unsigned rdata_008952E0 = 0x008952E0u;
inline constexpr unsigned rdata_00895310 = 0x00895310u;
inline constexpr unsigned rdata_008953C4 = 0x008953C4u;
inline constexpr unsigned rdata_008953EC = 0x008953ECu;
inline constexpr unsigned rdata_008953F4 = 0x008953F4u;
inline constexpr unsigned rdata_00895400 = 0x00895400u;
inline constexpr unsigned rdata_008954F4 = 0x008954F4u;
inline constexpr unsigned rdata_008954F8 = 0x008954F8u;
inline constexpr unsigned rdata_00895500 = 0x00895500u;
inline constexpr unsigned rdata_0089551C = 0x0089551Cu;
inline constexpr unsigned rdata_00895528 = 0x00895528u;
inline constexpr unsigned rdata_008957BC = 0x008957BCu;
inline constexpr unsigned rdata_008957C0 = 0x008957C0u;
inline constexpr unsigned rdata_008957C8 = 0x008957C8u;
inline constexpr unsigned rdata_00895818 = 0x00895818u;
inline constexpr unsigned rdata_00895908 = 0x00895908u;
inline constexpr unsigned rdata_008959E4 = 0x008959E4u;
inline constexpr unsigned rdata_00895B14 = 0x00895B14u;
inline constexpr unsigned rdata_00895B20 = 0x00895B20u;
inline constexpr unsigned rdata_00895C00 = 0x00895C00u;
inline constexpr unsigned rdata_00895C40 = 0x00895C40u;
inline constexpr unsigned rdata_00895C98 = 0x00895C98u;
inline constexpr unsigned rdata_008967E0 = 0x008967E0u;
inline constexpr unsigned rdata_008967E4 = 0x008967E4u;
inline constexpr unsigned rdata_008969B0 = 0x008969B0u;
inline constexpr unsigned rdata_008969BC = 0x008969BCu;
inline constexpr unsigned rdata_00896AB4 = 0x00896AB4u;
inline constexpr unsigned rdata_00896AB8 = 0x00896AB8u;
inline constexpr unsigned rdata_00896ABC = 0x00896ABCu;
inline constexpr unsigned rdata_00896AD4 = 0x00896AD4u;
inline constexpr unsigned rdata_00896B58 = 0x00896B58u;
inline constexpr unsigned rdata_00896CB8 = 0x00896CB8u;
inline constexpr unsigned rdata_00896D28 = 0x00896D28u;
inline constexpr unsigned rdata_00896E78 = 0x00896E78u;
inline constexpr unsigned rdata_008970BC = 0x008970BCu;
inline constexpr unsigned rdata_008970C0 = 0x008970C0u;
inline constexpr unsigned rdata_008970CC = 0x008970CCu;
inline constexpr unsigned rdata_008970EC = 0x008970ECu;
inline constexpr unsigned rdata_008970F0 = 0x008970F0u;
inline constexpr unsigned rdata_00897188 = 0x00897188u;
inline constexpr unsigned rdata_008971A8 = 0x008971A8u;
inline constexpr unsigned rdata_008971C0 = 0x008971C0u;
inline constexpr unsigned rdata_008971D4 = 0x008971D4u;
inline constexpr unsigned rdata_008971E8 = 0x008971E8u;
inline constexpr unsigned rdata_00897200 = 0x00897200u;
inline constexpr unsigned rdata_00897210 = 0x00897210u;
inline constexpr unsigned rdata_00897228 = 0x00897228u;
inline constexpr unsigned rdata_00897284 = 0x00897284u;
inline constexpr unsigned rdata_00897318 = 0x00897318u;
inline constexpr unsigned rdata_0089732C = 0x0089732Cu;
inline constexpr unsigned rdata_00897354 = 0x00897354u;
inline constexpr unsigned rdata_0089736C = 0x0089736Cu;
inline constexpr unsigned rdata_00897380 = 0x00897380u;
inline constexpr unsigned rdata_00897394 = 0x00897394u;
inline constexpr unsigned rdata_008973B4 = 0x008973B4u;
inline constexpr unsigned rdata_008973E0 = 0x008973E0u;
inline constexpr unsigned rdata_008973F4 = 0x008973F4u;
inline constexpr unsigned rdata_00897404 = 0x00897404u;
inline constexpr unsigned rdata_00897414 = 0x00897414u;
inline constexpr unsigned rdata_00897420 = 0x00897420u;
inline constexpr unsigned rdata_00897450 = 0x00897450u;
inline constexpr unsigned rdata_00897464 = 0x00897464u;
inline constexpr unsigned rdata_00897674 = 0x00897674u;
inline constexpr unsigned rdata_00897764 = 0x00897764u;
inline constexpr unsigned rdata_00897A04 = 0x00897A04u;
inline constexpr unsigned rdata_00897D78 = 0x00897D78u;
inline constexpr unsigned rdata_00897DD0 = 0x00897DD0u;
inline constexpr unsigned rdata_00897E08 = 0x00897E08u;
inline constexpr unsigned rdata_00898760 = 0x00898760u;
inline constexpr unsigned rdata_008987A8 = 0x008987A8u;
inline constexpr unsigned rdata_00898858 = 0x00898858u;
inline constexpr unsigned rdata_00898864 = 0x00898864u;
inline constexpr unsigned rdata_00898A54 = 0x00898A54u;
inline constexpr unsigned rdata_00898A64 = 0x00898A64u;
inline constexpr unsigned rdata_00898A7C = 0x00898A7Cu;
inline constexpr unsigned rdata_00898DB0 = 0x00898DB0u;
inline constexpr unsigned rdata_00898DC8 = 0x00898DC8u;
inline constexpr unsigned rdata_00899068 = 0x00899068u;
inline constexpr unsigned rdata_0089906C = 0x0089906Cu;
inline constexpr unsigned rdata_00899100 = 0x00899100u;
inline constexpr unsigned rdata_00899124 = 0x00899124u;
inline constexpr unsigned rdata_00899200 = 0x00899200u;
inline constexpr unsigned rdata_00899500 = 0x00899500u;
inline constexpr unsigned rdata_00899654 = 0x00899654u;
inline constexpr unsigned rdata_00899664 = 0x00899664u;
inline constexpr unsigned rdata_00899B60 = 0x00899B60u;
inline constexpr unsigned rdata_00899B70 = 0x00899B70u;
inline constexpr unsigned rdata_00899C94 = 0x00899C94u;
inline constexpr unsigned rdata_00899CA8 = 0x00899CA8u;
inline constexpr unsigned rdata_00899D24 = 0x00899D24u;
inline constexpr unsigned rdata_00899D40 = 0x00899D40u;
inline constexpr unsigned rdata_00899D6C = 0x00899D6Cu;
inline constexpr unsigned rdata_00899DD0 = 0x00899DD0u;
inline constexpr unsigned rdata_00899DD4 = 0x00899DD4u;
inline constexpr unsigned rdata_00899DD8 = 0x00899DD8u;
inline constexpr unsigned rdata_00899DDC = 0x00899DDCu;
inline constexpr unsigned rdata_00899E10 = 0x00899E10u;
inline constexpr unsigned rdata_0089A7A0 = 0x0089A7A0u;
inline constexpr unsigned rdata_0089A7B8 = 0x0089A7B8u;
inline constexpr unsigned rdata_0089A7D0 = 0x0089A7D0u;
inline constexpr unsigned rdata_0089A7E8 = 0x0089A7E8u;
inline constexpr unsigned rdata_0089A800 = 0x0089A800u;
inline constexpr unsigned rdata_0089A818 = 0x0089A818u;
inline constexpr unsigned rdata_0089A834 = 0x0089A834u;
inline constexpr unsigned rdata_0089A84C = 0x0089A84Cu;
inline constexpr unsigned rdata_0089A864 = 0x0089A864u;
inline constexpr unsigned rdata_0089A87C = 0x0089A87Cu;
inline constexpr unsigned rdata_0089A894 = 0x0089A894u;
inline constexpr unsigned rdata_0089A8B4 = 0x0089A8B4u;
inline constexpr unsigned rdata_0089A8CC = 0x0089A8CCu;
inline constexpr unsigned rdata_0089A8E4 = 0x0089A8E4u;
inline constexpr unsigned rdata_0089A8F8 = 0x0089A8F8u;
inline constexpr unsigned rdata_0089A90C = 0x0089A90Cu;
inline constexpr unsigned rdata_0089A920 = 0x0089A920u;
inline constexpr unsigned rdata_0089A934 = 0x0089A934u;
inline constexpr unsigned rdata_0089A948 = 0x0089A948u;
inline constexpr unsigned rdata_0089A95C = 0x0089A95Cu;
inline constexpr unsigned rdata_0089A970 = 0x0089A970u;
inline constexpr unsigned rdata_0089A984 = 0x0089A984u;
inline constexpr unsigned rdata_0089A998 = 0x0089A998u;
inline constexpr unsigned rdata_0089A9AC = 0x0089A9ACu;
inline constexpr unsigned rdata_0089A9C0 = 0x0089A9C0u;
inline constexpr unsigned rdata_0089A9D4 = 0x0089A9D4u;
inline constexpr unsigned rdata_0089A9E8 = 0x0089A9E8u;
inline constexpr unsigned rdata_0089A9FC = 0x0089A9FCu;
inline constexpr unsigned rdata_0089AA1C = 0x0089AA1Cu;
inline constexpr unsigned rdata_0089AA38 = 0x0089AA38u;
inline constexpr unsigned rdata_0089AA50 = 0x0089AA50u;
inline constexpr unsigned rdata_0089AA68 = 0x0089AA68u;
inline constexpr unsigned rdata_0089AA84 = 0x0089AA84u;
inline constexpr unsigned rdata_0089AA9C = 0x0089AA9Cu;
inline constexpr unsigned rdata_0089AAB0 = 0x0089AAB0u;
inline constexpr unsigned rdata_0089AAC0 = 0x0089AAC0u;
inline constexpr unsigned rdata_0089AAD8 = 0x0089AAD8u;
inline constexpr unsigned rdata_0089AC80 = 0x0089AC80u;
inline constexpr unsigned rdata_0089AE20 = 0x0089AE20u;
inline constexpr unsigned rdata_0089B018 = 0x0089B018u;
inline constexpr unsigned rdata_0089B028 = 0x0089B028u;
inline constexpr unsigned rdata_0089B050 = 0x0089B050u;
inline constexpr unsigned rdata_0089B0C8 = 0x0089B0C8u;
inline constexpr unsigned rdata_0089B340 = 0x0089B340u;
inline constexpr unsigned rdata_0089B378 = 0x0089B378u;
inline constexpr unsigned rdata_0089B628 = 0x0089B628u;
inline constexpr unsigned rdata_0089B63C = 0x0089B63Cu;
inline constexpr unsigned rdata_0089B650 = 0x0089B650u;
inline constexpr unsigned rdata_0089B6D8 = 0x0089B6D8u;
inline constexpr unsigned rdata_0089C2BC = 0x0089C2BCu;
inline constexpr unsigned rdata_0089D1F0 = 0x0089D1F0u;
inline constexpr unsigned rdata_0089D5A0 = 0x0089D5A0u;
inline constexpr unsigned rdata_0089D5B4 = 0x0089D5B4u;
inline constexpr unsigned rdata_0089D5BC = 0x0089D5BCu;
inline constexpr unsigned rdata_0089D5D8 = 0x0089D5D8u;
inline constexpr unsigned rdata_0089D5E8 = 0x0089D5E8u;
inline constexpr unsigned rdata_0089D608 = 0x0089D608u;
inline constexpr unsigned rdata_0089D61C = 0x0089D61Cu;
inline constexpr unsigned rdata_0089D638 = 0x0089D638u;
inline constexpr unsigned rdata_0089D648 = 0x0089D648u;
inline constexpr unsigned rdata_0089D668 = 0x0089D668u;
inline constexpr unsigned rdata_0089D688 = 0x0089D688u;
inline constexpr unsigned rdata_0089D6A0 = 0x0089D6A0u;
inline constexpr unsigned rdata_0089D6BC = 0x0089D6BCu;
inline constexpr unsigned rdata_0089D6CC = 0x0089D6CCu;
inline constexpr unsigned rdata_0089D748 = 0x0089D748u;
inline constexpr unsigned rdata_0089D8D0 = 0x0089D8D0u;
inline constexpr unsigned rdata_0089D8D4 = 0x0089D8D4u;
inline constexpr unsigned rdata_0089D998 = 0x0089D998u;
inline constexpr unsigned rdata_0089DA48 = 0x0089DA48u;
inline constexpr unsigned rdata_0089DB64 = 0x0089DB64u;
inline constexpr unsigned rdata_0089DB94 = 0x0089DB94u;
inline constexpr unsigned rdata_0089DCC8 = 0x0089DCC8u;
inline constexpr unsigned rdata_0089DD80 = 0x0089DD80u;
inline constexpr unsigned rdata_0089DDE4 = 0x0089DDE4u;
inline constexpr unsigned rdata_0089E17C = 0x0089E17Cu;
inline constexpr unsigned rdata_0089E228 = 0x0089E228u;
inline constexpr unsigned rdata_0089E264 = 0x0089E264u;
inline constexpr unsigned rdata_0089E270 = 0x0089E270u;
inline constexpr unsigned rdata_0089E2C4 = 0x0089E2C4u;
inline constexpr unsigned rdata_0089E2CC = 0x0089E2CCu;
inline constexpr unsigned rdata_0089E38C = 0x0089E38Cu;
inline constexpr unsigned rdata_0089E3A8 = 0x0089E3A8u;
inline constexpr unsigned rdata_0089E778 = 0x0089E778u;
inline constexpr unsigned rdata_0089E808 = 0x0089E808u;
inline constexpr unsigned rdata_0089E98C = 0x0089E98Cu;
inline constexpr unsigned rdata_0089E994 = 0x0089E994u;
inline constexpr unsigned rdata_0089E9A8 = 0x0089E9A8u;
inline constexpr unsigned rdata_0089E9B0 = 0x0089E9B0u;
inline constexpr unsigned rdata_0089E9B8 = 0x0089E9B8u;
inline constexpr unsigned rdata_0089E9C0 = 0x0089E9C0u;
inline constexpr unsigned rdata_0089E9C8 = 0x0089E9C8u;
inline constexpr unsigned rdata_0089E9D0 = 0x0089E9D0u;
inline constexpr unsigned rdata_0089E9D8 = 0x0089E9D8u;
inline constexpr unsigned rdata_0089E9E0 = 0x0089E9E0u;
inline constexpr unsigned rdata_0089EB60 = 0x0089EB60u;
inline constexpr unsigned rdata_0089EB88 = 0x0089EB88u;
inline constexpr unsigned rdata_0089EBF8 = 0x0089EBF8u;
inline constexpr unsigned rdata_0089F018 = 0x0089F018u;
inline constexpr unsigned rdata_0089F1C0 = 0x0089F1C0u;
inline constexpr unsigned rdata_0089F250 = 0x0089F250u;
inline constexpr unsigned rdata_0089F6FC = 0x0089F6FCu;
inline constexpr unsigned rdata_0089FC00 = 0x0089FC00u;
inline constexpr unsigned rdata_008A0294 = 0x008A0294u;
inline constexpr unsigned rdata_008A0298 = 0x008A0298u;
inline constexpr unsigned rdata_008A0488 = 0x008A0488u;
inline constexpr unsigned rdata_008A0498 = 0x008A0498u;
inline constexpr unsigned rdata_008A04F0 = 0x008A04F0u;
inline constexpr unsigned rdata_008A051C = 0x008A051Cu;
inline constexpr unsigned rdata_008A0534 = 0x008A0534u;
inline constexpr unsigned rdata_008A055C = 0x008A055Cu;
inline constexpr unsigned rdata_008A05C4 = 0x008A05C4u;
inline constexpr unsigned rdata_008A06D4 = 0x008A06D4u;
inline constexpr unsigned rdata_008A06FC = 0x008A06FCu;
inline constexpr unsigned rdata_008A0718 = 0x008A0718u;
inline constexpr unsigned rdata_008A0D64 = 0x008A0D64u;
inline constexpr unsigned rdata_008A0D78 = 0x008A0D78u;
inline constexpr unsigned rdata_008A0DA4 = 0x008A0DA4u;
inline constexpr unsigned rdata_008A0DAC = 0x008A0DACu;
inline constexpr unsigned rdata_008A0DBC = 0x008A0DBCu;
inline constexpr unsigned rdata_008A0E50 = 0x008A0E50u;
inline constexpr unsigned rdata_008A0E9C = 0x008A0E9Cu;
inline constexpr unsigned rdata_008A0EC4 = 0x008A0EC4u;
inline constexpr unsigned rdata_008A1044 = 0x008A1044u;
inline constexpr unsigned rdata_008A1584 = 0x008A1584u;
inline constexpr unsigned rdata_008A17C8 = 0x008A17C8u;
inline constexpr unsigned rdata_008A1DC0 = 0x008A1DC0u;
inline constexpr unsigned rdata_008A1E80 = 0x008A1E80u;
inline constexpr unsigned rdata_008A26E0 = 0x008A26E0u;
inline constexpr unsigned rdata_008A2784 = 0x008A2784u;
inline constexpr unsigned rdata_008A2790 = 0x008A2790u;
inline constexpr unsigned rdata_008A2EF0 = 0x008A2EF0u;
inline constexpr unsigned rdata_008A2FB4 = 0x008A2FB4u;
inline constexpr unsigned rdata_008A2FB8 = 0x008A2FB8u;
inline constexpr unsigned rdata_008A2FBC = 0x008A2FBCu;
inline constexpr unsigned rdata_008A2FC0 = 0x008A2FC0u;
inline constexpr unsigned rdata_008A2FC4 = 0x008A2FC4u;
inline constexpr unsigned rdata_008A2FC8 = 0x008A2FC8u;
inline constexpr unsigned rdata_008A2FCC = 0x008A2FCCu;
inline constexpr unsigned rdata_008A2FD0 = 0x008A2FD0u;
inline constexpr unsigned rdata_008A2FD4 = 0x008A2FD4u;
inline constexpr unsigned rdata_008A2FD8 = 0x008A2FD8u;
inline constexpr unsigned rdata_008A2FDC = 0x008A2FDCu;
inline constexpr unsigned rdata_008A3028 = 0x008A3028u;
inline constexpr unsigned rdata_008A3624 = 0x008A3624u;
inline constexpr unsigned rdata_008A3874 = 0x008A3874u;
inline constexpr unsigned rdata_008A3878 = 0x008A3878u;
inline constexpr unsigned rdata_008A3A3C = 0x008A3A3Cu;
inline constexpr unsigned rdata_008A3A7C = 0x008A3A7Cu;
inline constexpr unsigned rdata_008A3A8C = 0x008A3A8Cu;
inline constexpr unsigned rdata_008A3AD0 = 0x008A3AD0u;
inline constexpr unsigned rdata_008A3AE8 = 0x008A3AE8u;
inline constexpr unsigned rdata_008A3FB4 = 0x008A3FB4u;
inline constexpr unsigned rdata_008A4750 = 0x008A4750u;
inline constexpr unsigned rdata_008A475C = 0x008A475Cu;
inline constexpr unsigned rdata_008A47F8 = 0x008A47F8u;
inline constexpr unsigned rdata_008A535C = 0x008A535Cu;
inline constexpr unsigned rdata_008A53BC = 0x008A53BCu;
inline constexpr unsigned rdata_008A56BC = 0x008A56BCu;
inline constexpr unsigned rdata_008A56C8 = 0x008A56C8u;
inline constexpr unsigned rdata_008A56D4 = 0x008A56D4u;
inline constexpr unsigned rdata_008A56E0 = 0x008A56E0u;
inline constexpr unsigned rdata_008A56EC = 0x008A56ECu;
inline constexpr unsigned rdata_008A56F8 = 0x008A56F8u;
inline constexpr unsigned rdata_008A5704 = 0x008A5704u;
inline constexpr unsigned rdata_008A5710 = 0x008A5710u;
inline constexpr unsigned rdata_008A571C = 0x008A571Cu;
inline constexpr unsigned rdata_008A5728 = 0x008A5728u;
inline constexpr unsigned rdata_008A5734 = 0x008A5734u;
inline constexpr unsigned rdata_008A5740 = 0x008A5740u;
inline constexpr unsigned rdata_008A574C = 0x008A574Cu;
inline constexpr unsigned rdata_008A5754 = 0x008A5754u;
inline constexpr unsigned rdata_008A5760 = 0x008A5760u;
inline constexpr unsigned rdata_008A576C = 0x008A576Cu;
inline constexpr unsigned rdata_008A5778 = 0x008A5778u;
inline constexpr unsigned rdata_008A5784 = 0x008A5784u;
inline constexpr unsigned rdata_008A5790 = 0x008A5790u;
inline constexpr unsigned rdata_008A579C = 0x008A579Cu;
inline constexpr unsigned rdata_008A57AC = 0x008A57ACu;
inline constexpr unsigned rdata_008A57B4 = 0x008A57B4u;
inline constexpr unsigned rdata_008A57BC = 0x008A57BCu;
inline constexpr unsigned rdata_008A57C8 = 0x008A57C8u;
inline constexpr unsigned rdata_008A57D4 = 0x008A57D4u;
inline constexpr unsigned rdata_008A57E0 = 0x008A57E0u;
inline constexpr unsigned rdata_008A57EC = 0x008A57ECu;
inline constexpr unsigned rdata_008A57F4 = 0x008A57F4u;
inline constexpr unsigned rdata_008A57FC = 0x008A57FCu;
inline constexpr unsigned rdata_008A5804 = 0x008A5804u;
inline constexpr unsigned rdata_008A580C = 0x008A580Cu;
inline constexpr unsigned rdata_008A5814 = 0x008A5814u;
inline constexpr unsigned rdata_008A5830 = 0x008A5830u;
inline constexpr unsigned rdata_008A5848 = 0x008A5848u;
inline constexpr unsigned rdata_008A5858 = 0x008A5858u;
inline constexpr unsigned rdata_008A5868 = 0x008A5868u;
inline constexpr unsigned rdata_008A5878 = 0x008A5878u;
inline constexpr unsigned rdata_008A5888 = 0x008A5888u;
inline constexpr unsigned rdata_008A5898 = 0x008A5898u;
inline constexpr unsigned rdata_008A58A8 = 0x008A58A8u;
inline constexpr unsigned rdata_008A58B8 = 0x008A58B8u;
inline constexpr unsigned rdata_008A58C8 = 0x008A58C8u;
inline constexpr unsigned rdata_008A58DC = 0x008A58DCu;
inline constexpr unsigned rdata_008A58F0 = 0x008A58F0u;
inline constexpr unsigned rdata_008A5900 = 0x008A5900u;
inline constexpr unsigned rdata_008A5914 = 0x008A5914u;
inline constexpr unsigned rdata_008A5928 = 0x008A5928u;
inline constexpr unsigned rdata_008A5930 = 0x008A5930u;
inline constexpr unsigned rdata_008A5938 = 0x008A5938u;
inline constexpr unsigned rdata_008A5940 = 0x008A5940u;
inline constexpr unsigned rdata_008A5948 = 0x008A5948u;
inline constexpr unsigned rdata_008A5958 = 0x008A5958u;
inline constexpr unsigned rdata_008A5968 = 0x008A5968u;
inline constexpr unsigned rdata_008A5978 = 0x008A5978u;
inline constexpr unsigned rdata_008A5988 = 0x008A5988u;
inline constexpr unsigned rdata_008A599C = 0x008A599Cu;
inline constexpr unsigned rdata_008A59B0 = 0x008A59B0u;
inline constexpr unsigned rdata_008A59C4 = 0x008A59C4u;
inline constexpr unsigned rdata_008A59D4 = 0x008A59D4u;
inline constexpr unsigned rdata_008A59E8 = 0x008A59E8u;
inline constexpr unsigned rdata_008A59FC = 0x008A59FCu;
inline constexpr unsigned rdata_008A5A14 = 0x008A5A14u;
inline constexpr unsigned rdata_008A5A24 = 0x008A5A24u;
inline constexpr unsigned rdata_008A5A3C = 0x008A5A3Cu;
inline constexpr unsigned rdata_008A5A54 = 0x008A5A54u;
inline constexpr unsigned rdata_008A5A6C = 0x008A5A6Cu;
inline constexpr unsigned rdata_008A5A84 = 0x008A5A84u;
inline constexpr unsigned rdata_008A5A98 = 0x008A5A98u;
inline constexpr unsigned rdata_008A6244 = 0x008A6244u;
inline constexpr unsigned rdata_008A6258 = 0x008A6258u;
inline constexpr unsigned rdata_008A626C = 0x008A626Cu;
inline constexpr unsigned rdata_008A6280 = 0x008A6280u;
inline constexpr unsigned rdata_008A6294 = 0x008A6294u;
inline constexpr unsigned rdata_008A62A8 = 0x008A62A8u;
inline constexpr unsigned rdata_008A62C0 = 0x008A62C0u;
inline constexpr unsigned rdata_008A66F8 = 0x008A66F8u;
inline constexpr unsigned rdata_008A6738 = 0x008A6738u;
inline constexpr unsigned rdata_008A67FC = 0x008A67FCu;
inline constexpr unsigned rdata_008A6810 = 0x008A6810u;
inline constexpr unsigned rdata_008A6834 = 0x008A6834u;
inline constexpr unsigned rdata_008A6864 = 0x008A6864u;
inline constexpr unsigned rdata_008A687C = 0x008A687Cu;
inline constexpr unsigned rdata_008A68C0 = 0x008A68C0u;
inline constexpr unsigned rdata_008A68D4 = 0x008A68D4u;
inline constexpr unsigned rdata_008A68F0 = 0x008A68F0u;
inline constexpr unsigned rdata_008A690C = 0x008A690Cu;
inline constexpr unsigned rdata_008A6948 = 0x008A6948u;
inline constexpr unsigned rdata_008A6960 = 0x008A6960u;
inline constexpr unsigned rdata_008A69F8 = 0x008A69F8u;
inline constexpr unsigned rdata_008A6A7C = 0x008A6A7Cu;
inline constexpr unsigned rdata_008A6AE8 = 0x008A6AE8u;
inline constexpr unsigned rdata_008A6B64 = 0x008A6B64u;
inline constexpr unsigned rdata_008A6B78 = 0x008A6B78u;
inline constexpr unsigned rdata_008A6BF8 = 0x008A6BF8u;
inline constexpr unsigned rdata_008A6CF0 = 0x008A6CF0u;
inline constexpr unsigned rdata_008A6D60 = 0x008A6D60u;
inline constexpr unsigned rdata_008A6D90 = 0x008A6D90u;
inline constexpr unsigned rdata_008A6DAC = 0x008A6DACu;
inline constexpr unsigned rdata_008A6DD4 = 0x008A6DD4u;
inline constexpr unsigned rdata_008A6E00 = 0x008A6E00u;
inline constexpr unsigned rdata_008A6E1C = 0x008A6E1Cu;
inline constexpr unsigned rdata_008A6E54 = 0x008A6E54u;
inline constexpr unsigned rdata_008A6F18 = 0x008A6F18u;
inline constexpr unsigned rdata_008A6F30 = 0x008A6F30u;
inline constexpr unsigned rdata_008A6F44 = 0x008A6F44u;
inline constexpr unsigned rdata_008A6F84 = 0x008A6F84u;
inline constexpr unsigned rdata_008A6FB8 = 0x008A6FB8u;
inline constexpr unsigned rdata_008A7000 = 0x008A7000u;
inline constexpr unsigned rdata_008A7030 = 0x008A7030u;
inline constexpr unsigned rdata_008A7044 = 0x008A7044u;
inline constexpr unsigned rdata_008A709C = 0x008A709Cu;
inline constexpr unsigned rdata_008A70F8 = 0x008A70F8u;
inline constexpr unsigned rdata_008A7118 = 0x008A7118u;
inline constexpr unsigned rdata_008A7128 = 0x008A7128u;
inline constexpr unsigned rdata_008A7164 = 0x008A7164u;
inline constexpr unsigned rdata_008A7194 = 0x008A7194u;
inline constexpr unsigned rdata_008A71EC = 0x008A71ECu;
inline constexpr unsigned rdata_008A7230 = 0x008A7230u;
inline constexpr unsigned rdata_008A72D0 = 0x008A72D0u;
inline constexpr unsigned rdata_008A72F0 = 0x008A72F0u;
inline constexpr unsigned rdata_008A7314 = 0x008A7314u;
inline constexpr unsigned rdata_008A736C = 0x008A736Cu;
inline constexpr unsigned rdata_008A7380 = 0x008A7380u;
inline constexpr unsigned rdata_008A73B8 = 0x008A73B8u;
inline constexpr unsigned rdata_008A7400 = 0x008A7400u;
inline constexpr unsigned rdata_008A7478 = 0x008A7478u;
inline constexpr unsigned rdata_008A749C = 0x008A749Cu;
inline constexpr unsigned rdata_008A7500 = 0x008A7500u;
inline constexpr unsigned rdata_008A7554 = 0x008A7554u;
inline constexpr unsigned rdata_008A7584 = 0x008A7584u;
inline constexpr unsigned rdata_008A7598 = 0x008A7598u;
inline constexpr unsigned rdata_008A75B0 = 0x008A75B0u;
inline constexpr unsigned rdata_008A75D8 = 0x008A75D8u;
inline constexpr unsigned rdata_008A75F0 = 0x008A75F0u;
inline constexpr unsigned rdata_008A7620 = 0x008A7620u;
inline constexpr unsigned rdata_008A7630 = 0x008A7630u;
inline constexpr unsigned rdata_008A7654 = 0x008A7654u;
inline constexpr unsigned rdata_008A7664 = 0x008A7664u;
inline constexpr unsigned rdata_008A7678 = 0x008A7678u;
inline constexpr unsigned rdata_008A76D8 = 0x008A76D8u;
inline constexpr unsigned rdata_008A76F4 = 0x008A76F4u;
inline constexpr unsigned rdata_008A7A6C = 0x008A7A6Cu;
inline constexpr unsigned rdata_008A7B00 = 0x008A7B00u;
inline constexpr unsigned rdata_008A7B9C = 0x008A7B9Cu;
inline constexpr unsigned rdata_008A7C18 = 0x008A7C18u;
inline constexpr unsigned rdata_008A7C20 = 0x008A7C20u;
inline constexpr unsigned rdata_008A7C9C = 0x008A7C9Cu;
inline constexpr unsigned rdata_008A7CB0 = 0x008A7CB0u;
inline constexpr unsigned rdata_008A7D78 = 0x008A7D78u;
inline constexpr unsigned rdata_008A7D98 = 0x008A7D98u;
inline constexpr unsigned rdata_008A7DB8 = 0x008A7DB8u;
inline constexpr unsigned rdata_008A7DC4 = 0x008A7DC4u;
inline constexpr unsigned rdata_008A7DDC = 0x008A7DDCu;
inline constexpr unsigned rdata_008A7DE4 = 0x008A7DE4u;
inline constexpr unsigned rdata_008A87A8 = 0x008A87A8u;
inline constexpr unsigned rdata_008A8884 = 0x008A8884u;
inline constexpr unsigned rdata_008A8910 = 0x008A8910u;
inline constexpr unsigned rdata_008A8984 = 0x008A8984u;
inline constexpr unsigned rdata_008A89E4 = 0x008A89E4u;
inline constexpr unsigned rdata_008A8AA0 = 0x008A8AA0u;
inline constexpr unsigned rdata_008A8AE8 = 0x008A8AE8u;
inline constexpr unsigned rdata_008A8DB4 = 0x008A8DB4u;
inline constexpr unsigned rdata_008A8EF4 = 0x008A8EF4u;
inline constexpr unsigned rdata_008A922C = 0x008A922Cu;
inline constexpr unsigned rdata_008A927C = 0x008A927Cu;
inline constexpr unsigned rdata_008A92D4 = 0x008A92D4u;
inline constexpr unsigned rdata_008A9388 = 0x008A9388u;
inline constexpr unsigned rdata_008A938C = 0x008A938Cu;
inline constexpr unsigned rdata_008A9390 = 0x008A9390u;
inline constexpr unsigned rdata_008A9398 = 0x008A9398u;
inline constexpr unsigned rdata_008A939C = 0x008A939Cu;
inline constexpr unsigned rdata_008A93A0 = 0x008A93A0u;
inline constexpr unsigned rdata_008A93EC = 0x008A93ECu;
inline constexpr unsigned rdata_008A9478 = 0x008A9478u;
inline constexpr unsigned rdata_008A94A0 = 0x008A94A0u;
inline constexpr unsigned rdata_008A94E4 = 0x008A94E4u;
inline constexpr unsigned rdata_008A9500 = 0x008A9500u;
inline constexpr unsigned rdata_008A9DD8 = 0x008A9DD8u;
inline constexpr unsigned rdata_008AA27C = 0x008AA27Cu;
inline constexpr unsigned rdata_008AA518 = 0x008AA518u;
inline constexpr unsigned rdata_008AA638 = 0x008AA638u;
inline constexpr unsigned rdata_008AAA10 = 0x008AAA10u;
inline constexpr unsigned rdata_008AABD8 = 0x008AABD8u;
inline constexpr unsigned rdata_008AABE0 = 0x008AABE0u;
inline constexpr unsigned rdata_008AAC1C = 0x008AAC1Cu;
inline constexpr unsigned rdata_008AAC20 = 0x008AAC20u;
inline constexpr unsigned rdata_008AAC74 = 0x008AAC74u;
inline constexpr unsigned rdata_008AAE88 = 0x008AAE88u;
inline constexpr unsigned rdata_008AAE8C = 0x008AAE8Cu;
inline constexpr unsigned rdata_008AB22C = 0x008AB22Cu;
inline constexpr unsigned rdata_008AB230 = 0x008AB230u;
inline constexpr unsigned rdata_008AB238 = 0x008AB238u;
inline constexpr unsigned rdata_008AB250 = 0x008AB250u;
inline constexpr unsigned rdata_008AB388 = 0x008AB388u;
inline constexpr unsigned rdata_008AB69C = 0x008AB69Cu;
inline constexpr unsigned rdata_008ABABC = 0x008ABABCu;
inline constexpr unsigned rdata_008AC148 = 0x008AC148u;
inline constexpr unsigned rdata_008ADE98 = 0x008ADE98u;
inline constexpr unsigned rdata_008AE820 = 0x008AE820u;
inline constexpr unsigned rdata_008AE830 = 0x008AE830u;
inline constexpr unsigned rdata_008AE8F8 = 0x008AE8F8u;
inline constexpr unsigned rdata_008AEB6C = 0x008AEB6Cu;
inline constexpr unsigned rdata_008AEB74 = 0x008AEB74u;
inline constexpr unsigned rdata_008AEB7C = 0x008AEB7Cu;
inline constexpr unsigned rdata_008AF2B8 = 0x008AF2B8u;
inline constexpr unsigned rdata_008AF2C0 = 0x008AF2C0u;
inline constexpr unsigned rdata_008AF2C4 = 0x008AF2C4u;
inline constexpr unsigned rdata_008AF2C8 = 0x008AF2C8u;
inline constexpr unsigned rdata_008AF2D0 = 0x008AF2D0u;
inline constexpr unsigned rdata_008AF58C = 0x008AF58Cu;
inline constexpr unsigned rdata_008AF5CC = 0x008AF5CCu;
inline constexpr unsigned rdata_008AF994 = 0x008AF994u;
inline constexpr unsigned rdata_008AF9F0 = 0x008AF9F0u;
inline constexpr unsigned rdata_008AF9F4 = 0x008AF9F4u;
inline constexpr unsigned rdata_008AFB58 = 0x008AFB58u;
inline constexpr unsigned rdata_008AFB80 = 0x008AFB80u;
inline constexpr unsigned rdata_008AFFE8 = 0x008AFFE8u;
inline constexpr unsigned rdata_008B00C0 = 0x008B00C0u;
inline constexpr unsigned rdata_008B0148 = 0x008B0148u;
inline constexpr unsigned rdata_008B0150 = 0x008B0150u;
inline constexpr unsigned rdata_008B0158 = 0x008B0158u;
inline constexpr unsigned rdata_008B0160 = 0x008B0160u;
inline constexpr unsigned rdata_008B0168 = 0x008B0168u;
inline constexpr unsigned rdata_008B0170 = 0x008B0170u;
inline constexpr unsigned rdata_008B03CC = 0x008B03CCu;
inline constexpr unsigned rdata_008B0478 = 0x008B0478u;
inline constexpr unsigned rdata_008B0590 = 0x008B0590u;
inline constexpr unsigned rdata_008B05F4 = 0x008B05F4u;
inline constexpr unsigned rdata_008B0648 = 0x008B0648u;
inline constexpr unsigned rdata_008B0654 = 0x008B0654u;
inline constexpr unsigned rdata_008B06E8 = 0x008B06E8u;
inline constexpr unsigned rdata_008B08B8 = 0x008B08B8u;
inline constexpr unsigned rdata_008B0D60 = 0x008B0D60u;
inline constexpr unsigned rdata_008B0E5C = 0x008B0E5Cu;
inline constexpr unsigned rdata_008B0E70 = 0x008B0E70u;
inline constexpr unsigned rdata_008B0E78 = 0x008B0E78u;
inline constexpr unsigned rdata_008B144C = 0x008B144Cu;
inline constexpr unsigned rdata_008B1550 = 0x008B1550u;
inline constexpr unsigned rdata_008B15DC = 0x008B15DCu;
inline constexpr unsigned rdata_008B170C = 0x008B170Cu;
inline constexpr unsigned rdata_008B1CC0 = 0x008B1CC0u;
inline constexpr unsigned rdata_008B1D98 = 0x008B1D98u;
inline constexpr unsigned rdata_008B21E8 = 0x008B21E8u;
inline constexpr unsigned rdata_008B264C = 0x008B264Cu;
inline constexpr unsigned rdata_008B268C = 0x008B268Cu;
inline constexpr unsigned rdata_008B2A08 = 0x008B2A08u;
inline constexpr unsigned rdata_008B2A54 = 0x008B2A54u;
inline constexpr unsigned rdata_008B2AEC = 0x008B2AECu;
inline constexpr unsigned rdata_008B2C0C = 0x008B2C0Cu;
inline constexpr unsigned rdata_008B2E60 = 0x008B2E60u;
inline constexpr unsigned rdata_008B2F58 = 0x008B2F58u;
inline constexpr unsigned rdata_008B426C = 0x008B426Cu;
inline constexpr unsigned rdata_008B46D8 = 0x008B46D8u;
inline constexpr unsigned rdata_008B46EC = 0x008B46ECu;
inline constexpr unsigned rdata_008B474C = 0x008B474Cu;
inline constexpr unsigned rdata_008B47C0 = 0x008B47C0u;
inline constexpr unsigned rdata_008B480C = 0x008B480Cu;
inline constexpr unsigned rdata_008B48C0 = 0x008B48C0u;
inline constexpr unsigned rdata_008B4904 = 0x008B4904u;
inline constexpr unsigned rdata_008B493C = 0x008B493Cu;
inline constexpr unsigned rdata_008B4C2C = 0x008B4C2Cu;
inline constexpr unsigned rdata_008B4CBC = 0x008B4CBCu;
inline constexpr unsigned rdata_008B4CF4 = 0x008B4CF4u;
inline constexpr unsigned rdata_008B4D94 = 0x008B4D94u;
inline constexpr unsigned rdata_008B5024 = 0x008B5024u;
inline constexpr unsigned rdata_008B5064 = 0x008B5064u;
inline constexpr unsigned rdata_008B5170 = 0x008B5170u;
inline constexpr unsigned rdata_008B5228 = 0x008B5228u;
inline constexpr unsigned rdata_008B5A0C = 0x008B5A0Cu;
inline constexpr unsigned rdata_008B5A90 = 0x008B5A90u;
inline constexpr unsigned rdata_008B5B18 = 0x008B5B18u;
inline constexpr unsigned rdata_008B5B1F = 0x008B5B1Fu;
inline constexpr unsigned rdata_008B5B30 = 0x008B5B30u;
inline constexpr unsigned rdata_008B5D54 = 0x008B5D54u;
inline constexpr unsigned rdata_008B68CC = 0x008B68CCu;
inline constexpr unsigned rdata_008B68F0 = 0x008B68F0u;
inline constexpr unsigned rdata_008B7180 = 0x008B7180u;
inline constexpr unsigned rdata_008B719C = 0x008B719Cu;
inline constexpr unsigned rdata_008B71A8 = 0x008B71A8u;
inline constexpr unsigned rdata_008B71D8 = 0x008B71D8u;
inline constexpr unsigned rdata_008B71DC = 0x008B71DCu;
inline constexpr unsigned rdata_008B71E0 = 0x008B71E0u;
inline constexpr unsigned rdata_008B9214 = 0x008B9214u;
inline constexpr unsigned rdata_008C18B0 = 0x008C18B0u;
inline constexpr unsigned rdata_008C1950 = 0x008C1950u;
inline constexpr unsigned rdata_008C1C30 = 0x008C1C30u;
inline constexpr unsigned rdata_008C1F40 = 0x008C1F40u;
inline constexpr unsigned rdata_008C1F98 = 0x008C1F98u;
inline constexpr unsigned rdata_008C2124 = 0x008C2124u;
inline constexpr unsigned rdata_008C220C = 0x008C220Cu;
inline constexpr unsigned rdata_008C2740 = 0x008C2740u;
inline constexpr unsigned rdata_008C276C = 0x008C276Cu;
inline constexpr unsigned rdata_008C279C = 0x008C279Cu;
inline constexpr unsigned rdata_008C38A0 = 0x008C38A0u;
inline constexpr unsigned rdata_008C38A8 = 0x008C38A8u;
inline constexpr unsigned rdata_008C38B0 = 0x008C38B0u;
inline constexpr unsigned rdata_008C5CA8 = 0x008C5CA8u;
inline constexpr unsigned rdata_008C620C = 0x008C620Cu;
inline constexpr unsigned rdata_008C67CC = 0x008C67CCu;
inline constexpr unsigned rdata_008C67F4 = 0x008C67F4u;
inline constexpr unsigned rdata_008C6A38 = 0x008C6A38u;
inline constexpr unsigned rdata_008C6B50 = 0x008C6B50u;
inline constexpr unsigned data_008EB33C = 0x008EB33Cu;
inline constexpr unsigned data_008EC4E0 = 0x008EC4E0u;
inline constexpr unsigned data_008EE320 = 0x008EE320u;
inline constexpr unsigned data_008EE3A4 = 0x008EE3A4u;
inline constexpr unsigned data_008EE42C = 0x008EE42Cu;
inline constexpr unsigned data_008EE4D0 = 0x008EE4D0u;
inline constexpr unsigned data_008EE4D4 = 0x008EE4D4u;
inline constexpr unsigned data_008EE4E4 = 0x008EE4E4u;
inline constexpr unsigned data_008EF998 = 0x008EF998u;
inline constexpr unsigned data_008EFA38 = 0x008EFA38u;
inline constexpr unsigned data_008F2260 = 0x008F2260u;
inline constexpr unsigned data_008F23E8 = 0x008F23E8u;
inline constexpr unsigned data_008F2A28 = 0x008F2A28u;
inline constexpr unsigned data_008F32B0 = 0x008F32B0u;
inline constexpr unsigned data_008F3814 = 0x008F3814u;
inline constexpr unsigned data_008F3C44 = 0x008F3C44u;
inline constexpr unsigned data_008F3F38 = 0x008F3F38u;
inline constexpr unsigned data_008F42C4 = 0x008F42C4u;
inline constexpr unsigned data_008F42C8 = 0x008F42C8u;
inline constexpr unsigned data_008F42E8 = 0x008F42E8u;
inline constexpr unsigned data_008F5F40 = 0x008F5F40u;
inline constexpr unsigned data_008F6C80 = 0x008F6C80u;
inline constexpr unsigned data_008F7DD4 = 0x008F7DD4u;
inline constexpr unsigned data_008F815C = 0x008F815Cu;
inline constexpr unsigned data_008F82F0 = 0x008F82F0u;
inline constexpr unsigned data_008F82F4 = 0x008F82F4u;
inline constexpr unsigned data_008F8304 = 0x008F8304u;
inline constexpr unsigned data_008F8308 = 0x008F8308u;
inline constexpr unsigned data_008F830C = 0x008F830Cu;
inline constexpr unsigned data_008F8310 = 0x008F8310u;
inline constexpr unsigned data_008F8314 = 0x008F8314u;
inline constexpr unsigned data_008F8334 = 0x008F8334u;
inline constexpr unsigned data_008F834C = 0x008F834Cu;
inline constexpr unsigned data_008F8508 = 0x008F8508u;
inline constexpr unsigned data_008F8694 = 0x008F8694u;
inline constexpr unsigned data_008F86E4 = 0x008F86E4u;
inline constexpr unsigned data_008F86EC = 0x008F86ECu;
inline constexpr unsigned data_008F86F8 = 0x008F86F8u;
inline constexpr unsigned data_008F86FC = 0x008F86FCu;
inline constexpr unsigned data_008F8700 = 0x008F8700u;
inline constexpr unsigned data_008F8704 = 0x008F8704u;
inline constexpr unsigned data_008F8708 = 0x008F8708u;
inline constexpr unsigned data_008F870C = 0x008F870Cu;
inline constexpr unsigned data_008F8718 = 0x008F8718u;
inline constexpr unsigned data_008F876C = 0x008F876Cu;
inline constexpr unsigned data_008F87A8 = 0x008F87A8u;
inline constexpr unsigned data_008F8AA8 = 0x008F8AA8u;
inline constexpr unsigned data_008F8AB0 = 0x008F8AB0u;
inline constexpr unsigned data_008F8DCC = 0x008F8DCCu;
inline constexpr unsigned data_008F8DD0 = 0x008F8DD0u;
inline constexpr unsigned data_008F8DD4 = 0x008F8DD4u;
inline constexpr unsigned data_008F9B0C = 0x008F9B0Cu;
inline constexpr unsigned data_008F9B28 = 0x008F9B28u;
inline constexpr unsigned data_008FAE40 = 0x008FAE40u;
inline constexpr unsigned data_008FAE64 = 0x008FAE64u;
inline constexpr unsigned data_008FAE68 = 0x008FAE68u;
inline constexpr unsigned data_008FAE6C = 0x008FAE6Cu;
inline constexpr unsigned data_008FB574 = 0x008FB574u;
inline constexpr unsigned data_008FBC8C = 0x008FBC8Cu;
inline constexpr unsigned data_008FBD18 = 0x008FBD18u;
inline constexpr unsigned data_00901748 = 0x00901748u;
inline constexpr unsigned data_009017AC = 0x009017ACu;
inline constexpr unsigned data_009017B8 = 0x009017B8u;
inline constexpr unsigned data_009017BC = 0x009017BCu;
inline constexpr unsigned data_009017D0 = 0x009017D0u;
inline constexpr unsigned data_009017D4 = 0x009017D4u;
inline constexpr unsigned data_009017DC = 0x009017DCu;
inline constexpr unsigned data_009017E8 = 0x009017E8u;
inline constexpr unsigned data_009017EC = 0x009017ECu;
inline constexpr unsigned data_009017F4 = 0x009017F4u;
inline constexpr unsigned data_009017F8 = 0x009017F8u;
inline constexpr unsigned data_009017FC = 0x009017FCu;
inline constexpr unsigned data_00901808 = 0x00901808u;
inline constexpr unsigned data_00901810 = 0x00901810u;
inline constexpr unsigned data_00901818 = 0x00901818u;
inline constexpr unsigned data_0090181C = 0x0090181Cu;
inline constexpr unsigned data_00901820 = 0x00901820u;
inline constexpr unsigned data_00901824 = 0x00901824u;
inline constexpr unsigned data_00901828 = 0x00901828u;
inline constexpr unsigned data_00901830 = 0x00901830u;
inline constexpr unsigned data_00901840 = 0x00901840u;
inline constexpr unsigned data_00901844 = 0x00901844u;
inline constexpr unsigned data_0090185C = 0x0090185Cu;
inline constexpr unsigned data_0090187C = 0x0090187Cu;
inline constexpr unsigned data_00901880 = 0x00901880u;
inline constexpr unsigned data_00901884 = 0x00901884u;
inline constexpr unsigned data_00901890 = 0x00901890u;
inline constexpr unsigned data_00901898 = 0x00901898u;
inline constexpr unsigned data_009018A0 = 0x009018A0u;
inline constexpr unsigned data_009018B0 = 0x009018B0u;
inline constexpr unsigned data_009018B8 = 0x009018B8u;
inline constexpr unsigned data_00901B1C = 0x00901B1Cu;
inline constexpr unsigned data_00901BC0 = 0x00901BC0u;
inline constexpr unsigned data_00901BC8 = 0x00901BC8u;
inline constexpr unsigned data_00902144 = 0x00902144u;
inline constexpr unsigned data_00903160 = 0x00903160u;
inline constexpr unsigned data_009032F0 = 0x009032F0u;
inline constexpr unsigned data_00903320 = 0x00903320u;
inline constexpr unsigned data_00903328 = 0x00903328u;
inline constexpr unsigned data_00903534 = 0x00903534u;
inline constexpr unsigned data_00903538 = 0x00903538u;
inline constexpr unsigned data_0090353C = 0x0090353Cu;
inline constexpr unsigned data_00903548 = 0x00903548u;
inline constexpr unsigned data_00903554 = 0x00903554u;
inline constexpr unsigned data_00903658 = 0x00903658u;
inline constexpr unsigned data_00903690 = 0x00903690u;
inline constexpr unsigned data_00904A00 = 0x00904A00u;
inline constexpr unsigned data_00904A68 = 0x00904A68u;
inline constexpr unsigned data_00904B3C = 0x00904B3Cu;
inline constexpr unsigned data_00904B40 = 0x00904B40u;
inline constexpr unsigned data_009053C8 = 0x009053C8u;
inline constexpr unsigned data_00905800 = 0x00905800u;
inline constexpr unsigned data_00905958 = 0x00905958u;
inline constexpr unsigned data_00905CE4 = 0x00905CE4u;
inline constexpr unsigned data_00905DF8 = 0x00905DF8u;
inline constexpr unsigned data_00905E9C = 0x00905E9Cu;
inline constexpr unsigned data_00906980 = 0x00906980u;
inline constexpr unsigned data_00907FA8 = 0x00907FA8u;
inline constexpr unsigned data_00909E54 = 0x00909E54u;
inline constexpr unsigned data_00909E58 = 0x00909E58u;
inline constexpr unsigned data_00909E5C = 0x00909E5Cu;
inline constexpr unsigned data_0090D318 = 0x0090D318u;
inline constexpr unsigned data_0090D32C = 0x0090D32Cu;
inline constexpr unsigned data_0090D5E8 = 0x0090D5E8u;
inline constexpr unsigned data_0090D5EC = 0x0090D5ECu;
inline constexpr unsigned data_0090D8C8 = 0x0090D8C8u;
inline constexpr unsigned data_0090D8E8 = 0x0090D8E8u;
inline constexpr unsigned data_0090D9D0 = 0x0090D9D0u;
inline constexpr unsigned data_0090D9E4 = 0x0090D9E4u;
inline constexpr unsigned data_0090DA10 = 0x0090DA10u;
inline constexpr unsigned data_0090DA14 = 0x0090DA14u;
inline constexpr unsigned data_0090DA18 = 0x0090DA18u;
inline constexpr unsigned data_0090DA1C = 0x0090DA1Cu;
inline constexpr unsigned data_0090DA20 = 0x0090DA20u;
inline constexpr unsigned data_0090DA24 = 0x0090DA24u;
inline constexpr unsigned data_0090DAC4 = 0x0090DAC4u;
inline constexpr unsigned data_0090DB3C = 0x0090DB3Cu;
inline constexpr unsigned data_0090DCBC = 0x0090DCBCu;
inline constexpr unsigned data_0090DD40 = 0x0090DD40u;
inline constexpr unsigned bss_0090E630 = 0x0090E630u;
inline constexpr unsigned bss_0090E634 = 0x0090E634u;
inline constexpr unsigned bss_0090E63C = 0x0090E63Cu;
inline constexpr unsigned bss_00910EE0 = 0x00910EE0u;
inline constexpr unsigned bss_00910EF4 = 0x00910EF4u;
inline constexpr unsigned bss_00910EF8 = 0x00910EF8u;
inline constexpr unsigned bss_00911020 = 0x00911020u;
inline constexpr unsigned bss_00911024 = 0x00911024u;
inline constexpr unsigned bss_0091102C = 0x0091102Cu;
inline constexpr unsigned bss_00911050 = 0x00911050u;
inline constexpr unsigned bss_00911054 = 0x00911054u;
inline constexpr unsigned bss_00911055 = 0x00911055u;
inline constexpr unsigned bss_00911056 = 0x00911056u;
inline constexpr unsigned bss_00911098 = 0x00911098u;
inline constexpr unsigned bss_0091109C = 0x0091109Cu;
inline constexpr unsigned bss_009110A0 = 0x009110A0u;
inline constexpr unsigned bss_009110A1 = 0x009110A1u;
inline constexpr unsigned bss_009112FC = 0x009112FCu;
inline constexpr unsigned bss_0091133C = 0x0091133Cu;
inline constexpr unsigned bss_00911360 = 0x00911360u;
inline constexpr unsigned bss_00911760 = 0x00911760u;
inline constexpr unsigned bss_00911768 = 0x00911768u;
inline constexpr unsigned bss_009117D0 = 0x009117D0u;
inline constexpr unsigned bss_009117F0 = 0x009117F0u;
inline constexpr unsigned bss_009117F4 = 0x009117F4u;
inline constexpr unsigned bss_00911800 = 0x00911800u;
inline constexpr unsigned bss_0091180C = 0x0091180Cu;
inline constexpr unsigned bss_00911824 = 0x00911824u;
inline constexpr unsigned bss_00911F80 = 0x00911F80u;
inline constexpr unsigned bss_00911FA8 = 0x00911FA8u;
inline constexpr unsigned bss_00912018 = 0x00912018u;
inline constexpr unsigned bss_00912100 = 0x00912100u;
inline constexpr unsigned bss_009123CC = 0x009123CCu;
inline constexpr unsigned bss_00913DB0 = 0x00913DB0u;
inline constexpr unsigned bss_00913E10 = 0x00913E10u;
inline constexpr unsigned bss_00913E70 = 0x00913E70u;
inline constexpr unsigned bss_00914260 = 0x00914260u;
inline constexpr unsigned bss_00914264 = 0x00914264u;
inline constexpr unsigned bss_00914268 = 0x00914268u;
inline constexpr unsigned bss_0091426C = 0x0091426Cu;
inline constexpr unsigned bss_00914270 = 0x00914270u;
inline constexpr unsigned bss_00914274 = 0x00914274u;
inline constexpr unsigned bss_00914278 = 0x00914278u;
inline constexpr unsigned bss_0091427C = 0x0091427Cu;
inline constexpr unsigned bss_00914280 = 0x00914280u;
inline constexpr unsigned bss_00914284 = 0x00914284u;
inline constexpr unsigned bss_00914288 = 0x00914288u;
inline constexpr unsigned bss_0091428C = 0x0091428Cu;
inline constexpr unsigned bss_009142C8 = 0x009142C8u;
inline constexpr unsigned bss_009142D0 = 0x009142D0u;
inline constexpr unsigned bss_009142D8 = 0x009142D8u;
inline constexpr unsigned bss_009142DC = 0x009142DCu;
inline constexpr unsigned bss_00914520 = 0x00914520u;
inline constexpr unsigned bss_00914560 = 0x00914560u;
inline constexpr unsigned bss_00914580 = 0x00914580u;
inline constexpr unsigned bss_00914584 = 0x00914584u;
inline constexpr unsigned bss_00914588 = 0x00914588u;
inline constexpr unsigned bss_00914614 = 0x00914614u;
inline constexpr unsigned bss_00914660 = 0x00914660u;
inline constexpr unsigned bss_009147A4 = 0x009147A4u;
inline constexpr unsigned bss_00914958 = 0x00914958u;
inline constexpr unsigned bss_00914B08 = 0x00914B08u;
inline constexpr unsigned bss_00915110 = 0x00915110u;
inline constexpr unsigned bss_00915180 = 0x00915180u;
inline constexpr unsigned bss_00915F84 = 0x00915F84u;
inline constexpr unsigned bss_00915F88 = 0x00915F88u;
inline constexpr unsigned bss_00915F94 = 0x00915F94u;
inline constexpr unsigned bss_00915F98 = 0x00915F98u;
inline constexpr unsigned bss_00915FB0 = 0x00915FB0u;
inline constexpr unsigned bss_00915FB4 = 0x00915FB4u;
inline constexpr unsigned bss_00915FD8 = 0x00915FD8u;
inline constexpr unsigned bss_00915FE0 = 0x00915FE0u;
inline constexpr unsigned bss_00915FE4 = 0x00915FE4u;
inline constexpr unsigned bss_00916040 = 0x00916040u;
inline constexpr unsigned bss_00916044 = 0x00916044u;
inline constexpr unsigned bss_00916048 = 0x00916048u;
inline constexpr unsigned bss_00916054 = 0x00916054u;
inline constexpr unsigned bss_00916058 = 0x00916058u;
inline constexpr unsigned bss_0091605C = 0x0091605Cu;
inline constexpr unsigned bss_00916064 = 0x00916064u;
inline constexpr unsigned bss_00916068 = 0x00916068u;
inline constexpr unsigned bss_0091606C = 0x0091606Cu;
inline constexpr unsigned bss_009173F8 = 0x009173F8u;
inline constexpr unsigned bss_00917400 = 0x00917400u;
inline constexpr unsigned bss_00919620 = 0x00919620u;
inline constexpr unsigned bss_00919650 = 0x00919650u;
inline constexpr unsigned bss_009196C0 = 0x009196C0u;
inline constexpr unsigned bss_00919730 = 0x00919730u;
inline constexpr unsigned bss_00919CD8 = 0x00919CD8u;
inline constexpr unsigned bss_00919E20 = 0x00919E20u;
inline constexpr unsigned bss_0091C398 = 0x0091C398u;
inline constexpr unsigned bss_0091C39C = 0x0091C39Cu;
inline constexpr unsigned bss_0091C5BF = 0x0091C5BFu;
inline constexpr unsigned bss_0091CA4C = 0x0091CA4Cu;
inline constexpr unsigned bss_0091CA58 = 0x0091CA58u;
inline constexpr unsigned bss_0091CA60 = 0x0091CA60u;
inline constexpr unsigned bss_0091CA8C = 0x0091CA8Cu;
inline constexpr unsigned bss_0091CA90 = 0x0091CA90u;
inline constexpr unsigned bss_0091CAD0 = 0x0091CAD0u;
inline constexpr unsigned bss_0091CADC = 0x0091CADCu;
inline constexpr unsigned bss_0091CAE4 = 0x0091CAE4u;
inline constexpr unsigned bss_0091CB10 = 0x0091CB10u;
inline constexpr unsigned bss_0091CB15 = 0x0091CB15u;
inline constexpr unsigned bss_0091CB20 = 0x0091CB20u;
inline constexpr unsigned bss_0091CEF8 = 0x0091CEF8u;
inline constexpr unsigned bss_0091CF04 = 0x0091CF04u;
inline constexpr unsigned bss_0091CF28 = 0x0091CF28u;
inline constexpr unsigned bss_0091CF38 = 0x0091CF38u;
inline constexpr unsigned bss_0091CF3C = 0x0091CF3Cu;
inline constexpr unsigned bss_0091CF58 = 0x0091CF58u;
inline constexpr unsigned bss_0091CF90 = 0x0091CF90u;
inline constexpr unsigned bss_0091CF95 = 0x0091CF95u;
inline constexpr unsigned bss_0091D3D8 = 0x0091D3D8u;
inline constexpr unsigned bss_0091DDBC = 0x0091DDBCu;
inline constexpr unsigned bss_0091E0C8 = 0x0091E0C8u;
inline constexpr unsigned bss_0091E0D0 = 0x0091E0D0u;
inline constexpr unsigned bss_0091E0D8 = 0x0091E0D8u;
inline constexpr unsigned bss_0091E148 = 0x0091E148u;
inline constexpr unsigned bss_0091F150 = 0x0091F150u;
inline constexpr unsigned bss_0091F1D8 = 0x0091F1D8u;
inline constexpr unsigned bss_0091F1E0 = 0x0091F1E0u;
inline constexpr unsigned bss_0091F1E8 = 0x0091F1E8u;
inline constexpr unsigned bss_0091F3FC = 0x0091F3FCu;
inline constexpr unsigned bss_0091F418 = 0x0091F418u;
inline constexpr unsigned bss_0091F41C = 0x0091F41Cu;
inline constexpr unsigned bss_0091F430 = 0x0091F430u;
inline constexpr unsigned bss_00920389 = 0x00920389u;
inline constexpr unsigned bss_0092038A = 0x0092038Au;
inline constexpr unsigned bss_0092038C = 0x0092038Cu;
inline constexpr unsigned bss_00920390 = 0x00920390u;
inline constexpr unsigned bss_00920394 = 0x00920394u;
inline constexpr unsigned bss_009203A4 = 0x009203A4u;
inline constexpr unsigned bss_009203A8 = 0x009203A8u;
inline constexpr unsigned bss_009203B0 = 0x009203B0u;
inline constexpr unsigned bss_009203B4 = 0x009203B4u;
inline constexpr unsigned bss_009203C4 = 0x009203C4u;
inline constexpr unsigned bss_009205C0 = 0x009205C0u;
inline constexpr unsigned bss_009257EC = 0x009257ECu;
inline constexpr unsigned bss_00925850 = 0x00925850u;
inline constexpr unsigned bss_00925858 = 0x00925858u;
inline constexpr unsigned bss_0092585C = 0x0092585Cu;
inline constexpr unsigned bss_00925860 = 0x00925860u;
inline constexpr unsigned bss_00925878 = 0x00925878u;
inline constexpr unsigned bss_00925884 = 0x00925884u;
inline constexpr unsigned bss_00925888 = 0x00925888u;
inline constexpr unsigned bss_00925890 = 0x00925890u;
inline constexpr unsigned bss_00925894 = 0x00925894u;
inline constexpr unsigned bss_00925898 = 0x00925898u;
inline constexpr unsigned bss_009258D4 = 0x009258D4u;
inline constexpr unsigned bss_009258D8 = 0x009258D8u;
inline constexpr unsigned bss_009258DC = 0x009258DCu;
inline constexpr unsigned bss_009258E0 = 0x009258E0u;
inline constexpr unsigned bss_009258E4 = 0x009258E4u;
inline constexpr unsigned bss_009258EC = 0x009258ECu;
inline constexpr unsigned bss_009258F4 = 0x009258F4u;
inline constexpr unsigned bss_0092590C = 0x0092590Cu;
inline constexpr unsigned bss_00925914 = 0x00925914u;
inline constexpr unsigned bss_00925928 = 0x00925928u;
inline constexpr unsigned bss_0092595C = 0x0092595Cu;
inline constexpr unsigned bss_00925968 = 0x00925968u;
inline constexpr unsigned bss_00925970 = 0x00925970u;
inline constexpr unsigned bss_00925980 = 0x00925980u;
inline constexpr unsigned bss_00925990 = 0x00925990u;
inline constexpr unsigned bss_009259A4 = 0x009259A4u;
inline constexpr unsigned bss_009259BC = 0x009259BCu;
inline constexpr unsigned bss_00925AE8 = 0x00925AE8u;
inline constexpr unsigned bss_00925B08 = 0x00925B08u;
inline constexpr unsigned bss_00925B14 = 0x00925B14u;
inline constexpr unsigned bss_00925B1C = 0x00925B1Cu;
inline constexpr unsigned bss_00925B30 = 0x00925B30u;
inline constexpr unsigned bss_00925E70 = 0x00925E70u;
inline constexpr unsigned bss_00926060 = 0x00926060u;
inline constexpr unsigned bss_00926064 = 0x00926064u;
inline constexpr unsigned bss_00926068 = 0x00926068u;
inline constexpr unsigned bss_00926080 = 0x00926080u;
inline constexpr unsigned bss_00926084 = 0x00926084u;
inline constexpr unsigned bss_00926088 = 0x00926088u;
inline constexpr unsigned bss_0092608C = 0x0092608Cu;
inline constexpr unsigned bss_00926090 = 0x00926090u;
inline constexpr unsigned bss_00926094 = 0x00926094u;
inline constexpr unsigned bss_00926098 = 0x00926098u;
inline constexpr unsigned bss_009260C0 = 0x009260C0u;
inline constexpr unsigned bss_00926110 = 0x00926110u;
inline constexpr unsigned bss_00926125 = 0x00926125u;
inline constexpr unsigned bss_00926126 = 0x00926126u;
inline constexpr unsigned bss_00926127 = 0x00926127u;
inline constexpr unsigned bss_00926129 = 0x00926129u;
inline constexpr unsigned bss_00926134 = 0x00926134u;
inline constexpr unsigned bss_00926140 = 0x00926140u;
inline constexpr unsigned bss_00926144 = 0x00926144u;
inline constexpr unsigned bss_00926188 = 0x00926188u;
inline constexpr unsigned bss_0092618C = 0x0092618Cu;
inline constexpr unsigned bss_0092619C = 0x0092619Cu;
inline constexpr unsigned bss_009261B0 = 0x009261B0u;
inline constexpr unsigned bss_009261B8 = 0x009261B8u;
inline constexpr unsigned bss_0092C4E4 = 0x0092C4E4u;
inline constexpr unsigned bss_0092C4F0 = 0x0092C4F0u;
inline constexpr unsigned bss_0092C504 = 0x0092C504u;
inline constexpr unsigned bss_0092C52C = 0x0092C52Cu;
inline constexpr unsigned bss_0092C560 = 0x0092C560u;
inline constexpr unsigned bss_0092C564 = 0x0092C564u;
inline constexpr unsigned bss_0092C578 = 0x0092C578u;
inline constexpr unsigned bss_0092C588 = 0x0092C588u;
inline constexpr unsigned bss_0092C598 = 0x0092C598u;
inline constexpr unsigned bss_0092C5A0 = 0x0092C5A0u;
inline constexpr unsigned bss_0092C5B8 = 0x0092C5B8u;
inline constexpr unsigned bss_0092C5C8 = 0x0092C5C8u;
inline constexpr unsigned bss_0092C5D0 = 0x0092C5D0u;
inline constexpr unsigned bss_0092C5D8 = 0x0092C5D8u;
inline constexpr unsigned bss_0092C5DC = 0x0092C5DCu;
inline constexpr unsigned bss_0092C5E0 = 0x0092C5E0u;
inline constexpr unsigned bss_0092C5E8 = 0x0092C5E8u;
inline constexpr unsigned bss_0092C5EC = 0x0092C5ECu;
inline constexpr unsigned bss_0092C5F0 = 0x0092C5F0u;
inline constexpr unsigned bss_0092C610 = 0x0092C610u;
inline constexpr unsigned bss_0092C614 = 0x0092C614u;
inline constexpr unsigned bss_0092C650 = 0x0092C650u;
inline constexpr unsigned bss_0092C654 = 0x0092C654u;
inline constexpr unsigned bss_0092C658 = 0x0092C658u;
inline constexpr unsigned bss_0092C660 = 0x0092C660u;
inline constexpr unsigned bss_0092C668 = 0x0092C668u;
inline constexpr unsigned bss_0092C66C = 0x0092C66Cu;
inline constexpr unsigned bss_0092C674 = 0x0092C674u;
inline constexpr unsigned bss_0092C678 = 0x0092C678u;
inline constexpr unsigned bss_0092C67C = 0x0092C67Cu;
inline constexpr unsigned bss_0092C8F8 = 0x0092C8F8u;
inline constexpr unsigned bss_0092D0D8 = 0x0092D0D8u;
inline constexpr unsigned bss_0092D938 = 0x0092D938u;
inline constexpr unsigned bss_0092FD28 = 0x0092FD28u;
inline constexpr unsigned bss_0092FD58 = 0x0092FD58u;
inline constexpr unsigned bss_0092FD88 = 0x0092FD88u;
inline constexpr unsigned bss_0092FDA0 = 0x0092FDA0u;
inline constexpr unsigned bss_0092FEB0 = 0x0092FEB0u;
inline constexpr unsigned bss_009303C0 = 0x009303C0u;
inline constexpr unsigned bss_00930510 = 0x00930510u;
inline constexpr unsigned bss_00934CE0 = 0x00934CE0u;
inline constexpr unsigned bss_00934D90 = 0x00934D90u;
inline constexpr unsigned bss_009357B8 = 0x009357B8u;
inline constexpr unsigned bss_009377C8 = 0x009377C8u;
inline constexpr unsigned bss_009377D0 = 0x009377D0u;
inline constexpr unsigned bss_00937800 = 0x00937800u;
inline constexpr unsigned bss_00938364 = 0x00938364u;
inline constexpr unsigned bss_00938670 = 0x00938670u;
inline constexpr unsigned bss_009386AC = 0x009386ACu;
inline constexpr unsigned bss_009386C0 = 0x009386C0u;
inline constexpr unsigned bss_0093B2C8 = 0x0093B2C8u;
inline constexpr unsigned bss_0093CC5C = 0x0093CC5Cu;
inline constexpr unsigned bss_0093D908 = 0x0093D908u;
inline constexpr unsigned bss_0093DBEC = 0x0093DBECu;
inline constexpr unsigned bss_0093DC08 = 0x0093DC08u;
inline constexpr unsigned bss_0093DC09 = 0x0093DC09u;
inline constexpr unsigned bss_0093DC0A = 0x0093DC0Au;
inline constexpr unsigned bss_0093DC0B = 0x0093DC0Bu;
inline constexpr unsigned bss_00982900 = 0x00982900u;
inline constexpr unsigned bss_00982910 = 0x00982910u;
inline constexpr unsigned bss_00982918 = 0x00982918u;
inline constexpr unsigned bss_009829FC = 0x009829FCu;
inline constexpr unsigned bss_00982A24 = 0x00982A24u;
inline constexpr unsigned bss_00982A28 = 0x00982A28u;
inline constexpr unsigned bss_00982A2C = 0x00982A2Cu;
inline constexpr unsigned bss_00982AC4 = 0x00982AC4u;
inline constexpr unsigned bss_00982ACC = 0x00982ACCu;
inline constexpr unsigned bss_00982AD0 = 0x00982AD0u;
inline constexpr unsigned bss_00982AF0 = 0x00982AF0u;
inline constexpr unsigned bss_00982B3C = 0x00982B3Cu;
inline constexpr unsigned bss_00982B78 = 0x00982B78u;
inline constexpr unsigned bss_00982B9C = 0x00982B9Cu;
inline constexpr unsigned bss_00982BA0 = 0x00982BA0u;
inline constexpr unsigned bss_00982BD8 = 0x00982BD8u;
inline constexpr unsigned bss_00982BDC = 0x00982BDCu;
inline constexpr unsigned bss_00982BE4 = 0x00982BE4u;
inline constexpr unsigned bss_00982BE8 = 0x00982BE8u;
inline constexpr unsigned bss_00982BEC = 0x00982BECu;
inline constexpr unsigned bss_00982BF0 = 0x00982BF0u;
inline constexpr unsigned bss_00982BF4 = 0x00982BF4u;
inline constexpr unsigned bss_00982BF8 = 0x00982BF8u;
inline constexpr unsigned bss_00982C00 = 0x00982C00u;
inline constexpr unsigned bss_00982C08 = 0x00982C08u;
inline constexpr unsigned bss_00982C14 = 0x00982C14u;
inline constexpr unsigned bss_00982C40 = 0x00982C40u;
inline constexpr unsigned bss_00982C74 = 0x00982C74u;
inline constexpr unsigned bss_00982C78 = 0x00982C78u;
inline constexpr unsigned bss_00982C80 = 0x00982C80u;
inline constexpr unsigned bss_00982D10 = 0x00982D10u;
inline constexpr unsigned bss_00982D14 = 0x00982D14u;
inline constexpr unsigned bss_00982D18 = 0x00982D18u;
inline constexpr unsigned bss_00982D24 = 0x00982D24u;
inline constexpr unsigned bss_00982D28 = 0x00982D28u;
inline constexpr unsigned bss_009877CC = 0x009877CCu;
inline constexpr unsigned bss_00987AF0 = 0x00987AF0u;
inline constexpr unsigned bss_00987FC0 = 0x00987FC0u;
inline constexpr unsigned bss_00988574 = 0x00988574u;
inline constexpr unsigned bss_009885C8 = 0x009885C8u;
inline constexpr unsigned bss_009885D0 = 0x009885D0u;
inline constexpr unsigned bss_009885D8 = 0x009885D8u;
inline constexpr unsigned bss_009885E0 = 0x009885E0u;
inline constexpr unsigned bss_00988E04 = 0x00988E04u;
inline constexpr unsigned bss_00988E18 = 0x00988E18u;
inline constexpr unsigned bss_00988E80 = 0x00988E80u;
inline constexpr unsigned bss_00988EC4 = 0x00988EC4u;
inline constexpr unsigned bss_00988ECC = 0x00988ECCu;
inline constexpr unsigned bss_00988F20 = 0x00988F20u;
inline constexpr unsigned bss_00989270 = 0x00989270u;
inline constexpr unsigned bss_00992230 = 0x00992230u;
inline constexpr unsigned bss_00992234 = 0x00992234u;
inline constexpr unsigned bss_00992244 = 0x00992244u;
inline constexpr unsigned bss_0099225C = 0x0099225Cu;
inline constexpr unsigned bss_009922C8 = 0x009922C8u;
inline constexpr unsigned bss_00992718 = 0x00992718u;
inline constexpr unsigned bss_00993390 = 0x00993390u;
inline constexpr unsigned bss_009933A8 = 0x009933A8u;
inline constexpr unsigned bss_009933BC = 0x009933BCu;
inline constexpr unsigned bss_009933D0 = 0x009933D0u;
inline constexpr unsigned bss_009933E0 = 0x009933E0u;
inline constexpr unsigned bss_009933F0 = 0x009933F0u;
inline constexpr unsigned bss_00993CC8 = 0x00993CC8u;
inline constexpr unsigned bss_009A39F4 = 0x009A39F4u;
inline constexpr unsigned bss_009A3A20 = 0x009A3A20u;
inline constexpr unsigned bss_009A3A48 = 0x009A3A48u;
inline constexpr unsigned bss_009A3A64 = 0x009A3A64u;
inline constexpr unsigned bss_009A3A70 = 0x009A3A70u;
inline constexpr unsigned bss_009A3B40 = 0x009A3B40u;
inline constexpr unsigned bss_009A3B44 = 0x009A3B44u;
inline constexpr unsigned bss_009A3B48 = 0x009A3B48u;
inline constexpr unsigned bss_009AB258 = 0x009AB258u;
inline constexpr unsigned bss_009AB25A = 0x009AB25Au;
inline constexpr unsigned bss_009AB470 = 0x009AB470u;
inline constexpr unsigned bss_009AB472 = 0x009AB472u;
inline constexpr unsigned bss_009AE8B0 = 0x009AE8B0u;
inline constexpr unsigned bss_009B0858 = 0x009B0858u;
inline constexpr unsigned bss_009B0894 = 0x009B0894u;
inline constexpr unsigned bss_009B08A8 = 0x009B08A8u;
inline constexpr unsigned bss_009B08B8 = 0x009B08B8u;
inline constexpr unsigned bss_009B08E8 = 0x009B08E8u;
inline constexpr unsigned bss_009B08EC = 0x009B08ECu;
inline constexpr unsigned bss_009B08F0 = 0x009B08F0u;
inline constexpr unsigned bss_009B08F4 = 0x009B08F4u;
inline constexpr unsigned bss_009B0904 = 0x009B0904u;
inline constexpr unsigned bss_009B091C = 0x009B091Cu;
inline constexpr unsigned bss_009B0950 = 0x009B0950u;
inline constexpr unsigned bss_009B0978 = 0x009B0978u;
inline constexpr unsigned bss_009B097C = 0x009B097Cu;
inline constexpr unsigned bss_009B0980 = 0x009B0980u;
inline constexpr unsigned bss_009B0984 = 0x009B0984u;
inline constexpr unsigned bss_009B09A0 = 0x009B09A0u;
inline constexpr unsigned bss_009B09B0 = 0x009B09B0u;
inline constexpr unsigned bss_009B09BC = 0x009B09BCu;
inline constexpr unsigned bss_009B09C4 = 0x009B09C4u;
inline constexpr unsigned bss_009B09C8 = 0x009B09C8u;
inline constexpr unsigned bss_009B09D4 = 0x009B09D4u;
inline constexpr unsigned bss_009B09D8 = 0x009B09D8u;
inline constexpr unsigned bss_009B09E0 = 0x009B09E0u;
inline constexpr unsigned bss_009B09EC = 0x009B09ECu;
inline constexpr unsigned bss_009B09F0 = 0x009B09F0u;
inline constexpr unsigned bss_009B09F4 = 0x009B09F4u;
inline constexpr unsigned bss_009B09FC = 0x009B09FCu;
inline constexpr unsigned bss_009B0A2C = 0x009B0A2Cu;
inline constexpr unsigned bss_009B0A74 = 0x009B0A74u;
inline constexpr unsigned bss_009B0A78 = 0x009B0A78u;
inline constexpr unsigned bss_009B0A7C = 0x009B0A7Cu;
inline constexpr unsigned bss_009B0BC0 = 0x009B0BC0u;
inline constexpr unsigned bss_009B0C60 = 0x009B0C60u;
inline constexpr unsigned bss_009B0C64 = 0x009B0C64u;
inline constexpr unsigned bss_009B0C68 = 0x009B0C68u;
inline constexpr unsigned bss_009B0C70 = 0x009B0C70u;
inline constexpr unsigned bss_009B0C74 = 0x009B0C74u;
inline constexpr unsigned bss_009B0C78 = 0x009B0C78u;
inline constexpr unsigned bss_009B0F90 = 0x009B0F90u;
inline constexpr unsigned bss_009B0FA0 = 0x009B0FA0u;
inline constexpr unsigned bss_009B26A8 = 0x009B26A8u;
inline constexpr unsigned bss_009B27EC = 0x009B27ECu;
inline constexpr unsigned bss_009B2BF4 = 0x009B2BF4u;
inline constexpr unsigned bss_009B2C00 = 0x009B2C00u;
inline constexpr unsigned bss_009B3540 = 0x009B3540u;
inline constexpr unsigned bss_009B3674 = 0x009B3674u;
inline constexpr unsigned bss_009B3830 = 0x009B3830u;
inline constexpr unsigned bss_009B3904 = 0x009B3904u;
inline constexpr unsigned bss_009B3918 = 0x009B3918u;
inline constexpr unsigned bss_009B3A14 = 0x009B3A14u;
inline constexpr unsigned bss_009B40D8 = 0x009B40D8u;
inline constexpr unsigned bss_009B40F8 = 0x009B40F8u;
inline constexpr unsigned bss_009B416C = 0x009B416Cu;
inline constexpr unsigned bss_009B4174 = 0x009B4174u;
inline constexpr unsigned bss_009B41C8 = 0x009B41C8u;
inline constexpr unsigned bss_009B41C9 = 0x009B41C9u;
inline constexpr unsigned bss_009B41EC = 0x009B41ECu;
inline constexpr unsigned bss_009B4220 = 0x009B4220u;
inline constexpr unsigned bss_009B4224 = 0x009B4224u;
inline constexpr unsigned bss_009B4230 = 0x009B4230u;
inline constexpr unsigned bss_009B441C = 0x009B441Cu;
inline constexpr unsigned bss_009B4438 = 0x009B4438u;
inline constexpr unsigned bss_009B4584 = 0x009B4584u;
inline constexpr unsigned bss_009B9E64 = 0x009B9E64u;
inline constexpr unsigned bss_009B9E7C = 0x009B9E7Cu;
inline constexpr unsigned bss_009B9EC0 = 0x009B9EC0u;
inline constexpr unsigned bss_009BDD58 = 0x009BDD58u;
inline constexpr unsigned bss_009C1B54 = 0x009C1B54u;
inline constexpr unsigned bss_009C21F4 = 0x009C21F4u;
inline constexpr unsigned bss_009C2980 = 0x009C2980u;
}  // namespace at

}  // namespace nfs::copy
