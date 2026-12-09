// The objects of the copy of the original's data owned by `world`, by
// name: one `extern` declaration per label, of the type its definition has
// in bss.cpp, data.cpp, rdata.cpp, in `nfs::copy`. Code names an object
// here instead of its address in the original: `::nfs::copy::data_008EB1A8`
// for the whole object read with its own type, `NFS_AT(data_008EB290, 0x14)`
// for its address plus an offset (core/original.h). The definitions include
// this header, so a declaration that drifts from its definition does not
// compile. Written by scratchpad/item3/gen_copy.py.
#pragma once

#include "core/original_data/location.h"
#include "core/original_data/copy.h"

namespace nfs::copy {
// Scale of the signed lane width and centre fields in a packed profile.
extern float roadLaneProfileScale __asm__("roadLaneProfileScale");

// Height offset shared by rain initialization, respawn and record publication.
extern float rainDropHeightBias __asm__("rainDropHeightBias");

// Allocated on first use by InitializeDebugVehicleSelection.
extern NfsPtr debugVehicleSelection __asm__("debugVehicleSelection");

// Sentinel owned by the track streamer; animation queries borrow its links.
struct __attribute__((packed)) StreamedTrackRecordRingStorage {
    NfsPtr next;
    NfsPtr previous;
};
static_assert(sizeof(StreamedTrackRecordRingStorage) == 8);
static_assert(offsetof(StreamedTrackRecordRingStorage, next) == 0);
static_assert(offsetof(StreamedTrackRecordRingStorage, previous) == 4);
extern StreamedTrackRecordRingStorage streamedTrackRecordRing __asm__("streamedTrackRecordRing");

// The original decodes WRoadSegment length at 0x00404350 with this scale.
struct __attribute__((packed)) PackedRoadSegmentLengthScale {
    float unitsPerStep;
    uint32_t unk_04[2];
};
static_assert(sizeof(PackedRoadSegmentLengthScale) == 0x0c);
static_assert(offsetof(PackedRoadSegmentLengthScale, unitsPerStep) == 0);
static_assert(offsetof(PackedRoadSegmentLengthScale, unk_04) == 4);
extern PackedRoadSegmentLengthScale packedRoadSegmentLengthScale __asm__("packedRoadSegmentLengthScale");


struct CarLoaderContextDepthStorage {
    uint32_t depth;
    uint8_t unk_04[4];
};
static_assert(sizeof(CarLoaderContextDepthStorage) == 8);
static_assert(offsetof(CarLoaderContextDepthStorage, depth) == 0);

extern CarLoaderContextDepthStorage bss_009B0A10 __asm__("bss_009B0A10");

extern float bss_009B0A48 __asm__("bss_009B0A48");

extern uint32_t bss_009B391C __asm__("bss_009B391C");
// 0x008E4770: IsSkinned's instance cleanup and FuncInfo at +8.
struct __attribute__((packed)) Rdata_008E4770 {
    int32_t next_state;
    NfsCodePtr action;
    uint32_t magic;
    int32_t max_state;
    NfsPtr unwind_map;
    uint32_t try_count;
    NfsPtr try_map;
    uint32_t ip_count;
    NfsPtr ip_map;
};
static_assert(sizeof(Rdata_008E4770) == 36);
static_assert(offsetof(Rdata_008E4770, magic) == 8);
static_assert(offsetof(Rdata_008E4770, unwind_map) == 16);
extern NFS_COPY_READONLY Rdata_008E4770 NFS_COPY_NAME(rdata_008E4770);

// 0x008E5F0C: 77FDF0's unwind map, catch-all, try range and FuncInfo.
// The active CRT readers establish the signed states and pointer fields.
struct __attribute__((packed)) Rdata_008E5F0C {
    struct __attribute__((packed)) Unwind {
        int32_t next_state;
        NfsCodePtr action;
    } unwind[2];
    struct __attribute__((packed)) Catch {
        uint32_t adjectives;
        NfsPtr type_descriptor;
        uint8_t unk_08[4];
        NfsCodePtr handler;
    } catch_all;
    struct __attribute__((packed)) Try {
        int32_t low;
        int32_t high;
        int32_t catch_high;
        uint32_t catch_count;
        NfsPtr handlers;
    } try_block;
    uint32_t magic;
    int32_t max_state;
    NfsPtr unwind_map;
    uint32_t try_count;
    NfsPtr try_map;
    uint8_t unk_48[8];
};
static_assert(sizeof(Rdata_008E5F0C) == 80);
static_assert(offsetof(Rdata_008E5F0C, catch_all) == 0x10);
static_assert(offsetof(Rdata_008E5F0C, try_block) == 0x20);
static_assert(offsetof(Rdata_008E5F0C, magic) == 0x34);
static_assert(offsetof(Rdata_008E5F0C, unwind_map) == 0x3C);
static_assert(offsetof(Rdata_008E5F0C, try_map) == 0x44);
extern NFS_COPY_READONLY Rdata_008E5F0C NFS_COPY_NAME(rdata_008E5F0C);

// 0x008E6120: 783D70 cell-array cleanup followed by its FuncInfo.
struct __attribute__((packed)) Rdata_008E6120 {
    int32_t next_state;
    NfsCodePtr action;
    uint32_t magic;
    int32_t max_state;
    NfsPtr unwind_map;
    uint32_t try_count;
    uint8_t unk_18[12];
};
static_assert(sizeof(Rdata_008E6120) == 36);
static_assert(offsetof(Rdata_008E6120, magic) == 8);
static_assert(offsetof(Rdata_008E6120, unwind_map) == 16);
extern NFS_COPY_READONLY Rdata_008E6120 NFS_COPY_NAME(rdata_008E6120);

// 0x008E61F8: CheckHitWorld's one-entry unwind map and MSVC FuncInfo.
// The handler 0x00882188 passes object+8; 0x007CFC60 reads the map.

// 0x008E2BF4: two original unwind entries followed by FuncInfo.
// The handler 0x0087F6A3 passes object+16 to the MSVC EH reader.

// 0x008E2C20: two original unwind entries followed by FuncInfo.
// The handler 0x0087F6C6 passes object+16 to the MSVC EH reader.
struct __attribute__((packed)) Rdata_008E2C20 {
    struct __attribute__((packed)) UnwindEntry {
        int32_t next_state;
        NfsCodePtr action;
    } unwind[2];
    uint32_t magic;
    int32_t max_state;
    NfsPtr unwind_map;
    uint32_t try_count;
    uint8_t unk_20[12];
};
static_assert(sizeof(Rdata_008E2C20) == 44);
static_assert(offsetof(Rdata_008E2C20, magic) == 16);
static_assert(offsetof(Rdata_008E2C20, unwind_map) == 24);
extern NFS_COPY_READONLY Rdata_008E2C20 NFS_COPY_NAME(rdata_008E2C20);


// 0x008E6298: 786750 unwind[0] followed by its seven-word FuncInfo.
// The signed state/map/action types follow the actual CRT EH readers.
struct __attribute__((packed)) Rdata_008E6298 {
    int32_t next_state;
    NfsCodePtr action;
    uint32_t magic;
    int32_t max_state;
    NfsPtr unwind_map;
    uint32_t try_count;
    uint8_t unk_18[12];  // Zero trailing words; no active try map is consumed here.
};
static_assert(sizeof(Rdata_008E6298) == 36);
static_assert(offsetof(Rdata_008E6298, magic) == 8);
static_assert(offsetof(Rdata_008E6298, unwind_map) == 16);
extern NFS_COPY_READONLY Rdata_008E6298 NFS_COPY_NAME(rdata_008E6298);

struct __attribute__((packed)) Bss_00913BE4 {
    NfsPtr field_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Bss_00915F79 {
    uint8_t unk_00;
    uint8_t unk_01[2];
};
struct __attribute__((packed)) Group_00915F78 {
    uint8_t bss_00915F78;
    Bss_00915F79 bss_00915F79;
};
struct __attribute__((packed)) Bss_00926158 {
    float field_00;
    uint8_t unk_04[8];
};
// 725410/7254F0 use signed count, DWORD indices/kinds and 0x50-byte
// values; the first five value words are FLOATs (7252F0), and the copied
// final word becomes a callback at 72548D. No count/callback bound follows.
struct __attribute__((packed)) ScreenEffectSlotCopy {
    float values[5];
    uint8_t unk_14[56];
    NfsPtr notice;
};
struct __attribute__((packed)) PaletteEffectCopy {
    int32_t count;
    uint32_t indices[3];
    ScreenEffectSlotCopy effects[3];
    uint32_t kinds[3];
};
struct __attribute__((packed)) Bss_00993F60 {
    PaletteEffectCopy palette;
    uint8_t unk_10C[0x26c];
};
static_assert(sizeof(ScreenEffectSlotCopy) == 0x50);
static_assert(offsetof(ScreenEffectSlotCopy, notice) == 0x4c);
static_assert(sizeof(PaletteEffectCopy) == 0x10c);
static_assert(offsetof(PaletteEffectCopy, indices) == 4);
static_assert(offsetof(PaletteEffectCopy, effects) == 0x10);
static_assert(offsetof(PaletteEffectCopy, kinds) == 0x100);
static_assert(offsetof(Bss_00993F60, palette) == 0);
static_assert(offsetof(Bss_00993F60, unk_10C) == 0x10c);
static_assert(sizeof(Bss_00993F60) == 0x378);
using Bss_009942D8 = uint32_t[29];
struct __attribute__((packed)) Bss_0099434C {
    float field_00;
    float field_04;
};
struct __attribute__((packed)) Bss_00994354 {
    float field_00;
    float field_04;
};
struct __attribute__((packed)) Bss_00994360 {
    uint8_t unk_00[1];
    uint8_t field_01;
    uint8_t field_02;
    uint8_t field_03;
    uint8_t unk_04[4];
};
static_assert(sizeof(Bss_00994360) == 8);
struct __attribute__((packed)) Bss_009A2DCC {
    uint32_t unk_00;
    uint8_t unk_04[8];
};
struct __attribute__((packed)) Bss_009A2DD8 {
    uint32_t unk_00;
    uint8_t unk_04[4];
    uint32_t unk_08;
    uint8_t unk_0C[348];
};
struct __attribute__((packed)) Bss_009A2F40 {
    uint32_t field_00;
    uint8_t unk_04[2044];
};
struct __attribute__((packed)) Bss_009A3A0C {
    uint32_t field_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Bss_009A3A18 {
    uint32_t unk_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Bss_009A3A2C {
    uint32_t unk_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Bss_009A3A78 {
    uint32_t unk_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Bss_009A3B30 {
    NfsPtr field_00;
    NfsPtr field_04;
    uint8_t unk_08[8];
};
struct __attribute__((packed)) Bss_009AA478 {
    NfsPtr field_00;
    NfsPtr field_04;
};
struct __attribute__((packed)) Bss_009AA480 {
    NfsPtr field_00;
    NfsPtr field_04;
};
struct __attribute__((packed)) Bss_009AA48C {
    uint32_t unk_00;
    NfsPtr field_04;
};
struct __attribute__((packed)) Bss_009AA4AC {
    NfsPtr field_00;
    NfsPtr field_04;
};
struct __attribute__((packed)) Bss_009AA4C4 {
    uint32_t unk_00;
    NfsPtr field_04;
    uint32_t field_08;
};
struct __attribute__((packed)) Bss_009AA4D0 {
    NfsPtr field_00;
    NfsPtr field_04;
};
struct __attribute__((packed)) Bss_009AA4D8 {
    uint32_t unk_00;
    NfsPtr field_04;
};
struct __attribute__((packed)) Bss_009AB24C {
    NfsPtr field_00;
    NfsPtr field_04;
};
struct __attribute__((packed)) Bss_009AB678 {
    uint32_t unk_00;
    uint8_t unk_04[60];
};

using Bss_009AE35C = uint32_t[2];
using Bss_009AE4A0 = uint32_t[256];
struct __attribute__((packed)) Bss_009AF288_00 {
    uint32_t unk_00[16];
};
using Bss_009AF288 = Bss_009AF288_00[4];
struct __attribute__((packed)) Bss_009B078C {
    uint32_t unk_00;
    uint8_t unk_04[200];
};
struct __attribute__((packed)) Bss_009B085C {
    uint32_t unk_00;
    uint8_t unk_04[48];
};
struct __attribute__((packed)) Bss_009B08FD {
    uint8_t unk_00;
    uint8_t unk_01[2];
};
struct __attribute__((packed)) Group_009B08FC {
    uint8_t bss_009B08FC;
    Bss_009B08FD bss_009B08FD;
};
struct __attribute__((packed)) Bss_009B0920 {
    uint32_t field_00;
    uint8_t unk_04[8];
};
struct __attribute__((packed)) Bss_009B0934 {
    uint32_t unk_00;
    uint8_t unk_04[8];
};
struct __attribute__((packed)) Bss_009B0940 {
    uint32_t unk_00;
    uint8_t unk_04[12];
};
struct __attribute__((packed)) Bss_009B096C {
    float field_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Bss_009B0994 {
    float field_00;
    uint8_t unk_04[4];
};
using Bss_009B0A1C = uint32_t[4];
struct __attribute__((packed)) Bss_009B0A40 {
    float field_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Bss_009B0A50 {
    float field_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Bss_009B0A58 {
    uint32_t unk_00;
    uint8_t unk_04[20];
};
struct __attribute__((packed)) Bss_009B0AA8 {
    float field_00;
    uint8_t unk_04[20];
};
struct __attribute__((packed)) Bss_009B0BC8 {
    NfsPtr field_00;
    NfsPtr field_04;
};
struct __attribute__((packed)) Bss_009B0C3C {
    NfsPtr field_00;
    NfsPtr field_04;
    NfsPtr field_08;
    NfsPtr field_0C;
    uint32_t field_10_bits;
    NfsPtr field_14;
    uint32_t field_18_bits;
    uint8_t unk_1C[8];
};
static_assert(sizeof(Bss_009B0C3C) == 0x24);
static_assert(offsetof(Bss_009B0C3C, field_00) == 0x00);
static_assert(offsetof(Bss_009B0C3C, field_04) == 0x04);
static_assert(offsetof(Bss_009B0C3C, field_08) == 0x08);
static_assert(offsetof(Bss_009B0C3C, field_10_bits) == 0x10);
static_assert(offsetof(Bss_009B0C3C, field_14) == 0x14);
static_assert(offsetof(Bss_009B0C3C, field_18_bits) == 0x18);
struct __attribute__((packed)) Bss_009B27E4 {
    uint32_t unk_00;
    NfsPtr field_04;
};
using Bss_009B2800 = uint8_t[4];
struct __attribute__((packed)) Bss_009B283C {
    float field_00;
    uint8_t unk_04[192];
};
struct __attribute__((packed)) Bss_009B2A10 {
    uint32_t unk_00;
    NfsPtr field_04;
};
struct __attribute__((packed)) Bss_009B2A90 {
    NfsPtr field_00;
    NfsPtr field_04;
    NfsPtr field_08;
    NfsPtr field_0C;
    uint32_t field_10_bits;
    NfsPtr field_14;
    uint32_t field_18_bits;
};
static_assert(sizeof(Bss_009B2A90) == 0x1C);
static_assert(offsetof(Bss_009B2A90, field_00) == 0x00);
static_assert(offsetof(Bss_009B2A90, field_04) == 0x04);
static_assert(offsetof(Bss_009B2A90, field_08) == 0x08);
static_assert(offsetof(Bss_009B2A90, field_10_bits) == 0x10);
static_assert(offsetof(Bss_009B2A90, field_14) == 0x14);
static_assert(offsetof(Bss_009B2A90, field_18_bits) == 0x18);
using Bss_009B2AF0 = uint8_t[4];
struct __attribute__((packed)) Bss_009B2B2C {
    uint32_t unk_00;
    uint8_t unk_04[192];
};
struct __attribute__((packed)) Bss_009B3504 {
    float field_00;
    uint8_t unk_04[8];
};
struct __attribute__((packed)) Bss_009B3510 {
    float field_00;
    float field_04;
    float field_08;
    float field_0C;
};
static_assert(sizeof(Bss_009B3510) == 0x10);
static_assert(offsetof(Bss_009B3510, field_0C) == 0x0C);
struct __attribute__((packed)) Bss_009B3718 {
    uint32_t unk_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Bss_009B3720 {
    uint32_t unk_00;
    uint8_t unk_04[60];
};
struct __attribute__((packed)) Bss_009B3790 {
    float field_00;
    float field_04;
    float field_08;
    uint8_t unk_0C[4];
};
struct __attribute__((packed)) Bss_009B3829 {
    // Original 0x005DBC94 writes AL; 0x00404578 reads AL.
    uint8_t field_00;
    uint8_t unk_01[6];
};
static_assert(offsetof(Bss_009B3829, field_00) == 0);
struct __attribute__((packed)) Group_009B3828 {
    uint8_t bss_009B3828;
    Bss_009B3829 bss_009B3829;
};
static_assert(offsetof(Group_009B3828, bss_009B3829) == 1);
static_assert(sizeof(Group_009B3828) == 8);
struct __attribute__((packed)) Bss_009B38E8 {
    uint8_t unk_00;
    uint8_t unk_01[3];
};
struct __attribute__((packed)) Bss_009B3900 {
    uint8_t unk_00;
    uint8_t unk_01[3];
};
struct __attribute__((packed)) Bss_009B3A08 {
    uint32_t unk_00;
    NfsPtr field_04;
    uint32_t field_08;
};
struct __attribute__((packed)) Bss_009B3A6C {
    uint32_t unk_00;
    NfsPtr field_04;
};
struct __attribute__((packed)) Data_008EB344 {
    float field_00;
    uint32_t unk_04;
};
struct __attribute__((packed)) Data_008EEADC {
    uint32_t unk_00;
    uint32_t unk_04[4];
    NfsCodePtr field_14;
};
struct __attribute__((packed)) Data_008EEAF4 {
    uint32_t unk_00;
    uint32_t unk_04;
    NfsCodePtr field_08;
};
struct __attribute__((packed)) Data_008F2928 {
    uint32_t unk_00;
    uint32_t unk_04;
};
struct __attribute__((packed)) Data_008F9334 {
    uint32_t unk_00;
    uint32_t unk_04[2];
};
struct __attribute__((packed)) Data_00901B28 {
    uint8_t unk_00;
    uint8_t unk_01[3];
    uint32_t unk_04[4];
    uint8_t unk_14[16];
    uint32_t unk_24[8];
    uint8_t unk_44[32];
    uint32_t unk_64[4];
    uint8_t unk_74[24];
    uint32_t unk_8C[3];
};
using Data_009020A8 = float[10];
struct __attribute__((packed)) Data_009020D0 {
    float field_00;
    uint32_t unk_04[2];
};
struct __attribute__((packed)) Data_009020DC {
    float field_00;
    uint32_t unk_04;
};
struct __attribute__((packed)) Data_009020E4 {
    float field_00;
    NfsPtr field_04[15];
};
struct __attribute__((packed)) Data_0090214C {
    uint32_t unk_00;
    uint32_t unk_04[3];
    NfsPtr field_10;
};
struct __attribute__((packed)) Data_00902160 {
    uint32_t unk_00;
    uint8_t unk_04[4092];
};
struct __attribute__((packed)) Data_009031AC {
    uint32_t unk_00;
    uint32_t unk_04[4];
};
struct __attribute__((packed)) Data_009031E0 {
    float field_00;
    uint32_t unk_04[3];
};
struct __attribute__((packed)) Data_009031F4 {
    NfsPtr field_00;
    uint32_t unk_04[3];
    uint8_t unk_10[16];
    uint32_t unk_20[8];
    uint8_t unk_40[32];
    uint32_t unk_60[4];
    uint8_t unk_70[24];
    uint32_t unk_88[2];
};
struct __attribute__((packed)) Data_00903290 {
    uint32_t unk_00;
    uint32_t unk_04[5];
};
struct __attribute__((packed)) Data_00903310 {
    uint8_t unk_00;
    uint8_t unk_01[3];
};
struct __attribute__((packed)) Data_00903388 {
    uint32_t unk_00;
    uint32_t unk_04[2];
    uint8_t unk_0C[12];
    uint32_t unk_18;
    uint8_t unk_1C[16];
    uint32_t unk_2C;
    uint8_t unk_30[12];
    uint32_t unk_3C;
    uint8_t unk_40[8];
    uint32_t unk_48;
    uint8_t unk_4C[16];
    uint32_t unk_5C;
    uint8_t unk_60[8];
};
struct __attribute__((packed)) Data_009033F0 {
    NfsPtr field_00;
    uint32_t unk_04;
    NfsPtr field_08;
    uint32_t unk_0C;
    NfsPtr field_10;
    uint32_t unk_14;
    NfsPtr field_18;
    uint32_t unk_1C;
    NfsPtr field_20;
    uint32_t unk_24;
    NfsPtr field_28;
    uint32_t unk_2C;
    NfsPtr field_30;
    uint32_t unk_34;
    NfsPtr field_38;
    uint32_t unk_3C;
    NfsPtr field_40;
    uint32_t unk_44;
    NfsPtr field_48;
    uint32_t unk_4C;
    NfsPtr field_50;
    uint32_t unk_54;
    NfsPtr field_58;
    uint32_t unk_5C;
    NfsPtr field_60;
    uint32_t unk_64;
    NfsPtr field_68;
    uint32_t unk_6C;
    NfsPtr field_70;
    uint32_t unk_74;
    NfsPtr field_78;
    uint32_t unk_7C;
    NfsPtr field_80;
    uint32_t unk_84;
    NfsPtr field_88;
    uint32_t unk_8C;
    NfsPtr field_90;
    uint32_t unk_94;
    NfsPtr field_98;
    uint32_t unk_9C;
    NfsPtr field_A0;
    uint32_t unk_A4;
    NfsPtr field_A8;
    uint32_t unk_AC;
    NfsPtr field_B0;
    uint32_t unk_B4;
    NfsPtr field_B8;
    uint32_t unk_BC;
    NfsPtr field_C0;
    uint32_t unk_C4;
    NfsPtr field_C8;
    uint32_t unk_CC;
    NfsPtr field_D0;
    uint32_t unk_D4;
    NfsPtr field_D8;
    uint32_t unk_DC;
    NfsPtr field_E0;
    uint32_t unk_E4;
    uint32_t unk_E8;
    uint32_t unk_EC;
    uint32_t unk_F0;
};
struct __attribute__((packed)) Data_009034E4 {
    float field_00;
    uint32_t unk_04[5];
};
struct __attribute__((packed)) Data_00903518 {
    float field_00;
    uint32_t unk_04[2];
};
struct __attribute__((packed)) Data_00903660 {
    float field_00;
    uint32_t unk_04[11];
};
struct __attribute__((packed)) Data_00903694 {
    int32_t field_00;
    uint32_t unk_04[2];
};
struct __attribute__((packed)) Data_00904A04 {
    uint32_t field_00;
    uint32_t unk_04[2];
};
struct __attribute__((packed)) Data_00904A14 {
    uint32_t unk_00;
    uint32_t unk_04[2];
};
struct __attribute__((packed)) Data_00904A2C {
    float field_00;
    uint32_t unk_04[12];
};
struct __attribute__((packed)) Data_00904A6C {
    float field_00;
    uint32_t unk_04[4];
};
struct __attribute__((packed)) Data_00904A80 {
    float field_00;
    uint32_t unk_04[3];
};
struct __attribute__((packed)) Data_00904A98 {
    float field_00;
    uint32_t unk_04[10];
};
struct __attribute__((packed)) Data_00904AD8 {
    float field_00;
    uint32_t unk_04;
};
struct __attribute__((packed)) Data_00904AE0 {
    uint32_t unk_00;
    uint32_t unk_04;
};
struct __attribute__((packed)) Data_00905D48 {
    uint32_t unk_00;
    uint32_t unk_04;
};
using Data_0090DE48 = uint8_t[1];
struct __attribute__((packed)) Data_0090DE49 {
    uint8_t unk_00;
    uint8_t unk_01[2];
};
struct __attribute__((packed)) Group_0090DE48 {
    Data_0090DE48 data_0090DE48;
    Data_0090DE49 data_0090DE49;
};
struct __attribute__((packed)) Rdata_00894678 {
    float field_00;
    uint32_t unk_04[10];
};
using Rdata_00894770 = float[4];
struct __attribute__((packed)) Rdata_0089494C {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_008A869C {
    char field_00[18];
    uint8_t unk_12[2];
};
using Rdata_008A8A98 = char[8];
struct __attribute__((packed)) Rdata_008A8CDC {
    char field_00[23];
    uint8_t unk_17[1];
};
struct __attribute__((packed)) Rdata_008A8CF4 {
    char field_00[20];
    uint8_t unk_14[4];
};
struct __attribute__((packed)) Rdata_008A8D0C {
    char field_00[15];
    uint8_t unk_0F[1];
};
using Rdata_008A8E48 = char[16];
using Rdata_008A8E58 = char[52];
struct __attribute__((packed)) Rdata_008A8E8C {
    char field_00[26];
    uint8_t unk_1A[2];
    uint32_t unk_1C;
};
struct __attribute__((packed)) Rdata_008A8EAC {
    char field_00[9];
    uint8_t unk_09[3];
};
using Rdata_008A8EB8 = char[16];
struct __attribute__((packed)) Rdata_008A8EC8 {
    char field_00[23];
    uint8_t unk_17;
};
struct __attribute__((packed)) Rdata_008A916C {
    char field_00[14];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_008A917C {
    char field_00[19];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_008A9190 {
    char field_00[19];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_008A91A4 {
    char field_00[29];
    uint8_t unk_1D[3];
};
struct __attribute__((packed)) Rdata_008A91C4 {
    char field_00[19];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_008A91D8 {
    char field_00[26];
    uint8_t unk_1A[2];
};
struct __attribute__((packed)) Rdata_008A9288 {
    char field_00[31];
    uint8_t unk_1F[1];
};
struct __attribute__((packed)) Rdata_008ADF8C {
    float field_00;
    uint32_t unk_04[4];
};
struct __attribute__((packed)) Rdata_008AFB78 {
    char field_00[7];
    uint8_t unk_07;
};
struct __attribute__((packed)) Rdata_008AFEE8 {
    char field_00[22];
    uint8_t unk_16[2];
};
struct __attribute__((packed)) Rdata_008B01C4 {
    float field_00;
    uint32_t unk_04[25];
    uint8_t unk_68[20];
    uint32_t unk_7C[6];
    uint8_t unk_94[8];
    uint32_t unk_9C[5];
    uint8_t unk_B0[116];
    uint32_t unk_124[3];
};
struct __attribute__((packed)) Rdata_008B02F4 {
    float field_00;
    uint8_t unk_04[3];
};
struct __attribute__((packed)) Rdata_008B02FB {
    char field_00[7];
    uint8_t unk_07[2];
};
struct __attribute__((packed)) Group_008B02F4 {
    Rdata_008B02F4 rdata_008B02F4;
    Rdata_008B02FB rdata_008B02FB;
};
struct __attribute__((packed)) Rdata_008B05EC {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_008B0620 {
    char field_00[19];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_008B0634 {
    char field_00[18];
    uint8_t unk_12[2];
};
struct __attribute__((packed)) Rdata_008B06DC {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_008B2774 {
    float field_00;
    uint32_t unk_04;
};
struct __attribute__((packed)) Rdata_008B2780 {
    float field_00;
    uint32_t unk_04[8];
    uint8_t unk_24[4];
};
struct __attribute__((packed)) Rdata_008B27A8 {
    float field_00;
    uint32_t unk_04[3];
};
struct __attribute__((packed)) Rdata_008B27C0 {
    float field_00;
    uint32_t unk_04[2];
};
struct __attribute__((packed)) Rdata_008B27D0 {
    float field_00;
    uint32_t unk_04[2];
    NfsPtr field_0C;
};
struct __attribute__((packed)) Rdata_008B27E4 {
    float field_00;
    uint32_t unk_04[2];
};
struct __attribute__((packed)) Rdata_008B27F0 {
    float field_00;
    uint32_t unk_04[3];
};
struct __attribute__((packed)) Rdata_008B2800 {
    float field_00;
    char field_04[10];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_008B2810 {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_008B2820 {
    char field_00[17];
    uint8_t unk_11[3];
};
struct __attribute__((packed)) Rdata_008B2834 {
    char field_00[10];
    uint8_t unk_0A[1];
    uint8_t unk_0B;
};
struct __attribute__((packed)) Rdata_008B2840 {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_008B284C {
    char field_00[53];
    uint8_t unk_35[3];
};
struct __attribute__((packed)) Rdata_008B2940 {
    char field_00[14];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_008B2950 {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_008B2960 {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_008B296C {
    char field_00[14];
    uint8_t unk_0E[2];
};
using Rdata_008B297C = char[8];
using Rdata_008B2984 = char[16];
struct __attribute__((packed)) Rdata_008B2994 {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_008B299C {
    char field_00[7];
    uint8_t unk_07[1];
};
using Rdata_008B29A4 = char[20];
struct __attribute__((packed)) Rdata_008B29B8 {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_008B29C8 {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_008B29D4 {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_008B29DC {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_008B29EC {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_008B29FC {
    char field_00[6];
    uint8_t unk_06[2];
};
using Rdata_008B2A18 = char[16];
struct __attribute__((packed)) Rdata_008B2A28 {
    char field_00[13];
    uint8_t unk_0D[3];
};
using Rdata_008B2A44 = char[16];
struct __attribute__((packed)) Rdata_008B2A5C {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_008B2A68 {
    char field_00[5];
    uint8_t unk_05[3];
    uint32_t unk_08;
};
struct __attribute__((packed)) Rdata_008B2A74 {
    char field_00[21];
    uint8_t unk_15[3];
};
struct __attribute__((packed)) Rdata_008B2A8C {
    char field_00[14];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_008B2AA0 {
    float field_00;
    char field_04[4];
    uint32_t unk_08;
};
using Rdata_008B2AAC = char[8];
struct __attribute__((packed)) Rdata_008B2AB4 {
    char field_00[33];
    uint8_t unk_21[3];
};
using Rdata_008B2AD8 = char[16];
using Rdata_008B2B00 = char[16];
using Rdata_008B2B38 = char[8];
struct __attribute__((packed)) Rdata_008B2B58 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008B2B98 {
    float field_00;
    uint32_t unk_04[14];
};
struct __attribute__((packed)) Rdata_008B2BD8 {
    float field_00;
    uint32_t unk_04;
};
struct __attribute__((packed)) Rdata_008B2E8C {
    float field_00;
    uint32_t unk_04[4];
};
struct __attribute__((packed)) Rdata_008B2EA0 {
    float field_00;
    uint32_t unk_04[6];
};
using Rdata_008B2EBC = float[5];
using Rdata_008B2ED0 = float[5];
struct __attribute__((packed)) Rdata_008B2EE4 {
    float field_00;
    float field_04;
    uint32_t unk_08[8];
};
struct __attribute__((packed)) Rdata_008B2F38 {
    float field_00;
    uint32_t unk_04[6];
};
struct __attribute__((packed)) Rdata_008B2F60 {
    float field_00;
    uint32_t unk_04;
    uint8_t unk_08[3];
};
struct __attribute__((packed)) Rdata_008B2F6B {
    char field_00[6];
    uint8_t unk_06[3];
    uint32_t unk_09[2];
};
struct __attribute__((packed)) Group_008B2F60 {
    Rdata_008B2F60 rdata_008B2F60;
    Rdata_008B2F6B rdata_008B2F6B;
};
struct __attribute__((packed)) Rdata_008B2F84 {
    float field_00;
    uint32_t unk_04[10];
    uint8_t unk_2C[3];
};
struct __attribute__((packed)) Rdata_008B2FB3 {
    char field_00[6];
    uint8_t unk_06[3];
    uint32_t unk_09[6];
};
struct __attribute__((packed)) Group_008B2F84 {
    Rdata_008B2F84 rdata_008B2F84;
    Rdata_008B2FB3 rdata_008B2FB3;
};
struct __attribute__((packed)) Rdata_008B2FEC {
    float field_00;
    uint32_t unk_04[3];
    uint8_t unk_10[3];
};
struct __attribute__((packed)) Rdata_008B2FFF {
    char field_00[40];
    uint8_t unk_28[1];
};
struct __attribute__((packed)) Group_008B2FEC {
    Rdata_008B2FEC rdata_008B2FEC;
    Rdata_008B2FFF rdata_008B2FFF;
};
struct __attribute__((packed)) Rdata_008B4274 {
    char field_00[30];
    uint8_t unk_1E[2];
};
struct __attribute__((packed)) Rdata_008B4294 {
    char field_00[31];
    uint8_t unk_1F[1];
};
struct __attribute__((packed)) Rdata_008B42B4 {
    char field_00[29];
    uint8_t unk_1D[3];
};
struct __attribute__((packed)) Rdata_008B42D4 {
    char field_00[30];
    uint8_t unk_1E[2];
};
using Rdata_008B42F4 = char[24];
struct __attribute__((packed)) Rdata_008B430C {
    char field_00[23];
    uint8_t unk_17[1];
};
struct __attribute__((packed)) Rdata_008B4324 {
    char field_00[30];
    uint8_t unk_1E[2];
};
struct __attribute__((packed)) Rdata_008B4344 {
    char field_00[29];
    uint8_t unk_1D[3];
};
using Rdata_008B4364 = char[28];
using Rdata_008B4380 = char[28];
struct __attribute__((packed)) Rdata_008B439C {
    char field_00[27];
    uint8_t unk_1B[1];
};
using Rdata_008B43B8 = char[32];
using Rdata_008B43D8 = char[32];
struct __attribute__((packed)) Rdata_008B43F8 {
    char field_00[30];
    uint8_t unk_1E[2];
};
struct __attribute__((packed)) Rdata_008B4418 {
    char field_00[29];
    uint8_t unk_1D[3];
};
struct __attribute__((packed)) Rdata_008B4438 {
    char field_00[18];
    uint8_t unk_12[2];
};
struct __attribute__((packed)) Rdata_008B444C {
    char field_00[22];
    uint8_t unk_16[2];
};
using Rdata_008B4464 = char[20];
using Rdata_008B4478 = char[12];
struct __attribute__((packed)) Rdata_008B4484 {
    char field_00[25];
    uint8_t unk_19[3];
};
struct __attribute__((packed)) Rdata_008B44A0 {
    char field_00[17];
    uint8_t unk_11[3];
};
struct __attribute__((packed)) Rdata_008B44B4 {
    char field_00[17];
    uint8_t unk_11[3];
};
struct __attribute__((packed)) Rdata_008B44C8 {
    char field_00[19];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_008B44DC {
    char field_00[17];
    uint8_t unk_11[3];
};
using Rdata_008B44F0 = char[16];
struct __attribute__((packed)) Rdata_008B4500 {
    char field_00[17];
    uint8_t unk_11[3];
};
struct __attribute__((packed)) Rdata_008B4514 {
    char field_00[18];
    uint8_t unk_12[2];
};
struct __attribute__((packed)) Rdata_008B4528 {
    char field_00[17];
    uint8_t unk_11[3];
};
struct __attribute__((packed)) Rdata_008B453C {
    char field_00[11];
    uint8_t unk_0B[1];
};
using Rdata_008B4548 = char[20];
struct __attribute__((packed)) Rdata_008B455C {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008B4564 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008B456C {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008B4574 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008B457C {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008B4584 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008B458C {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008B4594 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008B459C {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008B46DC {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_008B46F4 {
    char field_00[17];
    uint8_t unk_11[3];
};
struct __attribute__((packed)) Rdata_008B4708 {
    char field_00[20];
    uint32_t unk_14;
};
struct __attribute__((packed)) Rdata_008B4720 {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_008B4730 {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_008B4738 {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_008B4760 {
    char field_00[63];
    uint8_t unk_3F[1];
};
using Rdata_008B47A0 = char[32];
using Rdata_008B483C = NfsCodePtr[10];
struct __attribute__((packed)) Rdata_008B48D8 {
    char field_00[27];
    uint8_t unk_1B[1];
};
struct __attribute__((packed)) Rdata_008B4910 {
    char field_00[18];
    uint8_t unk_12[2];
};
struct __attribute__((packed)) Rdata_008B4A68 {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_008B4A78 {
    char field_00[19];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_008B4A8C {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_008B4A98 {
    float field_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Rdata_008B4AA0 {
    double field_00;
    char field_08[23];
    uint8_t unk_1F[1];
};
struct __attribute__((packed)) Rdata_008B4AC0 {
    char field_00[27];
    uint8_t unk_1B[1];
};
struct __attribute__((packed)) Rdata_008B4ADC {
    char field_00[30];
    uint8_t unk_1E[2];
};
struct __attribute__((packed)) Rdata_008B4AFC {
    char field_00[26];
    uint8_t unk_1A[2];
};
using Rdata_008B4B64 = NfsCodePtr[9];
struct __attribute__((packed)) Rdata_008B4BDC {
    float field_00;
    NfsCodePtr field_04[3];
};
using Rdata_008B4C1C = char[16];
struct __attribute__((packed)) Rdata_008B4C38 {
    char field_00[9];
    uint8_t unk_09[3];
};
using Rdata_008B4C44 = char[8];
using Rdata_008B4C60 = NfsCodePtr[6];
struct __attribute__((packed)) Rdata_008B4CA4 {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_008B4CAC {
    char field_00[6];
    uint8_t unk_06[2];
};
using Rdata_008B4CB4 = char[8];
struct __attribute__((packed)) Rdata_008B4CC4 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008B4CCC {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008B4CD4 {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_008B4CDC {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_008B4CE4 {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_008B4CEC {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_008B4CFC {
    char field_00[19];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_008B4D10 {
    char field_00[18];
    uint8_t unk_12[2];
};
struct __attribute__((packed)) Rdata_008B4D24 {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_008B4D34 {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_008B4D44 {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_008B4D54 {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_008B4D64 {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_008B4D74 {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_008B4D84 {
    float field_00;
    char field_04[11];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_008B4D9C {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_008B4DA8 {
    char field_00[9];
    uint8_t unk_09[3];
};
using Rdata_008B4DB4 = char[12];
struct __attribute__((packed)) Rdata_008B4DC0 {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_008B4DC8 {
    char field_00[10];
    uint8_t unk_0A[2];
};
using Rdata_008B4DD4 = char[8];
using Rdata_008B4DDC = char[8];
using Rdata_008B4DE4 = char[12];
struct __attribute__((packed)) Rdata_008B4DF0 {
    char field_00[11];
    uint8_t unk_0B[1];
};
using Rdata_008B4DFC = char[8];
struct __attribute__((packed)) Rdata_008B4E04 {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_008B4E14 {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_008B4E24 {
    char field_00[17];
    uint8_t unk_11[3];
};
struct __attribute__((packed)) Rdata_008B4E38 {
    char field_00[14];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_008B4E48 {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_008B4E54 {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_008B4E60 {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_008B4E70 {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_008B4E7C {
    char field_00[14];
    uint8_t unk_0E[2];
};
using Rdata_008B4E8C = char[12];
struct __attribute__((packed)) Rdata_008B4E98 {
    char field_00[10];
    uint8_t unk_0A[2];
};
using Rdata_008B4EA4 = char[8];
struct __attribute__((packed)) Rdata_008B4EAC {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_008B4EBC {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_008B4EC8 {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_008B4ED4 {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_008B4EE4 {
    char field_00[5];
    uint8_t unk_05[3];
};
using Rdata_008B4EEC = char[24];
struct __attribute__((packed)) Rdata_008B4F04 {
    char field_00[23];
    uint8_t unk_17[1];
};
struct __attribute__((packed)) Rdata_008B4F1C {
    char field_00[22];
    uint8_t unk_16[2];
};
struct __attribute__((packed)) Rdata_008B4F34 {
    char field_00[18];
    uint8_t unk_12[2];
};
struct __attribute__((packed)) Rdata_008B4F48 {
    char field_00[17];
    uint8_t unk_11[3];
};
using Rdata_008B4F5C = char[16];
struct __attribute__((packed)) Rdata_008B4F6C {
    char field_00[22];
    uint8_t unk_16[2];
};
struct __attribute__((packed)) Rdata_008B4F84 {
    char field_00[21];
    uint8_t unk_15[3];
};
using Rdata_008B4F9C = char[16];
struct __attribute__((packed)) Rdata_008B4FAC {
    char field_00[15];
    uint8_t unk_0F[1];
};
using Rdata_008B4FBC = char[20];
struct __attribute__((packed)) Rdata_008B4FD0 {
    char field_00[19];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_008B4FE4 {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_008B4FF0 {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_008B4FFC {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_008B5008 {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_008B5014 {
    char field_00[14];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_008B502C {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_008B503C {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_008B5048 {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_008B5054 {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_008B505C {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_008B5090 {
    char field_00[25];
    uint8_t unk_19[3];
    NfsCodePtr field_1C;
};
using Rdata_008B50C0 = NfsCodePtr[10];
struct __attribute__((packed)) Rdata_008B50E8 {
    char field_00[22];
    uint8_t unk_16[2];
};
struct __attribute__((packed)) Rdata_008B51DC {
    char field_00[19];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_008B51F0 {
    char field_00[21];
    uint8_t unk_15[3];
};
struct __attribute__((packed)) Rdata_008B5208 {
    char field_00[21];
    uint8_t unk_15[3];
};
struct __attribute__((packed)) Rdata_008B5220 {
    char field_00[5];
    uint8_t unk_05[3];
};
using Rdata_008B52D0 = char[12];
struct __attribute__((packed)) Rdata_008B52DC {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_008B52E8 {
    char field_00[18];
    uint8_t unk_12[2];
};
struct __attribute__((packed)) Rdata_008B52FC {
    char field_00[19];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_008B5310 {
    char field_00[17];
    uint8_t unk_11[3];
};
struct __attribute__((packed)) Rdata_008B5324 {
    char field_00[18];
    uint8_t unk_12[2];
};
using Rdata_008B5338 = char[12];
struct __attribute__((packed)) Rdata_008B5344 {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_008B5364 {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_008B536C {
    float field_00;
    char field_04[29];
    uint8_t unk_21[3];
};
struct __attribute__((packed)) Rdata_008B5874 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008B587C {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_008B5884 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008B588C {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_008B5898 {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_008B58A4 {
    char field_00[19];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_008B5A10 {
    float field_00;
    uint32_t unk_04[14];
};
struct __attribute__((packed)) Rdata_008B5A4C {
    float field_00;
    uint32_t unk_04[10];
};
struct __attribute__((packed)) Rdata_008B5A78 {
    float field_00;
    uint32_t unk_04[4];
};
using Rdata_008B5AA0 = uint32_t[8];
using Rdata_008B5B34 = NfsCodePtr[6];
using Rdata_008B5B60 = NfsCodePtr[6];
struct __attribute__((packed)) Rdata_008B5BB8 {
    char field_00[33];
    uint8_t unk_21[3];
};
using Rdata_008B5BDC = char[8];
struct __attribute__((packed)) Rdata_008B5BE4 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008B5BEC {
    char field_00[5];
    uint8_t unk_05[7];
};
struct __attribute__((packed)) Rdata_008B5C18 {
    char field_00[6];
    uint8_t unk_06[2];
    NfsCodePtr field_08[2];
};
using Rdata_008B5C28 = char[20];
struct __attribute__((packed)) Rdata_008B5C3C {
    char field_00[18];
    uint8_t unk_12[2];
};
using Rdata_008B5C50 = NfsCodePtr[16];
struct __attribute__((packed)) Rdata_008B5C9C {
    float field_00;
    float field_04;
    float field_08;
};
struct __attribute__((packed)) Rdata_008B5DA4 {
    float field_00;
    float field_04;
    float field_08;
};
struct __attribute__((packed)) Group_008C894C {
    uint8_t removed_00[4];  // с 0x008C894C: снято 36 байт (removed.txt)
};
struct __attribute__((packed)) Group_008CC640 {
    uint8_t removed_00[12];  // с 0x008CC640: снято 60 байт (removed.txt)
};
struct __attribute__((packed)) Group_008E4000 {
    uint8_t removed_00[12];  // с 0x008E4000: снято 1500 байт (removed.txt)
};
struct __attribute__((packed)) Group_008E45DC {
    uint8_t removed_00[12];  // с 0x008E45DC: снято 3484 байт (removed.txt)
};
struct __attribute__((packed)) Group_008E555C {
    uint8_t removed_00[4];  // с 0x008E555C: снято 36 байт (removed.txt)
};
struct __attribute__((packed)) Group_008E5580 {
    uint8_t removed_00[8];  // с 0x008E5580: снято 472 байт (removed.txt)
};
struct __attribute__((packed)) Group_008E5758 {
    uint8_t removed_00[4];  // с 0x008E5758: снято 36 байт (removed.txt)
};
struct __attribute__((packed)) Group_008E577C {
    uint8_t removed_00[12];  // с 0x008E577C: снято 124 байт (removed.txt)
};
struct __attribute__((packed)) Group_008E57F8 {
    uint8_t removed_00[4];  // с 0x008E57F8: снято 36 байт (removed.txt)
};
struct __attribute__((packed)) Group_008E581C {
    uint8_t removed_00[12];  // с 0x008E581C: снято 4060 байт (removed.txt)
};
extern NFS_COPY_READONLY float rdata_0089097C __asm__("rdata_0089097C");
extern NFS_COPY_READONLY Rdata_00894678 rdata_00894678 __asm__("rdata_00894678");
extern NFS_COPY_READONLY Rdata_00894770 rdata_00894770 __asm__("rdata_00894770");
extern NFS_COPY_READONLY Rdata_0089494C rdata_0089494C __asm__("rdata_0089494C");
extern NFS_COPY_READONLY float rdata_00894AC4 __asm__("rdata_00894AC4");
extern NFS_COPY_READONLY float rdata_00894B54 __asm__("rdata_00894B54");
extern NFS_COPY_READONLY Rdata_008A869C rdata_008A869C __asm__("rdata_008A869C");
extern NFS_COPY_READONLY uint32_t rdata_008A87A4 __asm__("rdata_008A87A4");
extern NFS_COPY_READONLY Rdata_008A8A98 rdata_008A8A98 __asm__("rdata_008A8A98");
extern NFS_COPY_READONLY Rdata_008A8CDC rdata_008A8CDC __asm__("rdata_008A8CDC");
extern NFS_COPY_READONLY Rdata_008A8CF4 rdata_008A8CF4 __asm__("rdata_008A8CF4");
extern NFS_COPY_READONLY Rdata_008A8D0C rdata_008A8D0C __asm__("rdata_008A8D0C");
extern NFS_COPY_READONLY Rdata_008A8E48 rdata_008A8E48 __asm__("rdata_008A8E48");
extern NFS_COPY_READONLY Rdata_008A8E58 rdata_008A8E58 __asm__("rdata_008A8E58");
extern NFS_COPY_READONLY Rdata_008A8E8C rdata_008A8E8C __asm__("rdata_008A8E8C");
extern NFS_COPY_READONLY Rdata_008A8EAC rdata_008A8EAC __asm__("rdata_008A8EAC");
extern NFS_COPY_READONLY Rdata_008A8EB8 rdata_008A8EB8 __asm__("rdata_008A8EB8");
extern NFS_COPY_READONLY Rdata_008A8EC8 rdata_008A8EC8 __asm__("rdata_008A8EC8");
extern NFS_COPY_READONLY Rdata_008A916C rdata_008A916C __asm__("rdata_008A916C");
extern NFS_COPY_READONLY Rdata_008A917C rdata_008A917C __asm__("rdata_008A917C");
extern NFS_COPY_READONLY Rdata_008A9190 rdata_008A9190 __asm__("rdata_008A9190");
extern NFS_COPY_READONLY Rdata_008A91A4 rdata_008A91A4 __asm__("rdata_008A91A4");
extern NFS_COPY_READONLY Rdata_008A91C4 rdata_008A91C4 __asm__("rdata_008A91C4");
extern NFS_COPY_READONLY Rdata_008A91D8 rdata_008A91D8 __asm__("rdata_008A91D8");
extern NFS_COPY_READONLY Rdata_008A9288 rdata_008A9288 __asm__("rdata_008A9288");
extern NFS_COPY_READONLY float rdata_008AB248 __asm__("rdata_008AB248");
extern NFS_COPY_READONLY float rdata_008AB698 __asm__("rdata_008AB698");
extern NFS_COPY_READONLY float rdata_008ADF84 __asm__("rdata_008ADF84");
extern NFS_COPY_READONLY float rdata_008ADF88 __asm__("rdata_008ADF88");
extern NFS_COPY_READONLY Rdata_008ADF8C rdata_008ADF8C __asm__("rdata_008ADF8C");
extern NFS_COPY_READONLY float rdata_008AE8F4 __asm__("rdata_008AE8F4");
extern NFS_COPY_READONLY Rdata_008AFB78 rdata_008AFB78 __asm__("rdata_008AFB78");
extern NFS_COPY_READONLY Rdata_008AFEE8 rdata_008AFEE8 __asm__("rdata_008AFEE8");
extern NFS_COPY_READONLY Rdata_008B01C4 rdata_008B01C4 __asm__("rdata_008B01C4");
extern NFS_COPY_READONLY Rdata_008B02F4 rdata_008B02F4 __asm__("rdata_008B02F4");
extern NFS_COPY_READONLY Rdata_008B02FB rdata_008B02FB __asm__("rdata_008B02FB");
extern NFS_COPY_READONLY float rdata_008B058C __asm__("rdata_008B058C");
extern NFS_COPY_READONLY Rdata_008B05EC rdata_008B05EC __asm__("rdata_008B05EC");
extern NFS_COPY_READONLY Rdata_008B0620 rdata_008B0620 __asm__("rdata_008B0620");
extern NFS_COPY_READONLY Rdata_008B0634 rdata_008B0634 __asm__("rdata_008B0634");
extern NFS_COPY_READONLY Rdata_008B06DC rdata_008B06DC __asm__("rdata_008B06DC");
extern NFS_COPY_READONLY float rdata_008B265C __asm__("rdata_008B265C");
extern NFS_COPY_READONLY Rdata_008B2774 rdata_008B2774 __asm__("rdata_008B2774");
extern NFS_COPY_READONLY float rdata_008B277C __asm__("rdata_008B277C");
extern NFS_COPY_READONLY Rdata_008B2780 rdata_008B2780 __asm__("rdata_008B2780");
extern NFS_COPY_READONLY Rdata_008B27A8 rdata_008B27A8 __asm__("rdata_008B27A8");
extern NFS_COPY_READONLY float rdata_008B27B8 __asm__("rdata_008B27B8");
extern NFS_COPY_READONLY float rdata_008B27BC __asm__("rdata_008B27BC");
extern NFS_COPY_READONLY Rdata_008B27C0 rdata_008B27C0 __asm__("rdata_008B27C0");
extern NFS_COPY_READONLY float rdata_008B27CC __asm__("rdata_008B27CC");
extern NFS_COPY_READONLY Rdata_008B27D0 rdata_008B27D0 __asm__("rdata_008B27D0");
extern NFS_COPY_READONLY float rdata_008B27E0 __asm__("rdata_008B27E0");
extern NFS_COPY_READONLY Rdata_008B27E4 rdata_008B27E4 __asm__("rdata_008B27E4");
extern NFS_COPY_READONLY Rdata_008B27F0 rdata_008B27F0 __asm__("rdata_008B27F0");
extern NFS_COPY_READONLY Rdata_008B2800 rdata_008B2800 __asm__("rdata_008B2800");
extern NFS_COPY_READONLY Rdata_008B2810 rdata_008B2810 __asm__("rdata_008B2810");
extern NFS_COPY_READONLY Rdata_008B2820 rdata_008B2820 __asm__("rdata_008B2820");
extern NFS_COPY_READONLY Rdata_008B2834 rdata_008B2834 __asm__("rdata_008B2834");
extern NFS_COPY_READONLY Rdata_008B2840 rdata_008B2840 __asm__("rdata_008B2840");
extern NFS_COPY_READONLY Rdata_008B284C rdata_008B284C __asm__("rdata_008B284C");
extern NFS_COPY_READONLY Rdata_008B2940 rdata_008B2940 __asm__("rdata_008B2940");
extern NFS_COPY_READONLY Rdata_008B2950 rdata_008B2950 __asm__("rdata_008B2950");
extern NFS_COPY_READONLY Rdata_008B2960 rdata_008B2960 __asm__("rdata_008B2960");
extern NFS_COPY_READONLY Rdata_008B296C rdata_008B296C __asm__("rdata_008B296C");
extern NFS_COPY_READONLY Rdata_008B297C rdata_008B297C __asm__("rdata_008B297C");
extern NFS_COPY_READONLY Rdata_008B2984 rdata_008B2984 __asm__("rdata_008B2984");
extern NFS_COPY_READONLY Rdata_008B2994 rdata_008B2994 __asm__("rdata_008B2994");
extern NFS_COPY_READONLY Rdata_008B299C rdata_008B299C __asm__("rdata_008B299C");
extern NFS_COPY_READONLY Rdata_008B29A4 rdata_008B29A4 __asm__("rdata_008B29A4");
extern NFS_COPY_READONLY Rdata_008B29B8 rdata_008B29B8 __asm__("rdata_008B29B8");
extern NFS_COPY_READONLY Rdata_008B29C8 rdata_008B29C8 __asm__("rdata_008B29C8");
extern NFS_COPY_READONLY Rdata_008B29D4 rdata_008B29D4 __asm__("rdata_008B29D4");
extern NFS_COPY_READONLY Rdata_008B29DC rdata_008B29DC __asm__("rdata_008B29DC");
extern NFS_COPY_READONLY Rdata_008B29EC rdata_008B29EC __asm__("rdata_008B29EC");
extern NFS_COPY_READONLY Rdata_008B29FC rdata_008B29FC __asm__("rdata_008B29FC");
extern NFS_COPY_READONLY float rdata_008B2A04 __asm__("rdata_008B2A04");
extern NFS_COPY_READONLY Rdata_008B2A18 rdata_008B2A18 __asm__("rdata_008B2A18");
extern NFS_COPY_READONLY Rdata_008B2A28 rdata_008B2A28 __asm__("rdata_008B2A28");
extern NFS_COPY_READONLY float rdata_008B2A38 __asm__("rdata_008B2A38");
extern NFS_COPY_READONLY float rdata_008B2A40 __asm__("rdata_008B2A40");
extern NFS_COPY_READONLY Rdata_008B2A44 rdata_008B2A44 __asm__("rdata_008B2A44");
extern NFS_COPY_READONLY Rdata_008B2A5C rdata_008B2A5C __asm__("rdata_008B2A5C");
extern NFS_COPY_READONLY Rdata_008B2A68 rdata_008B2A68 __asm__("rdata_008B2A68");
extern NFS_COPY_READONLY Rdata_008B2A74 rdata_008B2A74 __asm__("rdata_008B2A74");
extern NFS_COPY_READONLY Rdata_008B2A8C rdata_008B2A8C __asm__("rdata_008B2A8C");
extern NFS_COPY_READONLY float rdata_008B2A9C __asm__("rdata_008B2A9C");
extern NFS_COPY_READONLY Rdata_008B2AA0 rdata_008B2AA0 __asm__("rdata_008B2AA0");
extern NFS_COPY_READONLY Rdata_008B2AAC rdata_008B2AAC __asm__("rdata_008B2AAC");
extern NFS_COPY_READONLY Rdata_008B2AB4 rdata_008B2AB4 __asm__("rdata_008B2AB4");
extern NFS_COPY_READONLY Rdata_008B2AD8 rdata_008B2AD8 __asm__("rdata_008B2AD8");
extern NFS_COPY_READONLY Rdata_008B2B00 rdata_008B2B00 __asm__("rdata_008B2B00");
extern NFS_COPY_READONLY Rdata_008B2B38 rdata_008B2B38 __asm__("rdata_008B2B38");
extern NFS_COPY_READONLY Rdata_008B2B58 rdata_008B2B58 __asm__("rdata_008B2B58");
extern NFS_COPY_READONLY Rdata_008B2B98 rdata_008B2B98 __asm__("rdata_008B2B98");
extern NFS_COPY_READONLY float rdata_008B2BD4 __asm__("rdata_008B2BD4");
extern NFS_COPY_READONLY Rdata_008B2BD8 rdata_008B2BD8 __asm__("rdata_008B2BD8");
extern NFS_COPY_READONLY Rdata_008B2E8C rdata_008B2E8C __asm__("rdata_008B2E8C");
extern NFS_COPY_READONLY Rdata_008B2EA0 rdata_008B2EA0 __asm__("rdata_008B2EA0");
extern NFS_COPY_READONLY Rdata_008B2EBC rdata_008B2EBC __asm__("rdata_008B2EBC");
extern NFS_COPY_READONLY Rdata_008B2ED0 rdata_008B2ED0 __asm__("rdata_008B2ED0");
extern NFS_COPY_READONLY Rdata_008B2EE4 rdata_008B2EE4 __asm__("rdata_008B2EE4");
extern NFS_COPY_READONLY float rdata_008B2F28 __asm__("rdata_008B2F28");
extern NFS_COPY_READONLY Rdata_008B2F38 rdata_008B2F38 __asm__("rdata_008B2F38");
extern NFS_COPY_READONLY Rdata_008B2F60 rdata_008B2F60 __asm__("rdata_008B2F60");
extern NFS_COPY_READONLY Rdata_008B2F6B rdata_008B2F6B __asm__("rdata_008B2F6B");
extern NFS_COPY_READONLY Rdata_008B2F84 rdata_008B2F84 __asm__("rdata_008B2F84");
extern NFS_COPY_READONLY Rdata_008B2FB3 rdata_008B2FB3 __asm__("rdata_008B2FB3");
extern NFS_COPY_READONLY float rdata_008B2FE8 __asm__("rdata_008B2FE8");
extern NFS_COPY_READONLY Rdata_008B2FEC rdata_008B2FEC __asm__("rdata_008B2FEC");
extern NFS_COPY_READONLY Rdata_008B2FFF rdata_008B2FFF __asm__("rdata_008B2FFF");
extern NFS_COPY_READONLY Rdata_008B4274 rdata_008B4274 __asm__("rdata_008B4274");
extern NFS_COPY_READONLY Rdata_008B4294 rdata_008B4294 __asm__("rdata_008B4294");
extern NFS_COPY_READONLY Rdata_008B42B4 rdata_008B42B4 __asm__("rdata_008B42B4");
extern NFS_COPY_READONLY Rdata_008B42D4 rdata_008B42D4 __asm__("rdata_008B42D4");
extern NFS_COPY_READONLY Rdata_008B42F4 rdata_008B42F4 __asm__("rdata_008B42F4");
extern NFS_COPY_READONLY Rdata_008B430C rdata_008B430C __asm__("rdata_008B430C");
extern NFS_COPY_READONLY Rdata_008B4324 rdata_008B4324 __asm__("rdata_008B4324");
extern NFS_COPY_READONLY Rdata_008B4344 rdata_008B4344 __asm__("rdata_008B4344");
extern NFS_COPY_READONLY Rdata_008B4364 rdata_008B4364 __asm__("rdata_008B4364");
extern NFS_COPY_READONLY Rdata_008B4380 rdata_008B4380 __asm__("rdata_008B4380");
extern NFS_COPY_READONLY Rdata_008B439C rdata_008B439C __asm__("rdata_008B439C");
extern NFS_COPY_READONLY Rdata_008B43B8 rdata_008B43B8 __asm__("rdata_008B43B8");
extern NFS_COPY_READONLY Rdata_008B43D8 rdata_008B43D8 __asm__("rdata_008B43D8");
extern NFS_COPY_READONLY Rdata_008B43F8 rdata_008B43F8 __asm__("rdata_008B43F8");
extern NFS_COPY_READONLY Rdata_008B4418 rdata_008B4418 __asm__("rdata_008B4418");
extern NFS_COPY_READONLY Rdata_008B4438 rdata_008B4438 __asm__("rdata_008B4438");
extern NFS_COPY_READONLY Rdata_008B444C rdata_008B444C __asm__("rdata_008B444C");
extern NFS_COPY_READONLY Rdata_008B4464 rdata_008B4464 __asm__("rdata_008B4464");
extern NFS_COPY_READONLY Rdata_008B4478 rdata_008B4478 __asm__("rdata_008B4478");
extern NFS_COPY_READONLY Rdata_008B4484 rdata_008B4484 __asm__("rdata_008B4484");
extern NFS_COPY_READONLY Rdata_008B44A0 rdata_008B44A0 __asm__("rdata_008B44A0");
extern NFS_COPY_READONLY Rdata_008B44B4 rdata_008B44B4 __asm__("rdata_008B44B4");
extern NFS_COPY_READONLY Rdata_008B44C8 rdata_008B44C8 __asm__("rdata_008B44C8");
extern NFS_COPY_READONLY Rdata_008B44DC rdata_008B44DC __asm__("rdata_008B44DC");
extern NFS_COPY_READONLY Rdata_008B44F0 rdata_008B44F0 __asm__("rdata_008B44F0");
extern NFS_COPY_READONLY Rdata_008B4500 rdata_008B4500 __asm__("rdata_008B4500");
extern NFS_COPY_READONLY Rdata_008B4514 rdata_008B4514 __asm__("rdata_008B4514");
extern NFS_COPY_READONLY Rdata_008B4528 rdata_008B4528 __asm__("rdata_008B4528");
extern NFS_COPY_READONLY Rdata_008B453C rdata_008B453C __asm__("rdata_008B453C");
extern NFS_COPY_READONLY Rdata_008B4548 rdata_008B4548 __asm__("rdata_008B4548");
extern NFS_COPY_READONLY Rdata_008B455C rdata_008B455C __asm__("rdata_008B455C");
extern NFS_COPY_READONLY Rdata_008B4564 rdata_008B4564 __asm__("rdata_008B4564");
extern NFS_COPY_READONLY Rdata_008B456C rdata_008B456C __asm__("rdata_008B456C");
extern NFS_COPY_READONLY Rdata_008B4574 rdata_008B4574 __asm__("rdata_008B4574");
extern NFS_COPY_READONLY Rdata_008B457C rdata_008B457C __asm__("rdata_008B457C");
extern NFS_COPY_READONLY Rdata_008B4584 rdata_008B4584 __asm__("rdata_008B4584");
extern NFS_COPY_READONLY Rdata_008B458C rdata_008B458C __asm__("rdata_008B458C");
extern NFS_COPY_READONLY Rdata_008B4594 rdata_008B4594 __asm__("rdata_008B4594");
extern NFS_COPY_READONLY Rdata_008B459C rdata_008B459C __asm__("rdata_008B459C");
extern NFS_COPY_READONLY Rdata_008B46DC rdata_008B46DC __asm__("rdata_008B46DC");
extern NFS_COPY_READONLY Rdata_008B46F4 rdata_008B46F4 __asm__("rdata_008B46F4");
extern NFS_COPY_READONLY Rdata_008B4708 rdata_008B4708 __asm__("rdata_008B4708");
extern NFS_COPY_READONLY Rdata_008B4720 rdata_008B4720 __asm__("rdata_008B4720");
extern NFS_COPY_READONLY Rdata_008B4730 rdata_008B4730 __asm__("rdata_008B4730");
extern NFS_COPY_READONLY Rdata_008B4738 rdata_008B4738 __asm__("rdata_008B4738");
extern NFS_COPY_READONLY Rdata_008B4760 rdata_008B4760 __asm__("rdata_008B4760");
extern NFS_COPY_READONLY Rdata_008B47A0 rdata_008B47A0 __asm__("rdata_008B47A0");
extern NFS_COPY_READONLY Rdata_008B483C rdata_008B483C __asm__("rdata_008B483C");
extern NFS_COPY_READONLY Rdata_008B48D8 rdata_008B48D8 __asm__("rdata_008B48D8");
extern NFS_COPY_READONLY Rdata_008B4910 rdata_008B4910 __asm__("rdata_008B4910");
extern NFS_COPY_READONLY Rdata_008B4A68 rdata_008B4A68 __asm__("rdata_008B4A68");
extern NFS_COPY_READONLY Rdata_008B4A78 rdata_008B4A78 __asm__("rdata_008B4A78");
extern NFS_COPY_READONLY Rdata_008B4A8C rdata_008B4A8C __asm__("rdata_008B4A8C");
extern NFS_COPY_READONLY Rdata_008B4A98 rdata_008B4A98 __asm__("rdata_008B4A98");
extern NFS_COPY_READONLY Rdata_008B4AA0 rdata_008B4AA0 __asm__("rdata_008B4AA0");
extern NFS_COPY_READONLY Rdata_008B4AC0 rdata_008B4AC0 __asm__("rdata_008B4AC0");
extern NFS_COPY_READONLY Rdata_008B4ADC rdata_008B4ADC __asm__("rdata_008B4ADC");
extern NFS_COPY_READONLY Rdata_008B4AFC rdata_008B4AFC __asm__("rdata_008B4AFC");
extern NFS_COPY_READONLY float rdata_008B4B30 __asm__("rdata_008B4B30");
extern NFS_COPY_READONLY Rdata_008B4B64 rdata_008B4B64 __asm__("rdata_008B4B64");
extern NFS_COPY_READONLY float rdata_008B4BB0 __asm__("rdata_008B4BB0");
extern NFS_COPY_READONLY float rdata_008B4BB4 __asm__("rdata_008B4BB4");
extern NFS_COPY_READONLY float rdata_008B4BC8 __asm__("rdata_008B4BC8");
extern NFS_COPY_READONLY float rdata_008B4BCC __asm__("rdata_008B4BCC");
extern NFS_COPY_READONLY float rdata_008B4BD0 __asm__("rdata_008B4BD0");
extern NFS_COPY_READONLY float rdata_008B4BD4 __asm__("rdata_008B4BD4");
extern NFS_COPY_READONLY float rdata_008B4BD8 __asm__("rdata_008B4BD8");
extern NFS_COPY_READONLY Rdata_008B4BDC rdata_008B4BDC __asm__("rdata_008B4BDC");
extern NFS_COPY_READONLY Rdata_008B4C1C rdata_008B4C1C __asm__("rdata_008B4C1C");
extern NFS_COPY_READONLY Rdata_008B4C38 rdata_008B4C38 __asm__("rdata_008B4C38");
extern NFS_COPY_READONLY Rdata_008B4C44 rdata_008B4C44 __asm__("rdata_008B4C44");
extern NFS_COPY_READONLY Rdata_008B4C60 rdata_008B4C60 __asm__("rdata_008B4C60");
extern NFS_COPY_READONLY Rdata_008B4CA4 rdata_008B4CA4 __asm__("rdata_008B4CA4");
extern NFS_COPY_READONLY Rdata_008B4CAC rdata_008B4CAC __asm__("rdata_008B4CAC");
extern NFS_COPY_READONLY Rdata_008B4CB4 rdata_008B4CB4 __asm__("rdata_008B4CB4");
extern NFS_COPY_READONLY Rdata_008B4CC4 rdata_008B4CC4 __asm__("rdata_008B4CC4");
extern NFS_COPY_READONLY Rdata_008B4CCC rdata_008B4CCC __asm__("rdata_008B4CCC");
extern NFS_COPY_READONLY Rdata_008B4CD4 rdata_008B4CD4 __asm__("rdata_008B4CD4");
extern NFS_COPY_READONLY Rdata_008B4CDC rdata_008B4CDC __asm__("rdata_008B4CDC");
extern NFS_COPY_READONLY Rdata_008B4CE4 rdata_008B4CE4 __asm__("rdata_008B4CE4");
extern NFS_COPY_READONLY Rdata_008B4CEC rdata_008B4CEC __asm__("rdata_008B4CEC");
extern NFS_COPY_READONLY Rdata_008B4CFC rdata_008B4CFC __asm__("rdata_008B4CFC");
extern NFS_COPY_READONLY Rdata_008B4D10 rdata_008B4D10 __asm__("rdata_008B4D10");
extern NFS_COPY_READONLY Rdata_008B4D24 rdata_008B4D24 __asm__("rdata_008B4D24");
extern NFS_COPY_READONLY Rdata_008B4D34 rdata_008B4D34 __asm__("rdata_008B4D34");
extern NFS_COPY_READONLY Rdata_008B4D44 rdata_008B4D44 __asm__("rdata_008B4D44");
extern NFS_COPY_READONLY Rdata_008B4D54 rdata_008B4D54 __asm__("rdata_008B4D54");
extern NFS_COPY_READONLY Rdata_008B4D64 rdata_008B4D64 __asm__("rdata_008B4D64");
extern NFS_COPY_READONLY Rdata_008B4D74 rdata_008B4D74 __asm__("rdata_008B4D74");
extern NFS_COPY_READONLY Rdata_008B4D84 rdata_008B4D84 __asm__("rdata_008B4D84");
extern NFS_COPY_READONLY Rdata_008B4D9C rdata_008B4D9C __asm__("rdata_008B4D9C");
extern NFS_COPY_READONLY Rdata_008B4DA8 rdata_008B4DA8 __asm__("rdata_008B4DA8");
extern NFS_COPY_READONLY Rdata_008B4DB4 rdata_008B4DB4 __asm__("rdata_008B4DB4");
extern NFS_COPY_READONLY Rdata_008B4DC0 rdata_008B4DC0 __asm__("rdata_008B4DC0");
extern NFS_COPY_READONLY Rdata_008B4DC8 rdata_008B4DC8 __asm__("rdata_008B4DC8");
extern NFS_COPY_READONLY Rdata_008B4DD4 rdata_008B4DD4 __asm__("rdata_008B4DD4");
extern NFS_COPY_READONLY Rdata_008B4DDC rdata_008B4DDC __asm__("rdata_008B4DDC");
extern NFS_COPY_READONLY Rdata_008B4DE4 rdata_008B4DE4 __asm__("rdata_008B4DE4");
extern NFS_COPY_READONLY Rdata_008B4DF0 rdata_008B4DF0 __asm__("rdata_008B4DF0");
extern NFS_COPY_READONLY Rdata_008B4DFC rdata_008B4DFC __asm__("rdata_008B4DFC");
extern NFS_COPY_READONLY Rdata_008B4E04 rdata_008B4E04 __asm__("rdata_008B4E04");
extern NFS_COPY_READONLY Rdata_008B4E14 rdata_008B4E14 __asm__("rdata_008B4E14");
extern NFS_COPY_READONLY Rdata_008B4E24 rdata_008B4E24 __asm__("rdata_008B4E24");
extern NFS_COPY_READONLY Rdata_008B4E38 rdata_008B4E38 __asm__("rdata_008B4E38");
extern NFS_COPY_READONLY Rdata_008B4E48 rdata_008B4E48 __asm__("rdata_008B4E48");
extern NFS_COPY_READONLY Rdata_008B4E54 rdata_008B4E54 __asm__("rdata_008B4E54");
extern NFS_COPY_READONLY Rdata_008B4E60 rdata_008B4E60 __asm__("rdata_008B4E60");
extern NFS_COPY_READONLY Rdata_008B4E70 rdata_008B4E70 __asm__("rdata_008B4E70");
extern NFS_COPY_READONLY Rdata_008B4E7C rdata_008B4E7C __asm__("rdata_008B4E7C");
extern NFS_COPY_READONLY Rdata_008B4E8C rdata_008B4E8C __asm__("rdata_008B4E8C");
extern NFS_COPY_READONLY Rdata_008B4E98 rdata_008B4E98 __asm__("rdata_008B4E98");
extern NFS_COPY_READONLY Rdata_008B4EA4 rdata_008B4EA4 __asm__("rdata_008B4EA4");
extern NFS_COPY_READONLY Rdata_008B4EAC rdata_008B4EAC __asm__("rdata_008B4EAC");
extern NFS_COPY_READONLY Rdata_008B4EBC rdata_008B4EBC __asm__("rdata_008B4EBC");
extern NFS_COPY_READONLY Rdata_008B4EC8 rdata_008B4EC8 __asm__("rdata_008B4EC8");
extern NFS_COPY_READONLY Rdata_008B4ED4 rdata_008B4ED4 __asm__("rdata_008B4ED4");
extern NFS_COPY_READONLY uint32_t rdata_008B4EE0 __asm__("rdata_008B4EE0");
extern NFS_COPY_READONLY Rdata_008B4EE4 rdata_008B4EE4 __asm__("rdata_008B4EE4");
extern NFS_COPY_READONLY Rdata_008B4EEC rdata_008B4EEC __asm__("rdata_008B4EEC");
extern NFS_COPY_READONLY Rdata_008B4F04 rdata_008B4F04 __asm__("rdata_008B4F04");
extern NFS_COPY_READONLY Rdata_008B4F1C rdata_008B4F1C __asm__("rdata_008B4F1C");
extern NFS_COPY_READONLY Rdata_008B4F34 rdata_008B4F34 __asm__("rdata_008B4F34");
extern NFS_COPY_READONLY Rdata_008B4F48 rdata_008B4F48 __asm__("rdata_008B4F48");
extern NFS_COPY_READONLY Rdata_008B4F5C rdata_008B4F5C __asm__("rdata_008B4F5C");
extern NFS_COPY_READONLY Rdata_008B4F6C rdata_008B4F6C __asm__("rdata_008B4F6C");
extern NFS_COPY_READONLY Rdata_008B4F84 rdata_008B4F84 __asm__("rdata_008B4F84");
extern NFS_COPY_READONLY Rdata_008B4F9C rdata_008B4F9C __asm__("rdata_008B4F9C");
extern NFS_COPY_READONLY Rdata_008B4FAC rdata_008B4FAC __asm__("rdata_008B4FAC");
extern NFS_COPY_READONLY Rdata_008B4FBC rdata_008B4FBC __asm__("rdata_008B4FBC");
extern NFS_COPY_READONLY Rdata_008B4FD0 rdata_008B4FD0 __asm__("rdata_008B4FD0");
extern NFS_COPY_READONLY Rdata_008B4FE4 rdata_008B4FE4 __asm__("rdata_008B4FE4");
extern NFS_COPY_READONLY Rdata_008B4FF0 rdata_008B4FF0 __asm__("rdata_008B4FF0");
extern NFS_COPY_READONLY Rdata_008B4FFC rdata_008B4FFC __asm__("rdata_008B4FFC");
extern NFS_COPY_READONLY Rdata_008B5008 rdata_008B5008 __asm__("rdata_008B5008");
extern NFS_COPY_READONLY Rdata_008B5014 rdata_008B5014 __asm__("rdata_008B5014");
extern NFS_COPY_READONLY Rdata_008B502C rdata_008B502C __asm__("rdata_008B502C");
extern NFS_COPY_READONLY Rdata_008B503C rdata_008B503C __asm__("rdata_008B503C");
extern NFS_COPY_READONLY Rdata_008B5048 rdata_008B5048 __asm__("rdata_008B5048");
extern NFS_COPY_READONLY Rdata_008B5054 rdata_008B5054 __asm__("rdata_008B5054");
extern NFS_COPY_READONLY Rdata_008B505C rdata_008B505C __asm__("rdata_008B505C");
extern NFS_COPY_READONLY Rdata_008B5090 rdata_008B5090 __asm__("rdata_008B5090");
extern NFS_COPY_READONLY float rdata_008B50BC __asm__("rdata_008B50BC");
extern NFS_COPY_READONLY Rdata_008B50C0 rdata_008B50C0 __asm__("rdata_008B50C0");
extern NFS_COPY_READONLY Rdata_008B50E8 rdata_008B50E8 __asm__("rdata_008B50E8");
extern NFS_COPY_READONLY Rdata_008B51DC rdata_008B51DC __asm__("rdata_008B51DC");
extern NFS_COPY_READONLY Rdata_008B51F0 rdata_008B51F0 __asm__("rdata_008B51F0");
extern NFS_COPY_READONLY Rdata_008B5208 rdata_008B5208 __asm__("rdata_008B5208");
extern NFS_COPY_READONLY Rdata_008B5220 rdata_008B5220 __asm__("rdata_008B5220");
extern NFS_COPY_READONLY Rdata_008B52D0 rdata_008B52D0 __asm__("rdata_008B52D0");
extern NFS_COPY_READONLY Rdata_008B52DC rdata_008B52DC __asm__("rdata_008B52DC");
extern NFS_COPY_READONLY Rdata_008B52E8 rdata_008B52E8 __asm__("rdata_008B52E8");
extern NFS_COPY_READONLY Rdata_008B52FC rdata_008B52FC __asm__("rdata_008B52FC");
extern NFS_COPY_READONLY Rdata_008B5310 rdata_008B5310 __asm__("rdata_008B5310");
extern NFS_COPY_READONLY Rdata_008B5324 rdata_008B5324 __asm__("rdata_008B5324");
extern NFS_COPY_READONLY Rdata_008B5338 rdata_008B5338 __asm__("rdata_008B5338");
extern NFS_COPY_READONLY Rdata_008B5344 rdata_008B5344 __asm__("rdata_008B5344");
extern NFS_COPY_READONLY Rdata_008B5364 rdata_008B5364 __asm__("rdata_008B5364");
extern NFS_COPY_READONLY Rdata_008B536C rdata_008B536C __asm__("rdata_008B536C");
extern NFS_COPY_READONLY Rdata_008B5874 rdata_008B5874 __asm__("rdata_008B5874");
extern NFS_COPY_READONLY Rdata_008B587C rdata_008B587C __asm__("rdata_008B587C");
extern NFS_COPY_READONLY Rdata_008B5884 rdata_008B5884 __asm__("rdata_008B5884");
extern NFS_COPY_READONLY Rdata_008B588C rdata_008B588C __asm__("rdata_008B588C");
extern NFS_COPY_READONLY Rdata_008B5898 rdata_008B5898 __asm__("rdata_008B5898");
extern NFS_COPY_READONLY Rdata_008B58A4 rdata_008B58A4 __asm__("rdata_008B58A4");
extern NFS_COPY_READONLY Rdata_008B5A10 rdata_008B5A10 __asm__("rdata_008B5A10");
extern NFS_COPY_READONLY Rdata_008B5A4C rdata_008B5A4C __asm__("rdata_008B5A4C");
extern NFS_COPY_READONLY Rdata_008B5A78 rdata_008B5A78 __asm__("rdata_008B5A78");
extern NFS_COPY_READONLY float rdata_008B5A98 __asm__("rdata_008B5A98");
extern NFS_COPY_READONLY float rdata_008B5A9C __asm__("rdata_008B5A9C");
extern NFS_COPY_READONLY Rdata_008B5AA0 rdata_008B5AA0 __asm__("rdata_008B5AA0");
extern NFS_COPY_READONLY Rdata_008B5B34 rdata_008B5B34 __asm__("rdata_008B5B34");
extern NFS_COPY_READONLY Rdata_008B5B60 rdata_008B5B60 __asm__("rdata_008B5B60");
extern NFS_COPY_READONLY Rdata_008B5BB8 rdata_008B5BB8 __asm__("rdata_008B5BB8");
extern NFS_COPY_READONLY Rdata_008B5BDC rdata_008B5BDC __asm__("rdata_008B5BDC");
extern NFS_COPY_READONLY Rdata_008B5BE4 rdata_008B5BE4 __asm__("rdata_008B5BE4");
extern NFS_COPY_READONLY Rdata_008B5BEC rdata_008B5BEC __asm__("rdata_008B5BEC");
extern NFS_COPY_READONLY Rdata_008B5C18 rdata_008B5C18 __asm__("rdata_008B5C18");
extern NFS_COPY_READONLY Rdata_008B5C28 rdata_008B5C28 __asm__("rdata_008B5C28");
extern NFS_COPY_READONLY Rdata_008B5C3C rdata_008B5C3C __asm__("rdata_008B5C3C");
extern NFS_COPY_READONLY Rdata_008B5C50 rdata_008B5C50 __asm__("rdata_008B5C50");
extern NFS_COPY_READONLY float rdata_008B5C90 __asm__("rdata_008B5C90");
extern NFS_COPY_READONLY float rdata_008B5C94 __asm__("rdata_008B5C94");
extern NFS_COPY_READONLY Rdata_008B5C9C rdata_008B5C9C __asm__("rdata_008B5C9C");
extern NFS_COPY_READONLY float rdata_008B5D50 __asm__("rdata_008B5D50");
extern NFS_COPY_READONLY Rdata_008B5DA4 rdata_008B5DA4 __asm__("rdata_008B5DA4");
extern Data_008EB344 data_008EB344 __asm__("data_008EB344");
extern Data_008EEADC data_008EEADC __asm__("data_008EEADC");
extern Data_008EEAF4 data_008EEAF4 __asm__("data_008EEAF4");
extern uint32_t data_008EEB00 __asm__("data_008EEB00");
extern Data_008F2928 data_008F2928 __asm__("data_008F2928");
extern NfsPtr data_008F8690 __asm__("data_008F8690");
extern Data_008F9334 data_008F9334 __asm__("data_008F9334");
extern Data_00901B28 data_00901B28 __asm__("data_00901B28");
extern Data_009020A8 data_009020A8 __asm__("data_009020A8");
extern Data_009020D0 data_009020D0 __asm__("data_009020D0");
extern Data_009020DC data_009020DC __asm__("data_009020DC");
extern Data_009020E4 data_009020E4 __asm__("data_009020E4");
extern uint32_t data_00902140 __asm__("data_00902140");
extern float data_00902148 __asm__("data_00902148");
extern Data_0090214C data_0090214C __asm__("data_0090214C");
extern Data_00902160 data_00902160 __asm__("data_00902160");
extern uint32_t data_00903164 __asm__("data_00903164");
extern uint32_t data_00903190 __asm__("data_00903190");
extern uint32_t data_00903194 __asm__("data_00903194");
extern uint32_t data_00903198 __asm__("data_00903198");
extern uint32_t data_0090319C __asm__("data_0090319C");
extern uint32_t data_009031A0 __asm__("data_009031A0");
extern uint32_t data_009031A4 __asm__("data_009031A4");
extern uint32_t data_009031A8 __asm__("data_009031A8");
extern Data_009031AC data_009031AC __asm__("data_009031AC");
extern float data_009031DC __asm__("data_009031DC");
extern Data_009031E0 data_009031E0 __asm__("data_009031E0");
extern float data_009031F0 __asm__("data_009031F0");
extern Data_009031F4 data_009031F4 __asm__("data_009031F4");
extern float data_00903284 __asm__("data_00903284");
extern float data_00903288 __asm__("data_00903288");
extern uint32_t data_0090328C __asm__("data_0090328C");
extern Data_00903290 data_00903290 __asm__("data_00903290");
extern uint32_t data_0090330C __asm__("data_0090330C");
extern Data_00903310 data_00903310 __asm__("data_00903310");
extern float data_00903314 __asm__("data_00903314");
extern uint32_t data_00903318 __asm__("data_00903318");
extern uint32_t data_0090331C __asm__("data_0090331C");
extern uint32_t data_00903384 __asm__("data_00903384");
extern Data_00903388 data_00903388 __asm__("data_00903388");
extern Data_009033F0 data_009033F0 __asm__("data_009033F0");
extern Data_009034E4 data_009034E4 __asm__("data_009034E4");
extern float data_009034FC __asm__("data_009034FC");
extern float data_00903500 __asm__("data_00903500");
extern float data_00903504 __asm__("data_00903504");
extern float data_00903508 __asm__("data_00903508");
extern float data_0090350C __asm__("data_0090350C");
extern float data_00903510 __asm__("data_00903510");
extern float data_00903514 __asm__("data_00903514");
extern Data_00903518 data_00903518 __asm__("data_00903518");
extern uint32_t data_00903524 __asm__("data_00903524");
extern uint32_t data_00903528 __asm__("data_00903528");
extern uint32_t data_0090352C __asm__("data_0090352C");
extern uint32_t data_00903530 __asm__("data_00903530");
extern float data_00903540 __asm__("data_00903540");
extern uint32_t data_0090354C __asm__("data_0090354C");
extern Data_00903660 data_00903660 __asm__("data_00903660");
extern Data_00903694 data_00903694 __asm__("data_00903694");
extern Data_00904A04 data_00904A04 __asm__("data_00904A04");
extern Data_00904A14 data_00904A14 __asm__("data_00904A14");
extern uint32_t data_00904A20 __asm__("data_00904A20");
extern float data_00904A24 __asm__("data_00904A24");
extern float data_00904A28 __asm__("data_00904A28");
extern Data_00904A2C data_00904A2C __asm__("data_00904A2C");
extern float data_00904A60 __asm__("data_00904A60");
extern float data_00904A64 __asm__("data_00904A64");
extern Data_00904A6C data_00904A6C __asm__("data_00904A6C");
extern Data_00904A80 data_00904A80 __asm__("data_00904A80");
extern uint32_t data_00904A90 __asm__("data_00904A90");
extern float data_00904A94 __asm__("data_00904A94");
extern Data_00904A98 data_00904A98 __asm__("data_00904A98");
extern float data_00904AC4 __asm__("data_00904AC4");
extern float data_00904AC8 __asm__("data_00904AC8");
extern uint32_t data_00904ACC __asm__("data_00904ACC");
extern uint32_t data_00904AD0 __asm__("data_00904AD0");
extern float data_00904AD4 __asm__("data_00904AD4");
extern Data_00904AD8 data_00904AD8 __asm__("data_00904AD8");
extern Data_00904AE0 data_00904AE0 __asm__("data_00904AE0");
extern float data_00904AE8 __asm__("data_00904AE8");
extern float data_00904AEC __asm__("data_00904AEC");
extern float data_00904B2C __asm__("data_00904B2C");
extern float data_00904B30 __asm__("data_00904B30");
extern float data_00904B34 __asm__("data_00904B34");
extern float data_00904B38 __asm__("data_00904B38");
extern Data_00905D48 data_00905D48 __asm__("data_00905D48");
extern Data_0090DE48 data_0090DE48 __asm__("data_0090DE48");
extern Data_0090DE49 data_0090DE49 __asm__("data_0090DE49");
extern uint32_t bss_0090E674 __asm__("bss_0090E674");
extern Bss_00913BE4 bss_00913BE4 __asm__("bss_00913BE4");
extern uint8_t bss_00915F78 __asm__("bss_00915F78");
extern Bss_00915F79 bss_00915F79 __asm__("bss_00915F79");
extern uint32_t bss_00916008 __asm__("bss_00916008");
extern uint32_t bss_00925954 __asm__("bss_00925954");
extern uint32_t bss_00925958 __asm__("bss_00925958");
extern float bss_00926150 __asm__("bss_00926150");
extern float bss_00926154 __asm__("bss_00926154");
extern Bss_00926158 bss_00926158 __asm__("bss_00926158");
extern float bss_00988E74 __asm__("bss_00988E74");
extern Bss_00993F60 bss_00993F60 __asm__("bss_00993F60");
extern Bss_009942D8 bss_009942D8 __asm__("bss_009942D8");
extern Bss_0099434C bss_0099434C __asm__("bss_0099434C");
extern Bss_00994354 bss_00994354 __asm__("bss_00994354");
extern float bss_0099435C __asm__("bss_0099435C");
extern Bss_00994360 bss_00994360 __asm__("bss_00994360");
extern uint32_t bss_009A2DC8 __asm__("bss_009A2DC8");
extern Bss_009A2DCC bss_009A2DCC __asm__("bss_009A2DCC");
extern Bss_009A2DD8 bss_009A2DD8 __asm__("bss_009A2DD8");
extern Bss_009A2F40 bss_009A2F40 __asm__("bss_009A2F40");
extern uint32_t bss_009A39F8 __asm__("bss_009A39F8");
extern uint32_t bss_009A39FC __asm__("bss_009A39FC");
extern NfsPtr bss_009A3A00 __asm__("bss_009A3A00");
extern uint32_t bss_009A3A04 __asm__("bss_009A3A04");
extern uint32_t bss_009A3A08 __asm__("bss_009A3A08");
extern Bss_009A3A0C bss_009A3A0C __asm__("bss_009A3A0C");
extern uint32_t bss_009A3A14 __asm__("bss_009A3A14");
extern Bss_009A3A18 bss_009A3A18 __asm__("bss_009A3A18");
extern Bss_009A3A2C bss_009A3A2C __asm__("bss_009A3A2C");
extern uint32_t bss_009A3A38 __asm__("bss_009A3A38");
extern uint32_t bss_009A3A3C __asm__("bss_009A3A3C");
extern uint32_t bss_009A3A40 __asm__("bss_009A3A40");
extern uint32_t bss_009A3A44 __asm__("bss_009A3A44");
extern uint32_t bss_009A3A4C __asm__("bss_009A3A4C");
extern uint32_t bss_009A3A50 __asm__("bss_009A3A50");
extern uint32_t bss_009A3A54 __asm__("bss_009A3A54");
extern uint32_t bss_009A3A58 __asm__("bss_009A3A58");
extern uint32_t bss_009A3A5C __asm__("bss_009A3A5C");
extern uint32_t bss_009A3A60 __asm__("bss_009A3A60");
extern uint32_t bss_009A3A68 __asm__("bss_009A3A68");
extern NfsPtr bss_009A3A6C __asm__("bss_009A3A6C");
extern Bss_009A3A78 bss_009A3A78 __asm__("bss_009A3A78");
extern uint32_t bss_009A3A80 __asm__("bss_009A3A80");
extern uint32_t bss_009A3A84 __asm__("bss_009A3A84");
extern uint32_t bss_009A3AB8 __asm__("bss_009A3AB8");
extern NfsPtr bss_009A3AC4 __asm__("bss_009A3AC4");
extern NfsPtr bss_009A3AC8 __asm__("bss_009A3AC8");
extern uint32_t bss_009A3ACC __asm__("bss_009A3ACC");
extern Bss_009A3B30 bss_009A3B30 __asm__("bss_009A3B30");
extern Bss_009AA478 bss_009AA478 __asm__("bss_009AA478");
extern Bss_009AA480 bss_009AA480 __asm__("bss_009AA480");
extern Bss_009AA48C bss_009AA48C __asm__("bss_009AA48C");
extern Bss_009AA4AC bss_009AA4AC __asm__("bss_009AA4AC");
extern Bss_009AA4C4 bss_009AA4C4 __asm__("bss_009AA4C4");
extern Bss_009AA4D0 bss_009AA4D0 __asm__("bss_009AA4D0");
extern Bss_009AA4D8 bss_009AA4D8 __asm__("bss_009AA4D8");
extern Bss_009AB24C bss_009AB24C __asm__("bss_009AB24C");
extern float bss_009AB254 __asm__("bss_009AB254");
extern Bss_009AB678 bss_009AB678 __asm__("bss_009AB678");
extern uint32_t bss_009AE354 __asm__("bss_009AE354");
extern uint32_t bss_009AE358 __asm__("bss_009AE358");
extern Bss_009AE35C bss_009AE35C __asm__("bss_009AE35C");
extern Bss_009AE4A0 bss_009AE4A0 __asm__("bss_009AE4A0");
extern int32_t bss_009AF27C __asm__("bss_009AF27C");
extern uint32_t bss_009AF280 __asm__("bss_009AF280");
extern uint32_t bss_009AF284 __asm__("bss_009AF284");
extern Bss_009AF288 bss_009AF288 __asm__("bss_009AF288");
extern NfsPtr bss_009B0788 __asm__("bss_009B0788");
extern Bss_009B078C bss_009B078C __asm__("bss_009B078C");
extern Bss_009B085C bss_009B085C __asm__("bss_009B085C");
extern uint32_t bss_009B08A4 __asm__("bss_009B08A4");
extern uint8_t bss_009B08FC __asm__("bss_009B08FC");
extern Bss_009B08FD bss_009B08FD __asm__("bss_009B08FD");
extern NfsPtr bss_009B0900 __asm__("bss_009B0900");
extern uint32_t bss_009B0908 __asm__("bss_009B0908");
extern uint32_t bss_009B090C __asm__("bss_009B090C");
extern Bss_009B0920 bss_009B0920 __asm__("bss_009B0920");
extern uint32_t bss_009B092C __asm__("bss_009B092C");
extern uint32_t bss_009B0930 __asm__("bss_009B0930");
extern Bss_009B0934 bss_009B0934 __asm__("bss_009B0934");
extern Bss_009B0940 bss_009B0940 __asm__("bss_009B0940");
extern Bss_009B096C bss_009B096C __asm__("bss_009B096C");
extern uint32_t bss_009B0974 __asm__("bss_009B0974");
extern Bss_009B0994 bss_009B0994 __asm__("bss_009B0994");
extern float bss_009B099C __asm__("bss_009B099C");
extern uint32_t bss_009B09B4 __asm__("bss_009B09B4");
extern NfsPtr bss_009B09B8 __asm__("bss_009B09B8");
extern uint32_t bss_009B09C0 __asm__("bss_009B09C0");
extern uint32_t bss_009B09CC __asm__("bss_009B09CC");
extern uint32_t bss_009B09D0 __asm__("bss_009B09D0");
extern uint32_t bss_009B09E4 __asm__("bss_009B09E4");
extern uint32_t bss_009B09E8 __asm__("bss_009B09E8");
extern uint32_t bss_009B0A18 __asm__("bss_009B0A18");
extern Bss_009B0A1C bss_009B0A1C __asm__("bss_009B0A1C");
extern uint32_t bss_009B0A30 __asm__("bss_009B0A30");
extern float bss_009B0A34 __asm__("bss_009B0A34");
extern float bss_009B0A3C __asm__("bss_009B0A3C");
extern Bss_009B0A40 bss_009B0A40 __asm__("bss_009B0A40");
extern uint32_t bss_009B0A4C __asm__("bss_009B0A4C");
extern Bss_009B0A50 bss_009B0A50 __asm__("bss_009B0A50");
extern Bss_009B0A58 bss_009B0A58 __asm__("bss_009B0A58");
extern uint32_t bss_009B0A70 __asm__("bss_009B0A70");
extern float bss_009B0AA0 __asm__("bss_009B0AA0");
extern float bss_009B0AA4 __asm__("bss_009B0AA4");
extern Bss_009B0AA8 bss_009B0AA8 __asm__("bss_009B0AA8");
extern Bss_009B0BC8 bss_009B0BC8 __asm__("bss_009B0BC8");
extern float bss_009B0BD0 __asm__("bss_009B0BD0");
extern uint32_t bss_009B0BF0 __asm__("bss_009B0BF0");
extern uint32_t bss_009B0BF4 __asm__("bss_009B0BF4");
extern uint32_t bss_009B0BF8 __asm__("bss_009B0BF8");
extern uint32_t bss_009B0BFC __asm__("bss_009B0BFC");
extern uint32_t bss_009B0C00 __asm__("bss_009B0C00");
extern uint32_t bss_009B0C04 __asm__("bss_009B0C04");
extern uint32_t bss_009B0C08 __asm__("bss_009B0C08");
extern uint32_t bss_009B0C0C __asm__("bss_009B0C0C");
extern uint32_t bss_009B0C10 __asm__("bss_009B0C10");
extern uint32_t bss_009B0C14 __asm__("bss_009B0C14");
extern uint32_t bss_009B0C18 __asm__("bss_009B0C18");
extern uint32_t bss_009B0C1C __asm__("bss_009B0C1C");
extern uint32_t bss_009B0C20 __asm__("bss_009B0C20");
extern uint32_t bss_009B0C24 __asm__("bss_009B0C24");
extern uint32_t bss_009B0C28 __asm__("bss_009B0C28");
extern uint32_t bss_009B0C2C __asm__("bss_009B0C2C");
extern Bss_009B0C3C bss_009B0C3C __asm__("bss_009B0C3C");
extern uint32_t bss_009B27E0 __asm__("bss_009B27E0");
extern Bss_009B27E4 bss_009B27E4 __asm__("bss_009B27E4");
extern Bss_009B2800 bss_009B2800 __asm__("bss_009B2800");
extern float bss_009B2804 __asm__("bss_009B2804");
extern float bss_009B2808 __asm__("bss_009B2808");
extern uint32_t bss_009B280C __asm__("bss_009B280C");
extern float bss_009B2810 __asm__("bss_009B2810");
extern float bss_009B2814 __asm__("bss_009B2814");
extern float bss_009B2818 __asm__("bss_009B2818");
extern uint32_t bss_009B281C __asm__("bss_009B281C");
extern float bss_009B2820 __asm__("bss_009B2820");
extern float bss_009B2824 __asm__("bss_009B2824");
extern float bss_009B2828 __asm__("bss_009B2828");
extern uint32_t bss_009B282C __asm__("bss_009B282C");
extern float bss_009B2830 __asm__("bss_009B2830");
extern float bss_009B2834 __asm__("bss_009B2834");
extern float bss_009B2838 __asm__("bss_009B2838");
extern Bss_009B283C bss_009B283C __asm__("bss_009B283C");
extern Bss_009B2A10 bss_009B2A10 __asm__("bss_009B2A10");
extern Bss_009B2A90 bss_009B2A90 __asm__("bss_009B2A90");
extern Bss_009B2AF0 bss_009B2AF0 __asm__("bss_009B2AF0");
extern float bss_009B2AF4 __asm__("bss_009B2AF4");
extern float bss_009B2AF8 __asm__("bss_009B2AF8");
extern uint32_t bss_009B2AFC __asm__("bss_009B2AFC");
extern float bss_009B2B00 __asm__("bss_009B2B00");
extern float bss_009B2B04 __asm__("bss_009B2B04");
extern float bss_009B2B08 __asm__("bss_009B2B08");
extern uint32_t bss_009B2B0C __asm__("bss_009B2B0C");
extern float bss_009B2B10 __asm__("bss_009B2B10");
extern float bss_009B2B14 __asm__("bss_009B2B14");
extern float bss_009B2B18 __asm__("bss_009B2B18");
extern uint32_t bss_009B2B1C __asm__("bss_009B2B1C");
extern uint32_t bss_009B2B20 __asm__("bss_009B2B20");
extern float bss_009B2B24 __asm__("bss_009B2B24");
extern float bss_009B2B28 __asm__("bss_009B2B28");
extern Bss_009B2B2C bss_009B2B2C __asm__("bss_009B2B2C");
extern Bss_009B3504 bss_009B3504 __asm__("bss_009B3504");
extern Bss_009B3510 bss_009B3510 __asm__("bss_009B3510");
extern float bss_009B3600 __asm__("bss_009B3600");
extern float bss_009B3604 __asm__("bss_009B3604");
extern float bss_009B3608 __asm__("bss_009B3608");
extern float bss_009B360C __asm__("bss_009B360C");
extern float bss_009B3610 __asm__("bss_009B3610");
extern float bss_009B3614 __asm__("bss_009B3614");
extern float bss_009B3618 __asm__("bss_009B3618");
extern float bss_009B361C __asm__("bss_009B361C");
extern float bss_009B3620 __asm__("bss_009B3620");
extern float bss_009B3624 __asm__("bss_009B3624");
extern float bss_009B3628 __asm__("bss_009B3628");
extern float bss_009B362C __asm__("bss_009B362C");
extern float bss_009B3630 __asm__("bss_009B3630");
extern float bss_009B3634 __asm__("bss_009B3634");
extern float bss_009B3638 __asm__("bss_009B3638");
extern float bss_009B363C __asm__("bss_009B363C");
extern Bss_009B3718 bss_009B3718 __asm__("bss_009B3718");
extern Bss_009B3720 bss_009B3720 __asm__("bss_009B3720");
extern float bss_009B3788 __asm__("bss_009B3788");
extern Bss_009B3790 bss_009B3790 __asm__("bss_009B3790");
extern uint32_t bss_009B37A0 __asm__("bss_009B37A0");
extern float bss_009B37A4 __asm__("bss_009B37A4");
extern uint8_t bss_009B3828 __asm__("bss_009B3828");
extern Bss_009B3829 bss_009B3829 __asm__("bss_009B3829");
extern Bss_009B38E8 bss_009B38E8 __asm__("bss_009B38E8");
extern Bss_009B3900 bss_009B3900 __asm__("bss_009B3900");
extern Bss_009B3A08 bss_009B3A08 __asm__("bss_009B3A08");
extern uint32_t bss_009B3A18 __asm__("bss_009B3A18");
extern Bss_009B3A6C bss_009B3A6C __asm__("bss_009B3A6C");

// The same objects as bytes, for NFS_AT: an address of the object and
// nothing said of its type, as the address was before it had a name.
// A file names an object one way or the other, never both: two
// declarations of one symbol are two objects to GCC.
using VehicleRenderConnectionTableData = NfsCodePtr[8];
static_assert(sizeof(VehicleRenderConnectionTableData) == 0x20);

using RoadLaneTypeMasksData = uint32_t[8];
static_assert(sizeof(RoadLaneTypeMasksData) == 0x20);

extern NFS_COPY_READONLY VehicleRenderConnectionTableData vehicleRenderConnectionTable __asm__("vehicleRenderConnectionTable");
extern NFS_COPY_READONLY RoadLaneTypeMasksData roadLaneTypeMasks __asm__("roadLaneTypeMasks");

namespace raw {
extern unsigned char roadLaneProfileScale[] __asm__("roadLaneProfileScale");
extern unsigned char rainDropHeightBias[] __asm__("rainDropHeightBias");
extern unsigned char debugVehicleSelection[] __asm__("debugVehicleSelection");
extern unsigned char streamedTrackRecordRing[] __asm__("streamedTrackRecordRing");
extern unsigned char packedRoadSegmentLengthScale[] __asm__("packedRoadSegmentLengthScale");
extern unsigned char bss_009B0A10[] __asm__("bss_009B0A10");
extern unsigned char bss_009B0A48[] __asm__("bss_009B0A48");
extern unsigned char bss_009B391C[] __asm__("bss_009B391C");
extern unsigned char rdata_0089097C[] __asm__("rdata_0089097C");
extern unsigned char rdata_00894678[] __asm__("rdata_00894678");
extern unsigned char rdata_00894770[] __asm__("rdata_00894770");
extern unsigned char rdata_0089494C[] __asm__("rdata_0089494C");
extern unsigned char rdata_00894AC4[] __asm__("rdata_00894AC4");
extern unsigned char rdata_00894B54[] __asm__("rdata_00894B54");
extern unsigned char rdata_008A869C[] __asm__("rdata_008A869C");
extern unsigned char rdata_008A87A4[] __asm__("rdata_008A87A4");
extern unsigned char rdata_008A8A98[] __asm__("rdata_008A8A98");
extern unsigned char rdata_008A8CDC[] __asm__("rdata_008A8CDC");
extern unsigned char rdata_008A8CF4[] __asm__("rdata_008A8CF4");
extern unsigned char rdata_008A8D0C[] __asm__("rdata_008A8D0C");
extern unsigned char rdata_008A8E48[] __asm__("rdata_008A8E48");
extern unsigned char rdata_008A8E58[] __asm__("rdata_008A8E58");
extern unsigned char rdata_008A8E8C[] __asm__("rdata_008A8E8C");
extern unsigned char rdata_008A8EAC[] __asm__("rdata_008A8EAC");
extern unsigned char rdata_008A8EB8[] __asm__("rdata_008A8EB8");
extern unsigned char rdata_008A8EC8[] __asm__("rdata_008A8EC8");
extern unsigned char rdata_008A916C[] __asm__("rdata_008A916C");
extern unsigned char rdata_008A917C[] __asm__("rdata_008A917C");
extern unsigned char rdata_008A9190[] __asm__("rdata_008A9190");
extern unsigned char rdata_008A91A4[] __asm__("rdata_008A91A4");
extern unsigned char rdata_008A91C4[] __asm__("rdata_008A91C4");
extern unsigned char rdata_008A91D8[] __asm__("rdata_008A91D8");
extern unsigned char rdata_008A9288[] __asm__("rdata_008A9288");
extern unsigned char rdata_008AB248[] __asm__("rdata_008AB248");
extern unsigned char rdata_008AB698[] __asm__("rdata_008AB698");
extern unsigned char rdata_008ADF84[] __asm__("rdata_008ADF84");
extern unsigned char rdata_008ADF88[] __asm__("rdata_008ADF88");
extern unsigned char rdata_008ADF8C[] __asm__("rdata_008ADF8C");
extern unsigned char rdata_008AE8F4[] __asm__("rdata_008AE8F4");
extern unsigned char rdata_008AFB78[] __asm__("rdata_008AFB78");
extern unsigned char rdata_008AFEE8[] __asm__("rdata_008AFEE8");
extern unsigned char rdata_008B01C4[] __asm__("rdata_008B01C4");
extern unsigned char rdata_008B02F4[] __asm__("rdata_008B02F4");
extern unsigned char rdata_008B02FB[] __asm__("rdata_008B02FB");
extern unsigned char rdata_008B058C[] __asm__("rdata_008B058C");
extern unsigned char rdata_008B05EC[] __asm__("rdata_008B05EC");
extern unsigned char rdata_008B0620[] __asm__("rdata_008B0620");
extern unsigned char rdata_008B0634[] __asm__("rdata_008B0634");
extern unsigned char rdata_008B06DC[] __asm__("rdata_008B06DC");
extern unsigned char rdata_008B265C[] __asm__("rdata_008B265C");
extern unsigned char rdata_008B2774[] __asm__("rdata_008B2774");
extern unsigned char rdata_008B277C[] __asm__("rdata_008B277C");
extern unsigned char rdata_008B2780[] __asm__("rdata_008B2780");
extern unsigned char rdata_008B27A8[] __asm__("rdata_008B27A8");
extern unsigned char rdata_008B27B8[] __asm__("rdata_008B27B8");
extern unsigned char rdata_008B27BC[] __asm__("rdata_008B27BC");
extern unsigned char rdata_008B27C0[] __asm__("rdata_008B27C0");
extern unsigned char rdata_008B27CC[] __asm__("rdata_008B27CC");
extern unsigned char rdata_008B27D0[] __asm__("rdata_008B27D0");
extern unsigned char rdata_008B27E0[] __asm__("rdata_008B27E0");
extern unsigned char rdata_008B27E4[] __asm__("rdata_008B27E4");
extern unsigned char rdata_008B27F0[] __asm__("rdata_008B27F0");
extern unsigned char rdata_008B2800[] __asm__("rdata_008B2800");
extern unsigned char rdata_008B2810[] __asm__("rdata_008B2810");
extern unsigned char rdata_008B2820[] __asm__("rdata_008B2820");
extern unsigned char rdata_008B2834[] __asm__("rdata_008B2834");
extern unsigned char rdata_008B2840[] __asm__("rdata_008B2840");
extern unsigned char rdata_008B284C[] __asm__("rdata_008B284C");
extern unsigned char rdata_008B2940[] __asm__("rdata_008B2940");
extern unsigned char rdata_008B2950[] __asm__("rdata_008B2950");
extern unsigned char rdata_008B2960[] __asm__("rdata_008B2960");
extern unsigned char rdata_008B296C[] __asm__("rdata_008B296C");
extern unsigned char rdata_008B297C[] __asm__("rdata_008B297C");
extern unsigned char rdata_008B2984[] __asm__("rdata_008B2984");
extern unsigned char rdata_008B2994[] __asm__("rdata_008B2994");
extern unsigned char rdata_008B299C[] __asm__("rdata_008B299C");
extern unsigned char rdata_008B29A4[] __asm__("rdata_008B29A4");
extern unsigned char rdata_008B29B8[] __asm__("rdata_008B29B8");
extern unsigned char rdata_008B29C8[] __asm__("rdata_008B29C8");
extern unsigned char rdata_008B29D4[] __asm__("rdata_008B29D4");
extern unsigned char rdata_008B29DC[] __asm__("rdata_008B29DC");
extern unsigned char rdata_008B29EC[] __asm__("rdata_008B29EC");
extern unsigned char rdata_008B29FC[] __asm__("rdata_008B29FC");
extern unsigned char rdata_008B2A04[] __asm__("rdata_008B2A04");
extern unsigned char rdata_008B2A18[] __asm__("rdata_008B2A18");
extern unsigned char rdata_008B2A28[] __asm__("rdata_008B2A28");
extern unsigned char rdata_008B2A38[] __asm__("rdata_008B2A38");
extern unsigned char rdata_008B2A40[] __asm__("rdata_008B2A40");
extern unsigned char rdata_008B2A44[] __asm__("rdata_008B2A44");
extern unsigned char rdata_008B2A5C[] __asm__("rdata_008B2A5C");
extern unsigned char rdata_008B2A68[] __asm__("rdata_008B2A68");
extern unsigned char rdata_008B2A74[] __asm__("rdata_008B2A74");
extern unsigned char rdata_008B2A8C[] __asm__("rdata_008B2A8C");
extern unsigned char rdata_008B2A9C[] __asm__("rdata_008B2A9C");
extern unsigned char rdata_008B2AA0[] __asm__("rdata_008B2AA0");
extern unsigned char rdata_008B2AAC[] __asm__("rdata_008B2AAC");
extern unsigned char rdata_008B2AB4[] __asm__("rdata_008B2AB4");
extern unsigned char rdata_008B2AD8[] __asm__("rdata_008B2AD8");
extern unsigned char rdata_008B2B00[] __asm__("rdata_008B2B00");
extern unsigned char rdata_008B2B38[] __asm__("rdata_008B2B38");
extern unsigned char rdata_008B2B58[] __asm__("rdata_008B2B58");
extern unsigned char rdata_008B2B98[] __asm__("rdata_008B2B98");
extern unsigned char rdata_008B2BD4[] __asm__("rdata_008B2BD4");
extern unsigned char rdata_008B2BD8[] __asm__("rdata_008B2BD8");
extern unsigned char rdata_008B2E8C[] __asm__("rdata_008B2E8C");
extern unsigned char rdata_008B2EA0[] __asm__("rdata_008B2EA0");
extern unsigned char rdata_008B2EBC[] __asm__("rdata_008B2EBC");
extern unsigned char rdata_008B2ED0[] __asm__("rdata_008B2ED0");
extern unsigned char rdata_008B2EE4[] __asm__("rdata_008B2EE4");
extern unsigned char rdata_008B2F28[] __asm__("rdata_008B2F28");
extern unsigned char rdata_008B2F38[] __asm__("rdata_008B2F38");
extern unsigned char rdata_008B2F60[] __asm__("rdata_008B2F60");
extern unsigned char rdata_008B2F6B[] __asm__("rdata_008B2F6B");
extern unsigned char rdata_008B2F84[] __asm__("rdata_008B2F84");
extern unsigned char rdata_008B2FB3[] __asm__("rdata_008B2FB3");
extern unsigned char rdata_008B2FE8[] __asm__("rdata_008B2FE8");
extern unsigned char rdata_008B2FEC[] __asm__("rdata_008B2FEC");
extern unsigned char rdata_008B2FFF[] __asm__("rdata_008B2FFF");
extern unsigned char rdata_008B4274[] __asm__("rdata_008B4274");
extern unsigned char rdata_008B4294[] __asm__("rdata_008B4294");
extern unsigned char rdata_008B42B4[] __asm__("rdata_008B42B4");
extern unsigned char rdata_008B42D4[] __asm__("rdata_008B42D4");
extern unsigned char rdata_008B42F4[] __asm__("rdata_008B42F4");
extern unsigned char rdata_008B430C[] __asm__("rdata_008B430C");
extern unsigned char rdata_008B4324[] __asm__("rdata_008B4324");
extern unsigned char rdata_008B4344[] __asm__("rdata_008B4344");
extern unsigned char rdata_008B4364[] __asm__("rdata_008B4364");
extern unsigned char rdata_008B4380[] __asm__("rdata_008B4380");
extern unsigned char rdata_008B439C[] __asm__("rdata_008B439C");
extern unsigned char rdata_008B43B8[] __asm__("rdata_008B43B8");
extern unsigned char rdata_008B43D8[] __asm__("rdata_008B43D8");
extern unsigned char rdata_008B43F8[] __asm__("rdata_008B43F8");
extern unsigned char rdata_008B4418[] __asm__("rdata_008B4418");
extern unsigned char rdata_008B4438[] __asm__("rdata_008B4438");
extern unsigned char rdata_008B444C[] __asm__("rdata_008B444C");
extern unsigned char rdata_008B4464[] __asm__("rdata_008B4464");
extern unsigned char rdata_008B4478[] __asm__("rdata_008B4478");
extern unsigned char rdata_008B4484[] __asm__("rdata_008B4484");
extern unsigned char rdata_008B44A0[] __asm__("rdata_008B44A0");
extern unsigned char rdata_008B44B4[] __asm__("rdata_008B44B4");
extern unsigned char rdata_008B44C8[] __asm__("rdata_008B44C8");
extern unsigned char rdata_008B44DC[] __asm__("rdata_008B44DC");
extern unsigned char rdata_008B44F0[] __asm__("rdata_008B44F0");
extern unsigned char rdata_008B4500[] __asm__("rdata_008B4500");
extern unsigned char rdata_008B4514[] __asm__("rdata_008B4514");
extern unsigned char rdata_008B4528[] __asm__("rdata_008B4528");
extern unsigned char rdata_008B453C[] __asm__("rdata_008B453C");
extern unsigned char rdata_008B4548[] __asm__("rdata_008B4548");
extern unsigned char rdata_008B455C[] __asm__("rdata_008B455C");
extern unsigned char rdata_008B4564[] __asm__("rdata_008B4564");
extern unsigned char rdata_008B456C[] __asm__("rdata_008B456C");
extern unsigned char rdata_008B4574[] __asm__("rdata_008B4574");
extern unsigned char rdata_008B457C[] __asm__("rdata_008B457C");
extern unsigned char rdata_008B4584[] __asm__("rdata_008B4584");
extern unsigned char rdata_008B458C[] __asm__("rdata_008B458C");
extern unsigned char rdata_008B4594[] __asm__("rdata_008B4594");
extern unsigned char rdata_008B459C[] __asm__("rdata_008B459C");
extern unsigned char rdata_008B46DC[] __asm__("rdata_008B46DC");
extern unsigned char rdata_008B46F4[] __asm__("rdata_008B46F4");
extern unsigned char rdata_008B4708[] __asm__("rdata_008B4708");
extern unsigned char rdata_008B4720[] __asm__("rdata_008B4720");
extern unsigned char rdata_008B4730[] __asm__("rdata_008B4730");
extern unsigned char rdata_008B4738[] __asm__("rdata_008B4738");
extern unsigned char rdata_008B4760[] __asm__("rdata_008B4760");
extern unsigned char rdata_008B47A0[] __asm__("rdata_008B47A0");
extern unsigned char rdata_008B483C[] __asm__("rdata_008B483C");
extern unsigned char rdata_008B48D8[] __asm__("rdata_008B48D8");
extern unsigned char rdata_008B4910[] __asm__("rdata_008B4910");
extern unsigned char rdata_008B4A68[] __asm__("rdata_008B4A68");
extern unsigned char rdata_008B4A78[] __asm__("rdata_008B4A78");
extern unsigned char rdata_008B4A8C[] __asm__("rdata_008B4A8C");
extern unsigned char rdata_008B4A98[] __asm__("rdata_008B4A98");
extern unsigned char rdata_008B4AA0[] __asm__("rdata_008B4AA0");
extern unsigned char rdata_008B4AC0[] __asm__("rdata_008B4AC0");
extern unsigned char rdata_008B4ADC[] __asm__("rdata_008B4ADC");
extern unsigned char rdata_008B4AFC[] __asm__("rdata_008B4AFC");
extern unsigned char rdata_008B4B30[] __asm__("rdata_008B4B30");
extern unsigned char rdata_008B4B64[] __asm__("rdata_008B4B64");
extern unsigned char rdata_008B4BB0[] __asm__("rdata_008B4BB0");
extern unsigned char rdata_008B4BB4[] __asm__("rdata_008B4BB4");
extern unsigned char rdata_008B4BC8[] __asm__("rdata_008B4BC8");
extern unsigned char rdata_008B4BCC[] __asm__("rdata_008B4BCC");
extern unsigned char rdata_008B4BD0[] __asm__("rdata_008B4BD0");
extern unsigned char rdata_008B4BD4[] __asm__("rdata_008B4BD4");
extern unsigned char rdata_008B4BD8[] __asm__("rdata_008B4BD8");
extern unsigned char rdata_008B4BDC[] __asm__("rdata_008B4BDC");
extern unsigned char rdata_008B4C1C[] __asm__("rdata_008B4C1C");
extern unsigned char rdata_008B4C38[] __asm__("rdata_008B4C38");
extern unsigned char rdata_008B4C44[] __asm__("rdata_008B4C44");
extern unsigned char rdata_008B4C60[] __asm__("rdata_008B4C60");
extern unsigned char rdata_008B4CA4[] __asm__("rdata_008B4CA4");
extern unsigned char rdata_008B4CAC[] __asm__("rdata_008B4CAC");
extern unsigned char rdata_008B4CB4[] __asm__("rdata_008B4CB4");
extern unsigned char rdata_008B4CC4[] __asm__("rdata_008B4CC4");
extern unsigned char rdata_008B4CCC[] __asm__("rdata_008B4CCC");
extern unsigned char rdata_008B4CD4[] __asm__("rdata_008B4CD4");
extern unsigned char rdata_008B4CDC[] __asm__("rdata_008B4CDC");
extern unsigned char rdata_008B4CE4[] __asm__("rdata_008B4CE4");
extern unsigned char rdata_008B4CEC[] __asm__("rdata_008B4CEC");
extern unsigned char rdata_008B4CFC[] __asm__("rdata_008B4CFC");
extern unsigned char rdata_008B4D10[] __asm__("rdata_008B4D10");
extern unsigned char rdata_008B4D24[] __asm__("rdata_008B4D24");
extern unsigned char rdata_008B4D34[] __asm__("rdata_008B4D34");
extern unsigned char rdata_008B4D44[] __asm__("rdata_008B4D44");
extern unsigned char rdata_008B4D54[] __asm__("rdata_008B4D54");
extern unsigned char rdata_008B4D64[] __asm__("rdata_008B4D64");
extern unsigned char rdata_008B4D74[] __asm__("rdata_008B4D74");
extern unsigned char rdata_008B4D84[] __asm__("rdata_008B4D84");
extern unsigned char rdata_008B4D9C[] __asm__("rdata_008B4D9C");
extern unsigned char rdata_008B4DA8[] __asm__("rdata_008B4DA8");
extern unsigned char rdata_008B4DB4[] __asm__("rdata_008B4DB4");
extern unsigned char rdata_008B4DC0[] __asm__("rdata_008B4DC0");
extern unsigned char rdata_008B4DC8[] __asm__("rdata_008B4DC8");
extern unsigned char rdata_008B4DD4[] __asm__("rdata_008B4DD4");
extern unsigned char rdata_008B4DDC[] __asm__("rdata_008B4DDC");
extern unsigned char rdata_008B4DE4[] __asm__("rdata_008B4DE4");
extern unsigned char rdata_008B4DF0[] __asm__("rdata_008B4DF0");
extern unsigned char rdata_008B4DFC[] __asm__("rdata_008B4DFC");
extern unsigned char rdata_008B4E04[] __asm__("rdata_008B4E04");
extern unsigned char rdata_008B4E14[] __asm__("rdata_008B4E14");
extern unsigned char rdata_008B4E24[] __asm__("rdata_008B4E24");
extern unsigned char rdata_008B4E38[] __asm__("rdata_008B4E38");
extern unsigned char rdata_008B4E48[] __asm__("rdata_008B4E48");
extern unsigned char rdata_008B4E54[] __asm__("rdata_008B4E54");
extern unsigned char rdata_008B4E60[] __asm__("rdata_008B4E60");
extern unsigned char rdata_008B4E70[] __asm__("rdata_008B4E70");
extern unsigned char rdata_008B4E7C[] __asm__("rdata_008B4E7C");
extern unsigned char rdata_008B4E8C[] __asm__("rdata_008B4E8C");
extern unsigned char rdata_008B4E98[] __asm__("rdata_008B4E98");
extern unsigned char rdata_008B4EA4[] __asm__("rdata_008B4EA4");
extern unsigned char rdata_008B4EAC[] __asm__("rdata_008B4EAC");
extern unsigned char rdata_008B4EBC[] __asm__("rdata_008B4EBC");
extern unsigned char rdata_008B4EC8[] __asm__("rdata_008B4EC8");
extern unsigned char rdata_008B4ED4[] __asm__("rdata_008B4ED4");
extern unsigned char rdata_008B4EE0[] __asm__("rdata_008B4EE0");
extern unsigned char rdata_008B4EE4[] __asm__("rdata_008B4EE4");
extern unsigned char rdata_008B4EEC[] __asm__("rdata_008B4EEC");
extern unsigned char rdata_008B4F04[] __asm__("rdata_008B4F04");
extern unsigned char rdata_008B4F1C[] __asm__("rdata_008B4F1C");
extern unsigned char rdata_008B4F34[] __asm__("rdata_008B4F34");
extern unsigned char rdata_008B4F48[] __asm__("rdata_008B4F48");
extern unsigned char rdata_008B4F5C[] __asm__("rdata_008B4F5C");
extern unsigned char rdata_008B4F6C[] __asm__("rdata_008B4F6C");
extern unsigned char rdata_008B4F84[] __asm__("rdata_008B4F84");
extern unsigned char rdata_008B4F9C[] __asm__("rdata_008B4F9C");
extern unsigned char rdata_008B4FAC[] __asm__("rdata_008B4FAC");
extern unsigned char rdata_008B4FBC[] __asm__("rdata_008B4FBC");
extern unsigned char rdata_008B4FD0[] __asm__("rdata_008B4FD0");
extern unsigned char rdata_008B4FE4[] __asm__("rdata_008B4FE4");
extern unsigned char rdata_008B4FF0[] __asm__("rdata_008B4FF0");
extern unsigned char rdata_008B4FFC[] __asm__("rdata_008B4FFC");
extern unsigned char rdata_008B5008[] __asm__("rdata_008B5008");
extern unsigned char rdata_008B5014[] __asm__("rdata_008B5014");
extern unsigned char rdata_008B502C[] __asm__("rdata_008B502C");
extern unsigned char rdata_008B503C[] __asm__("rdata_008B503C");
extern unsigned char rdata_008B5048[] __asm__("rdata_008B5048");
extern unsigned char rdata_008B5054[] __asm__("rdata_008B5054");
extern unsigned char rdata_008B505C[] __asm__("rdata_008B505C");
extern unsigned char rdata_008B5090[] __asm__("rdata_008B5090");
extern unsigned char rdata_008B50BC[] __asm__("rdata_008B50BC");
extern unsigned char rdata_008B50C0[] __asm__("rdata_008B50C0");
extern unsigned char rdata_008B50E8[] __asm__("rdata_008B50E8");
extern unsigned char rdata_008B51DC[] __asm__("rdata_008B51DC");
extern unsigned char rdata_008B51F0[] __asm__("rdata_008B51F0");
extern unsigned char rdata_008B5208[] __asm__("rdata_008B5208");
extern unsigned char rdata_008B5220[] __asm__("rdata_008B5220");
extern unsigned char rdata_008B52D0[] __asm__("rdata_008B52D0");
extern unsigned char rdata_008B52DC[] __asm__("rdata_008B52DC");
extern unsigned char rdata_008B52E8[] __asm__("rdata_008B52E8");
extern unsigned char rdata_008B52FC[] __asm__("rdata_008B52FC");
extern unsigned char rdata_008B5310[] __asm__("rdata_008B5310");
extern unsigned char rdata_008B5324[] __asm__("rdata_008B5324");
extern unsigned char rdata_008B5338[] __asm__("rdata_008B5338");
extern unsigned char rdata_008B5344[] __asm__("rdata_008B5344");
extern unsigned char rdata_008B5364[] __asm__("rdata_008B5364");
extern unsigned char rdata_008B536C[] __asm__("rdata_008B536C");
extern unsigned char rdata_008B5874[] __asm__("rdata_008B5874");
extern unsigned char rdata_008B587C[] __asm__("rdata_008B587C");
extern unsigned char rdata_008B5884[] __asm__("rdata_008B5884");
extern unsigned char rdata_008B588C[] __asm__("rdata_008B588C");
extern unsigned char rdata_008B5898[] __asm__("rdata_008B5898");
extern unsigned char rdata_008B58A4[] __asm__("rdata_008B58A4");
extern unsigned char rdata_008B5A10[] __asm__("rdata_008B5A10");
extern unsigned char rdata_008B5A4C[] __asm__("rdata_008B5A4C");
extern unsigned char rdata_008B5A78[] __asm__("rdata_008B5A78");
extern unsigned char rdata_008B5A98[] __asm__("rdata_008B5A98");
extern unsigned char rdata_008B5A9C[] __asm__("rdata_008B5A9C");
extern unsigned char rdata_008B5AA0[] __asm__("rdata_008B5AA0");
extern unsigned char rdata_008B5B34[] __asm__("rdata_008B5B34");
extern unsigned char rdata_008B5B60[] __asm__("rdata_008B5B60");
extern unsigned char rdata_008B5BB8[] __asm__("rdata_008B5BB8");
extern unsigned char rdata_008B5BDC[] __asm__("rdata_008B5BDC");
extern unsigned char rdata_008B5BE4[] __asm__("rdata_008B5BE4");
extern unsigned char rdata_008B5BEC[] __asm__("rdata_008B5BEC");
extern unsigned char rdata_008B5C18[] __asm__("rdata_008B5C18");
extern unsigned char rdata_008B5C28[] __asm__("rdata_008B5C28");
extern unsigned char rdata_008B5C3C[] __asm__("rdata_008B5C3C");
extern unsigned char rdata_008B5C50[] __asm__("rdata_008B5C50");
extern unsigned char rdata_008B5C90[] __asm__("rdata_008B5C90");
extern unsigned char rdata_008B5C94[] __asm__("rdata_008B5C94");
extern unsigned char rdata_008B5C9C[] __asm__("rdata_008B5C9C");
extern unsigned char rdata_008B5D50[] __asm__("rdata_008B5D50");
extern unsigned char rdata_008B5DA4[] __asm__("rdata_008B5DA4");
extern unsigned char data_008EB344[] __asm__("data_008EB344");
extern unsigned char data_008EEADC[] __asm__("data_008EEADC");
extern unsigned char data_008EEAF4[] __asm__("data_008EEAF4");
extern unsigned char data_008EEB00[] __asm__("data_008EEB00");
extern unsigned char data_008F2928[] __asm__("data_008F2928");
extern unsigned char data_008F8690[] __asm__("data_008F8690");
extern unsigned char data_008F9334[] __asm__("data_008F9334");
extern unsigned char data_00901B28[] __asm__("data_00901B28");
extern unsigned char data_009020A8[] __asm__("data_009020A8");
extern unsigned char data_009020D0[] __asm__("data_009020D0");
extern unsigned char data_009020DC[] __asm__("data_009020DC");
extern unsigned char data_009020E4[] __asm__("data_009020E4");
extern unsigned char data_00902140[] __asm__("data_00902140");
extern unsigned char data_00902148[] __asm__("data_00902148");
extern unsigned char data_0090214C[] __asm__("data_0090214C");
extern unsigned char data_00902160[] __asm__("data_00902160");
extern unsigned char data_00903164[] __asm__("data_00903164");
extern unsigned char data_00903190[] __asm__("data_00903190");
extern unsigned char data_00903194[] __asm__("data_00903194");
extern unsigned char data_00903198[] __asm__("data_00903198");
extern unsigned char data_0090319C[] __asm__("data_0090319C");
extern unsigned char data_009031A0[] __asm__("data_009031A0");
extern unsigned char data_009031A4[] __asm__("data_009031A4");
extern unsigned char data_009031A8[] __asm__("data_009031A8");
extern unsigned char data_009031AC[] __asm__("data_009031AC");
extern unsigned char data_009031DC[] __asm__("data_009031DC");
extern unsigned char data_009031E0[] __asm__("data_009031E0");
extern unsigned char data_009031F0[] __asm__("data_009031F0");
extern unsigned char data_009031F4[] __asm__("data_009031F4");
extern unsigned char data_00903284[] __asm__("data_00903284");
extern unsigned char data_00903288[] __asm__("data_00903288");
extern unsigned char data_0090328C[] __asm__("data_0090328C");
extern unsigned char data_00903290[] __asm__("data_00903290");
extern unsigned char data_0090330C[] __asm__("data_0090330C");
extern unsigned char data_00903310[] __asm__("data_00903310");
extern unsigned char data_00903314[] __asm__("data_00903314");
extern unsigned char data_00903318[] __asm__("data_00903318");
extern unsigned char data_0090331C[] __asm__("data_0090331C");
extern unsigned char data_00903384[] __asm__("data_00903384");
extern unsigned char data_00903388[] __asm__("data_00903388");
extern unsigned char data_009033F0[] __asm__("data_009033F0");
extern unsigned char data_009034E4[] __asm__("data_009034E4");
extern unsigned char data_009034FC[] __asm__("data_009034FC");
extern unsigned char data_00903500[] __asm__("data_00903500");
extern unsigned char data_00903504[] __asm__("data_00903504");
extern unsigned char data_00903508[] __asm__("data_00903508");
extern unsigned char data_0090350C[] __asm__("data_0090350C");
extern unsigned char data_00903510[] __asm__("data_00903510");
extern unsigned char data_00903514[] __asm__("data_00903514");
extern unsigned char data_00903518[] __asm__("data_00903518");
extern unsigned char data_00903524[] __asm__("data_00903524");
extern unsigned char data_00903528[] __asm__("data_00903528");
extern unsigned char data_0090352C[] __asm__("data_0090352C");
extern unsigned char data_00903530[] __asm__("data_00903530");
extern unsigned char data_00903540[] __asm__("data_00903540");
extern unsigned char data_0090354C[] __asm__("data_0090354C");
extern unsigned char data_00903660[] __asm__("data_00903660");
extern unsigned char data_00903694[] __asm__("data_00903694");
extern unsigned char data_00904A04[] __asm__("data_00904A04");
extern unsigned char data_00904A14[] __asm__("data_00904A14");
extern unsigned char data_00904A20[] __asm__("data_00904A20");
extern unsigned char data_00904A24[] __asm__("data_00904A24");
extern unsigned char data_00904A28[] __asm__("data_00904A28");
extern unsigned char data_00904A2C[] __asm__("data_00904A2C");
extern unsigned char data_00904A60[] __asm__("data_00904A60");
extern unsigned char data_00904A64[] __asm__("data_00904A64");
extern unsigned char data_00904A6C[] __asm__("data_00904A6C");
extern unsigned char data_00904A80[] __asm__("data_00904A80");
extern unsigned char data_00904A90[] __asm__("data_00904A90");
extern unsigned char data_00904A94[] __asm__("data_00904A94");
extern unsigned char data_00904A98[] __asm__("data_00904A98");
extern unsigned char data_00904AC4[] __asm__("data_00904AC4");
extern unsigned char data_00904AC8[] __asm__("data_00904AC8");
extern unsigned char data_00904ACC[] __asm__("data_00904ACC");
extern unsigned char data_00904AD0[] __asm__("data_00904AD0");
extern unsigned char data_00904AD4[] __asm__("data_00904AD4");
extern unsigned char data_00904AD8[] __asm__("data_00904AD8");
extern unsigned char data_00904AE0[] __asm__("data_00904AE0");
extern unsigned char data_00904AE8[] __asm__("data_00904AE8");
extern unsigned char data_00904AEC[] __asm__("data_00904AEC");
extern unsigned char data_00904B2C[] __asm__("data_00904B2C");
extern unsigned char data_00904B30[] __asm__("data_00904B30");
extern unsigned char data_00904B34[] __asm__("data_00904B34");
extern unsigned char data_00904B38[] __asm__("data_00904B38");
extern unsigned char data_00905D48[] __asm__("data_00905D48");
extern unsigned char data_0090DE48[] __asm__("data_0090DE48");
extern unsigned char data_0090DE49[] __asm__("data_0090DE49");
extern unsigned char bss_0090E674[] __asm__("bss_0090E674");
extern unsigned char bss_00913BE4[] __asm__("bss_00913BE4");
extern unsigned char bss_00915F78[] __asm__("bss_00915F78");
extern unsigned char bss_00915F79[] __asm__("bss_00915F79");
extern unsigned char bss_00916008[] __asm__("bss_00916008");
extern unsigned char bss_00925954[] __asm__("bss_00925954");
extern unsigned char bss_00925958[] __asm__("bss_00925958");
extern unsigned char bss_00926150[] __asm__("bss_00926150");
extern unsigned char bss_00926154[] __asm__("bss_00926154");
extern unsigned char bss_00926158[] __asm__("bss_00926158");
extern unsigned char bss_00988E74[] __asm__("bss_00988E74");
extern unsigned char bss_00993F60[] __asm__("bss_00993F60");
extern unsigned char bss_009942D8[] __asm__("bss_009942D8");
extern unsigned char bss_0099434C[] __asm__("bss_0099434C");
extern unsigned char bss_00994354[] __asm__("bss_00994354");
extern unsigned char bss_0099435C[] __asm__("bss_0099435C");
extern unsigned char bss_00994360[] __asm__("bss_00994360");
extern unsigned char bss_009A2DC8[] __asm__("bss_009A2DC8");
extern unsigned char bss_009A2DCC[] __asm__("bss_009A2DCC");
extern unsigned char bss_009A2DD8[] __asm__("bss_009A2DD8");
extern unsigned char bss_009A2F40[] __asm__("bss_009A2F40");
extern unsigned char bss_009A39F8[] __asm__("bss_009A39F8");
extern unsigned char bss_009A39FC[] __asm__("bss_009A39FC");
extern unsigned char bss_009A3A00[] __asm__("bss_009A3A00");
extern unsigned char bss_009A3A04[] __asm__("bss_009A3A04");
extern unsigned char bss_009A3A08[] __asm__("bss_009A3A08");
extern unsigned char bss_009A3A0C[] __asm__("bss_009A3A0C");
extern unsigned char bss_009A3A14[] __asm__("bss_009A3A14");
extern unsigned char bss_009A3A18[] __asm__("bss_009A3A18");
extern unsigned char bss_009A3A2C[] __asm__("bss_009A3A2C");
extern unsigned char bss_009A3A38[] __asm__("bss_009A3A38");
extern unsigned char bss_009A3A3C[] __asm__("bss_009A3A3C");
extern unsigned char bss_009A3A40[] __asm__("bss_009A3A40");
extern unsigned char bss_009A3A44[] __asm__("bss_009A3A44");
extern unsigned char bss_009A3A4C[] __asm__("bss_009A3A4C");
extern unsigned char bss_009A3A50[] __asm__("bss_009A3A50");
extern unsigned char bss_009A3A54[] __asm__("bss_009A3A54");
extern unsigned char bss_009A3A58[] __asm__("bss_009A3A58");
extern unsigned char bss_009A3A5C[] __asm__("bss_009A3A5C");
extern unsigned char bss_009A3A60[] __asm__("bss_009A3A60");
extern unsigned char bss_009A3A68[] __asm__("bss_009A3A68");
extern unsigned char bss_009A3A6C[] __asm__("bss_009A3A6C");
extern unsigned char bss_009A3A78[] __asm__("bss_009A3A78");
extern unsigned char bss_009A3A80[] __asm__("bss_009A3A80");
extern unsigned char bss_009A3A84[] __asm__("bss_009A3A84");
extern unsigned char bss_009A3AB8[] __asm__("bss_009A3AB8");
extern unsigned char bss_009A3AC4[] __asm__("bss_009A3AC4");
extern unsigned char bss_009A3AC8[] __asm__("bss_009A3AC8");
extern unsigned char bss_009A3ACC[] __asm__("bss_009A3ACC");
extern unsigned char bss_009A3B30[] __asm__("bss_009A3B30");
extern unsigned char bss_009AA478[] __asm__("bss_009AA478");
extern unsigned char bss_009AA480[] __asm__("bss_009AA480");
extern unsigned char bss_009AA48C[] __asm__("bss_009AA48C");
extern unsigned char bss_009AA4AC[] __asm__("bss_009AA4AC");
extern unsigned char bss_009AA4C4[] __asm__("bss_009AA4C4");
extern unsigned char bss_009AA4D0[] __asm__("bss_009AA4D0");
extern unsigned char bss_009AA4D8[] __asm__("bss_009AA4D8");
extern unsigned char bss_009AB24C[] __asm__("bss_009AB24C");
extern unsigned char bss_009AB254[] __asm__("bss_009AB254");
extern unsigned char bss_009AB678[] __asm__("bss_009AB678");
extern unsigned char bss_009AE354[] __asm__("bss_009AE354");
extern unsigned char bss_009AE358[] __asm__("bss_009AE358");
extern unsigned char bss_009AE35C[] __asm__("bss_009AE35C");
extern unsigned char bss_009AE4A0[] __asm__("bss_009AE4A0");
extern unsigned char bss_009AF27C[] __asm__("bss_009AF27C");
extern unsigned char bss_009AF280[] __asm__("bss_009AF280");
extern unsigned char bss_009AF284[] __asm__("bss_009AF284");
extern unsigned char bss_009AF288[] __asm__("bss_009AF288");
extern unsigned char bss_009B0788[] __asm__("bss_009B0788");
extern unsigned char bss_009B078C[] __asm__("bss_009B078C");
extern unsigned char bss_009B085C[] __asm__("bss_009B085C");
extern unsigned char bss_009B08A4[] __asm__("bss_009B08A4");
extern unsigned char bss_009B08FC[] __asm__("bss_009B08FC");
extern unsigned char bss_009B08FD[] __asm__("bss_009B08FD");
extern unsigned char bss_009B0900[] __asm__("bss_009B0900");
extern unsigned char bss_009B0908[] __asm__("bss_009B0908");
extern unsigned char bss_009B090C[] __asm__("bss_009B090C");
extern unsigned char bss_009B0920[] __asm__("bss_009B0920");
extern unsigned char bss_009B092C[] __asm__("bss_009B092C");
extern unsigned char bss_009B0930[] __asm__("bss_009B0930");
extern unsigned char bss_009B0934[] __asm__("bss_009B0934");
extern unsigned char bss_009B0940[] __asm__("bss_009B0940");
extern unsigned char bss_009B096C[] __asm__("bss_009B096C");
extern unsigned char bss_009B0974[] __asm__("bss_009B0974");
extern unsigned char bss_009B0994[] __asm__("bss_009B0994");
extern unsigned char bss_009B099C[] __asm__("bss_009B099C");
extern unsigned char bss_009B09B4[] __asm__("bss_009B09B4");
extern unsigned char bss_009B09B8[] __asm__("bss_009B09B8");
extern unsigned char bss_009B09C0[] __asm__("bss_009B09C0");
extern unsigned char bss_009B09CC[] __asm__("bss_009B09CC");
extern unsigned char bss_009B09D0[] __asm__("bss_009B09D0");
extern unsigned char bss_009B09E4[] __asm__("bss_009B09E4");
extern unsigned char bss_009B09E8[] __asm__("bss_009B09E8");
extern unsigned char bss_009B0A18[] __asm__("bss_009B0A18");
extern unsigned char bss_009B0A1C[] __asm__("bss_009B0A1C");
extern unsigned char bss_009B0A30[] __asm__("bss_009B0A30");
extern unsigned char bss_009B0A34[] __asm__("bss_009B0A34");
extern unsigned char bss_009B0A3C[] __asm__("bss_009B0A3C");
extern unsigned char bss_009B0A40[] __asm__("bss_009B0A40");
extern unsigned char bss_009B0A4C[] __asm__("bss_009B0A4C");
extern unsigned char bss_009B0A50[] __asm__("bss_009B0A50");
extern unsigned char bss_009B0A58[] __asm__("bss_009B0A58");
extern unsigned char bss_009B0A70[] __asm__("bss_009B0A70");
extern unsigned char bss_009B0AA0[] __asm__("bss_009B0AA0");
extern unsigned char bss_009B0AA4[] __asm__("bss_009B0AA4");
extern unsigned char bss_009B0AA8[] __asm__("bss_009B0AA8");
extern unsigned char bss_009B0BC8[] __asm__("bss_009B0BC8");
extern unsigned char bss_009B0BD0[] __asm__("bss_009B0BD0");
extern unsigned char bss_009B0BF0[] __asm__("bss_009B0BF0");
extern unsigned char bss_009B0BF4[] __asm__("bss_009B0BF4");
extern unsigned char bss_009B0BF8[] __asm__("bss_009B0BF8");
extern unsigned char bss_009B0BFC[] __asm__("bss_009B0BFC");
extern unsigned char bss_009B0C00[] __asm__("bss_009B0C00");
extern unsigned char bss_009B0C04[] __asm__("bss_009B0C04");
extern unsigned char bss_009B0C08[] __asm__("bss_009B0C08");
extern unsigned char bss_009B0C0C[] __asm__("bss_009B0C0C");
extern unsigned char bss_009B0C10[] __asm__("bss_009B0C10");
extern unsigned char bss_009B0C14[] __asm__("bss_009B0C14");
extern unsigned char bss_009B0C18[] __asm__("bss_009B0C18");
extern unsigned char bss_009B0C1C[] __asm__("bss_009B0C1C");
extern unsigned char bss_009B0C20[] __asm__("bss_009B0C20");
extern unsigned char bss_009B0C24[] __asm__("bss_009B0C24");
extern unsigned char bss_009B0C28[] __asm__("bss_009B0C28");
extern unsigned char bss_009B0C2C[] __asm__("bss_009B0C2C");
extern unsigned char bss_009B0C3C[] __asm__("bss_009B0C3C");
extern unsigned char bss_009B27E0[] __asm__("bss_009B27E0");
extern unsigned char bss_009B27E4[] __asm__("bss_009B27E4");
extern unsigned char bss_009B2800[] __asm__("bss_009B2800");
extern unsigned char bss_009B2804[] __asm__("bss_009B2804");
extern unsigned char bss_009B2808[] __asm__("bss_009B2808");
extern unsigned char bss_009B280C[] __asm__("bss_009B280C");
extern unsigned char bss_009B2810[] __asm__("bss_009B2810");
extern unsigned char bss_009B2814[] __asm__("bss_009B2814");
extern unsigned char bss_009B2818[] __asm__("bss_009B2818");
extern unsigned char bss_009B281C[] __asm__("bss_009B281C");
extern unsigned char bss_009B2820[] __asm__("bss_009B2820");
extern unsigned char bss_009B2824[] __asm__("bss_009B2824");
extern unsigned char bss_009B2828[] __asm__("bss_009B2828");
extern unsigned char bss_009B282C[] __asm__("bss_009B282C");
extern unsigned char bss_009B2830[] __asm__("bss_009B2830");
extern unsigned char bss_009B2834[] __asm__("bss_009B2834");
extern unsigned char bss_009B2838[] __asm__("bss_009B2838");
extern unsigned char bss_009B283C[] __asm__("bss_009B283C");
extern unsigned char bss_009B2A10[] __asm__("bss_009B2A10");
extern unsigned char bss_009B2A90[] __asm__("bss_009B2A90");
extern unsigned char bss_009B2AF0[] __asm__("bss_009B2AF0");
extern unsigned char bss_009B2AF4[] __asm__("bss_009B2AF4");
extern unsigned char bss_009B2AF8[] __asm__("bss_009B2AF8");
extern unsigned char bss_009B2AFC[] __asm__("bss_009B2AFC");
extern unsigned char bss_009B2B00[] __asm__("bss_009B2B00");
extern unsigned char bss_009B2B04[] __asm__("bss_009B2B04");
extern unsigned char bss_009B2B08[] __asm__("bss_009B2B08");
extern unsigned char bss_009B2B0C[] __asm__("bss_009B2B0C");
extern unsigned char bss_009B2B10[] __asm__("bss_009B2B10");
extern unsigned char bss_009B2B14[] __asm__("bss_009B2B14");
extern unsigned char bss_009B2B18[] __asm__("bss_009B2B18");
extern unsigned char bss_009B2B1C[] __asm__("bss_009B2B1C");
extern unsigned char bss_009B2B20[] __asm__("bss_009B2B20");
extern unsigned char bss_009B2B24[] __asm__("bss_009B2B24");
extern unsigned char bss_009B2B28[] __asm__("bss_009B2B28");
extern unsigned char bss_009B2B2C[] __asm__("bss_009B2B2C");
extern unsigned char bss_009B3504[] __asm__("bss_009B3504");
extern unsigned char bss_009B3510[] __asm__("bss_009B3510");
extern unsigned char bss_009B3600[] __asm__("bss_009B3600");
extern unsigned char bss_009B3604[] __asm__("bss_009B3604");
extern unsigned char bss_009B3608[] __asm__("bss_009B3608");
extern unsigned char bss_009B360C[] __asm__("bss_009B360C");
extern unsigned char bss_009B3610[] __asm__("bss_009B3610");
extern unsigned char bss_009B3614[] __asm__("bss_009B3614");
extern unsigned char bss_009B3618[] __asm__("bss_009B3618");
extern unsigned char bss_009B361C[] __asm__("bss_009B361C");
extern unsigned char bss_009B3620[] __asm__("bss_009B3620");
extern unsigned char bss_009B3624[] __asm__("bss_009B3624");
extern unsigned char bss_009B3628[] __asm__("bss_009B3628");
extern unsigned char bss_009B362C[] __asm__("bss_009B362C");
extern unsigned char bss_009B3630[] __asm__("bss_009B3630");
extern unsigned char bss_009B3634[] __asm__("bss_009B3634");
extern unsigned char bss_009B3638[] __asm__("bss_009B3638");
extern unsigned char bss_009B363C[] __asm__("bss_009B363C");
extern unsigned char bss_009B3718[] __asm__("bss_009B3718");
extern unsigned char bss_009B3720[] __asm__("bss_009B3720");
extern unsigned char bss_009B3788[] __asm__("bss_009B3788");
extern unsigned char bss_009B3790[] __asm__("bss_009B3790");
extern unsigned char bss_009B37A0[] __asm__("bss_009B37A0");
extern unsigned char bss_009B37A4[] __asm__("bss_009B37A4");
extern unsigned char bss_009B3828[] __asm__("bss_009B3828");
extern unsigned char bss_009B3829[] __asm__("bss_009B3829");
extern unsigned char bss_009B38E8[] __asm__("bss_009B38E8");
extern unsigned char bss_009B3900[] __asm__("bss_009B3900");
extern unsigned char bss_009B3A08[] __asm__("bss_009B3A08");
extern unsigned char bss_009B3A18[] __asm__("bss_009B3A18");
extern unsigned char bss_009B3A6C[] __asm__("bss_009B3A6C");
extern unsigned char vehicleRenderConnectionTable[] __asm__("vehicleRenderConnectionTable");
extern unsigned char roadLaneTypeMasks[] __asm__("roadLaneTypeMasks");
}  // namespace raw

// The original's address of each label: the label is the address.
namespace at {
inline constexpr unsigned roadLaneProfileScale = 0x009B3A68u;
inline constexpr unsigned rainDropHeightBias = 0x009B0A38u;
inline constexpr unsigned debugVehicleSelection = 0x009B08F8u;
inline constexpr unsigned streamedTrackRecordRing = 0x009AA494u;
inline constexpr unsigned packedRoadSegmentLengthScale = 0x008EB34Cu;
inline constexpr unsigned bss_009B0A10 = 0x009B0A10u;
inline constexpr unsigned bss_009B0A48 = 0x009B0A48u;
inline constexpr unsigned bss_009B391C = 0x009B391Cu;
inline constexpr unsigned rdata_0089097C = 0x0089097Cu;
inline constexpr unsigned rdata_00894678 = 0x00894678u;
inline constexpr unsigned rdata_00894770 = 0x00894770u;
inline constexpr unsigned rdata_0089494C = 0x0089494Cu;
inline constexpr unsigned rdata_00894AC4 = 0x00894AC4u;
inline constexpr unsigned rdata_00894B54 = 0x00894B54u;
inline constexpr unsigned rdata_008A869C = 0x008A869Cu;
inline constexpr unsigned rdata_008A87A4 = 0x008A87A4u;
inline constexpr unsigned rdata_008A8A98 = 0x008A8A98u;
inline constexpr unsigned rdata_008A8CDC = 0x008A8CDCu;
inline constexpr unsigned rdata_008A8CF4 = 0x008A8CF4u;
inline constexpr unsigned rdata_008A8D0C = 0x008A8D0Cu;
inline constexpr unsigned rdata_008A8E48 = 0x008A8E48u;
inline constexpr unsigned rdata_008A8E58 = 0x008A8E58u;
inline constexpr unsigned rdata_008A8E8C = 0x008A8E8Cu;
inline constexpr unsigned rdata_008A8EAC = 0x008A8EACu;
inline constexpr unsigned rdata_008A8EB8 = 0x008A8EB8u;
inline constexpr unsigned rdata_008A8EC8 = 0x008A8EC8u;
inline constexpr unsigned rdata_008A916C = 0x008A916Cu;
inline constexpr unsigned rdata_008A917C = 0x008A917Cu;
inline constexpr unsigned rdata_008A9190 = 0x008A9190u;
inline constexpr unsigned rdata_008A91A4 = 0x008A91A4u;
inline constexpr unsigned rdata_008A91C4 = 0x008A91C4u;
inline constexpr unsigned rdata_008A91D8 = 0x008A91D8u;
inline constexpr unsigned rdata_008A9288 = 0x008A9288u;
inline constexpr unsigned rdata_008AB248 = 0x008AB248u;
inline constexpr unsigned rdata_008AB698 = 0x008AB698u;
inline constexpr unsigned rdata_008ADF84 = 0x008ADF84u;
inline constexpr unsigned rdata_008ADF88 = 0x008ADF88u;
inline constexpr unsigned rdata_008ADF8C = 0x008ADF8Cu;
inline constexpr unsigned rdata_008AE8F4 = 0x008AE8F4u;
inline constexpr unsigned rdata_008AFB78 = 0x008AFB78u;
inline constexpr unsigned rdata_008AFEE8 = 0x008AFEE8u;
inline constexpr unsigned rdata_008B01C4 = 0x008B01C4u;
inline constexpr unsigned rdata_008B02F4 = 0x008B02F4u;
inline constexpr unsigned rdata_008B02FB = 0x008B02FBu;
inline constexpr unsigned rdata_008B058C = 0x008B058Cu;
inline constexpr unsigned rdata_008B05EC = 0x008B05ECu;
inline constexpr unsigned rdata_008B0620 = 0x008B0620u;
inline constexpr unsigned rdata_008B0634 = 0x008B0634u;
inline constexpr unsigned rdata_008B06DC = 0x008B06DCu;
inline constexpr unsigned rdata_008B265C = 0x008B265Cu;
inline constexpr unsigned rdata_008B2774 = 0x008B2774u;
inline constexpr unsigned rdata_008B277C = 0x008B277Cu;
inline constexpr unsigned rdata_008B2780 = 0x008B2780u;
inline constexpr unsigned rdata_008B27A8 = 0x008B27A8u;
inline constexpr unsigned rdata_008B27B8 = 0x008B27B8u;
inline constexpr unsigned rdata_008B27BC = 0x008B27BCu;
inline constexpr unsigned rdata_008B27C0 = 0x008B27C0u;
inline constexpr unsigned rdata_008B27CC = 0x008B27CCu;
inline constexpr unsigned rdata_008B27D0 = 0x008B27D0u;
inline constexpr unsigned rdata_008B27E0 = 0x008B27E0u;
inline constexpr unsigned rdata_008B27E4 = 0x008B27E4u;
inline constexpr unsigned rdata_008B27F0 = 0x008B27F0u;
inline constexpr unsigned rdata_008B2800 = 0x008B2800u;
inline constexpr unsigned rdata_008B2810 = 0x008B2810u;
inline constexpr unsigned rdata_008B2820 = 0x008B2820u;
inline constexpr unsigned rdata_008B2834 = 0x008B2834u;
inline constexpr unsigned rdata_008B2840 = 0x008B2840u;
inline constexpr unsigned rdata_008B284C = 0x008B284Cu;
inline constexpr unsigned rdata_008B2940 = 0x008B2940u;
inline constexpr unsigned rdata_008B2950 = 0x008B2950u;
inline constexpr unsigned rdata_008B2960 = 0x008B2960u;
inline constexpr unsigned rdata_008B296C = 0x008B296Cu;
inline constexpr unsigned rdata_008B297C = 0x008B297Cu;
inline constexpr unsigned rdata_008B2984 = 0x008B2984u;
inline constexpr unsigned rdata_008B2994 = 0x008B2994u;
inline constexpr unsigned rdata_008B299C = 0x008B299Cu;
inline constexpr unsigned rdata_008B29A4 = 0x008B29A4u;
inline constexpr unsigned rdata_008B29B8 = 0x008B29B8u;
inline constexpr unsigned rdata_008B29C8 = 0x008B29C8u;
inline constexpr unsigned rdata_008B29D4 = 0x008B29D4u;
inline constexpr unsigned rdata_008B29DC = 0x008B29DCu;
inline constexpr unsigned rdata_008B29EC = 0x008B29ECu;
inline constexpr unsigned rdata_008B29FC = 0x008B29FCu;
inline constexpr unsigned rdata_008B2A04 = 0x008B2A04u;
inline constexpr unsigned rdata_008B2A18 = 0x008B2A18u;
inline constexpr unsigned rdata_008B2A28 = 0x008B2A28u;
inline constexpr unsigned rdata_008B2A38 = 0x008B2A38u;
inline constexpr unsigned rdata_008B2A40 = 0x008B2A40u;
inline constexpr unsigned rdata_008B2A44 = 0x008B2A44u;
inline constexpr unsigned rdata_008B2A5C = 0x008B2A5Cu;
inline constexpr unsigned rdata_008B2A68 = 0x008B2A68u;
inline constexpr unsigned rdata_008B2A74 = 0x008B2A74u;
inline constexpr unsigned rdata_008B2A8C = 0x008B2A8Cu;
inline constexpr unsigned rdata_008B2A9C = 0x008B2A9Cu;
inline constexpr unsigned rdata_008B2AA0 = 0x008B2AA0u;
inline constexpr unsigned rdata_008B2AAC = 0x008B2AACu;
inline constexpr unsigned rdata_008B2AB4 = 0x008B2AB4u;
inline constexpr unsigned rdata_008B2AD8 = 0x008B2AD8u;
inline constexpr unsigned rdata_008B2B00 = 0x008B2B00u;
inline constexpr unsigned rdata_008B2B38 = 0x008B2B38u;
inline constexpr unsigned rdata_008B2B58 = 0x008B2B58u;
inline constexpr unsigned rdata_008B2B98 = 0x008B2B98u;
inline constexpr unsigned rdata_008B2BD4 = 0x008B2BD4u;
inline constexpr unsigned rdata_008B2BD8 = 0x008B2BD8u;
inline constexpr unsigned rdata_008B2E8C = 0x008B2E8Cu;
inline constexpr unsigned rdata_008B2EA0 = 0x008B2EA0u;
inline constexpr unsigned rdata_008B2EBC = 0x008B2EBCu;
inline constexpr unsigned rdata_008B2ED0 = 0x008B2ED0u;
inline constexpr unsigned rdata_008B2EE4 = 0x008B2EE4u;
inline constexpr unsigned rdata_008B2F28 = 0x008B2F28u;
inline constexpr unsigned rdata_008B2F38 = 0x008B2F38u;
inline constexpr unsigned rdata_008B2F60 = 0x008B2F60u;
inline constexpr unsigned rdata_008B2F6B = 0x008B2F6Bu;
inline constexpr unsigned rdata_008B2F84 = 0x008B2F84u;
inline constexpr unsigned rdata_008B2FB3 = 0x008B2FB3u;
inline constexpr unsigned rdata_008B2FE8 = 0x008B2FE8u;
inline constexpr unsigned rdata_008B2FEC = 0x008B2FECu;
inline constexpr unsigned rdata_008B2FFF = 0x008B2FFFu;
inline constexpr unsigned rdata_008B4274 = 0x008B4274u;
inline constexpr unsigned rdata_008B4294 = 0x008B4294u;
inline constexpr unsigned rdata_008B42B4 = 0x008B42B4u;
inline constexpr unsigned rdata_008B42D4 = 0x008B42D4u;
inline constexpr unsigned rdata_008B42F4 = 0x008B42F4u;
inline constexpr unsigned rdata_008B430C = 0x008B430Cu;
inline constexpr unsigned rdata_008B4324 = 0x008B4324u;
inline constexpr unsigned rdata_008B4344 = 0x008B4344u;
inline constexpr unsigned rdata_008B4364 = 0x008B4364u;
inline constexpr unsigned rdata_008B4380 = 0x008B4380u;
inline constexpr unsigned rdata_008B439C = 0x008B439Cu;
inline constexpr unsigned rdata_008B43B8 = 0x008B43B8u;
inline constexpr unsigned rdata_008B43D8 = 0x008B43D8u;
inline constexpr unsigned rdata_008B43F8 = 0x008B43F8u;
inline constexpr unsigned rdata_008B4418 = 0x008B4418u;
inline constexpr unsigned rdata_008B4438 = 0x008B4438u;
inline constexpr unsigned rdata_008B444C = 0x008B444Cu;
inline constexpr unsigned rdata_008B4464 = 0x008B4464u;
inline constexpr unsigned rdata_008B4478 = 0x008B4478u;
inline constexpr unsigned rdata_008B4484 = 0x008B4484u;
inline constexpr unsigned rdata_008B44A0 = 0x008B44A0u;
inline constexpr unsigned rdata_008B44B4 = 0x008B44B4u;
inline constexpr unsigned rdata_008B44C8 = 0x008B44C8u;
inline constexpr unsigned rdata_008B44DC = 0x008B44DCu;
inline constexpr unsigned rdata_008B44F0 = 0x008B44F0u;
inline constexpr unsigned rdata_008B4500 = 0x008B4500u;
inline constexpr unsigned rdata_008B4514 = 0x008B4514u;
inline constexpr unsigned rdata_008B4528 = 0x008B4528u;
inline constexpr unsigned rdata_008B453C = 0x008B453Cu;
inline constexpr unsigned rdata_008B4548 = 0x008B4548u;
inline constexpr unsigned rdata_008B455C = 0x008B455Cu;
inline constexpr unsigned rdata_008B4564 = 0x008B4564u;
inline constexpr unsigned rdata_008B456C = 0x008B456Cu;
inline constexpr unsigned rdata_008B4574 = 0x008B4574u;
inline constexpr unsigned rdata_008B457C = 0x008B457Cu;
inline constexpr unsigned rdata_008B4584 = 0x008B4584u;
inline constexpr unsigned rdata_008B458C = 0x008B458Cu;
inline constexpr unsigned rdata_008B4594 = 0x008B4594u;
inline constexpr unsigned rdata_008B459C = 0x008B459Cu;
inline constexpr unsigned rdata_008B46DC = 0x008B46DCu;
inline constexpr unsigned rdata_008B46F4 = 0x008B46F4u;
inline constexpr unsigned rdata_008B4708 = 0x008B4708u;
inline constexpr unsigned rdata_008B4720 = 0x008B4720u;
inline constexpr unsigned rdata_008B4730 = 0x008B4730u;
inline constexpr unsigned rdata_008B4738 = 0x008B4738u;
inline constexpr unsigned rdata_008B4760 = 0x008B4760u;
inline constexpr unsigned rdata_008B47A0 = 0x008B47A0u;
inline constexpr unsigned rdata_008B483C = 0x008B483Cu;
inline constexpr unsigned rdata_008B48D8 = 0x008B48D8u;
inline constexpr unsigned rdata_008B4910 = 0x008B4910u;
inline constexpr unsigned rdata_008B4A68 = 0x008B4A68u;
inline constexpr unsigned rdata_008B4A78 = 0x008B4A78u;
inline constexpr unsigned rdata_008B4A8C = 0x008B4A8Cu;
inline constexpr unsigned rdata_008B4A98 = 0x008B4A98u;
inline constexpr unsigned rdata_008B4AA0 = 0x008B4AA0u;
inline constexpr unsigned rdata_008B4AC0 = 0x008B4AC0u;
inline constexpr unsigned rdata_008B4ADC = 0x008B4ADCu;
inline constexpr unsigned rdata_008B4AFC = 0x008B4AFCu;
inline constexpr unsigned rdata_008B4B30 = 0x008B4B30u;
inline constexpr unsigned rdata_008B4B64 = 0x008B4B64u;
inline constexpr unsigned rdata_008B4BB0 = 0x008B4BB0u;
inline constexpr unsigned rdata_008B4BB4 = 0x008B4BB4u;
inline constexpr unsigned rdata_008B4BC8 = 0x008B4BC8u;
inline constexpr unsigned rdata_008B4BCC = 0x008B4BCCu;
inline constexpr unsigned rdata_008B4BD0 = 0x008B4BD0u;
inline constexpr unsigned rdata_008B4BD4 = 0x008B4BD4u;
inline constexpr unsigned rdata_008B4BD8 = 0x008B4BD8u;
inline constexpr unsigned rdata_008B4BDC = 0x008B4BDCu;
inline constexpr unsigned rdata_008B4C1C = 0x008B4C1Cu;
inline constexpr unsigned rdata_008B4C38 = 0x008B4C38u;
inline constexpr unsigned rdata_008B4C44 = 0x008B4C44u;
inline constexpr unsigned rdata_008B4C60 = 0x008B4C60u;
inline constexpr unsigned rdata_008B4CA4 = 0x008B4CA4u;
inline constexpr unsigned rdata_008B4CAC = 0x008B4CACu;
inline constexpr unsigned rdata_008B4CB4 = 0x008B4CB4u;
inline constexpr unsigned rdata_008B4CC4 = 0x008B4CC4u;
inline constexpr unsigned rdata_008B4CCC = 0x008B4CCCu;
inline constexpr unsigned rdata_008B4CD4 = 0x008B4CD4u;
inline constexpr unsigned rdata_008B4CDC = 0x008B4CDCu;
inline constexpr unsigned rdata_008B4CE4 = 0x008B4CE4u;
inline constexpr unsigned rdata_008B4CEC = 0x008B4CECu;
inline constexpr unsigned rdata_008B4CFC = 0x008B4CFCu;
inline constexpr unsigned rdata_008B4D10 = 0x008B4D10u;
inline constexpr unsigned rdata_008B4D24 = 0x008B4D24u;
inline constexpr unsigned rdata_008B4D34 = 0x008B4D34u;
inline constexpr unsigned rdata_008B4D44 = 0x008B4D44u;
inline constexpr unsigned rdata_008B4D54 = 0x008B4D54u;
inline constexpr unsigned rdata_008B4D64 = 0x008B4D64u;
inline constexpr unsigned rdata_008B4D74 = 0x008B4D74u;
inline constexpr unsigned rdata_008B4D84 = 0x008B4D84u;
inline constexpr unsigned rdata_008B4D9C = 0x008B4D9Cu;
inline constexpr unsigned rdata_008B4DA8 = 0x008B4DA8u;
inline constexpr unsigned rdata_008B4DB4 = 0x008B4DB4u;
inline constexpr unsigned rdata_008B4DC0 = 0x008B4DC0u;
inline constexpr unsigned rdata_008B4DC8 = 0x008B4DC8u;
inline constexpr unsigned rdata_008B4DD4 = 0x008B4DD4u;
inline constexpr unsigned rdata_008B4DDC = 0x008B4DDCu;
inline constexpr unsigned rdata_008B4DE4 = 0x008B4DE4u;
inline constexpr unsigned rdata_008B4DF0 = 0x008B4DF0u;
inline constexpr unsigned rdata_008B4DFC = 0x008B4DFCu;
inline constexpr unsigned rdata_008B4E04 = 0x008B4E04u;
inline constexpr unsigned rdata_008B4E14 = 0x008B4E14u;
inline constexpr unsigned rdata_008B4E24 = 0x008B4E24u;
inline constexpr unsigned rdata_008B4E38 = 0x008B4E38u;
inline constexpr unsigned rdata_008B4E48 = 0x008B4E48u;
inline constexpr unsigned rdata_008B4E54 = 0x008B4E54u;
inline constexpr unsigned rdata_008B4E60 = 0x008B4E60u;
inline constexpr unsigned rdata_008B4E70 = 0x008B4E70u;
inline constexpr unsigned rdata_008B4E7C = 0x008B4E7Cu;
inline constexpr unsigned rdata_008B4E8C = 0x008B4E8Cu;
inline constexpr unsigned rdata_008B4E98 = 0x008B4E98u;
inline constexpr unsigned rdata_008B4EA4 = 0x008B4EA4u;
inline constexpr unsigned rdata_008B4EAC = 0x008B4EACu;
inline constexpr unsigned rdata_008B4EBC = 0x008B4EBCu;
inline constexpr unsigned rdata_008B4EC8 = 0x008B4EC8u;
inline constexpr unsigned rdata_008B4ED4 = 0x008B4ED4u;
inline constexpr unsigned rdata_008B4EE0 = 0x008B4EE0u;
inline constexpr unsigned rdata_008B4EE4 = 0x008B4EE4u;
inline constexpr unsigned rdata_008B4EEC = 0x008B4EECu;
inline constexpr unsigned rdata_008B4F04 = 0x008B4F04u;
inline constexpr unsigned rdata_008B4F1C = 0x008B4F1Cu;
inline constexpr unsigned rdata_008B4F34 = 0x008B4F34u;
inline constexpr unsigned rdata_008B4F48 = 0x008B4F48u;
inline constexpr unsigned rdata_008B4F5C = 0x008B4F5Cu;
inline constexpr unsigned rdata_008B4F6C = 0x008B4F6Cu;
inline constexpr unsigned rdata_008B4F84 = 0x008B4F84u;
inline constexpr unsigned rdata_008B4F9C = 0x008B4F9Cu;
inline constexpr unsigned rdata_008B4FAC = 0x008B4FACu;
inline constexpr unsigned rdata_008B4FBC = 0x008B4FBCu;
inline constexpr unsigned rdata_008B4FD0 = 0x008B4FD0u;
inline constexpr unsigned rdata_008B4FE4 = 0x008B4FE4u;
inline constexpr unsigned rdata_008B4FF0 = 0x008B4FF0u;
inline constexpr unsigned rdata_008B4FFC = 0x008B4FFCu;
inline constexpr unsigned rdata_008B5008 = 0x008B5008u;
inline constexpr unsigned rdata_008B5014 = 0x008B5014u;
inline constexpr unsigned rdata_008B502C = 0x008B502Cu;
inline constexpr unsigned rdata_008B503C = 0x008B503Cu;
inline constexpr unsigned rdata_008B5048 = 0x008B5048u;
inline constexpr unsigned rdata_008B5054 = 0x008B5054u;
inline constexpr unsigned rdata_008B505C = 0x008B505Cu;
inline constexpr unsigned rdata_008B5090 = 0x008B5090u;
inline constexpr unsigned rdata_008B50BC = 0x008B50BCu;
inline constexpr unsigned rdata_008B50C0 = 0x008B50C0u;
inline constexpr unsigned rdata_008B50E8 = 0x008B50E8u;
inline constexpr unsigned rdata_008B51DC = 0x008B51DCu;
inline constexpr unsigned rdata_008B51F0 = 0x008B51F0u;
inline constexpr unsigned rdata_008B5208 = 0x008B5208u;
inline constexpr unsigned rdata_008B5220 = 0x008B5220u;
inline constexpr unsigned rdata_008B52D0 = 0x008B52D0u;
inline constexpr unsigned rdata_008B52DC = 0x008B52DCu;
inline constexpr unsigned rdata_008B52E8 = 0x008B52E8u;
inline constexpr unsigned rdata_008B52FC = 0x008B52FCu;
inline constexpr unsigned rdata_008B5310 = 0x008B5310u;
inline constexpr unsigned rdata_008B5324 = 0x008B5324u;
inline constexpr unsigned rdata_008B5338 = 0x008B5338u;
inline constexpr unsigned rdata_008B5344 = 0x008B5344u;
inline constexpr unsigned rdata_008B5364 = 0x008B5364u;
inline constexpr unsigned rdata_008B536C = 0x008B536Cu;
inline constexpr unsigned rdata_008B5874 = 0x008B5874u;
inline constexpr unsigned rdata_008B587C = 0x008B587Cu;
inline constexpr unsigned rdata_008B5884 = 0x008B5884u;
inline constexpr unsigned rdata_008B588C = 0x008B588Cu;
inline constexpr unsigned rdata_008B5898 = 0x008B5898u;
inline constexpr unsigned rdata_008B58A4 = 0x008B58A4u;
inline constexpr unsigned rdata_008B5A10 = 0x008B5A10u;
inline constexpr unsigned rdata_008B5A4C = 0x008B5A4Cu;
inline constexpr unsigned rdata_008B5A78 = 0x008B5A78u;
inline constexpr unsigned rdata_008B5A98 = 0x008B5A98u;
inline constexpr unsigned rdata_008B5A9C = 0x008B5A9Cu;
inline constexpr unsigned rdata_008B5AA0 = 0x008B5AA0u;
inline constexpr unsigned rdata_008B5B34 = 0x008B5B34u;
inline constexpr unsigned rdata_008B5B60 = 0x008B5B60u;
inline constexpr unsigned rdata_008B5BB8 = 0x008B5BB8u;
inline constexpr unsigned rdata_008B5BDC = 0x008B5BDCu;
inline constexpr unsigned rdata_008B5BE4 = 0x008B5BE4u;
inline constexpr unsigned rdata_008B5BEC = 0x008B5BECu;
inline constexpr unsigned rdata_008B5C18 = 0x008B5C18u;
inline constexpr unsigned rdata_008B5C28 = 0x008B5C28u;
inline constexpr unsigned rdata_008B5C3C = 0x008B5C3Cu;
inline constexpr unsigned rdata_008B5C50 = 0x008B5C50u;
inline constexpr unsigned rdata_008B5C90 = 0x008B5C90u;
inline constexpr unsigned rdata_008B5C94 = 0x008B5C94u;
inline constexpr unsigned rdata_008B5C9C = 0x008B5C9Cu;
inline constexpr unsigned rdata_008B5D50 = 0x008B5D50u;
inline constexpr unsigned rdata_008B5DA4 = 0x008B5DA4u;
inline constexpr unsigned data_008EB344 = 0x008EB344u;
inline constexpr unsigned data_008EEADC = 0x008EEADCu;
inline constexpr unsigned data_008EEAF4 = 0x008EEAF4u;
inline constexpr unsigned data_008EEB00 = 0x008EEB00u;
inline constexpr unsigned data_008F2928 = 0x008F2928u;
inline constexpr unsigned data_008F8690 = 0x008F8690u;
inline constexpr unsigned data_008F9334 = 0x008F9334u;
inline constexpr unsigned data_00901B28 = 0x00901B28u;
inline constexpr unsigned data_009020A8 = 0x009020A8u;
inline constexpr unsigned data_009020D0 = 0x009020D0u;
inline constexpr unsigned data_009020DC = 0x009020DCu;
inline constexpr unsigned data_009020E4 = 0x009020E4u;
inline constexpr unsigned data_00902140 = 0x00902140u;
inline constexpr unsigned data_00902148 = 0x00902148u;
inline constexpr unsigned data_0090214C = 0x0090214Cu;
inline constexpr unsigned data_00902160 = 0x00902160u;
inline constexpr unsigned data_00903164 = 0x00903164u;
inline constexpr unsigned data_00903190 = 0x00903190u;
inline constexpr unsigned data_00903194 = 0x00903194u;
inline constexpr unsigned data_00903198 = 0x00903198u;
inline constexpr unsigned data_0090319C = 0x0090319Cu;
inline constexpr unsigned data_009031A0 = 0x009031A0u;
inline constexpr unsigned data_009031A4 = 0x009031A4u;
inline constexpr unsigned data_009031A8 = 0x009031A8u;
inline constexpr unsigned data_009031AC = 0x009031ACu;
inline constexpr unsigned data_009031DC = 0x009031DCu;
inline constexpr unsigned data_009031E0 = 0x009031E0u;
inline constexpr unsigned data_009031F0 = 0x009031F0u;
inline constexpr unsigned data_009031F4 = 0x009031F4u;
inline constexpr unsigned data_00903284 = 0x00903284u;
inline constexpr unsigned data_00903288 = 0x00903288u;
inline constexpr unsigned data_0090328C = 0x0090328Cu;
inline constexpr unsigned data_00903290 = 0x00903290u;
inline constexpr unsigned data_0090330C = 0x0090330Cu;
inline constexpr unsigned data_00903310 = 0x00903310u;
inline constexpr unsigned data_00903314 = 0x00903314u;
inline constexpr unsigned data_00903318 = 0x00903318u;
inline constexpr unsigned data_0090331C = 0x0090331Cu;
inline constexpr unsigned data_00903384 = 0x00903384u;
inline constexpr unsigned data_00903388 = 0x00903388u;
inline constexpr unsigned data_009033F0 = 0x009033F0u;
inline constexpr unsigned data_009034E4 = 0x009034E4u;
inline constexpr unsigned data_009034FC = 0x009034FCu;
inline constexpr unsigned data_00903500 = 0x00903500u;
inline constexpr unsigned data_00903504 = 0x00903504u;
inline constexpr unsigned data_00903508 = 0x00903508u;
inline constexpr unsigned data_0090350C = 0x0090350Cu;
inline constexpr unsigned data_00903510 = 0x00903510u;
inline constexpr unsigned data_00903514 = 0x00903514u;
inline constexpr unsigned data_00903518 = 0x00903518u;
inline constexpr unsigned data_00903524 = 0x00903524u;
inline constexpr unsigned data_00903528 = 0x00903528u;
inline constexpr unsigned data_0090352C = 0x0090352Cu;
inline constexpr unsigned data_00903530 = 0x00903530u;
inline constexpr unsigned data_00903540 = 0x00903540u;
inline constexpr unsigned data_0090354C = 0x0090354Cu;
inline constexpr unsigned data_00903660 = 0x00903660u;
inline constexpr unsigned data_00903694 = 0x00903694u;
inline constexpr unsigned data_00904A04 = 0x00904A04u;
inline constexpr unsigned data_00904A14 = 0x00904A14u;
inline constexpr unsigned data_00904A20 = 0x00904A20u;
inline constexpr unsigned data_00904A24 = 0x00904A24u;
inline constexpr unsigned data_00904A28 = 0x00904A28u;
inline constexpr unsigned data_00904A2C = 0x00904A2Cu;
inline constexpr unsigned data_00904A60 = 0x00904A60u;
inline constexpr unsigned data_00904A64 = 0x00904A64u;
inline constexpr unsigned data_00904A6C = 0x00904A6Cu;
inline constexpr unsigned data_00904A80 = 0x00904A80u;
inline constexpr unsigned data_00904A90 = 0x00904A90u;
inline constexpr unsigned data_00904A94 = 0x00904A94u;
inline constexpr unsigned data_00904A98 = 0x00904A98u;
inline constexpr unsigned data_00904AC4 = 0x00904AC4u;
inline constexpr unsigned data_00904AC8 = 0x00904AC8u;
inline constexpr unsigned data_00904ACC = 0x00904ACCu;
inline constexpr unsigned data_00904AD0 = 0x00904AD0u;
inline constexpr unsigned data_00904AD4 = 0x00904AD4u;
inline constexpr unsigned data_00904AD8 = 0x00904AD8u;
inline constexpr unsigned data_00904AE0 = 0x00904AE0u;
inline constexpr unsigned data_00904AE8 = 0x00904AE8u;
inline constexpr unsigned data_00904AEC = 0x00904AECu;
inline constexpr unsigned data_00904B2C = 0x00904B2Cu;
inline constexpr unsigned data_00904B30 = 0x00904B30u;
inline constexpr unsigned data_00904B34 = 0x00904B34u;
inline constexpr unsigned data_00904B38 = 0x00904B38u;
inline constexpr unsigned data_00905D48 = 0x00905D48u;
inline constexpr unsigned data_0090DE48 = 0x0090DE48u;
inline constexpr unsigned data_0090DE49 = 0x0090DE49u;
inline constexpr unsigned bss_0090E674 = 0x0090E674u;
inline constexpr unsigned bss_00913BE4 = 0x00913BE4u;
inline constexpr unsigned bss_00915F78 = 0x00915F78u;
inline constexpr unsigned bss_00915F79 = 0x00915F79u;
inline constexpr unsigned bss_00916008 = 0x00916008u;
inline constexpr unsigned bss_00925954 = 0x00925954u;
inline constexpr unsigned bss_00925958 = 0x00925958u;
inline constexpr unsigned bss_00926150 = 0x00926150u;
inline constexpr unsigned bss_00926154 = 0x00926154u;
inline constexpr unsigned bss_00926158 = 0x00926158u;
inline constexpr unsigned bss_00988E74 = 0x00988E74u;
inline constexpr unsigned bss_00993F60 = 0x00993F60u;
inline constexpr unsigned bss_009942D8 = 0x009942D8u;
inline constexpr unsigned bss_0099434C = 0x0099434Cu;
inline constexpr unsigned bss_00994354 = 0x00994354u;
inline constexpr unsigned bss_0099435C = 0x0099435Cu;
inline constexpr unsigned bss_00994360 = 0x00994360u;
inline constexpr unsigned bss_009A2DC8 = 0x009A2DC8u;
inline constexpr unsigned bss_009A2DCC = 0x009A2DCCu;
inline constexpr unsigned bss_009A2DD8 = 0x009A2DD8u;
inline constexpr unsigned bss_009A2F40 = 0x009A2F40u;
inline constexpr unsigned bss_009A39F8 = 0x009A39F8u;
inline constexpr unsigned bss_009A39FC = 0x009A39FCu;
inline constexpr unsigned bss_009A3A00 = 0x009A3A00u;
inline constexpr unsigned bss_009A3A04 = 0x009A3A04u;
inline constexpr unsigned bss_009A3A08 = 0x009A3A08u;
inline constexpr unsigned bss_009A3A0C = 0x009A3A0Cu;
inline constexpr unsigned bss_009A3A14 = 0x009A3A14u;
inline constexpr unsigned bss_009A3A18 = 0x009A3A18u;
inline constexpr unsigned bss_009A3A2C = 0x009A3A2Cu;
inline constexpr unsigned bss_009A3A38 = 0x009A3A38u;
inline constexpr unsigned bss_009A3A3C = 0x009A3A3Cu;
inline constexpr unsigned bss_009A3A40 = 0x009A3A40u;
inline constexpr unsigned bss_009A3A44 = 0x009A3A44u;
inline constexpr unsigned bss_009A3A4C = 0x009A3A4Cu;
inline constexpr unsigned bss_009A3A50 = 0x009A3A50u;
inline constexpr unsigned bss_009A3A54 = 0x009A3A54u;
inline constexpr unsigned bss_009A3A58 = 0x009A3A58u;
inline constexpr unsigned bss_009A3A5C = 0x009A3A5Cu;
inline constexpr unsigned bss_009A3A60 = 0x009A3A60u;
inline constexpr unsigned bss_009A3A68 = 0x009A3A68u;
inline constexpr unsigned bss_009A3A6C = 0x009A3A6Cu;
inline constexpr unsigned bss_009A3A78 = 0x009A3A78u;
inline constexpr unsigned bss_009A3A80 = 0x009A3A80u;
inline constexpr unsigned bss_009A3A84 = 0x009A3A84u;
inline constexpr unsigned bss_009A3AB8 = 0x009A3AB8u;
inline constexpr unsigned bss_009A3AC4 = 0x009A3AC4u;
inline constexpr unsigned bss_009A3AC8 = 0x009A3AC8u;
inline constexpr unsigned bss_009A3ACC = 0x009A3ACCu;
inline constexpr unsigned bss_009A3B30 = 0x009A3B30u;
inline constexpr unsigned bss_009AA478 = 0x009AA478u;
inline constexpr unsigned bss_009AA480 = 0x009AA480u;
inline constexpr unsigned bss_009AA48C = 0x009AA48Cu;
inline constexpr unsigned bss_009AA4AC = 0x009AA4ACu;
inline constexpr unsigned bss_009AA4C4 = 0x009AA4C4u;
inline constexpr unsigned bss_009AA4D0 = 0x009AA4D0u;
inline constexpr unsigned bss_009AA4D8 = 0x009AA4D8u;
inline constexpr unsigned bss_009AB24C = 0x009AB24Cu;
inline constexpr unsigned bss_009AB254 = 0x009AB254u;
inline constexpr unsigned bss_009AB678 = 0x009AB678u;
inline constexpr unsigned bss_009AE354 = 0x009AE354u;
inline constexpr unsigned bss_009AE358 = 0x009AE358u;
inline constexpr unsigned bss_009AE35C = 0x009AE35Cu;
inline constexpr unsigned bss_009AE4A0 = 0x009AE4A0u;
inline constexpr unsigned bss_009AF27C = 0x009AF27Cu;
inline constexpr unsigned bss_009AF280 = 0x009AF280u;
inline constexpr unsigned bss_009AF284 = 0x009AF284u;
inline constexpr unsigned bss_009AF288 = 0x009AF288u;
inline constexpr unsigned bss_009B0788 = 0x009B0788u;
inline constexpr unsigned bss_009B078C = 0x009B078Cu;
inline constexpr unsigned bss_009B085C = 0x009B085Cu;
inline constexpr unsigned bss_009B08A4 = 0x009B08A4u;
inline constexpr unsigned bss_009B08FC = 0x009B08FCu;
inline constexpr unsigned bss_009B08FD = 0x009B08FDu;
inline constexpr unsigned bss_009B0900 = 0x009B0900u;
inline constexpr unsigned bss_009B0908 = 0x009B0908u;
inline constexpr unsigned bss_009B090C = 0x009B090Cu;
inline constexpr unsigned bss_009B0920 = 0x009B0920u;
inline constexpr unsigned bss_009B092C = 0x009B092Cu;
inline constexpr unsigned bss_009B0930 = 0x009B0930u;
inline constexpr unsigned bss_009B0934 = 0x009B0934u;
inline constexpr unsigned bss_009B0940 = 0x009B0940u;
inline constexpr unsigned bss_009B096C = 0x009B096Cu;
inline constexpr unsigned bss_009B0974 = 0x009B0974u;
inline constexpr unsigned bss_009B0994 = 0x009B0994u;
inline constexpr unsigned bss_009B099C = 0x009B099Cu;
inline constexpr unsigned bss_009B09B4 = 0x009B09B4u;
inline constexpr unsigned bss_009B09B8 = 0x009B09B8u;
inline constexpr unsigned bss_009B09C0 = 0x009B09C0u;
inline constexpr unsigned bss_009B09CC = 0x009B09CCu;
inline constexpr unsigned bss_009B09D0 = 0x009B09D0u;
inline constexpr unsigned bss_009B09E4 = 0x009B09E4u;
inline constexpr unsigned bss_009B09E8 = 0x009B09E8u;
inline constexpr unsigned bss_009B0A18 = 0x009B0A18u;
inline constexpr unsigned bss_009B0A1C = 0x009B0A1Cu;
inline constexpr unsigned bss_009B0A30 = 0x009B0A30u;
inline constexpr unsigned bss_009B0A34 = 0x009B0A34u;
inline constexpr unsigned bss_009B0A3C = 0x009B0A3Cu;
inline constexpr unsigned bss_009B0A40 = 0x009B0A40u;
inline constexpr unsigned bss_009B0A4C = 0x009B0A4Cu;
inline constexpr unsigned bss_009B0A50 = 0x009B0A50u;
inline constexpr unsigned bss_009B0A58 = 0x009B0A58u;
inline constexpr unsigned bss_009B0A70 = 0x009B0A70u;
inline constexpr unsigned bss_009B0AA0 = 0x009B0AA0u;
inline constexpr unsigned bss_009B0AA4 = 0x009B0AA4u;
inline constexpr unsigned bss_009B0AA8 = 0x009B0AA8u;
inline constexpr unsigned bss_009B0BC8 = 0x009B0BC8u;
inline constexpr unsigned bss_009B0BD0 = 0x009B0BD0u;
inline constexpr unsigned bss_009B0BF0 = 0x009B0BF0u;
inline constexpr unsigned bss_009B0BF4 = 0x009B0BF4u;
inline constexpr unsigned bss_009B0BF8 = 0x009B0BF8u;
inline constexpr unsigned bss_009B0BFC = 0x009B0BFCu;
inline constexpr unsigned bss_009B0C00 = 0x009B0C00u;
inline constexpr unsigned bss_009B0C04 = 0x009B0C04u;
inline constexpr unsigned bss_009B0C08 = 0x009B0C08u;
inline constexpr unsigned bss_009B0C0C = 0x009B0C0Cu;
inline constexpr unsigned bss_009B0C10 = 0x009B0C10u;
inline constexpr unsigned bss_009B0C14 = 0x009B0C14u;
inline constexpr unsigned bss_009B0C18 = 0x009B0C18u;
inline constexpr unsigned bss_009B0C1C = 0x009B0C1Cu;
inline constexpr unsigned bss_009B0C20 = 0x009B0C20u;
inline constexpr unsigned bss_009B0C24 = 0x009B0C24u;
inline constexpr unsigned bss_009B0C28 = 0x009B0C28u;
inline constexpr unsigned bss_009B0C2C = 0x009B0C2Cu;
inline constexpr unsigned bss_009B0C3C = 0x009B0C3Cu;
inline constexpr unsigned bss_009B27E0 = 0x009B27E0u;
inline constexpr unsigned bss_009B27E4 = 0x009B27E4u;
inline constexpr unsigned bss_009B2800 = 0x009B2800u;
inline constexpr unsigned bss_009B2804 = 0x009B2804u;
inline constexpr unsigned bss_009B2808 = 0x009B2808u;
inline constexpr unsigned bss_009B280C = 0x009B280Cu;
inline constexpr unsigned bss_009B2810 = 0x009B2810u;
inline constexpr unsigned bss_009B2814 = 0x009B2814u;
inline constexpr unsigned bss_009B2818 = 0x009B2818u;
inline constexpr unsigned bss_009B281C = 0x009B281Cu;
inline constexpr unsigned bss_009B2820 = 0x009B2820u;
inline constexpr unsigned bss_009B2824 = 0x009B2824u;
inline constexpr unsigned bss_009B2828 = 0x009B2828u;
inline constexpr unsigned bss_009B282C = 0x009B282Cu;
inline constexpr unsigned bss_009B2830 = 0x009B2830u;
inline constexpr unsigned bss_009B2834 = 0x009B2834u;
inline constexpr unsigned bss_009B2838 = 0x009B2838u;
inline constexpr unsigned bss_009B283C = 0x009B283Cu;
inline constexpr unsigned bss_009B2A10 = 0x009B2A10u;
inline constexpr unsigned bss_009B2A90 = 0x009B2A90u;
inline constexpr unsigned bss_009B2AF0 = 0x009B2AF0u;
inline constexpr unsigned bss_009B2AF4 = 0x009B2AF4u;
inline constexpr unsigned bss_009B2AF8 = 0x009B2AF8u;
inline constexpr unsigned bss_009B2AFC = 0x009B2AFCu;
inline constexpr unsigned bss_009B2B00 = 0x009B2B00u;
inline constexpr unsigned bss_009B2B04 = 0x009B2B04u;
inline constexpr unsigned bss_009B2B08 = 0x009B2B08u;
inline constexpr unsigned bss_009B2B0C = 0x009B2B0Cu;
inline constexpr unsigned bss_009B2B10 = 0x009B2B10u;
inline constexpr unsigned bss_009B2B14 = 0x009B2B14u;
inline constexpr unsigned bss_009B2B18 = 0x009B2B18u;
inline constexpr unsigned bss_009B2B1C = 0x009B2B1Cu;
inline constexpr unsigned bss_009B2B20 = 0x009B2B20u;
inline constexpr unsigned bss_009B2B24 = 0x009B2B24u;
inline constexpr unsigned bss_009B2B28 = 0x009B2B28u;
inline constexpr unsigned bss_009B2B2C = 0x009B2B2Cu;
inline constexpr unsigned bss_009B3504 = 0x009B3504u;
inline constexpr unsigned bss_009B3510 = 0x009B3510u;
inline constexpr unsigned bss_009B3600 = 0x009B3600u;
inline constexpr unsigned bss_009B3604 = 0x009B3604u;
inline constexpr unsigned bss_009B3608 = 0x009B3608u;
inline constexpr unsigned bss_009B360C = 0x009B360Cu;
inline constexpr unsigned bss_009B3610 = 0x009B3610u;
inline constexpr unsigned bss_009B3614 = 0x009B3614u;
inline constexpr unsigned bss_009B3618 = 0x009B3618u;
inline constexpr unsigned bss_009B361C = 0x009B361Cu;
inline constexpr unsigned bss_009B3620 = 0x009B3620u;
inline constexpr unsigned bss_009B3624 = 0x009B3624u;
inline constexpr unsigned bss_009B3628 = 0x009B3628u;
inline constexpr unsigned bss_009B362C = 0x009B362Cu;
inline constexpr unsigned bss_009B3630 = 0x009B3630u;
inline constexpr unsigned bss_009B3634 = 0x009B3634u;
inline constexpr unsigned bss_009B3638 = 0x009B3638u;
inline constexpr unsigned bss_009B363C = 0x009B363Cu;
inline constexpr unsigned bss_009B3718 = 0x009B3718u;
inline constexpr unsigned bss_009B3720 = 0x009B3720u;
inline constexpr unsigned bss_009B3788 = 0x009B3788u;
inline constexpr unsigned bss_009B3790 = 0x009B3790u;
inline constexpr unsigned bss_009B37A0 = 0x009B37A0u;
inline constexpr unsigned bss_009B37A4 = 0x009B37A4u;
inline constexpr unsigned bss_009B3828 = 0x009B3828u;
inline constexpr unsigned bss_009B3829 = 0x009B3829u;
inline constexpr unsigned bss_009B38E8 = 0x009B38E8u;
inline constexpr unsigned bss_009B3900 = 0x009B3900u;
inline constexpr unsigned bss_009B3A08 = 0x009B3A08u;
inline constexpr unsigned bss_009B3A18 = 0x009B3A18u;
inline constexpr unsigned bss_009B3A6C = 0x009B3A6Cu;
inline constexpr unsigned vehicleRenderConnectionTable = 0x008B5100u;
inline constexpr unsigned roadLaneTypeMasks = 0x008B5AC0u;
}  // namespace at

}  // namespace nfs::copy

namespace nfs::world {

inline constexpr auto kCarLoaderContextDepth = NFS_COPY_LOCATION(bss_009B0A10);
inline constexpr auto kRainIntensityOverride = NFS_COPY_LOCATION(bss_009B0A48);
inline constexpr auto kWorldConnectionReferenceId = NFS_COPY_LOCATION(bss_009B391C);

}  // namespace nfs::world
