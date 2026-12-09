// The objects of the copy of the original's data owned by `net`, by
// name: one `extern` declaration per label, of the type its definition has
// in bss.cpp, data.cpp, rdata.cpp, in `nfs::copy`. Code names an object
// here instead of its address in the original: `::nfs::copy::data_008EB1A8`
// for the whole object read with its own type, `NFS_AT(data_008EB290, 0x14)`
// for its address plus an offset (core/original.h). The definitions include
// this header, so a declaration that drifts from its definition does not
// compile. Written by scratchpad/item3/gen_copy.py.
#pragma once

#include "core/original_data/location.h"
#include "game/thread/event.h"
#include "core/original_data/copy.h"
#include "platform/win32/original_data/objects.h"

namespace nfs::copy {

extern ::nfs::thread::EventStorage bss_009B40B0 __asm__("bss_009B40B0");

extern ::nfs::thread::EventStorage bss_009B40E4 __asm__("bss_009B40E4");

struct OnlineRacerKeyStorage {
    static constexpr int KeyCount = 15;
    uint32_t keys[KeyCount];
    uint32_t reserved;
};
static_assert(offsetof(OnlineRacerKeyStorage, reserved) == 0x3c);
static_assert(sizeof(OnlineRacerKeyStorage) == 0x40);
// Original one-state native hash-guard descriptors.
struct __attribute__((packed)) NativeNetGuardUnwindInfo {
    int32_t next_state; NfsCodePtr action;
    uint32_t magic; int32_t max_state; NfsPtr unwind_map;
    uint32_t try_count; NfsPtr try_map; uint32_t ip_count; NfsPtr ip_map;
};
static_assert(sizeof(NativeNetGuardUnwindInfo) == 36);
static_assert(offsetof(NativeNetGuardUnwindInfo, action) == 4);
static_assert(offsetof(NativeNetGuardUnwindInfo, magic) == 8);
static_assert(offsetof(NativeNetGuardUnwindInfo, unwind_map) == 16);
extern NFS_COPY_READONLY NativeNetGuardUnwindInfo NFS_COPY_NAME(rdata_008CD08C);
extern NFS_COPY_READONLY uint8_t rdata_008CD094[28] __asm__("rdata_008CD094");
extern NFS_COPY_READONLY NativeNetGuardUnwindInfo NFS_COPY_NAME(rdata_008CD0F8);
extern NFS_COPY_READONLY uint8_t rdata_008CD100[28] __asm__("rdata_008CD100");
extern NFS_COPY_READONLY NativeNetGuardUnwindInfo NFS_COPY_NAME(rdata_008D9924);
extern NFS_COPY_READONLY uint8_t rdata_008D992C[28] __asm__("rdata_008D992C");
extern NFS_COPY_READONLY NativeNetGuardUnwindInfo NFS_COPY_NAME(rdata_008DDA00);
extern NFS_COPY_READONLY uint8_t rdata_008DDA08[28] __asm__("rdata_008DDA08");
extern NFS_COPY_READONLY NativeNetGuardUnwindInfo NFS_COPY_NAME(rdata_008DDB04);
extern NFS_COPY_READONLY uint8_t rdata_008DDB0C[28] __asm__("rdata_008DDB0C");
extern NFS_COPY_READONLY NativeNetGuardUnwindInfo NFS_COPY_NAME(rdata_008DF33C);
extern NFS_COPY_READONLY uint8_t rdata_008DF344[28] __asm__("rdata_008DF344");
extern NFS_COPY_READONLY NativeNetGuardUnwindInfo NFS_COPY_NAME(rdata_008DF3A8);
extern NFS_COPY_READONLY uint8_t rdata_008DF3B0[28] __asm__("rdata_008DF3B0");
extern NFS_COPY_READONLY NativeNetGuardUnwindInfo NFS_COPY_NAME(rdata_008DF3F0);
extern NFS_COPY_READONLY uint8_t rdata_008DF3F8[28] __asm__("rdata_008DF3F8");
extern NFS_COPY_READONLY NativeNetGuardUnwindInfo NFS_COPY_NAME(rdata_008DF4FC);
extern NFS_COPY_READONLY uint8_t rdata_008DF504[28] __asm__("rdata_008DF504");
extern NFS_COPY_READONLY NativeNetGuardUnwindInfo NFS_COPY_NAME(rdata_008DF568);
extern NFS_COPY_READONLY uint8_t rdata_008DF570[28] __asm__("rdata_008DF570");
extern NFS_COPY_READONLY NativeNetGuardUnwindInfo NFS_COPY_NAME(rdata_008E1C10);
extern NFS_COPY_READONLY uint8_t rdata_008E1C18[28] __asm__("rdata_008E1C18");
extern NFS_COPY_READONLY NativeNetGuardUnwindInfo NFS_COPY_NAME(rdata_008E1C58);
extern NFS_COPY_READONLY uint8_t rdata_008E1C60[28] __asm__("rdata_008E1C60");
extern NFS_COPY_READONLY NativeNetGuardUnwindInfo NFS_COPY_NAME(rdata_008E435C);
extern NFS_COPY_READONLY uint8_t rdata_008E4364[28] __asm__("rdata_008E4364");
extern NFS_COPY_READONLY NativeNetGuardUnwindInfo NFS_COPY_NAME(rdata_008E43A4);
extern NFS_COPY_READONLY uint8_t rdata_008E43AC[28] __asm__("rdata_008E43AC");
extern NFS_COPY_READONLY NativeNetGuardUnwindInfo NFS_COPY_NAME(rdata_008E43EC);
extern NFS_COPY_READONLY uint8_t rdata_008E43F4[28] __asm__("rdata_008E43F4");
extern NFS_COPY_READONLY NativeNetGuardUnwindInfo NFS_COPY_NAME(rdata_008E4594);
extern NFS_COPY_READONLY uint8_t rdata_008E459C[28] __asm__("rdata_008E459C");
extern NFS_COPY_READONLY NativeNetGuardUnwindInfo NFS_COPY_NAME(rdata_008CD0B0);
extern NFS_COPY_READONLY uint8_t rdata_008CD0B8[28] __asm__("rdata_008CD0B8");
extern NFS_COPY_READONLY NativeNetGuardUnwindInfo NFS_COPY_NAME(rdata_008CD11C);
extern NFS_COPY_READONLY uint8_t rdata_008CD124[28] __asm__("rdata_008CD124");
extern NFS_COPY_READONLY NativeNetGuardUnwindInfo NFS_COPY_NAME(rdata_008D9948);
extern NFS_COPY_READONLY uint8_t rdata_008D9950[28] __asm__("rdata_008D9950");
extern NFS_COPY_READONLY NativeNetGuardUnwindInfo NFS_COPY_NAME(rdata_008DDA24);
extern NFS_COPY_READONLY uint8_t rdata_008DDA2C[28] __asm__("rdata_008DDA2C");
extern NFS_COPY_READONLY NativeNetGuardUnwindInfo NFS_COPY_NAME(rdata_008DDB28);
extern NFS_COPY_READONLY uint8_t rdata_008DDB30[28] __asm__("rdata_008DDB30");
extern NFS_COPY_READONLY NativeNetGuardUnwindInfo NFS_COPY_NAME(rdata_008DF360);
extern NFS_COPY_READONLY uint8_t rdata_008DF368[28] __asm__("rdata_008DF368");
extern NFS_COPY_READONLY NativeNetGuardUnwindInfo NFS_COPY_NAME(rdata_008DF3CC);
extern NFS_COPY_READONLY uint8_t rdata_008DF3D4[28] __asm__("rdata_008DF3D4");
extern NFS_COPY_READONLY NativeNetGuardUnwindInfo NFS_COPY_NAME(rdata_008DF414);
extern NFS_COPY_READONLY uint8_t rdata_008DF41C[28] __asm__("rdata_008DF41C");
extern NFS_COPY_READONLY NativeNetGuardUnwindInfo NFS_COPY_NAME(rdata_008DF520);
extern NFS_COPY_READONLY uint8_t rdata_008DF528[28] __asm__("rdata_008DF528");
extern NFS_COPY_READONLY NativeNetGuardUnwindInfo NFS_COPY_NAME(rdata_008DF58C);
extern NFS_COPY_READONLY uint8_t rdata_008DF594[28] __asm__("rdata_008DF594");
extern NFS_COPY_READONLY NativeNetGuardUnwindInfo NFS_COPY_NAME(rdata_008E1C34);
extern NFS_COPY_READONLY uint8_t rdata_008E1C3C[28] __asm__("rdata_008E1C3C");
extern NFS_COPY_READONLY NativeNetGuardUnwindInfo NFS_COPY_NAME(rdata_008E1C7C);
extern NFS_COPY_READONLY uint8_t rdata_008E1C84[28] __asm__("rdata_008E1C84");
extern NFS_COPY_READONLY NativeNetGuardUnwindInfo NFS_COPY_NAME(rdata_008E4380);
extern NFS_COPY_READONLY uint8_t rdata_008E4388[28] __asm__("rdata_008E4388");
extern NFS_COPY_READONLY NativeNetGuardUnwindInfo NFS_COPY_NAME(rdata_008E43C8);
extern NFS_COPY_READONLY uint8_t rdata_008E43D0[28] __asm__("rdata_008E43D0");
extern NFS_COPY_READONLY NativeNetGuardUnwindInfo NFS_COPY_NAME(rdata_008E4410);
extern NFS_COPY_READONLY uint8_t rdata_008E4418[28] __asm__("rdata_008E4418");
extern NFS_COPY_READONLY NativeNetGuardUnwindInfo NFS_COPY_NAME(rdata_008E45B8);
extern NFS_COPY_READONLY uint8_t rdata_008E45C0[28] __asm__("rdata_008E45C0");


struct __attribute__((packed)) Bss_00913C14 {
    uint32_t field_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Bss_00920478 {
    uint32_t field_00;
    uint8_t unk_04[12];
};
struct __attribute__((packed)) Bss_0092C6D8 {
    uint32_t field_00;
    uint8_t unk_04[8];
};
struct __attribute__((packed)) Bss_009B3A90 {
    uint32_t field_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Bss_009B40EC {
    uint32_t unk_00;
    uint32_t unk_04;
    uint32_t unk_08;
};
struct __attribute__((packed)) Bss_009B41CC {
    uint32_t unk_00;
    uint8_t unk_04[28];
};
struct __attribute__((packed)) Bss_009B41F0 {
    uint32_t unk_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Bss_009B41F8 {
    uint16_t unk_00;
    uint8_t unk_02[2];
};
struct __attribute__((packed)) Bss_009B4228 {
    uint32_t unk_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Bss_009B4234 {
    uint32_t unk_00;
    NfsCriticalSection32 critical_section;
};
struct __attribute__((packed)) Bss_009B42B8 {
    uint32_t unk_00;
    NfsCriticalSection32 critical_section;
};
struct __attribute__((packed)) Bss_009B42D8 {
    char name[300];
    int32_t bit_count;
    int32_t low;
    int32_t high;
    int32_t high_plus_one;
    int32_t low_minus_one;
    uint8_t initialized;
    uint8_t unk_141[3];
};
struct __attribute__((packed)) Bss_009B4440 {
    char name[300];
    int32_t bit_count;
    int32_t low;
    int32_t high;
    int32_t high_plus_one;
    int32_t low_minus_one;
    uint8_t initialized;
    uint8_t unk_141[3];
};
struct __attribute__((packed)) Bss_009B45A8 {
    char name[300];
    int32_t bit_count;
    int32_t low;
    int32_t high;
    int32_t high_plus_one;
    int32_t low_minus_one;
    uint8_t initialized;
    uint8_t unk_141[3];
};
struct __attribute__((packed)) Bss_009B46EC {
    uint32_t unk_00;
    NfsCriticalSection32 critical_section;
};
struct __attribute__((packed)) Bss_009B4708 {
    char value[64];
};
struct __attribute__((packed)) Bss_009B474C {
    char value[16];
};
struct __attribute__((packed)) Bss_009B475C_00 {
    char value[16];
};
static_assert(offsetof(Bss_009B475C_00, value) == 0x00);
static_assert(sizeof(Bss_009B475C_00) == 0x10);
using Bss_009B475C = Bss_009B475C_00[4];
struct __attribute__((packed)) Bss_009B479C {
    uint32_t unk_00;
    uint8_t unk_04[1020];
};
struct __attribute__((packed)) Bss_009B4BA0 {
    uint32_t unk_00;
    uint8_t unk_04[60];
};
struct __attribute__((packed)) Bss_009B4BE0 {
    char value[32];
    uint8_t unk_20[8];
};
// 791DB0 passes flags=0; 6547A0 may add the negative sign flag.
// 6541B0 uses fixed templates and drops the last scratch character before
// prepending a sign because the caller leaves flag bit 0x08 clear.
// The isolated timer writer emits at most eight characters plus NUL. Its
// caller can pass the text through locale copying that scans to the existing
// NUL, so only the writer's prefix is typed here; the physical 0x20-byte owner
// remains intact and no whole-buffer capacity is inferred.
struct __attribute__((packed)) Bss_009B558C {
    char text_prefix[9];
    uint8_t unk_09[23];
};

static_assert(offsetof(Bss_009B558C, text_prefix) == 0);
static_assert(offsetof(Bss_009B558C, unk_09) == 0x09);
static_assert(sizeof(Bss_009B558C) == 0x20);
struct __attribute__((packed)) Bss_009B55AC {
    char text_prefix[9];
    uint8_t unk_09[27];
    uint32_t unk_24;
    uint8_t unk_28[28];
    uint32_t unk_44;
    uint32_t unk_48;
    uint8_t unk_4C;
    uint8_t unk_4D[31];
    uint32_t unk_6C;
    uint8_t unk_70;
    uint8_t unk_71[31];
    uint32_t unk_90;
    uint32_t unk_94;
};

static_assert(offsetof(Bss_009B55AC, text_prefix) == 0);
static_assert(offsetof(Bss_009B55AC, unk_09) == 0x09);
static_assert(offsetof(Bss_009B55AC, unk_24) == 0x24);
static_assert(sizeof(Bss_009B55AC) == 0x98);
struct __attribute__((packed)) Bss_009B5648 {
    uint32_t unk_00;
    uint8_t unk_04[12];
};
struct __attribute__((packed)) Bss_009B5658 {
    uint32_t unk_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Bss_009B57D8_00 {
    NfsPtr field_00;
    NfsPtr field_04;
};
struct __attribute__((packed)) Bss_009B57D8 {
    Bss_009B57D8_00 field_00[6];
    Bss_009B57D8_00 field_30;
    NfsPtr field_38;
    NfsPtr field_3C;
    NfsPtr field_40;
    NfsPtr field_44;
    NfsPtr field_48;
    uint8_t field_4C;
    uint8_t field_4D;
    uint8_t field_4E;
    uint8_t unk_4F[0x21];
    uint8_t field_70;
    uint8_t field_71;
    uint8_t unk_72[2];
};
struct __attribute__((packed)) PersonaEntryCopy {
    uint32_t field_00[5];
    uint32_t field_14[7];
};
struct __attribute__((packed)) PersonaBlockCopy {
    uint32_t field_00[8];
    PersonaEntryCopy field_20[3];
};
struct __attribute__((packed)) Bss_009B5850 {
    NfsPtr field_00;
    NfsPtr field_04;
    uint8_t field_08;
    uint8_t unk_09[15];
    PersonaBlockCopy field_18;
    PersonaBlockCopy field_C8;
    PersonaBlockCopy field_178;
    uint32_t field_228;
    uint8_t field_22C;
    uint8_t unk_22D[3];
    NfsPtr field_230;
    int32_t field_234;
    uint32_t field_238;
    uint32_t field_23C;
};
static_assert(sizeof(PersonaEntryCopy) == 0x30);
static_assert(sizeof(PersonaBlockCopy) == 0xb0);
static_assert(offsetof(Bss_009B5850, field_18) == 0x18);
static_assert(offsetof(Bss_009B5850, field_C8) == 0xc8);
static_assert(offsetof(Bss_009B5850, field_178) == 0x178);
static_assert(sizeof(Bss_009B57D8) == 0x74);
static_assert(offsetof(Bss_009B57D8, field_30) == 0x30);
static_assert(offsetof(Bss_009B57D8, field_38) == 0x38);
static_assert(offsetof(Bss_009B57D8, field_4E) == 0x4E);
static_assert(offsetof(Bss_009B57D8, field_70) == 0x70);
static_assert(sizeof(Bss_009B5850) == 0x240);
static_assert(offsetof(Bss_009B5850, field_228) == 0x228);
static_assert(offsetof(Bss_009B5850, field_230) == 0x230);
static_assert(offsetof(Bss_009B5850, field_23C) == 0x23C);
struct __attribute__((packed)) Bss_009B5AA8 {
    uint32_t unk_00;
    uint8_t unk_04[4];
    uint32_t unk_08;
    uint8_t unk_0C[14316];
    uint32_t unk_37F8[4];
};
struct __attribute__((packed)) Bss_009B93F0 {
    uint8_t unk_00;
    uint8_t unk_01[35];
};
struct __attribute__((packed)) Bss_009B9690 {
    uint32_t unk_00;
    uint32_t unk_04;
};
struct __attribute__((packed)) Bss_009B9698 {
    uint32_t field_00;
    uint8_t unk_04;
    uint8_t unk_05;
    uint8_t unk_06[50];
    char field_38;
    uint8_t unk_39[299];
    uint32_t field_164;
    uint32_t unk_168;
    int32_t field_16C;
    uint8_t unk_170[156];
    int32_t field_20C;
    uint8_t unk_210[8];
    char field_218;
    uint8_t unk_219[0x45B];
};
static_assert(sizeof(Bss_009B9698) == 0x674);
static_assert(offsetof(Bss_009B9698, field_38) == 0x38);
static_assert(offsetof(Bss_009B9698, field_164) == 0x164);
static_assert(offsetof(Bss_009B9698, field_16C) == 0x16C);
static_assert(offsetof(Bss_009B9698, field_20C) == 0x20C);
static_assert(offsetof(Bss_009B9698, field_218) == 0x218);
struct __attribute__((packed)) Bss_009B9D14 {
    NfsPtr field_00;
    NfsPtr field_04;
    NfsPtr field_08;
    uint32_t field_0C;
    uint8_t field_10;
    uint8_t unk_11[3];
};
static_assert(sizeof(Bss_009B9D14) == 0x14);
static_assert(offsetof(Bss_009B9D14, field_04) == 4);
static_assert(offsetof(Bss_009B9D14, field_08) == 8);
static_assert(offsetof(Bss_009B9D14, field_10) == 0x10);
struct __attribute__((packed)) Bss_009B9D28 {
    uint8_t field_00;
    uint8_t unk_01[3];
};
struct __attribute__((packed)) Bss_009B9D48 {
    uint32_t unk_00;
    uint8_t unk_04[4];
};
using FragmentRingHeads = NfsPtr[4];
struct SecondaryFragmentRingHeads {
    FragmentRingHeads heads;
    uint8_t reserved[4];
};
static_assert(sizeof(FragmentRingHeads) == 0x10);
static_assert(offsetof(SecondaryFragmentRingHeads, reserved) == 0x10);
static_assert(sizeof(SecondaryFragmentRingHeads) == 0x14);
struct __attribute__((packed)) Bss_009BB428 {
    NfsPtr field_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Bss_009C3628 {
    uint32_t unk_00;
    uint32_t unk_04;
    uint8_t unk_08[16];
};
struct __attribute__((packed)) Bss_009C3710 {
    uint32_t unk_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Bss_009C3878 {
    uint32_t unk_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Bss_009C3880 {
    uint32_t field_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Bss_009C3CD8 {
    uint32_t unk_00;
    uint32_t field_04;
    uint32_t unk_08;
    uint8_t unk_0C[24];
};
struct __attribute__((packed)) Bss_009C3D00 {
    uint32_t unk_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Bss_009C3D08 {
    uint32_t unk_00;
    uint8_t unk_04[252];
    uint8_t unk_100;
    uint8_t unk_101[3];
    uint32_t unk_104;
};
struct __attribute__((packed)) Bss_009C3E20 {
    uint32_t unk_00;
    uint8_t unk_04[36];
};
struct __attribute__((packed)) Bss_009C4F78 {
    uint32_t unk_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Data_00905DC4 {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Data_00905DD0 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Data_00905E19 {
    uint8_t unk_00;
    uint8_t unk_01[2];
    uint8_t unk_03[4];
};
struct __attribute__((packed)) Group_00905E18 {
    uint8_t data_00905E18;
    Data_00905E19 data_00905E19;
};
struct __attribute__((packed)) Data_0090D2D0 {
    char field_00[66];
    uint8_t unk_42[2];
};
using Data_0090D360 = uint32_t[4];
using Data_0090D370 = NfsPtr[7];
struct __attribute__((packed)) Data_0090D38C {
    NfsPtr field_00[6];
    uint32_t unk_18[4];
    NfsPtr field_28[9];
};
using Data_0090D4D0 = uint32_t[4];
using Data_0090D4F0 = NfsPtr[2];
struct __attribute__((packed)) Rdata_00896840 {
    char field_00[13];
    uint8_t unk_0D[3];
};
using Rdata_00896850 = char[16];
struct __attribute__((packed)) Rdata_00896878 {
    char field_00[14];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_00896888 {
    char field_00[17];
    uint8_t unk_11[3];
};
struct __attribute__((packed)) Rdata_008A6750 {
    char field_00[17];
    uint8_t unk_11[3];
};
struct __attribute__((packed)) Rdata_008A6764 {
    char field_00[14];
    uint8_t unk_0E[1];
    uint8_t field_0F;
};
using Rdata_008A8020 = uint32_t[16];
struct __attribute__((packed)) Rdata_008A9490 {
    char field_00[14];
    uint8_t unk_0E[2];
};
using Rdata_008A94D0 = char[20];
struct __attribute__((packed)) Rdata_008AB128 {
    char field_00[14];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_008AB138 {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_008AB160 {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_008AB170 {
    char field_00[14];
    uint8_t unk_0E[2];
};
using Rdata_008AB198 = char[20];
struct __attribute__((packed)) Rdata_008AB1AC {
    char field_00[25];
    uint8_t unk_19[3];
};
using Rdata_008B0418 = char[20];
using Rdata_008B042C = char[16];
using Rdata_008B0454 = char[16];
using Rdata_008B0464 = char[16];
using Rdata_008B2BE0 = uint32_t[11];
struct __attribute__((packed)) Rdata_008B2F20 {
    float field_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Rdata_008B45A4 {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_008B45B4 {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_008B45C4 {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_008B45D4 {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_008B45E4 {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_008B45F4 {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_008B4604 {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_008B4614 {
    char field_00[18];
    uint8_t unk_12[2];
};
struct __attribute__((packed)) Rdata_008B4628 {
    char field_00[17];
    uint8_t unk_11[3];
};
struct __attribute__((packed)) Rdata_008B463C {
    char field_00[19];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_008B4650 {
    char field_00[22];
    uint8_t unk_16[2];
};
struct __attribute__((packed)) Rdata_008B4668 {
    char field_00[15];
    uint8_t unk_0F[1];
};
using Rdata_008B4678 = char[16];
struct __attribute__((packed)) Rdata_008B4688 {
    char field_00[18];
    uint8_t unk_12[2];
};
struct __attribute__((packed)) Rdata_008B469C {
    char field_00[19];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_008B46B0 {
    char field_00[19];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_008B46C4 {
    char field_00[19];
    uint8_t unk_13[1];
};
using Rdata_008B47F0 = char[28];
struct __attribute__((packed)) Rdata_008B4824 {
    char field_00[22];
    uint8_t unk_16[2];
};
using Rdata_008B4B34 = char[16];
struct __attribute__((packed)) Rdata_008B4B44 {
    char field_00[11];
    uint8_t unk_0B[1];
};
using Rdata_008B4B50 = char[12];
struct __attribute__((packed)) Rdata_008B4B5C {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_008B5B4C {
    char field_00[17];
    uint8_t unk_11[3];
};
struct __attribute__((packed)) Rdata_008B5B78 {
    char field_00[19];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_008B6888 {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_008B6890 {
    char field_00[14];
    uint8_t unk_0E[2];
    NfsCodePtr field_10;
    char onlineProductName[4];
};
static_assert(offsetof(Rdata_008B6890, field_10) == 0x10);
static_assert(offsetof(Rdata_008B6890, onlineProductName) == 0x14);
static_assert(sizeof(Rdata_008B6890) == 0x18);
struct __attribute__((packed)) Rdata_008B68A8 {
    char onlineReleaseYear[5];
    uint8_t unk_05[3];
    char onlinePlatformName[4];
};
static_assert(offsetof(Rdata_008B68A8, onlinePlatformName) == 0x08);
static_assert(sizeof(Rdata_008B68A8) == 0x0c);
struct __attribute__((packed)) Rdata_008B68B4 {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_008B68BC {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_008B68C4 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008B6A04 {
    char field_00[19];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_008B6A18 {
    char field_00[18];
    uint8_t unk_12[2];
};
using Rdata_008B6A2C = char[16];
using Rdata_008B6A3C = char[20];
struct __attribute__((packed)) Rdata_008B6A50 {
    char field_00[22];
    uint8_t unk_16[2];
};
struct __attribute__((packed)) Rdata_008B6A68 {
    char field_00[22];
    uint8_t unk_16[2];
};
using Rdata_008B6A80 = char[20];
using Rdata_008B6A94 = char[20];
struct __attribute__((packed)) Rdata_008B6AA8 {
    char field_00[19];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_008B6ABC {
    char field_00[18];
    uint8_t unk_12[2];
};
struct __attribute__((packed)) Rdata_008B6AD0 {
    char field_00[22];
    uint8_t unk_16[2];
};
using Rdata_008B6AE8 = char[16];
using Rdata_008B6AF8 = char[20];
struct __attribute__((packed)) Rdata_008B6B0C {
    char field_00[22];
    uint8_t unk_16[2];
};
using Rdata_008B6B24 = char[20];
using Rdata_008B6B38 = char[20];
struct __attribute__((packed)) Rdata_008B6B4C {
    char field_00[23];
    uint8_t unk_17[1];
};
struct __attribute__((packed)) Rdata_008B6B64 {
    char field_00[21];
    uint8_t unk_15[3];
};
struct __attribute__((packed)) Rdata_008B6B7C {
    char field_00[17];
    uint8_t unk_11[3];
};
struct __attribute__((packed)) Rdata_008B6B90 {
    char field_00[22];
    uint8_t unk_16[2];
};
struct __attribute__((packed)) Rdata_008B6BA8 {
    char field_00[22];
    uint8_t unk_16[2];
};
using Rdata_008B6BC0 = char[20];
using Rdata_008B6BD4 = char[20];
using Rdata_008B6BE8 = char[20];
struct __attribute__((packed)) Rdata_008B6BFC {
    char field_00[22];
    uint8_t unk_16[2];
};
struct __attribute__((packed)) Rdata_008B6C14 {
    char field_00[23];
    uint8_t unk_17[1];
};
struct __attribute__((packed)) Rdata_008B6C2C {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_008B6C3C {
    char field_00[26];
    uint8_t unk_1A[2];
};
struct __attribute__((packed)) Rdata_008B6C58 {
    char field_00[19];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_008B6C6C {
    char field_00[17];
    uint8_t unk_11[3];
};
using Rdata_008B6C80 = char[24];
struct __attribute__((packed)) Rdata_008B6C98 {
    char field_00[17];
    uint8_t unk_11[3];
};
struct __attribute__((packed)) Rdata_008B6CAC {
    char field_00[7];
    uint8_t unk_07[1];
    uint8_t field_08;
    uint8_t field_09;
    uint8_t unk_0A[2];
    uint8_t field_0C;
    uint8_t field_0D;
    uint8_t unk_0E[2];
    uint8_t field_10;
    uint8_t field_11;
    uint8_t unk_12[2];
    uint8_t field_14;
    uint8_t field_15;
    uint8_t unk_16[2];
};
struct __attribute__((packed)) Rdata_008B6CC4 {
    char field_00[19];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_008B6CD8 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008B6CE0 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008B6CE8 {
    char field_00[17];
    uint8_t unk_11[3];
    NfsCodePtr field_14;
};
struct __attribute__((packed)) Rdata_008B6D00 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008B6D08 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008B6D10 {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_008B6D18 {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_008B6D24 {
    char field_00[5];
    uint8_t unk_05[3];
    uint8_t field_08;
    uint8_t field_09;
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_008B6D30 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008B6D38 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008B6D40 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008B6D74 {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_008B6D7C {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_008B6D84 {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_008B6D8C {
    char field_00[5];
    uint8_t unk_05[3];
    uint8_t field_08;
    uint8_t field_09;
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_008B6D98 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008B6DA0 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008B6DA8 {
    char field_00[9];
    uint8_t unk_09[3];
};
using Rdata_008B6DB4 = char[12];
struct __attribute__((packed)) Rdata_008B6DC0 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008B6DC8 {
    char field_00[9];
    uint8_t unk_09[3];
    uint8_t field_0C;
    uint8_t field_0D;
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_008B6DD8 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008B6DE0 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008B6DE8 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008B6DF0 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008B6DF8 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008B6E00 {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_008B6E10 {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_008B6E18 {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_008B6E20 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008B6E28 {
    char field_00[17];
    uint8_t unk_11[3];
};
struct __attribute__((packed)) Rdata_008B6E3C {
    char field_00[19];
    uint8_t unk_13[1];
};
using Rdata_008B6E50 = char[20];
struct __attribute__((packed)) Rdata_008B6E64 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008B6E6C {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008B6E74 {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_008B6E7C {
    char field_00[6];
    uint8_t unk_06[2];
    uint32_t unk_08;
};
using Rdata_008B6E88 = char[8];
struct __attribute__((packed)) Rdata_008B6E90 {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_008B6E9C {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_008B6EA8 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008B6EB0 {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_008B6EB8 {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_008B6ECC {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_008B6ED4 {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_008B6EDC {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008B6EE4 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008B6EEC {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008B6EF4 {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_008B6F04 {
    char field_00[5];
    uint8_t unk_05[3];
    uint8_t field_08;
    uint8_t unk_09;
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_008B6F10 {
    char field_00[35];
    uint8_t unk_23[1];
};
using Rdata_008B6F34 = char[32];
struct __attribute__((packed)) Rdata_008B6F54 {
    char field_00[33];
    uint8_t unk_21[3];
};
struct __attribute__((packed)) Rdata_008B6F78 {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_008B6F80 {
    char field_00[25];
    uint8_t unk_19[3];
};
struct __attribute__((packed)) Rdata_008B6F9C {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_008B6FA8 {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_008B6FB0 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008B6FB8 {
    char field_00[6];
    uint8_t unk_06[2];
    uint8_t field_08;
    uint8_t field_09;
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_008B6FC4 {
    char field_00[9];
    uint8_t unk_09[3];
    uint8_t field_0C;
    uint8_t field_0D;
    uint8_t unk_0E[2];
    uint8_t field_10;
    uint8_t field_11;
    uint8_t unk_12[2];
    uint8_t field_14;
    uint8_t field_15;
    uint8_t unk_16[2];
    uint8_t field_18;
    uint8_t field_19;
    uint8_t unk_1A[2];
};
struct __attribute__((packed)) Rdata_008B6FE0 {
    char field_00[8];
    uint8_t field_08;
    uint8_t unk_09;
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_008B6FEC {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_008B6FF8 {
    char field_00[55];
    uint8_t unk_37[1];
};
struct __attribute__((packed)) Rdata_008B7030 {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_008B7038 {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_008B7040 {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_008B7048 {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_008B7054 {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_008B705C {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_008B7064 {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_008B706C {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_008B7074 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008B707C {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008B7084 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008B708C {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008B70C8 {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_008B70D8 {
    char field_00[11];
    uint8_t unk_0B[1];
    uint32_t unk_0C;
};
struct __attribute__((packed)) Rdata_008B70E8 {
    char field_00[9];
    uint8_t unk_09[3];
};
using Rdata_008B70F4 = char[12];
struct __attribute__((packed)) Rdata_008B7100 {
    char field_00[7];
    uint8_t unk_07[1];
    uint8_t field_08;
    uint8_t unk_09;
    uint8_t unk_0A[2];
    uint8_t field_0C;
    uint8_t unk_0D;
    uint8_t unk_0E[2];
};
using Rdata_008B7110 = char[8];
struct __attribute__((packed)) Rdata_008B7118 {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_008B7124 {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_008B7130 {
    char field_00[5];
    uint8_t unk_05[3];
};
using Rdata_008B7138 = char[24];
struct __attribute__((packed)) Rdata_008B7150 {
    char field_00[23];
    uint8_t unk_17[1];
    uint32_t unk_18[6];
};
struct __attribute__((packed)) Rdata_008B9128 {
    char field_00[37];
    uint8_t unk_25[3];
    uint32_t unk_28;
};
struct __attribute__((packed)) Rdata_008C24F8 {
    char field_00[9];
    uint8_t unk_09[3];
    uint32_t unk_0C;
    uint32_t unk_10;
    uint32_t unk_14;
};
struct __attribute__((packed)) Rdata_008C6254 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008C625C {
    char field_00[5];
    uint8_t unk_05[3];
    uint8_t field_08;
    uint8_t field_09;
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_008C6268 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008C6270 {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_008C627C {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_008C6284 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008C628C {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008C6294 {
    char field_00[37];
    uint8_t unk_25[3];
};
struct __attribute__((packed)) Rdata_008C62BC {
    char field_00[46];
    uint8_t unk_2E;
    uint8_t unk_2F;
};
struct __attribute__((packed)) Rdata_008C62EC {
    char field_00[8];
    uint8_t unk_08[4];
};
using Rdata_008C6730 = uint32_t[2][12];
struct __attribute__((packed)) Rdata_008C6790 {
    char field_00[22];
    uint8_t unk_16[2];
};
struct __attribute__((packed)) Rdata_008C67A8 {
    char field_00[33];
    uint8_t unk_21[3];
};
struct __attribute__((packed)) Rdata_008C67E4 {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_008C67FC {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008C6804 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008C680C {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008C6814 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008C681C {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008C6824 {
    char field_00[59];
    uint8_t unk_3B[1];
};
struct __attribute__((packed)) Rdata_008C6860 {
    char field_00[7];
    uint8_t unk_07[1];
};
using Rdata_008C6868 = char[24];
struct __attribute__((packed)) Rdata_008C6880 {
    char field_00[14];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_008C6890 {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_008C68A0 {
    char field_00[22];
    uint8_t unk_16[2];
};
struct __attribute__((packed)) Rdata_008C68B8 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008C68C0 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008C68C8 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008C68D0 {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_008C68D8 {
    char field_00[12];
    uint8_t unk_0C[4];
};
struct __attribute__((packed)) Rdata_008C68E8 {
    char field_00[99];
    uint8_t unk_63[1];
};
struct __attribute__((packed)) Rdata_008C694C {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_008C6954 {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_008C695C {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_008C6968 {
    char field_00[10];
    uint8_t unk_0A[2];
};
using Rdata_008C6974 = char[12];
using Rdata_008C6980 = char[8];
using Rdata_008C6988 = char[12];
struct __attribute__((packed)) Rdata_008C6994 {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_008C699C {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_008C69A4 {
    char field_00[5];
    uint8_t unk_05[3];
    uint8_t field_08;
    uint8_t unk_09;
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_008C69B0 {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_008C69B8 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008C69C0 {
    char field_00[11];
    uint8_t unk_0B[1];
    uint8_t field_0C;
    uint8_t unk_0D;
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_008C6A30 {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_008C6A40 {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_008C6A48 {
    char field_00[6];
    uint8_t unk_06[2];
    uint32_t unk_08;
};
struct __attribute__((packed)) Rdata_008C6A54 {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_008C6A5C {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_008C6A64 {
    char field_00[6];
    uint8_t unk_06[2];
    uint32_t unk_08;
};
struct __attribute__((packed)) Rdata_008C6A70 {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_008C6A78 {
    char field_00[6];
    uint8_t unk_06[2];
};
using Rdata_008C6A80 = char[8];
struct __attribute__((packed)) Rdata_008C6A88 {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_008C6A90 {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_008C6A98 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008C6AA0 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008C6AA8 {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_008C6AB0 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008C6AB8 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008C6AC0 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008C6AC8 {
    char field_00[49];
    uint8_t unk_31[3];
};
struct __attribute__((packed)) Rdata_008C6AFC {
    char field_00[49];
    uint8_t unk_31[3];
    uint8_t unk_34;
    uint8_t field_35;
    uint8_t unk_36;
    uint8_t unk_37;
};
struct __attribute__((packed)) Rdata_008C6B34 {
    char field_00[9];
    uint8_t unk_09[3];
};
using Rdata_008C6B40 = char[8];
struct __attribute__((packed)) Rdata_008C6B48 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008C6B6C {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008C6B74 {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_008C6B80 {
    char field_00[8];
    uint8_t field_08;
    uint8_t unk_09;
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_008C6B8C {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008C6B94 {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_008C6B9C {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_008C6BA8 {
    char field_00[13];
    uint8_t unk_0D[3];
    uint32_t unk_10;
};
struct __attribute__((packed)) Rdata_008C6BBC {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008C6BC4 {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_008C6BCC {
    char field_00[9];
    uint8_t unk_09[3];
};
using Rdata_008C6BD8 = char[12];
struct __attribute__((packed)) Rdata_008C6BE4 {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_008C6BEE {
    uint8_t unk_00;
    uint8_t unk_01[1];
};
struct __attribute__((packed)) Group_008C6BEC {
    uint16_t rdata_008C6BEC;
    Rdata_008C6BEE rdata_008C6BEE;
};
struct __attribute__((packed)) Rdata_008C6BF0 {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_008C6BF8 {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_008C6C04 {
    char field_00[5];
    uint8_t unk_05[3];
};
using Rdata_008C6C0C = char[12];
using Rdata_008C6C18 = char[12];
struct __attribute__((packed)) Rdata_008C6C24 {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_008C6C30 {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_008C6C3C {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_008C6C48 {
    char field_00[6];
    uint8_t unk_06[2];
};
using Rdata_008C6C50 = char[8];
struct __attribute__((packed)) Rdata_008C6C58 {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_008C6C64 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008C6C6C {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_008C6C78 {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_008C6C84 {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_008C6C90 {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_008C6C9C {
    char field_00[10];
    uint8_t unk_0A[2];
};
using Rdata_008C6CA8 = char[8];
struct __attribute__((packed)) Rdata_008C6CB0 {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_008C6CB8 {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_008C6CC4 {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_008C6CD4 {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_008C6CE4 {
    char field_00[13];
    uint8_t unk_0D[3];
    uint8_t field_10;
    uint8_t field_11;
    uint8_t unk_12[2];
    uint8_t field_14;
    uint8_t unk_15;
    uint8_t unk_16[2];
    uint8_t field_18;
    uint8_t unk_19;
    uint8_t unk_1A[2];
    uint8_t field_1C;
    uint8_t unk_1D;
    uint8_t unk_1E[2];
    uint8_t field_20;
    uint8_t unk_21;
    uint8_t unk_22[2];
};
struct __attribute__((packed)) Rdata_008C6D08 {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_008C6D14 {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_008C6D24 {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_008C6D30 {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_008C6D38 {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_008C6D44 {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_008C6D50 {
    char field_00[9];
    uint8_t unk_09[3];
};
using Rdata_008C6D5C = char[8];
using Rdata_008C6D64 = char[8];
struct __attribute__((packed)) Rdata_008C6D6C {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_008C6D74 {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_008C6D7C {
    char field_00[5];
    uint8_t unk_05[3];
};
using Rdata_008C6D84 = char[8];
struct __attribute__((packed)) Rdata_008C6D8C {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008C6D94 {
    char field_00[5];
    uint8_t unk_05[3];
    uint32_t unk_08;
    uint32_t unk_0C;
    uint8_t field_10;
    uint8_t unk_11;
    uint8_t unk_12[2];
    uint8_t field_14;
    uint8_t unk_15;
    uint8_t unk_16[2];
    uint8_t field_18;
    uint8_t unk_19;
    uint8_t unk_1A[2];
    uint8_t field_1C;
    uint8_t unk_1D;
    uint8_t unk_1E[2];
    uint8_t field_20;
    uint8_t unk_21;
    uint8_t unk_22[2];
    uint8_t field_24;
    uint8_t unk_25;
    uint8_t unk_26[2];
    uint8_t field_28;
    uint8_t unk_29;
    uint8_t unk_2A[2];
    uint8_t field_2C;
    uint8_t unk_2D;
    uint8_t unk_2E[2];
};
struct __attribute__((packed)) Rdata_008C6DC4 {
    char field_00[5];
    uint8_t unk_05[3];
    uint8_t field_08;
    uint8_t unk_09;
    uint8_t unk_0A[2];
    uint8_t field_0C;
    uint8_t unk_0D;
    uint8_t unk_0E[2];
    uint8_t field_10;
    uint8_t unk_11;
    uint8_t unk_12[2];
    uint8_t field_14;
    uint8_t unk_15;
    uint8_t unk_16[2];
    uint8_t field_18;
    uint8_t unk_19;
    uint8_t unk_1A[2];
    uint8_t field_1C;
    uint8_t unk_1D;
    uint8_t unk_1E[2];
};
struct __attribute__((packed)) Rdata_008C6DE4 {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_008C6DF4 {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_008C6E04 {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_008C6E0C {
    char field_00[21];
    uint8_t unk_15[3];
};
struct __attribute__((packed)) Rdata_008C6E24 {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_008C6E34 {
    char field_00[17];
    uint8_t unk_11[3];
};
struct __attribute__((packed)) Rdata_008C6E48 {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_008C6E54 {
    char field_00[5];
    uint8_t unk_05[3];
    uint32_t unk_08;
};
struct __attribute__((packed)) Rdata_008C6E60 {
    char field_00[5];
    uint8_t unk_05[3];
    uint32_t unk_08[2];
};
struct __attribute__((packed)) Rdata_008C6E70 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008C6E78 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008C6E80 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008C6E88 {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_008C6E94 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008C6E9C {
    char field_00[5];
    uint8_t unk_05[3];
    uint8_t field_08;
    uint8_t field_09;
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_008C6EA8 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008C6EB0 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008C6EB8 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008C6EC0 {
    char field_00[5];
    uint8_t unk_05[3];
    uint32_t unk_08;
};
struct __attribute__((packed)) Rdata_008C6ECC {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008C6ED4 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008C6EDC {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008C6EE4 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008C6EEC {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008C6EF4 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008C6EFC {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008C6F04 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008C6F0C {
    char field_00[5];
    uint8_t unk_05[3];
    uint8_t field_08;
    uint8_t unk_09;
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_008C6F18 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008C6F20 {
    char field_00[5];
    uint8_t unk_05[3];
};
using Rdata_008C6F30 = uint32_t[64];
struct __attribute__((packed)) Rdata_008C7030 {
    char field_00[15];
    uint8_t unk_0F[1];
};
using Rdata_008C7040 = char[8];
struct __attribute__((packed)) Rdata_008C7048 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008C7050 {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_008C705C {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008C7064 {
    char field_00[5];
    uint8_t unk_05[7];
};
struct __attribute__((packed)) Rdata_008C747C {
    char field_00[13];
    uint8_t unk_0D[3];
    uint8_t field_10;
    uint8_t unk_11[3];
    uint8_t field_14;
    uint8_t unk_15[3];
    uint8_t field_18;
    uint8_t unk_19[3];
    uint8_t field_1C;
    uint8_t unk_1D[3];
    uint8_t field_20;
    uint8_t unk_21[3];
    uint8_t field_24;
    uint8_t unk_25[3];
    uint8_t field_28;
    uint8_t unk_29[3];
    uint8_t field_2C;
    uint8_t unk_2D[3];
    uint8_t field_30;
    uint8_t unk_31[3];
    uint8_t field_34;
    uint8_t unk_35[3];
    uint8_t field_38;
    uint8_t unk_39[3];
};
struct __attribute__((packed)) Rdata_008C74B8 {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_008C74C0 {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_008C74C8_08 {
    uint32_t field_00;
    uint32_t unk_04;
    uint32_t unk_08[10];
};
struct __attribute__((packed)) Rdata_008C74C8 {
    char field_00[8];
    Rdata_008C74C8_08 field_08[2];
};
struct __attribute__((packed)) Rdata_008C7530 {
    char field_00[12];
    uint8_t unk_0C[4];
};
struct __attribute__((packed)) Rdata_008C7540 {
    char field_00[85];
    uint8_t unk_55[3];
};
struct __attribute__((packed)) Rdata_008C7598 {
    char field_00[20];
    uint32_t unk_14;
};
struct __attribute__((packed)) Rdata_008C75B0 {
    char field_00[19];
    uint8_t unk_13;
};
using Rdata_008C75C4 = char[28];
using Rdata_008C75E0 = char[16];
struct __attribute__((packed)) Rdata_008C75F0 {
    char field_00[17];
    uint8_t unk_11;
    uint8_t unk_12;
    uint8_t unk_13;
};
struct __attribute__((packed)) Rdata_008C7604 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008C760C {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_008C7614 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008C761C {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_008C7624 {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_008C7630 {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_008C7638 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008C7640 {
    char field_00[17];
    uint8_t unk_11[3];
};
struct __attribute__((packed)) Rdata_008C7654 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008C765C {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008C7664 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008C766C {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008C7674 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008C767C {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008C7684 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008C768C {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008C7694 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008C769C {
    char field_00[7];
    uint8_t unk_07[5];
};
struct __attribute__((packed)) Rdata_008C76A8_00 {
    uint32_t unk_00;
    uint32_t unk_04;
    uint32_t unk_08[4];
};
using Rdata_008C76A8 = Rdata_008C76A8_00[10];
struct __attribute__((packed)) Rdata_008C779A {
    uint8_t unk_00;
    uint8_t unk_01;
    uint32_t unk_02[97];
};
struct __attribute__((packed)) Group_008C7798 {
    uint16_t rdata_008C7798;
    Rdata_008C779A rdata_008C779A;
};
struct __attribute__((packed)) Rdata_008C7920 {
    NfsPtr field_00[7];
    uint32_t unk_1C;
    uint32_t unk_20;
    NfsPtr field_24[7];
    uint32_t unk_40;
    uint32_t unk_44;
    NfsPtr field_48[7];
    uint32_t unk_64;
    uint32_t unk_68;
    uint32_t unk_6C;
    uint32_t unk_70;
    uint32_t unk_74;
    uint32_t unk_78;
    uint8_t unk_7C[4];
    uint32_t unk_80;
    uint8_t unk_84[4];
    uint32_t unk_88;
    uint8_t unk_8C[4];
};
struct __attribute__((packed)) Rdata_008C79B0 {
    char field_00[26];
    uint8_t unk_1A[2];
};
struct __attribute__((packed)) Rdata_008C79CC {
    char field_00[38];
    uint8_t unk_26[2];
};
using Rdata_008C79F4 = char[24];
struct __attribute__((packed)) Rdata_008C7A0C {
    char field_00[27];
    uint8_t unk_1B[1];
};
using Rdata_008C7A28 = char[24];
struct __attribute__((packed)) Rdata_008C7A40 {
    char field_00[22];
    uint8_t unk_16[2];
};
struct __attribute__((packed)) Rdata_008C7A58 {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_008C7A68 {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_008C7A74 {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_008C7A80 {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_008C7A90 {
    char field_00[13];
    uint8_t unk_0D[3];
};
using Rdata_008C7AA0 = char[5];
struct __attribute__((packed)) Rdata_008C7AA5 {
    char field_00[5];
    uint8_t unk_05[2];
};
struct __attribute__((packed)) Group_008C7AA0 {
    Rdata_008C7AA0 rdata_008C7AA0;
    Rdata_008C7AA5 rdata_008C7AA5;
};
struct __attribute__((packed)) Rdata_008C7AAC {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_008C7AB8 {
    char field_00[6];
    uint8_t unk_06[2];
};
using Rdata_008C7AC0 = char[12];
struct __attribute__((packed)) Rdata_008C7ACC {
    char field_00[14];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_008C7ADC {
    char field_00[17];
    uint8_t unk_11[3];
};
struct __attribute__((packed)) Rdata_008C8204 {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_008C8210 {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_008C8218 {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_008C8240 {
    char field_00[108];
    uint8_t unk_6C[4];
};
struct __attribute__((packed)) Rdata_008C82B0 {
    char field_00[126];
    uint8_t unk_7E[2];
};
struct __attribute__((packed)) Rdata_008C8330 {
    char field_00[46];
    uint8_t unk_2E[2];
};
struct __attribute__((packed)) Rdata_008C8368 {
    char field_00[9];
    uint8_t unk_09;
    uint8_t unk_0A;
    uint8_t unk_0B;
};
struct __attribute__((packed)) Rdata_008C8374 {
    char field_00[7];
    uint8_t unk_07;
};
struct __attribute__((packed)) Rdata_008C837C {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_008C8388 {
    char field_00[10];
    uint8_t unk_0A[2];
    uint32_t unk_0C;
};
struct __attribute__((packed)) Rdata_008C8398 {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_008C83A4 {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_008C83B0 {
    char field_00[51];
    uint8_t unk_33[1];
};
struct __attribute__((packed)) Rdata_008C83E4 {
    char field_00[18];
    uint8_t unk_12[2];
};
using Rdata_008C83F8 = char[12];
struct __attribute__((packed)) Rdata_008C8404 {
    char field_00[58];
    uint8_t unk_3A[2];
};
struct __attribute__((packed)) Group_008D0E34 {
    uint8_t removed_00[8];  // с 0x008D0E34: снято 9640 байт (removed.txt)
};
struct __attribute__((packed)) Group_008E67F8 {
    uint8_t removed_00[8];  // с 0x008E67F8: снято 72 байт (removed.txt)
};
struct __attribute__((packed)) Group_008E6840 {
    uint8_t removed_00[4];  // с 0x008E6840: снято 276 байт (removed.txt)
};
struct __attribute__((packed)) Group_008E6978 {
    uint8_t removed_00[4];  // с 0x008E6978: снято 1988 байт (removed.txt)
};
extern NFS_COPY_READONLY Rdata_00896840 rdata_00896840 __asm__("rdata_00896840");
extern NFS_COPY_READONLY Rdata_00896850 rdata_00896850 __asm__("rdata_00896850");
extern NFS_COPY_READONLY Rdata_00896878 rdata_00896878 __asm__("rdata_00896878");
extern NFS_COPY_READONLY Rdata_00896888 rdata_00896888 __asm__("rdata_00896888");
extern NFS_COPY_READONLY Rdata_008A6750 rdata_008A6750 __asm__("rdata_008A6750");
extern NFS_COPY_READONLY Rdata_008A6764 rdata_008A6764 __asm__("rdata_008A6764");
extern NFS_COPY_READONLY Rdata_008A8020 rdata_008A8020 __asm__("rdata_008A8020");
extern NFS_COPY_READONLY Rdata_008A9490 rdata_008A9490 __asm__("rdata_008A9490");
extern NFS_COPY_READONLY Rdata_008A94D0 rdata_008A94D0 __asm__("rdata_008A94D0");
extern NFS_COPY_READONLY Rdata_008AB128 rdata_008AB128 __asm__("rdata_008AB128");
extern NFS_COPY_READONLY Rdata_008AB138 rdata_008AB138 __asm__("rdata_008AB138");
extern NFS_COPY_READONLY Rdata_008AB160 rdata_008AB160 __asm__("rdata_008AB160");
extern NFS_COPY_READONLY Rdata_008AB170 rdata_008AB170 __asm__("rdata_008AB170");
extern NFS_COPY_READONLY Rdata_008AB198 rdata_008AB198 __asm__("rdata_008AB198");
extern NFS_COPY_READONLY Rdata_008AB1AC rdata_008AB1AC __asm__("rdata_008AB1AC");
extern NFS_COPY_READONLY Rdata_008B0418 rdata_008B0418 __asm__("rdata_008B0418");
extern NFS_COPY_READONLY Rdata_008B042C rdata_008B042C __asm__("rdata_008B042C");
extern NFS_COPY_READONLY Rdata_008B0454 rdata_008B0454 __asm__("rdata_008B0454");
extern NFS_COPY_READONLY Rdata_008B0464 rdata_008B0464 __asm__("rdata_008B0464");
extern NFS_COPY_READONLY Rdata_008B2BE0 rdata_008B2BE0 __asm__("rdata_008B2BE0");
extern NFS_COPY_READONLY Rdata_008B2F20 rdata_008B2F20 __asm__("rdata_008B2F20");
extern NFS_COPY_READONLY Rdata_008B45A4 rdata_008B45A4 __asm__("rdata_008B45A4");
extern NFS_COPY_READONLY Rdata_008B45B4 rdata_008B45B4 __asm__("rdata_008B45B4");
extern NFS_COPY_READONLY Rdata_008B45C4 rdata_008B45C4 __asm__("rdata_008B45C4");
extern NFS_COPY_READONLY Rdata_008B45D4 rdata_008B45D4 __asm__("rdata_008B45D4");
extern NFS_COPY_READONLY Rdata_008B45E4 rdata_008B45E4 __asm__("rdata_008B45E4");
extern NFS_COPY_READONLY Rdata_008B45F4 rdata_008B45F4 __asm__("rdata_008B45F4");
extern NFS_COPY_READONLY Rdata_008B4604 rdata_008B4604 __asm__("rdata_008B4604");
extern NFS_COPY_READONLY Rdata_008B4614 rdata_008B4614 __asm__("rdata_008B4614");
extern NFS_COPY_READONLY Rdata_008B4628 rdata_008B4628 __asm__("rdata_008B4628");
extern NFS_COPY_READONLY Rdata_008B463C rdata_008B463C __asm__("rdata_008B463C");
extern NFS_COPY_READONLY Rdata_008B4650 rdata_008B4650 __asm__("rdata_008B4650");
extern NFS_COPY_READONLY Rdata_008B4668 rdata_008B4668 __asm__("rdata_008B4668");
extern NFS_COPY_READONLY Rdata_008B4678 rdata_008B4678 __asm__("rdata_008B4678");
extern NFS_COPY_READONLY Rdata_008B4688 rdata_008B4688 __asm__("rdata_008B4688");
extern NFS_COPY_READONLY Rdata_008B469C rdata_008B469C __asm__("rdata_008B469C");
extern NFS_COPY_READONLY Rdata_008B46B0 rdata_008B46B0 __asm__("rdata_008B46B0");
extern NFS_COPY_READONLY Rdata_008B46C4 rdata_008B46C4 __asm__("rdata_008B46C4");
extern NFS_COPY_READONLY Rdata_008B47F0 rdata_008B47F0 __asm__("rdata_008B47F0");
extern NFS_COPY_READONLY Rdata_008B4824 rdata_008B4824 __asm__("rdata_008B4824");
extern NFS_COPY_READONLY Rdata_008B4B34 rdata_008B4B34 __asm__("rdata_008B4B34");
extern NFS_COPY_READONLY Rdata_008B4B44 rdata_008B4B44 __asm__("rdata_008B4B44");
extern NFS_COPY_READONLY Rdata_008B4B50 rdata_008B4B50 __asm__("rdata_008B4B50");
extern NFS_COPY_READONLY Rdata_008B4B5C rdata_008B4B5C __asm__("rdata_008B4B5C");
extern NFS_COPY_READONLY Rdata_008B5B4C rdata_008B5B4C __asm__("rdata_008B5B4C");
extern NFS_COPY_READONLY Rdata_008B5B78 rdata_008B5B78 __asm__("rdata_008B5B78");
extern NFS_COPY_READONLY Rdata_008B6888 rdata_008B6888 __asm__("rdata_008B6888");
extern NFS_COPY_READONLY Rdata_008B6890 rdata_008B6890 __asm__("rdata_008B6890");
extern NFS_COPY_READONLY Rdata_008B68A8 rdata_008B68A8 __asm__("rdata_008B68A8");
extern NFS_COPY_READONLY Rdata_008B68B4 rdata_008B68B4 __asm__("rdata_008B68B4");
extern NFS_COPY_READONLY Rdata_008B68BC rdata_008B68BC __asm__("rdata_008B68BC");
extern NFS_COPY_READONLY Rdata_008B68C4 rdata_008B68C4 __asm__("rdata_008B68C4");
extern NFS_COPY_READONLY Rdata_008B6A04 rdata_008B6A04 __asm__("rdata_008B6A04");
extern NFS_COPY_READONLY Rdata_008B6A18 rdata_008B6A18 __asm__("rdata_008B6A18");
extern NFS_COPY_READONLY Rdata_008B6A2C rdata_008B6A2C __asm__("rdata_008B6A2C");
extern NFS_COPY_READONLY Rdata_008B6A3C rdata_008B6A3C __asm__("rdata_008B6A3C");
extern NFS_COPY_READONLY Rdata_008B6A50 rdata_008B6A50 __asm__("rdata_008B6A50");
extern NFS_COPY_READONLY Rdata_008B6A68 rdata_008B6A68 __asm__("rdata_008B6A68");
extern NFS_COPY_READONLY Rdata_008B6A80 rdata_008B6A80 __asm__("rdata_008B6A80");
extern NFS_COPY_READONLY Rdata_008B6A94 rdata_008B6A94 __asm__("rdata_008B6A94");
extern NFS_COPY_READONLY Rdata_008B6AA8 rdata_008B6AA8 __asm__("rdata_008B6AA8");
extern NFS_COPY_READONLY Rdata_008B6ABC rdata_008B6ABC __asm__("rdata_008B6ABC");
extern NFS_COPY_READONLY Rdata_008B6AD0 rdata_008B6AD0 __asm__("rdata_008B6AD0");
extern NFS_COPY_READONLY Rdata_008B6AE8 rdata_008B6AE8 __asm__("rdata_008B6AE8");
extern NFS_COPY_READONLY Rdata_008B6AF8 rdata_008B6AF8 __asm__("rdata_008B6AF8");
extern NFS_COPY_READONLY Rdata_008B6B0C rdata_008B6B0C __asm__("rdata_008B6B0C");
extern NFS_COPY_READONLY Rdata_008B6B24 rdata_008B6B24 __asm__("rdata_008B6B24");
extern NFS_COPY_READONLY Rdata_008B6B38 rdata_008B6B38 __asm__("rdata_008B6B38");
extern NFS_COPY_READONLY Rdata_008B6B4C rdata_008B6B4C __asm__("rdata_008B6B4C");
extern NFS_COPY_READONLY Rdata_008B6B64 rdata_008B6B64 __asm__("rdata_008B6B64");
extern NFS_COPY_READONLY Rdata_008B6B7C rdata_008B6B7C __asm__("rdata_008B6B7C");
extern NFS_COPY_READONLY Rdata_008B6B90 rdata_008B6B90 __asm__("rdata_008B6B90");
extern NFS_COPY_READONLY Rdata_008B6BA8 rdata_008B6BA8 __asm__("rdata_008B6BA8");
extern NFS_COPY_READONLY Rdata_008B6BC0 rdata_008B6BC0 __asm__("rdata_008B6BC0");
extern NFS_COPY_READONLY Rdata_008B6BD4 rdata_008B6BD4 __asm__("rdata_008B6BD4");
extern NFS_COPY_READONLY Rdata_008B6BE8 rdata_008B6BE8 __asm__("rdata_008B6BE8");
extern NFS_COPY_READONLY Rdata_008B6BFC rdata_008B6BFC __asm__("rdata_008B6BFC");
extern NFS_COPY_READONLY Rdata_008B6C14 rdata_008B6C14 __asm__("rdata_008B6C14");
extern NFS_COPY_READONLY Rdata_008B6C2C rdata_008B6C2C __asm__("rdata_008B6C2C");
extern NFS_COPY_READONLY Rdata_008B6C3C rdata_008B6C3C __asm__("rdata_008B6C3C");
extern NFS_COPY_READONLY Rdata_008B6C58 rdata_008B6C58 __asm__("rdata_008B6C58");
extern NFS_COPY_READONLY Rdata_008B6C6C rdata_008B6C6C __asm__("rdata_008B6C6C");
extern NFS_COPY_READONLY Rdata_008B6C80 rdata_008B6C80 __asm__("rdata_008B6C80");
extern NFS_COPY_READONLY Rdata_008B6C98 rdata_008B6C98 __asm__("rdata_008B6C98");
extern NFS_COPY_READONLY Rdata_008B6CAC rdata_008B6CAC __asm__("rdata_008B6CAC");
extern NFS_COPY_READONLY Rdata_008B6CC4 rdata_008B6CC4 __asm__("rdata_008B6CC4");
extern NFS_COPY_READONLY Rdata_008B6CD8 rdata_008B6CD8 __asm__("rdata_008B6CD8");
extern NFS_COPY_READONLY Rdata_008B6CE0 rdata_008B6CE0 __asm__("rdata_008B6CE0");
extern NFS_COPY_READONLY Rdata_008B6CE8 rdata_008B6CE8 __asm__("rdata_008B6CE8");
extern NFS_COPY_READONLY Rdata_008B6D00 rdata_008B6D00 __asm__("rdata_008B6D00");
extern NFS_COPY_READONLY Rdata_008B6D08 rdata_008B6D08 __asm__("rdata_008B6D08");
extern NFS_COPY_READONLY Rdata_008B6D10 rdata_008B6D10 __asm__("rdata_008B6D10");
extern NFS_COPY_READONLY Rdata_008B6D18 rdata_008B6D18 __asm__("rdata_008B6D18");
extern NFS_COPY_READONLY Rdata_008B6D24 rdata_008B6D24 __asm__("rdata_008B6D24");
extern NFS_COPY_READONLY Rdata_008B6D30 rdata_008B6D30 __asm__("rdata_008B6D30");
extern NFS_COPY_READONLY Rdata_008B6D38 rdata_008B6D38 __asm__("rdata_008B6D38");
extern NFS_COPY_READONLY Rdata_008B6D40 rdata_008B6D40 __asm__("rdata_008B6D40");
extern NFS_COPY_READONLY Rdata_008B6D74 rdata_008B6D74 __asm__("rdata_008B6D74");
extern NFS_COPY_READONLY Rdata_008B6D7C rdata_008B6D7C __asm__("rdata_008B6D7C");
extern NFS_COPY_READONLY Rdata_008B6D84 rdata_008B6D84 __asm__("rdata_008B6D84");
extern NFS_COPY_READONLY Rdata_008B6D8C rdata_008B6D8C __asm__("rdata_008B6D8C");
extern NFS_COPY_READONLY Rdata_008B6D98 rdata_008B6D98 __asm__("rdata_008B6D98");
extern NFS_COPY_READONLY Rdata_008B6DA0 rdata_008B6DA0 __asm__("rdata_008B6DA0");
extern NFS_COPY_READONLY Rdata_008B6DA8 rdata_008B6DA8 __asm__("rdata_008B6DA8");
extern NFS_COPY_READONLY Rdata_008B6DB4 rdata_008B6DB4 __asm__("rdata_008B6DB4");
extern NFS_COPY_READONLY Rdata_008B6DC0 rdata_008B6DC0 __asm__("rdata_008B6DC0");
extern NFS_COPY_READONLY Rdata_008B6DC8 rdata_008B6DC8 __asm__("rdata_008B6DC8");
extern NFS_COPY_READONLY Rdata_008B6DD8 rdata_008B6DD8 __asm__("rdata_008B6DD8");
extern NFS_COPY_READONLY Rdata_008B6DE0 rdata_008B6DE0 __asm__("rdata_008B6DE0");
extern NFS_COPY_READONLY Rdata_008B6DE8 rdata_008B6DE8 __asm__("rdata_008B6DE8");
extern NFS_COPY_READONLY Rdata_008B6DF0 rdata_008B6DF0 __asm__("rdata_008B6DF0");
extern NFS_COPY_READONLY Rdata_008B6DF8 rdata_008B6DF8 __asm__("rdata_008B6DF8");
extern NFS_COPY_READONLY Rdata_008B6E00 rdata_008B6E00 __asm__("rdata_008B6E00");
extern NFS_COPY_READONLY Rdata_008B6E10 rdata_008B6E10 __asm__("rdata_008B6E10");
extern NFS_COPY_READONLY Rdata_008B6E18 rdata_008B6E18 __asm__("rdata_008B6E18");
extern NFS_COPY_READONLY Rdata_008B6E20 rdata_008B6E20 __asm__("rdata_008B6E20");
extern NFS_COPY_READONLY Rdata_008B6E28 rdata_008B6E28 __asm__("rdata_008B6E28");
extern NFS_COPY_READONLY Rdata_008B6E3C rdata_008B6E3C __asm__("rdata_008B6E3C");
extern NFS_COPY_READONLY Rdata_008B6E50 rdata_008B6E50 __asm__("rdata_008B6E50");
extern NFS_COPY_READONLY Rdata_008B6E64 rdata_008B6E64 __asm__("rdata_008B6E64");
extern NFS_COPY_READONLY Rdata_008B6E6C rdata_008B6E6C __asm__("rdata_008B6E6C");
extern NFS_COPY_READONLY Rdata_008B6E74 rdata_008B6E74 __asm__("rdata_008B6E74");
extern NFS_COPY_READONLY Rdata_008B6E7C rdata_008B6E7C __asm__("rdata_008B6E7C");
extern NFS_COPY_READONLY Rdata_008B6E88 rdata_008B6E88 __asm__("rdata_008B6E88");
extern NFS_COPY_READONLY Rdata_008B6E90 rdata_008B6E90 __asm__("rdata_008B6E90");
extern NFS_COPY_READONLY Rdata_008B6E9C rdata_008B6E9C __asm__("rdata_008B6E9C");
extern NFS_COPY_READONLY Rdata_008B6EA8 rdata_008B6EA8 __asm__("rdata_008B6EA8");
extern NFS_COPY_READONLY Rdata_008B6EB0 rdata_008B6EB0 __asm__("rdata_008B6EB0");
extern NFS_COPY_READONLY Rdata_008B6EB8 rdata_008B6EB8 __asm__("rdata_008B6EB8");
extern NFS_COPY_READONLY Rdata_008B6ECC rdata_008B6ECC __asm__("rdata_008B6ECC");
extern NFS_COPY_READONLY Rdata_008B6ED4 rdata_008B6ED4 __asm__("rdata_008B6ED4");
extern NFS_COPY_READONLY Rdata_008B6EDC rdata_008B6EDC __asm__("rdata_008B6EDC");
extern NFS_COPY_READONLY Rdata_008B6EE4 rdata_008B6EE4 __asm__("rdata_008B6EE4");
extern NFS_COPY_READONLY Rdata_008B6EEC rdata_008B6EEC __asm__("rdata_008B6EEC");
extern NFS_COPY_READONLY Rdata_008B6EF4 rdata_008B6EF4 __asm__("rdata_008B6EF4");
extern NFS_COPY_READONLY Rdata_008B6F04 rdata_008B6F04 __asm__("rdata_008B6F04");
extern NFS_COPY_READONLY Rdata_008B6F10 rdata_008B6F10 __asm__("rdata_008B6F10");
extern NFS_COPY_READONLY Rdata_008B6F34 rdata_008B6F34 __asm__("rdata_008B6F34");
extern NFS_COPY_READONLY Rdata_008B6F54 rdata_008B6F54 __asm__("rdata_008B6F54");
extern NFS_COPY_READONLY Rdata_008B6F78 rdata_008B6F78 __asm__("rdata_008B6F78");
extern NFS_COPY_READONLY Rdata_008B6F80 rdata_008B6F80 __asm__("rdata_008B6F80");
extern NFS_COPY_READONLY Rdata_008B6F9C rdata_008B6F9C __asm__("rdata_008B6F9C");
extern NFS_COPY_READONLY Rdata_008B6FA8 rdata_008B6FA8 __asm__("rdata_008B6FA8");
extern NFS_COPY_READONLY Rdata_008B6FB0 rdata_008B6FB0 __asm__("rdata_008B6FB0");
extern NFS_COPY_READONLY Rdata_008B6FB8 rdata_008B6FB8 __asm__("rdata_008B6FB8");
extern NFS_COPY_READONLY Rdata_008B6FC4 rdata_008B6FC4 __asm__("rdata_008B6FC4");
extern NFS_COPY_READONLY Rdata_008B6FE0 rdata_008B6FE0 __asm__("rdata_008B6FE0");
extern NFS_COPY_READONLY Rdata_008B6FEC rdata_008B6FEC __asm__("rdata_008B6FEC");
extern NFS_COPY_READONLY Rdata_008B6FF8 rdata_008B6FF8 __asm__("rdata_008B6FF8");
extern NFS_COPY_READONLY Rdata_008B7030 rdata_008B7030 __asm__("rdata_008B7030");
extern NFS_COPY_READONLY Rdata_008B7038 rdata_008B7038 __asm__("rdata_008B7038");
extern NFS_COPY_READONLY Rdata_008B7040 rdata_008B7040 __asm__("rdata_008B7040");
extern NFS_COPY_READONLY Rdata_008B7048 rdata_008B7048 __asm__("rdata_008B7048");
extern NFS_COPY_READONLY Rdata_008B7054 rdata_008B7054 __asm__("rdata_008B7054");
extern NFS_COPY_READONLY Rdata_008B705C rdata_008B705C __asm__("rdata_008B705C");
extern NFS_COPY_READONLY Rdata_008B7064 rdata_008B7064 __asm__("rdata_008B7064");
extern NFS_COPY_READONLY Rdata_008B706C rdata_008B706C __asm__("rdata_008B706C");
extern NFS_COPY_READONLY Rdata_008B7074 rdata_008B7074 __asm__("rdata_008B7074");
extern NFS_COPY_READONLY Rdata_008B707C rdata_008B707C __asm__("rdata_008B707C");
extern NFS_COPY_READONLY Rdata_008B7084 rdata_008B7084 __asm__("rdata_008B7084");
extern NFS_COPY_READONLY Rdata_008B708C rdata_008B708C __asm__("rdata_008B708C");
extern NFS_COPY_READONLY Rdata_008B70C8 rdata_008B70C8 __asm__("rdata_008B70C8");
extern NFS_COPY_READONLY Rdata_008B70D8 rdata_008B70D8 __asm__("rdata_008B70D8");
extern NFS_COPY_READONLY Rdata_008B70E8 rdata_008B70E8 __asm__("rdata_008B70E8");
extern NFS_COPY_READONLY Rdata_008B70F4 rdata_008B70F4 __asm__("rdata_008B70F4");
extern NFS_COPY_READONLY Rdata_008B7100 rdata_008B7100 __asm__("rdata_008B7100");
extern NFS_COPY_READONLY Rdata_008B7110 rdata_008B7110 __asm__("rdata_008B7110");
extern NFS_COPY_READONLY Rdata_008B7118 rdata_008B7118 __asm__("rdata_008B7118");
extern NFS_COPY_READONLY Rdata_008B7124 rdata_008B7124 __asm__("rdata_008B7124");
extern NFS_COPY_READONLY Rdata_008B7130 rdata_008B7130 __asm__("rdata_008B7130");
extern NFS_COPY_READONLY Rdata_008B7138 rdata_008B7138 __asm__("rdata_008B7138");
extern NFS_COPY_READONLY Rdata_008B7150 rdata_008B7150 __asm__("rdata_008B7150");
extern NFS_COPY_READONLY Rdata_008B9128 rdata_008B9128 __asm__("rdata_008B9128");
extern NFS_COPY_READONLY Rdata_008C24F8 rdata_008C24F8 __asm__("rdata_008C24F8");
extern NFS_COPY_READONLY Rdata_008C6254 rdata_008C6254 __asm__("rdata_008C6254");
extern NFS_COPY_READONLY Rdata_008C625C rdata_008C625C __asm__("rdata_008C625C");
extern NFS_COPY_READONLY Rdata_008C6268 rdata_008C6268 __asm__("rdata_008C6268");
extern NFS_COPY_READONLY Rdata_008C6270 rdata_008C6270 __asm__("rdata_008C6270");
extern NFS_COPY_READONLY Rdata_008C627C rdata_008C627C __asm__("rdata_008C627C");
extern NFS_COPY_READONLY Rdata_008C6284 rdata_008C6284 __asm__("rdata_008C6284");
extern NFS_COPY_READONLY Rdata_008C628C rdata_008C628C __asm__("rdata_008C628C");
extern NFS_COPY_READONLY Rdata_008C6294 rdata_008C6294 __asm__("rdata_008C6294");
extern NFS_COPY_READONLY Rdata_008C62BC rdata_008C62BC __asm__("rdata_008C62BC");
extern NFS_COPY_READONLY Rdata_008C62EC rdata_008C62EC __asm__("rdata_008C62EC");
extern NFS_COPY_READONLY Rdata_008C6730 rdata_008C6730 __asm__("rdata_008C6730");
extern NFS_COPY_READONLY Rdata_008C6790 rdata_008C6790 __asm__("rdata_008C6790");
extern NFS_COPY_READONLY Rdata_008C67A8 rdata_008C67A8 __asm__("rdata_008C67A8");
extern NFS_COPY_READONLY Rdata_008C67E4 rdata_008C67E4 __asm__("rdata_008C67E4");
extern NFS_COPY_READONLY Rdata_008C67FC rdata_008C67FC __asm__("rdata_008C67FC");
extern NFS_COPY_READONLY Rdata_008C6804 rdata_008C6804 __asm__("rdata_008C6804");
extern NFS_COPY_READONLY Rdata_008C680C rdata_008C680C __asm__("rdata_008C680C");
extern NFS_COPY_READONLY Rdata_008C6814 rdata_008C6814 __asm__("rdata_008C6814");
extern NFS_COPY_READONLY Rdata_008C681C rdata_008C681C __asm__("rdata_008C681C");
extern NFS_COPY_READONLY Rdata_008C6824 rdata_008C6824 __asm__("rdata_008C6824");
extern NFS_COPY_READONLY Rdata_008C6860 rdata_008C6860 __asm__("rdata_008C6860");
extern NFS_COPY_READONLY Rdata_008C6868 rdata_008C6868 __asm__("rdata_008C6868");
extern NFS_COPY_READONLY Rdata_008C6880 rdata_008C6880 __asm__("rdata_008C6880");
extern NFS_COPY_READONLY Rdata_008C6890 rdata_008C6890 __asm__("rdata_008C6890");
extern NFS_COPY_READONLY Rdata_008C68A0 rdata_008C68A0 __asm__("rdata_008C68A0");
extern NFS_COPY_READONLY Rdata_008C68B8 rdata_008C68B8 __asm__("rdata_008C68B8");
extern NFS_COPY_READONLY Rdata_008C68C0 rdata_008C68C0 __asm__("rdata_008C68C0");
extern NFS_COPY_READONLY Rdata_008C68C8 rdata_008C68C8 __asm__("rdata_008C68C8");
extern NFS_COPY_READONLY Rdata_008C68D0 rdata_008C68D0 __asm__("rdata_008C68D0");
extern NFS_COPY_READONLY Rdata_008C68D8 rdata_008C68D8 __asm__("rdata_008C68D8");
extern NFS_COPY_READONLY Rdata_008C68E8 rdata_008C68E8 __asm__("rdata_008C68E8");
extern NFS_COPY_READONLY Rdata_008C694C rdata_008C694C __asm__("rdata_008C694C");
extern NFS_COPY_READONLY Rdata_008C6954 rdata_008C6954 __asm__("rdata_008C6954");
extern NFS_COPY_READONLY Rdata_008C695C rdata_008C695C __asm__("rdata_008C695C");
extern NFS_COPY_READONLY Rdata_008C6968 rdata_008C6968 __asm__("rdata_008C6968");
extern NFS_COPY_READONLY Rdata_008C6974 rdata_008C6974 __asm__("rdata_008C6974");
extern NFS_COPY_READONLY Rdata_008C6980 rdata_008C6980 __asm__("rdata_008C6980");
extern NFS_COPY_READONLY Rdata_008C6988 rdata_008C6988 __asm__("rdata_008C6988");
extern NFS_COPY_READONLY Rdata_008C6994 rdata_008C6994 __asm__("rdata_008C6994");
extern NFS_COPY_READONLY Rdata_008C699C rdata_008C699C __asm__("rdata_008C699C");
extern NFS_COPY_READONLY Rdata_008C69A4 rdata_008C69A4 __asm__("rdata_008C69A4");
extern NFS_COPY_READONLY Rdata_008C69B0 rdata_008C69B0 __asm__("rdata_008C69B0");
extern NFS_COPY_READONLY Rdata_008C69B8 rdata_008C69B8 __asm__("rdata_008C69B8");
extern NFS_COPY_READONLY Rdata_008C69C0 rdata_008C69C0 __asm__("rdata_008C69C0");
extern NFS_COPY_READONLY Rdata_008C6A30 rdata_008C6A30 __asm__("rdata_008C6A30");
extern NFS_COPY_READONLY Rdata_008C6A40 rdata_008C6A40 __asm__("rdata_008C6A40");
extern NFS_COPY_READONLY Rdata_008C6A48 rdata_008C6A48 __asm__("rdata_008C6A48");
extern NFS_COPY_READONLY Rdata_008C6A54 rdata_008C6A54 __asm__("rdata_008C6A54");
extern NFS_COPY_READONLY Rdata_008C6A5C rdata_008C6A5C __asm__("rdata_008C6A5C");
extern NFS_COPY_READONLY Rdata_008C6A64 rdata_008C6A64 __asm__("rdata_008C6A64");
extern NFS_COPY_READONLY Rdata_008C6A70 rdata_008C6A70 __asm__("rdata_008C6A70");
extern NFS_COPY_READONLY Rdata_008C6A78 rdata_008C6A78 __asm__("rdata_008C6A78");
extern NFS_COPY_READONLY Rdata_008C6A80 rdata_008C6A80 __asm__("rdata_008C6A80");
extern NFS_COPY_READONLY Rdata_008C6A88 rdata_008C6A88 __asm__("rdata_008C6A88");
extern NFS_COPY_READONLY Rdata_008C6A90 rdata_008C6A90 __asm__("rdata_008C6A90");
extern NFS_COPY_READONLY Rdata_008C6A98 rdata_008C6A98 __asm__("rdata_008C6A98");
extern NFS_COPY_READONLY Rdata_008C6AA0 rdata_008C6AA0 __asm__("rdata_008C6AA0");
extern NFS_COPY_READONLY Rdata_008C6AA8 rdata_008C6AA8 __asm__("rdata_008C6AA8");
extern NFS_COPY_READONLY Rdata_008C6AB0 rdata_008C6AB0 __asm__("rdata_008C6AB0");
extern NFS_COPY_READONLY Rdata_008C6AB8 rdata_008C6AB8 __asm__("rdata_008C6AB8");
extern NFS_COPY_READONLY Rdata_008C6AC0 rdata_008C6AC0 __asm__("rdata_008C6AC0");
extern NFS_COPY_READONLY Rdata_008C6AC8 rdata_008C6AC8 __asm__("rdata_008C6AC8");
extern NFS_COPY_READONLY Rdata_008C6AFC rdata_008C6AFC __asm__("rdata_008C6AFC");
extern NFS_COPY_READONLY Rdata_008C6B34 rdata_008C6B34 __asm__("rdata_008C6B34");
extern NFS_COPY_READONLY Rdata_008C6B40 rdata_008C6B40 __asm__("rdata_008C6B40");
extern NFS_COPY_READONLY Rdata_008C6B48 rdata_008C6B48 __asm__("rdata_008C6B48");
extern NFS_COPY_READONLY Rdata_008C6B6C rdata_008C6B6C __asm__("rdata_008C6B6C");
extern NFS_COPY_READONLY Rdata_008C6B74 rdata_008C6B74 __asm__("rdata_008C6B74");
extern NFS_COPY_READONLY Rdata_008C6B80 rdata_008C6B80 __asm__("rdata_008C6B80");
extern NFS_COPY_READONLY Rdata_008C6B8C rdata_008C6B8C __asm__("rdata_008C6B8C");
extern NFS_COPY_READONLY Rdata_008C6B94 rdata_008C6B94 __asm__("rdata_008C6B94");
extern NFS_COPY_READONLY Rdata_008C6B9C rdata_008C6B9C __asm__("rdata_008C6B9C");
extern NFS_COPY_READONLY Rdata_008C6BA8 rdata_008C6BA8 __asm__("rdata_008C6BA8");
extern NFS_COPY_READONLY Rdata_008C6BBC rdata_008C6BBC __asm__("rdata_008C6BBC");
extern NFS_COPY_READONLY Rdata_008C6BC4 rdata_008C6BC4 __asm__("rdata_008C6BC4");
extern NFS_COPY_READONLY Rdata_008C6BCC rdata_008C6BCC __asm__("rdata_008C6BCC");
extern NFS_COPY_READONLY Rdata_008C6BD8 rdata_008C6BD8 __asm__("rdata_008C6BD8");
extern NFS_COPY_READONLY Rdata_008C6BE4 rdata_008C6BE4 __asm__("rdata_008C6BE4");
extern NFS_COPY_READONLY uint16_t rdata_008C6BEC __asm__("rdata_008C6BEC");
extern NFS_COPY_READONLY Rdata_008C6BEE rdata_008C6BEE __asm__("rdata_008C6BEE");
extern NFS_COPY_READONLY Rdata_008C6BF0 rdata_008C6BF0 __asm__("rdata_008C6BF0");
extern NFS_COPY_READONLY Rdata_008C6BF8 rdata_008C6BF8 __asm__("rdata_008C6BF8");
extern NFS_COPY_READONLY Rdata_008C6C04 rdata_008C6C04 __asm__("rdata_008C6C04");
extern NFS_COPY_READONLY Rdata_008C6C0C rdata_008C6C0C __asm__("rdata_008C6C0C");
extern NFS_COPY_READONLY Rdata_008C6C18 rdata_008C6C18 __asm__("rdata_008C6C18");
extern NFS_COPY_READONLY Rdata_008C6C24 rdata_008C6C24 __asm__("rdata_008C6C24");
extern NFS_COPY_READONLY Rdata_008C6C30 rdata_008C6C30 __asm__("rdata_008C6C30");
extern NFS_COPY_READONLY Rdata_008C6C3C rdata_008C6C3C __asm__("rdata_008C6C3C");
extern NFS_COPY_READONLY Rdata_008C6C48 rdata_008C6C48 __asm__("rdata_008C6C48");
extern NFS_COPY_READONLY Rdata_008C6C50 rdata_008C6C50 __asm__("rdata_008C6C50");
extern NFS_COPY_READONLY Rdata_008C6C58 rdata_008C6C58 __asm__("rdata_008C6C58");
extern NFS_COPY_READONLY Rdata_008C6C64 rdata_008C6C64 __asm__("rdata_008C6C64");
extern NFS_COPY_READONLY Rdata_008C6C6C rdata_008C6C6C __asm__("rdata_008C6C6C");
extern NFS_COPY_READONLY Rdata_008C6C78 rdata_008C6C78 __asm__("rdata_008C6C78");
extern NFS_COPY_READONLY Rdata_008C6C84 rdata_008C6C84 __asm__("rdata_008C6C84");
extern NFS_COPY_READONLY Rdata_008C6C90 rdata_008C6C90 __asm__("rdata_008C6C90");
extern NFS_COPY_READONLY Rdata_008C6C9C rdata_008C6C9C __asm__("rdata_008C6C9C");
extern NFS_COPY_READONLY Rdata_008C6CA8 rdata_008C6CA8 __asm__("rdata_008C6CA8");
extern NFS_COPY_READONLY Rdata_008C6CB0 rdata_008C6CB0 __asm__("rdata_008C6CB0");
extern NFS_COPY_READONLY Rdata_008C6CB8 rdata_008C6CB8 __asm__("rdata_008C6CB8");
extern NFS_COPY_READONLY Rdata_008C6CC4 rdata_008C6CC4 __asm__("rdata_008C6CC4");
extern NFS_COPY_READONLY Rdata_008C6CD4 rdata_008C6CD4 __asm__("rdata_008C6CD4");
extern NFS_COPY_READONLY Rdata_008C6CE4 rdata_008C6CE4 __asm__("rdata_008C6CE4");
extern NFS_COPY_READONLY Rdata_008C6D08 rdata_008C6D08 __asm__("rdata_008C6D08");
extern NFS_COPY_READONLY Rdata_008C6D14 rdata_008C6D14 __asm__("rdata_008C6D14");
extern NFS_COPY_READONLY Rdata_008C6D24 rdata_008C6D24 __asm__("rdata_008C6D24");
extern NFS_COPY_READONLY Rdata_008C6D30 rdata_008C6D30 __asm__("rdata_008C6D30");
extern NFS_COPY_READONLY Rdata_008C6D38 rdata_008C6D38 __asm__("rdata_008C6D38");
extern NFS_COPY_READONLY Rdata_008C6D44 rdata_008C6D44 __asm__("rdata_008C6D44");
extern NFS_COPY_READONLY Rdata_008C6D50 rdata_008C6D50 __asm__("rdata_008C6D50");
extern NFS_COPY_READONLY Rdata_008C6D5C rdata_008C6D5C __asm__("rdata_008C6D5C");
extern NFS_COPY_READONLY Rdata_008C6D64 rdata_008C6D64 __asm__("rdata_008C6D64");
extern NFS_COPY_READONLY Rdata_008C6D6C rdata_008C6D6C __asm__("rdata_008C6D6C");
extern NFS_COPY_READONLY Rdata_008C6D74 rdata_008C6D74 __asm__("rdata_008C6D74");
extern NFS_COPY_READONLY Rdata_008C6D7C rdata_008C6D7C __asm__("rdata_008C6D7C");
extern NFS_COPY_READONLY Rdata_008C6D84 rdata_008C6D84 __asm__("rdata_008C6D84");
extern NFS_COPY_READONLY Rdata_008C6D8C rdata_008C6D8C __asm__("rdata_008C6D8C");
extern NFS_COPY_READONLY Rdata_008C6D94 rdata_008C6D94 __asm__("rdata_008C6D94");
extern NFS_COPY_READONLY Rdata_008C6DC4 rdata_008C6DC4 __asm__("rdata_008C6DC4");
extern NFS_COPY_READONLY Rdata_008C6DE4 rdata_008C6DE4 __asm__("rdata_008C6DE4");
extern NFS_COPY_READONLY Rdata_008C6DF4 rdata_008C6DF4 __asm__("rdata_008C6DF4");
extern NFS_COPY_READONLY Rdata_008C6E04 rdata_008C6E04 __asm__("rdata_008C6E04");
extern NFS_COPY_READONLY Rdata_008C6E0C rdata_008C6E0C __asm__("rdata_008C6E0C");
extern NFS_COPY_READONLY Rdata_008C6E24 rdata_008C6E24 __asm__("rdata_008C6E24");
extern NFS_COPY_READONLY Rdata_008C6E34 rdata_008C6E34 __asm__("rdata_008C6E34");
extern NFS_COPY_READONLY Rdata_008C6E48 rdata_008C6E48 __asm__("rdata_008C6E48");
extern NFS_COPY_READONLY Rdata_008C6E54 rdata_008C6E54 __asm__("rdata_008C6E54");
extern NFS_COPY_READONLY Rdata_008C6E60 rdata_008C6E60 __asm__("rdata_008C6E60");
extern NFS_COPY_READONLY Rdata_008C6E70 rdata_008C6E70 __asm__("rdata_008C6E70");
extern NFS_COPY_READONLY Rdata_008C6E78 rdata_008C6E78 __asm__("rdata_008C6E78");
extern NFS_COPY_READONLY Rdata_008C6E80 rdata_008C6E80 __asm__("rdata_008C6E80");
extern NFS_COPY_READONLY Rdata_008C6E88 rdata_008C6E88 __asm__("rdata_008C6E88");
extern NFS_COPY_READONLY Rdata_008C6E94 rdata_008C6E94 __asm__("rdata_008C6E94");
extern NFS_COPY_READONLY Rdata_008C6E9C rdata_008C6E9C __asm__("rdata_008C6E9C");
extern NFS_COPY_READONLY Rdata_008C6EA8 rdata_008C6EA8 __asm__("rdata_008C6EA8");
extern NFS_COPY_READONLY Rdata_008C6EB0 rdata_008C6EB0 __asm__("rdata_008C6EB0");
extern NFS_COPY_READONLY Rdata_008C6EB8 rdata_008C6EB8 __asm__("rdata_008C6EB8");
extern NFS_COPY_READONLY Rdata_008C6EC0 rdata_008C6EC0 __asm__("rdata_008C6EC0");
extern NFS_COPY_READONLY Rdata_008C6ECC rdata_008C6ECC __asm__("rdata_008C6ECC");
extern NFS_COPY_READONLY Rdata_008C6ED4 rdata_008C6ED4 __asm__("rdata_008C6ED4");
extern NFS_COPY_READONLY Rdata_008C6EDC rdata_008C6EDC __asm__("rdata_008C6EDC");
extern NFS_COPY_READONLY Rdata_008C6EE4 rdata_008C6EE4 __asm__("rdata_008C6EE4");
extern NFS_COPY_READONLY Rdata_008C6EEC rdata_008C6EEC __asm__("rdata_008C6EEC");
extern NFS_COPY_READONLY Rdata_008C6EF4 rdata_008C6EF4 __asm__("rdata_008C6EF4");
extern NFS_COPY_READONLY Rdata_008C6EFC rdata_008C6EFC __asm__("rdata_008C6EFC");
extern NFS_COPY_READONLY Rdata_008C6F04 rdata_008C6F04 __asm__("rdata_008C6F04");
extern NFS_COPY_READONLY Rdata_008C6F0C rdata_008C6F0C __asm__("rdata_008C6F0C");
extern NFS_COPY_READONLY Rdata_008C6F18 rdata_008C6F18 __asm__("rdata_008C6F18");
extern NFS_COPY_READONLY Rdata_008C6F20 rdata_008C6F20 __asm__("rdata_008C6F20");
extern NFS_COPY_READONLY Rdata_008C6F30 rdata_008C6F30 __asm__("rdata_008C6F30");
extern NFS_COPY_READONLY Rdata_008C7030 rdata_008C7030 __asm__("rdata_008C7030");
extern NFS_COPY_READONLY Rdata_008C7040 rdata_008C7040 __asm__("rdata_008C7040");
extern NFS_COPY_READONLY Rdata_008C7048 rdata_008C7048 __asm__("rdata_008C7048");
extern NFS_COPY_READONLY Rdata_008C7050 rdata_008C7050 __asm__("rdata_008C7050");
extern NFS_COPY_READONLY Rdata_008C705C rdata_008C705C __asm__("rdata_008C705C");
extern NFS_COPY_READONLY Rdata_008C7064 rdata_008C7064 __asm__("rdata_008C7064");
extern NFS_COPY_READONLY Rdata_008C747C rdata_008C747C __asm__("rdata_008C747C");
extern NFS_COPY_READONLY Rdata_008C74B8 rdata_008C74B8 __asm__("rdata_008C74B8");
extern NFS_COPY_READONLY Rdata_008C74C0 rdata_008C74C0 __asm__("rdata_008C74C0");
extern NFS_COPY_READONLY Rdata_008C74C8 rdata_008C74C8 __asm__("rdata_008C74C8");
extern NFS_COPY_READONLY Rdata_008C7530 rdata_008C7530 __asm__("rdata_008C7530");
extern NFS_COPY_READONLY Rdata_008C7540 rdata_008C7540 __asm__("rdata_008C7540");
extern NFS_COPY_READONLY Rdata_008C7598 rdata_008C7598 __asm__("rdata_008C7598");
extern NFS_COPY_READONLY Rdata_008C75B0 rdata_008C75B0 __asm__("rdata_008C75B0");
extern NFS_COPY_READONLY Rdata_008C75C4 rdata_008C75C4 __asm__("rdata_008C75C4");
extern NFS_COPY_READONLY Rdata_008C75E0 rdata_008C75E0 __asm__("rdata_008C75E0");
extern NFS_COPY_READONLY Rdata_008C75F0 rdata_008C75F0 __asm__("rdata_008C75F0");
extern NFS_COPY_READONLY Rdata_008C7604 rdata_008C7604 __asm__("rdata_008C7604");
extern NFS_COPY_READONLY Rdata_008C760C rdata_008C760C __asm__("rdata_008C760C");
extern NFS_COPY_READONLY Rdata_008C7614 rdata_008C7614 __asm__("rdata_008C7614");
extern NFS_COPY_READONLY Rdata_008C761C rdata_008C761C __asm__("rdata_008C761C");
extern NFS_COPY_READONLY Rdata_008C7624 rdata_008C7624 __asm__("rdata_008C7624");
extern NFS_COPY_READONLY Rdata_008C7630 rdata_008C7630 __asm__("rdata_008C7630");
extern NFS_COPY_READONLY Rdata_008C7638 rdata_008C7638 __asm__("rdata_008C7638");
extern NFS_COPY_READONLY Rdata_008C7640 rdata_008C7640 __asm__("rdata_008C7640");
extern NFS_COPY_READONLY Rdata_008C7654 rdata_008C7654 __asm__("rdata_008C7654");
extern NFS_COPY_READONLY Rdata_008C765C rdata_008C765C __asm__("rdata_008C765C");
extern NFS_COPY_READONLY Rdata_008C7664 rdata_008C7664 __asm__("rdata_008C7664");
extern NFS_COPY_READONLY Rdata_008C766C rdata_008C766C __asm__("rdata_008C766C");
extern NFS_COPY_READONLY Rdata_008C7674 rdata_008C7674 __asm__("rdata_008C7674");
extern NFS_COPY_READONLY Rdata_008C767C rdata_008C767C __asm__("rdata_008C767C");
extern NFS_COPY_READONLY Rdata_008C7684 rdata_008C7684 __asm__("rdata_008C7684");
extern NFS_COPY_READONLY Rdata_008C768C rdata_008C768C __asm__("rdata_008C768C");
extern NFS_COPY_READONLY Rdata_008C7694 rdata_008C7694 __asm__("rdata_008C7694");
extern NFS_COPY_READONLY Rdata_008C769C rdata_008C769C __asm__("rdata_008C769C");
extern NFS_COPY_READONLY Rdata_008C76A8 rdata_008C76A8 __asm__("rdata_008C76A8");
extern NFS_COPY_READONLY uint16_t rdata_008C7798 __asm__("rdata_008C7798");
extern NFS_COPY_READONLY Rdata_008C779A rdata_008C779A __asm__("rdata_008C779A");
extern NFS_COPY_READONLY Rdata_008C7920 rdata_008C7920 __asm__("rdata_008C7920");
extern NFS_COPY_READONLY Rdata_008C79B0 rdata_008C79B0 __asm__("rdata_008C79B0");
extern NFS_COPY_READONLY Rdata_008C79CC rdata_008C79CC __asm__("rdata_008C79CC");
extern NFS_COPY_READONLY Rdata_008C79F4 rdata_008C79F4 __asm__("rdata_008C79F4");
extern NFS_COPY_READONLY Rdata_008C7A0C rdata_008C7A0C __asm__("rdata_008C7A0C");
extern NFS_COPY_READONLY Rdata_008C7A28 rdata_008C7A28 __asm__("rdata_008C7A28");
extern NFS_COPY_READONLY Rdata_008C7A40 rdata_008C7A40 __asm__("rdata_008C7A40");
extern NFS_COPY_READONLY Rdata_008C7A58 rdata_008C7A58 __asm__("rdata_008C7A58");
extern NFS_COPY_READONLY Rdata_008C7A68 rdata_008C7A68 __asm__("rdata_008C7A68");
extern NFS_COPY_READONLY Rdata_008C7A74 rdata_008C7A74 __asm__("rdata_008C7A74");
extern NFS_COPY_READONLY Rdata_008C7A80 rdata_008C7A80 __asm__("rdata_008C7A80");
extern NFS_COPY_READONLY Rdata_008C7A90 rdata_008C7A90 __asm__("rdata_008C7A90");
extern NFS_COPY_READONLY Rdata_008C7AA0 rdata_008C7AA0 __asm__("rdata_008C7AA0");
extern NFS_COPY_READONLY Rdata_008C7AA5 rdata_008C7AA5 __asm__("rdata_008C7AA5");
extern NFS_COPY_READONLY Rdata_008C7AAC rdata_008C7AAC __asm__("rdata_008C7AAC");
extern NFS_COPY_READONLY Rdata_008C7AB8 rdata_008C7AB8 __asm__("rdata_008C7AB8");
extern NFS_COPY_READONLY Rdata_008C7AC0 rdata_008C7AC0 __asm__("rdata_008C7AC0");
extern NFS_COPY_READONLY Rdata_008C7ACC rdata_008C7ACC __asm__("rdata_008C7ACC");
extern NFS_COPY_READONLY Rdata_008C7ADC rdata_008C7ADC __asm__("rdata_008C7ADC");
extern NFS_COPY_READONLY Rdata_008C8204 rdata_008C8204 __asm__("rdata_008C8204");
extern NFS_COPY_READONLY Rdata_008C8210 rdata_008C8210 __asm__("rdata_008C8210");
extern NFS_COPY_READONLY Rdata_008C8218 rdata_008C8218 __asm__("rdata_008C8218");
extern NFS_COPY_READONLY Rdata_008C8240 rdata_008C8240 __asm__("rdata_008C8240");
extern NFS_COPY_READONLY Rdata_008C82B0 rdata_008C82B0 __asm__("rdata_008C82B0");
extern NFS_COPY_READONLY Rdata_008C8330 rdata_008C8330 __asm__("rdata_008C8330");
extern NFS_COPY_READONLY Rdata_008C8368 rdata_008C8368 __asm__("rdata_008C8368");
extern NFS_COPY_READONLY Rdata_008C8374 rdata_008C8374 __asm__("rdata_008C8374");
extern NFS_COPY_READONLY Rdata_008C837C rdata_008C837C __asm__("rdata_008C837C");
extern NFS_COPY_READONLY Rdata_008C8388 rdata_008C8388 __asm__("rdata_008C8388");
extern NFS_COPY_READONLY Rdata_008C8398 rdata_008C8398 __asm__("rdata_008C8398");
extern NFS_COPY_READONLY Rdata_008C83A4 rdata_008C83A4 __asm__("rdata_008C83A4");
extern NFS_COPY_READONLY Rdata_008C83B0 rdata_008C83B0 __asm__("rdata_008C83B0");
extern NFS_COPY_READONLY Rdata_008C83E4 rdata_008C83E4 __asm__("rdata_008C83E4");
extern NFS_COPY_READONLY Rdata_008C83F8 rdata_008C83F8 __asm__("rdata_008C83F8");
extern NFS_COPY_READONLY Rdata_008C8404 rdata_008C8404 __asm__("rdata_008C8404");
extern Data_00905DC4 data_00905DC4 __asm__("data_00905DC4");
extern Data_00905DD0 data_00905DD0 __asm__("data_00905DD0");
extern uint32_t data_00905DD8 __asm__("data_00905DD8");
extern uint32_t data_00905DDC __asm__("data_00905DDC");
extern uint32_t data_00905DE0 __asm__("data_00905DE0");
extern uint32_t data_00905DE4 __asm__("data_00905DE4");
extern uint32_t data_00905DFC __asm__("data_00905DFC");
extern uint32_t data_00905E10 __asm__("data_00905E10");
extern uint32_t data_00905E14 __asm__("data_00905E14");
extern uint8_t data_00905E18 __asm__("data_00905E18");
extern Data_00905E19 data_00905E19 __asm__("data_00905E19");
extern Data_0090D2D0 data_0090D2D0 __asm__("data_0090D2D0");
extern uint32_t data_0090D314 __asm__("data_0090D314");
extern NfsPtr data_0090D320 __asm__("data_0090D320");
extern NfsPtr data_0090D330 __asm__("data_0090D330");
extern uint32_t data_0090D358 __asm__("data_0090D358");
extern uint32_t data_0090D35C __asm__("data_0090D35C");
extern Data_0090D360 data_0090D360 __asm__("data_0090D360");
extern Data_0090D370 data_0090D370 __asm__("data_0090D370");
extern Data_0090D38C data_0090D38C __asm__("data_0090D38C");
extern uint32_t data_0090D3D8 __asm__("data_0090D3D8");
extern uint32_t data_0090D3DC __asm__("data_0090D3DC");
extern uint32_t data_0090D3E0 __asm__("data_0090D3E0");
extern uint32_t data_0090D3E4 __asm__("data_0090D3E4");
extern NfsPtr data_0090D4CC __asm__("data_0090D4CC");
extern Data_0090D4D0 data_0090D4D0 __asm__("data_0090D4D0");
extern NfsCodePtr data_0090D4E0 __asm__("data_0090D4E0");
extern Data_0090D4F0 data_0090D4F0 __asm__("data_0090D4F0");
extern uint32_t bss_00913BF8 __asm__("bss_00913BF8");
extern uint32_t bss_00913BFC __asm__("bss_00913BFC");
extern uint32_t bss_00913C00 __asm__("bss_00913C00");
extern uint32_t bss_00913C04 __asm__("bss_00913C04");
extern uint32_t bss_00913C08 __asm__("bss_00913C08");
extern uint32_t bss_00913C0C __asm__("bss_00913C0C");
extern uint32_t bss_00913C10 __asm__("bss_00913C10");
extern Bss_00913C14 bss_00913C14 __asm__("bss_00913C14");
extern uint32_t bss_0092046C __asm__("bss_0092046C");
extern uint32_t bss_00920470 __asm__("bss_00920470");
extern uint32_t bss_00920474 __asm__("bss_00920474");
extern Bss_00920478 bss_00920478 __asm__("bss_00920478");
extern uint32_t bss_00926114 __asm__("bss_00926114");
extern uint32_t bss_0092C6CC __asm__("bss_0092C6CC");
extern uint32_t bss_0092C6D0 __asm__("bss_0092C6D0");
extern uint32_t bss_0092C6D4 __asm__("bss_0092C6D4");
extern Bss_0092C6D8 bss_0092C6D8 __asm__("bss_0092C6D8");
extern uint32_t bss_0092C6E4 __asm__("bss_0092C6E4");
extern uint32_t bss_0092C6E8 __asm__("bss_0092C6E8");
extern uint32_t bss_0092C6EC __asm__("bss_0092C6EC");
extern uint32_t bss_0092C6F0 __asm__("bss_0092C6F0");
extern uint32_t bss_00938644 __asm__("bss_00938644");
extern uint32_t bss_00938648 __asm__("bss_00938648");
extern uint32_t bss_0093864C __asm__("bss_0093864C");
extern uint32_t bss_00938650 __asm__("bss_00938650");
extern uint32_t bss_00938654 __asm__("bss_00938654");
extern uint32_t bss_00938658 __asm__("bss_00938658");
extern uint32_t bss_0093865C __asm__("bss_0093865C");
extern uint32_t bss_00938660 __asm__("bss_00938660");
extern uint32_t bss_00938664 __asm__("bss_00938664");
extern uint32_t bss_00938668 __asm__("bss_00938668");
extern uint32_t bss_0093866C __asm__("bss_0093866C");
extern uint32_t bss_0093867C __asm__("bss_0093867C");
extern uint32_t bss_00938680 __asm__("bss_00938680");
extern uint32_t bss_00938684 __asm__("bss_00938684");
extern uint32_t bss_00938688 __asm__("bss_00938688");
extern uint32_t bss_0093868C __asm__("bss_0093868C");
extern uint32_t bss_00938690 __asm__("bss_00938690");
extern uint32_t bss_00938694 __asm__("bss_00938694");
extern uint32_t bss_00938698 __asm__("bss_00938698");
extern uint32_t bss_00988ED4 __asm__("bss_00988ED4");
extern uint32_t bss_00988ED8 __asm__("bss_00988ED8");
extern uint32_t bss_00988EDC __asm__("bss_00988EDC");
extern uint32_t bss_00988EE0 __asm__("bss_00988EE0");
extern uint32_t bss_00988EE4 __asm__("bss_00988EE4");
extern uint32_t bss_00988EE8 __asm__("bss_00988EE8");
extern uint32_t bss_00988EEC __asm__("bss_00988EEC");
extern uint32_t bss_00988EF0 __asm__("bss_00988EF0");
extern uint32_t bss_009B08AC __asm__("bss_009B08AC");
extern uint32_t bss_009B08B0 __asm__("bss_009B08B0");
extern uint32_t bss_009B08B4 __asm__("bss_009B08B4");
extern uint32_t bss_009B36E4 __asm__("bss_009B36E4");
extern uint32_t bss_009B36E8 __asm__("bss_009B36E8");
extern uint32_t bss_009B36EC __asm__("bss_009B36EC");
extern uint32_t bss_009B36F0 __asm__("bss_009B36F0");
extern uint32_t bss_009B36F4 __asm__("bss_009B36F4");
extern uint32_t bss_009B36F8 __asm__("bss_009B36F8");
extern uint32_t bss_009B36FC __asm__("bss_009B36FC");
extern uint32_t bss_009B3700 __asm__("bss_009B3700");
extern uint32_t bss_009B3704 __asm__("bss_009B3704");
extern uint32_t bss_009B3708 __asm__("bss_009B3708");
extern uint32_t bss_009B370C __asm__("bss_009B370C");
extern uint32_t bss_009B3710 __asm__("bss_009B3710");
extern uint32_t bss_009B3770 __asm__("bss_009B3770");
extern uint32_t bss_009B3774 __asm__("bss_009B3774");
extern uint32_t bss_009B3778 __asm__("bss_009B3778");
extern uint32_t bss_009B377C __asm__("bss_009B377C");
extern uint32_t bss_009B3A74 __asm__("bss_009B3A74");
extern uint32_t bss_009B3A78 __asm__("bss_009B3A78");
extern uint32_t bss_009B3A7C __asm__("bss_009B3A7C");
extern uint32_t bss_009B3A80 __asm__("bss_009B3A80");
extern uint32_t bss_009B3A84 __asm__("bss_009B3A84");
extern uint32_t bss_009B3A88 __asm__("bss_009B3A88");
extern uint32_t bss_009B3A8C __asm__("bss_009B3A8C");
extern Bss_009B3A90 bss_009B3A90 __asm__("bss_009B3A90");
extern uint32_t bss_009B40A0 __asm__("bss_009B40A0");
extern uint32_t bss_009B40A4 __asm__("bss_009B40A4");
extern uint32_t bss_009B40A8 __asm__("bss_009B40A8");
extern uint32_t bss_009B40AC __asm__("bss_009B40AC");
extern uint32_t bss_009B40E0 __asm__("bss_009B40E0");
extern Bss_009B40EC bss_009B40EC __asm__("bss_009B40EC");
extern NfsPtr bss_009B4168 __asm__("bss_009B4168");
extern uint32_t bss_009B417C __asm__("bss_009B417C");
extern uint32_t bss_009B41C4 __asm__("bss_009B41C4");
extern Bss_009B41CC bss_009B41CC __asm__("bss_009B41CC");
extern Bss_009B41F0 bss_009B41F0 __asm__("bss_009B41F0");
extern Bss_009B41F8 bss_009B41F8 __asm__("bss_009B41F8");
extern uint32_t bss_009B41FC __asm__("bss_009B41FC");
extern uint32_t bss_009B4200 __asm__("bss_009B4200");
extern uint32_t bss_009B4204 __asm__("bss_009B4204");
extern uint32_t bss_009B4208 __asm__("bss_009B4208");
extern uint32_t bss_009B420C __asm__("bss_009B420C");
extern uint32_t bss_009B4210 __asm__("bss_009B4210");
extern uint32_t bss_009B4214 __asm__("bss_009B4214");
extern NfsPtr bss_009B4218 __asm__("bss_009B4218");
extern uint32_t bss_009B421C __asm__("bss_009B421C");
extern Bss_009B4228 bss_009B4228 __asm__("bss_009B4228");
extern Bss_009B4234 bss_009B4234 __asm__("bss_009B4234");
extern Bss_009B42B8 bss_009B42B8 __asm__("bss_009B42B8");
extern uint32_t bss_009B42D4 __asm__("bss_009B42D4");
extern Bss_009B42D8 bss_009B42D8 __asm__("bss_009B42D8");
extern Bss_009B4440 bss_009B4440 __asm__("bss_009B4440");
extern Bss_009B45A8 bss_009B45A8 __asm__("bss_009B45A8");
extern Bss_009B46EC bss_009B46EC __asm__("bss_009B46EC");
extern Bss_009B4708 bss_009B4708 __asm__("bss_009B4708");
extern uint32_t bss_009B4748 __asm__("bss_009B4748");
extern Bss_009B474C bss_009B474C __asm__("bss_009B474C");
extern Bss_009B475C bss_009B475C __asm__("bss_009B475C");
extern Bss_009B479C bss_009B479C __asm__("bss_009B479C");
extern uint32_t bss_009B4B9C __asm__("bss_009B4B9C");
extern Bss_009B4BA0 bss_009B4BA0 __asm__("bss_009B4BA0");
extern Bss_009B4BE0 bss_009B4BE0 __asm__("bss_009B4BE0");
extern uint32_t bss_009B5584 __asm__("bss_009B5584");
extern uint32_t bss_009B5588 __asm__("bss_009B5588");
extern Bss_009B558C bss_009B558C __asm__("bss_009B558C");
extern Bss_009B55AC bss_009B55AC __asm__("bss_009B55AC");
extern uint32_t bss_009B5644 __asm__("bss_009B5644");
extern Bss_009B5648 bss_009B5648 __asm__("bss_009B5648");
extern Bss_009B5658 bss_009B5658 __asm__("bss_009B5658");
extern Bss_009B57D8 bss_009B57D8 __asm__("bss_009B57D8");
extern uint32_t bss_009B584C __asm__("bss_009B584C");
extern Bss_009B5850 bss_009B5850 __asm__("bss_009B5850");
extern uint32_t bss_009B5A90 __asm__("bss_009B5A90");
extern uint32_t bss_009B5A94 __asm__("bss_009B5A94");
extern uint32_t bss_009B5A98 __asm__("bss_009B5A98");
extern uint32_t bss_009B5A9C __asm__("bss_009B5A9C");
extern uint32_t bss_009B5AA0 __asm__("bss_009B5AA0");
extern uint32_t bss_009B5AA4 __asm__("bss_009B5AA4");
extern Bss_009B5AA8 bss_009B5AA8 __asm__("bss_009B5AA8");
extern NfsPtr bss_009B93E4 __asm__("bss_009B93E4");
extern uint32_t bss_009B93E8 __asm__("bss_009B93E8");
extern uint32_t bss_009B93EC __asm__("bss_009B93EC");
extern Bss_009B93F0 bss_009B93F0 __asm__("bss_009B93F0");
extern uint32_t bss_009B9414 __asm__("bss_009B9414");
extern Bss_009B9690 bss_009B9690 __asm__("bss_009B9690");
extern Bss_009B9698 bss_009B9698 __asm__("bss_009B9698");
extern uint32_t bss_009B9D0C __asm__("bss_009B9D0C");
extern uint32_t bss_009B9D10 __asm__("bss_009B9D10");
extern Bss_009B9D14 bss_009B9D14 __asm__("bss_009B9D14");
extern Bss_009B9D28 bss_009B9D28 __asm__("bss_009B9D28");
extern uint32_t bss_009B9D2C __asm__("bss_009B9D2C");
extern uint32_t bss_009B9D30 __asm__("bss_009B9D30");
extern uint32_t bss_009B9D34 __asm__("bss_009B9D34");
extern uint32_t bss_009B9D38 __asm__("bss_009B9D38");
extern uint32_t bss_009B9D3C __asm__("bss_009B9D3C");
extern uint32_t bss_009B9D40 __asm__("bss_009B9D40");
extern uint32_t bss_009B9D44 __asm__("bss_009B9D44");
extern Bss_009B9D48 bss_009B9D48 __asm__("bss_009B9D48");
extern NfsPtr bss_009BB424 __asm__("bss_009BB424");
extern Bss_009BB428 bss_009BB428 __asm__("bss_009BB428");
extern uint32_t bss_009C3620 __asm__("bss_009C3620");
extern uint32_t bss_009C3624 __asm__("bss_009C3624");
extern Bss_009C3628 bss_009C3628 __asm__("bss_009C3628");
extern uint32_t bss_009C36E4 __asm__("bss_009C36E4");
extern uint32_t bss_009C36E8 __asm__("bss_009C36E8");
extern uint32_t bss_009C36F8 __asm__("bss_009C36F8");
extern NfsPtr bss_009C36FC __asm__("bss_009C36FC");
extern NfsPtr bss_009C3700 __asm__("bss_009C3700");
extern NfsPtr bss_009C3704 __asm__("bss_009C3704");
extern uint32_t bss_009C3708 __asm__("bss_009C3708");
extern uint32_t bss_009C370C __asm__("bss_009C370C");
extern Bss_009C3710 bss_009C3710 __asm__("bss_009C3710");
extern uint32_t bss_009C3874 __asm__("bss_009C3874");
extern Bss_009C3878 bss_009C3878 __asm__("bss_009C3878");
extern Bss_009C3880 bss_009C3880 __asm__("bss_009C3880");
extern Bss_009C3CD8 bss_009C3CD8 __asm__("bss_009C3CD8");
extern NfsPtr bss_009C3CFC __asm__("bss_009C3CFC");
extern Bss_009C3D00 bss_009C3D00 __asm__("bss_009C3D00");
extern Bss_009C3D08 bss_009C3D08 __asm__("bss_009C3D08");
extern uint32_t bss_009C3E10 __asm__("bss_009C3E10");
extern uint32_t bss_009C3E14 __asm__("bss_009C3E14");
extern uint32_t bss_009C3E18 __asm__("bss_009C3E18");
extern uint32_t bss_009C3E1C __asm__("bss_009C3E1C");
extern Bss_009C3E20 bss_009C3E20 __asm__("bss_009C3E20");
extern Bss_009C4F78 bss_009C4F78 __asm__("bss_009C4F78");

// The same objects as bytes, for NFS_AT: an address of the object and
// nothing said of its type, as the address was before it had a name.
// A file names an object one way or the other, never both: two
// declarations of one symbol are two objects to GCC.
namespace raw {
extern unsigned char bss_009B40B0[] __asm__("bss_009B40B0");
extern unsigned char bss_009B40E4[] __asm__("bss_009B40E4");
extern unsigned char rdata_00896840[] __asm__("rdata_00896840");
extern unsigned char rdata_00896850[] __asm__("rdata_00896850");
extern unsigned char rdata_00896878[] __asm__("rdata_00896878");
extern unsigned char rdata_00896888[] __asm__("rdata_00896888");
extern unsigned char rdata_008A6750[] __asm__("rdata_008A6750");
extern unsigned char rdata_008A6764[] __asm__("rdata_008A6764");
extern unsigned char rdata_008A8020[] __asm__("rdata_008A8020");
extern unsigned char rdata_008A9490[] __asm__("rdata_008A9490");
extern unsigned char rdata_008A94D0[] __asm__("rdata_008A94D0");
extern unsigned char rdata_008AB128[] __asm__("rdata_008AB128");
extern unsigned char rdata_008AB138[] __asm__("rdata_008AB138");
extern unsigned char rdata_008AB160[] __asm__("rdata_008AB160");
extern unsigned char rdata_008AB170[] __asm__("rdata_008AB170");
extern unsigned char rdata_008AB198[] __asm__("rdata_008AB198");
extern unsigned char rdata_008AB1AC[] __asm__("rdata_008AB1AC");
extern unsigned char rdata_008B0418[] __asm__("rdata_008B0418");
extern unsigned char rdata_008B042C[] __asm__("rdata_008B042C");
extern unsigned char rdata_008B0454[] __asm__("rdata_008B0454");
extern unsigned char rdata_008B0464[] __asm__("rdata_008B0464");
extern unsigned char rdata_008B2BE0[] __asm__("rdata_008B2BE0");
extern unsigned char rdata_008B2F20[] __asm__("rdata_008B2F20");
extern unsigned char rdata_008B45A4[] __asm__("rdata_008B45A4");
extern unsigned char rdata_008B45B4[] __asm__("rdata_008B45B4");
extern unsigned char rdata_008B45C4[] __asm__("rdata_008B45C4");
extern unsigned char rdata_008B45D4[] __asm__("rdata_008B45D4");
extern unsigned char rdata_008B45E4[] __asm__("rdata_008B45E4");
extern unsigned char rdata_008B45F4[] __asm__("rdata_008B45F4");
extern unsigned char rdata_008B4604[] __asm__("rdata_008B4604");
extern unsigned char rdata_008B4614[] __asm__("rdata_008B4614");
extern unsigned char rdata_008B4628[] __asm__("rdata_008B4628");
extern unsigned char rdata_008B463C[] __asm__("rdata_008B463C");
extern unsigned char rdata_008B4650[] __asm__("rdata_008B4650");
extern unsigned char rdata_008B4668[] __asm__("rdata_008B4668");
extern unsigned char rdata_008B4678[] __asm__("rdata_008B4678");
extern unsigned char rdata_008B4688[] __asm__("rdata_008B4688");
extern unsigned char rdata_008B469C[] __asm__("rdata_008B469C");
extern unsigned char rdata_008B46B0[] __asm__("rdata_008B46B0");
extern unsigned char rdata_008B46C4[] __asm__("rdata_008B46C4");
extern unsigned char rdata_008B47F0[] __asm__("rdata_008B47F0");
extern unsigned char rdata_008B4824[] __asm__("rdata_008B4824");
extern unsigned char rdata_008B4B34[] __asm__("rdata_008B4B34");
extern unsigned char rdata_008B4B44[] __asm__("rdata_008B4B44");
extern unsigned char rdata_008B4B50[] __asm__("rdata_008B4B50");
extern unsigned char rdata_008B4B5C[] __asm__("rdata_008B4B5C");
extern unsigned char rdata_008B5B4C[] __asm__("rdata_008B5B4C");
extern unsigned char rdata_008B5B78[] __asm__("rdata_008B5B78");
extern unsigned char rdata_008B6888[] __asm__("rdata_008B6888");
extern unsigned char rdata_008B6890[] __asm__("rdata_008B6890");
extern unsigned char rdata_008B68A8[] __asm__("rdata_008B68A8");
extern unsigned char rdata_008B68B4[] __asm__("rdata_008B68B4");
extern unsigned char rdata_008B68BC[] __asm__("rdata_008B68BC");
extern unsigned char rdata_008B68C4[] __asm__("rdata_008B68C4");
extern unsigned char rdata_008B6A04[] __asm__("rdata_008B6A04");
extern unsigned char rdata_008B6A18[] __asm__("rdata_008B6A18");
extern unsigned char rdata_008B6A2C[] __asm__("rdata_008B6A2C");
extern unsigned char rdata_008B6A3C[] __asm__("rdata_008B6A3C");
extern unsigned char rdata_008B6A50[] __asm__("rdata_008B6A50");
extern unsigned char rdata_008B6A68[] __asm__("rdata_008B6A68");
extern unsigned char rdata_008B6A80[] __asm__("rdata_008B6A80");
extern unsigned char rdata_008B6A94[] __asm__("rdata_008B6A94");
extern unsigned char rdata_008B6AA8[] __asm__("rdata_008B6AA8");
extern unsigned char rdata_008B6ABC[] __asm__("rdata_008B6ABC");
extern unsigned char rdata_008B6AD0[] __asm__("rdata_008B6AD0");
extern unsigned char rdata_008B6AE8[] __asm__("rdata_008B6AE8");
extern unsigned char rdata_008B6AF8[] __asm__("rdata_008B6AF8");
extern unsigned char rdata_008B6B0C[] __asm__("rdata_008B6B0C");
extern unsigned char rdata_008B6B24[] __asm__("rdata_008B6B24");
extern unsigned char rdata_008B6B38[] __asm__("rdata_008B6B38");
extern unsigned char rdata_008B6B4C[] __asm__("rdata_008B6B4C");
extern unsigned char rdata_008B6B64[] __asm__("rdata_008B6B64");
extern unsigned char rdata_008B6B7C[] __asm__("rdata_008B6B7C");
extern unsigned char rdata_008B6B90[] __asm__("rdata_008B6B90");
extern unsigned char rdata_008B6BA8[] __asm__("rdata_008B6BA8");
extern unsigned char rdata_008B6BC0[] __asm__("rdata_008B6BC0");
extern unsigned char rdata_008B6BD4[] __asm__("rdata_008B6BD4");
extern unsigned char rdata_008B6BE8[] __asm__("rdata_008B6BE8");
extern unsigned char rdata_008B6BFC[] __asm__("rdata_008B6BFC");
extern unsigned char rdata_008B6C14[] __asm__("rdata_008B6C14");
extern unsigned char rdata_008B6C2C[] __asm__("rdata_008B6C2C");
extern unsigned char rdata_008B6C3C[] __asm__("rdata_008B6C3C");
extern unsigned char rdata_008B6C58[] __asm__("rdata_008B6C58");
extern unsigned char rdata_008B6C6C[] __asm__("rdata_008B6C6C");
extern unsigned char rdata_008B6C80[] __asm__("rdata_008B6C80");
extern unsigned char rdata_008B6C98[] __asm__("rdata_008B6C98");
extern unsigned char rdata_008B6CAC[] __asm__("rdata_008B6CAC");
extern unsigned char rdata_008B6CC4[] __asm__("rdata_008B6CC4");
extern unsigned char rdata_008B6CD8[] __asm__("rdata_008B6CD8");
extern unsigned char rdata_008B6CE0[] __asm__("rdata_008B6CE0");
extern unsigned char rdata_008B6CE8[] __asm__("rdata_008B6CE8");
extern unsigned char rdata_008B6D00[] __asm__("rdata_008B6D00");
extern unsigned char rdata_008B6D08[] __asm__("rdata_008B6D08");
extern unsigned char rdata_008B6D10[] __asm__("rdata_008B6D10");
extern unsigned char rdata_008B6D18[] __asm__("rdata_008B6D18");
extern unsigned char rdata_008B6D24[] __asm__("rdata_008B6D24");
extern unsigned char rdata_008B6D30[] __asm__("rdata_008B6D30");
extern unsigned char rdata_008B6D38[] __asm__("rdata_008B6D38");
extern unsigned char rdata_008B6D40[] __asm__("rdata_008B6D40");
extern unsigned char rdata_008B6D74[] __asm__("rdata_008B6D74");
extern unsigned char rdata_008B6D7C[] __asm__("rdata_008B6D7C");
extern unsigned char rdata_008B6D84[] __asm__("rdata_008B6D84");
extern unsigned char rdata_008B6D8C[] __asm__("rdata_008B6D8C");
extern unsigned char rdata_008B6D98[] __asm__("rdata_008B6D98");
extern unsigned char rdata_008B6DA0[] __asm__("rdata_008B6DA0");
extern unsigned char rdata_008B6DA8[] __asm__("rdata_008B6DA8");
extern unsigned char rdata_008B6DB4[] __asm__("rdata_008B6DB4");
extern unsigned char rdata_008B6DC0[] __asm__("rdata_008B6DC0");
extern unsigned char rdata_008B6DC8[] __asm__("rdata_008B6DC8");
extern unsigned char rdata_008B6DD8[] __asm__("rdata_008B6DD8");
extern unsigned char rdata_008B6DE0[] __asm__("rdata_008B6DE0");
extern unsigned char rdata_008B6DE8[] __asm__("rdata_008B6DE8");
extern unsigned char rdata_008B6DF0[] __asm__("rdata_008B6DF0");
extern unsigned char rdata_008B6DF8[] __asm__("rdata_008B6DF8");
extern unsigned char rdata_008B6E00[] __asm__("rdata_008B6E00");
extern unsigned char rdata_008B6E10[] __asm__("rdata_008B6E10");
extern unsigned char rdata_008B6E18[] __asm__("rdata_008B6E18");
extern unsigned char rdata_008B6E20[] __asm__("rdata_008B6E20");
extern unsigned char rdata_008B6E28[] __asm__("rdata_008B6E28");
extern unsigned char rdata_008B6E3C[] __asm__("rdata_008B6E3C");
extern unsigned char rdata_008B6E50[] __asm__("rdata_008B6E50");
extern unsigned char rdata_008B6E64[] __asm__("rdata_008B6E64");
extern unsigned char rdata_008B6E6C[] __asm__("rdata_008B6E6C");
extern unsigned char rdata_008B6E74[] __asm__("rdata_008B6E74");
extern unsigned char rdata_008B6E7C[] __asm__("rdata_008B6E7C");
extern unsigned char rdata_008B6E88[] __asm__("rdata_008B6E88");
extern unsigned char rdata_008B6E90[] __asm__("rdata_008B6E90");
extern unsigned char rdata_008B6E9C[] __asm__("rdata_008B6E9C");
extern unsigned char rdata_008B6EA8[] __asm__("rdata_008B6EA8");
extern unsigned char rdata_008B6EB0[] __asm__("rdata_008B6EB0");
extern unsigned char rdata_008B6EB8[] __asm__("rdata_008B6EB8");
extern unsigned char rdata_008B6ECC[] __asm__("rdata_008B6ECC");
extern unsigned char rdata_008B6ED4[] __asm__("rdata_008B6ED4");
extern unsigned char rdata_008B6EDC[] __asm__("rdata_008B6EDC");
extern unsigned char rdata_008B6EE4[] __asm__("rdata_008B6EE4");
extern unsigned char rdata_008B6EEC[] __asm__("rdata_008B6EEC");
extern unsigned char rdata_008B6EF4[] __asm__("rdata_008B6EF4");
extern unsigned char rdata_008B6F04[] __asm__("rdata_008B6F04");
extern unsigned char rdata_008B6F10[] __asm__("rdata_008B6F10");
extern unsigned char rdata_008B6F34[] __asm__("rdata_008B6F34");
extern unsigned char rdata_008B6F54[] __asm__("rdata_008B6F54");
extern unsigned char rdata_008B6F78[] __asm__("rdata_008B6F78");
extern unsigned char rdata_008B6F80[] __asm__("rdata_008B6F80");
extern unsigned char rdata_008B6F9C[] __asm__("rdata_008B6F9C");
extern unsigned char rdata_008B6FA8[] __asm__("rdata_008B6FA8");
extern unsigned char rdata_008B6FB0[] __asm__("rdata_008B6FB0");
extern unsigned char rdata_008B6FB8[] __asm__("rdata_008B6FB8");
extern unsigned char rdata_008B6FC4[] __asm__("rdata_008B6FC4");
extern unsigned char rdata_008B6FE0[] __asm__("rdata_008B6FE0");
extern unsigned char rdata_008B6FEC[] __asm__("rdata_008B6FEC");
extern unsigned char rdata_008B6FF8[] __asm__("rdata_008B6FF8");
extern unsigned char rdata_008B7030[] __asm__("rdata_008B7030");
extern unsigned char rdata_008B7038[] __asm__("rdata_008B7038");
extern unsigned char rdata_008B7040[] __asm__("rdata_008B7040");
extern unsigned char rdata_008B7048[] __asm__("rdata_008B7048");
extern unsigned char rdata_008B7054[] __asm__("rdata_008B7054");
extern unsigned char rdata_008B705C[] __asm__("rdata_008B705C");
extern unsigned char rdata_008B7064[] __asm__("rdata_008B7064");
extern unsigned char rdata_008B706C[] __asm__("rdata_008B706C");
extern unsigned char rdata_008B7074[] __asm__("rdata_008B7074");
extern unsigned char rdata_008B707C[] __asm__("rdata_008B707C");
extern unsigned char rdata_008B7084[] __asm__("rdata_008B7084");
extern unsigned char rdata_008B708C[] __asm__("rdata_008B708C");
extern unsigned char rdata_008B70C8[] __asm__("rdata_008B70C8");
extern unsigned char rdata_008B70D8[] __asm__("rdata_008B70D8");
extern unsigned char rdata_008B70E8[] __asm__("rdata_008B70E8");
extern unsigned char rdata_008B70F4[] __asm__("rdata_008B70F4");
extern unsigned char rdata_008B7100[] __asm__("rdata_008B7100");
extern unsigned char rdata_008B7110[] __asm__("rdata_008B7110");
extern unsigned char rdata_008B7118[] __asm__("rdata_008B7118");
extern unsigned char rdata_008B7124[] __asm__("rdata_008B7124");
extern unsigned char rdata_008B7130[] __asm__("rdata_008B7130");
extern unsigned char rdata_008B7138[] __asm__("rdata_008B7138");
extern unsigned char rdata_008B7150[] __asm__("rdata_008B7150");
extern unsigned char rdata_008B9128[] __asm__("rdata_008B9128");
extern unsigned char rdata_008C24F8[] __asm__("rdata_008C24F8");
extern unsigned char rdata_008C6254[] __asm__("rdata_008C6254");
extern unsigned char rdata_008C625C[] __asm__("rdata_008C625C");
extern unsigned char rdata_008C6268[] __asm__("rdata_008C6268");
extern unsigned char rdata_008C6270[] __asm__("rdata_008C6270");
extern unsigned char rdata_008C627C[] __asm__("rdata_008C627C");
extern unsigned char rdata_008C6284[] __asm__("rdata_008C6284");
extern unsigned char rdata_008C628C[] __asm__("rdata_008C628C");
extern unsigned char rdata_008C6294[] __asm__("rdata_008C6294");
extern unsigned char rdata_008C62BC[] __asm__("rdata_008C62BC");
extern unsigned char rdata_008C62EC[] __asm__("rdata_008C62EC");
extern unsigned char rdata_008C6730[] __asm__("rdata_008C6730");
extern unsigned char rdata_008C6790[] __asm__("rdata_008C6790");
extern unsigned char rdata_008C67A8[] __asm__("rdata_008C67A8");
extern unsigned char rdata_008C67E4[] __asm__("rdata_008C67E4");
extern unsigned char rdata_008C67FC[] __asm__("rdata_008C67FC");
extern unsigned char rdata_008C6804[] __asm__("rdata_008C6804");
extern unsigned char rdata_008C680C[] __asm__("rdata_008C680C");
extern unsigned char rdata_008C6814[] __asm__("rdata_008C6814");
extern unsigned char rdata_008C681C[] __asm__("rdata_008C681C");
extern unsigned char rdata_008C6824[] __asm__("rdata_008C6824");
extern unsigned char rdata_008C6860[] __asm__("rdata_008C6860");
extern unsigned char rdata_008C6868[] __asm__("rdata_008C6868");
extern unsigned char rdata_008C6880[] __asm__("rdata_008C6880");
extern unsigned char rdata_008C6890[] __asm__("rdata_008C6890");
extern unsigned char rdata_008C68A0[] __asm__("rdata_008C68A0");
extern unsigned char rdata_008C68B8[] __asm__("rdata_008C68B8");
extern unsigned char rdata_008C68C0[] __asm__("rdata_008C68C0");
extern unsigned char rdata_008C68C8[] __asm__("rdata_008C68C8");
extern unsigned char rdata_008C68D0[] __asm__("rdata_008C68D0");
extern unsigned char rdata_008C68D8[] __asm__("rdata_008C68D8");
extern unsigned char rdata_008C68E8[] __asm__("rdata_008C68E8");
extern unsigned char rdata_008C694C[] __asm__("rdata_008C694C");
extern unsigned char rdata_008C6954[] __asm__("rdata_008C6954");
extern unsigned char rdata_008C695C[] __asm__("rdata_008C695C");
extern unsigned char rdata_008C6968[] __asm__("rdata_008C6968");
extern unsigned char rdata_008C6974[] __asm__("rdata_008C6974");
extern unsigned char rdata_008C6980[] __asm__("rdata_008C6980");
extern unsigned char rdata_008C6988[] __asm__("rdata_008C6988");
extern unsigned char rdata_008C6994[] __asm__("rdata_008C6994");
extern unsigned char rdata_008C699C[] __asm__("rdata_008C699C");
extern unsigned char rdata_008C69A4[] __asm__("rdata_008C69A4");
extern unsigned char rdata_008C69B0[] __asm__("rdata_008C69B0");
extern unsigned char rdata_008C69B8[] __asm__("rdata_008C69B8");
extern unsigned char rdata_008C69C0[] __asm__("rdata_008C69C0");
extern unsigned char rdata_008C6A30[] __asm__("rdata_008C6A30");
extern unsigned char rdata_008C6A40[] __asm__("rdata_008C6A40");
extern unsigned char rdata_008C6A48[] __asm__("rdata_008C6A48");
extern unsigned char rdata_008C6A54[] __asm__("rdata_008C6A54");
extern unsigned char rdata_008C6A5C[] __asm__("rdata_008C6A5C");
extern unsigned char rdata_008C6A64[] __asm__("rdata_008C6A64");
extern unsigned char rdata_008C6A70[] __asm__("rdata_008C6A70");
extern unsigned char rdata_008C6A78[] __asm__("rdata_008C6A78");
extern unsigned char rdata_008C6A80[] __asm__("rdata_008C6A80");
extern unsigned char rdata_008C6A88[] __asm__("rdata_008C6A88");
extern unsigned char rdata_008C6A90[] __asm__("rdata_008C6A90");
extern unsigned char rdata_008C6A98[] __asm__("rdata_008C6A98");
extern unsigned char rdata_008C6AA0[] __asm__("rdata_008C6AA0");
extern unsigned char rdata_008C6AA8[] __asm__("rdata_008C6AA8");
extern unsigned char rdata_008C6AB0[] __asm__("rdata_008C6AB0");
extern unsigned char rdata_008C6AB8[] __asm__("rdata_008C6AB8");
extern unsigned char rdata_008C6AC0[] __asm__("rdata_008C6AC0");
extern unsigned char rdata_008C6AC8[] __asm__("rdata_008C6AC8");
extern unsigned char rdata_008C6AFC[] __asm__("rdata_008C6AFC");
extern unsigned char rdata_008C6B34[] __asm__("rdata_008C6B34");
extern unsigned char rdata_008C6B40[] __asm__("rdata_008C6B40");
extern unsigned char rdata_008C6B48[] __asm__("rdata_008C6B48");
extern unsigned char rdata_008C6B6C[] __asm__("rdata_008C6B6C");
extern unsigned char rdata_008C6B74[] __asm__("rdata_008C6B74");
extern unsigned char rdata_008C6B80[] __asm__("rdata_008C6B80");
extern unsigned char rdata_008C6B8C[] __asm__("rdata_008C6B8C");
extern unsigned char rdata_008C6B94[] __asm__("rdata_008C6B94");
extern unsigned char rdata_008C6B9C[] __asm__("rdata_008C6B9C");
extern unsigned char rdata_008C6BA8[] __asm__("rdata_008C6BA8");
extern unsigned char rdata_008C6BBC[] __asm__("rdata_008C6BBC");
extern unsigned char rdata_008C6BC4[] __asm__("rdata_008C6BC4");
extern unsigned char rdata_008C6BCC[] __asm__("rdata_008C6BCC");
extern unsigned char rdata_008C6BD8[] __asm__("rdata_008C6BD8");
extern unsigned char rdata_008C6BE4[] __asm__("rdata_008C6BE4");
extern unsigned char rdata_008C6BEC[] __asm__("rdata_008C6BEC");
extern unsigned char rdata_008C6BEE[] __asm__("rdata_008C6BEE");
extern unsigned char rdata_008C6BF0[] __asm__("rdata_008C6BF0");
extern unsigned char rdata_008C6BF8[] __asm__("rdata_008C6BF8");
extern unsigned char rdata_008C6C04[] __asm__("rdata_008C6C04");
extern unsigned char rdata_008C6C0C[] __asm__("rdata_008C6C0C");
extern unsigned char rdata_008C6C18[] __asm__("rdata_008C6C18");
extern unsigned char rdata_008C6C24[] __asm__("rdata_008C6C24");
extern unsigned char rdata_008C6C30[] __asm__("rdata_008C6C30");
extern unsigned char rdata_008C6C3C[] __asm__("rdata_008C6C3C");
extern unsigned char rdata_008C6C48[] __asm__("rdata_008C6C48");
extern unsigned char rdata_008C6C50[] __asm__("rdata_008C6C50");
extern unsigned char rdata_008C6C58[] __asm__("rdata_008C6C58");
extern unsigned char rdata_008C6C64[] __asm__("rdata_008C6C64");
extern unsigned char rdata_008C6C6C[] __asm__("rdata_008C6C6C");
extern unsigned char rdata_008C6C78[] __asm__("rdata_008C6C78");
extern unsigned char rdata_008C6C84[] __asm__("rdata_008C6C84");
extern unsigned char rdata_008C6C90[] __asm__("rdata_008C6C90");
extern unsigned char rdata_008C6C9C[] __asm__("rdata_008C6C9C");
extern unsigned char rdata_008C6CA8[] __asm__("rdata_008C6CA8");
extern unsigned char rdata_008C6CB0[] __asm__("rdata_008C6CB0");
extern unsigned char rdata_008C6CB8[] __asm__("rdata_008C6CB8");
extern unsigned char rdata_008C6CC4[] __asm__("rdata_008C6CC4");
extern unsigned char rdata_008C6CD4[] __asm__("rdata_008C6CD4");
extern unsigned char rdata_008C6CE4[] __asm__("rdata_008C6CE4");
extern unsigned char rdata_008C6D08[] __asm__("rdata_008C6D08");
extern unsigned char rdata_008C6D14[] __asm__("rdata_008C6D14");
extern unsigned char rdata_008C6D24[] __asm__("rdata_008C6D24");
extern unsigned char rdata_008C6D30[] __asm__("rdata_008C6D30");
extern unsigned char rdata_008C6D38[] __asm__("rdata_008C6D38");
extern unsigned char rdata_008C6D44[] __asm__("rdata_008C6D44");
extern unsigned char rdata_008C6D50[] __asm__("rdata_008C6D50");
extern unsigned char rdata_008C6D5C[] __asm__("rdata_008C6D5C");
extern unsigned char rdata_008C6D64[] __asm__("rdata_008C6D64");
extern unsigned char rdata_008C6D6C[] __asm__("rdata_008C6D6C");
extern unsigned char rdata_008C6D74[] __asm__("rdata_008C6D74");
extern unsigned char rdata_008C6D7C[] __asm__("rdata_008C6D7C");
extern unsigned char rdata_008C6D84[] __asm__("rdata_008C6D84");
extern unsigned char rdata_008C6D8C[] __asm__("rdata_008C6D8C");
extern unsigned char rdata_008C6D94[] __asm__("rdata_008C6D94");
extern unsigned char rdata_008C6DC4[] __asm__("rdata_008C6DC4");
extern unsigned char rdata_008C6DE4[] __asm__("rdata_008C6DE4");
extern unsigned char rdata_008C6DF4[] __asm__("rdata_008C6DF4");
extern unsigned char rdata_008C6E04[] __asm__("rdata_008C6E04");
extern unsigned char rdata_008C6E0C[] __asm__("rdata_008C6E0C");
extern unsigned char rdata_008C6E24[] __asm__("rdata_008C6E24");
extern unsigned char rdata_008C6E34[] __asm__("rdata_008C6E34");
extern unsigned char rdata_008C6E48[] __asm__("rdata_008C6E48");
extern unsigned char rdata_008C6E54[] __asm__("rdata_008C6E54");
extern unsigned char rdata_008C6E60[] __asm__("rdata_008C6E60");
extern unsigned char rdata_008C6E70[] __asm__("rdata_008C6E70");
extern unsigned char rdata_008C6E78[] __asm__("rdata_008C6E78");
extern unsigned char rdata_008C6E80[] __asm__("rdata_008C6E80");
extern unsigned char rdata_008C6E88[] __asm__("rdata_008C6E88");
extern unsigned char rdata_008C6E94[] __asm__("rdata_008C6E94");
extern unsigned char rdata_008C6E9C[] __asm__("rdata_008C6E9C");
extern unsigned char rdata_008C6EA8[] __asm__("rdata_008C6EA8");
extern unsigned char rdata_008C6EB0[] __asm__("rdata_008C6EB0");
extern unsigned char rdata_008C6EB8[] __asm__("rdata_008C6EB8");
extern unsigned char rdata_008C6EC0[] __asm__("rdata_008C6EC0");
extern unsigned char rdata_008C6ECC[] __asm__("rdata_008C6ECC");
extern unsigned char rdata_008C6ED4[] __asm__("rdata_008C6ED4");
extern unsigned char rdata_008C6EDC[] __asm__("rdata_008C6EDC");
extern unsigned char rdata_008C6EE4[] __asm__("rdata_008C6EE4");
extern unsigned char rdata_008C6EEC[] __asm__("rdata_008C6EEC");
extern unsigned char rdata_008C6EF4[] __asm__("rdata_008C6EF4");
extern unsigned char rdata_008C6EFC[] __asm__("rdata_008C6EFC");
extern unsigned char rdata_008C6F04[] __asm__("rdata_008C6F04");
extern unsigned char rdata_008C6F0C[] __asm__("rdata_008C6F0C");
extern unsigned char rdata_008C6F18[] __asm__("rdata_008C6F18");
extern unsigned char rdata_008C6F20[] __asm__("rdata_008C6F20");
extern unsigned char rdata_008C6F30[] __asm__("rdata_008C6F30");
extern unsigned char rdata_008C7030[] __asm__("rdata_008C7030");
extern unsigned char rdata_008C7040[] __asm__("rdata_008C7040");
extern unsigned char rdata_008C7048[] __asm__("rdata_008C7048");
extern unsigned char rdata_008C7050[] __asm__("rdata_008C7050");
extern unsigned char rdata_008C705C[] __asm__("rdata_008C705C");
extern unsigned char rdata_008C7064[] __asm__("rdata_008C7064");
extern unsigned char rdata_008C747C[] __asm__("rdata_008C747C");
extern unsigned char rdata_008C74B8[] __asm__("rdata_008C74B8");
extern unsigned char rdata_008C74C0[] __asm__("rdata_008C74C0");
extern unsigned char rdata_008C74C8[] __asm__("rdata_008C74C8");
extern unsigned char rdata_008C7530[] __asm__("rdata_008C7530");
extern unsigned char rdata_008C7540[] __asm__("rdata_008C7540");
extern unsigned char rdata_008C7598[] __asm__("rdata_008C7598");
extern unsigned char rdata_008C75B0[] __asm__("rdata_008C75B0");
extern unsigned char rdata_008C75C4[] __asm__("rdata_008C75C4");
extern unsigned char rdata_008C75E0[] __asm__("rdata_008C75E0");
extern unsigned char rdata_008C75F0[] __asm__("rdata_008C75F0");
extern unsigned char rdata_008C7604[] __asm__("rdata_008C7604");
extern unsigned char rdata_008C760C[] __asm__("rdata_008C760C");
extern unsigned char rdata_008C7614[] __asm__("rdata_008C7614");
extern unsigned char rdata_008C761C[] __asm__("rdata_008C761C");
extern unsigned char rdata_008C7624[] __asm__("rdata_008C7624");
extern unsigned char rdata_008C7630[] __asm__("rdata_008C7630");
extern unsigned char rdata_008C7638[] __asm__("rdata_008C7638");
extern unsigned char rdata_008C7640[] __asm__("rdata_008C7640");
extern unsigned char rdata_008C7654[] __asm__("rdata_008C7654");
extern unsigned char rdata_008C765C[] __asm__("rdata_008C765C");
extern unsigned char rdata_008C7664[] __asm__("rdata_008C7664");
extern unsigned char rdata_008C766C[] __asm__("rdata_008C766C");
extern unsigned char rdata_008C7674[] __asm__("rdata_008C7674");
extern unsigned char rdata_008C767C[] __asm__("rdata_008C767C");
extern unsigned char rdata_008C7684[] __asm__("rdata_008C7684");
extern unsigned char rdata_008C768C[] __asm__("rdata_008C768C");
extern unsigned char rdata_008C7694[] __asm__("rdata_008C7694");
extern unsigned char rdata_008C769C[] __asm__("rdata_008C769C");
extern unsigned char rdata_008C76A8[] __asm__("rdata_008C76A8");
extern unsigned char rdata_008C7798[] __asm__("rdata_008C7798");
extern unsigned char rdata_008C779A[] __asm__("rdata_008C779A");
extern unsigned char rdata_008C7920[] __asm__("rdata_008C7920");
extern unsigned char rdata_008C79B0[] __asm__("rdata_008C79B0");
extern unsigned char rdata_008C79CC[] __asm__("rdata_008C79CC");
extern unsigned char rdata_008C79F4[] __asm__("rdata_008C79F4");
extern unsigned char rdata_008C7A0C[] __asm__("rdata_008C7A0C");
extern unsigned char rdata_008C7A28[] __asm__("rdata_008C7A28");
extern unsigned char rdata_008C7A40[] __asm__("rdata_008C7A40");
extern unsigned char rdata_008C7A58[] __asm__("rdata_008C7A58");
extern unsigned char rdata_008C7A68[] __asm__("rdata_008C7A68");
extern unsigned char rdata_008C7A74[] __asm__("rdata_008C7A74");
extern unsigned char rdata_008C7A80[] __asm__("rdata_008C7A80");
extern unsigned char rdata_008C7A90[] __asm__("rdata_008C7A90");
extern unsigned char rdata_008C7AA0[] __asm__("rdata_008C7AA0");
extern unsigned char rdata_008C7AA5[] __asm__("rdata_008C7AA5");
extern unsigned char rdata_008C7AAC[] __asm__("rdata_008C7AAC");
extern unsigned char rdata_008C7AB8[] __asm__("rdata_008C7AB8");
extern unsigned char rdata_008C7AC0[] __asm__("rdata_008C7AC0");
extern unsigned char rdata_008C7ACC[] __asm__("rdata_008C7ACC");
extern unsigned char rdata_008C7ADC[] __asm__("rdata_008C7ADC");
extern unsigned char rdata_008C8204[] __asm__("rdata_008C8204");
extern unsigned char rdata_008C8210[] __asm__("rdata_008C8210");
extern unsigned char rdata_008C8218[] __asm__("rdata_008C8218");
extern unsigned char rdata_008C8240[] __asm__("rdata_008C8240");
extern unsigned char rdata_008C82B0[] __asm__("rdata_008C82B0");
extern unsigned char rdata_008C8330[] __asm__("rdata_008C8330");
extern unsigned char rdata_008C8368[] __asm__("rdata_008C8368");
extern unsigned char rdata_008C8374[] __asm__("rdata_008C8374");
extern unsigned char rdata_008C837C[] __asm__("rdata_008C837C");
extern unsigned char rdata_008C8388[] __asm__("rdata_008C8388");
extern unsigned char rdata_008C8398[] __asm__("rdata_008C8398");
extern unsigned char rdata_008C83A4[] __asm__("rdata_008C83A4");
extern unsigned char rdata_008C83B0[] __asm__("rdata_008C83B0");
extern unsigned char rdata_008C83E4[] __asm__("rdata_008C83E4");
extern unsigned char rdata_008C83F8[] __asm__("rdata_008C83F8");
extern unsigned char rdata_008C8404[] __asm__("rdata_008C8404");
extern unsigned char data_00905DC4[] __asm__("data_00905DC4");
extern unsigned char data_00905DD0[] __asm__("data_00905DD0");
extern unsigned char data_00905DD8[] __asm__("data_00905DD8");
extern unsigned char data_00905DDC[] __asm__("data_00905DDC");
extern unsigned char data_00905DE0[] __asm__("data_00905DE0");
extern unsigned char data_00905DE4[] __asm__("data_00905DE4");
extern unsigned char data_00905DFC[] __asm__("data_00905DFC");
extern unsigned char data_00905E10[] __asm__("data_00905E10");
extern unsigned char data_00905E14[] __asm__("data_00905E14");
extern unsigned char data_00905E18[] __asm__("data_00905E18");
extern unsigned char data_00905E19[] __asm__("data_00905E19");
extern unsigned char data_0090D2D0[] __asm__("data_0090D2D0");
extern unsigned char data_0090D314[] __asm__("data_0090D314");
extern unsigned char data_0090D320[] __asm__("data_0090D320");
extern unsigned char data_0090D330[] __asm__("data_0090D330");
extern unsigned char data_0090D358[] __asm__("data_0090D358");
extern unsigned char data_0090D35C[] __asm__("data_0090D35C");
extern unsigned char data_0090D360[] __asm__("data_0090D360");
extern unsigned char data_0090D370[] __asm__("data_0090D370");
extern unsigned char data_0090D38C[] __asm__("data_0090D38C");
extern unsigned char data_0090D3D8[] __asm__("data_0090D3D8");
extern unsigned char data_0090D3DC[] __asm__("data_0090D3DC");
extern unsigned char data_0090D3E0[] __asm__("data_0090D3E0");
extern unsigned char data_0090D3E4[] __asm__("data_0090D3E4");
extern unsigned char data_0090D4CC[] __asm__("data_0090D4CC");
extern unsigned char data_0090D4D0[] __asm__("data_0090D4D0");
extern unsigned char data_0090D4E0[] __asm__("data_0090D4E0");
extern unsigned char data_0090D4F0[] __asm__("data_0090D4F0");
extern unsigned char bss_00913BF8[] __asm__("bss_00913BF8");
extern unsigned char bss_00913BFC[] __asm__("bss_00913BFC");
extern unsigned char bss_00913C00[] __asm__("bss_00913C00");
extern unsigned char bss_00913C04[] __asm__("bss_00913C04");
extern unsigned char bss_00913C08[] __asm__("bss_00913C08");
extern unsigned char bss_00913C0C[] __asm__("bss_00913C0C");
extern unsigned char bss_00913C10[] __asm__("bss_00913C10");
extern unsigned char bss_00913C14[] __asm__("bss_00913C14");
extern unsigned char bss_0092046C[] __asm__("bss_0092046C");
extern unsigned char bss_00920470[] __asm__("bss_00920470");
extern unsigned char bss_00920474[] __asm__("bss_00920474");
extern unsigned char bss_00920478[] __asm__("bss_00920478");
extern unsigned char bss_00926114[] __asm__("bss_00926114");
extern unsigned char bss_0092C6CC[] __asm__("bss_0092C6CC");
extern unsigned char bss_0092C6D0[] __asm__("bss_0092C6D0");
extern unsigned char bss_0092C6D4[] __asm__("bss_0092C6D4");
extern unsigned char bss_0092C6D8[] __asm__("bss_0092C6D8");
extern unsigned char bss_0092C6E4[] __asm__("bss_0092C6E4");
extern unsigned char bss_0092C6E8[] __asm__("bss_0092C6E8");
extern unsigned char bss_0092C6EC[] __asm__("bss_0092C6EC");
extern unsigned char bss_0092C6F0[] __asm__("bss_0092C6F0");
extern unsigned char bss_00938644[] __asm__("bss_00938644");
extern unsigned char bss_00938648[] __asm__("bss_00938648");
extern unsigned char bss_0093864C[] __asm__("bss_0093864C");
extern unsigned char bss_00938650[] __asm__("bss_00938650");
extern unsigned char bss_00938654[] __asm__("bss_00938654");
extern unsigned char bss_00938658[] __asm__("bss_00938658");
extern unsigned char bss_0093865C[] __asm__("bss_0093865C");
extern unsigned char bss_00938660[] __asm__("bss_00938660");
extern unsigned char bss_00938664[] __asm__("bss_00938664");
extern unsigned char bss_00938668[] __asm__("bss_00938668");
extern unsigned char bss_0093866C[] __asm__("bss_0093866C");
extern unsigned char bss_0093867C[] __asm__("bss_0093867C");
extern unsigned char bss_00938680[] __asm__("bss_00938680");
extern unsigned char bss_00938684[] __asm__("bss_00938684");
extern unsigned char bss_00938688[] __asm__("bss_00938688");
extern unsigned char bss_0093868C[] __asm__("bss_0093868C");
extern unsigned char bss_00938690[] __asm__("bss_00938690");
extern unsigned char bss_00938694[] __asm__("bss_00938694");
extern unsigned char bss_00938698[] __asm__("bss_00938698");
extern unsigned char bss_00988ED4[] __asm__("bss_00988ED4");
extern unsigned char bss_00988ED8[] __asm__("bss_00988ED8");
extern unsigned char bss_00988EDC[] __asm__("bss_00988EDC");
extern unsigned char bss_00988EE0[] __asm__("bss_00988EE0");
extern unsigned char bss_00988EE4[] __asm__("bss_00988EE4");
extern unsigned char bss_00988EE8[] __asm__("bss_00988EE8");
extern unsigned char bss_00988EEC[] __asm__("bss_00988EEC");
extern unsigned char bss_00988EF0[] __asm__("bss_00988EF0");
extern unsigned char bss_009B08AC[] __asm__("bss_009B08AC");
extern unsigned char bss_009B08B0[] __asm__("bss_009B08B0");
extern unsigned char bss_009B08B4[] __asm__("bss_009B08B4");
extern unsigned char bss_009B36E4[] __asm__("bss_009B36E4");
extern unsigned char bss_009B36E8[] __asm__("bss_009B36E8");
extern unsigned char bss_009B36EC[] __asm__("bss_009B36EC");
extern unsigned char bss_009B36F0[] __asm__("bss_009B36F0");
extern unsigned char bss_009B36F4[] __asm__("bss_009B36F4");
extern unsigned char bss_009B36F8[] __asm__("bss_009B36F8");
extern unsigned char bss_009B36FC[] __asm__("bss_009B36FC");
extern unsigned char bss_009B3700[] __asm__("bss_009B3700");
extern unsigned char bss_009B3704[] __asm__("bss_009B3704");
extern unsigned char bss_009B3708[] __asm__("bss_009B3708");
extern unsigned char bss_009B370C[] __asm__("bss_009B370C");
extern unsigned char bss_009B3710[] __asm__("bss_009B3710");
extern unsigned char bss_009B3770[] __asm__("bss_009B3770");
extern unsigned char bss_009B3774[] __asm__("bss_009B3774");
extern unsigned char bss_009B3778[] __asm__("bss_009B3778");
extern unsigned char bss_009B377C[] __asm__("bss_009B377C");
extern unsigned char bss_009B3A74[] __asm__("bss_009B3A74");
extern unsigned char bss_009B3A78[] __asm__("bss_009B3A78");
extern unsigned char bss_009B3A7C[] __asm__("bss_009B3A7C");
extern unsigned char bss_009B3A80[] __asm__("bss_009B3A80");
extern unsigned char bss_009B3A84[] __asm__("bss_009B3A84");
extern unsigned char bss_009B3A88[] __asm__("bss_009B3A88");
extern unsigned char bss_009B3A8C[] __asm__("bss_009B3A8C");
extern unsigned char bss_009B3A90[] __asm__("bss_009B3A90");
extern unsigned char bss_009B40A0[] __asm__("bss_009B40A0");
extern unsigned char bss_009B40A4[] __asm__("bss_009B40A4");
extern unsigned char bss_009B40A8[] __asm__("bss_009B40A8");
extern unsigned char bss_009B40AC[] __asm__("bss_009B40AC");
extern unsigned char bss_009B40E0[] __asm__("bss_009B40E0");
extern unsigned char bss_009B40EC[] __asm__("bss_009B40EC");
extern unsigned char bss_009B4168[] __asm__("bss_009B4168");
extern unsigned char bss_009B417C[] __asm__("bss_009B417C");
extern unsigned char bss_009B41C4[] __asm__("bss_009B41C4");
extern unsigned char bss_009B41CC[] __asm__("bss_009B41CC");
extern unsigned char bss_009B41F0[] __asm__("bss_009B41F0");
extern unsigned char bss_009B41F8[] __asm__("bss_009B41F8");
extern unsigned char bss_009B41FC[] __asm__("bss_009B41FC");
extern unsigned char bss_009B4200[] __asm__("bss_009B4200");
extern unsigned char bss_009B4204[] __asm__("bss_009B4204");
extern unsigned char bss_009B4208[] __asm__("bss_009B4208");
extern unsigned char bss_009B420C[] __asm__("bss_009B420C");
extern unsigned char bss_009B4210[] __asm__("bss_009B4210");
extern unsigned char bss_009B4214[] __asm__("bss_009B4214");
extern unsigned char bss_009B4218[] __asm__("bss_009B4218");
extern unsigned char bss_009B421C[] __asm__("bss_009B421C");
extern unsigned char bss_009B4228[] __asm__("bss_009B4228");
extern unsigned char bss_009B4234[] __asm__("bss_009B4234");
extern unsigned char bss_009B42B8[] __asm__("bss_009B42B8");
extern unsigned char bss_009B42D4[] __asm__("bss_009B42D4");
extern unsigned char bss_009B42D8[] __asm__("bss_009B42D8");
extern unsigned char bss_009B4440[] __asm__("bss_009B4440");
extern unsigned char bss_009B45A8[] __asm__("bss_009B45A8");
extern unsigned char bss_009B46EC[] __asm__("bss_009B46EC");
extern unsigned char bss_009B4708[] __asm__("bss_009B4708");
extern unsigned char bss_009B4748[] __asm__("bss_009B4748");
extern unsigned char bss_009B474C[] __asm__("bss_009B474C");
extern unsigned char bss_009B475C[] __asm__("bss_009B475C");
extern unsigned char bss_009B479C[] __asm__("bss_009B479C");
extern unsigned char bss_009B4B9C[] __asm__("bss_009B4B9C");
extern unsigned char bss_009B4BA0[] __asm__("bss_009B4BA0");
extern unsigned char bss_009B4BE0[] __asm__("bss_009B4BE0");
extern unsigned char bss_009B5584[] __asm__("bss_009B5584");
extern unsigned char bss_009B5588[] __asm__("bss_009B5588");
extern unsigned char bss_009B558C[] __asm__("bss_009B558C");
extern unsigned char bss_009B55AC[] __asm__("bss_009B55AC");
extern unsigned char bss_009B5644[] __asm__("bss_009B5644");
extern unsigned char bss_009B5648[] __asm__("bss_009B5648");
extern unsigned char bss_009B5658[] __asm__("bss_009B5658");
extern unsigned char bss_009B57D8[] __asm__("bss_009B57D8");
extern unsigned char bss_009B584C[] __asm__("bss_009B584C");
extern unsigned char bss_009B5850[] __asm__("bss_009B5850");
extern unsigned char bss_009B5A90[] __asm__("bss_009B5A90");
extern unsigned char bss_009B5A94[] __asm__("bss_009B5A94");
extern unsigned char bss_009B5A98[] __asm__("bss_009B5A98");
extern unsigned char bss_009B5A9C[] __asm__("bss_009B5A9C");
extern unsigned char bss_009B5AA0[] __asm__("bss_009B5AA0");
extern unsigned char bss_009B5AA4[] __asm__("bss_009B5AA4");
extern unsigned char bss_009B5AA8[] __asm__("bss_009B5AA8");
extern unsigned char bss_009B93E4[] __asm__("bss_009B93E4");
extern unsigned char bss_009B93E8[] __asm__("bss_009B93E8");
extern unsigned char bss_009B93EC[] __asm__("bss_009B93EC");
extern unsigned char bss_009B93F0[] __asm__("bss_009B93F0");
extern unsigned char bss_009B9414[] __asm__("bss_009B9414");
extern unsigned char bss_009B9690[] __asm__("bss_009B9690");
extern unsigned char bss_009B9698[] __asm__("bss_009B9698");
extern unsigned char bss_009B9D0C[] __asm__("bss_009B9D0C");
extern unsigned char bss_009B9D10[] __asm__("bss_009B9D10");
extern unsigned char bss_009B9D14[] __asm__("bss_009B9D14");
extern unsigned char bss_009B9D28[] __asm__("bss_009B9D28");
extern unsigned char bss_009B9D2C[] __asm__("bss_009B9D2C");
extern unsigned char bss_009B9D30[] __asm__("bss_009B9D30");
extern unsigned char bss_009B9D34[] __asm__("bss_009B9D34");
extern unsigned char bss_009B9D38[] __asm__("bss_009B9D38");
extern unsigned char bss_009B9D3C[] __asm__("bss_009B9D3C");
extern unsigned char bss_009B9D40[] __asm__("bss_009B9D40");
extern unsigned char bss_009B9D44[] __asm__("bss_009B9D44");
extern unsigned char bss_009B9D48[] __asm__("bss_009B9D48");
extern unsigned char bss_009BB424[] __asm__("bss_009BB424");
extern unsigned char bss_009BB428[] __asm__("bss_009BB428");
extern unsigned char bss_009C3620[] __asm__("bss_009C3620");
extern unsigned char bss_009C3624[] __asm__("bss_009C3624");
extern unsigned char bss_009C3628[] __asm__("bss_009C3628");
extern unsigned char bss_009C36E4[] __asm__("bss_009C36E4");
extern unsigned char bss_009C36E8[] __asm__("bss_009C36E8");
extern unsigned char bss_009C36F8[] __asm__("bss_009C36F8");
extern unsigned char bss_009C36FC[] __asm__("bss_009C36FC");
extern unsigned char bss_009C3700[] __asm__("bss_009C3700");
extern unsigned char bss_009C3704[] __asm__("bss_009C3704");
extern unsigned char bss_009C3708[] __asm__("bss_009C3708");
extern unsigned char bss_009C370C[] __asm__("bss_009C370C");
extern unsigned char bss_009C3710[] __asm__("bss_009C3710");
extern unsigned char bss_009C3874[] __asm__("bss_009C3874");
extern unsigned char bss_009C3878[] __asm__("bss_009C3878");
extern unsigned char bss_009C3880[] __asm__("bss_009C3880");
extern unsigned char bss_009C3CD8[] __asm__("bss_009C3CD8");
extern unsigned char bss_009C3CFC[] __asm__("bss_009C3CFC");
extern unsigned char bss_009C3D00[] __asm__("bss_009C3D00");
extern unsigned char bss_009C3D08[] __asm__("bss_009C3D08");
extern unsigned char bss_009C3E10[] __asm__("bss_009C3E10");
extern unsigned char bss_009C3E14[] __asm__("bss_009C3E14");
extern unsigned char bss_009C3E18[] __asm__("bss_009C3E18");
extern unsigned char bss_009C3E1C[] __asm__("bss_009C3E1C");
extern unsigned char bss_009C3E20[] __asm__("bss_009C3E20");
extern unsigned char bss_009C4F78[] __asm__("bss_009C4F78");
}  // namespace raw

// The original's address of each label: the label is the address.
namespace at {
inline constexpr unsigned bss_009B40B0 = 0x009B40B0u;
inline constexpr unsigned bss_009B40E4 = 0x009B40E4u;
inline constexpr unsigned rdata_00896840 = 0x00896840u;
inline constexpr unsigned rdata_00896850 = 0x00896850u;
inline constexpr unsigned rdata_00896878 = 0x00896878u;
inline constexpr unsigned rdata_00896888 = 0x00896888u;
inline constexpr unsigned rdata_008A6750 = 0x008A6750u;
inline constexpr unsigned rdata_008A6764 = 0x008A6764u;
inline constexpr unsigned rdata_008A8020 = 0x008A8020u;
inline constexpr unsigned rdata_008A9490 = 0x008A9490u;
inline constexpr unsigned rdata_008A94D0 = 0x008A94D0u;
inline constexpr unsigned rdata_008AB128 = 0x008AB128u;
inline constexpr unsigned rdata_008AB138 = 0x008AB138u;
inline constexpr unsigned rdata_008AB160 = 0x008AB160u;
inline constexpr unsigned rdata_008AB170 = 0x008AB170u;
inline constexpr unsigned rdata_008AB198 = 0x008AB198u;
inline constexpr unsigned rdata_008AB1AC = 0x008AB1ACu;
inline constexpr unsigned rdata_008B0418 = 0x008B0418u;
inline constexpr unsigned rdata_008B042C = 0x008B042Cu;
inline constexpr unsigned rdata_008B0454 = 0x008B0454u;
inline constexpr unsigned rdata_008B0464 = 0x008B0464u;
inline constexpr unsigned rdata_008B2BE0 = 0x008B2BE0u;
inline constexpr unsigned rdata_008B2F20 = 0x008B2F20u;
inline constexpr unsigned rdata_008B45A4 = 0x008B45A4u;
inline constexpr unsigned rdata_008B45B4 = 0x008B45B4u;
inline constexpr unsigned rdata_008B45C4 = 0x008B45C4u;
inline constexpr unsigned rdata_008B45D4 = 0x008B45D4u;
inline constexpr unsigned rdata_008B45E4 = 0x008B45E4u;
inline constexpr unsigned rdata_008B45F4 = 0x008B45F4u;
inline constexpr unsigned rdata_008B4604 = 0x008B4604u;
inline constexpr unsigned rdata_008B4614 = 0x008B4614u;
inline constexpr unsigned rdata_008B4628 = 0x008B4628u;
inline constexpr unsigned rdata_008B463C = 0x008B463Cu;
inline constexpr unsigned rdata_008B4650 = 0x008B4650u;
inline constexpr unsigned rdata_008B4668 = 0x008B4668u;
inline constexpr unsigned rdata_008B4678 = 0x008B4678u;
inline constexpr unsigned rdata_008B4688 = 0x008B4688u;
inline constexpr unsigned rdata_008B469C = 0x008B469Cu;
inline constexpr unsigned rdata_008B46B0 = 0x008B46B0u;
inline constexpr unsigned rdata_008B46C4 = 0x008B46C4u;
inline constexpr unsigned rdata_008B47F0 = 0x008B47F0u;
inline constexpr unsigned rdata_008B4824 = 0x008B4824u;
inline constexpr unsigned rdata_008B4B34 = 0x008B4B34u;
inline constexpr unsigned rdata_008B4B44 = 0x008B4B44u;
inline constexpr unsigned rdata_008B4B50 = 0x008B4B50u;
inline constexpr unsigned rdata_008B4B5C = 0x008B4B5Cu;
inline constexpr unsigned rdata_008B5B4C = 0x008B5B4Cu;
inline constexpr unsigned rdata_008B5B78 = 0x008B5B78u;
inline constexpr unsigned rdata_008B6888 = 0x008B6888u;
inline constexpr unsigned rdata_008B6890 = 0x008B6890u;
inline constexpr unsigned rdata_008B68A8 = 0x008B68A8u;
inline constexpr unsigned rdata_008B68B4 = 0x008B68B4u;
inline constexpr unsigned rdata_008B68BC = 0x008B68BCu;
inline constexpr unsigned rdata_008B68C4 = 0x008B68C4u;
inline constexpr unsigned rdata_008B6A04 = 0x008B6A04u;
inline constexpr unsigned rdata_008B6A18 = 0x008B6A18u;
inline constexpr unsigned rdata_008B6A2C = 0x008B6A2Cu;
inline constexpr unsigned rdata_008B6A3C = 0x008B6A3Cu;
inline constexpr unsigned rdata_008B6A50 = 0x008B6A50u;
inline constexpr unsigned rdata_008B6A68 = 0x008B6A68u;
inline constexpr unsigned rdata_008B6A80 = 0x008B6A80u;
inline constexpr unsigned rdata_008B6A94 = 0x008B6A94u;
inline constexpr unsigned rdata_008B6AA8 = 0x008B6AA8u;
inline constexpr unsigned rdata_008B6ABC = 0x008B6ABCu;
inline constexpr unsigned rdata_008B6AD0 = 0x008B6AD0u;
inline constexpr unsigned rdata_008B6AE8 = 0x008B6AE8u;
inline constexpr unsigned rdata_008B6AF8 = 0x008B6AF8u;
inline constexpr unsigned rdata_008B6B0C = 0x008B6B0Cu;
inline constexpr unsigned rdata_008B6B24 = 0x008B6B24u;
inline constexpr unsigned rdata_008B6B38 = 0x008B6B38u;
inline constexpr unsigned rdata_008B6B4C = 0x008B6B4Cu;
inline constexpr unsigned rdata_008B6B64 = 0x008B6B64u;
inline constexpr unsigned rdata_008B6B7C = 0x008B6B7Cu;
inline constexpr unsigned rdata_008B6B90 = 0x008B6B90u;
inline constexpr unsigned rdata_008B6BA8 = 0x008B6BA8u;
inline constexpr unsigned rdata_008B6BC0 = 0x008B6BC0u;
inline constexpr unsigned rdata_008B6BD4 = 0x008B6BD4u;
inline constexpr unsigned rdata_008B6BE8 = 0x008B6BE8u;
inline constexpr unsigned rdata_008B6BFC = 0x008B6BFCu;
inline constexpr unsigned rdata_008B6C14 = 0x008B6C14u;
inline constexpr unsigned rdata_008B6C2C = 0x008B6C2Cu;
inline constexpr unsigned rdata_008B6C3C = 0x008B6C3Cu;
inline constexpr unsigned rdata_008B6C58 = 0x008B6C58u;
inline constexpr unsigned rdata_008B6C6C = 0x008B6C6Cu;
inline constexpr unsigned rdata_008B6C80 = 0x008B6C80u;
inline constexpr unsigned rdata_008B6C98 = 0x008B6C98u;
inline constexpr unsigned rdata_008B6CAC = 0x008B6CACu;
inline constexpr unsigned rdata_008B6CC4 = 0x008B6CC4u;
inline constexpr unsigned rdata_008B6CD8 = 0x008B6CD8u;
inline constexpr unsigned rdata_008B6CE0 = 0x008B6CE0u;
inline constexpr unsigned rdata_008B6CE8 = 0x008B6CE8u;
inline constexpr unsigned rdata_008B6D00 = 0x008B6D00u;
inline constexpr unsigned rdata_008B6D08 = 0x008B6D08u;
inline constexpr unsigned rdata_008B6D10 = 0x008B6D10u;
inline constexpr unsigned rdata_008B6D18 = 0x008B6D18u;
inline constexpr unsigned rdata_008B6D24 = 0x008B6D24u;
inline constexpr unsigned rdata_008B6D30 = 0x008B6D30u;
inline constexpr unsigned rdata_008B6D38 = 0x008B6D38u;
inline constexpr unsigned rdata_008B6D40 = 0x008B6D40u;
inline constexpr unsigned rdata_008B6D74 = 0x008B6D74u;
inline constexpr unsigned rdata_008B6D7C = 0x008B6D7Cu;
inline constexpr unsigned rdata_008B6D84 = 0x008B6D84u;
inline constexpr unsigned rdata_008B6D8C = 0x008B6D8Cu;
inline constexpr unsigned rdata_008B6D98 = 0x008B6D98u;
inline constexpr unsigned rdata_008B6DA0 = 0x008B6DA0u;
inline constexpr unsigned rdata_008B6DA8 = 0x008B6DA8u;
inline constexpr unsigned rdata_008B6DB4 = 0x008B6DB4u;
inline constexpr unsigned rdata_008B6DC0 = 0x008B6DC0u;
inline constexpr unsigned rdata_008B6DC8 = 0x008B6DC8u;
inline constexpr unsigned rdata_008B6DD8 = 0x008B6DD8u;
inline constexpr unsigned rdata_008B6DE0 = 0x008B6DE0u;
inline constexpr unsigned rdata_008B6DE8 = 0x008B6DE8u;
inline constexpr unsigned rdata_008B6DF0 = 0x008B6DF0u;
inline constexpr unsigned rdata_008B6DF8 = 0x008B6DF8u;
inline constexpr unsigned rdata_008B6E00 = 0x008B6E00u;
inline constexpr unsigned rdata_008B6E10 = 0x008B6E10u;
inline constexpr unsigned rdata_008B6E18 = 0x008B6E18u;
inline constexpr unsigned rdata_008B6E20 = 0x008B6E20u;
inline constexpr unsigned rdata_008B6E28 = 0x008B6E28u;
inline constexpr unsigned rdata_008B6E3C = 0x008B6E3Cu;
inline constexpr unsigned rdata_008B6E50 = 0x008B6E50u;
inline constexpr unsigned rdata_008B6E64 = 0x008B6E64u;
inline constexpr unsigned rdata_008B6E6C = 0x008B6E6Cu;
inline constexpr unsigned rdata_008B6E74 = 0x008B6E74u;
inline constexpr unsigned rdata_008B6E7C = 0x008B6E7Cu;
inline constexpr unsigned rdata_008B6E88 = 0x008B6E88u;
inline constexpr unsigned rdata_008B6E90 = 0x008B6E90u;
inline constexpr unsigned rdata_008B6E9C = 0x008B6E9Cu;
inline constexpr unsigned rdata_008B6EA8 = 0x008B6EA8u;
inline constexpr unsigned rdata_008B6EB0 = 0x008B6EB0u;
inline constexpr unsigned rdata_008B6EB8 = 0x008B6EB8u;
inline constexpr unsigned rdata_008B6ECC = 0x008B6ECCu;
inline constexpr unsigned rdata_008B6ED4 = 0x008B6ED4u;
inline constexpr unsigned rdata_008B6EDC = 0x008B6EDCu;
inline constexpr unsigned rdata_008B6EE4 = 0x008B6EE4u;
inline constexpr unsigned rdata_008B6EEC = 0x008B6EECu;
inline constexpr unsigned rdata_008B6EF4 = 0x008B6EF4u;
inline constexpr unsigned rdata_008B6F04 = 0x008B6F04u;
inline constexpr unsigned rdata_008B6F10 = 0x008B6F10u;
inline constexpr unsigned rdata_008B6F34 = 0x008B6F34u;
inline constexpr unsigned rdata_008B6F54 = 0x008B6F54u;
inline constexpr unsigned rdata_008B6F78 = 0x008B6F78u;
inline constexpr unsigned rdata_008B6F80 = 0x008B6F80u;
inline constexpr unsigned rdata_008B6F9C = 0x008B6F9Cu;
inline constexpr unsigned rdata_008B6FA8 = 0x008B6FA8u;
inline constexpr unsigned rdata_008B6FB0 = 0x008B6FB0u;
inline constexpr unsigned rdata_008B6FB8 = 0x008B6FB8u;
inline constexpr unsigned rdata_008B6FC4 = 0x008B6FC4u;
inline constexpr unsigned rdata_008B6FE0 = 0x008B6FE0u;
inline constexpr unsigned rdata_008B6FEC = 0x008B6FECu;
inline constexpr unsigned rdata_008B6FF8 = 0x008B6FF8u;
inline constexpr unsigned rdata_008B7030 = 0x008B7030u;
inline constexpr unsigned rdata_008B7038 = 0x008B7038u;
inline constexpr unsigned rdata_008B7040 = 0x008B7040u;
inline constexpr unsigned rdata_008B7048 = 0x008B7048u;
inline constexpr unsigned rdata_008B7054 = 0x008B7054u;
inline constexpr unsigned rdata_008B705C = 0x008B705Cu;
inline constexpr unsigned rdata_008B7064 = 0x008B7064u;
inline constexpr unsigned rdata_008B706C = 0x008B706Cu;
inline constexpr unsigned rdata_008B7074 = 0x008B7074u;
inline constexpr unsigned rdata_008B707C = 0x008B707Cu;
inline constexpr unsigned rdata_008B7084 = 0x008B7084u;
inline constexpr unsigned rdata_008B708C = 0x008B708Cu;
inline constexpr unsigned rdata_008B70C8 = 0x008B70C8u;
inline constexpr unsigned rdata_008B70D8 = 0x008B70D8u;
inline constexpr unsigned rdata_008B70E8 = 0x008B70E8u;
inline constexpr unsigned rdata_008B70F4 = 0x008B70F4u;
inline constexpr unsigned rdata_008B7100 = 0x008B7100u;
inline constexpr unsigned rdata_008B7110 = 0x008B7110u;
inline constexpr unsigned rdata_008B7118 = 0x008B7118u;
inline constexpr unsigned rdata_008B7124 = 0x008B7124u;
inline constexpr unsigned rdata_008B7130 = 0x008B7130u;
inline constexpr unsigned rdata_008B7138 = 0x008B7138u;
inline constexpr unsigned rdata_008B7150 = 0x008B7150u;
inline constexpr unsigned rdata_008B9128 = 0x008B9128u;
inline constexpr unsigned rdata_008C24F8 = 0x008C24F8u;
inline constexpr unsigned rdata_008C6254 = 0x008C6254u;
inline constexpr unsigned rdata_008C625C = 0x008C625Cu;
inline constexpr unsigned rdata_008C6268 = 0x008C6268u;
inline constexpr unsigned rdata_008C6270 = 0x008C6270u;
inline constexpr unsigned rdata_008C627C = 0x008C627Cu;
inline constexpr unsigned rdata_008C6284 = 0x008C6284u;
inline constexpr unsigned rdata_008C628C = 0x008C628Cu;
inline constexpr unsigned rdata_008C6294 = 0x008C6294u;
inline constexpr unsigned rdata_008C62BC = 0x008C62BCu;
inline constexpr unsigned rdata_008C62EC = 0x008C62ECu;
inline constexpr unsigned rdata_008C6730 = 0x008C6730u;
inline constexpr unsigned rdata_008C6790 = 0x008C6790u;
inline constexpr unsigned rdata_008C67A8 = 0x008C67A8u;
inline constexpr unsigned rdata_008C67E4 = 0x008C67E4u;
inline constexpr unsigned rdata_008C67FC = 0x008C67FCu;
inline constexpr unsigned rdata_008C6804 = 0x008C6804u;
inline constexpr unsigned rdata_008C680C = 0x008C680Cu;
inline constexpr unsigned rdata_008C6814 = 0x008C6814u;
inline constexpr unsigned rdata_008C681C = 0x008C681Cu;
inline constexpr unsigned rdata_008C6824 = 0x008C6824u;
inline constexpr unsigned rdata_008C6860 = 0x008C6860u;
inline constexpr unsigned rdata_008C6868 = 0x008C6868u;
inline constexpr unsigned rdata_008C6880 = 0x008C6880u;
inline constexpr unsigned rdata_008C6890 = 0x008C6890u;
inline constexpr unsigned rdata_008C68A0 = 0x008C68A0u;
inline constexpr unsigned rdata_008C68B8 = 0x008C68B8u;
inline constexpr unsigned rdata_008C68C0 = 0x008C68C0u;
inline constexpr unsigned rdata_008C68C8 = 0x008C68C8u;
inline constexpr unsigned rdata_008C68D0 = 0x008C68D0u;
inline constexpr unsigned rdata_008C68D8 = 0x008C68D8u;
inline constexpr unsigned rdata_008C68E8 = 0x008C68E8u;
inline constexpr unsigned rdata_008C694C = 0x008C694Cu;
inline constexpr unsigned rdata_008C6954 = 0x008C6954u;
inline constexpr unsigned rdata_008C695C = 0x008C695Cu;
inline constexpr unsigned rdata_008C6968 = 0x008C6968u;
inline constexpr unsigned rdata_008C6974 = 0x008C6974u;
inline constexpr unsigned rdata_008C6980 = 0x008C6980u;
inline constexpr unsigned rdata_008C6988 = 0x008C6988u;
inline constexpr unsigned rdata_008C6994 = 0x008C6994u;
inline constexpr unsigned rdata_008C699C = 0x008C699Cu;
inline constexpr unsigned rdata_008C69A4 = 0x008C69A4u;
inline constexpr unsigned rdata_008C69B0 = 0x008C69B0u;
inline constexpr unsigned rdata_008C69B8 = 0x008C69B8u;
inline constexpr unsigned rdata_008C69C0 = 0x008C69C0u;
inline constexpr unsigned rdata_008C6A30 = 0x008C6A30u;
inline constexpr unsigned rdata_008C6A40 = 0x008C6A40u;
inline constexpr unsigned rdata_008C6A48 = 0x008C6A48u;
inline constexpr unsigned rdata_008C6A54 = 0x008C6A54u;
inline constexpr unsigned rdata_008C6A5C = 0x008C6A5Cu;
inline constexpr unsigned rdata_008C6A64 = 0x008C6A64u;
inline constexpr unsigned rdata_008C6A70 = 0x008C6A70u;
inline constexpr unsigned rdata_008C6A78 = 0x008C6A78u;
inline constexpr unsigned rdata_008C6A80 = 0x008C6A80u;
inline constexpr unsigned rdata_008C6A88 = 0x008C6A88u;
inline constexpr unsigned rdata_008C6A90 = 0x008C6A90u;
inline constexpr unsigned rdata_008C6A98 = 0x008C6A98u;
inline constexpr unsigned rdata_008C6AA0 = 0x008C6AA0u;
inline constexpr unsigned rdata_008C6AA8 = 0x008C6AA8u;
inline constexpr unsigned rdata_008C6AB0 = 0x008C6AB0u;
inline constexpr unsigned rdata_008C6AB8 = 0x008C6AB8u;
inline constexpr unsigned rdata_008C6AC0 = 0x008C6AC0u;
inline constexpr unsigned rdata_008C6AC8 = 0x008C6AC8u;
inline constexpr unsigned rdata_008C6AFC = 0x008C6AFCu;
inline constexpr unsigned rdata_008C6B34 = 0x008C6B34u;
inline constexpr unsigned rdata_008C6B40 = 0x008C6B40u;
inline constexpr unsigned rdata_008C6B48 = 0x008C6B48u;
inline constexpr unsigned rdata_008C6B6C = 0x008C6B6Cu;
inline constexpr unsigned rdata_008C6B74 = 0x008C6B74u;
inline constexpr unsigned rdata_008C6B80 = 0x008C6B80u;
inline constexpr unsigned rdata_008C6B8C = 0x008C6B8Cu;
inline constexpr unsigned rdata_008C6B94 = 0x008C6B94u;
inline constexpr unsigned rdata_008C6B9C = 0x008C6B9Cu;
inline constexpr unsigned rdata_008C6BA8 = 0x008C6BA8u;
inline constexpr unsigned rdata_008C6BBC = 0x008C6BBCu;
inline constexpr unsigned rdata_008C6BC4 = 0x008C6BC4u;
inline constexpr unsigned rdata_008C6BCC = 0x008C6BCCu;
inline constexpr unsigned rdata_008C6BD8 = 0x008C6BD8u;
inline constexpr unsigned rdata_008C6BE4 = 0x008C6BE4u;
inline constexpr unsigned rdata_008C6BEC = 0x008C6BECu;
inline constexpr unsigned rdata_008C6BEE = 0x008C6BEEu;
inline constexpr unsigned rdata_008C6BF0 = 0x008C6BF0u;
inline constexpr unsigned rdata_008C6BF8 = 0x008C6BF8u;
inline constexpr unsigned rdata_008C6C04 = 0x008C6C04u;
inline constexpr unsigned rdata_008C6C0C = 0x008C6C0Cu;
inline constexpr unsigned rdata_008C6C18 = 0x008C6C18u;
inline constexpr unsigned rdata_008C6C24 = 0x008C6C24u;
inline constexpr unsigned rdata_008C6C30 = 0x008C6C30u;
inline constexpr unsigned rdata_008C6C3C = 0x008C6C3Cu;
inline constexpr unsigned rdata_008C6C48 = 0x008C6C48u;
inline constexpr unsigned rdata_008C6C50 = 0x008C6C50u;
inline constexpr unsigned rdata_008C6C58 = 0x008C6C58u;
inline constexpr unsigned rdata_008C6C64 = 0x008C6C64u;
inline constexpr unsigned rdata_008C6C6C = 0x008C6C6Cu;
inline constexpr unsigned rdata_008C6C78 = 0x008C6C78u;
inline constexpr unsigned rdata_008C6C84 = 0x008C6C84u;
inline constexpr unsigned rdata_008C6C90 = 0x008C6C90u;
inline constexpr unsigned rdata_008C6C9C = 0x008C6C9Cu;
inline constexpr unsigned rdata_008C6CA8 = 0x008C6CA8u;
inline constexpr unsigned rdata_008C6CB0 = 0x008C6CB0u;
inline constexpr unsigned rdata_008C6CB8 = 0x008C6CB8u;
inline constexpr unsigned rdata_008C6CC4 = 0x008C6CC4u;
inline constexpr unsigned rdata_008C6CD4 = 0x008C6CD4u;
inline constexpr unsigned rdata_008C6CE4 = 0x008C6CE4u;
inline constexpr unsigned rdata_008C6D08 = 0x008C6D08u;
inline constexpr unsigned rdata_008C6D14 = 0x008C6D14u;
inline constexpr unsigned rdata_008C6D24 = 0x008C6D24u;
inline constexpr unsigned rdata_008C6D30 = 0x008C6D30u;
inline constexpr unsigned rdata_008C6D38 = 0x008C6D38u;
inline constexpr unsigned rdata_008C6D44 = 0x008C6D44u;
inline constexpr unsigned rdata_008C6D50 = 0x008C6D50u;
inline constexpr unsigned rdata_008C6D5C = 0x008C6D5Cu;
inline constexpr unsigned rdata_008C6D64 = 0x008C6D64u;
inline constexpr unsigned rdata_008C6D6C = 0x008C6D6Cu;
inline constexpr unsigned rdata_008C6D74 = 0x008C6D74u;
inline constexpr unsigned rdata_008C6D7C = 0x008C6D7Cu;
inline constexpr unsigned rdata_008C6D84 = 0x008C6D84u;
inline constexpr unsigned rdata_008C6D8C = 0x008C6D8Cu;
inline constexpr unsigned rdata_008C6D94 = 0x008C6D94u;
inline constexpr unsigned rdata_008C6DC4 = 0x008C6DC4u;
inline constexpr unsigned rdata_008C6DE4 = 0x008C6DE4u;
inline constexpr unsigned rdata_008C6DF4 = 0x008C6DF4u;
inline constexpr unsigned rdata_008C6E04 = 0x008C6E04u;
inline constexpr unsigned rdata_008C6E0C = 0x008C6E0Cu;
inline constexpr unsigned rdata_008C6E24 = 0x008C6E24u;
inline constexpr unsigned rdata_008C6E34 = 0x008C6E34u;
inline constexpr unsigned rdata_008C6E48 = 0x008C6E48u;
inline constexpr unsigned rdata_008C6E54 = 0x008C6E54u;
inline constexpr unsigned rdata_008C6E60 = 0x008C6E60u;
inline constexpr unsigned rdata_008C6E70 = 0x008C6E70u;
inline constexpr unsigned rdata_008C6E78 = 0x008C6E78u;
inline constexpr unsigned rdata_008C6E80 = 0x008C6E80u;
inline constexpr unsigned rdata_008C6E88 = 0x008C6E88u;
inline constexpr unsigned rdata_008C6E94 = 0x008C6E94u;
inline constexpr unsigned rdata_008C6E9C = 0x008C6E9Cu;
inline constexpr unsigned rdata_008C6EA8 = 0x008C6EA8u;
inline constexpr unsigned rdata_008C6EB0 = 0x008C6EB0u;
inline constexpr unsigned rdata_008C6EB8 = 0x008C6EB8u;
inline constexpr unsigned rdata_008C6EC0 = 0x008C6EC0u;
inline constexpr unsigned rdata_008C6ECC = 0x008C6ECCu;
inline constexpr unsigned rdata_008C6ED4 = 0x008C6ED4u;
inline constexpr unsigned rdata_008C6EDC = 0x008C6EDCu;
inline constexpr unsigned rdata_008C6EE4 = 0x008C6EE4u;
inline constexpr unsigned rdata_008C6EEC = 0x008C6EECu;
inline constexpr unsigned rdata_008C6EF4 = 0x008C6EF4u;
inline constexpr unsigned rdata_008C6EFC = 0x008C6EFCu;
inline constexpr unsigned rdata_008C6F04 = 0x008C6F04u;
inline constexpr unsigned rdata_008C6F0C = 0x008C6F0Cu;
inline constexpr unsigned rdata_008C6F18 = 0x008C6F18u;
inline constexpr unsigned rdata_008C6F20 = 0x008C6F20u;
inline constexpr unsigned rdata_008C6F30 = 0x008C6F30u;
inline constexpr unsigned rdata_008C7030 = 0x008C7030u;
inline constexpr unsigned rdata_008C7040 = 0x008C7040u;
inline constexpr unsigned rdata_008C7048 = 0x008C7048u;
inline constexpr unsigned rdata_008C7050 = 0x008C7050u;
inline constexpr unsigned rdata_008C705C = 0x008C705Cu;
inline constexpr unsigned rdata_008C7064 = 0x008C7064u;
inline constexpr unsigned rdata_008C747C = 0x008C747Cu;
inline constexpr unsigned rdata_008C74B8 = 0x008C74B8u;
inline constexpr unsigned rdata_008C74C0 = 0x008C74C0u;
inline constexpr unsigned rdata_008C74C8 = 0x008C74C8u;
inline constexpr unsigned rdata_008C7530 = 0x008C7530u;
inline constexpr unsigned rdata_008C7540 = 0x008C7540u;
inline constexpr unsigned rdata_008C7598 = 0x008C7598u;
inline constexpr unsigned rdata_008C75B0 = 0x008C75B0u;
inline constexpr unsigned rdata_008C75C4 = 0x008C75C4u;
inline constexpr unsigned rdata_008C75E0 = 0x008C75E0u;
inline constexpr unsigned rdata_008C75F0 = 0x008C75F0u;
inline constexpr unsigned rdata_008C7604 = 0x008C7604u;
inline constexpr unsigned rdata_008C760C = 0x008C760Cu;
inline constexpr unsigned rdata_008C7614 = 0x008C7614u;
inline constexpr unsigned rdata_008C761C = 0x008C761Cu;
inline constexpr unsigned rdata_008C7624 = 0x008C7624u;
inline constexpr unsigned rdata_008C7630 = 0x008C7630u;
inline constexpr unsigned rdata_008C7638 = 0x008C7638u;
inline constexpr unsigned rdata_008C7640 = 0x008C7640u;
inline constexpr unsigned rdata_008C7654 = 0x008C7654u;
inline constexpr unsigned rdata_008C765C = 0x008C765Cu;
inline constexpr unsigned rdata_008C7664 = 0x008C7664u;
inline constexpr unsigned rdata_008C766C = 0x008C766Cu;
inline constexpr unsigned rdata_008C7674 = 0x008C7674u;
inline constexpr unsigned rdata_008C767C = 0x008C767Cu;
inline constexpr unsigned rdata_008C7684 = 0x008C7684u;
inline constexpr unsigned rdata_008C768C = 0x008C768Cu;
inline constexpr unsigned rdata_008C7694 = 0x008C7694u;
inline constexpr unsigned rdata_008C769C = 0x008C769Cu;
inline constexpr unsigned rdata_008C76A8 = 0x008C76A8u;
inline constexpr unsigned rdata_008C7798 = 0x008C7798u;
inline constexpr unsigned rdata_008C779A = 0x008C779Au;
inline constexpr unsigned rdata_008C7920 = 0x008C7920u;
inline constexpr unsigned rdata_008C79B0 = 0x008C79B0u;
inline constexpr unsigned rdata_008C79CC = 0x008C79CCu;
inline constexpr unsigned rdata_008C79F4 = 0x008C79F4u;
inline constexpr unsigned rdata_008C7A0C = 0x008C7A0Cu;
inline constexpr unsigned rdata_008C7A28 = 0x008C7A28u;
inline constexpr unsigned rdata_008C7A40 = 0x008C7A40u;
inline constexpr unsigned rdata_008C7A58 = 0x008C7A58u;
inline constexpr unsigned rdata_008C7A68 = 0x008C7A68u;
inline constexpr unsigned rdata_008C7A74 = 0x008C7A74u;
inline constexpr unsigned rdata_008C7A80 = 0x008C7A80u;
inline constexpr unsigned rdata_008C7A90 = 0x008C7A90u;
inline constexpr unsigned rdata_008C7AA0 = 0x008C7AA0u;
inline constexpr unsigned rdata_008C7AA5 = 0x008C7AA5u;
inline constexpr unsigned rdata_008C7AAC = 0x008C7AACu;
inline constexpr unsigned rdata_008C7AB8 = 0x008C7AB8u;
inline constexpr unsigned rdata_008C7AC0 = 0x008C7AC0u;
inline constexpr unsigned rdata_008C7ACC = 0x008C7ACCu;
inline constexpr unsigned rdata_008C7ADC = 0x008C7ADCu;
inline constexpr unsigned rdata_008C8204 = 0x008C8204u;
inline constexpr unsigned rdata_008C8210 = 0x008C8210u;
inline constexpr unsigned rdata_008C8218 = 0x008C8218u;
inline constexpr unsigned rdata_008C8240 = 0x008C8240u;
inline constexpr unsigned rdata_008C82B0 = 0x008C82B0u;
inline constexpr unsigned rdata_008C8330 = 0x008C8330u;
inline constexpr unsigned rdata_008C8368 = 0x008C8368u;
inline constexpr unsigned rdata_008C8374 = 0x008C8374u;
inline constexpr unsigned rdata_008C837C = 0x008C837Cu;
inline constexpr unsigned rdata_008C8388 = 0x008C8388u;
inline constexpr unsigned rdata_008C8398 = 0x008C8398u;
inline constexpr unsigned rdata_008C83A4 = 0x008C83A4u;
inline constexpr unsigned rdata_008C83B0 = 0x008C83B0u;
inline constexpr unsigned rdata_008C83E4 = 0x008C83E4u;
inline constexpr unsigned rdata_008C83F8 = 0x008C83F8u;
inline constexpr unsigned rdata_008C8404 = 0x008C8404u;
inline constexpr unsigned data_00905DC4 = 0x00905DC4u;
inline constexpr unsigned data_00905DD0 = 0x00905DD0u;
inline constexpr unsigned data_00905DD8 = 0x00905DD8u;
inline constexpr unsigned data_00905DDC = 0x00905DDCu;
inline constexpr unsigned data_00905DE0 = 0x00905DE0u;
inline constexpr unsigned data_00905DE4 = 0x00905DE4u;
inline constexpr unsigned data_00905DFC = 0x00905DFCu;
inline constexpr unsigned data_00905E10 = 0x00905E10u;
inline constexpr unsigned data_00905E14 = 0x00905E14u;
inline constexpr unsigned data_00905E18 = 0x00905E18u;
inline constexpr unsigned data_00905E19 = 0x00905E19u;
inline constexpr unsigned data_0090D2D0 = 0x0090D2D0u;
inline constexpr unsigned data_0090D314 = 0x0090D314u;
inline constexpr unsigned data_0090D320 = 0x0090D320u;
inline constexpr unsigned data_0090D330 = 0x0090D330u;
inline constexpr unsigned data_0090D358 = 0x0090D358u;
inline constexpr unsigned data_0090D35C = 0x0090D35Cu;
inline constexpr unsigned data_0090D360 = 0x0090D360u;
inline constexpr unsigned data_0090D370 = 0x0090D370u;
inline constexpr unsigned data_0090D38C = 0x0090D38Cu;
inline constexpr unsigned data_0090D3D8 = 0x0090D3D8u;
inline constexpr unsigned data_0090D3DC = 0x0090D3DCu;
inline constexpr unsigned data_0090D3E0 = 0x0090D3E0u;
inline constexpr unsigned data_0090D3E4 = 0x0090D3E4u;
inline constexpr unsigned data_0090D4CC = 0x0090D4CCu;
inline constexpr unsigned data_0090D4D0 = 0x0090D4D0u;
inline constexpr unsigned data_0090D4E0 = 0x0090D4E0u;
inline constexpr unsigned data_0090D4F0 = 0x0090D4F0u;
inline constexpr unsigned bss_00913BF8 = 0x00913BF8u;
inline constexpr unsigned bss_00913BFC = 0x00913BFCu;
inline constexpr unsigned bss_00913C00 = 0x00913C00u;
inline constexpr unsigned bss_00913C04 = 0x00913C04u;
inline constexpr unsigned bss_00913C08 = 0x00913C08u;
inline constexpr unsigned bss_00913C0C = 0x00913C0Cu;
inline constexpr unsigned bss_00913C10 = 0x00913C10u;
inline constexpr unsigned bss_00913C14 = 0x00913C14u;
inline constexpr unsigned bss_0092046C = 0x0092046Cu;
inline constexpr unsigned bss_00920470 = 0x00920470u;
inline constexpr unsigned bss_00920474 = 0x00920474u;
inline constexpr unsigned bss_00920478 = 0x00920478u;
inline constexpr unsigned bss_00926114 = 0x00926114u;
inline constexpr unsigned bss_0092C6CC = 0x0092C6CCu;
inline constexpr unsigned bss_0092C6D0 = 0x0092C6D0u;
inline constexpr unsigned bss_0092C6D4 = 0x0092C6D4u;
inline constexpr unsigned bss_0092C6D8 = 0x0092C6D8u;
inline constexpr unsigned bss_0092C6E4 = 0x0092C6E4u;
inline constexpr unsigned bss_0092C6E8 = 0x0092C6E8u;
inline constexpr unsigned bss_0092C6EC = 0x0092C6ECu;
inline constexpr unsigned bss_0092C6F0 = 0x0092C6F0u;
inline constexpr unsigned bss_00938644 = 0x00938644u;
inline constexpr unsigned bss_00938648 = 0x00938648u;
inline constexpr unsigned bss_0093864C = 0x0093864Cu;
inline constexpr unsigned bss_00938650 = 0x00938650u;
inline constexpr unsigned bss_00938654 = 0x00938654u;
inline constexpr unsigned bss_00938658 = 0x00938658u;
inline constexpr unsigned bss_0093865C = 0x0093865Cu;
inline constexpr unsigned bss_00938660 = 0x00938660u;
inline constexpr unsigned bss_00938664 = 0x00938664u;
inline constexpr unsigned bss_00938668 = 0x00938668u;
inline constexpr unsigned bss_0093866C = 0x0093866Cu;
inline constexpr unsigned bss_0093867C = 0x0093867Cu;
inline constexpr unsigned bss_00938680 = 0x00938680u;
inline constexpr unsigned bss_00938684 = 0x00938684u;
inline constexpr unsigned bss_00938688 = 0x00938688u;
inline constexpr unsigned bss_0093868C = 0x0093868Cu;
inline constexpr unsigned bss_00938690 = 0x00938690u;
inline constexpr unsigned bss_00938694 = 0x00938694u;
inline constexpr unsigned bss_00938698 = 0x00938698u;
inline constexpr unsigned bss_00988ED4 = 0x00988ED4u;
inline constexpr unsigned bss_00988ED8 = 0x00988ED8u;
inline constexpr unsigned bss_00988EDC = 0x00988EDCu;
inline constexpr unsigned bss_00988EE0 = 0x00988EE0u;
inline constexpr unsigned bss_00988EE4 = 0x00988EE4u;
inline constexpr unsigned bss_00988EE8 = 0x00988EE8u;
inline constexpr unsigned bss_00988EEC = 0x00988EECu;
inline constexpr unsigned bss_00988EF0 = 0x00988EF0u;
inline constexpr unsigned bss_009B08AC = 0x009B08ACu;
inline constexpr unsigned bss_009B08B0 = 0x009B08B0u;
inline constexpr unsigned bss_009B08B4 = 0x009B08B4u;
inline constexpr unsigned bss_009B36E4 = 0x009B36E4u;
inline constexpr unsigned bss_009B36E8 = 0x009B36E8u;
inline constexpr unsigned bss_009B36EC = 0x009B36ECu;
inline constexpr unsigned bss_009B36F0 = 0x009B36F0u;
inline constexpr unsigned bss_009B36F4 = 0x009B36F4u;
inline constexpr unsigned bss_009B36F8 = 0x009B36F8u;
inline constexpr unsigned bss_009B36FC = 0x009B36FCu;
inline constexpr unsigned bss_009B3700 = 0x009B3700u;
inline constexpr unsigned bss_009B3704 = 0x009B3704u;
inline constexpr unsigned bss_009B3708 = 0x009B3708u;
inline constexpr unsigned bss_009B370C = 0x009B370Cu;
inline constexpr unsigned bss_009B3710 = 0x009B3710u;
inline constexpr unsigned bss_009B3770 = 0x009B3770u;
inline constexpr unsigned bss_009B3774 = 0x009B3774u;
inline constexpr unsigned bss_009B3778 = 0x009B3778u;
inline constexpr unsigned bss_009B377C = 0x009B377Cu;
inline constexpr unsigned bss_009B3A74 = 0x009B3A74u;
inline constexpr unsigned bss_009B3A78 = 0x009B3A78u;
inline constexpr unsigned bss_009B3A7C = 0x009B3A7Cu;
inline constexpr unsigned bss_009B3A80 = 0x009B3A80u;
inline constexpr unsigned bss_009B3A84 = 0x009B3A84u;
inline constexpr unsigned bss_009B3A88 = 0x009B3A88u;
inline constexpr unsigned bss_009B3A8C = 0x009B3A8Cu;
inline constexpr unsigned bss_009B3A90 = 0x009B3A90u;
inline constexpr unsigned bss_009B40A0 = 0x009B40A0u;
inline constexpr unsigned bss_009B40A4 = 0x009B40A4u;
inline constexpr unsigned bss_009B40A8 = 0x009B40A8u;
inline constexpr unsigned bss_009B40AC = 0x009B40ACu;
inline constexpr unsigned bss_009B40E0 = 0x009B40E0u;
inline constexpr unsigned bss_009B40EC = 0x009B40ECu;
inline constexpr unsigned bss_009B4168 = 0x009B4168u;
inline constexpr unsigned bss_009B417C = 0x009B417Cu;
inline constexpr unsigned bss_009B41C4 = 0x009B41C4u;
inline constexpr unsigned bss_009B41CC = 0x009B41CCu;
inline constexpr unsigned bss_009B41F0 = 0x009B41F0u;
inline constexpr unsigned bss_009B41F8 = 0x009B41F8u;
inline constexpr unsigned bss_009B41FC = 0x009B41FCu;
inline constexpr unsigned bss_009B4200 = 0x009B4200u;
inline constexpr unsigned bss_009B4204 = 0x009B4204u;
inline constexpr unsigned bss_009B4208 = 0x009B4208u;
inline constexpr unsigned bss_009B420C = 0x009B420Cu;
inline constexpr unsigned bss_009B4210 = 0x009B4210u;
inline constexpr unsigned bss_009B4214 = 0x009B4214u;
inline constexpr unsigned bss_009B4218 = 0x009B4218u;
inline constexpr unsigned bss_009B421C = 0x009B421Cu;
inline constexpr unsigned bss_009B4228 = 0x009B4228u;
inline constexpr unsigned bss_009B4234 = 0x009B4234u;
inline constexpr unsigned bss_009B42B8 = 0x009B42B8u;
inline constexpr unsigned bss_009B42D4 = 0x009B42D4u;
inline constexpr unsigned bss_009B42D8 = 0x009B42D8u;
inline constexpr unsigned bss_009B4440 = 0x009B4440u;
inline constexpr unsigned bss_009B45A8 = 0x009B45A8u;
inline constexpr unsigned bss_009B46EC = 0x009B46ECu;
inline constexpr unsigned bss_009B4708 = 0x009B4708u;
inline constexpr unsigned bss_009B4748 = 0x009B4748u;
inline constexpr unsigned bss_009B474C = 0x009B474Cu;
inline constexpr unsigned bss_009B475C = 0x009B475Cu;
inline constexpr unsigned bss_009B479C = 0x009B479Cu;
inline constexpr unsigned bss_009B4B9C = 0x009B4B9Cu;
inline constexpr unsigned bss_009B4BA0 = 0x009B4BA0u;
inline constexpr unsigned bss_009B4BE0 = 0x009B4BE0u;
inline constexpr unsigned bss_009B5584 = 0x009B5584u;
inline constexpr unsigned bss_009B5588 = 0x009B5588u;
inline constexpr unsigned bss_009B558C = 0x009B558Cu;
inline constexpr unsigned bss_009B55AC = 0x009B55ACu;
inline constexpr unsigned bss_009B5644 = 0x009B5644u;
inline constexpr unsigned bss_009B5648 = 0x009B5648u;
inline constexpr unsigned bss_009B5658 = 0x009B5658u;
inline constexpr unsigned bss_009B57D8 = 0x009B57D8u;
inline constexpr unsigned bss_009B584C = 0x009B584Cu;
inline constexpr unsigned bss_009B5850 = 0x009B5850u;
inline constexpr unsigned bss_009B5A90 = 0x009B5A90u;
inline constexpr unsigned bss_009B5A94 = 0x009B5A94u;
inline constexpr unsigned bss_009B5A98 = 0x009B5A98u;
inline constexpr unsigned bss_009B5A9C = 0x009B5A9Cu;
inline constexpr unsigned bss_009B5AA0 = 0x009B5AA0u;
inline constexpr unsigned bss_009B5AA4 = 0x009B5AA4u;
inline constexpr unsigned bss_009B5AA8 = 0x009B5AA8u;
inline constexpr unsigned bss_009B93E4 = 0x009B93E4u;
inline constexpr unsigned bss_009B93E8 = 0x009B93E8u;
inline constexpr unsigned bss_009B93EC = 0x009B93ECu;
inline constexpr unsigned bss_009B93F0 = 0x009B93F0u;
inline constexpr unsigned bss_009B9414 = 0x009B9414u;
inline constexpr unsigned bss_009B9690 = 0x009B9690u;
inline constexpr unsigned bss_009B9698 = 0x009B9698u;
inline constexpr unsigned bss_009B9D0C = 0x009B9D0Cu;
inline constexpr unsigned bss_009B9D10 = 0x009B9D10u;
inline constexpr unsigned bss_009B9D14 = 0x009B9D14u;
inline constexpr unsigned bss_009B9D28 = 0x009B9D28u;
inline constexpr unsigned bss_009B9D2C = 0x009B9D2Cu;
inline constexpr unsigned bss_009B9D30 = 0x009B9D30u;
inline constexpr unsigned bss_009B9D34 = 0x009B9D34u;
inline constexpr unsigned bss_009B9D38 = 0x009B9D38u;
inline constexpr unsigned bss_009B9D3C = 0x009B9D3Cu;
inline constexpr unsigned bss_009B9D40 = 0x009B9D40u;
inline constexpr unsigned bss_009B9D44 = 0x009B9D44u;
inline constexpr unsigned bss_009B9D48 = 0x009B9D48u;
inline constexpr unsigned bss_009BB424 = 0x009BB424u;
inline constexpr unsigned bss_009BB428 = 0x009BB428u;
inline constexpr unsigned bss_009C3620 = 0x009C3620u;
inline constexpr unsigned bss_009C3624 = 0x009C3624u;
inline constexpr unsigned bss_009C3628 = 0x009C3628u;
inline constexpr unsigned bss_009C36E4 = 0x009C36E4u;
inline constexpr unsigned bss_009C36E8 = 0x009C36E8u;
inline constexpr unsigned bss_009C36F8 = 0x009C36F8u;
inline constexpr unsigned bss_009C36FC = 0x009C36FCu;
inline constexpr unsigned bss_009C3700 = 0x009C3700u;
inline constexpr unsigned bss_009C3704 = 0x009C3704u;
inline constexpr unsigned bss_009C3708 = 0x009C3708u;
inline constexpr unsigned bss_009C370C = 0x009C370Cu;
inline constexpr unsigned bss_009C3710 = 0x009C3710u;
inline constexpr unsigned bss_009C3874 = 0x009C3874u;
inline constexpr unsigned bss_009C3878 = 0x009C3878u;
inline constexpr unsigned bss_009C3880 = 0x009C3880u;
inline constexpr unsigned bss_009C3CD8 = 0x009C3CD8u;
inline constexpr unsigned bss_009C3CFC = 0x009C3CFCu;
inline constexpr unsigned bss_009C3D00 = 0x009C3D00u;
inline constexpr unsigned bss_009C3D08 = 0x009C3D08u;
inline constexpr unsigned bss_009C3E10 = 0x009C3E10u;
inline constexpr unsigned bss_009C3E14 = 0x009C3E14u;
inline constexpr unsigned bss_009C3E18 = 0x009C3E18u;
inline constexpr unsigned bss_009C3E1C = 0x009C3E1Cu;
inline constexpr unsigned bss_009C3E20 = 0x009C3E20u;
inline constexpr unsigned bss_009C4F78 = 0x009C4F78u;
}  // namespace at

}  // namespace nfs::copy

namespace nfs::net {

inline constexpr auto kNetworkWorkerStopEvent = NFS_COPY_LOCATION(bss_009B40B0);
inline constexpr auto kNetworkWorkerWakeEvent = NFS_COPY_LOCATION(bss_009B40E4);

}  // namespace nfs::net
