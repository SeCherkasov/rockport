// The objects of the copy of the original's data owned by `car`, by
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
struct __attribute__((packed)) CarRenderReachAndLodRecord {
    float value;
    uint32_t unk_04;
};
static_assert(sizeof(CarRenderReachAndLodRecord) == 0x8);
static_assert(offsetof(CarRenderReachAndLodRecord, value) == 0);
extern NFS_COPY_READONLY CarRenderReachAndLodRecord carRenderReachAndLodThreshold __asm__("carRenderReachAndLodThreshold");

// Coefficients shared by performance stats and Attrib's junkman readback.
struct __attribute__((packed)) CarUpgradeWeightsRow {
    float firstComponentWeight;
    float performanceWeight;
    float thirdComponentWeight;
};
struct __attribute__((packed)) CarUpgradeWeights {
    CarUpgradeWeightsRow rows[14];
};
static_assert(sizeof(CarUpgradeWeightsRow) == 0xc);
static_assert(sizeof(CarUpgradeWeights) == 0xa8);
static_assert(offsetof(CarUpgradeWeights, rows[0].firstComponentWeight) == 0x00);
static_assert(offsetof(CarUpgradeWeights, rows[0].performanceWeight) == 0x04);
static_assert(offsetof(CarUpgradeWeights, rows[0].thirdComponentWeight) == 0x08);
static_assert(offsetof(CarUpgradeWeights, rows[7].performanceWeight) == 0x58);
static_assert(offsetof(CarUpgradeWeights, rows[10].thirdComponentWeight) == 0x80);
extern CarUpgradeWeights carUpgradeWeights __asm__("carUpgradeWeights");

// Signed modulo counter advanced by the police flare renderer.
extern int32_t copLightFlickerCounter __asm__("copLightFlickerCounter");

// Sentinel for the live TireState registry initialized at 0x0088B800.
struct __attribute__((packed)) TireStateRegistryStorage {
    NfsPtr next;
    NfsPtr previous;
    uint8_t unk_08[24];
};
static_assert(sizeof(TireStateRegistryStorage) == 0x20);
static_assert(offsetof(TireStateRegistryStorage, next) == 0);
static_assert(offsetof(TireStateRegistryStorage, previous) == 4);
static_assert(offsetof(TireStateRegistryStorage, unk_08) == 8);
extern TireStateRegistryStorage tireStateRegistry __asm__("tireStateRegistry");

// The active WorldUpdateActivity, set by its native construction path.
extern uint32_t currentWorldUpdateActivity __asm__("currentWorldUpdateActivity");


struct SmackableInstanceCountStorage {
    uint32_t count;
    uint8_t unk_04[12];
};
static_assert(sizeof(SmackableInstanceCountStorage) == 16);
static_assert(offsetof(SmackableInstanceCountStorage, count) == 0);

extern SmackableInstanceCountStorage bss_0092616C __asm__("bss_0092616C");

extern uint32_t bss_00937808 __asm__("bss_00937808");

// 0x008E13B8: native factory allocation unwind entry and FuncInfo at +8.
// EngineDragster and the three vehicle sound classes.
using Rdata_008ABF34 = NfsCodePtr[126];
static_assert(sizeof(Rdata_008ABF34) == 0x1f8);
// RigidBody, SimpleRigidBody and the registered Smackable interface.
using Rdata_008AC448 = NfsCodePtr[132];
static_assert(sizeof(Rdata_008AC448) == 0x210);
// RBVehicle's secondary tables; its primary table starts at 0x008AC938.
struct __attribute__((packed)) Rdata_008AC788 {
    NfsCodePtr slots[107];
    uint8_t padding[4];
};
static_assert(sizeof(Rdata_008AC788) == 0x1b0);

extern NFS_COPY_READONLY Rdata_008ABF34 NFS_COPY_NAME(rdata_008ABF34);
extern NFS_COPY_READONLY Rdata_008AC448 NFS_COPY_NAME(rdata_008AC448);
extern NFS_COPY_READONLY Rdata_008AC788 NFS_COPY_NAME(rdata_008AC788);



// 0x008E1210: one native unwind entry, followed by FuncInfo at +8.
struct __attribute__((packed)) Rdata_008E1210 {
    struct __attribute__((packed)) UnwindEntry {
        int32_t next_state;
        NfsCodePtr action;
    } unwind[1];
    uint32_t magic;
    int32_t max_state;
    NfsPtr unwind_map;
    uint32_t try_count;
    NfsPtr try_map;
    uint32_t ip_count;
    NfsPtr ip_map;
};
static_assert(sizeof(Rdata_008E1210) == 36);
static_assert(offsetof(Rdata_008E1210, magic) == 8);
static_assert(offsetof(Rdata_008E1210, unwind_map) == 16);
extern NFS_COPY_READONLY Rdata_008E1210 NFS_COPY_NAME(rdata_008E1210);

struct __attribute__((packed)) Bss_0091132C {
    uint32_t unk_00;
    NfsPtr field_04;
    uint8_t unk_08[8];
};
struct __attribute__((packed)) Bss_00926168 {
    uint8_t unk_00;
    uint8_t unk_01[3];
};
struct __attribute__((packed)) Bss_009261C0_10 {
    uint32_t unk_00;
    uint32_t unk_04;
    uint32_t unk_08[64];
};
struct __attribute__((packed)) Bss_009261C0 {
    uint32_t unk_00;
    uint32_t unk_04;
    uint32_t unk_08;
    uint32_t unk_0C;
    Bss_009261C0_10 field_10[96];
};
struct __attribute__((packed)) Bss_0092C580 {
    float field_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Bss_0092C718_00 {
    float field_00;
    float field_04;
    float field_08;
    float field_0C;
};
using Bss_0092C718 = Bss_0092C718_00[4];
using Bss_00937548 = uint32_t[96];
using Bss_009376C8 = uint32_t[64];
struct __attribute__((packed)) Bss_009377FC {
    uint8_t unk_00;
    uint8_t unk_01[3];
};
struct __attribute__((packed)) Bss_00937804 {
    uint8_t unk_00;
    uint8_t unk_01[3];
};
struct __attribute__((packed)) Bss_009383A8 {
    uint32_t unk_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Bss_009383B0 {
    NfsPtr field_00;
    uint32_t unk_04[63];
};
using Bss_009384B0 = uint32_t[101];
struct __attribute__((packed)) Bss_009AF274 {
    uint32_t unk_00;
    uint8_t unk_04[4];
};
struct CarSlotTypeScratch {
    uint32_t types[2];
    uint8_t unk_08[4];
};
static_assert(offsetof(CarSlotTypeScratch, types[1]) == 0x4);
static_assert(offsetof(CarSlotTypeScratch, unk_08) == 0x8);
static_assert(sizeof(CarSlotTypeScratch) == 0xc);
struct __attribute__((may_alias)) CarPartSlotRow {
    uint32_t index;
    const char* name;
    uint32_t hash;
};
using CarPartSlotRows = CarPartSlotRow[87];
static_assert(offsetof(CarPartSlotRow, name) == 0x4);
static_assert(offsetof(CarPartSlotRow, hash) == 0x8);
static_assert(sizeof(CarPartSlotRow) == 0xc);
static_assert(sizeof(CarPartSlotRows) == 0x414);
extern CarPartSlotRows NFS_COPY_NAME(group_009053E0);
struct __attribute__((packed)) Bss_009B0910 {
    uint32_t unk_00;
    uint8_t unk_04[8];
};
struct __attribute__((packed)) Bss_009B0BD8 {
    uint32_t unk_00;
    uint32_t unk_04;
    // Init 0x00506AFB stores the key.
    uint32_t field_08;
    // ConnectSolid 0x005014F2 stores pointer bits; preserve the DWORD alias.
    uint32_t field_0C;
    uint32_t field_10;
    uint32_t field_14;
};
static_assert(offsetof(Bss_009B0BD8, field_08) == 0x08);
static_assert(offsetof(Bss_009B0BD8, field_0C) == 0x0C);
static_assert(offsetof(Bss_009B0BD8, field_10) == 0x10);
static_assert(offsetof(Bss_009B0BD8, field_14) == 0x14);
static_assert(sizeof(Bss_009B0BD8) == 0x18);
struct __attribute__((packed)) Bss_009B2AC0 {
    // Init 0x00506B16 stores the ring sentinel pointer bits.
    uint32_t field_00;
    // Init 0x00506B13 stores the previous-node pointer bits.
    uint32_t field_04;
    // Original Init 0x00506AFB stores the key; unchecked callers remain unchecked.
    uint32_t field_08;
    // ConnectSolid 0x005014F2 stores pointer bits; retain the existing DWORD alias.
    uint32_t field_0C;
    uint32_t field_10;
    uint32_t field_14;
};
static_assert(offsetof(Bss_009B2AC0, field_00) == 0);
static_assert(offsetof(Bss_009B2AC0, field_04) == 4);
static_assert(offsetof(Bss_009B2AC0, field_08) == 0x08);
static_assert(offsetof(Bss_009B2AC0, field_0C) == 0x0C);
static_assert(offsetof(Bss_009B2AC0, field_10) == 0x10);
static_assert(offsetof(Bss_009B2AC0, field_14) == 0x14);
static_assert(sizeof(Bss_009B2AC0) == 0x18);
struct __attribute__((packed)) Bss_009B36D4 {
    uint32_t unk_00;
    uint32_t unk_04;
    uint8_t unk_08[4];
};
struct __attribute__((packed)) Data_008EE4C0 {
    uint32_t unk_00;
    uint32_t unk_04[3];
};
struct __attribute__((packed)) Data_008F8760 {
    float field_00;
    uint32_t unk_04[2];
};
struct __attribute__((packed)) Data_008F8AB4 {
    float field_00;
    uint32_t unk_04[41];
    uint8_t unk_A8[3];
};
struct __attribute__((packed)) Data_008F8B5F {
    char field_00[6];
    uint8_t unk_06[3];
    uint32_t unk_09[103];
    uint8_t unk_1A5[3];
};
struct __attribute__((packed)) Data_008F8D07 {
    uint8_t unk_00;
    uint32_t unk_01;
    float field_05;
};
struct __attribute__((packed)) Group_008F8AB4 {
    Data_008F8AB4 data_008F8AB4;
    Data_008F8B5F data_008F8B5F;
    Data_008F8D07 data_008F8D07;
};
struct __attribute__((packed)) Data_008F8D9C_Point {
    float input;
    float value;
};
static_assert(sizeof(Data_008F8D9C_Point) == 8);
static_assert(offsetof(Data_008F8D9C_Point, input) == 0);
static_assert(offsetof(Data_008F8D9C_Point, value) == 4);
struct __attribute__((packed)) Data_008F8D9C {
    float field_00;
    Data_008F8D9C_Point curve_points[5];
};
struct __attribute__((packed)) Data_008F8DF4 {
    uint32_t unk_00;
    float field_04;
    uint32_t unk_08;
    float field_0C;
    NfsPtr field_10;
};
struct __attribute__((packed)) Data_008F8E08 {
    uint32_t unk_00;
    float field_04;
    uint32_t unk_08;
    float field_0C;
    NfsPtr field_10;
};
static_assert(sizeof(Data_008F8E08) == 0x14);
static_assert(offsetof(Data_008F8E08, field_10) == 0x10);
struct __attribute__((packed)) Data_008F8EE0 {
    uint32_t unk_00;
    float field_04;
    uint32_t unk_08;
    float field_0C;
    NfsPtr field_10;
    uint32_t unk_14[4];
    NfsPtr field_24;
    uint32_t unk_28[4];
    NfsPtr field_38;
    uint32_t unk_3C[4];
    NfsPtr field_4C;
};
struct __attribute__((packed)) Data_008F8F30 {
    uint32_t unk_00;
    float field_04;
    uint32_t unk_08;
    float field_0C;
    NfsPtr field_10;
};
struct __attribute__((packed)) Data_008F8F44 {
    uint32_t unk_00;
    float field_04;
    uint32_t unk_08;
    float field_0C;
    NfsPtr field_10;
};
struct __attribute__((packed)) Data_008F8F58 {
    uint32_t unk_00;
    float field_04;
    uint32_t unk_08;
    float field_0C;
    NfsPtr field_10;
};
struct __attribute__((packed)) Data_008F8F6C {
    uint32_t unk_00;
    float field_04;
    uint32_t unk_08;
    float field_0C;
    NfsPtr field_10;
};
struct __attribute__((packed)) Data_008F8F80 {
    uint32_t unk_00;
    float field_04;
    uint32_t unk_08;
    float field_0C;
    NfsPtr field_10;
};
struct __attribute__((packed)) Data_008F8F94 {
    uint32_t unk_00;
    float field_04;
    uint32_t unk_08;
    float field_0C;
    NfsPtr field_10;
};
// 0x0046F7C1/+7C7: the curve header count is read and compared signed.
struct __attribute__((packed)) Data_008F8FA8 {
    NfsPtr field_00;
    int32_t field_04;
};
struct __attribute__((packed)) Data_008F8FB0 {
    uint32_t unk_00;
    float field_04;
    uint32_t unk_08;
    float field_0C;
    NfsPtr field_10;
};
struct __attribute__((packed)) Data_008F8FD8 {
    NfsPtr field_00;
    int32_t field_04;
};
static_assert(offsetof(Data_008F8D9C, curve_points) == 0x04);
static_assert(sizeof(Data_008F8D9C) == 0x2C);
static_assert(sizeof(Data_008F8FD8) == 0x08);
static_assert(offsetof(Data_008F8FD8, field_00) == 0);
static_assert(offsetof(Data_008F8FD8, field_04) == 0x04);
struct __attribute__((packed)) Data_009044D8_Row {
    uint32_t id;
    NfsPtr string;
};
struct __attribute__((packed)) Data_009044D8 {
    Data_009044D8_Row rows[139];
};
static_assert(offsetof(Data_009044D8_Row, id) == 0x00);
static_assert(offsetof(Data_009044D8_Row, string) == 0x04);
static_assert(sizeof(Data_009044D8_Row) == 0x08);
static_assert(offsetof(Data_009044D8, rows) == 0x00);
static_assert(sizeof(Data_009044D8) == 0x458);
using Data_00904930 = NfsPtr[52];
struct __attribute__((packed)) Data_00904F3C {
    uint8_t unk_00;
    char field_01[5];
    uint8_t unk_06[2];
    uint32_t unk_08;
};
struct __attribute__((packed)) Data_00904F50 {
    uint32_t unk_00;
    uint32_t unk_04;
};
struct __attribute__((packed)) Data_00904F60 {
    uint32_t unk_00;
    uint32_t unk_04;
};
struct __attribute__((packed)) Data_00904F70 {
    uint32_t unk_00;
    uint32_t unk_04;
};
struct __attribute__((packed)) Data_00904F80 {
    uint32_t unk_00;
    uint32_t unk_04[4];
};
struct __attribute__((packed)) Data_00905970 {
    uint32_t unk_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Data_00905978 {
    uint32_t unk_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Data_00905990 {
    uint32_t unk_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Data_00905998 {
    uint32_t unk_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Data_009059B0 {
    uint32_t unk_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Data_009059B8 {
    uint32_t unk_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Data_009059D0 {
    uint32_t unk_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Data_009059D8 {
    uint32_t unk_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Data_009059F0 {
    uint32_t unk_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Data_009059F8 {
    uint32_t unk_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Data_00905A10 {
    uint32_t unk_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Data_00905A18 {
    uint32_t unk_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Data_00905A30 {
    uint32_t unk_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Data_00905A38 {
    uint32_t unk_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Data_00905A50 {
    uint32_t unk_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Data_00905A58 {
    uint32_t unk_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Data_00905A70 {
    uint32_t unk_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Data_00905A78 {
    uint32_t unk_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Data_00905A90 {
    uint32_t unk_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Data_00905A98 {
    uint32_t unk_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Data_00905AB0 {
    uint32_t unk_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Data_00905AB8 {
    uint32_t unk_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Data_00905AD0 {
    uint32_t unk_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Data_00905AD8 {
    uint32_t unk_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Data_00905AF0 {
    uint32_t unk_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Data_00905AF8 {
    uint32_t unk_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Data_00905B10 {
    uint32_t unk_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Data_00905B18 {
    uint32_t unk_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Data_00905B30 {
    uint32_t unk_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Data_00905B38 {
    uint32_t unk_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Data_00905B50 {
    uint32_t unk_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Data_00905B58 {
    uint32_t unk_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Data_00905B70 {
    uint32_t unk_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Data_00905B78 {
    uint32_t unk_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Data_00905B90 {
    uint32_t unk_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Data_00905B98 {
    uint32_t unk_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Data_00905BB0 {
    uint32_t unk_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Data_00905BB8 {
    uint32_t unk_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Data_00905BD0 {
    uint32_t unk_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Data_00905BD8 {
    uint32_t unk_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Data_00905BF0 {
    uint32_t unk_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Data_00905BF8 {
    uint32_t unk_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Data_00905C10 {
    uint32_t unk_00;
    uint8_t unk_04[4];
    uint32_t unk_08;
    uint8_t unk_0C[16];
    uint32_t unk_1C[8];
    uint8_t unk_3C[32];
    uint32_t unk_5C[4];
    uint8_t unk_6C[24];
    uint32_t unk_84[3];
};
struct __attribute__((packed)) Data_00905CAC {
    uint32_t unk_00;
    uint32_t unk_04[12];
};
using Rdata_00894AC8 = NfsCodePtr[7];
struct __attribute__((packed)) Rdata_00895408 {
    uint32_t unk_00[4];
    NfsCodePtr field_10[2];
    uint32_t unk_18;
    NfsCodePtr field_1C[3];
    uint32_t unk_28[5];
};
struct __attribute__((packed)) Rdata_008A9330 {
    float field_00;
    uint32_t unk_04[5];
};
struct __attribute__((packed)) Rdata_008A93DC {
    char field_00[13];
    uint8_t unk_0D[3];
};
using Rdata_008A94B8 = NfsCodePtr[6];
struct __attribute__((packed)) Rdata_008A9504 {
    NfsCodePtr field_00[154];
    uint8_t unk_268[4];
};
struct __attribute__((packed)) Rdata_008A9770 {
    NfsCodePtr field_00[87];
    uint8_t unk_15C[4];
};
struct __attribute__((packed)) Rdata_008A98D0 {
    NfsCodePtr field_00[31];
    uint8_t unk_7C[4];
};
using Rdata_008A9950 = NfsCodePtr[52];
using Rdata_008A9A24 = NfsCodePtr[12];
struct __attribute__((packed)) Rdata_008A9A78 {
    NfsCodePtr field_00[143];
    uint8_t unk_23C[4];
};
struct __attribute__((packed)) Rdata_008A9CB8 {
    NfsCodePtr field_00[71];
    uint8_t unk_11C[4];
};
struct __attribute__((packed)) Rdata_008AA24C {
    char field_00[14];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_008AA25C {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_008AA26C {
    char field_00[15];
    uint8_t unk_0F[1];
};
using Rdata_008AA288 = char[16];
struct __attribute__((packed)) Rdata_008AA298 {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_008AA2A4 {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_008AA2B0 {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_008AA2C0 {
    char field_00[17];
    uint8_t unk_11[3];
};
struct __attribute__((packed)) Rdata_008AA7FC {
    char field_00[10];
    uint8_t field_0A;
    uint8_t field_0B;
};
using Rdata_008AA808 = char[8];
struct __attribute__((packed)) Rdata_008AA810 {
    NfsCodePtr field_00[5];
    uint8_t unk_14[4];
};
struct __attribute__((packed)) Rdata_008AA828 {
    NfsCodePtr field_00[69];
    uint8_t unk_114[4];
};
using Rdata_008AA940 = NfsCodePtr[44];
struct __attribute__((packed)) Rdata_008AAC40 {
    float field_00;
    uint32_t unk_04[4];
};
struct __attribute__((packed)) Rdata_008AAC54 {
    float field_00;
    uint32_t unk_04[3];
};
struct __attribute__((packed)) Rdata_008AAC64 {
    float field_00;
    uint32_t unk_04[2];
};
struct __attribute__((packed)) Rdata_008AAC78 {
    float field_00;
    uint32_t unk_04;
};
struct __attribute__((packed)) Rdata_008AAC84 {
    float field_00;
    uint32_t unk_04;
};
struct __attribute__((packed)) Rdata_008AAC8C {
    float field_00;
    uint32_t unk_04;
};
struct __attribute__((packed)) Rdata_008AAC94 {
    float field_00;
    uint32_t unk_04;
};
struct __attribute__((packed)) Rdata_008AAC9C {
    float field_00;
    uint32_t unk_04[10];
};
struct __attribute__((packed)) Rdata_008AACC8 {
    float field_00;
    uint32_t unk_04[4];
};
struct __attribute__((packed)) Rdata_008AACDC {
    float field_00;
    uint32_t unk_04[3];
};
struct __attribute__((packed)) Rdata_008AACEC {
    float field_00;
    uint32_t unk_04[14];
};
struct __attribute__((packed)) Rdata_008AAD28 {
    float field_00;
    uint32_t unk_04;
};
struct __attribute__((packed)) Rdata_008AAD30 {
    float field_00;
    uint32_t unk_04;
    uint8_t unk_08[8];
    uint32_t unk_10[21];
};
struct __attribute__((packed)) Rdata_008AAD98 {
    float field_00;
    uint32_t unk_04[3];
};
struct __attribute__((packed)) Rdata_008AADA8 {
    float field_00;
    uint32_t unk_04[5];
};
struct __attribute__((packed)) Rdata_008AADC0 {
    float field_00;
    uint32_t unk_04[9];
};
struct __attribute__((packed)) Rdata_008AAE24 {
    float field_00;
    uint32_t unk_04[6];
};
struct __attribute__((packed)) Rdata_008AAE44 {
    float field_00;
    uint32_t unk_04[5];
};
struct __attribute__((packed)) Rdata_008AAE98 {
    NfsCodePtr field_00[59];
    uint8_t unk_EC[4];
};
using Rdata_008AAF88 = NfsCodePtr[104];
using Rdata_008AB148 = NfsCodePtr[6];
using Rdata_008AB180 = NfsCodePtr[6];
using Rdata_008AB1C8 = NfsCodePtr[24];
struct __attribute__((packed)) Rdata_008AB364 {
    char field_00[23];
    uint8_t unk_17[1];
};
struct __attribute__((packed)) Rdata_008AB3A0 {
    char field_00[8];
    NfsCodePtr field_08[3];
    uint8_t unk_14[4];
};
struct __attribute__((packed)) Rdata_008AB3B8 {
    NfsCodePtr field_00[19];
    uint8_t unk_4C[4];
};
struct __attribute__((packed)) Rdata_008AB408 {
    NfsCodePtr field_00[19];
    uint8_t unk_4C[4];
};
struct __attribute__((packed)) Rdata_008AB458 {
    NfsCodePtr field_00[19];
    uint8_t unk_4C[4];
};
struct __attribute__((packed)) Rdata_008AB4A8 {
    NfsCodePtr field_00[19];
    uint8_t unk_4C[4];
};
struct __attribute__((packed)) Rdata_008AB4F8 {
    NfsCodePtr field_00[19];
    uint8_t unk_4C[4];
};
using Rdata_008AB548 = NfsCodePtr[16];
struct __attribute__((packed)) Rdata_008AB590 {
    NfsCodePtr field_00[31];
    uint8_t unk_7C[4];
};
// Interface tables for EngineRacer, SplineEngine and SimpleChopper.
struct __attribute__((packed)) Rdata_008AB6A0 {
    NfsCodePtr field_00[123];
    uint8_t unk_1EC[4];
};
static_assert(sizeof(Rdata_008AB6A0) == 0x1f0);
using Rdata_008AB890 = NfsCodePtr[20];
struct __attribute__((packed)) Rdata_008AB8EC {
    float field_00;
    NfsCodePtr field_04;
    uint8_t unk_08[4];
};
using Rdata_008AB8F8 = NfsCodePtr[67];
struct __attribute__((packed)) Rdata_008ABA04 {
    char field_00[9];
    uint8_t unk_09[3];
};
using Rdata_008ABA10 = NfsCodePtr[43];
using Rdata_008ABAC0 = NfsCodePtr[45];
using Rdata_008ABB80 = NfsCodePtr[86];
struct __attribute__((packed)) Rdata_008ABCD8 {
    float field_00;
    uint8_t unk_04[4];
};
using Rdata_008ABCE0 = NfsCodePtr[99];
struct __attribute__((packed)) Rdata_008ABE74 {
    NfsCodePtr field_00[12];
    uint8_t unk_30[4];
};
using Rdata_008ABEA8 = NfsCodePtr[30];
using Rdata_008ABF20 = char[16];
struct __attribute__((packed)) Rdata_008AC2C0 {
    NfsCodePtr field_00[97];
    uint8_t unk_184[4];
};
struct __attribute__((packed)) Rdata_008AC938 {
    NfsCodePtr field_00[67];
    uint8_t unk_10C[4];
};
struct __attribute__((packed)) Rdata_008ACA48 {
    NfsCodePtr field_00[87];
    uint8_t unk_15C[4];
};
using Rdata_008ACBA8 = NfsCodePtr[22];
struct __attribute__((packed)) Rdata_008ACC0C {
    NfsCodePtr field_00[28];
    uint8_t unk_70[4];
};
struct __attribute__((packed)) Rdata_008ACC80 {
    NfsCodePtr field_00[87];
    uint8_t unk_15C[4];
};
struct __attribute__((packed)) Rdata_008ACDE0 {
    NfsCodePtr field_00[137];
    uint8_t unk_224[4];
};
struct __attribute__((packed)) Rdata_008AD008 {
    NfsCodePtr field_00[137];
    uint8_t unk_224[4];
};
struct __attribute__((packed)) Rdata_008AD230 {
    NfsCodePtr field_00[149];
    uint8_t unk_254[4];
};
struct __attribute__((packed)) Rdata_008AD488 {
    NfsCodePtr field_00[59];
    uint8_t unk_EC[4];
};
using Rdata_008AD578 = NfsCodePtr[52];
struct __attribute__((packed)) Rdata_008AD648 {
    char field_00[14];
    uint8_t unk_0E[2];
};
using Rdata_008AD658 = NfsCodePtr[33];
struct __attribute__((packed)) Rdata_008AD6DC {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_008AD6E8 {
    char field_00[9];
    uint8_t field_09;
    uint8_t field_0A;
    uint8_t field_0B;
    uint8_t field_0C;
    uint8_t field_0D;
    uint8_t field_0E;
    uint8_t field_0F;
};
struct __attribute__((packed)) Rdata_008AD778 {
    NfsCodePtr field_00[7];
    uint8_t unk_1C[4];
};
using Rdata_008AD798 = NfsCodePtr[353];
struct __attribute__((packed)) Rdata_008B3028 {
    char field_00[35];
    uint8_t unk_23[1];
};
struct __attribute__((packed)) Rdata_008B304C {
    char field_00[38];
    uint8_t unk_26[2];
};
using Rdata_008B3074 = char[28];
using Rdata_008B3090 = char[36];
struct __attribute__((packed)) Rdata_008B30B4 {
    char field_00[25];
    uint8_t unk_19[3];
};
struct __attribute__((packed)) Rdata_008B30D0 {
    char field_00[23];
    uint8_t unk_17[1];
};
struct __attribute__((packed)) Rdata_008B30E8 {
    char field_00[37];
    uint8_t unk_25[3];
};
struct __attribute__((packed)) Rdata_008B3110 {
    char field_00[33];
    uint8_t unk_21[3];
};
struct __attribute__((packed)) Rdata_008B3134 {
    char field_00[30];
    uint8_t unk_1E[2];
};
struct __attribute__((packed)) Rdata_008B3154 {
    char field_00[38];
    uint8_t unk_26[2];
};
struct __attribute__((packed)) Rdata_008B317C {
    char field_00[46];
    uint8_t unk_2E[2];
};
struct __attribute__((packed)) Rdata_008B31AC {
    char field_00[38];
    uint8_t unk_26[2];
};
struct __attribute__((packed)) Rdata_008B31D4 {
    char field_00[35];
    uint8_t unk_23[1];
};
struct __attribute__((packed)) Rdata_008B31F8 {
    char field_00[34];
    uint8_t unk_22[2];
};
struct __attribute__((packed)) Rdata_008B321C {
    char field_00[39];
    uint8_t unk_27[1];
};
using Rdata_008B3244 = char[40];
struct __attribute__((packed)) Rdata_008B326C {
    char field_00[41];
    uint8_t unk_29[3];
};
struct __attribute__((packed)) Rdata_008B3298 {
    char field_00[30];
    uint8_t unk_1E[2];
};
struct __attribute__((packed)) Rdata_008B32B8 {
    char field_00[37];
    uint8_t unk_25[3];
};
struct __attribute__((packed)) Rdata_008B32E0 {
    char field_00[38];
    uint8_t unk_26[2];
};
using Rdata_008B3308 = char[44];
struct __attribute__((packed)) Rdata_008B3334 {
    char field_00[29];
    uint8_t unk_1D[3];
};
struct __attribute__((packed)) Rdata_008B3354 {
    char field_00[38];
    uint8_t unk_26[2];
};
struct __attribute__((packed)) Rdata_008B337C {
    char field_00[31];
    uint8_t unk_1F[1];
};
struct __attribute__((packed)) Rdata_008B339C {
    char field_00[31];
    uint8_t unk_1F[1];
};
struct __attribute__((packed)) Rdata_008B33BC {
    char field_00[31];
    uint8_t unk_1F[1];
};
struct __attribute__((packed)) Rdata_008B33DC {
    char field_00[31];
    uint8_t unk_1F[1];
};
struct __attribute__((packed)) Rdata_008B33FC {
    char field_00[33];
    uint8_t unk_21[3];
};
struct __attribute__((packed)) Rdata_008B3420 {
    char field_00[35];
    uint8_t unk_23[1];
};
struct __attribute__((packed)) Rdata_008B3444 {
    char field_00[39];
    uint8_t unk_27[1];
};
struct __attribute__((packed)) Rdata_008B346C {
    char field_00[38];
    uint8_t unk_26[2];
};
struct __attribute__((packed)) Rdata_008B3494 {
    char field_00[39];
    uint8_t unk_27[1];
};
struct __attribute__((packed)) Rdata_008B34BC {
    char field_00[37];
    uint8_t unk_25[3];
};
struct __attribute__((packed)) Rdata_008B34E4 {
    char field_00[41];
    uint8_t unk_29[3];
};
struct __attribute__((packed)) Rdata_008B3510 {
    char field_00[29];
    uint8_t unk_1D[3];
};
using Rdata_008B3530 = char[36];
struct __attribute__((packed)) Rdata_008B3554 {
    char field_00[39];
    uint8_t unk_27[1];
};
struct __attribute__((packed)) Rdata_008B357C {
    char field_00[33];
    uint8_t unk_21[3];
};
struct __attribute__((packed)) Rdata_008B35A0 {
    char field_00[33];
    uint8_t unk_21[3];
};
struct __attribute__((packed)) Rdata_008B35C4 {
    char field_00[34];
    uint8_t unk_22[2];
};
struct __attribute__((packed)) Rdata_008B35E8 {
    char field_00[37];
    uint8_t unk_25[3];
};
struct __attribute__((packed)) Rdata_008B3610 {
    char field_00[39];
    uint8_t unk_27[1];
};
struct __attribute__((packed)) Rdata_008B3638 {
    char field_00[26];
    uint8_t unk_1A[2];
};
using Rdata_008B3654 = char[28];
struct __attribute__((packed)) Rdata_008B3670 {
    char field_00[35];
    uint8_t unk_23[1];
};
struct __attribute__((packed)) Rdata_008B3694 {
    char field_00[34];
    uint8_t unk_22[2];
};
struct __attribute__((packed)) Rdata_008B36B8 {
    char field_00[31];
    uint8_t unk_1F[1];
};
struct __attribute__((packed)) Rdata_008B36D8 {
    char field_00[31];
    uint8_t unk_1F[1];
};
struct __attribute__((packed)) Rdata_008B36F8 {
    char field_00[33];
    uint8_t unk_21[3];
};
using Rdata_008B371C = char[36];
struct __attribute__((packed)) Rdata_008B3740 {
    char field_00[31];
    uint8_t unk_1F[1];
};
struct __attribute__((packed)) Rdata_008B3760 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008B3768 {
    char field_00[19];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_008B3780 {
    char field_00[21];
    uint8_t unk_15[3];
};
struct __attribute__((packed)) Rdata_008B3798 {
    char field_00[18];
    uint8_t unk_12[2];
};
struct __attribute__((packed)) Rdata_008B37AC {
    char field_00[19];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_008B37C0 {
    char field_00[11];
    uint8_t unk_0B[1];
};
using Rdata_008B37CC = char[12];
struct __attribute__((packed)) Rdata_008B37D8 {
    char field_00[25];
    uint8_t unk_19[3];
};
struct __attribute__((packed)) Rdata_008B37F4 {
    char field_00[25];
    uint8_t unk_19[3];
};
struct __attribute__((packed)) Rdata_008B3810 {
    char field_00[25];
    uint8_t unk_19[3];
};
struct __attribute__((packed)) Rdata_008B382C {
    char field_00[25];
    uint8_t unk_19[3];
};
struct __attribute__((packed)) Rdata_008B3848 {
    char field_00[25];
    uint8_t unk_19[3];
};
struct __attribute__((packed)) Rdata_008B3864 {
    char field_00[25];
    uint8_t unk_19[3];
};
struct __attribute__((packed)) Rdata_008B3880 {
    char field_00[25];
    uint8_t unk_19[3];
};
struct __attribute__((packed)) Rdata_008B389C {
    char field_00[25];
    uint8_t unk_19[3];
};
using Rdata_008B38B8 = char[24];
using Rdata_008B38D0 = char[24];
using Rdata_008B38E8 = char[24];
using Rdata_008B3900 = char[24];
using Rdata_008B3918 = char[24];
using Rdata_008B3930 = char[24];
using Rdata_008B3948 = char[24];
using Rdata_008B3960 = char[24];
struct __attribute__((packed)) Rdata_008B3978 {
    char field_00[22];
    uint8_t unk_16[2];
};
struct __attribute__((packed)) Rdata_008B3990 {
    char field_00[22];
    uint8_t unk_16[2];
};
struct __attribute__((packed)) Rdata_008B39A8 {
    char field_00[22];
    uint8_t unk_16[2];
};
struct __attribute__((packed)) Rdata_008B39C0 {
    char field_00[22];
    uint8_t unk_16[2];
};
struct __attribute__((packed)) Rdata_008B39D8 {
    char field_00[22];
    uint8_t unk_16[2];
};
struct __attribute__((packed)) Rdata_008B39F0 {
    char field_00[22];
    uint8_t unk_16[2];
};
struct __attribute__((packed)) Rdata_008B3A08 {
    char field_00[22];
    uint8_t unk_16[2];
};
struct __attribute__((packed)) Rdata_008B3A20 {
    char field_00[22];
    uint8_t unk_16[2];
};
struct __attribute__((packed)) Rdata_008B3A38 {
    char field_00[21];
    uint8_t unk_15[3];
};
struct __attribute__((packed)) Rdata_008B3A50 {
    char field_00[21];
    uint8_t unk_15[3];
};
struct __attribute__((packed)) Rdata_008B3A68 {
    char field_00[21];
    uint8_t unk_15[3];
};
struct __attribute__((packed)) Rdata_008B3A80 {
    char field_00[21];
    uint8_t unk_15[3];
};
struct __attribute__((packed)) Rdata_008B3A98 {
    char field_00[21];
    uint8_t unk_15[3];
};
struct __attribute__((packed)) Rdata_008B3AB0 {
    char field_00[21];
    uint8_t unk_15[3];
};
struct __attribute__((packed)) Rdata_008B3AC8 {
    char field_00[21];
    uint8_t unk_15[3];
};
struct __attribute__((packed)) Rdata_008B3AE0 {
    char field_00[21];
    uint8_t unk_15[3];
};
struct __attribute__((packed)) Rdata_008B3AF8 {
    char field_00[23];
    uint8_t unk_17[1];
};
struct __attribute__((packed)) Rdata_008B3B10 {
    char field_00[23];
    uint8_t unk_17[1];
};
struct __attribute__((packed)) Rdata_008B3B28 {
    char field_00[23];
    uint8_t unk_17[1];
};
struct __attribute__((packed)) Rdata_008B3B40 {
    char field_00[23];
    uint8_t unk_17[1];
};
struct __attribute__((packed)) Rdata_008B3B58 {
    char field_00[23];
    uint8_t unk_17[1];
};
struct __attribute__((packed)) Rdata_008B3B70 {
    char field_00[23];
    uint8_t unk_17[1];
};
struct __attribute__((packed)) Rdata_008B3B88 {
    char field_00[23];
    uint8_t unk_17[1];
};
struct __attribute__((packed)) Rdata_008B3BA0 {
    char field_00[23];
    uint8_t unk_17[1];
};
using Rdata_008B3BB8 = char[24];
using Rdata_008B3BD0 = char[24];
using Rdata_008B3BE8 = char[24];
using Rdata_008B3C00 = char[24];
using Rdata_008B3C18 = char[24];
using Rdata_008B3C30 = char[24];
using Rdata_008B3C48 = char[24];
using Rdata_008B3C60 = char[24];
using Rdata_008B3C78 = char[16];
using Rdata_008B3C88 = char[16];
using Rdata_008B3C98 = char[16];
using Rdata_008B3CA8 = char[16];
struct __attribute__((packed)) Rdata_008B3CB8 {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_008B3CC4 {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_008B3CD4 {
    char field_00[11];
    uint8_t unk_0B[1];
};
using Rdata_008B3CE0 = char[32];
struct __attribute__((packed)) Rdata_008B3D00 {
    char field_00[31];
    uint8_t unk_1F[1];
};
struct __attribute__((packed)) Rdata_008B3D20 {
    char field_00[29];
    uint8_t unk_1D[3];
};
using Rdata_008B3D40 = char[28];
struct __attribute__((packed)) Rdata_008B3D5C {
    char field_00[30];
    uint8_t unk_1E[2];
};
struct __attribute__((packed)) Rdata_008B3D7C {
    char field_00[31];
    uint8_t unk_1F[1];
};
struct __attribute__((packed)) Rdata_008B3D9C {
    char field_00[14];
    uint8_t unk_0E[2];
};
using Rdata_008B3DAC = char[8];
struct __attribute__((packed)) Rdata_008B3DB4 {
    char field_00[11];
    uint8_t unk_0B[1];
};
using Rdata_008B3DC0 = char[12];
struct __attribute__((packed)) Rdata_008B3DCC {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_008B3DD8 {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_008B3DE4 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008B3DEC {
    char field_00[5];
    uint8_t unk_05[3];
};
using Rdata_008B3DF4 = char[12];
using Rdata_008B3E00 = char[12];
using Rdata_008B3E0C = char[12];
using Rdata_008B3E18 = char[12];
using Rdata_008B3E24 = char[12];
using Rdata_008B3E30 = char[12];
using Rdata_008B3E3C = char[12];
using Rdata_008B3E48 = char[12];
using Rdata_008B3E54 = char[12];
using Rdata_008B3E60 = char[12];
struct __attribute__((packed)) Rdata_008B3E6C {
    char field_00[18];
    uint8_t unk_12[2];
};
struct __attribute__((packed)) Rdata_008B3E80 {
    char field_00[17];
    uint8_t unk_11[3];
};
struct __attribute__((packed)) Rdata_008B3E94 {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_008B3EA4 {
    char field_00[19];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_008B3EB8 {
    char field_00[18];
    uint8_t unk_12[2];
};
struct __attribute__((packed)) Rdata_008B3ECC {
    char field_00[14];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_008B3EDC {
    char field_00[23];
    uint8_t unk_17[1];
};
using Rdata_008B3EF4 = char[8];
struct __attribute__((packed)) Rdata_008B3EFC {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_008B3F04 {
    char field_00[18];
    uint8_t unk_12[2];
};
struct __attribute__((packed)) Rdata_008B3F18 {
    char field_00[22];
    uint8_t unk_16[2];
};
using Rdata_008B3F30 = char[16];
struct __attribute__((packed)) Rdata_008B3F40 {
    char field_00[23];
    uint8_t unk_17[1];
};
struct __attribute__((packed)) Rdata_008B3F58 {
    char field_00[17];
    uint8_t unk_11[3];
};
using Rdata_008B3F6C = char[12];
struct __attribute__((packed)) Rdata_008B3F78 {
    char field_00[18];
    uint8_t unk_12[2];
};
struct __attribute__((packed)) Rdata_008B3F8C {
    char field_00[17];
    uint8_t unk_11[3];
};
struct __attribute__((packed)) Rdata_008B3FA0 {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_008B3FAC {
    char field_00[17];
    uint8_t unk_11[3];
};
struct __attribute__((packed)) Rdata_008B3FC0 {
    char field_00[21];
    uint8_t unk_15[3];
};
struct __attribute__((packed)) Rdata_008B3FD8 {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_008B3FE8 {
    char field_00[22];
    uint8_t unk_16[2];
};
using Rdata_008B4000 = char[16];
struct __attribute__((packed)) Rdata_008B4010 {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_008B401C {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_008B402C {
    char field_00[19];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_008B4040 {
    char field_00[18];
    uint8_t unk_12[2];
};
using Rdata_008B4054 = char[12];
struct __attribute__((packed)) Rdata_008B4060 {
    char field_00[22];
    uint8_t unk_16[2];
};
struct __attribute__((packed)) Rdata_008B4078 {
    char field_00[17];
    uint8_t unk_11[3];
};
struct __attribute__((packed)) Rdata_008B408C {
    char field_00[25];
    uint8_t unk_19[3];
};
struct __attribute__((packed)) Rdata_008B40A8 {
    char field_00[26];
    uint8_t unk_1A[2];
};
struct __attribute__((packed)) Rdata_008B40C4 {
    char field_00[25];
    uint8_t unk_19[3];
};
using Rdata_008B40E0 = char[24];
struct __attribute__((packed)) Rdata_008B40F8 {
    char field_00[19];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_008B410C {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_008B411C {
    char field_00[23];
    uint8_t unk_17[1];
};
struct __attribute__((packed)) Rdata_008B4134 {
    char field_00[18];
    uint8_t unk_12[2];
};
using Rdata_008B4148 = char[20];
struct __attribute__((packed)) Rdata_008B415C {
    char field_00[17];
    uint8_t unk_11[3];
};
using Rdata_008B4170 = char[12];
struct __attribute__((packed)) Rdata_008B417C {
    char field_00[23];
    uint8_t unk_17[1];
};
struct __attribute__((packed)) Rdata_008B4194 {
    char field_00[22];
    uint8_t unk_16[2];
};
using Rdata_008B41AC = char[24];
struct __attribute__((packed)) Rdata_008B41C4 {
    char field_00[23];
    uint8_t unk_17[1];
};
struct __attribute__((packed)) Rdata_008B41DC {
    char field_00[19];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_008B41F0 {
    char field_00[19];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_008B4204 {
    char field_00[18];
    uint8_t unk_12[2];
};
using Rdata_008B4218 = char[12];
using Rdata_008B4224 = char[20];
struct __attribute__((packed)) Rdata_008B4238 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008B48F4 {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_008B4944 {
    char field_00[21];
    uint8_t unk_15[3];
};
struct __attribute__((packed)) Rdata_008B495C {
    char field_00[22];
    uint8_t unk_16[2];
};
using Rdata_008B4974 = char[16];
struct __attribute__((packed)) Rdata_008B4984 {
    char field_00[23];
    uint8_t unk_17[1];
};
using Rdata_008B499C = char[24];
struct __attribute__((packed)) Rdata_008B49B4 {
    char field_00[21];
    uint8_t unk_15[3];
};
struct __attribute__((packed)) Rdata_008B49CC {
    char field_00[19];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_008B49E0 {
    char field_00[17];
    uint8_t unk_11[3];
};
struct __attribute__((packed)) Rdata_008B49F4 {
    char field_00[26];
    uint8_t unk_1A[2];
};
struct __attribute__((packed)) Rdata_008B4A10 {
    char field_00[27];
    uint8_t unk_1B[1];
};
struct __attribute__((packed)) Rdata_008B4A2C {
    char field_00[27];
    uint8_t unk_1B[1];
};
struct __attribute__((packed)) Rdata_008B4A48 {
    char field_00[29];
    uint8_t unk_1D[3];
};
using Rdata_008B4BEC = char[16];
struct __attribute__((packed)) Rdata_008B4BFC {
    char field_00[14];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_008B4C0C {
    char field_00[13];
    uint8_t unk_0D[3];
};
using Rdata_008B50B0 = char[12];
using Rdata_008B54AC = char[24];
struct __attribute__((packed)) Rdata_008B54C4 {
    char field_00[25];
    uint8_t unk_19[3];
};
struct __attribute__((packed)) Rdata_008B54E0 {
    char field_00[23];
    uint8_t unk_17[1];
};
using Rdata_008B54F8 = char[24];
struct __attribute__((packed)) Rdata_008B5510 {
    char field_00[18];
    uint8_t unk_12[2];
};
struct __attribute__((packed)) Rdata_008B5524 {
    char field_00[19];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_008B5538 {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_008B5544 {
    char field_00[18];
    uint8_t unk_12[2];
};
using Rdata_008B5558 = char[24];
using Rdata_008B5570 = char[20];
struct __attribute__((packed)) Rdata_008B5584 {
    char field_00[19];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_008B5598 {
    char field_00[17];
    uint8_t unk_11[3];
};
struct __attribute__((packed)) Rdata_008B55AC {
    char field_00[23];
    uint8_t unk_17[1];
};
struct __attribute__((packed)) Rdata_008B55C4 {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_008B55D0 {
    char field_00[18];
    uint8_t unk_12[2];
};
struct __attribute__((packed)) Rdata_008B55E4 {
    char field_00[17];
    uint8_t unk_11[3];
};
struct __attribute__((packed)) Rdata_008B55F8 {
    char field_00[23];
    uint8_t unk_17[1];
};
struct __attribute__((packed)) Rdata_008B5610 {
    char field_00[19];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_008B5624 {
    char field_00[18];
    uint8_t unk_12[2];
};
using Rdata_008B5638 = char[16];
struct __attribute__((packed)) Rdata_008B5648 {
    char field_00[22];
    uint8_t unk_16[2];
};
struct __attribute__((packed)) Rdata_008B5660 {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_008B566C {
    char field_00[13];
    uint8_t unk_0D[3];
};
using Rdata_008B567C = char[12];
struct __attribute__((packed)) Rdata_008B5688 {
    char field_00[19];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_008B569C {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_008B57A4 {
    char field_00[17];
    uint8_t unk_11[3];
};
struct __attribute__((packed)) Rdata_008B57B8 {
    char field_00[14];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_008B57C8 {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_008B57D0 {
    char field_00[10];
    uint8_t unk_0A[2];
};
using Rdata_008B57DC = char[12];
struct __attribute__((packed)) Rdata_008B57E8 {
    char field_00[6];
    uint8_t unk_06[2];
};
using Rdata_008B57F0 = char[20];
struct __attribute__((packed)) Rdata_008B5804 {
    char field_00[19];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_008B5818 {
    char field_00[17];
    uint8_t unk_11[3];
};
using Rdata_008B582C = char[16];
struct __attribute__((packed)) Rdata_008B583C {
    char field_00[18];
    uint8_t unk_12[2];
};
struct __attribute__((packed)) Rdata_008B5850 {
    char field_00[19];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_008B5864 {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_008B586C {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_008B58B8 {
    char field_00[18];
    uint8_t field_12;
    uint8_t field_13;
};
struct __attribute__((packed)) Rdata_008B58CC {
    char field_00[14];
    uint8_t field_0E;
    uint8_t field_0F;
};
struct __attribute__((packed)) Rdata_008B58DC {
    char field_00[17];
    uint8_t field_11;
    uint8_t field_12;
    uint8_t field_13;
};
struct __attribute__((packed)) Rdata_008B58F0 {
    char field_00[14];
    uint8_t field_0E;
    uint8_t field_0F;
};
struct __attribute__((packed)) Rdata_008B5900 {
    char field_00[14];
    uint8_t field_0E;
    uint8_t field_0F;
};
struct __attribute__((packed)) Rdata_008B5910 {
    char field_00[11];
    uint8_t field_0B;
};
struct __attribute__((packed)) Rdata_008B591C {
    char field_00[15];
    uint8_t field_0F;
};
struct __attribute__((packed)) Rdata_008B592C {
    char field_00[14];
    uint8_t field_0E;
    uint8_t field_0F;
};
struct __attribute__((packed)) Rdata_008B593C {
    char field_00[13];
    uint8_t field_0D;
    uint8_t field_0E;
    uint8_t field_0F;
};
struct __attribute__((packed)) Rdata_008B594C {
    char field_00[15];
    uint8_t field_0F;
};
struct __attribute__((packed)) Rdata_008B595C {
    char field_00[15];
    uint8_t field_0F;
};
struct __attribute__((packed)) Rdata_008B596C {
    char field_00[15];
    uint8_t field_0F;
};
struct __attribute__((packed)) Rdata_008B597C {
    char field_00[15];
    uint8_t field_0F;
};
struct __attribute__((packed)) Rdata_008B598C {
    char field_00[15];
    uint8_t field_0F;
};
struct __attribute__((packed)) Rdata_008B599C {
    char field_00[15];
    uint8_t field_0F;
};
struct __attribute__((packed)) Rdata_008B59AC {
    char field_00[13];
    uint8_t field_0D;
    uint8_t field_0E;
    uint8_t field_0F;
};
struct __attribute__((packed)) Rdata_008B59BC {
    char field_00[13];
    uint8_t field_0D;
    uint8_t field_0E;
    uint8_t field_0F;
};
struct __attribute__((packed)) Rdata_008B59CC {
    char field_00[13];
    uint8_t field_0D;
    uint8_t field_0E;
    uint8_t field_0F;
};
using Rdata_008B59DC = char[12];
using Rdata_008B59E8 = char[12];
struct __attribute__((packed)) Rdata_008B59F4 {
    char field_00[12];
    uint8_t field_0C;
    uint8_t field_0D;
    uint8_t field_0E;
    uint8_t field_0F;
    uint8_t field_10;
    uint8_t field_11;
    uint8_t field_12;
    uint8_t field_13;
    uint8_t field_14;
    uint8_t field_15;
    uint8_t field_16;
    uint8_t field_17;
};
struct __attribute__((packed)) Rdata_008B5E00 {
    char field_00[10];
    uint8_t field_0A;
    uint8_t field_0B;
};
struct __attribute__((packed)) Rdata_008B5E0C {
    char field_00[7];
    uint8_t field_07;
};
struct __attribute__((packed)) Rdata_008B5E14 {
    char field_00[9];
    uint8_t field_09;
    uint8_t field_0A;
    uint8_t field_0B;
};
struct __attribute__((packed)) Rdata_008B5E20 {
    char field_00[9];
    uint8_t field_09;
    uint8_t field_0A;
    uint8_t field_0B;
};
struct __attribute__((packed)) Rdata_008B5E2C {
    char field_00[10];
    uint8_t field_0A;
    uint8_t field_0B;
};
struct __attribute__((packed)) Rdata_008B5E38 {
    char field_00[10];
    uint8_t field_0A;
    uint8_t field_0B;
};
struct __attribute__((packed)) Rdata_008B5E44 {
    char field_00[9];
    uint8_t field_09;
    uint8_t field_0A;
    uint8_t field_0B;
};
using Rdata_008B5E50 = char[8];
using Rdata_008B5E58 = char[8];
struct __attribute__((packed)) Rdata_008B5E60 {
    char field_00[9];
    uint8_t field_09;
    uint8_t field_0A;
    uint8_t field_0B;
    uint8_t field_0C;
    uint8_t field_0D;
    uint8_t field_0E;
    uint8_t field_0F;
    uint8_t field_10;
    uint8_t field_11;
    uint8_t field_12;
    uint8_t field_13;
    uint8_t field_14;
    uint8_t field_15;
    uint8_t field_16;
    uint8_t field_17;
    uint8_t field_18;
    uint8_t field_19;
    uint8_t field_1A;
    uint8_t field_1B;
    uint8_t field_1C;
    uint8_t field_1D;
    uint8_t field_1E;
    uint8_t field_1F;
    uint8_t field_20;
    uint8_t field_21;
    uint8_t field_22;
    uint8_t field_23;
    uint8_t field_24;
    uint8_t field_25;
    uint8_t field_26;
    uint8_t field_27;
};
struct __attribute__((packed)) Group_008DF384 {
    uint8_t removed_00[4];  // с 0x008DF384: снято 36 байт (removed.txt)
};
struct __attribute__((packed)) Group_008DF438 {
    uint8_t removed_00[4];  // с 0x008DF438: снято 196 байт (removed.txt)
};
extern NFS_COPY_READONLY float rdata_00890EC4 __asm__("rdata_00890EC4");
extern NFS_COPY_READONLY Rdata_00894AC8 rdata_00894AC8 __asm__("rdata_00894AC8");
extern NFS_COPY_READONLY Rdata_00895408 rdata_00895408 __asm__("rdata_00895408");
extern NFS_COPY_READONLY Rdata_008A9330 rdata_008A9330 __asm__("rdata_008A9330");
extern NFS_COPY_READONLY float rdata_008A9348 __asm__("rdata_008A9348");
extern NFS_COPY_READONLY float rdata_008A9394 __asm__("rdata_008A9394");
extern NFS_COPY_READONLY Rdata_008A93DC rdata_008A93DC __asm__("rdata_008A93DC");
extern NFS_COPY_READONLY float rdata_008A94B4 __asm__("rdata_008A94B4");
extern NFS_COPY_READONLY Rdata_008A94B8 rdata_008A94B8 __asm__("rdata_008A94B8");
extern NFS_COPY_READONLY Rdata_008A9504 rdata_008A9504 __asm__("rdata_008A9504");
extern NFS_COPY_READONLY Rdata_008A9770 rdata_008A9770 __asm__("rdata_008A9770");
extern NFS_COPY_READONLY Rdata_008A98D0 rdata_008A98D0 __asm__("rdata_008A98D0");
extern NFS_COPY_READONLY Rdata_008A9950 rdata_008A9950 __asm__("rdata_008A9950");
extern NFS_COPY_READONLY float rdata_008A9A20 __asm__("rdata_008A9A20");
extern NFS_COPY_READONLY Rdata_008A9A24 rdata_008A9A24 __asm__("rdata_008A9A24");
extern NFS_COPY_READONLY float rdata_008A9A74 __asm__("rdata_008A9A74");
extern NFS_COPY_READONLY Rdata_008A9A78 rdata_008A9A78 __asm__("rdata_008A9A78");
extern NFS_COPY_READONLY Rdata_008A9CB8 rdata_008A9CB8 __asm__("rdata_008A9CB8");
extern NFS_COPY_READONLY Rdata_008AA24C rdata_008AA24C __asm__("rdata_008AA24C");
extern NFS_COPY_READONLY Rdata_008AA25C rdata_008AA25C __asm__("rdata_008AA25C");
extern NFS_COPY_READONLY Rdata_008AA26C rdata_008AA26C __asm__("rdata_008AA26C");
extern NFS_COPY_READONLY Rdata_008AA288 rdata_008AA288 __asm__("rdata_008AA288");
extern NFS_COPY_READONLY Rdata_008AA298 rdata_008AA298 __asm__("rdata_008AA298");
extern NFS_COPY_READONLY Rdata_008AA2A4 rdata_008AA2A4 __asm__("rdata_008AA2A4");
extern NFS_COPY_READONLY Rdata_008AA2B0 rdata_008AA2B0 __asm__("rdata_008AA2B0");
extern NFS_COPY_READONLY Rdata_008AA2C0 rdata_008AA2C0 __asm__("rdata_008AA2C0");
extern NFS_COPY_READONLY Rdata_008AA7FC rdata_008AA7FC __asm__("rdata_008AA7FC");
extern NFS_COPY_READONLY Rdata_008AA808 rdata_008AA808 __asm__("rdata_008AA808");
extern NFS_COPY_READONLY Rdata_008AA810 rdata_008AA810 __asm__("rdata_008AA810");
extern NFS_COPY_READONLY Rdata_008AA828 rdata_008AA828 __asm__("rdata_008AA828");
extern NFS_COPY_READONLY Rdata_008AA940 rdata_008AA940 __asm__("rdata_008AA940");
extern NFS_COPY_READONLY float rdata_008AABD4 __asm__("rdata_008AABD4");
extern NFS_COPY_READONLY float rdata_008AAC18 __asm__("rdata_008AAC18");
extern NFS_COPY_READONLY Rdata_008AAC40 rdata_008AAC40 __asm__("rdata_008AAC40");
extern NFS_COPY_READONLY Rdata_008AAC54 rdata_008AAC54 __asm__("rdata_008AAC54");
extern NFS_COPY_READONLY Rdata_008AAC64 rdata_008AAC64 __asm__("rdata_008AAC64");
extern NFS_COPY_READONLY float rdata_008AAC70 __asm__("rdata_008AAC70");
extern NFS_COPY_READONLY Rdata_008AAC78 rdata_008AAC78 __asm__("rdata_008AAC78");
extern NFS_COPY_READONLY float rdata_008AAC80 __asm__("rdata_008AAC80");
extern NFS_COPY_READONLY Rdata_008AAC84 rdata_008AAC84 __asm__("rdata_008AAC84");
extern NFS_COPY_READONLY Rdata_008AAC8C rdata_008AAC8C __asm__("rdata_008AAC8C");
extern NFS_COPY_READONLY Rdata_008AAC94 rdata_008AAC94 __asm__("rdata_008AAC94");
extern NFS_COPY_READONLY Rdata_008AAC9C rdata_008AAC9C __asm__("rdata_008AAC9C");
extern NFS_COPY_READONLY Rdata_008AACC8 rdata_008AACC8 __asm__("rdata_008AACC8");
extern NFS_COPY_READONLY Rdata_008AACDC rdata_008AACDC __asm__("rdata_008AACDC");
extern NFS_COPY_READONLY Rdata_008AACEC rdata_008AACEC __asm__("rdata_008AACEC");
extern NFS_COPY_READONLY Rdata_008AAD28 rdata_008AAD28 __asm__("rdata_008AAD28");
extern NFS_COPY_READONLY Rdata_008AAD30 rdata_008AAD30 __asm__("rdata_008AAD30");
extern NFS_COPY_READONLY float rdata_008AAD94 __asm__("rdata_008AAD94");
extern NFS_COPY_READONLY Rdata_008AAD98 rdata_008AAD98 __asm__("rdata_008AAD98");
extern NFS_COPY_READONLY Rdata_008AADA8 rdata_008AADA8 __asm__("rdata_008AADA8");
extern NFS_COPY_READONLY Rdata_008AADC0 rdata_008AADC0 __asm__("rdata_008AADC0");
extern NFS_COPY_READONLY float rdata_008AADE8 __asm__("rdata_008AADE8");
extern NFS_COPY_READONLY Rdata_008AAE24 rdata_008AAE24 __asm__("rdata_008AAE24");
extern NFS_COPY_READONLY Rdata_008AAE44 rdata_008AAE44 __asm__("rdata_008AAE44");
extern NFS_COPY_READONLY float rdata_008AAE5C __asm__("rdata_008AAE5C");
extern NFS_COPY_READONLY Rdata_008AAE98 rdata_008AAE98 __asm__("rdata_008AAE98");
extern NFS_COPY_READONLY Rdata_008AAF88 rdata_008AAF88 __asm__("rdata_008AAF88");
extern NFS_COPY_READONLY Rdata_008AB148 rdata_008AB148 __asm__("rdata_008AB148");
extern NFS_COPY_READONLY Rdata_008AB180 rdata_008AB180 __asm__("rdata_008AB180");
extern NFS_COPY_READONLY Rdata_008AB1C8 rdata_008AB1C8 __asm__("rdata_008AB1C8");
extern NFS_COPY_READONLY float rdata_008AB240 __asm__("rdata_008AB240");
extern NFS_COPY_READONLY float rdata_008AB244 __asm__("rdata_008AB244");
extern NFS_COPY_READONLY Rdata_008AB364 rdata_008AB364 __asm__("rdata_008AB364");
extern NFS_COPY_READONLY Rdata_008AB3A0 rdata_008AB3A0 __asm__("rdata_008AB3A0");
extern NFS_COPY_READONLY Rdata_008AB3B8 rdata_008AB3B8 __asm__("rdata_008AB3B8");
extern NFS_COPY_READONLY Rdata_008AB408 rdata_008AB408 __asm__("rdata_008AB408");
extern NFS_COPY_READONLY Rdata_008AB458 rdata_008AB458 __asm__("rdata_008AB458");
extern NFS_COPY_READONLY Rdata_008AB4A8 rdata_008AB4A8 __asm__("rdata_008AB4A8");
extern NFS_COPY_READONLY Rdata_008AB4F8 rdata_008AB4F8 __asm__("rdata_008AB4F8");
extern NFS_COPY_READONLY Rdata_008AB548 rdata_008AB548 __asm__("rdata_008AB548");
extern NFS_COPY_READONLY float rdata_008AB588 __asm__("rdata_008AB588");
extern NFS_COPY_READONLY float rdata_008AB58C __asm__("rdata_008AB58C");
extern NFS_COPY_READONLY Rdata_008AB590 rdata_008AB590 __asm__("rdata_008AB590");
extern NFS_COPY_READONLY float rdata_008AB68C __asm__("rdata_008AB68C");
extern NFS_COPY_READONLY float rdata_008AB690 __asm__("rdata_008AB690");
extern NFS_COPY_READONLY float rdata_008AB694 __asm__("rdata_008AB694");
extern NFS_COPY_READONLY Rdata_008AB6A0 rdata_008AB6A0 __asm__("rdata_008AB6A0");
extern NFS_COPY_READONLY Rdata_008AB890 rdata_008AB890 __asm__("rdata_008AB890");
extern NFS_COPY_READONLY float rdata_008AB8E0 __asm__("rdata_008AB8E0");
extern NFS_COPY_READONLY float rdata_008AB8E4 __asm__("rdata_008AB8E4");
extern NFS_COPY_READONLY float rdata_008AB8E8 __asm__("rdata_008AB8E8");
extern NFS_COPY_READONLY Rdata_008AB8EC rdata_008AB8EC __asm__("rdata_008AB8EC");
extern NFS_COPY_READONLY Rdata_008AB8F8 rdata_008AB8F8 __asm__("rdata_008AB8F8");
extern NFS_COPY_READONLY Rdata_008ABA04 rdata_008ABA04 __asm__("rdata_008ABA04");
extern NFS_COPY_READONLY Rdata_008ABA10 rdata_008ABA10 __asm__("rdata_008ABA10");
extern NFS_COPY_READONLY Rdata_008ABAC0 rdata_008ABAC0 __asm__("rdata_008ABAC0");
extern NFS_COPY_READONLY float rdata_008ABB74 __asm__("rdata_008ABB74");
extern NFS_COPY_READONLY float rdata_008ABB78 __asm__("rdata_008ABB78");
extern NFS_COPY_READONLY float rdata_008ABB7C __asm__("rdata_008ABB7C");
extern NFS_COPY_READONLY Rdata_008ABB80 rdata_008ABB80 __asm__("rdata_008ABB80");
extern NFS_COPY_READONLY Rdata_008ABCD8 rdata_008ABCD8 __asm__("rdata_008ABCD8");
extern NFS_COPY_READONLY Rdata_008ABCE0 rdata_008ABCE0 __asm__("rdata_008ABCE0");
extern NFS_COPY_READONLY float rdata_008ABE6C __asm__("rdata_008ABE6C");
extern NFS_COPY_READONLY float rdata_008ABE70 __asm__("rdata_008ABE70");
extern NFS_COPY_READONLY Rdata_008ABE74 rdata_008ABE74 __asm__("rdata_008ABE74");
extern NFS_COPY_READONLY Rdata_008ABEA8 rdata_008ABEA8 __asm__("rdata_008ABEA8");
extern NFS_COPY_READONLY Rdata_008ABF20 rdata_008ABF20 __asm__("rdata_008ABF20");
extern NFS_COPY_READONLY float rdata_008ABF30 __asm__("rdata_008ABF30");
extern NFS_COPY_READONLY Rdata_008AC2C0 rdata_008AC2C0 __asm__("rdata_008AC2C0");
extern NFS_COPY_READONLY Rdata_008AC938 rdata_008AC938 __asm__("rdata_008AC938");
extern NFS_COPY_READONLY Rdata_008ACA48 rdata_008ACA48 __asm__("rdata_008ACA48");
extern NFS_COPY_READONLY Rdata_008ACBA8 rdata_008ACBA8 __asm__("rdata_008ACBA8");
extern NFS_COPY_READONLY Rdata_008ACC0C rdata_008ACC0C __asm__("rdata_008ACC0C");
extern NFS_COPY_READONLY Rdata_008ACC80 rdata_008ACC80 __asm__("rdata_008ACC80");
extern NFS_COPY_READONLY Rdata_008ACDE0 rdata_008ACDE0 __asm__("rdata_008ACDE0");
extern NFS_COPY_READONLY Rdata_008AD008 rdata_008AD008 __asm__("rdata_008AD008");
extern NFS_COPY_READONLY Rdata_008AD230 rdata_008AD230 __asm__("rdata_008AD230");
extern NFS_COPY_READONLY Rdata_008AD488 rdata_008AD488 __asm__("rdata_008AD488");
extern NFS_COPY_READONLY Rdata_008AD578 rdata_008AD578 __asm__("rdata_008AD578");
extern NFS_COPY_READONLY Rdata_008AD648 rdata_008AD648 __asm__("rdata_008AD648");
extern NFS_COPY_READONLY Rdata_008AD658 rdata_008AD658 __asm__("rdata_008AD658");
extern NFS_COPY_READONLY Rdata_008AD6DC rdata_008AD6DC __asm__("rdata_008AD6DC");
extern NFS_COPY_READONLY Rdata_008AD6E8 rdata_008AD6E8 __asm__("rdata_008AD6E8");
extern NFS_COPY_READONLY Rdata_008AD778 rdata_008AD778 __asm__("rdata_008AD778");
extern NFS_COPY_READONLY Rdata_008AD798 rdata_008AD798 __asm__("rdata_008AD798");
extern NFS_COPY_READONLY Rdata_008B3028 rdata_008B3028 __asm__("rdata_008B3028");
extern NFS_COPY_READONLY Rdata_008B304C rdata_008B304C __asm__("rdata_008B304C");
extern NFS_COPY_READONLY Rdata_008B3074 rdata_008B3074 __asm__("rdata_008B3074");
extern NFS_COPY_READONLY Rdata_008B3090 rdata_008B3090 __asm__("rdata_008B3090");
extern NFS_COPY_READONLY Rdata_008B30B4 rdata_008B30B4 __asm__("rdata_008B30B4");
extern NFS_COPY_READONLY Rdata_008B30D0 rdata_008B30D0 __asm__("rdata_008B30D0");
extern NFS_COPY_READONLY Rdata_008B30E8 rdata_008B30E8 __asm__("rdata_008B30E8");
extern NFS_COPY_READONLY Rdata_008B3110 rdata_008B3110 __asm__("rdata_008B3110");
extern NFS_COPY_READONLY Rdata_008B3134 rdata_008B3134 __asm__("rdata_008B3134");
extern NFS_COPY_READONLY Rdata_008B3154 rdata_008B3154 __asm__("rdata_008B3154");
extern NFS_COPY_READONLY Rdata_008B317C rdata_008B317C __asm__("rdata_008B317C");
extern NFS_COPY_READONLY Rdata_008B31AC rdata_008B31AC __asm__("rdata_008B31AC");
extern NFS_COPY_READONLY Rdata_008B31D4 rdata_008B31D4 __asm__("rdata_008B31D4");
extern NFS_COPY_READONLY Rdata_008B31F8 rdata_008B31F8 __asm__("rdata_008B31F8");
extern NFS_COPY_READONLY Rdata_008B321C rdata_008B321C __asm__("rdata_008B321C");
extern NFS_COPY_READONLY Rdata_008B3244 rdata_008B3244 __asm__("rdata_008B3244");
extern NFS_COPY_READONLY Rdata_008B326C rdata_008B326C __asm__("rdata_008B326C");
extern NFS_COPY_READONLY Rdata_008B3298 rdata_008B3298 __asm__("rdata_008B3298");
extern NFS_COPY_READONLY Rdata_008B32B8 rdata_008B32B8 __asm__("rdata_008B32B8");
extern NFS_COPY_READONLY Rdata_008B32E0 rdata_008B32E0 __asm__("rdata_008B32E0");
extern NFS_COPY_READONLY Rdata_008B3308 rdata_008B3308 __asm__("rdata_008B3308");
extern NFS_COPY_READONLY Rdata_008B3334 rdata_008B3334 __asm__("rdata_008B3334");
extern NFS_COPY_READONLY Rdata_008B3354 rdata_008B3354 __asm__("rdata_008B3354");
extern NFS_COPY_READONLY Rdata_008B337C rdata_008B337C __asm__("rdata_008B337C");
extern NFS_COPY_READONLY Rdata_008B339C rdata_008B339C __asm__("rdata_008B339C");
extern NFS_COPY_READONLY Rdata_008B33BC rdata_008B33BC __asm__("rdata_008B33BC");
extern NFS_COPY_READONLY Rdata_008B33DC rdata_008B33DC __asm__("rdata_008B33DC");
extern NFS_COPY_READONLY Rdata_008B33FC rdata_008B33FC __asm__("rdata_008B33FC");
extern NFS_COPY_READONLY Rdata_008B3420 rdata_008B3420 __asm__("rdata_008B3420");
extern NFS_COPY_READONLY Rdata_008B3444 rdata_008B3444 __asm__("rdata_008B3444");
extern NFS_COPY_READONLY Rdata_008B346C rdata_008B346C __asm__("rdata_008B346C");
extern NFS_COPY_READONLY Rdata_008B3494 rdata_008B3494 __asm__("rdata_008B3494");
extern NFS_COPY_READONLY Rdata_008B34BC rdata_008B34BC __asm__("rdata_008B34BC");
extern NFS_COPY_READONLY Rdata_008B34E4 rdata_008B34E4 __asm__("rdata_008B34E4");
extern NFS_COPY_READONLY Rdata_008B3510 rdata_008B3510 __asm__("rdata_008B3510");
extern NFS_COPY_READONLY Rdata_008B3530 rdata_008B3530 __asm__("rdata_008B3530");
extern NFS_COPY_READONLY Rdata_008B3554 rdata_008B3554 __asm__("rdata_008B3554");
extern NFS_COPY_READONLY Rdata_008B357C rdata_008B357C __asm__("rdata_008B357C");
extern NFS_COPY_READONLY Rdata_008B35A0 rdata_008B35A0 __asm__("rdata_008B35A0");
extern NFS_COPY_READONLY Rdata_008B35C4 rdata_008B35C4 __asm__("rdata_008B35C4");
extern NFS_COPY_READONLY Rdata_008B35E8 rdata_008B35E8 __asm__("rdata_008B35E8");
extern NFS_COPY_READONLY Rdata_008B3610 rdata_008B3610 __asm__("rdata_008B3610");
extern NFS_COPY_READONLY Rdata_008B3638 rdata_008B3638 __asm__("rdata_008B3638");
extern NFS_COPY_READONLY Rdata_008B3654 rdata_008B3654 __asm__("rdata_008B3654");
extern NFS_COPY_READONLY Rdata_008B3670 rdata_008B3670 __asm__("rdata_008B3670");
extern NFS_COPY_READONLY Rdata_008B3694 rdata_008B3694 __asm__("rdata_008B3694");
extern NFS_COPY_READONLY Rdata_008B36B8 rdata_008B36B8 __asm__("rdata_008B36B8");
extern NFS_COPY_READONLY Rdata_008B36D8 rdata_008B36D8 __asm__("rdata_008B36D8");
extern NFS_COPY_READONLY Rdata_008B36F8 rdata_008B36F8 __asm__("rdata_008B36F8");
extern NFS_COPY_READONLY Rdata_008B371C rdata_008B371C __asm__("rdata_008B371C");
extern NFS_COPY_READONLY Rdata_008B3740 rdata_008B3740 __asm__("rdata_008B3740");
extern NFS_COPY_READONLY Rdata_008B3760 rdata_008B3760 __asm__("rdata_008B3760");
extern NFS_COPY_READONLY Rdata_008B3768 rdata_008B3768 __asm__("rdata_008B3768");
extern NFS_COPY_READONLY uint32_t rdata_008B377C __asm__("rdata_008B377C");
extern NFS_COPY_READONLY Rdata_008B3780 rdata_008B3780 __asm__("rdata_008B3780");
extern NFS_COPY_READONLY Rdata_008B3798 rdata_008B3798 __asm__("rdata_008B3798");
extern NFS_COPY_READONLY Rdata_008B37AC rdata_008B37AC __asm__("rdata_008B37AC");
extern NFS_COPY_READONLY Rdata_008B37C0 rdata_008B37C0 __asm__("rdata_008B37C0");
extern NFS_COPY_READONLY Rdata_008B37CC rdata_008B37CC __asm__("rdata_008B37CC");
extern NFS_COPY_READONLY Rdata_008B37D8 rdata_008B37D8 __asm__("rdata_008B37D8");
extern NFS_COPY_READONLY Rdata_008B37F4 rdata_008B37F4 __asm__("rdata_008B37F4");
extern NFS_COPY_READONLY Rdata_008B3810 rdata_008B3810 __asm__("rdata_008B3810");
extern NFS_COPY_READONLY Rdata_008B382C rdata_008B382C __asm__("rdata_008B382C");
extern NFS_COPY_READONLY Rdata_008B3848 rdata_008B3848 __asm__("rdata_008B3848");
extern NFS_COPY_READONLY Rdata_008B3864 rdata_008B3864 __asm__("rdata_008B3864");
extern NFS_COPY_READONLY Rdata_008B3880 rdata_008B3880 __asm__("rdata_008B3880");
extern NFS_COPY_READONLY Rdata_008B389C rdata_008B389C __asm__("rdata_008B389C");
extern NFS_COPY_READONLY Rdata_008B38B8 rdata_008B38B8 __asm__("rdata_008B38B8");
extern NFS_COPY_READONLY Rdata_008B38D0 rdata_008B38D0 __asm__("rdata_008B38D0");
extern NFS_COPY_READONLY Rdata_008B38E8 rdata_008B38E8 __asm__("rdata_008B38E8");
extern NFS_COPY_READONLY Rdata_008B3900 rdata_008B3900 __asm__("rdata_008B3900");
extern NFS_COPY_READONLY Rdata_008B3918 rdata_008B3918 __asm__("rdata_008B3918");
extern NFS_COPY_READONLY Rdata_008B3930 rdata_008B3930 __asm__("rdata_008B3930");
extern NFS_COPY_READONLY Rdata_008B3948 rdata_008B3948 __asm__("rdata_008B3948");
extern NFS_COPY_READONLY Rdata_008B3960 rdata_008B3960 __asm__("rdata_008B3960");
extern NFS_COPY_READONLY Rdata_008B3978 rdata_008B3978 __asm__("rdata_008B3978");
extern NFS_COPY_READONLY Rdata_008B3990 rdata_008B3990 __asm__("rdata_008B3990");
extern NFS_COPY_READONLY Rdata_008B39A8 rdata_008B39A8 __asm__("rdata_008B39A8");
extern NFS_COPY_READONLY Rdata_008B39C0 rdata_008B39C0 __asm__("rdata_008B39C0");
extern NFS_COPY_READONLY Rdata_008B39D8 rdata_008B39D8 __asm__("rdata_008B39D8");
extern NFS_COPY_READONLY Rdata_008B39F0 rdata_008B39F0 __asm__("rdata_008B39F0");
extern NFS_COPY_READONLY Rdata_008B3A08 rdata_008B3A08 __asm__("rdata_008B3A08");
extern NFS_COPY_READONLY Rdata_008B3A20 rdata_008B3A20 __asm__("rdata_008B3A20");
extern NFS_COPY_READONLY Rdata_008B3A38 rdata_008B3A38 __asm__("rdata_008B3A38");
extern NFS_COPY_READONLY Rdata_008B3A50 rdata_008B3A50 __asm__("rdata_008B3A50");
extern NFS_COPY_READONLY Rdata_008B3A68 rdata_008B3A68 __asm__("rdata_008B3A68");
extern NFS_COPY_READONLY Rdata_008B3A80 rdata_008B3A80 __asm__("rdata_008B3A80");
extern NFS_COPY_READONLY Rdata_008B3A98 rdata_008B3A98 __asm__("rdata_008B3A98");
extern NFS_COPY_READONLY Rdata_008B3AB0 rdata_008B3AB0 __asm__("rdata_008B3AB0");
extern NFS_COPY_READONLY Rdata_008B3AC8 rdata_008B3AC8 __asm__("rdata_008B3AC8");
extern NFS_COPY_READONLY Rdata_008B3AE0 rdata_008B3AE0 __asm__("rdata_008B3AE0");
extern NFS_COPY_READONLY Rdata_008B3AF8 rdata_008B3AF8 __asm__("rdata_008B3AF8");
extern NFS_COPY_READONLY Rdata_008B3B10 rdata_008B3B10 __asm__("rdata_008B3B10");
extern NFS_COPY_READONLY Rdata_008B3B28 rdata_008B3B28 __asm__("rdata_008B3B28");
extern NFS_COPY_READONLY Rdata_008B3B40 rdata_008B3B40 __asm__("rdata_008B3B40");
extern NFS_COPY_READONLY Rdata_008B3B58 rdata_008B3B58 __asm__("rdata_008B3B58");
extern NFS_COPY_READONLY Rdata_008B3B70 rdata_008B3B70 __asm__("rdata_008B3B70");
extern NFS_COPY_READONLY Rdata_008B3B88 rdata_008B3B88 __asm__("rdata_008B3B88");
extern NFS_COPY_READONLY Rdata_008B3BA0 rdata_008B3BA0 __asm__("rdata_008B3BA0");
extern NFS_COPY_READONLY Rdata_008B3BB8 rdata_008B3BB8 __asm__("rdata_008B3BB8");
extern NFS_COPY_READONLY Rdata_008B3BD0 rdata_008B3BD0 __asm__("rdata_008B3BD0");
extern NFS_COPY_READONLY Rdata_008B3BE8 rdata_008B3BE8 __asm__("rdata_008B3BE8");
extern NFS_COPY_READONLY Rdata_008B3C00 rdata_008B3C00 __asm__("rdata_008B3C00");
extern NFS_COPY_READONLY Rdata_008B3C18 rdata_008B3C18 __asm__("rdata_008B3C18");
extern NFS_COPY_READONLY Rdata_008B3C30 rdata_008B3C30 __asm__("rdata_008B3C30");
extern NFS_COPY_READONLY Rdata_008B3C48 rdata_008B3C48 __asm__("rdata_008B3C48");
extern NFS_COPY_READONLY Rdata_008B3C60 rdata_008B3C60 __asm__("rdata_008B3C60");
extern NFS_COPY_READONLY Rdata_008B3C78 rdata_008B3C78 __asm__("rdata_008B3C78");
extern NFS_COPY_READONLY Rdata_008B3C88 rdata_008B3C88 __asm__("rdata_008B3C88");
extern NFS_COPY_READONLY Rdata_008B3C98 rdata_008B3C98 __asm__("rdata_008B3C98");
extern NFS_COPY_READONLY Rdata_008B3CA8 rdata_008B3CA8 __asm__("rdata_008B3CA8");
extern NFS_COPY_READONLY Rdata_008B3CB8 rdata_008B3CB8 __asm__("rdata_008B3CB8");
extern NFS_COPY_READONLY Rdata_008B3CC4 rdata_008B3CC4 __asm__("rdata_008B3CC4");
extern NFS_COPY_READONLY Rdata_008B3CD4 rdata_008B3CD4 __asm__("rdata_008B3CD4");
extern NFS_COPY_READONLY Rdata_008B3CE0 rdata_008B3CE0 __asm__("rdata_008B3CE0");
extern NFS_COPY_READONLY Rdata_008B3D00 rdata_008B3D00 __asm__("rdata_008B3D00");
extern NFS_COPY_READONLY Rdata_008B3D20 rdata_008B3D20 __asm__("rdata_008B3D20");
extern NFS_COPY_READONLY Rdata_008B3D40 rdata_008B3D40 __asm__("rdata_008B3D40");
extern NFS_COPY_READONLY Rdata_008B3D5C rdata_008B3D5C __asm__("rdata_008B3D5C");
extern NFS_COPY_READONLY Rdata_008B3D7C rdata_008B3D7C __asm__("rdata_008B3D7C");
extern NFS_COPY_READONLY Rdata_008B3D9C rdata_008B3D9C __asm__("rdata_008B3D9C");
extern NFS_COPY_READONLY Rdata_008B3DAC rdata_008B3DAC __asm__("rdata_008B3DAC");
extern NFS_COPY_READONLY Rdata_008B3DB4 rdata_008B3DB4 __asm__("rdata_008B3DB4");
extern NFS_COPY_READONLY Rdata_008B3DC0 rdata_008B3DC0 __asm__("rdata_008B3DC0");
extern NFS_COPY_READONLY Rdata_008B3DCC rdata_008B3DCC __asm__("rdata_008B3DCC");
extern NFS_COPY_READONLY Rdata_008B3DD8 rdata_008B3DD8 __asm__("rdata_008B3DD8");
extern NFS_COPY_READONLY Rdata_008B3DE4 rdata_008B3DE4 __asm__("rdata_008B3DE4");
extern NFS_COPY_READONLY Rdata_008B3DEC rdata_008B3DEC __asm__("rdata_008B3DEC");
extern NFS_COPY_READONLY Rdata_008B3DF4 rdata_008B3DF4 __asm__("rdata_008B3DF4");
extern NFS_COPY_READONLY Rdata_008B3E00 rdata_008B3E00 __asm__("rdata_008B3E00");
extern NFS_COPY_READONLY Rdata_008B3E0C rdata_008B3E0C __asm__("rdata_008B3E0C");
extern NFS_COPY_READONLY Rdata_008B3E18 rdata_008B3E18 __asm__("rdata_008B3E18");
extern NFS_COPY_READONLY Rdata_008B3E24 rdata_008B3E24 __asm__("rdata_008B3E24");
extern NFS_COPY_READONLY Rdata_008B3E30 rdata_008B3E30 __asm__("rdata_008B3E30");
extern NFS_COPY_READONLY Rdata_008B3E3C rdata_008B3E3C __asm__("rdata_008B3E3C");
extern NFS_COPY_READONLY Rdata_008B3E48 rdata_008B3E48 __asm__("rdata_008B3E48");
extern NFS_COPY_READONLY Rdata_008B3E54 rdata_008B3E54 __asm__("rdata_008B3E54");
extern NFS_COPY_READONLY Rdata_008B3E60 rdata_008B3E60 __asm__("rdata_008B3E60");
extern NFS_COPY_READONLY Rdata_008B3E6C rdata_008B3E6C __asm__("rdata_008B3E6C");
extern NFS_COPY_READONLY Rdata_008B3E80 rdata_008B3E80 __asm__("rdata_008B3E80");
extern NFS_COPY_READONLY Rdata_008B3E94 rdata_008B3E94 __asm__("rdata_008B3E94");
extern NFS_COPY_READONLY Rdata_008B3EA4 rdata_008B3EA4 __asm__("rdata_008B3EA4");
extern NFS_COPY_READONLY Rdata_008B3EB8 rdata_008B3EB8 __asm__("rdata_008B3EB8");
extern NFS_COPY_READONLY Rdata_008B3ECC rdata_008B3ECC __asm__("rdata_008B3ECC");
extern NFS_COPY_READONLY Rdata_008B3EDC rdata_008B3EDC __asm__("rdata_008B3EDC");
extern NFS_COPY_READONLY Rdata_008B3EF4 rdata_008B3EF4 __asm__("rdata_008B3EF4");
extern NFS_COPY_READONLY Rdata_008B3EFC rdata_008B3EFC __asm__("rdata_008B3EFC");
extern NFS_COPY_READONLY Rdata_008B3F04 rdata_008B3F04 __asm__("rdata_008B3F04");
extern NFS_COPY_READONLY Rdata_008B3F18 rdata_008B3F18 __asm__("rdata_008B3F18");
extern NFS_COPY_READONLY Rdata_008B3F30 rdata_008B3F30 __asm__("rdata_008B3F30");
extern NFS_COPY_READONLY Rdata_008B3F40 rdata_008B3F40 __asm__("rdata_008B3F40");
extern NFS_COPY_READONLY Rdata_008B3F58 rdata_008B3F58 __asm__("rdata_008B3F58");
extern NFS_COPY_READONLY Rdata_008B3F6C rdata_008B3F6C __asm__("rdata_008B3F6C");
extern NFS_COPY_READONLY Rdata_008B3F78 rdata_008B3F78 __asm__("rdata_008B3F78");
extern NFS_COPY_READONLY Rdata_008B3F8C rdata_008B3F8C __asm__("rdata_008B3F8C");
extern NFS_COPY_READONLY Rdata_008B3FA0 rdata_008B3FA0 __asm__("rdata_008B3FA0");
extern NFS_COPY_READONLY Rdata_008B3FAC rdata_008B3FAC __asm__("rdata_008B3FAC");
extern NFS_COPY_READONLY Rdata_008B3FC0 rdata_008B3FC0 __asm__("rdata_008B3FC0");
extern NFS_COPY_READONLY Rdata_008B3FD8 rdata_008B3FD8 __asm__("rdata_008B3FD8");
extern NFS_COPY_READONLY Rdata_008B3FE8 rdata_008B3FE8 __asm__("rdata_008B3FE8");
extern NFS_COPY_READONLY Rdata_008B4000 rdata_008B4000 __asm__("rdata_008B4000");
extern NFS_COPY_READONLY Rdata_008B4010 rdata_008B4010 __asm__("rdata_008B4010");
extern NFS_COPY_READONLY Rdata_008B401C rdata_008B401C __asm__("rdata_008B401C");
extern NFS_COPY_READONLY Rdata_008B402C rdata_008B402C __asm__("rdata_008B402C");
extern NFS_COPY_READONLY Rdata_008B4040 rdata_008B4040 __asm__("rdata_008B4040");
extern NFS_COPY_READONLY Rdata_008B4054 rdata_008B4054 __asm__("rdata_008B4054");
extern NFS_COPY_READONLY Rdata_008B4060 rdata_008B4060 __asm__("rdata_008B4060");
extern NFS_COPY_READONLY Rdata_008B4078 rdata_008B4078 __asm__("rdata_008B4078");
extern NFS_COPY_READONLY Rdata_008B408C rdata_008B408C __asm__("rdata_008B408C");
extern NFS_COPY_READONLY Rdata_008B40A8 rdata_008B40A8 __asm__("rdata_008B40A8");
extern NFS_COPY_READONLY Rdata_008B40C4 rdata_008B40C4 __asm__("rdata_008B40C4");
extern NFS_COPY_READONLY Rdata_008B40E0 rdata_008B40E0 __asm__("rdata_008B40E0");
extern NFS_COPY_READONLY Rdata_008B40F8 rdata_008B40F8 __asm__("rdata_008B40F8");
extern NFS_COPY_READONLY Rdata_008B410C rdata_008B410C __asm__("rdata_008B410C");
extern NFS_COPY_READONLY Rdata_008B411C rdata_008B411C __asm__("rdata_008B411C");
extern NFS_COPY_READONLY Rdata_008B4134 rdata_008B4134 __asm__("rdata_008B4134");
extern NFS_COPY_READONLY Rdata_008B4148 rdata_008B4148 __asm__("rdata_008B4148");
extern NFS_COPY_READONLY Rdata_008B415C rdata_008B415C __asm__("rdata_008B415C");
extern NFS_COPY_READONLY Rdata_008B4170 rdata_008B4170 __asm__("rdata_008B4170");
extern NFS_COPY_READONLY Rdata_008B417C rdata_008B417C __asm__("rdata_008B417C");
extern NFS_COPY_READONLY Rdata_008B4194 rdata_008B4194 __asm__("rdata_008B4194");
extern NFS_COPY_READONLY Rdata_008B41AC rdata_008B41AC __asm__("rdata_008B41AC");
extern NFS_COPY_READONLY Rdata_008B41C4 rdata_008B41C4 __asm__("rdata_008B41C4");
extern NFS_COPY_READONLY Rdata_008B41DC rdata_008B41DC __asm__("rdata_008B41DC");
extern NFS_COPY_READONLY Rdata_008B41F0 rdata_008B41F0 __asm__("rdata_008B41F0");
extern NFS_COPY_READONLY Rdata_008B4204 rdata_008B4204 __asm__("rdata_008B4204");
extern NFS_COPY_READONLY Rdata_008B4218 rdata_008B4218 __asm__("rdata_008B4218");
extern NFS_COPY_READONLY Rdata_008B4224 rdata_008B4224 __asm__("rdata_008B4224");
extern NFS_COPY_READONLY Rdata_008B4238 rdata_008B4238 __asm__("rdata_008B4238");
extern NFS_COPY_READONLY Rdata_008B48F4 rdata_008B48F4 __asm__("rdata_008B48F4");
extern NFS_COPY_READONLY Rdata_008B4944 rdata_008B4944 __asm__("rdata_008B4944");
extern NFS_COPY_READONLY Rdata_008B495C rdata_008B495C __asm__("rdata_008B495C");
extern NFS_COPY_READONLY Rdata_008B4974 rdata_008B4974 __asm__("rdata_008B4974");
extern NFS_COPY_READONLY Rdata_008B4984 rdata_008B4984 __asm__("rdata_008B4984");
extern NFS_COPY_READONLY Rdata_008B499C rdata_008B499C __asm__("rdata_008B499C");
extern NFS_COPY_READONLY Rdata_008B49B4 rdata_008B49B4 __asm__("rdata_008B49B4");
extern NFS_COPY_READONLY Rdata_008B49CC rdata_008B49CC __asm__("rdata_008B49CC");
extern NFS_COPY_READONLY Rdata_008B49E0 rdata_008B49E0 __asm__("rdata_008B49E0");
extern NFS_COPY_READONLY Rdata_008B49F4 rdata_008B49F4 __asm__("rdata_008B49F4");
extern NFS_COPY_READONLY Rdata_008B4A10 rdata_008B4A10 __asm__("rdata_008B4A10");
extern NFS_COPY_READONLY Rdata_008B4A2C rdata_008B4A2C __asm__("rdata_008B4A2C");
extern NFS_COPY_READONLY Rdata_008B4A48 rdata_008B4A48 __asm__("rdata_008B4A48");
extern NFS_COPY_READONLY Rdata_008B4BEC rdata_008B4BEC __asm__("rdata_008B4BEC");
extern NFS_COPY_READONLY Rdata_008B4BFC rdata_008B4BFC __asm__("rdata_008B4BFC");
extern NFS_COPY_READONLY Rdata_008B4C0C rdata_008B4C0C __asm__("rdata_008B4C0C");
extern NFS_COPY_READONLY Rdata_008B50B0 rdata_008B50B0 __asm__("rdata_008B50B0");
extern NFS_COPY_READONLY Rdata_008B54AC rdata_008B54AC __asm__("rdata_008B54AC");
extern NFS_COPY_READONLY Rdata_008B54C4 rdata_008B54C4 __asm__("rdata_008B54C4");
extern NFS_COPY_READONLY Rdata_008B54E0 rdata_008B54E0 __asm__("rdata_008B54E0");
extern NFS_COPY_READONLY Rdata_008B54F8 rdata_008B54F8 __asm__("rdata_008B54F8");
extern NFS_COPY_READONLY Rdata_008B5510 rdata_008B5510 __asm__("rdata_008B5510");
extern NFS_COPY_READONLY Rdata_008B5524 rdata_008B5524 __asm__("rdata_008B5524");
extern NFS_COPY_READONLY Rdata_008B5538 rdata_008B5538 __asm__("rdata_008B5538");
extern NFS_COPY_READONLY Rdata_008B5544 rdata_008B5544 __asm__("rdata_008B5544");
extern NFS_COPY_READONLY Rdata_008B5558 rdata_008B5558 __asm__("rdata_008B5558");
extern NFS_COPY_READONLY Rdata_008B5570 rdata_008B5570 __asm__("rdata_008B5570");
extern NFS_COPY_READONLY Rdata_008B5584 rdata_008B5584 __asm__("rdata_008B5584");
extern NFS_COPY_READONLY Rdata_008B5598 rdata_008B5598 __asm__("rdata_008B5598");
extern NFS_COPY_READONLY Rdata_008B55AC rdata_008B55AC __asm__("rdata_008B55AC");
extern NFS_COPY_READONLY Rdata_008B55C4 rdata_008B55C4 __asm__("rdata_008B55C4");
extern NFS_COPY_READONLY Rdata_008B55D0 rdata_008B55D0 __asm__("rdata_008B55D0");
extern NFS_COPY_READONLY Rdata_008B55E4 rdata_008B55E4 __asm__("rdata_008B55E4");
extern NFS_COPY_READONLY Rdata_008B55F8 rdata_008B55F8 __asm__("rdata_008B55F8");
extern NFS_COPY_READONLY Rdata_008B5610 rdata_008B5610 __asm__("rdata_008B5610");
extern NFS_COPY_READONLY Rdata_008B5624 rdata_008B5624 __asm__("rdata_008B5624");
extern NFS_COPY_READONLY Rdata_008B5638 rdata_008B5638 __asm__("rdata_008B5638");
extern NFS_COPY_READONLY Rdata_008B5648 rdata_008B5648 __asm__("rdata_008B5648");
extern NFS_COPY_READONLY Rdata_008B5660 rdata_008B5660 __asm__("rdata_008B5660");
extern NFS_COPY_READONLY Rdata_008B566C rdata_008B566C __asm__("rdata_008B566C");
extern NFS_COPY_READONLY Rdata_008B567C rdata_008B567C __asm__("rdata_008B567C");
extern NFS_COPY_READONLY Rdata_008B5688 rdata_008B5688 __asm__("rdata_008B5688");
extern NFS_COPY_READONLY Rdata_008B569C rdata_008B569C __asm__("rdata_008B569C");
extern NFS_COPY_READONLY Rdata_008B57A4 rdata_008B57A4 __asm__("rdata_008B57A4");
extern NFS_COPY_READONLY Rdata_008B57B8 rdata_008B57B8 __asm__("rdata_008B57B8");
extern NFS_COPY_READONLY Rdata_008B57C8 rdata_008B57C8 __asm__("rdata_008B57C8");
extern NFS_COPY_READONLY Rdata_008B57D0 rdata_008B57D0 __asm__("rdata_008B57D0");
extern NFS_COPY_READONLY Rdata_008B57DC rdata_008B57DC __asm__("rdata_008B57DC");
extern NFS_COPY_READONLY Rdata_008B57E8 rdata_008B57E8 __asm__("rdata_008B57E8");
extern NFS_COPY_READONLY Rdata_008B57F0 rdata_008B57F0 __asm__("rdata_008B57F0");
extern NFS_COPY_READONLY Rdata_008B5804 rdata_008B5804 __asm__("rdata_008B5804");
extern NFS_COPY_READONLY Rdata_008B5818 rdata_008B5818 __asm__("rdata_008B5818");
extern NFS_COPY_READONLY Rdata_008B582C rdata_008B582C __asm__("rdata_008B582C");
extern NFS_COPY_READONLY Rdata_008B583C rdata_008B583C __asm__("rdata_008B583C");
extern NFS_COPY_READONLY Rdata_008B5850 rdata_008B5850 __asm__("rdata_008B5850");
extern NFS_COPY_READONLY Rdata_008B5864 rdata_008B5864 __asm__("rdata_008B5864");
extern NFS_COPY_READONLY Rdata_008B586C rdata_008B586C __asm__("rdata_008B586C");
extern NFS_COPY_READONLY Rdata_008B58B8 rdata_008B58B8 __asm__("rdata_008B58B8");
extern NFS_COPY_READONLY Rdata_008B58CC rdata_008B58CC __asm__("rdata_008B58CC");
extern NFS_COPY_READONLY Rdata_008B58DC rdata_008B58DC __asm__("rdata_008B58DC");
extern NFS_COPY_READONLY Rdata_008B58F0 rdata_008B58F0 __asm__("rdata_008B58F0");
extern NFS_COPY_READONLY Rdata_008B5900 rdata_008B5900 __asm__("rdata_008B5900");
extern NFS_COPY_READONLY Rdata_008B5910 rdata_008B5910 __asm__("rdata_008B5910");
extern NFS_COPY_READONLY Rdata_008B591C rdata_008B591C __asm__("rdata_008B591C");
extern NFS_COPY_READONLY Rdata_008B592C rdata_008B592C __asm__("rdata_008B592C");
extern NFS_COPY_READONLY Rdata_008B593C rdata_008B593C __asm__("rdata_008B593C");
extern NFS_COPY_READONLY Rdata_008B594C rdata_008B594C __asm__("rdata_008B594C");
extern NFS_COPY_READONLY Rdata_008B595C rdata_008B595C __asm__("rdata_008B595C");
extern NFS_COPY_READONLY Rdata_008B596C rdata_008B596C __asm__("rdata_008B596C");
extern NFS_COPY_READONLY Rdata_008B597C rdata_008B597C __asm__("rdata_008B597C");
extern NFS_COPY_READONLY Rdata_008B598C rdata_008B598C __asm__("rdata_008B598C");
extern NFS_COPY_READONLY Rdata_008B599C rdata_008B599C __asm__("rdata_008B599C");
extern NFS_COPY_READONLY Rdata_008B59AC rdata_008B59AC __asm__("rdata_008B59AC");
extern NFS_COPY_READONLY Rdata_008B59BC rdata_008B59BC __asm__("rdata_008B59BC");
extern NFS_COPY_READONLY Rdata_008B59CC rdata_008B59CC __asm__("rdata_008B59CC");
extern NFS_COPY_READONLY Rdata_008B59DC rdata_008B59DC __asm__("rdata_008B59DC");
extern NFS_COPY_READONLY Rdata_008B59E8 rdata_008B59E8 __asm__("rdata_008B59E8");
extern NFS_COPY_READONLY Rdata_008B59F4 rdata_008B59F4 __asm__("rdata_008B59F4");
extern NFS_COPY_READONLY Rdata_008B5E00 rdata_008B5E00 __asm__("rdata_008B5E00");
extern NFS_COPY_READONLY Rdata_008B5E0C rdata_008B5E0C __asm__("rdata_008B5E0C");
extern NFS_COPY_READONLY Rdata_008B5E14 rdata_008B5E14 __asm__("rdata_008B5E14");
extern NFS_COPY_READONLY Rdata_008B5E20 rdata_008B5E20 __asm__("rdata_008B5E20");
extern NFS_COPY_READONLY Rdata_008B5E2C rdata_008B5E2C __asm__("rdata_008B5E2C");
extern NFS_COPY_READONLY Rdata_008B5E38 rdata_008B5E38 __asm__("rdata_008B5E38");
extern NFS_COPY_READONLY Rdata_008B5E44 rdata_008B5E44 __asm__("rdata_008B5E44");
extern NFS_COPY_READONLY Rdata_008B5E50 rdata_008B5E50 __asm__("rdata_008B5E50");
extern NFS_COPY_READONLY Rdata_008B5E58 rdata_008B5E58 __asm__("rdata_008B5E58");
extern NFS_COPY_READONLY Rdata_008B5E60 rdata_008B5E60 __asm__("rdata_008B5E60");
extern Data_008EE4C0 data_008EE4C0 __asm__("data_008EE4C0");
extern Data_008F8760 data_008F8760 __asm__("data_008F8760");
extern float data_008F89D0 __asm__("data_008F89D0");
extern float data_008F89D4 __asm__("data_008F89D4");
extern float data_008F89D8 __asm__("data_008F89D8");
extern float data_008F89DC __asm__("data_008F89DC");
extern Data_008F8AB4 data_008F8AB4 __asm__("data_008F8AB4");
extern Data_008F8B5F data_008F8B5F __asm__("data_008F8B5F");
extern Data_008F8D07 data_008F8D07 __asm__("data_008F8D07");
extern float data_008F8D10 __asm__("data_008F8D10");
extern float data_008F8D14 __asm__("data_008F8D14");
extern float data_008F8D18 __asm__("data_008F8D18");
extern uint32_t data_008F8D1C __asm__("data_008F8D1C");
extern int32_t data_008F8D20 __asm__("data_008F8D20");
extern float data_008F8D24 __asm__("data_008F8D24");
extern float data_008F8D28 __asm__("data_008F8D28");
extern float data_008F8D2C __asm__("data_008F8D2C");
extern float data_008F8D30 __asm__("data_008F8D30");
extern float data_008F8D34 __asm__("data_008F8D34");
extern Data_008F8D9C data_008F8D9C __asm__("data_008F8D9C");
extern float data_008F8DC8 __asm__("data_008F8DC8");
extern Data_008F8DF4 data_008F8DF4 __asm__("data_008F8DF4");
extern Data_008F8E08 data_008F8E08 __asm__("data_008F8E08");
extern Data_008F8EE0 data_008F8EE0 __asm__("data_008F8EE0");
extern Data_008F8F30 data_008F8F30 __asm__("data_008F8F30");
extern Data_008F8F44 data_008F8F44 __asm__("data_008F8F44");
extern Data_008F8F58 data_008F8F58 __asm__("data_008F8F58");
extern Data_008F8F6C data_008F8F6C __asm__("data_008F8F6C");
extern Data_008F8F80 data_008F8F80 __asm__("data_008F8F80");
extern Data_008F8F94 data_008F8F94 __asm__("data_008F8F94");
extern Data_008F8FA8 data_008F8FA8 __asm__("data_008F8FA8");
extern Data_008F8FB0 data_008F8FB0 __asm__("data_008F8FB0");
extern Data_008F8FD8 data_008F8FD8 __asm__("data_008F8FD8");
extern uint32_t data_00903550 __asm__("data_00903550");
extern Data_009044D8 data_009044D8 __asm__("data_009044D8");
extern NfsPtr data_009044DC __asm__("data_009044DC");
extern Data_00904930 data_00904930 __asm__("data_00904930");
extern uint32_t data_00904F38 __asm__("data_00904F38");
extern Data_00904F3C data_00904F3C __asm__("data_00904F3C");
extern uint32_t data_00904F48 __asm__("data_00904F48");
extern uint32_t data_00904F4C __asm__("data_00904F4C");
extern Data_00904F50 data_00904F50 __asm__("data_00904F50");
extern uint32_t data_00904F58 __asm__("data_00904F58");
extern uint32_t data_00904F5C __asm__("data_00904F5C");
extern Data_00904F60 data_00904F60 __asm__("data_00904F60");
extern uint32_t data_00904F68 __asm__("data_00904F68");
extern uint32_t data_00904F6C __asm__("data_00904F6C");
extern Data_00904F70 data_00904F70 __asm__("data_00904F70");
extern uint32_t data_00904F78 __asm__("data_00904F78");
extern uint32_t data_00904F7C __asm__("data_00904F7C");
extern Data_00904F80 data_00904F80 __asm__("data_00904F80");
extern uint32_t data_009053E0 __asm__("data_009053E0");
extern NfsPtr data_009053E4 __asm__("data_009053E4");
extern uint32_t data_009053E8 __asm__("data_009053E8");
extern uint32_t data_009053EC __asm__("data_009053EC");
extern uint32_t data_009053F0 __asm__("data_009053F0");
extern uint32_t data_009053F4 __asm__("data_009053F4");
extern uint32_t data_009053F8 __asm__("data_009053F8");
extern uint32_t data_009053FC __asm__("data_009053FC");
extern uint32_t data_00905400 __asm__("data_00905400");
extern uint32_t data_00905404 __asm__("data_00905404");
extern uint32_t data_00905408 __asm__("data_00905408");
extern uint32_t data_0090540C __asm__("data_0090540C");
extern uint32_t data_00905410 __asm__("data_00905410");
extern uint32_t data_00905414 __asm__("data_00905414");
extern uint32_t data_00905418 __asm__("data_00905418");
extern uint32_t data_0090541C __asm__("data_0090541C");
extern uint32_t data_00905420 __asm__("data_00905420");
extern uint32_t data_00905424 __asm__("data_00905424");
extern uint32_t data_00905428 __asm__("data_00905428");
extern uint32_t data_0090542C __asm__("data_0090542C");
extern uint32_t data_00905430 __asm__("data_00905430");
extern uint32_t data_00905434 __asm__("data_00905434");
extern uint32_t data_00905438 __asm__("data_00905438");
extern uint32_t data_0090543C __asm__("data_0090543C");
extern uint32_t data_00905440 __asm__("data_00905440");
extern uint32_t data_00905444 __asm__("data_00905444");
extern uint32_t data_00905448 __asm__("data_00905448");
extern uint32_t data_0090544C __asm__("data_0090544C");
extern uint32_t data_00905450 __asm__("data_00905450");
extern uint32_t data_00905454 __asm__("data_00905454");
extern uint32_t data_00905458 __asm__("data_00905458");
extern uint32_t data_0090545C __asm__("data_0090545C");
extern uint32_t data_00905460 __asm__("data_00905460");
extern uint32_t data_00905464 __asm__("data_00905464");
extern uint32_t data_00905468 __asm__("data_00905468");
extern uint32_t data_0090546C __asm__("data_0090546C");
extern uint32_t data_00905470 __asm__("data_00905470");
extern uint32_t data_00905474 __asm__("data_00905474");
extern uint32_t data_00905478 __asm__("data_00905478");
extern uint32_t data_0090547C __asm__("data_0090547C");
extern uint32_t data_00905480 __asm__("data_00905480");
extern uint32_t data_00905484 __asm__("data_00905484");
extern uint32_t data_00905488 __asm__("data_00905488");
extern uint32_t data_0090548C __asm__("data_0090548C");
extern uint32_t data_00905490 __asm__("data_00905490");
extern uint32_t data_00905494 __asm__("data_00905494");
extern uint32_t data_00905498 __asm__("data_00905498");
extern uint32_t data_0090549C __asm__("data_0090549C");
extern uint32_t data_009054A0 __asm__("data_009054A0");
extern uint32_t data_009054A4 __asm__("data_009054A4");
extern uint32_t data_009054A8 __asm__("data_009054A8");
extern uint32_t data_009054AC __asm__("data_009054AC");
extern uint32_t data_009054B0 __asm__("data_009054B0");
extern uint32_t data_009054B4 __asm__("data_009054B4");
extern uint32_t data_009054B8 __asm__("data_009054B8");
extern uint32_t data_009054BC __asm__("data_009054BC");
extern uint32_t data_009054C0 __asm__("data_009054C0");
extern uint32_t data_009054C4 __asm__("data_009054C4");
extern uint32_t data_009054C8 __asm__("data_009054C8");
extern uint32_t data_009054CC __asm__("data_009054CC");
extern uint32_t data_009054D0 __asm__("data_009054D0");
extern uint32_t data_009054D4 __asm__("data_009054D4");
extern uint32_t data_009054D8 __asm__("data_009054D8");
extern uint32_t data_009054DC __asm__("data_009054DC");
extern uint32_t data_009054E0 __asm__("data_009054E0");
extern uint32_t data_009054E4 __asm__("data_009054E4");
extern uint32_t data_009054E8 __asm__("data_009054E8");
extern uint32_t data_009054EC __asm__("data_009054EC");
extern uint32_t data_009054F0 __asm__("data_009054F0");
extern uint32_t data_009054F4 __asm__("data_009054F4");
extern uint32_t data_009054F8 __asm__("data_009054F8");
extern uint32_t data_009054FC __asm__("data_009054FC");
extern uint32_t data_00905500 __asm__("data_00905500");
extern uint32_t data_00905504 __asm__("data_00905504");
extern uint32_t data_00905508 __asm__("data_00905508");
extern uint32_t data_0090550C __asm__("data_0090550C");
extern uint32_t data_00905510 __asm__("data_00905510");
extern uint32_t data_00905514 __asm__("data_00905514");
extern uint32_t data_00905518 __asm__("data_00905518");
extern uint32_t data_0090551C __asm__("data_0090551C");
extern uint32_t data_00905520 __asm__("data_00905520");
extern uint32_t data_00905524 __asm__("data_00905524");
extern uint32_t data_00905528 __asm__("data_00905528");
extern uint32_t data_0090552C __asm__("data_0090552C");
extern uint32_t data_00905530 __asm__("data_00905530");
extern uint32_t data_00905534 __asm__("data_00905534");
extern uint32_t data_00905538 __asm__("data_00905538");
extern uint32_t data_0090553C __asm__("data_0090553C");
extern uint32_t data_00905540 __asm__("data_00905540");
extern uint32_t data_00905544 __asm__("data_00905544");
extern uint32_t data_00905548 __asm__("data_00905548");
extern uint32_t data_0090554C __asm__("data_0090554C");
extern uint32_t data_00905550 __asm__("data_00905550");
extern uint32_t data_00905554 __asm__("data_00905554");
extern uint32_t data_00905558 __asm__("data_00905558");
extern uint32_t data_0090555C __asm__("data_0090555C");
extern uint32_t data_00905560 __asm__("data_00905560");
extern uint32_t data_00905564 __asm__("data_00905564");
extern uint32_t data_00905568 __asm__("data_00905568");
extern uint32_t data_0090556C __asm__("data_0090556C");
extern uint32_t data_00905570 __asm__("data_00905570");
extern uint32_t data_00905574 __asm__("data_00905574");
extern uint32_t data_00905578 __asm__("data_00905578");
extern uint32_t data_0090557C __asm__("data_0090557C");
extern uint32_t data_00905580 __asm__("data_00905580");
extern uint32_t data_00905584 __asm__("data_00905584");
extern uint32_t data_00905588 __asm__("data_00905588");
extern uint32_t data_0090558C __asm__("data_0090558C");
extern uint32_t data_00905590 __asm__("data_00905590");
extern uint32_t data_00905594 __asm__("data_00905594");
extern uint32_t data_00905598 __asm__("data_00905598");
extern uint32_t data_0090559C __asm__("data_0090559C");
extern uint32_t data_009055A0 __asm__("data_009055A0");
extern uint32_t data_009055A4 __asm__("data_009055A4");
extern uint32_t data_009055A8 __asm__("data_009055A8");
extern uint32_t data_009055AC __asm__("data_009055AC");
extern uint32_t data_009055B0 __asm__("data_009055B0");
extern uint32_t data_009055B4 __asm__("data_009055B4");
extern uint32_t data_009055B8 __asm__("data_009055B8");
extern uint32_t data_009055BC __asm__("data_009055BC");
extern uint32_t data_009055C0 __asm__("data_009055C0");
extern uint32_t data_009055C4 __asm__("data_009055C4");
extern uint32_t data_009055C8 __asm__("data_009055C8");
extern uint32_t data_009055CC __asm__("data_009055CC");
extern uint32_t data_009055D0 __asm__("data_009055D0");
extern uint32_t data_009055D4 __asm__("data_009055D4");
extern uint32_t data_009055D8 __asm__("data_009055D8");
extern uint32_t data_009055DC __asm__("data_009055DC");
extern uint32_t data_009055E0 __asm__("data_009055E0");
extern uint32_t data_009055E4 __asm__("data_009055E4");
extern uint32_t data_009055E8 __asm__("data_009055E8");
extern uint32_t data_009055EC __asm__("data_009055EC");
extern uint32_t data_009055F0 __asm__("data_009055F0");
extern uint32_t data_009055F4 __asm__("data_009055F4");
extern uint32_t data_009055F8 __asm__("data_009055F8");
extern uint32_t data_009055FC __asm__("data_009055FC");
extern uint32_t data_00905600 __asm__("data_00905600");
extern uint32_t data_00905604 __asm__("data_00905604");
extern uint32_t data_00905608 __asm__("data_00905608");
extern uint32_t data_0090560C __asm__("data_0090560C");
extern uint32_t data_00905610 __asm__("data_00905610");
extern uint32_t data_00905614 __asm__("data_00905614");
extern uint32_t data_00905618 __asm__("data_00905618");
extern uint32_t data_0090561C __asm__("data_0090561C");
extern uint32_t data_00905620 __asm__("data_00905620");
extern uint32_t data_00905624 __asm__("data_00905624");
extern uint32_t data_00905628 __asm__("data_00905628");
extern uint32_t data_0090562C __asm__("data_0090562C");
extern uint32_t data_00905630 __asm__("data_00905630");
extern uint32_t data_00905634 __asm__("data_00905634");
extern uint32_t data_00905638 __asm__("data_00905638");
extern uint32_t data_0090563C __asm__("data_0090563C");
extern uint32_t data_00905640 __asm__("data_00905640");
extern uint32_t data_00905644 __asm__("data_00905644");
extern uint32_t data_00905648 __asm__("data_00905648");
extern uint32_t data_0090564C __asm__("data_0090564C");
extern uint32_t data_00905650 __asm__("data_00905650");
extern uint32_t data_00905654 __asm__("data_00905654");
extern uint32_t data_00905658 __asm__("data_00905658");
extern uint32_t data_0090565C __asm__("data_0090565C");
extern uint32_t data_00905660 __asm__("data_00905660");
extern uint32_t data_00905664 __asm__("data_00905664");
extern uint32_t data_00905668 __asm__("data_00905668");
extern uint32_t data_0090566C __asm__("data_0090566C");
extern uint32_t data_00905670 __asm__("data_00905670");
extern uint32_t data_00905674 __asm__("data_00905674");
extern uint32_t data_00905678 __asm__("data_00905678");
extern uint32_t data_0090567C __asm__("data_0090567C");
extern uint32_t data_00905680 __asm__("data_00905680");
extern uint32_t data_00905684 __asm__("data_00905684");
extern uint32_t data_00905688 __asm__("data_00905688");
extern uint32_t data_0090568C __asm__("data_0090568C");
extern uint32_t data_00905690 __asm__("data_00905690");
extern uint32_t data_00905694 __asm__("data_00905694");
extern uint32_t data_00905698 __asm__("data_00905698");
extern uint32_t data_0090569C __asm__("data_0090569C");
extern uint32_t data_009056A0 __asm__("data_009056A0");
extern uint32_t data_009056A4 __asm__("data_009056A4");
extern uint32_t data_009056A8 __asm__("data_009056A8");
extern uint32_t data_009056AC __asm__("data_009056AC");
extern uint32_t data_009056B0 __asm__("data_009056B0");
extern uint32_t data_009056B4 __asm__("data_009056B4");
extern uint32_t data_009056B8 __asm__("data_009056B8");
extern uint32_t data_009056BC __asm__("data_009056BC");
extern uint32_t data_009056C0 __asm__("data_009056C0");
extern uint32_t data_009056C4 __asm__("data_009056C4");
extern uint32_t data_009056C8 __asm__("data_009056C8");
extern uint32_t data_009056CC __asm__("data_009056CC");
extern uint32_t data_009056D0 __asm__("data_009056D0");
extern uint32_t data_009056D4 __asm__("data_009056D4");
extern uint32_t data_009056D8 __asm__("data_009056D8");
extern uint32_t data_009056DC __asm__("data_009056DC");
extern uint32_t data_009056E0 __asm__("data_009056E0");
extern uint32_t data_009056E4 __asm__("data_009056E4");
extern uint32_t data_009056E8 __asm__("data_009056E8");
extern uint32_t data_009056EC __asm__("data_009056EC");
extern uint32_t data_009056F0 __asm__("data_009056F0");
extern uint32_t data_009056F4 __asm__("data_009056F4");
extern uint32_t data_009056F8 __asm__("data_009056F8");
extern uint32_t data_009056FC __asm__("data_009056FC");
extern uint32_t data_00905700 __asm__("data_00905700");
extern uint32_t data_00905704 __asm__("data_00905704");
extern uint32_t data_00905708 __asm__("data_00905708");
extern uint32_t data_0090570C __asm__("data_0090570C");
extern uint32_t data_00905710 __asm__("data_00905710");
extern uint32_t data_00905714 __asm__("data_00905714");
extern uint32_t data_00905718 __asm__("data_00905718");
extern uint32_t data_0090571C __asm__("data_0090571C");
extern uint32_t data_00905720 __asm__("data_00905720");
extern uint32_t data_00905724 __asm__("data_00905724");
extern uint32_t data_00905728 __asm__("data_00905728");
extern uint32_t data_0090572C __asm__("data_0090572C");
extern uint32_t data_00905730 __asm__("data_00905730");
extern uint32_t data_00905734 __asm__("data_00905734");
extern uint32_t data_00905738 __asm__("data_00905738");
extern uint32_t data_0090573C __asm__("data_0090573C");
extern uint32_t data_00905740 __asm__("data_00905740");
extern uint32_t data_00905744 __asm__("data_00905744");
extern uint32_t data_00905748 __asm__("data_00905748");
extern uint32_t data_0090574C __asm__("data_0090574C");
extern uint32_t data_00905750 __asm__("data_00905750");
extern uint32_t data_00905754 __asm__("data_00905754");
extern uint32_t data_00905758 __asm__("data_00905758");
extern uint32_t data_0090575C __asm__("data_0090575C");
extern uint32_t data_00905760 __asm__("data_00905760");
extern uint32_t data_00905764 __asm__("data_00905764");
extern uint32_t data_00905768 __asm__("data_00905768");
extern uint32_t data_0090576C __asm__("data_0090576C");
extern uint32_t data_00905770 __asm__("data_00905770");
extern uint32_t data_00905774 __asm__("data_00905774");
extern uint32_t data_00905778 __asm__("data_00905778");
extern uint32_t data_0090577C __asm__("data_0090577C");
extern uint32_t data_00905780 __asm__("data_00905780");
extern uint32_t data_00905784 __asm__("data_00905784");
extern uint32_t data_00905788 __asm__("data_00905788");
extern uint32_t data_0090578C __asm__("data_0090578C");
extern uint32_t data_00905790 __asm__("data_00905790");
extern uint32_t data_00905794 __asm__("data_00905794");
extern uint32_t data_00905798 __asm__("data_00905798");
extern uint32_t data_0090579C __asm__("data_0090579C");
extern uint32_t data_009057A0 __asm__("data_009057A0");
extern uint32_t data_009057A4 __asm__("data_009057A4");
extern uint32_t data_009057A8 __asm__("data_009057A8");
extern uint32_t data_009057AC __asm__("data_009057AC");
extern uint32_t data_009057B0 __asm__("data_009057B0");
extern uint32_t data_009057B4 __asm__("data_009057B4");
extern uint32_t data_009057B8 __asm__("data_009057B8");
extern uint32_t data_009057BC __asm__("data_009057BC");
extern uint32_t data_009057C0 __asm__("data_009057C0");
extern uint32_t data_009057C4 __asm__("data_009057C4");
extern uint32_t data_009057C8 __asm__("data_009057C8");
extern uint32_t data_009057CC __asm__("data_009057CC");
extern uint32_t data_009057D0 __asm__("data_009057D0");
extern uint32_t data_009057D4 __asm__("data_009057D4");
extern uint32_t data_009057D8 __asm__("data_009057D8");
extern uint32_t data_009057DC __asm__("data_009057DC");
extern uint32_t data_009057E0 __asm__("data_009057E0");
extern uint32_t data_009057E4 __asm__("data_009057E4");
extern uint32_t data_009057E8 __asm__("data_009057E8");
extern uint32_t data_009057EC __asm__("data_009057EC");
extern uint32_t data_009057F0 __asm__("data_009057F0");
extern uint32_t data_009057F4 __asm__("data_009057F4");
extern NfsPtr data_009057F8 __asm__("data_009057F8");
extern uint32_t data_00905960 __asm__("data_00905960");
extern uint32_t data_00905964 __asm__("data_00905964");
extern uint32_t data_00905968 __asm__("data_00905968");
extern uint32_t data_0090596C __asm__("data_0090596C");
extern Data_00905970 data_00905970 __asm__("data_00905970");
extern Data_00905978 data_00905978 __asm__("data_00905978");
extern uint32_t data_00905980 __asm__("data_00905980");
extern uint32_t data_00905984 __asm__("data_00905984");
extern uint32_t data_00905988 __asm__("data_00905988");
extern uint32_t data_0090598C __asm__("data_0090598C");
extern Data_00905990 data_00905990 __asm__("data_00905990");
extern Data_00905998 data_00905998 __asm__("data_00905998");
extern uint32_t data_009059A0 __asm__("data_009059A0");
extern uint32_t data_009059A4 __asm__("data_009059A4");
extern uint32_t data_009059A8 __asm__("data_009059A8");
extern uint32_t data_009059AC __asm__("data_009059AC");
extern Data_009059B0 data_009059B0 __asm__("data_009059B0");
extern Data_009059B8 data_009059B8 __asm__("data_009059B8");
extern uint32_t data_009059C0 __asm__("data_009059C0");
extern uint32_t data_009059C4 __asm__("data_009059C4");
extern uint32_t data_009059C8 __asm__("data_009059C8");
extern uint32_t data_009059CC __asm__("data_009059CC");
extern Data_009059D0 data_009059D0 __asm__("data_009059D0");
extern Data_009059D8 data_009059D8 __asm__("data_009059D8");
extern uint32_t data_009059E0 __asm__("data_009059E0");
extern uint32_t data_009059E4 __asm__("data_009059E4");
extern uint32_t data_009059E8 __asm__("data_009059E8");
extern uint32_t data_009059EC __asm__("data_009059EC");
extern Data_009059F0 data_009059F0 __asm__("data_009059F0");
extern Data_009059F8 data_009059F8 __asm__("data_009059F8");
extern uint32_t data_00905A00 __asm__("data_00905A00");
extern uint32_t data_00905A04 __asm__("data_00905A04");
extern uint32_t data_00905A08 __asm__("data_00905A08");
extern uint32_t data_00905A0C __asm__("data_00905A0C");
extern Data_00905A10 data_00905A10 __asm__("data_00905A10");
extern Data_00905A18 data_00905A18 __asm__("data_00905A18");
extern uint32_t data_00905A20 __asm__("data_00905A20");
extern uint32_t data_00905A24 __asm__("data_00905A24");
extern uint32_t data_00905A28 __asm__("data_00905A28");
extern uint32_t data_00905A2C __asm__("data_00905A2C");
extern Data_00905A30 data_00905A30 __asm__("data_00905A30");
extern Data_00905A38 data_00905A38 __asm__("data_00905A38");
extern uint32_t data_00905A40 __asm__("data_00905A40");
extern uint32_t data_00905A44 __asm__("data_00905A44");
extern uint32_t data_00905A48 __asm__("data_00905A48");
extern uint32_t data_00905A4C __asm__("data_00905A4C");
extern Data_00905A50 data_00905A50 __asm__("data_00905A50");
extern Data_00905A58 data_00905A58 __asm__("data_00905A58");
extern uint32_t data_00905A60 __asm__("data_00905A60");
extern uint32_t data_00905A64 __asm__("data_00905A64");
extern uint32_t data_00905A68 __asm__("data_00905A68");
extern uint32_t data_00905A6C __asm__("data_00905A6C");
extern Data_00905A70 data_00905A70 __asm__("data_00905A70");
extern Data_00905A78 data_00905A78 __asm__("data_00905A78");
extern uint32_t data_00905A80 __asm__("data_00905A80");
extern uint32_t data_00905A84 __asm__("data_00905A84");
extern uint32_t data_00905A88 __asm__("data_00905A88");
extern uint32_t data_00905A8C __asm__("data_00905A8C");
extern Data_00905A90 data_00905A90 __asm__("data_00905A90");
extern Data_00905A98 data_00905A98 __asm__("data_00905A98");
extern uint32_t data_00905AA0 __asm__("data_00905AA0");
extern uint32_t data_00905AA4 __asm__("data_00905AA4");
extern uint32_t data_00905AA8 __asm__("data_00905AA8");
extern uint32_t data_00905AAC __asm__("data_00905AAC");
extern Data_00905AB0 data_00905AB0 __asm__("data_00905AB0");
extern Data_00905AB8 data_00905AB8 __asm__("data_00905AB8");
extern uint32_t data_00905AC0 __asm__("data_00905AC0");
extern uint32_t data_00905AC4 __asm__("data_00905AC4");
extern uint32_t data_00905AC8 __asm__("data_00905AC8");
extern uint32_t data_00905ACC __asm__("data_00905ACC");
extern Data_00905AD0 data_00905AD0 __asm__("data_00905AD0");
extern Data_00905AD8 data_00905AD8 __asm__("data_00905AD8");
extern uint32_t data_00905AE0 __asm__("data_00905AE0");
extern uint32_t data_00905AE4 __asm__("data_00905AE4");
extern uint32_t data_00905AE8 __asm__("data_00905AE8");
extern uint32_t data_00905AEC __asm__("data_00905AEC");
extern Data_00905AF0 data_00905AF0 __asm__("data_00905AF0");
extern Data_00905AF8 data_00905AF8 __asm__("data_00905AF8");
extern uint32_t data_00905B00 __asm__("data_00905B00");
extern uint32_t data_00905B04 __asm__("data_00905B04");
extern uint32_t data_00905B08 __asm__("data_00905B08");
extern uint32_t data_00905B0C __asm__("data_00905B0C");
extern Data_00905B10 data_00905B10 __asm__("data_00905B10");
extern Data_00905B18 data_00905B18 __asm__("data_00905B18");
extern uint32_t data_00905B20 __asm__("data_00905B20");
extern uint32_t data_00905B24 __asm__("data_00905B24");
extern uint32_t data_00905B28 __asm__("data_00905B28");
extern uint32_t data_00905B2C __asm__("data_00905B2C");
extern Data_00905B30 data_00905B30 __asm__("data_00905B30");
extern Data_00905B38 data_00905B38 __asm__("data_00905B38");
extern uint32_t data_00905B40 __asm__("data_00905B40");
extern uint32_t data_00905B44 __asm__("data_00905B44");
extern uint32_t data_00905B48 __asm__("data_00905B48");
extern uint32_t data_00905B4C __asm__("data_00905B4C");
extern Data_00905B50 data_00905B50 __asm__("data_00905B50");
extern Data_00905B58 data_00905B58 __asm__("data_00905B58");
extern uint32_t data_00905B60 __asm__("data_00905B60");
extern uint32_t data_00905B64 __asm__("data_00905B64");
extern uint32_t data_00905B68 __asm__("data_00905B68");
extern uint32_t data_00905B6C __asm__("data_00905B6C");
extern Data_00905B70 data_00905B70 __asm__("data_00905B70");
extern Data_00905B78 data_00905B78 __asm__("data_00905B78");
extern uint32_t data_00905B80 __asm__("data_00905B80");
extern uint32_t data_00905B84 __asm__("data_00905B84");
extern uint32_t data_00905B88 __asm__("data_00905B88");
extern uint32_t data_00905B8C __asm__("data_00905B8C");
extern Data_00905B90 data_00905B90 __asm__("data_00905B90");
extern Data_00905B98 data_00905B98 __asm__("data_00905B98");
extern uint32_t data_00905BA0 __asm__("data_00905BA0");
extern uint32_t data_00905BA4 __asm__("data_00905BA4");
extern uint32_t data_00905BA8 __asm__("data_00905BA8");
extern uint32_t data_00905BAC __asm__("data_00905BAC");
extern Data_00905BB0 data_00905BB0 __asm__("data_00905BB0");
extern Data_00905BB8 data_00905BB8 __asm__("data_00905BB8");
extern uint32_t data_00905BC0 __asm__("data_00905BC0");
extern uint32_t data_00905BC4 __asm__("data_00905BC4");
extern uint32_t data_00905BC8 __asm__("data_00905BC8");
extern uint32_t data_00905BCC __asm__("data_00905BCC");
extern Data_00905BD0 data_00905BD0 __asm__("data_00905BD0");
extern Data_00905BD8 data_00905BD8 __asm__("data_00905BD8");
extern uint32_t data_00905BE0 __asm__("data_00905BE0");
extern uint32_t data_00905BE4 __asm__("data_00905BE4");
extern uint32_t data_00905BE8 __asm__("data_00905BE8");
extern uint32_t data_00905BEC __asm__("data_00905BEC");
extern Data_00905BF0 data_00905BF0 __asm__("data_00905BF0");
extern Data_00905BF8 data_00905BF8 __asm__("data_00905BF8");
extern uint32_t data_00905C00 __asm__("data_00905C00");
extern uint32_t data_00905C04 __asm__("data_00905C04");
extern uint32_t data_00905C08 __asm__("data_00905C08");
extern uint32_t data_00905C0C __asm__("data_00905C0C");
extern Data_00905C10 data_00905C10 __asm__("data_00905C10");
extern uint32_t data_00905CA0 __asm__("data_00905CA0");
extern uint32_t data_00905CA4 __asm__("data_00905CA4");
extern uint32_t data_00905CA8 __asm__("data_00905CA8");
extern Data_00905CAC data_00905CAC __asm__("data_00905CAC");
extern float data_00905E20 __asm__("data_00905E20");
extern Bss_0091132C bss_0091132C __asm__("bss_0091132C");
extern uint32_t bss_00926164 __asm__("bss_00926164");
extern Bss_00926168 bss_00926168 __asm__("bss_00926168");
extern uint32_t bss_0092617C __asm__("bss_0092617C");
extern NfsPtr bss_00926180 __asm__("bss_00926180");
extern uint32_t bss_00926190 __asm__("bss_00926190");
extern float bss_009261A0 __asm__("bss_009261A0");
extern float bss_009261A4 __asm__("bss_009261A4");
extern Bss_009261C0 bss_009261C0 __asm__("bss_009261C0");
extern uint32_t bss_0092C568 __asm__("bss_0092C568");
extern float bss_0092C57C __asm__("bss_0092C57C");
extern Bss_0092C580 bss_0092C580 __asm__("bss_0092C580");
extern uint32_t bss_0092C590 __asm__("bss_0092C590");
extern uint32_t bss_0092C618 __asm__("bss_0092C618");
extern uint32_t bss_0092C670 __asm__("bss_0092C670");
extern Bss_0092C718 bss_0092C718 __asm__("bss_0092C718");
extern Bss_00937548 bss_00937548 __asm__("bss_00937548");
extern Bss_009376C8 bss_009376C8 __asm__("bss_009376C8");
extern Bss_009377FC bss_009377FC __asm__("bss_009377FC");
extern Bss_00937804 bss_00937804 __asm__("bss_00937804");
extern NfsPtr bss_00938210 __asm__("bss_00938210");
extern int32_t bss_00938214 __asm__("bss_00938214");
extern uint32_t bss_0093839C __asm__("bss_0093839C");
extern Bss_009383A8 bss_009383A8 __asm__("bss_009383A8");
extern Bss_009383B0 bss_009383B0 __asm__("bss_009383B0");
extern Bss_009384B0 bss_009384B0 __asm__("bss_009384B0");
extern uint32_t bss_009AF270 __asm__("bss_009AF270");
extern Bss_009AF274 bss_009AF274 __asm__("bss_009AF274");
extern Bss_009B0910 bss_009B0910 __asm__("bss_009B0910");
extern float bss_009B0968 __asm__("bss_009B0968");
extern uint32_t bss_009B098C __asm__("bss_009B098C");
extern uint32_t bss_009B0990 __asm__("bss_009B0990");
extern uint32_t bss_009B09DC __asm__("bss_009B09DC");
extern Bss_009B0BD8 bss_009B0BD8 __asm__("bss_009B0BD8");
extern Bss_009B2AC0 bss_009B2AC0 __asm__("bss_009B2AC0");
extern uint32_t bss_009B3670 __asm__("bss_009B3670");
extern uint32_t bss_009B3678 __asm__("bss_009B3678");
extern uint32_t bss_009B367C __asm__("bss_009B367C");
extern uint32_t bss_009B3680 __asm__("bss_009B3680");
extern uint32_t bss_009B3684 __asm__("bss_009B3684");
extern uint32_t bss_009B3688 __asm__("bss_009B3688");
extern uint32_t bss_009B368C __asm__("bss_009B368C");
extern uint32_t bss_009B3690 __asm__("bss_009B3690");
extern uint32_t bss_009B3694 __asm__("bss_009B3694");
extern uint32_t bss_009B3698 __asm__("bss_009B3698");
extern uint32_t bss_009B369C __asm__("bss_009B369C");
extern uint32_t bss_009B36A0 __asm__("bss_009B36A0");
extern uint32_t bss_009B36A4 __asm__("bss_009B36A4");
extern uint32_t bss_009B36A8 __asm__("bss_009B36A8");
extern uint32_t bss_009B36AC __asm__("bss_009B36AC");
extern uint32_t bss_009B36B0 __asm__("bss_009B36B0");
extern uint32_t bss_009B36B4 __asm__("bss_009B36B4");
extern uint32_t bss_009B36B8 __asm__("bss_009B36B8");
extern uint32_t bss_009B36BC __asm__("bss_009B36BC");
extern uint32_t bss_009B36C0 __asm__("bss_009B36C0");
extern uint32_t bss_009B36C4 __asm__("bss_009B36C4");
extern uint32_t bss_009B36C8 __asm__("bss_009B36C8");
extern uint32_t bss_009B36CC __asm__("bss_009B36CC");
extern uint32_t bss_009B36D0 __asm__("bss_009B36D0");
extern Bss_009B36D4 bss_009B36D4 __asm__("bss_009B36D4");
extern float bss_009B3760 __asm__("bss_009B3760");
extern float bss_009B3764 __asm__("bss_009B3764");
extern float bss_009B3768 __asm__("bss_009B3768");
extern uint32_t bss_009B376C __asm__("bss_009B376C");
extern uint32_t bss_009B9E50 __asm__("bss_009B9E50");
extern uint32_t bss_009B9E54 __asm__("bss_009B9E54");

// The same objects as bytes, for NFS_AT: an address of the object and
// nothing said of its type, as the address was before it had a name.
// A file names an object one way or the other, never both: two
// declarations of one symbol are two objects to GCC.
using SimpleRigidBodyFactoryNameData = char[16];
static_assert(sizeof(SimpleRigidBodyFactoryNameData) == 0x10);

struct __attribute__((packed)) PhysicsObjectInterfaceTablesData {
    NfsCodePtr field_00[14];
    uint8_t unk_38[4];
};
static_assert(sizeof(PhysicsObjectInterfaceTablesData) == 0x3c);

struct __attribute__((packed)) RegisteredRigidBodyInterfaceTablesData {
    NfsCodePtr field_00[43];
    uint8_t unk_AC[4];
};
static_assert(sizeof(RegisteredRigidBodyInterfaceTablesData) == 0xb0);

struct __attribute__((packed)) VehicleRenderTurnConstantsData {
    float fullTurn;
    uint32_t unk_04[2];
};
static_assert(sizeof(VehicleRenderTurnConstantsData) == 0xc);

using HugeTrafficResourceNameData = char[12];
static_assert(sizeof(HugeTrafficResourceNameData) == 0xc);

struct __attribute__((packed)) BigTrafficResourceNameData {
    char text[11];
    uint8_t unk_0B[1];
};
static_assert(sizeof(BigTrafficResourceNameData) == 0xc);

struct __attribute__((packed)) TrafficAndCopResourceNamesData {
    char trafficName[8];
    uint32_t copNameWord;
};
static_assert(sizeof(TrafficAndCopResourceNamesData) == 0xc);

struct __attribute__((packed)) RacingResourceNameData {
    char text[7];
    uint8_t unk_07[1];
};
static_assert(sizeof(RacingResourceNameData) == 0x8);

struct __attribute__((packed)) RearDefrosterPartNameData {
    char field_00[15];
    uint8_t unk_0F[1];
};
static_assert(sizeof(RearDefrosterPartNameData) == 0x10);

struct __attribute__((packed)) FrontWindowPartNameData {
    char field_00[13];
    uint8_t unk_0D[3];
};
static_assert(sizeof(FrontWindowPartNameData) == 0x10);

using RearSideCullPartNameData = char[28];
static_assert(sizeof(RearSideCullPartNameData) == 0x1c);

struct __attribute__((packed)) FrontSideCullPartNameData {
    char text[29];
    uint8_t unk_1D[3];
};
static_assert(sizeof(FrontSideCullPartNameData) == 0x20);

struct __attribute__((packed)) LeftRearBrakeCullPartNameData {
    char text[27];
    uint8_t unk_1B[1];
};
static_assert(sizeof(LeftRearBrakeCullPartNameData) == 0x1c);

struct __attribute__((packed)) RightRearBrakeCullPartNameData {
    char text[27];
    uint8_t unk_1B[1];
};
static_assert(sizeof(RightRearBrakeCullPartNameData) == 0x1c);

struct __attribute__((packed)) RightFrontBrakeCullPartNameData {
    char text[27];
    uint8_t unk_1B[1];
};
static_assert(sizeof(RightFrontBrakeCullPartNameData) == 0x1c);

struct __attribute__((packed)) LeftFrontBrakeCullPartNameData {
    char text[27];
    uint8_t unk_1B[1];
};
static_assert(sizeof(LeftFrontBrakeCullPartNameData) == 0x1c);

struct __attribute__((packed)) LeftRearTireCullPartNameData {
    char text[26];
    uint8_t unk_1A[2];
};
static_assert(sizeof(LeftRearTireCullPartNameData) == 0x1c);

struct __attribute__((packed)) RightRearTireCullPartNameData {
    char text[26];
    uint8_t unk_1A[2];
};
static_assert(sizeof(RightRearTireCullPartNameData) == 0x1c);

struct __attribute__((packed)) RightFrontTireCullPartNameData {
    char text[26];
    uint8_t unk_1A[2];
};
static_assert(sizeof(RightFrontTireCullPartNameData) == 0x1c);

struct __attribute__((packed)) LeftFrontTireCullPartNameData {
    char text[26];
    uint8_t unk_1A[2];
};
static_assert(sizeof(LeftFrontTireCullPartNameData) == 0x1c);

extern NFS_COPY_READONLY SimpleRigidBodyFactoryNameData simpleRigidBodyFactoryName __asm__("simpleRigidBodyFactoryName");
extern NFS_COPY_READONLY PhysicsObjectInterfaceTablesData physicsObjectInterfaceTables __asm__("physicsObjectInterfaceTables");
extern NFS_COPY_READONLY RegisteredRigidBodyInterfaceTablesData registeredRigidBodyInterfaceTables __asm__("registeredRigidBodyInterfaceTables");
extern NFS_COPY_READONLY VehicleRenderTurnConstantsData vehicleRenderTurnConstants __asm__("vehicleRenderTurnConstants");
extern NFS_COPY_READONLY HugeTrafficResourceNameData hugeTrafficResourceName __asm__("hugeTrafficResourceName");
extern NFS_COPY_READONLY BigTrafficResourceNameData bigTrafficResourceName __asm__("bigTrafficResourceName");
extern NFS_COPY_READONLY TrafficAndCopResourceNamesData trafficAndCopResourceNames __asm__("trafficAndCopResourceNames");
extern NFS_COPY_READONLY RacingResourceNameData racingResourceName __asm__("racingResourceName");
extern NFS_COPY_READONLY RearDefrosterPartNameData rearDefrosterPartName __asm__("rearDefrosterPartName");
extern NFS_COPY_READONLY FrontWindowPartNameData frontWindowPartName __asm__("frontWindowPartName");
extern NFS_COPY_READONLY RearSideCullPartNameData rearSideCullPartName __asm__("rearSideCullPartName");
extern NFS_COPY_READONLY FrontSideCullPartNameData frontSideCullPartName __asm__("frontSideCullPartName");
extern NFS_COPY_READONLY LeftRearBrakeCullPartNameData leftRearBrakeCullPartName __asm__("leftRearBrakeCullPartName");
extern NFS_COPY_READONLY RightRearBrakeCullPartNameData rightRearBrakeCullPartName __asm__("rightRearBrakeCullPartName");
extern NFS_COPY_READONLY RightFrontBrakeCullPartNameData rightFrontBrakeCullPartName __asm__("rightFrontBrakeCullPartName");
extern NFS_COPY_READONLY LeftFrontBrakeCullPartNameData leftFrontBrakeCullPartName __asm__("leftFrontBrakeCullPartName");
extern NFS_COPY_READONLY LeftRearTireCullPartNameData leftRearTireCullPartName __asm__("leftRearTireCullPartName");
extern NFS_COPY_READONLY RightRearTireCullPartNameData rightRearTireCullPartName __asm__("rightRearTireCullPartName");
extern NFS_COPY_READONLY RightFrontTireCullPartNameData rightFrontTireCullPartName __asm__("rightFrontTireCullPartName");
extern NFS_COPY_READONLY LeftFrontTireCullPartNameData leftFrontTireCullPartName __asm__("leftFrontTireCullPartName");

namespace raw {
extern unsigned char carRenderReachAndLodThreshold[] __asm__("carRenderReachAndLodThreshold");
extern unsigned char carUpgradeWeights[] __asm__("carUpgradeWeights");
extern unsigned char copLightFlickerCounter[] __asm__("copLightFlickerCounter");
extern unsigned char tireStateRegistry[] __asm__("tireStateRegistry");
extern unsigned char currentWorldUpdateActivity[] __asm__("currentWorldUpdateActivity");
extern unsigned char bss_0092616C[] __asm__("bss_0092616C");
extern unsigned char bss_00937808[] __asm__("bss_00937808");
extern unsigned char rdata_00890EC4[] __asm__("rdata_00890EC4");
extern unsigned char rdata_00894AC8[] __asm__("rdata_00894AC8");
extern unsigned char rdata_00895408[] __asm__("rdata_00895408");
extern unsigned char rdata_008A9330[] __asm__("rdata_008A9330");
extern unsigned char rdata_008A9348[] __asm__("rdata_008A9348");
extern unsigned char rdata_008A9394[] __asm__("rdata_008A9394");
extern unsigned char rdata_008A93DC[] __asm__("rdata_008A93DC");
extern unsigned char rdata_008A94B4[] __asm__("rdata_008A94B4");
extern unsigned char rdata_008A94B8[] __asm__("rdata_008A94B8");
extern unsigned char rdata_008A9504[] __asm__("rdata_008A9504");
extern unsigned char rdata_008A9770[] __asm__("rdata_008A9770");
extern unsigned char rdata_008A98D0[] __asm__("rdata_008A98D0");
extern unsigned char rdata_008A9950[] __asm__("rdata_008A9950");
extern unsigned char rdata_008A9A20[] __asm__("rdata_008A9A20");
extern unsigned char rdata_008A9A24[] __asm__("rdata_008A9A24");
extern unsigned char rdata_008A9A74[] __asm__("rdata_008A9A74");
extern unsigned char rdata_008A9A78[] __asm__("rdata_008A9A78");
extern unsigned char rdata_008A9CB8[] __asm__("rdata_008A9CB8");
extern unsigned char rdata_008AA24C[] __asm__("rdata_008AA24C");
extern unsigned char rdata_008AA25C[] __asm__("rdata_008AA25C");
extern unsigned char rdata_008AA26C[] __asm__("rdata_008AA26C");
extern unsigned char rdata_008AA288[] __asm__("rdata_008AA288");
extern unsigned char rdata_008AA298[] __asm__("rdata_008AA298");
extern unsigned char rdata_008AA2A4[] __asm__("rdata_008AA2A4");
extern unsigned char rdata_008AA2B0[] __asm__("rdata_008AA2B0");
extern unsigned char rdata_008AA2C0[] __asm__("rdata_008AA2C0");
extern unsigned char rdata_008AA7FC[] __asm__("rdata_008AA7FC");
extern unsigned char rdata_008AA808[] __asm__("rdata_008AA808");
extern unsigned char rdata_008AA810[] __asm__("rdata_008AA810");
extern unsigned char rdata_008AA828[] __asm__("rdata_008AA828");
extern unsigned char rdata_008AA940[] __asm__("rdata_008AA940");
extern unsigned char rdata_008AABD4[] __asm__("rdata_008AABD4");
extern unsigned char rdata_008AAC18[] __asm__("rdata_008AAC18");
extern unsigned char rdata_008AAC40[] __asm__("rdata_008AAC40");
extern unsigned char rdata_008AAC54[] __asm__("rdata_008AAC54");
extern unsigned char rdata_008AAC64[] __asm__("rdata_008AAC64");
extern unsigned char rdata_008AAC70[] __asm__("rdata_008AAC70");
extern unsigned char rdata_008AAC78[] __asm__("rdata_008AAC78");
extern unsigned char rdata_008AAC80[] __asm__("rdata_008AAC80");
extern unsigned char rdata_008AAC84[] __asm__("rdata_008AAC84");
extern unsigned char rdata_008AAC8C[] __asm__("rdata_008AAC8C");
extern unsigned char rdata_008AAC94[] __asm__("rdata_008AAC94");
extern unsigned char rdata_008AAC9C[] __asm__("rdata_008AAC9C");
extern unsigned char rdata_008AACC8[] __asm__("rdata_008AACC8");
extern unsigned char rdata_008AACDC[] __asm__("rdata_008AACDC");
extern unsigned char rdata_008AACEC[] __asm__("rdata_008AACEC");
extern unsigned char rdata_008AAD28[] __asm__("rdata_008AAD28");
extern unsigned char rdata_008AAD30[] __asm__("rdata_008AAD30");
extern unsigned char rdata_008AAD94[] __asm__("rdata_008AAD94");
extern unsigned char rdata_008AAD98[] __asm__("rdata_008AAD98");
extern unsigned char rdata_008AADA8[] __asm__("rdata_008AADA8");
extern unsigned char rdata_008AADC0[] __asm__("rdata_008AADC0");
extern unsigned char rdata_008AADE8[] __asm__("rdata_008AADE8");
extern unsigned char rdata_008AAE24[] __asm__("rdata_008AAE24");
extern unsigned char rdata_008AAE44[] __asm__("rdata_008AAE44");
extern unsigned char rdata_008AAE5C[] __asm__("rdata_008AAE5C");
extern unsigned char rdata_008AAE98[] __asm__("rdata_008AAE98");
extern unsigned char rdata_008AAF88[] __asm__("rdata_008AAF88");
extern unsigned char rdata_008AB148[] __asm__("rdata_008AB148");
extern unsigned char rdata_008AB180[] __asm__("rdata_008AB180");
extern unsigned char rdata_008AB1C8[] __asm__("rdata_008AB1C8");
extern unsigned char rdata_008AB240[] __asm__("rdata_008AB240");
extern unsigned char rdata_008AB244[] __asm__("rdata_008AB244");
extern unsigned char rdata_008AB364[] __asm__("rdata_008AB364");
extern unsigned char rdata_008AB3A0[] __asm__("rdata_008AB3A0");
extern unsigned char rdata_008AB3B8[] __asm__("rdata_008AB3B8");
extern unsigned char rdata_008AB408[] __asm__("rdata_008AB408");
extern unsigned char rdata_008AB458[] __asm__("rdata_008AB458");
extern unsigned char rdata_008AB4A8[] __asm__("rdata_008AB4A8");
extern unsigned char rdata_008AB4F8[] __asm__("rdata_008AB4F8");
extern unsigned char rdata_008AB548[] __asm__("rdata_008AB548");
extern unsigned char rdata_008AB588[] __asm__("rdata_008AB588");
extern unsigned char rdata_008AB58C[] __asm__("rdata_008AB58C");
extern unsigned char rdata_008AB590[] __asm__("rdata_008AB590");
extern unsigned char rdata_008AB68C[] __asm__("rdata_008AB68C");
extern unsigned char rdata_008AB690[] __asm__("rdata_008AB690");
extern unsigned char rdata_008AB694[] __asm__("rdata_008AB694");
extern unsigned char rdata_008AB6A0[] __asm__("rdata_008AB6A0");
extern unsigned char rdata_008AB890[] __asm__("rdata_008AB890");
extern unsigned char rdata_008AB8E0[] __asm__("rdata_008AB8E0");
extern unsigned char rdata_008AB8E4[] __asm__("rdata_008AB8E4");
extern unsigned char rdata_008AB8E8[] __asm__("rdata_008AB8E8");
extern unsigned char rdata_008AB8EC[] __asm__("rdata_008AB8EC");
extern unsigned char rdata_008AB8F8[] __asm__("rdata_008AB8F8");
extern unsigned char rdata_008ABA04[] __asm__("rdata_008ABA04");
extern unsigned char rdata_008ABA10[] __asm__("rdata_008ABA10");
extern unsigned char rdata_008ABAC0[] __asm__("rdata_008ABAC0");
extern unsigned char rdata_008ABB74[] __asm__("rdata_008ABB74");
extern unsigned char rdata_008ABB78[] __asm__("rdata_008ABB78");
extern unsigned char rdata_008ABB7C[] __asm__("rdata_008ABB7C");
extern unsigned char rdata_008ABB80[] __asm__("rdata_008ABB80");
extern unsigned char rdata_008ABCD8[] __asm__("rdata_008ABCD8");
extern unsigned char rdata_008ABCE0[] __asm__("rdata_008ABCE0");
extern unsigned char rdata_008ABE6C[] __asm__("rdata_008ABE6C");
extern unsigned char rdata_008ABE70[] __asm__("rdata_008ABE70");
extern unsigned char rdata_008ABE74[] __asm__("rdata_008ABE74");
extern unsigned char rdata_008ABEA8[] __asm__("rdata_008ABEA8");
extern unsigned char rdata_008ABF20[] __asm__("rdata_008ABF20");
extern unsigned char rdata_008ABF30[] __asm__("rdata_008ABF30");
extern unsigned char rdata_008AC2C0[] __asm__("rdata_008AC2C0");
extern unsigned char rdata_008AC938[] __asm__("rdata_008AC938");
extern unsigned char rdata_008ACA48[] __asm__("rdata_008ACA48");
extern unsigned char rdata_008ACBA8[] __asm__("rdata_008ACBA8");
extern unsigned char rdata_008ACC0C[] __asm__("rdata_008ACC0C");
extern unsigned char rdata_008ACC80[] __asm__("rdata_008ACC80");
extern unsigned char rdata_008ACDE0[] __asm__("rdata_008ACDE0");
extern unsigned char rdata_008AD008[] __asm__("rdata_008AD008");
extern unsigned char rdata_008AD230[] __asm__("rdata_008AD230");
extern unsigned char rdata_008AD488[] __asm__("rdata_008AD488");
extern unsigned char rdata_008AD578[] __asm__("rdata_008AD578");
extern unsigned char rdata_008AD648[] __asm__("rdata_008AD648");
extern unsigned char rdata_008AD658[] __asm__("rdata_008AD658");
extern unsigned char rdata_008AD6DC[] __asm__("rdata_008AD6DC");
extern unsigned char rdata_008AD6E8[] __asm__("rdata_008AD6E8");
extern unsigned char rdata_008AD778[] __asm__("rdata_008AD778");
extern unsigned char rdata_008AD798[] __asm__("rdata_008AD798");
extern unsigned char rdata_008B3028[] __asm__("rdata_008B3028");
extern unsigned char rdata_008B304C[] __asm__("rdata_008B304C");
extern unsigned char rdata_008B3074[] __asm__("rdata_008B3074");
extern unsigned char rdata_008B3090[] __asm__("rdata_008B3090");
extern unsigned char rdata_008B30B4[] __asm__("rdata_008B30B4");
extern unsigned char rdata_008B30D0[] __asm__("rdata_008B30D0");
extern unsigned char rdata_008B30E8[] __asm__("rdata_008B30E8");
extern unsigned char rdata_008B3110[] __asm__("rdata_008B3110");
extern unsigned char rdata_008B3134[] __asm__("rdata_008B3134");
extern unsigned char rdata_008B3154[] __asm__("rdata_008B3154");
extern unsigned char rdata_008B317C[] __asm__("rdata_008B317C");
extern unsigned char rdata_008B31AC[] __asm__("rdata_008B31AC");
extern unsigned char rdata_008B31D4[] __asm__("rdata_008B31D4");
extern unsigned char rdata_008B31F8[] __asm__("rdata_008B31F8");
extern unsigned char rdata_008B321C[] __asm__("rdata_008B321C");
extern unsigned char rdata_008B3244[] __asm__("rdata_008B3244");
extern unsigned char rdata_008B326C[] __asm__("rdata_008B326C");
extern unsigned char rdata_008B3298[] __asm__("rdata_008B3298");
extern unsigned char rdata_008B32B8[] __asm__("rdata_008B32B8");
extern unsigned char rdata_008B32E0[] __asm__("rdata_008B32E0");
extern unsigned char rdata_008B3308[] __asm__("rdata_008B3308");
extern unsigned char rdata_008B3334[] __asm__("rdata_008B3334");
extern unsigned char rdata_008B3354[] __asm__("rdata_008B3354");
extern unsigned char rdata_008B337C[] __asm__("rdata_008B337C");
extern unsigned char rdata_008B339C[] __asm__("rdata_008B339C");
extern unsigned char rdata_008B33BC[] __asm__("rdata_008B33BC");
extern unsigned char rdata_008B33DC[] __asm__("rdata_008B33DC");
extern unsigned char rdata_008B33FC[] __asm__("rdata_008B33FC");
extern unsigned char rdata_008B3420[] __asm__("rdata_008B3420");
extern unsigned char rdata_008B3444[] __asm__("rdata_008B3444");
extern unsigned char rdata_008B346C[] __asm__("rdata_008B346C");
extern unsigned char rdata_008B3494[] __asm__("rdata_008B3494");
extern unsigned char rdata_008B34BC[] __asm__("rdata_008B34BC");
extern unsigned char rdata_008B34E4[] __asm__("rdata_008B34E4");
extern unsigned char rdata_008B3510[] __asm__("rdata_008B3510");
extern unsigned char rdata_008B3530[] __asm__("rdata_008B3530");
extern unsigned char rdata_008B3554[] __asm__("rdata_008B3554");
extern unsigned char rdata_008B357C[] __asm__("rdata_008B357C");
extern unsigned char rdata_008B35A0[] __asm__("rdata_008B35A0");
extern unsigned char rdata_008B35C4[] __asm__("rdata_008B35C4");
extern unsigned char rdata_008B35E8[] __asm__("rdata_008B35E8");
extern unsigned char rdata_008B3610[] __asm__("rdata_008B3610");
extern unsigned char rdata_008B3638[] __asm__("rdata_008B3638");
extern unsigned char rdata_008B3654[] __asm__("rdata_008B3654");
extern unsigned char rdata_008B3670[] __asm__("rdata_008B3670");
extern unsigned char rdata_008B3694[] __asm__("rdata_008B3694");
extern unsigned char rdata_008B36B8[] __asm__("rdata_008B36B8");
extern unsigned char rdata_008B36D8[] __asm__("rdata_008B36D8");
extern unsigned char rdata_008B36F8[] __asm__("rdata_008B36F8");
extern unsigned char rdata_008B371C[] __asm__("rdata_008B371C");
extern unsigned char rdata_008B3740[] __asm__("rdata_008B3740");
extern unsigned char rdata_008B3760[] __asm__("rdata_008B3760");
extern unsigned char rdata_008B3768[] __asm__("rdata_008B3768");
extern unsigned char rdata_008B377C[] __asm__("rdata_008B377C");
extern unsigned char rdata_008B3780[] __asm__("rdata_008B3780");
extern unsigned char rdata_008B3798[] __asm__("rdata_008B3798");
extern unsigned char rdata_008B37AC[] __asm__("rdata_008B37AC");
extern unsigned char rdata_008B37C0[] __asm__("rdata_008B37C0");
extern unsigned char rdata_008B37CC[] __asm__("rdata_008B37CC");
extern unsigned char rdata_008B37D8[] __asm__("rdata_008B37D8");
extern unsigned char rdata_008B37F4[] __asm__("rdata_008B37F4");
extern unsigned char rdata_008B3810[] __asm__("rdata_008B3810");
extern unsigned char rdata_008B382C[] __asm__("rdata_008B382C");
extern unsigned char rdata_008B3848[] __asm__("rdata_008B3848");
extern unsigned char rdata_008B3864[] __asm__("rdata_008B3864");
extern unsigned char rdata_008B3880[] __asm__("rdata_008B3880");
extern unsigned char rdata_008B389C[] __asm__("rdata_008B389C");
extern unsigned char rdata_008B38B8[] __asm__("rdata_008B38B8");
extern unsigned char rdata_008B38D0[] __asm__("rdata_008B38D0");
extern unsigned char rdata_008B38E8[] __asm__("rdata_008B38E8");
extern unsigned char rdata_008B3900[] __asm__("rdata_008B3900");
extern unsigned char rdata_008B3918[] __asm__("rdata_008B3918");
extern unsigned char rdata_008B3930[] __asm__("rdata_008B3930");
extern unsigned char rdata_008B3948[] __asm__("rdata_008B3948");
extern unsigned char rdata_008B3960[] __asm__("rdata_008B3960");
extern unsigned char rdata_008B3978[] __asm__("rdata_008B3978");
extern unsigned char rdata_008B3990[] __asm__("rdata_008B3990");
extern unsigned char rdata_008B39A8[] __asm__("rdata_008B39A8");
extern unsigned char rdata_008B39C0[] __asm__("rdata_008B39C0");
extern unsigned char rdata_008B39D8[] __asm__("rdata_008B39D8");
extern unsigned char rdata_008B39F0[] __asm__("rdata_008B39F0");
extern unsigned char rdata_008B3A08[] __asm__("rdata_008B3A08");
extern unsigned char rdata_008B3A20[] __asm__("rdata_008B3A20");
extern unsigned char rdata_008B3A38[] __asm__("rdata_008B3A38");
extern unsigned char rdata_008B3A50[] __asm__("rdata_008B3A50");
extern unsigned char rdata_008B3A68[] __asm__("rdata_008B3A68");
extern unsigned char rdata_008B3A80[] __asm__("rdata_008B3A80");
extern unsigned char rdata_008B3A98[] __asm__("rdata_008B3A98");
extern unsigned char rdata_008B3AB0[] __asm__("rdata_008B3AB0");
extern unsigned char rdata_008B3AC8[] __asm__("rdata_008B3AC8");
extern unsigned char rdata_008B3AE0[] __asm__("rdata_008B3AE0");
extern unsigned char rdata_008B3AF8[] __asm__("rdata_008B3AF8");
extern unsigned char rdata_008B3B10[] __asm__("rdata_008B3B10");
extern unsigned char rdata_008B3B28[] __asm__("rdata_008B3B28");
extern unsigned char rdata_008B3B40[] __asm__("rdata_008B3B40");
extern unsigned char rdata_008B3B58[] __asm__("rdata_008B3B58");
extern unsigned char rdata_008B3B70[] __asm__("rdata_008B3B70");
extern unsigned char rdata_008B3B88[] __asm__("rdata_008B3B88");
extern unsigned char rdata_008B3BA0[] __asm__("rdata_008B3BA0");
extern unsigned char rdata_008B3BB8[] __asm__("rdata_008B3BB8");
extern unsigned char rdata_008B3BD0[] __asm__("rdata_008B3BD0");
extern unsigned char rdata_008B3BE8[] __asm__("rdata_008B3BE8");
extern unsigned char rdata_008B3C00[] __asm__("rdata_008B3C00");
extern unsigned char rdata_008B3C18[] __asm__("rdata_008B3C18");
extern unsigned char rdata_008B3C30[] __asm__("rdata_008B3C30");
extern unsigned char rdata_008B3C48[] __asm__("rdata_008B3C48");
extern unsigned char rdata_008B3C60[] __asm__("rdata_008B3C60");
extern unsigned char rdata_008B3C78[] __asm__("rdata_008B3C78");
extern unsigned char rdata_008B3C88[] __asm__("rdata_008B3C88");
extern unsigned char rdata_008B3C98[] __asm__("rdata_008B3C98");
extern unsigned char rdata_008B3CA8[] __asm__("rdata_008B3CA8");
extern unsigned char rdata_008B3CB8[] __asm__("rdata_008B3CB8");
extern unsigned char rdata_008B3CC4[] __asm__("rdata_008B3CC4");
extern unsigned char rdata_008B3CD4[] __asm__("rdata_008B3CD4");
extern unsigned char rdata_008B3CE0[] __asm__("rdata_008B3CE0");
extern unsigned char rdata_008B3D00[] __asm__("rdata_008B3D00");
extern unsigned char rdata_008B3D20[] __asm__("rdata_008B3D20");
extern unsigned char rdata_008B3D40[] __asm__("rdata_008B3D40");
extern unsigned char rdata_008B3D5C[] __asm__("rdata_008B3D5C");
extern unsigned char rdata_008B3D7C[] __asm__("rdata_008B3D7C");
extern unsigned char rdata_008B3D9C[] __asm__("rdata_008B3D9C");
extern unsigned char rdata_008B3DAC[] __asm__("rdata_008B3DAC");
extern unsigned char rdata_008B3DB4[] __asm__("rdata_008B3DB4");
extern unsigned char rdata_008B3DC0[] __asm__("rdata_008B3DC0");
extern unsigned char rdata_008B3DCC[] __asm__("rdata_008B3DCC");
extern unsigned char rdata_008B3DD8[] __asm__("rdata_008B3DD8");
extern unsigned char rdata_008B3DE4[] __asm__("rdata_008B3DE4");
extern unsigned char rdata_008B3DEC[] __asm__("rdata_008B3DEC");
extern unsigned char rdata_008B3DF4[] __asm__("rdata_008B3DF4");
extern unsigned char rdata_008B3E00[] __asm__("rdata_008B3E00");
extern unsigned char rdata_008B3E0C[] __asm__("rdata_008B3E0C");
extern unsigned char rdata_008B3E18[] __asm__("rdata_008B3E18");
extern unsigned char rdata_008B3E24[] __asm__("rdata_008B3E24");
extern unsigned char rdata_008B3E30[] __asm__("rdata_008B3E30");
extern unsigned char rdata_008B3E3C[] __asm__("rdata_008B3E3C");
extern unsigned char rdata_008B3E48[] __asm__("rdata_008B3E48");
extern unsigned char rdata_008B3E54[] __asm__("rdata_008B3E54");
extern unsigned char rdata_008B3E60[] __asm__("rdata_008B3E60");
extern unsigned char rdata_008B3E6C[] __asm__("rdata_008B3E6C");
extern unsigned char rdata_008B3E80[] __asm__("rdata_008B3E80");
extern unsigned char rdata_008B3E94[] __asm__("rdata_008B3E94");
extern unsigned char rdata_008B3EA4[] __asm__("rdata_008B3EA4");
extern unsigned char rdata_008B3EB8[] __asm__("rdata_008B3EB8");
extern unsigned char rdata_008B3ECC[] __asm__("rdata_008B3ECC");
extern unsigned char rdata_008B3EDC[] __asm__("rdata_008B3EDC");
extern unsigned char rdata_008B3EF4[] __asm__("rdata_008B3EF4");
extern unsigned char rdata_008B3EFC[] __asm__("rdata_008B3EFC");
extern unsigned char rdata_008B3F04[] __asm__("rdata_008B3F04");
extern unsigned char rdata_008B3F18[] __asm__("rdata_008B3F18");
extern unsigned char rdata_008B3F30[] __asm__("rdata_008B3F30");
extern unsigned char rdata_008B3F40[] __asm__("rdata_008B3F40");
extern unsigned char rdata_008B3F58[] __asm__("rdata_008B3F58");
extern unsigned char rdata_008B3F6C[] __asm__("rdata_008B3F6C");
extern unsigned char rdata_008B3F78[] __asm__("rdata_008B3F78");
extern unsigned char rdata_008B3F8C[] __asm__("rdata_008B3F8C");
extern unsigned char rdata_008B3FA0[] __asm__("rdata_008B3FA0");
extern unsigned char rdata_008B3FAC[] __asm__("rdata_008B3FAC");
extern unsigned char rdata_008B3FC0[] __asm__("rdata_008B3FC0");
extern unsigned char rdata_008B3FD8[] __asm__("rdata_008B3FD8");
extern unsigned char rdata_008B3FE8[] __asm__("rdata_008B3FE8");
extern unsigned char rdata_008B4000[] __asm__("rdata_008B4000");
extern unsigned char rdata_008B4010[] __asm__("rdata_008B4010");
extern unsigned char rdata_008B401C[] __asm__("rdata_008B401C");
extern unsigned char rdata_008B402C[] __asm__("rdata_008B402C");
extern unsigned char rdata_008B4040[] __asm__("rdata_008B4040");
extern unsigned char rdata_008B4054[] __asm__("rdata_008B4054");
extern unsigned char rdata_008B4060[] __asm__("rdata_008B4060");
extern unsigned char rdata_008B4078[] __asm__("rdata_008B4078");
extern unsigned char rdata_008B408C[] __asm__("rdata_008B408C");
extern unsigned char rdata_008B40A8[] __asm__("rdata_008B40A8");
extern unsigned char rdata_008B40C4[] __asm__("rdata_008B40C4");
extern unsigned char rdata_008B40E0[] __asm__("rdata_008B40E0");
extern unsigned char rdata_008B40F8[] __asm__("rdata_008B40F8");
extern unsigned char rdata_008B410C[] __asm__("rdata_008B410C");
extern unsigned char rdata_008B411C[] __asm__("rdata_008B411C");
extern unsigned char rdata_008B4134[] __asm__("rdata_008B4134");
extern unsigned char rdata_008B4148[] __asm__("rdata_008B4148");
extern unsigned char rdata_008B415C[] __asm__("rdata_008B415C");
extern unsigned char rdata_008B4170[] __asm__("rdata_008B4170");
extern unsigned char rdata_008B417C[] __asm__("rdata_008B417C");
extern unsigned char rdata_008B4194[] __asm__("rdata_008B4194");
extern unsigned char rdata_008B41AC[] __asm__("rdata_008B41AC");
extern unsigned char rdata_008B41C4[] __asm__("rdata_008B41C4");
extern unsigned char rdata_008B41DC[] __asm__("rdata_008B41DC");
extern unsigned char rdata_008B41F0[] __asm__("rdata_008B41F0");
extern unsigned char rdata_008B4204[] __asm__("rdata_008B4204");
extern unsigned char rdata_008B4218[] __asm__("rdata_008B4218");
extern unsigned char rdata_008B4224[] __asm__("rdata_008B4224");
extern unsigned char rdata_008B4238[] __asm__("rdata_008B4238");
extern unsigned char rdata_008B48F4[] __asm__("rdata_008B48F4");
extern unsigned char rdata_008B4944[] __asm__("rdata_008B4944");
extern unsigned char rdata_008B495C[] __asm__("rdata_008B495C");
extern unsigned char rdata_008B4974[] __asm__("rdata_008B4974");
extern unsigned char rdata_008B4984[] __asm__("rdata_008B4984");
extern unsigned char rdata_008B499C[] __asm__("rdata_008B499C");
extern unsigned char rdata_008B49B4[] __asm__("rdata_008B49B4");
extern unsigned char rdata_008B49CC[] __asm__("rdata_008B49CC");
extern unsigned char rdata_008B49E0[] __asm__("rdata_008B49E0");
extern unsigned char rdata_008B49F4[] __asm__("rdata_008B49F4");
extern unsigned char rdata_008B4A10[] __asm__("rdata_008B4A10");
extern unsigned char rdata_008B4A2C[] __asm__("rdata_008B4A2C");
extern unsigned char rdata_008B4A48[] __asm__("rdata_008B4A48");
extern unsigned char rdata_008B4BEC[] __asm__("rdata_008B4BEC");
extern unsigned char rdata_008B4BFC[] __asm__("rdata_008B4BFC");
extern unsigned char rdata_008B4C0C[] __asm__("rdata_008B4C0C");
extern unsigned char rdata_008B50B0[] __asm__("rdata_008B50B0");
extern unsigned char rdata_008B54AC[] __asm__("rdata_008B54AC");
extern unsigned char rdata_008B54C4[] __asm__("rdata_008B54C4");
extern unsigned char rdata_008B54E0[] __asm__("rdata_008B54E0");
extern unsigned char rdata_008B54F8[] __asm__("rdata_008B54F8");
extern unsigned char rdata_008B5510[] __asm__("rdata_008B5510");
extern unsigned char rdata_008B5524[] __asm__("rdata_008B5524");
extern unsigned char rdata_008B5538[] __asm__("rdata_008B5538");
extern unsigned char rdata_008B5544[] __asm__("rdata_008B5544");
extern unsigned char rdata_008B5558[] __asm__("rdata_008B5558");
extern unsigned char rdata_008B5570[] __asm__("rdata_008B5570");
extern unsigned char rdata_008B5584[] __asm__("rdata_008B5584");
extern unsigned char rdata_008B5598[] __asm__("rdata_008B5598");
extern unsigned char rdata_008B55AC[] __asm__("rdata_008B55AC");
extern unsigned char rdata_008B55C4[] __asm__("rdata_008B55C4");
extern unsigned char rdata_008B55D0[] __asm__("rdata_008B55D0");
extern unsigned char rdata_008B55E4[] __asm__("rdata_008B55E4");
extern unsigned char rdata_008B55F8[] __asm__("rdata_008B55F8");
extern unsigned char rdata_008B5610[] __asm__("rdata_008B5610");
extern unsigned char rdata_008B5624[] __asm__("rdata_008B5624");
extern unsigned char rdata_008B5638[] __asm__("rdata_008B5638");
extern unsigned char rdata_008B5648[] __asm__("rdata_008B5648");
extern unsigned char rdata_008B5660[] __asm__("rdata_008B5660");
extern unsigned char rdata_008B566C[] __asm__("rdata_008B566C");
extern unsigned char rdata_008B567C[] __asm__("rdata_008B567C");
extern unsigned char rdata_008B5688[] __asm__("rdata_008B5688");
extern unsigned char rdata_008B569C[] __asm__("rdata_008B569C");
extern unsigned char rdata_008B57A4[] __asm__("rdata_008B57A4");
extern unsigned char rdata_008B57B8[] __asm__("rdata_008B57B8");
extern unsigned char rdata_008B57C8[] __asm__("rdata_008B57C8");
extern unsigned char rdata_008B57D0[] __asm__("rdata_008B57D0");
extern unsigned char rdata_008B57DC[] __asm__("rdata_008B57DC");
extern unsigned char rdata_008B57E8[] __asm__("rdata_008B57E8");
extern unsigned char rdata_008B57F0[] __asm__("rdata_008B57F0");
extern unsigned char rdata_008B5804[] __asm__("rdata_008B5804");
extern unsigned char rdata_008B5818[] __asm__("rdata_008B5818");
extern unsigned char rdata_008B582C[] __asm__("rdata_008B582C");
extern unsigned char rdata_008B583C[] __asm__("rdata_008B583C");
extern unsigned char rdata_008B5850[] __asm__("rdata_008B5850");
extern unsigned char rdata_008B5864[] __asm__("rdata_008B5864");
extern unsigned char rdata_008B586C[] __asm__("rdata_008B586C");
extern unsigned char rdata_008B58B8[] __asm__("rdata_008B58B8");
extern unsigned char rdata_008B58CC[] __asm__("rdata_008B58CC");
extern unsigned char rdata_008B58DC[] __asm__("rdata_008B58DC");
extern unsigned char rdata_008B58F0[] __asm__("rdata_008B58F0");
extern unsigned char rdata_008B5900[] __asm__("rdata_008B5900");
extern unsigned char rdata_008B5910[] __asm__("rdata_008B5910");
extern unsigned char rdata_008B591C[] __asm__("rdata_008B591C");
extern unsigned char rdata_008B592C[] __asm__("rdata_008B592C");
extern unsigned char rdata_008B593C[] __asm__("rdata_008B593C");
extern unsigned char rdata_008B594C[] __asm__("rdata_008B594C");
extern unsigned char rdata_008B595C[] __asm__("rdata_008B595C");
extern unsigned char rdata_008B596C[] __asm__("rdata_008B596C");
extern unsigned char rdata_008B597C[] __asm__("rdata_008B597C");
extern unsigned char rdata_008B598C[] __asm__("rdata_008B598C");
extern unsigned char rdata_008B599C[] __asm__("rdata_008B599C");
extern unsigned char rdata_008B59AC[] __asm__("rdata_008B59AC");
extern unsigned char rdata_008B59BC[] __asm__("rdata_008B59BC");
extern unsigned char rdata_008B59CC[] __asm__("rdata_008B59CC");
extern unsigned char rdata_008B59DC[] __asm__("rdata_008B59DC");
extern unsigned char rdata_008B59E8[] __asm__("rdata_008B59E8");
extern unsigned char rdata_008B59F4[] __asm__("rdata_008B59F4");
extern unsigned char rdata_008B5E00[] __asm__("rdata_008B5E00");
extern unsigned char rdata_008B5E0C[] __asm__("rdata_008B5E0C");
extern unsigned char rdata_008B5E14[] __asm__("rdata_008B5E14");
extern unsigned char rdata_008B5E20[] __asm__("rdata_008B5E20");
extern unsigned char rdata_008B5E2C[] __asm__("rdata_008B5E2C");
extern unsigned char rdata_008B5E38[] __asm__("rdata_008B5E38");
extern unsigned char rdata_008B5E44[] __asm__("rdata_008B5E44");
extern unsigned char rdata_008B5E50[] __asm__("rdata_008B5E50");
extern unsigned char rdata_008B5E58[] __asm__("rdata_008B5E58");
extern unsigned char rdata_008B5E60[] __asm__("rdata_008B5E60");
extern unsigned char data_008EE4C0[] __asm__("data_008EE4C0");
extern unsigned char data_008F8760[] __asm__("data_008F8760");
extern unsigned char data_008F89D0[] __asm__("data_008F89D0");
extern unsigned char data_008F89D4[] __asm__("data_008F89D4");
extern unsigned char data_008F89D8[] __asm__("data_008F89D8");
extern unsigned char data_008F89DC[] __asm__("data_008F89DC");
extern unsigned char data_008F8AB4[] __asm__("data_008F8AB4");
extern unsigned char data_008F8B5F[] __asm__("data_008F8B5F");
extern unsigned char data_008F8D07[] __asm__("data_008F8D07");
extern unsigned char data_008F8D10[] __asm__("data_008F8D10");
extern unsigned char data_008F8D14[] __asm__("data_008F8D14");
extern unsigned char data_008F8D18[] __asm__("data_008F8D18");
extern unsigned char data_008F8D1C[] __asm__("data_008F8D1C");
extern unsigned char data_008F8D20[] __asm__("data_008F8D20");
extern unsigned char data_008F8D24[] __asm__("data_008F8D24");
extern unsigned char data_008F8D28[] __asm__("data_008F8D28");
extern unsigned char data_008F8D2C[] __asm__("data_008F8D2C");
extern unsigned char data_008F8D30[] __asm__("data_008F8D30");
extern unsigned char data_008F8D34[] __asm__("data_008F8D34");
extern unsigned char data_008F8D9C[] __asm__("data_008F8D9C");
extern unsigned char data_008F8DC8[] __asm__("data_008F8DC8");
extern unsigned char data_008F8DF4[] __asm__("data_008F8DF4");
extern unsigned char data_008F8E08[] __asm__("data_008F8E08");
extern unsigned char data_008F8EE0[] __asm__("data_008F8EE0");
extern unsigned char data_008F8F30[] __asm__("data_008F8F30");
extern unsigned char data_008F8F44[] __asm__("data_008F8F44");
extern unsigned char data_008F8F58[] __asm__("data_008F8F58");
extern unsigned char data_008F8F6C[] __asm__("data_008F8F6C");
extern unsigned char data_008F8F80[] __asm__("data_008F8F80");
extern unsigned char data_008F8F94[] __asm__("data_008F8F94");
extern unsigned char data_008F8FA8[] __asm__("data_008F8FA8");
extern unsigned char data_008F8FB0[] __asm__("data_008F8FB0");
extern unsigned char data_008F8FD8[] __asm__("data_008F8FD8");
extern unsigned char data_00903550[] __asm__("data_00903550");
extern unsigned char data_009044D8[] __asm__("data_009044D8");
extern unsigned char data_009044DC[] __asm__("data_009044DC");
extern unsigned char data_00904930[] __asm__("data_00904930");
extern unsigned char data_00904F38[] __asm__("data_00904F38");
extern unsigned char data_00904F3C[] __asm__("data_00904F3C");
extern unsigned char data_00904F48[] __asm__("data_00904F48");
extern unsigned char data_00904F4C[] __asm__("data_00904F4C");
extern unsigned char data_00904F50[] __asm__("data_00904F50");
extern unsigned char data_00904F58[] __asm__("data_00904F58");
extern unsigned char data_00904F5C[] __asm__("data_00904F5C");
extern unsigned char data_00904F60[] __asm__("data_00904F60");
extern unsigned char data_00904F68[] __asm__("data_00904F68");
extern unsigned char data_00904F6C[] __asm__("data_00904F6C");
extern unsigned char data_00904F70[] __asm__("data_00904F70");
extern unsigned char data_00904F78[] __asm__("data_00904F78");
extern unsigned char data_00904F7C[] __asm__("data_00904F7C");
extern unsigned char data_00904F80[] __asm__("data_00904F80");
extern unsigned char data_009053E0[] __asm__("data_009053E0");
extern unsigned char data_009053E4[] __asm__("data_009053E4");
extern unsigned char data_009053E8[] __asm__("data_009053E8");
extern unsigned char data_009053EC[] __asm__("data_009053EC");
extern unsigned char data_009053F0[] __asm__("data_009053F0");
extern unsigned char data_009053F4[] __asm__("data_009053F4");
extern unsigned char data_009053F8[] __asm__("data_009053F8");
extern unsigned char data_009053FC[] __asm__("data_009053FC");
extern unsigned char data_00905400[] __asm__("data_00905400");
extern unsigned char data_00905404[] __asm__("data_00905404");
extern unsigned char data_00905408[] __asm__("data_00905408");
extern unsigned char data_0090540C[] __asm__("data_0090540C");
extern unsigned char data_00905410[] __asm__("data_00905410");
extern unsigned char data_00905414[] __asm__("data_00905414");
extern unsigned char data_00905418[] __asm__("data_00905418");
extern unsigned char data_0090541C[] __asm__("data_0090541C");
extern unsigned char data_00905420[] __asm__("data_00905420");
extern unsigned char data_00905424[] __asm__("data_00905424");
extern unsigned char data_00905428[] __asm__("data_00905428");
extern unsigned char data_0090542C[] __asm__("data_0090542C");
extern unsigned char data_00905430[] __asm__("data_00905430");
extern unsigned char data_00905434[] __asm__("data_00905434");
extern unsigned char data_00905438[] __asm__("data_00905438");
extern unsigned char data_0090543C[] __asm__("data_0090543C");
extern unsigned char data_00905440[] __asm__("data_00905440");
extern unsigned char data_00905444[] __asm__("data_00905444");
extern unsigned char data_00905448[] __asm__("data_00905448");
extern unsigned char data_0090544C[] __asm__("data_0090544C");
extern unsigned char data_00905450[] __asm__("data_00905450");
extern unsigned char data_00905454[] __asm__("data_00905454");
extern unsigned char data_00905458[] __asm__("data_00905458");
extern unsigned char data_0090545C[] __asm__("data_0090545C");
extern unsigned char data_00905460[] __asm__("data_00905460");
extern unsigned char data_00905464[] __asm__("data_00905464");
extern unsigned char data_00905468[] __asm__("data_00905468");
extern unsigned char data_0090546C[] __asm__("data_0090546C");
extern unsigned char data_00905470[] __asm__("data_00905470");
extern unsigned char data_00905474[] __asm__("data_00905474");
extern unsigned char data_00905478[] __asm__("data_00905478");
extern unsigned char data_0090547C[] __asm__("data_0090547C");
extern unsigned char data_00905480[] __asm__("data_00905480");
extern unsigned char data_00905484[] __asm__("data_00905484");
extern unsigned char data_00905488[] __asm__("data_00905488");
extern unsigned char data_0090548C[] __asm__("data_0090548C");
extern unsigned char data_00905490[] __asm__("data_00905490");
extern unsigned char data_00905494[] __asm__("data_00905494");
extern unsigned char data_00905498[] __asm__("data_00905498");
extern unsigned char data_0090549C[] __asm__("data_0090549C");
extern unsigned char data_009054A0[] __asm__("data_009054A0");
extern unsigned char data_009054A4[] __asm__("data_009054A4");
extern unsigned char data_009054A8[] __asm__("data_009054A8");
extern unsigned char data_009054AC[] __asm__("data_009054AC");
extern unsigned char data_009054B0[] __asm__("data_009054B0");
extern unsigned char data_009054B4[] __asm__("data_009054B4");
extern unsigned char data_009054B8[] __asm__("data_009054B8");
extern unsigned char data_009054BC[] __asm__("data_009054BC");
extern unsigned char data_009054C0[] __asm__("data_009054C0");
extern unsigned char data_009054C4[] __asm__("data_009054C4");
extern unsigned char data_009054C8[] __asm__("data_009054C8");
extern unsigned char data_009054CC[] __asm__("data_009054CC");
extern unsigned char data_009054D0[] __asm__("data_009054D0");
extern unsigned char data_009054D4[] __asm__("data_009054D4");
extern unsigned char data_009054D8[] __asm__("data_009054D8");
extern unsigned char data_009054DC[] __asm__("data_009054DC");
extern unsigned char data_009054E0[] __asm__("data_009054E0");
extern unsigned char data_009054E4[] __asm__("data_009054E4");
extern unsigned char data_009054E8[] __asm__("data_009054E8");
extern unsigned char data_009054EC[] __asm__("data_009054EC");
extern unsigned char data_009054F0[] __asm__("data_009054F0");
extern unsigned char data_009054F4[] __asm__("data_009054F4");
extern unsigned char data_009054F8[] __asm__("data_009054F8");
extern unsigned char data_009054FC[] __asm__("data_009054FC");
extern unsigned char data_00905500[] __asm__("data_00905500");
extern unsigned char data_00905504[] __asm__("data_00905504");
extern unsigned char data_00905508[] __asm__("data_00905508");
extern unsigned char data_0090550C[] __asm__("data_0090550C");
extern unsigned char data_00905510[] __asm__("data_00905510");
extern unsigned char data_00905514[] __asm__("data_00905514");
extern unsigned char data_00905518[] __asm__("data_00905518");
extern unsigned char data_0090551C[] __asm__("data_0090551C");
extern unsigned char data_00905520[] __asm__("data_00905520");
extern unsigned char data_00905524[] __asm__("data_00905524");
extern unsigned char data_00905528[] __asm__("data_00905528");
extern unsigned char data_0090552C[] __asm__("data_0090552C");
extern unsigned char data_00905530[] __asm__("data_00905530");
extern unsigned char data_00905534[] __asm__("data_00905534");
extern unsigned char data_00905538[] __asm__("data_00905538");
extern unsigned char data_0090553C[] __asm__("data_0090553C");
extern unsigned char data_00905540[] __asm__("data_00905540");
extern unsigned char data_00905544[] __asm__("data_00905544");
extern unsigned char data_00905548[] __asm__("data_00905548");
extern unsigned char data_0090554C[] __asm__("data_0090554C");
extern unsigned char data_00905550[] __asm__("data_00905550");
extern unsigned char data_00905554[] __asm__("data_00905554");
extern unsigned char data_00905558[] __asm__("data_00905558");
extern unsigned char data_0090555C[] __asm__("data_0090555C");
extern unsigned char data_00905560[] __asm__("data_00905560");
extern unsigned char data_00905564[] __asm__("data_00905564");
extern unsigned char data_00905568[] __asm__("data_00905568");
extern unsigned char data_0090556C[] __asm__("data_0090556C");
extern unsigned char data_00905570[] __asm__("data_00905570");
extern unsigned char data_00905574[] __asm__("data_00905574");
extern unsigned char data_00905578[] __asm__("data_00905578");
extern unsigned char data_0090557C[] __asm__("data_0090557C");
extern unsigned char data_00905580[] __asm__("data_00905580");
extern unsigned char data_00905584[] __asm__("data_00905584");
extern unsigned char data_00905588[] __asm__("data_00905588");
extern unsigned char data_0090558C[] __asm__("data_0090558C");
extern unsigned char data_00905590[] __asm__("data_00905590");
extern unsigned char data_00905594[] __asm__("data_00905594");
extern unsigned char data_00905598[] __asm__("data_00905598");
extern unsigned char data_0090559C[] __asm__("data_0090559C");
extern unsigned char data_009055A0[] __asm__("data_009055A0");
extern unsigned char data_009055A4[] __asm__("data_009055A4");
extern unsigned char data_009055A8[] __asm__("data_009055A8");
extern unsigned char data_009055AC[] __asm__("data_009055AC");
extern unsigned char data_009055B0[] __asm__("data_009055B0");
extern unsigned char data_009055B4[] __asm__("data_009055B4");
extern unsigned char data_009055B8[] __asm__("data_009055B8");
extern unsigned char data_009055BC[] __asm__("data_009055BC");
extern unsigned char data_009055C0[] __asm__("data_009055C0");
extern unsigned char data_009055C4[] __asm__("data_009055C4");
extern unsigned char data_009055C8[] __asm__("data_009055C8");
extern unsigned char data_009055CC[] __asm__("data_009055CC");
extern unsigned char data_009055D0[] __asm__("data_009055D0");
extern unsigned char data_009055D4[] __asm__("data_009055D4");
extern unsigned char data_009055D8[] __asm__("data_009055D8");
extern unsigned char data_009055DC[] __asm__("data_009055DC");
extern unsigned char data_009055E0[] __asm__("data_009055E0");
extern unsigned char data_009055E4[] __asm__("data_009055E4");
extern unsigned char data_009055E8[] __asm__("data_009055E8");
extern unsigned char data_009055EC[] __asm__("data_009055EC");
extern unsigned char data_009055F0[] __asm__("data_009055F0");
extern unsigned char data_009055F4[] __asm__("data_009055F4");
extern unsigned char data_009055F8[] __asm__("data_009055F8");
extern unsigned char data_009055FC[] __asm__("data_009055FC");
extern unsigned char data_00905600[] __asm__("data_00905600");
extern unsigned char data_00905604[] __asm__("data_00905604");
extern unsigned char data_00905608[] __asm__("data_00905608");
extern unsigned char data_0090560C[] __asm__("data_0090560C");
extern unsigned char data_00905610[] __asm__("data_00905610");
extern unsigned char data_00905614[] __asm__("data_00905614");
extern unsigned char data_00905618[] __asm__("data_00905618");
extern unsigned char data_0090561C[] __asm__("data_0090561C");
extern unsigned char data_00905620[] __asm__("data_00905620");
extern unsigned char data_00905624[] __asm__("data_00905624");
extern unsigned char data_00905628[] __asm__("data_00905628");
extern unsigned char data_0090562C[] __asm__("data_0090562C");
extern unsigned char data_00905630[] __asm__("data_00905630");
extern unsigned char data_00905634[] __asm__("data_00905634");
extern unsigned char data_00905638[] __asm__("data_00905638");
extern unsigned char data_0090563C[] __asm__("data_0090563C");
extern unsigned char data_00905640[] __asm__("data_00905640");
extern unsigned char data_00905644[] __asm__("data_00905644");
extern unsigned char data_00905648[] __asm__("data_00905648");
extern unsigned char data_0090564C[] __asm__("data_0090564C");
extern unsigned char data_00905650[] __asm__("data_00905650");
extern unsigned char data_00905654[] __asm__("data_00905654");
extern unsigned char data_00905658[] __asm__("data_00905658");
extern unsigned char data_0090565C[] __asm__("data_0090565C");
extern unsigned char data_00905660[] __asm__("data_00905660");
extern unsigned char data_00905664[] __asm__("data_00905664");
extern unsigned char data_00905668[] __asm__("data_00905668");
extern unsigned char data_0090566C[] __asm__("data_0090566C");
extern unsigned char data_00905670[] __asm__("data_00905670");
extern unsigned char data_00905674[] __asm__("data_00905674");
extern unsigned char data_00905678[] __asm__("data_00905678");
extern unsigned char data_0090567C[] __asm__("data_0090567C");
extern unsigned char data_00905680[] __asm__("data_00905680");
extern unsigned char data_00905684[] __asm__("data_00905684");
extern unsigned char data_00905688[] __asm__("data_00905688");
extern unsigned char data_0090568C[] __asm__("data_0090568C");
extern unsigned char data_00905690[] __asm__("data_00905690");
extern unsigned char data_00905694[] __asm__("data_00905694");
extern unsigned char data_00905698[] __asm__("data_00905698");
extern unsigned char data_0090569C[] __asm__("data_0090569C");
extern unsigned char data_009056A0[] __asm__("data_009056A0");
extern unsigned char data_009056A4[] __asm__("data_009056A4");
extern unsigned char data_009056A8[] __asm__("data_009056A8");
extern unsigned char data_009056AC[] __asm__("data_009056AC");
extern unsigned char data_009056B0[] __asm__("data_009056B0");
extern unsigned char data_009056B4[] __asm__("data_009056B4");
extern unsigned char data_009056B8[] __asm__("data_009056B8");
extern unsigned char data_009056BC[] __asm__("data_009056BC");
extern unsigned char data_009056C0[] __asm__("data_009056C0");
extern unsigned char data_009056C4[] __asm__("data_009056C4");
extern unsigned char data_009056C8[] __asm__("data_009056C8");
extern unsigned char data_009056CC[] __asm__("data_009056CC");
extern unsigned char data_009056D0[] __asm__("data_009056D0");
extern unsigned char data_009056D4[] __asm__("data_009056D4");
extern unsigned char data_009056D8[] __asm__("data_009056D8");
extern unsigned char data_009056DC[] __asm__("data_009056DC");
extern unsigned char data_009056E0[] __asm__("data_009056E0");
extern unsigned char data_009056E4[] __asm__("data_009056E4");
extern unsigned char data_009056E8[] __asm__("data_009056E8");
extern unsigned char data_009056EC[] __asm__("data_009056EC");
extern unsigned char data_009056F0[] __asm__("data_009056F0");
extern unsigned char data_009056F4[] __asm__("data_009056F4");
extern unsigned char data_009056F8[] __asm__("data_009056F8");
extern unsigned char data_009056FC[] __asm__("data_009056FC");
extern unsigned char data_00905700[] __asm__("data_00905700");
extern unsigned char data_00905704[] __asm__("data_00905704");
extern unsigned char data_00905708[] __asm__("data_00905708");
extern unsigned char data_0090570C[] __asm__("data_0090570C");
extern unsigned char data_00905710[] __asm__("data_00905710");
extern unsigned char data_00905714[] __asm__("data_00905714");
extern unsigned char data_00905718[] __asm__("data_00905718");
extern unsigned char data_0090571C[] __asm__("data_0090571C");
extern unsigned char data_00905720[] __asm__("data_00905720");
extern unsigned char data_00905724[] __asm__("data_00905724");
extern unsigned char data_00905728[] __asm__("data_00905728");
extern unsigned char data_0090572C[] __asm__("data_0090572C");
extern unsigned char data_00905730[] __asm__("data_00905730");
extern unsigned char data_00905734[] __asm__("data_00905734");
extern unsigned char data_00905738[] __asm__("data_00905738");
extern unsigned char data_0090573C[] __asm__("data_0090573C");
extern unsigned char data_00905740[] __asm__("data_00905740");
extern unsigned char data_00905744[] __asm__("data_00905744");
extern unsigned char data_00905748[] __asm__("data_00905748");
extern unsigned char data_0090574C[] __asm__("data_0090574C");
extern unsigned char data_00905750[] __asm__("data_00905750");
extern unsigned char data_00905754[] __asm__("data_00905754");
extern unsigned char data_00905758[] __asm__("data_00905758");
extern unsigned char data_0090575C[] __asm__("data_0090575C");
extern unsigned char data_00905760[] __asm__("data_00905760");
extern unsigned char data_00905764[] __asm__("data_00905764");
extern unsigned char data_00905768[] __asm__("data_00905768");
extern unsigned char data_0090576C[] __asm__("data_0090576C");
extern unsigned char data_00905770[] __asm__("data_00905770");
extern unsigned char data_00905774[] __asm__("data_00905774");
extern unsigned char data_00905778[] __asm__("data_00905778");
extern unsigned char data_0090577C[] __asm__("data_0090577C");
extern unsigned char data_00905780[] __asm__("data_00905780");
extern unsigned char data_00905784[] __asm__("data_00905784");
extern unsigned char data_00905788[] __asm__("data_00905788");
extern unsigned char data_0090578C[] __asm__("data_0090578C");
extern unsigned char data_00905790[] __asm__("data_00905790");
extern unsigned char data_00905794[] __asm__("data_00905794");
extern unsigned char data_00905798[] __asm__("data_00905798");
extern unsigned char data_0090579C[] __asm__("data_0090579C");
extern unsigned char data_009057A0[] __asm__("data_009057A0");
extern unsigned char data_009057A4[] __asm__("data_009057A4");
extern unsigned char data_009057A8[] __asm__("data_009057A8");
extern unsigned char data_009057AC[] __asm__("data_009057AC");
extern unsigned char data_009057B0[] __asm__("data_009057B0");
extern unsigned char data_009057B4[] __asm__("data_009057B4");
extern unsigned char data_009057B8[] __asm__("data_009057B8");
extern unsigned char data_009057BC[] __asm__("data_009057BC");
extern unsigned char data_009057C0[] __asm__("data_009057C0");
extern unsigned char data_009057C4[] __asm__("data_009057C4");
extern unsigned char data_009057C8[] __asm__("data_009057C8");
extern unsigned char data_009057CC[] __asm__("data_009057CC");
extern unsigned char data_009057D0[] __asm__("data_009057D0");
extern unsigned char data_009057D4[] __asm__("data_009057D4");
extern unsigned char data_009057D8[] __asm__("data_009057D8");
extern unsigned char data_009057DC[] __asm__("data_009057DC");
extern unsigned char data_009057E0[] __asm__("data_009057E0");
extern unsigned char data_009057E4[] __asm__("data_009057E4");
extern unsigned char data_009057E8[] __asm__("data_009057E8");
extern unsigned char data_009057EC[] __asm__("data_009057EC");
extern unsigned char data_009057F0[] __asm__("data_009057F0");
extern unsigned char data_009057F4[] __asm__("data_009057F4");
extern unsigned char data_009057F8[] __asm__("data_009057F8");
extern unsigned char data_00905960[] __asm__("data_00905960");
extern unsigned char data_00905964[] __asm__("data_00905964");
extern unsigned char data_00905968[] __asm__("data_00905968");
extern unsigned char data_0090596C[] __asm__("data_0090596C");
extern unsigned char data_00905970[] __asm__("data_00905970");
extern unsigned char data_00905978[] __asm__("data_00905978");
extern unsigned char data_00905980[] __asm__("data_00905980");
extern unsigned char data_00905984[] __asm__("data_00905984");
extern unsigned char data_00905988[] __asm__("data_00905988");
extern unsigned char data_0090598C[] __asm__("data_0090598C");
extern unsigned char data_00905990[] __asm__("data_00905990");
extern unsigned char data_00905998[] __asm__("data_00905998");
extern unsigned char data_009059A0[] __asm__("data_009059A0");
extern unsigned char data_009059A4[] __asm__("data_009059A4");
extern unsigned char data_009059A8[] __asm__("data_009059A8");
extern unsigned char data_009059AC[] __asm__("data_009059AC");
extern unsigned char data_009059B0[] __asm__("data_009059B0");
extern unsigned char data_009059B8[] __asm__("data_009059B8");
extern unsigned char data_009059C0[] __asm__("data_009059C0");
extern unsigned char data_009059C4[] __asm__("data_009059C4");
extern unsigned char data_009059C8[] __asm__("data_009059C8");
extern unsigned char data_009059CC[] __asm__("data_009059CC");
extern unsigned char data_009059D0[] __asm__("data_009059D0");
extern unsigned char data_009059D8[] __asm__("data_009059D8");
extern unsigned char data_009059E0[] __asm__("data_009059E0");
extern unsigned char data_009059E4[] __asm__("data_009059E4");
extern unsigned char data_009059E8[] __asm__("data_009059E8");
extern unsigned char data_009059EC[] __asm__("data_009059EC");
extern unsigned char data_009059F0[] __asm__("data_009059F0");
extern unsigned char data_009059F8[] __asm__("data_009059F8");
extern unsigned char data_00905A00[] __asm__("data_00905A00");
extern unsigned char data_00905A04[] __asm__("data_00905A04");
extern unsigned char data_00905A08[] __asm__("data_00905A08");
extern unsigned char data_00905A0C[] __asm__("data_00905A0C");
extern unsigned char data_00905A10[] __asm__("data_00905A10");
extern unsigned char data_00905A18[] __asm__("data_00905A18");
extern unsigned char data_00905A20[] __asm__("data_00905A20");
extern unsigned char data_00905A24[] __asm__("data_00905A24");
extern unsigned char data_00905A28[] __asm__("data_00905A28");
extern unsigned char data_00905A2C[] __asm__("data_00905A2C");
extern unsigned char data_00905A30[] __asm__("data_00905A30");
extern unsigned char data_00905A38[] __asm__("data_00905A38");
extern unsigned char data_00905A40[] __asm__("data_00905A40");
extern unsigned char data_00905A44[] __asm__("data_00905A44");
extern unsigned char data_00905A48[] __asm__("data_00905A48");
extern unsigned char data_00905A4C[] __asm__("data_00905A4C");
extern unsigned char data_00905A50[] __asm__("data_00905A50");
extern unsigned char data_00905A58[] __asm__("data_00905A58");
extern unsigned char data_00905A60[] __asm__("data_00905A60");
extern unsigned char data_00905A64[] __asm__("data_00905A64");
extern unsigned char data_00905A68[] __asm__("data_00905A68");
extern unsigned char data_00905A6C[] __asm__("data_00905A6C");
extern unsigned char data_00905A70[] __asm__("data_00905A70");
extern unsigned char data_00905A78[] __asm__("data_00905A78");
extern unsigned char data_00905A80[] __asm__("data_00905A80");
extern unsigned char data_00905A84[] __asm__("data_00905A84");
extern unsigned char data_00905A88[] __asm__("data_00905A88");
extern unsigned char data_00905A8C[] __asm__("data_00905A8C");
extern unsigned char data_00905A90[] __asm__("data_00905A90");
extern unsigned char data_00905A98[] __asm__("data_00905A98");
extern unsigned char data_00905AA0[] __asm__("data_00905AA0");
extern unsigned char data_00905AA4[] __asm__("data_00905AA4");
extern unsigned char data_00905AA8[] __asm__("data_00905AA8");
extern unsigned char data_00905AAC[] __asm__("data_00905AAC");
extern unsigned char data_00905AB0[] __asm__("data_00905AB0");
extern unsigned char data_00905AB8[] __asm__("data_00905AB8");
extern unsigned char data_00905AC0[] __asm__("data_00905AC0");
extern unsigned char data_00905AC4[] __asm__("data_00905AC4");
extern unsigned char data_00905AC8[] __asm__("data_00905AC8");
extern unsigned char data_00905ACC[] __asm__("data_00905ACC");
extern unsigned char data_00905AD0[] __asm__("data_00905AD0");
extern unsigned char data_00905AD8[] __asm__("data_00905AD8");
extern unsigned char data_00905AE0[] __asm__("data_00905AE0");
extern unsigned char data_00905AE4[] __asm__("data_00905AE4");
extern unsigned char data_00905AE8[] __asm__("data_00905AE8");
extern unsigned char data_00905AEC[] __asm__("data_00905AEC");
extern unsigned char data_00905AF0[] __asm__("data_00905AF0");
extern unsigned char data_00905AF8[] __asm__("data_00905AF8");
extern unsigned char data_00905B00[] __asm__("data_00905B00");
extern unsigned char data_00905B04[] __asm__("data_00905B04");
extern unsigned char data_00905B08[] __asm__("data_00905B08");
extern unsigned char data_00905B0C[] __asm__("data_00905B0C");
extern unsigned char data_00905B10[] __asm__("data_00905B10");
extern unsigned char data_00905B18[] __asm__("data_00905B18");
extern unsigned char data_00905B20[] __asm__("data_00905B20");
extern unsigned char data_00905B24[] __asm__("data_00905B24");
extern unsigned char data_00905B28[] __asm__("data_00905B28");
extern unsigned char data_00905B2C[] __asm__("data_00905B2C");
extern unsigned char data_00905B30[] __asm__("data_00905B30");
extern unsigned char data_00905B38[] __asm__("data_00905B38");
extern unsigned char data_00905B40[] __asm__("data_00905B40");
extern unsigned char data_00905B44[] __asm__("data_00905B44");
extern unsigned char data_00905B48[] __asm__("data_00905B48");
extern unsigned char data_00905B4C[] __asm__("data_00905B4C");
extern unsigned char data_00905B50[] __asm__("data_00905B50");
extern unsigned char data_00905B58[] __asm__("data_00905B58");
extern unsigned char data_00905B60[] __asm__("data_00905B60");
extern unsigned char data_00905B64[] __asm__("data_00905B64");
extern unsigned char data_00905B68[] __asm__("data_00905B68");
extern unsigned char data_00905B6C[] __asm__("data_00905B6C");
extern unsigned char data_00905B70[] __asm__("data_00905B70");
extern unsigned char data_00905B78[] __asm__("data_00905B78");
extern unsigned char data_00905B80[] __asm__("data_00905B80");
extern unsigned char data_00905B84[] __asm__("data_00905B84");
extern unsigned char data_00905B88[] __asm__("data_00905B88");
extern unsigned char data_00905B8C[] __asm__("data_00905B8C");
extern unsigned char data_00905B90[] __asm__("data_00905B90");
extern unsigned char data_00905B98[] __asm__("data_00905B98");
extern unsigned char data_00905BA0[] __asm__("data_00905BA0");
extern unsigned char data_00905BA4[] __asm__("data_00905BA4");
extern unsigned char data_00905BA8[] __asm__("data_00905BA8");
extern unsigned char data_00905BAC[] __asm__("data_00905BAC");
extern unsigned char data_00905BB0[] __asm__("data_00905BB0");
extern unsigned char data_00905BB8[] __asm__("data_00905BB8");
extern unsigned char data_00905BC0[] __asm__("data_00905BC0");
extern unsigned char data_00905BC4[] __asm__("data_00905BC4");
extern unsigned char data_00905BC8[] __asm__("data_00905BC8");
extern unsigned char data_00905BCC[] __asm__("data_00905BCC");
extern unsigned char data_00905BD0[] __asm__("data_00905BD0");
extern unsigned char data_00905BD8[] __asm__("data_00905BD8");
extern unsigned char data_00905BE0[] __asm__("data_00905BE0");
extern unsigned char data_00905BE4[] __asm__("data_00905BE4");
extern unsigned char data_00905BE8[] __asm__("data_00905BE8");
extern unsigned char data_00905BEC[] __asm__("data_00905BEC");
extern unsigned char data_00905BF0[] __asm__("data_00905BF0");
extern unsigned char data_00905BF8[] __asm__("data_00905BF8");
extern unsigned char data_00905C00[] __asm__("data_00905C00");
extern unsigned char data_00905C04[] __asm__("data_00905C04");
extern unsigned char data_00905C08[] __asm__("data_00905C08");
extern unsigned char data_00905C0C[] __asm__("data_00905C0C");
extern unsigned char data_00905C10[] __asm__("data_00905C10");
extern unsigned char data_00905CA0[] __asm__("data_00905CA0");
extern unsigned char data_00905CA4[] __asm__("data_00905CA4");
extern unsigned char data_00905CA8[] __asm__("data_00905CA8");
extern unsigned char data_00905CAC[] __asm__("data_00905CAC");
extern unsigned char data_00905E20[] __asm__("data_00905E20");
extern unsigned char bss_0091132C[] __asm__("bss_0091132C");
extern unsigned char bss_00926164[] __asm__("bss_00926164");
extern unsigned char bss_00926168[] __asm__("bss_00926168");
extern unsigned char bss_0092617C[] __asm__("bss_0092617C");
extern unsigned char bss_00926180[] __asm__("bss_00926180");
extern unsigned char bss_00926190[] __asm__("bss_00926190");
extern unsigned char bss_009261A0[] __asm__("bss_009261A0");
extern unsigned char bss_009261A4[] __asm__("bss_009261A4");
extern unsigned char bss_009261C0[] __asm__("bss_009261C0");
extern unsigned char bss_0092C568[] __asm__("bss_0092C568");
extern unsigned char bss_0092C57C[] __asm__("bss_0092C57C");
extern unsigned char bss_0092C580[] __asm__("bss_0092C580");
extern unsigned char bss_0092C590[] __asm__("bss_0092C590");
extern unsigned char bss_0092C618[] __asm__("bss_0092C618");
extern unsigned char bss_0092C670[] __asm__("bss_0092C670");
extern unsigned char bss_0092C718[] __asm__("bss_0092C718");
extern unsigned char bss_00937548[] __asm__("bss_00937548");
extern unsigned char bss_009376C8[] __asm__("bss_009376C8");
extern unsigned char bss_009377FC[] __asm__("bss_009377FC");
extern unsigned char bss_00937804[] __asm__("bss_00937804");
extern unsigned char bss_00938210[] __asm__("bss_00938210");
extern unsigned char bss_00938214[] __asm__("bss_00938214");
extern unsigned char bss_0093839C[] __asm__("bss_0093839C");
extern unsigned char bss_009383A8[] __asm__("bss_009383A8");
extern unsigned char bss_009383B0[] __asm__("bss_009383B0");
extern unsigned char bss_009384B0[] __asm__("bss_009384B0");
extern unsigned char bss_009AF270[] __asm__("bss_009AF270");
extern unsigned char bss_009AF274[] __asm__("bss_009AF274");
extern unsigned char bss_009B0910[] __asm__("bss_009B0910");
extern unsigned char bss_009B0968[] __asm__("bss_009B0968");
extern unsigned char bss_009B098C[] __asm__("bss_009B098C");
extern unsigned char bss_009B0990[] __asm__("bss_009B0990");
extern unsigned char bss_009B09DC[] __asm__("bss_009B09DC");
extern unsigned char bss_009B0BD8[] __asm__("bss_009B0BD8");
extern unsigned char bss_009B2AC0[] __asm__("bss_009B2AC0");
extern unsigned char bss_009B3670[] __asm__("bss_009B3670");
extern unsigned char bss_009B3678[] __asm__("bss_009B3678");
extern unsigned char bss_009B367C[] __asm__("bss_009B367C");
extern unsigned char bss_009B3680[] __asm__("bss_009B3680");
extern unsigned char bss_009B3684[] __asm__("bss_009B3684");
extern unsigned char bss_009B3688[] __asm__("bss_009B3688");
extern unsigned char bss_009B368C[] __asm__("bss_009B368C");
extern unsigned char bss_009B3690[] __asm__("bss_009B3690");
extern unsigned char bss_009B3694[] __asm__("bss_009B3694");
extern unsigned char bss_009B3698[] __asm__("bss_009B3698");
extern unsigned char bss_009B369C[] __asm__("bss_009B369C");
extern unsigned char bss_009B36A0[] __asm__("bss_009B36A0");
extern unsigned char bss_009B36A4[] __asm__("bss_009B36A4");
extern unsigned char bss_009B36A8[] __asm__("bss_009B36A8");
extern unsigned char bss_009B36AC[] __asm__("bss_009B36AC");
extern unsigned char bss_009B36B0[] __asm__("bss_009B36B0");
extern unsigned char bss_009B36B4[] __asm__("bss_009B36B4");
extern unsigned char bss_009B36B8[] __asm__("bss_009B36B8");
extern unsigned char bss_009B36BC[] __asm__("bss_009B36BC");
extern unsigned char bss_009B36C0[] __asm__("bss_009B36C0");
extern unsigned char bss_009B36C4[] __asm__("bss_009B36C4");
extern unsigned char bss_009B36C8[] __asm__("bss_009B36C8");
extern unsigned char bss_009B36CC[] __asm__("bss_009B36CC");
extern unsigned char bss_009B36D0[] __asm__("bss_009B36D0");
extern unsigned char bss_009B36D4[] __asm__("bss_009B36D4");
extern unsigned char bss_009B3760[] __asm__("bss_009B3760");
extern unsigned char bss_009B3764[] __asm__("bss_009B3764");
extern unsigned char bss_009B3768[] __asm__("bss_009B3768");
extern unsigned char bss_009B376C[] __asm__("bss_009B376C");
extern unsigned char bss_009B9E50[] __asm__("bss_009B9E50");
extern unsigned char bss_009B9E54[] __asm__("bss_009B9E54");
extern unsigned char rdata_008ABF34[] __asm__("rdata_008ABF34");
extern unsigned char rdata_008AC448[] __asm__("rdata_008AC448");
extern unsigned char rdata_008AC788[] __asm__("rdata_008AC788");
extern unsigned char simpleRigidBodyFactoryName[] __asm__("simpleRigidBodyFactoryName");
extern unsigned char physicsObjectInterfaceTables[] __asm__("physicsObjectInterfaceTables");
extern unsigned char registeredRigidBodyInterfaceTables[] __asm__("registeredRigidBodyInterfaceTables");
extern unsigned char vehicleRenderTurnConstants[] __asm__("vehicleRenderTurnConstants");
extern unsigned char hugeTrafficResourceName[] __asm__("hugeTrafficResourceName");
extern unsigned char bigTrafficResourceName[] __asm__("bigTrafficResourceName");
extern unsigned char trafficAndCopResourceNames[] __asm__("trafficAndCopResourceNames");
extern unsigned char racingResourceName[] __asm__("racingResourceName");
extern unsigned char rearDefrosterPartName[] __asm__("rearDefrosterPartName");
extern unsigned char frontWindowPartName[] __asm__("frontWindowPartName");
extern unsigned char rearSideCullPartName[] __asm__("rearSideCullPartName");
extern unsigned char frontSideCullPartName[] __asm__("frontSideCullPartName");
extern unsigned char leftRearBrakeCullPartName[] __asm__("leftRearBrakeCullPartName");
extern unsigned char rightRearBrakeCullPartName[] __asm__("rightRearBrakeCullPartName");
extern unsigned char rightFrontBrakeCullPartName[] __asm__("rightFrontBrakeCullPartName");
extern unsigned char leftFrontBrakeCullPartName[] __asm__("leftFrontBrakeCullPartName");
extern unsigned char leftRearTireCullPartName[] __asm__("leftRearTireCullPartName");
extern unsigned char rightRearTireCullPartName[] __asm__("rightRearTireCullPartName");
extern unsigned char rightFrontTireCullPartName[] __asm__("rightFrontTireCullPartName");
extern unsigned char leftFrontTireCullPartName[] __asm__("leftFrontTireCullPartName");
}  // namespace raw

// The original's address of each label: the label is the address.
namespace at {
inline constexpr unsigned carRenderReachAndLodThreshold = 0x008B2F7Cu;
inline constexpr unsigned carUpgradeWeights = 0x008F8928u;
inline constexpr unsigned copLightFlickerCounter = 0x009B3714u;
inline constexpr unsigned tireStateRegistry = 0x009B3520u;
inline constexpr unsigned currentWorldUpdateActivity = 0x0092C664u;
inline constexpr unsigned bss_0092616C = 0x0092616Cu;
inline constexpr unsigned bss_00937808 = 0x00937808u;
inline constexpr unsigned rdata_00890EC4 = 0x00890EC4u;
inline constexpr unsigned rdata_00894AC8 = 0x00894AC8u;
inline constexpr unsigned rdata_00895408 = 0x00895408u;
inline constexpr unsigned rdata_008A9330 = 0x008A9330u;
inline constexpr unsigned rdata_008A9348 = 0x008A9348u;
inline constexpr unsigned rdata_008A9394 = 0x008A9394u;
inline constexpr unsigned rdata_008A93DC = 0x008A93DCu;
inline constexpr unsigned rdata_008A94B4 = 0x008A94B4u;
inline constexpr unsigned rdata_008A94B8 = 0x008A94B8u;
inline constexpr unsigned rdata_008A9504 = 0x008A9504u;
inline constexpr unsigned rdata_008A9770 = 0x008A9770u;
inline constexpr unsigned rdata_008A98D0 = 0x008A98D0u;
inline constexpr unsigned rdata_008A9950 = 0x008A9950u;
inline constexpr unsigned rdata_008A9A20 = 0x008A9A20u;
inline constexpr unsigned rdata_008A9A24 = 0x008A9A24u;
inline constexpr unsigned rdata_008A9A74 = 0x008A9A74u;
inline constexpr unsigned rdata_008A9A78 = 0x008A9A78u;
inline constexpr unsigned rdata_008A9CB8 = 0x008A9CB8u;
inline constexpr unsigned rdata_008AA24C = 0x008AA24Cu;
inline constexpr unsigned rdata_008AA25C = 0x008AA25Cu;
inline constexpr unsigned rdata_008AA26C = 0x008AA26Cu;
inline constexpr unsigned rdata_008AA288 = 0x008AA288u;
inline constexpr unsigned rdata_008AA298 = 0x008AA298u;
inline constexpr unsigned rdata_008AA2A4 = 0x008AA2A4u;
inline constexpr unsigned rdata_008AA2B0 = 0x008AA2B0u;
inline constexpr unsigned rdata_008AA2C0 = 0x008AA2C0u;
inline constexpr unsigned rdata_008AA7FC = 0x008AA7FCu;
inline constexpr unsigned rdata_008AA808 = 0x008AA808u;
inline constexpr unsigned rdata_008AA810 = 0x008AA810u;
inline constexpr unsigned rdata_008AA828 = 0x008AA828u;
inline constexpr unsigned rdata_008AA940 = 0x008AA940u;
inline constexpr unsigned rdata_008AABD4 = 0x008AABD4u;
inline constexpr unsigned rdata_008AAC18 = 0x008AAC18u;
inline constexpr unsigned rdata_008AAC40 = 0x008AAC40u;
inline constexpr unsigned rdata_008AAC54 = 0x008AAC54u;
inline constexpr unsigned rdata_008AAC64 = 0x008AAC64u;
inline constexpr unsigned rdata_008AAC70 = 0x008AAC70u;
inline constexpr unsigned rdata_008AAC78 = 0x008AAC78u;
inline constexpr unsigned rdata_008AAC80 = 0x008AAC80u;
inline constexpr unsigned rdata_008AAC84 = 0x008AAC84u;
inline constexpr unsigned rdata_008AAC8C = 0x008AAC8Cu;
inline constexpr unsigned rdata_008AAC94 = 0x008AAC94u;
inline constexpr unsigned rdata_008AAC9C = 0x008AAC9Cu;
inline constexpr unsigned rdata_008AACC8 = 0x008AACC8u;
inline constexpr unsigned rdata_008AACDC = 0x008AACDCu;
inline constexpr unsigned rdata_008AACEC = 0x008AACECu;
inline constexpr unsigned rdata_008AAD28 = 0x008AAD28u;
inline constexpr unsigned rdata_008AAD30 = 0x008AAD30u;
inline constexpr unsigned rdata_008AAD94 = 0x008AAD94u;
inline constexpr unsigned rdata_008AAD98 = 0x008AAD98u;
inline constexpr unsigned rdata_008AADA8 = 0x008AADA8u;
inline constexpr unsigned rdata_008AADC0 = 0x008AADC0u;
inline constexpr unsigned rdata_008AADE8 = 0x008AADE8u;
inline constexpr unsigned rdata_008AAE24 = 0x008AAE24u;
inline constexpr unsigned rdata_008AAE44 = 0x008AAE44u;
inline constexpr unsigned rdata_008AAE5C = 0x008AAE5Cu;
inline constexpr unsigned rdata_008AAE98 = 0x008AAE98u;
inline constexpr unsigned rdata_008AAF88 = 0x008AAF88u;
inline constexpr unsigned rdata_008AB148 = 0x008AB148u;
inline constexpr unsigned rdata_008AB180 = 0x008AB180u;
inline constexpr unsigned rdata_008AB1C8 = 0x008AB1C8u;
inline constexpr unsigned rdata_008AB240 = 0x008AB240u;
inline constexpr unsigned rdata_008AB244 = 0x008AB244u;
inline constexpr unsigned rdata_008AB364 = 0x008AB364u;
inline constexpr unsigned rdata_008AB3A0 = 0x008AB3A0u;
inline constexpr unsigned rdata_008AB3B8 = 0x008AB3B8u;
inline constexpr unsigned rdata_008AB408 = 0x008AB408u;
inline constexpr unsigned rdata_008AB458 = 0x008AB458u;
inline constexpr unsigned rdata_008AB4A8 = 0x008AB4A8u;
inline constexpr unsigned rdata_008AB4F8 = 0x008AB4F8u;
inline constexpr unsigned rdata_008AB548 = 0x008AB548u;
inline constexpr unsigned rdata_008AB588 = 0x008AB588u;
inline constexpr unsigned rdata_008AB58C = 0x008AB58Cu;
inline constexpr unsigned rdata_008AB590 = 0x008AB590u;
inline constexpr unsigned rdata_008AB68C = 0x008AB68Cu;
inline constexpr unsigned rdata_008AB690 = 0x008AB690u;
inline constexpr unsigned rdata_008AB694 = 0x008AB694u;
inline constexpr unsigned rdata_008AB6A0 = 0x008AB6A0u;
inline constexpr unsigned rdata_008AB890 = 0x008AB890u;
inline constexpr unsigned rdata_008AB8E0 = 0x008AB8E0u;
inline constexpr unsigned rdata_008AB8E4 = 0x008AB8E4u;
inline constexpr unsigned rdata_008AB8E8 = 0x008AB8E8u;
inline constexpr unsigned rdata_008AB8EC = 0x008AB8ECu;
inline constexpr unsigned rdata_008AB8F8 = 0x008AB8F8u;
inline constexpr unsigned rdata_008ABA04 = 0x008ABA04u;
inline constexpr unsigned rdata_008ABA10 = 0x008ABA10u;
inline constexpr unsigned rdata_008ABAC0 = 0x008ABAC0u;
inline constexpr unsigned rdata_008ABB74 = 0x008ABB74u;
inline constexpr unsigned rdata_008ABB78 = 0x008ABB78u;
inline constexpr unsigned rdata_008ABB7C = 0x008ABB7Cu;
inline constexpr unsigned rdata_008ABB80 = 0x008ABB80u;
inline constexpr unsigned rdata_008ABCD8 = 0x008ABCD8u;
inline constexpr unsigned rdata_008ABCE0 = 0x008ABCE0u;
inline constexpr unsigned rdata_008ABE6C = 0x008ABE6Cu;
inline constexpr unsigned rdata_008ABE70 = 0x008ABE70u;
inline constexpr unsigned rdata_008ABE74 = 0x008ABE74u;
inline constexpr unsigned rdata_008ABEA8 = 0x008ABEA8u;
inline constexpr unsigned rdata_008ABF20 = 0x008ABF20u;
inline constexpr unsigned rdata_008ABF30 = 0x008ABF30u;
inline constexpr unsigned rdata_008AC2C0 = 0x008AC2C0u;
inline constexpr unsigned rdata_008AC938 = 0x008AC938u;
inline constexpr unsigned rdata_008ACA48 = 0x008ACA48u;
inline constexpr unsigned rdata_008ACBA8 = 0x008ACBA8u;
inline constexpr unsigned rdata_008ACC0C = 0x008ACC0Cu;
inline constexpr unsigned rdata_008ACC80 = 0x008ACC80u;
inline constexpr unsigned rdata_008ACDE0 = 0x008ACDE0u;
inline constexpr unsigned rdata_008AD008 = 0x008AD008u;
inline constexpr unsigned rdata_008AD230 = 0x008AD230u;
inline constexpr unsigned rdata_008AD488 = 0x008AD488u;
inline constexpr unsigned rdata_008AD578 = 0x008AD578u;
inline constexpr unsigned rdata_008AD648 = 0x008AD648u;
inline constexpr unsigned rdata_008AD658 = 0x008AD658u;
inline constexpr unsigned rdata_008AD6DC = 0x008AD6DCu;
inline constexpr unsigned rdata_008AD6E8 = 0x008AD6E8u;
inline constexpr unsigned rdata_008AD778 = 0x008AD778u;
inline constexpr unsigned rdata_008AD798 = 0x008AD798u;
inline constexpr unsigned rdata_008B3028 = 0x008B3028u;
inline constexpr unsigned rdata_008B304C = 0x008B304Cu;
inline constexpr unsigned rdata_008B3074 = 0x008B3074u;
inline constexpr unsigned rdata_008B3090 = 0x008B3090u;
inline constexpr unsigned rdata_008B30B4 = 0x008B30B4u;
inline constexpr unsigned rdata_008B30D0 = 0x008B30D0u;
inline constexpr unsigned rdata_008B30E8 = 0x008B30E8u;
inline constexpr unsigned rdata_008B3110 = 0x008B3110u;
inline constexpr unsigned rdata_008B3134 = 0x008B3134u;
inline constexpr unsigned rdata_008B3154 = 0x008B3154u;
inline constexpr unsigned rdata_008B317C = 0x008B317Cu;
inline constexpr unsigned rdata_008B31AC = 0x008B31ACu;
inline constexpr unsigned rdata_008B31D4 = 0x008B31D4u;
inline constexpr unsigned rdata_008B31F8 = 0x008B31F8u;
inline constexpr unsigned rdata_008B321C = 0x008B321Cu;
inline constexpr unsigned rdata_008B3244 = 0x008B3244u;
inline constexpr unsigned rdata_008B326C = 0x008B326Cu;
inline constexpr unsigned rdata_008B3298 = 0x008B3298u;
inline constexpr unsigned rdata_008B32B8 = 0x008B32B8u;
inline constexpr unsigned rdata_008B32E0 = 0x008B32E0u;
inline constexpr unsigned rdata_008B3308 = 0x008B3308u;
inline constexpr unsigned rdata_008B3334 = 0x008B3334u;
inline constexpr unsigned rdata_008B3354 = 0x008B3354u;
inline constexpr unsigned rdata_008B337C = 0x008B337Cu;
inline constexpr unsigned rdata_008B339C = 0x008B339Cu;
inline constexpr unsigned rdata_008B33BC = 0x008B33BCu;
inline constexpr unsigned rdata_008B33DC = 0x008B33DCu;
inline constexpr unsigned rdata_008B33FC = 0x008B33FCu;
inline constexpr unsigned rdata_008B3420 = 0x008B3420u;
inline constexpr unsigned rdata_008B3444 = 0x008B3444u;
inline constexpr unsigned rdata_008B346C = 0x008B346Cu;
inline constexpr unsigned rdata_008B3494 = 0x008B3494u;
inline constexpr unsigned rdata_008B34BC = 0x008B34BCu;
inline constexpr unsigned rdata_008B34E4 = 0x008B34E4u;
inline constexpr unsigned rdata_008B3510 = 0x008B3510u;
inline constexpr unsigned rdata_008B3530 = 0x008B3530u;
inline constexpr unsigned rdata_008B3554 = 0x008B3554u;
inline constexpr unsigned rdata_008B357C = 0x008B357Cu;
inline constexpr unsigned rdata_008B35A0 = 0x008B35A0u;
inline constexpr unsigned rdata_008B35C4 = 0x008B35C4u;
inline constexpr unsigned rdata_008B35E8 = 0x008B35E8u;
inline constexpr unsigned rdata_008B3610 = 0x008B3610u;
inline constexpr unsigned rdata_008B3638 = 0x008B3638u;
inline constexpr unsigned rdata_008B3654 = 0x008B3654u;
inline constexpr unsigned rdata_008B3670 = 0x008B3670u;
inline constexpr unsigned rdata_008B3694 = 0x008B3694u;
inline constexpr unsigned rdata_008B36B8 = 0x008B36B8u;
inline constexpr unsigned rdata_008B36D8 = 0x008B36D8u;
inline constexpr unsigned rdata_008B36F8 = 0x008B36F8u;
inline constexpr unsigned rdata_008B371C = 0x008B371Cu;
inline constexpr unsigned rdata_008B3740 = 0x008B3740u;
inline constexpr unsigned rdata_008B3760 = 0x008B3760u;
inline constexpr unsigned rdata_008B3768 = 0x008B3768u;
inline constexpr unsigned rdata_008B377C = 0x008B377Cu;
inline constexpr unsigned rdata_008B3780 = 0x008B3780u;
inline constexpr unsigned rdata_008B3798 = 0x008B3798u;
inline constexpr unsigned rdata_008B37AC = 0x008B37ACu;
inline constexpr unsigned rdata_008B37C0 = 0x008B37C0u;
inline constexpr unsigned rdata_008B37CC = 0x008B37CCu;
inline constexpr unsigned rdata_008B37D8 = 0x008B37D8u;
inline constexpr unsigned rdata_008B37F4 = 0x008B37F4u;
inline constexpr unsigned rdata_008B3810 = 0x008B3810u;
inline constexpr unsigned rdata_008B382C = 0x008B382Cu;
inline constexpr unsigned rdata_008B3848 = 0x008B3848u;
inline constexpr unsigned rdata_008B3864 = 0x008B3864u;
inline constexpr unsigned rdata_008B3880 = 0x008B3880u;
inline constexpr unsigned rdata_008B389C = 0x008B389Cu;
inline constexpr unsigned rdata_008B38B8 = 0x008B38B8u;
inline constexpr unsigned rdata_008B38D0 = 0x008B38D0u;
inline constexpr unsigned rdata_008B38E8 = 0x008B38E8u;
inline constexpr unsigned rdata_008B3900 = 0x008B3900u;
inline constexpr unsigned rdata_008B3918 = 0x008B3918u;
inline constexpr unsigned rdata_008B3930 = 0x008B3930u;
inline constexpr unsigned rdata_008B3948 = 0x008B3948u;
inline constexpr unsigned rdata_008B3960 = 0x008B3960u;
inline constexpr unsigned rdata_008B3978 = 0x008B3978u;
inline constexpr unsigned rdata_008B3990 = 0x008B3990u;
inline constexpr unsigned rdata_008B39A8 = 0x008B39A8u;
inline constexpr unsigned rdata_008B39C0 = 0x008B39C0u;
inline constexpr unsigned rdata_008B39D8 = 0x008B39D8u;
inline constexpr unsigned rdata_008B39F0 = 0x008B39F0u;
inline constexpr unsigned rdata_008B3A08 = 0x008B3A08u;
inline constexpr unsigned rdata_008B3A20 = 0x008B3A20u;
inline constexpr unsigned rdata_008B3A38 = 0x008B3A38u;
inline constexpr unsigned rdata_008B3A50 = 0x008B3A50u;
inline constexpr unsigned rdata_008B3A68 = 0x008B3A68u;
inline constexpr unsigned rdata_008B3A80 = 0x008B3A80u;
inline constexpr unsigned rdata_008B3A98 = 0x008B3A98u;
inline constexpr unsigned rdata_008B3AB0 = 0x008B3AB0u;
inline constexpr unsigned rdata_008B3AC8 = 0x008B3AC8u;
inline constexpr unsigned rdata_008B3AE0 = 0x008B3AE0u;
inline constexpr unsigned rdata_008B3AF8 = 0x008B3AF8u;
inline constexpr unsigned rdata_008B3B10 = 0x008B3B10u;
inline constexpr unsigned rdata_008B3B28 = 0x008B3B28u;
inline constexpr unsigned rdata_008B3B40 = 0x008B3B40u;
inline constexpr unsigned rdata_008B3B58 = 0x008B3B58u;
inline constexpr unsigned rdata_008B3B70 = 0x008B3B70u;
inline constexpr unsigned rdata_008B3B88 = 0x008B3B88u;
inline constexpr unsigned rdata_008B3BA0 = 0x008B3BA0u;
inline constexpr unsigned rdata_008B3BB8 = 0x008B3BB8u;
inline constexpr unsigned rdata_008B3BD0 = 0x008B3BD0u;
inline constexpr unsigned rdata_008B3BE8 = 0x008B3BE8u;
inline constexpr unsigned rdata_008B3C00 = 0x008B3C00u;
inline constexpr unsigned rdata_008B3C18 = 0x008B3C18u;
inline constexpr unsigned rdata_008B3C30 = 0x008B3C30u;
inline constexpr unsigned rdata_008B3C48 = 0x008B3C48u;
inline constexpr unsigned rdata_008B3C60 = 0x008B3C60u;
inline constexpr unsigned rdata_008B3C78 = 0x008B3C78u;
inline constexpr unsigned rdata_008B3C88 = 0x008B3C88u;
inline constexpr unsigned rdata_008B3C98 = 0x008B3C98u;
inline constexpr unsigned rdata_008B3CA8 = 0x008B3CA8u;
inline constexpr unsigned rdata_008B3CB8 = 0x008B3CB8u;
inline constexpr unsigned rdata_008B3CC4 = 0x008B3CC4u;
inline constexpr unsigned rdata_008B3CD4 = 0x008B3CD4u;
inline constexpr unsigned rdata_008B3CE0 = 0x008B3CE0u;
inline constexpr unsigned rdata_008B3D00 = 0x008B3D00u;
inline constexpr unsigned rdata_008B3D20 = 0x008B3D20u;
inline constexpr unsigned rdata_008B3D40 = 0x008B3D40u;
inline constexpr unsigned rdata_008B3D5C = 0x008B3D5Cu;
inline constexpr unsigned rdata_008B3D7C = 0x008B3D7Cu;
inline constexpr unsigned rdata_008B3D9C = 0x008B3D9Cu;
inline constexpr unsigned rdata_008B3DAC = 0x008B3DACu;
inline constexpr unsigned rdata_008B3DB4 = 0x008B3DB4u;
inline constexpr unsigned rdata_008B3DC0 = 0x008B3DC0u;
inline constexpr unsigned rdata_008B3DCC = 0x008B3DCCu;
inline constexpr unsigned rdata_008B3DD8 = 0x008B3DD8u;
inline constexpr unsigned rdata_008B3DE4 = 0x008B3DE4u;
inline constexpr unsigned rdata_008B3DEC = 0x008B3DECu;
inline constexpr unsigned rdata_008B3DF4 = 0x008B3DF4u;
inline constexpr unsigned rdata_008B3E00 = 0x008B3E00u;
inline constexpr unsigned rdata_008B3E0C = 0x008B3E0Cu;
inline constexpr unsigned rdata_008B3E18 = 0x008B3E18u;
inline constexpr unsigned rdata_008B3E24 = 0x008B3E24u;
inline constexpr unsigned rdata_008B3E30 = 0x008B3E30u;
inline constexpr unsigned rdata_008B3E3C = 0x008B3E3Cu;
inline constexpr unsigned rdata_008B3E48 = 0x008B3E48u;
inline constexpr unsigned rdata_008B3E54 = 0x008B3E54u;
inline constexpr unsigned rdata_008B3E60 = 0x008B3E60u;
inline constexpr unsigned rdata_008B3E6C = 0x008B3E6Cu;
inline constexpr unsigned rdata_008B3E80 = 0x008B3E80u;
inline constexpr unsigned rdata_008B3E94 = 0x008B3E94u;
inline constexpr unsigned rdata_008B3EA4 = 0x008B3EA4u;
inline constexpr unsigned rdata_008B3EB8 = 0x008B3EB8u;
inline constexpr unsigned rdata_008B3ECC = 0x008B3ECCu;
inline constexpr unsigned rdata_008B3EDC = 0x008B3EDCu;
inline constexpr unsigned rdata_008B3EF4 = 0x008B3EF4u;
inline constexpr unsigned rdata_008B3EFC = 0x008B3EFCu;
inline constexpr unsigned rdata_008B3F04 = 0x008B3F04u;
inline constexpr unsigned rdata_008B3F18 = 0x008B3F18u;
inline constexpr unsigned rdata_008B3F30 = 0x008B3F30u;
inline constexpr unsigned rdata_008B3F40 = 0x008B3F40u;
inline constexpr unsigned rdata_008B3F58 = 0x008B3F58u;
inline constexpr unsigned rdata_008B3F6C = 0x008B3F6Cu;
inline constexpr unsigned rdata_008B3F78 = 0x008B3F78u;
inline constexpr unsigned rdata_008B3F8C = 0x008B3F8Cu;
inline constexpr unsigned rdata_008B3FA0 = 0x008B3FA0u;
inline constexpr unsigned rdata_008B3FAC = 0x008B3FACu;
inline constexpr unsigned rdata_008B3FC0 = 0x008B3FC0u;
inline constexpr unsigned rdata_008B3FD8 = 0x008B3FD8u;
inline constexpr unsigned rdata_008B3FE8 = 0x008B3FE8u;
inline constexpr unsigned rdata_008B4000 = 0x008B4000u;
inline constexpr unsigned rdata_008B4010 = 0x008B4010u;
inline constexpr unsigned rdata_008B401C = 0x008B401Cu;
inline constexpr unsigned rdata_008B402C = 0x008B402Cu;
inline constexpr unsigned rdata_008B4040 = 0x008B4040u;
inline constexpr unsigned rdata_008B4054 = 0x008B4054u;
inline constexpr unsigned rdata_008B4060 = 0x008B4060u;
inline constexpr unsigned rdata_008B4078 = 0x008B4078u;
inline constexpr unsigned rdata_008B408C = 0x008B408Cu;
inline constexpr unsigned rdata_008B40A8 = 0x008B40A8u;
inline constexpr unsigned rdata_008B40C4 = 0x008B40C4u;
inline constexpr unsigned rdata_008B40E0 = 0x008B40E0u;
inline constexpr unsigned rdata_008B40F8 = 0x008B40F8u;
inline constexpr unsigned rdata_008B410C = 0x008B410Cu;
inline constexpr unsigned rdata_008B411C = 0x008B411Cu;
inline constexpr unsigned rdata_008B4134 = 0x008B4134u;
inline constexpr unsigned rdata_008B4148 = 0x008B4148u;
inline constexpr unsigned rdata_008B415C = 0x008B415Cu;
inline constexpr unsigned rdata_008B4170 = 0x008B4170u;
inline constexpr unsigned rdata_008B417C = 0x008B417Cu;
inline constexpr unsigned rdata_008B4194 = 0x008B4194u;
inline constexpr unsigned rdata_008B41AC = 0x008B41ACu;
inline constexpr unsigned rdata_008B41C4 = 0x008B41C4u;
inline constexpr unsigned rdata_008B41DC = 0x008B41DCu;
inline constexpr unsigned rdata_008B41F0 = 0x008B41F0u;
inline constexpr unsigned rdata_008B4204 = 0x008B4204u;
inline constexpr unsigned rdata_008B4218 = 0x008B4218u;
inline constexpr unsigned rdata_008B4224 = 0x008B4224u;
inline constexpr unsigned rdata_008B4238 = 0x008B4238u;
inline constexpr unsigned rdata_008B48F4 = 0x008B48F4u;
inline constexpr unsigned rdata_008B4944 = 0x008B4944u;
inline constexpr unsigned rdata_008B495C = 0x008B495Cu;
inline constexpr unsigned rdata_008B4974 = 0x008B4974u;
inline constexpr unsigned rdata_008B4984 = 0x008B4984u;
inline constexpr unsigned rdata_008B499C = 0x008B499Cu;
inline constexpr unsigned rdata_008B49B4 = 0x008B49B4u;
inline constexpr unsigned rdata_008B49CC = 0x008B49CCu;
inline constexpr unsigned rdata_008B49E0 = 0x008B49E0u;
inline constexpr unsigned rdata_008B49F4 = 0x008B49F4u;
inline constexpr unsigned rdata_008B4A10 = 0x008B4A10u;
inline constexpr unsigned rdata_008B4A2C = 0x008B4A2Cu;
inline constexpr unsigned rdata_008B4A48 = 0x008B4A48u;
inline constexpr unsigned rdata_008B4BEC = 0x008B4BECu;
inline constexpr unsigned rdata_008B4BFC = 0x008B4BFCu;
inline constexpr unsigned rdata_008B4C0C = 0x008B4C0Cu;
inline constexpr unsigned rdata_008B50B0 = 0x008B50B0u;
inline constexpr unsigned rdata_008B54AC = 0x008B54ACu;
inline constexpr unsigned rdata_008B54C4 = 0x008B54C4u;
inline constexpr unsigned rdata_008B54E0 = 0x008B54E0u;
inline constexpr unsigned rdata_008B54F8 = 0x008B54F8u;
inline constexpr unsigned rdata_008B5510 = 0x008B5510u;
inline constexpr unsigned rdata_008B5524 = 0x008B5524u;
inline constexpr unsigned rdata_008B5538 = 0x008B5538u;
inline constexpr unsigned rdata_008B5544 = 0x008B5544u;
inline constexpr unsigned rdata_008B5558 = 0x008B5558u;
inline constexpr unsigned rdata_008B5570 = 0x008B5570u;
inline constexpr unsigned rdata_008B5584 = 0x008B5584u;
inline constexpr unsigned rdata_008B5598 = 0x008B5598u;
inline constexpr unsigned rdata_008B55AC = 0x008B55ACu;
inline constexpr unsigned rdata_008B55C4 = 0x008B55C4u;
inline constexpr unsigned rdata_008B55D0 = 0x008B55D0u;
inline constexpr unsigned rdata_008B55E4 = 0x008B55E4u;
inline constexpr unsigned rdata_008B55F8 = 0x008B55F8u;
inline constexpr unsigned rdata_008B5610 = 0x008B5610u;
inline constexpr unsigned rdata_008B5624 = 0x008B5624u;
inline constexpr unsigned rdata_008B5638 = 0x008B5638u;
inline constexpr unsigned rdata_008B5648 = 0x008B5648u;
inline constexpr unsigned rdata_008B5660 = 0x008B5660u;
inline constexpr unsigned rdata_008B566C = 0x008B566Cu;
inline constexpr unsigned rdata_008B567C = 0x008B567Cu;
inline constexpr unsigned rdata_008B5688 = 0x008B5688u;
inline constexpr unsigned rdata_008B569C = 0x008B569Cu;
inline constexpr unsigned rdata_008B57A4 = 0x008B57A4u;
inline constexpr unsigned rdata_008B57B8 = 0x008B57B8u;
inline constexpr unsigned rdata_008B57C8 = 0x008B57C8u;
inline constexpr unsigned rdata_008B57D0 = 0x008B57D0u;
inline constexpr unsigned rdata_008B57DC = 0x008B57DCu;
inline constexpr unsigned rdata_008B57E8 = 0x008B57E8u;
inline constexpr unsigned rdata_008B57F0 = 0x008B57F0u;
inline constexpr unsigned rdata_008B5804 = 0x008B5804u;
inline constexpr unsigned rdata_008B5818 = 0x008B5818u;
inline constexpr unsigned rdata_008B582C = 0x008B582Cu;
inline constexpr unsigned rdata_008B583C = 0x008B583Cu;
inline constexpr unsigned rdata_008B5850 = 0x008B5850u;
inline constexpr unsigned rdata_008B5864 = 0x008B5864u;
inline constexpr unsigned rdata_008B586C = 0x008B586Cu;
inline constexpr unsigned rdata_008B58B8 = 0x008B58B8u;
inline constexpr unsigned rdata_008B58CC = 0x008B58CCu;
inline constexpr unsigned rdata_008B58DC = 0x008B58DCu;
inline constexpr unsigned rdata_008B58F0 = 0x008B58F0u;
inline constexpr unsigned rdata_008B5900 = 0x008B5900u;
inline constexpr unsigned rdata_008B5910 = 0x008B5910u;
inline constexpr unsigned rdata_008B591C = 0x008B591Cu;
inline constexpr unsigned rdata_008B592C = 0x008B592Cu;
inline constexpr unsigned rdata_008B593C = 0x008B593Cu;
inline constexpr unsigned rdata_008B594C = 0x008B594Cu;
inline constexpr unsigned rdata_008B595C = 0x008B595Cu;
inline constexpr unsigned rdata_008B596C = 0x008B596Cu;
inline constexpr unsigned rdata_008B597C = 0x008B597Cu;
inline constexpr unsigned rdata_008B598C = 0x008B598Cu;
inline constexpr unsigned rdata_008B599C = 0x008B599Cu;
inline constexpr unsigned rdata_008B59AC = 0x008B59ACu;
inline constexpr unsigned rdata_008B59BC = 0x008B59BCu;
inline constexpr unsigned rdata_008B59CC = 0x008B59CCu;
inline constexpr unsigned rdata_008B59DC = 0x008B59DCu;
inline constexpr unsigned rdata_008B59E8 = 0x008B59E8u;
inline constexpr unsigned rdata_008B59F4 = 0x008B59F4u;
inline constexpr unsigned rdata_008B5E00 = 0x008B5E00u;
inline constexpr unsigned rdata_008B5E0C = 0x008B5E0Cu;
inline constexpr unsigned rdata_008B5E14 = 0x008B5E14u;
inline constexpr unsigned rdata_008B5E20 = 0x008B5E20u;
inline constexpr unsigned rdata_008B5E2C = 0x008B5E2Cu;
inline constexpr unsigned rdata_008B5E38 = 0x008B5E38u;
inline constexpr unsigned rdata_008B5E44 = 0x008B5E44u;
inline constexpr unsigned rdata_008B5E50 = 0x008B5E50u;
inline constexpr unsigned rdata_008B5E58 = 0x008B5E58u;
inline constexpr unsigned rdata_008B5E60 = 0x008B5E60u;
inline constexpr unsigned data_008EE4C0 = 0x008EE4C0u;
inline constexpr unsigned data_008F8760 = 0x008F8760u;
inline constexpr unsigned data_008F89D0 = 0x008F89D0u;
inline constexpr unsigned data_008F89D4 = 0x008F89D4u;
inline constexpr unsigned data_008F89D8 = 0x008F89D8u;
inline constexpr unsigned data_008F89DC = 0x008F89DCu;
inline constexpr unsigned data_008F8AB4 = 0x008F8AB4u;
inline constexpr unsigned data_008F8B5F = 0x008F8B5Fu;
inline constexpr unsigned data_008F8D07 = 0x008F8D07u;
inline constexpr unsigned data_008F8D10 = 0x008F8D10u;
inline constexpr unsigned data_008F8D14 = 0x008F8D14u;
inline constexpr unsigned data_008F8D18 = 0x008F8D18u;
inline constexpr unsigned data_008F8D1C = 0x008F8D1Cu;
inline constexpr unsigned data_008F8D20 = 0x008F8D20u;
inline constexpr unsigned data_008F8D24 = 0x008F8D24u;
inline constexpr unsigned data_008F8D28 = 0x008F8D28u;
inline constexpr unsigned data_008F8D2C = 0x008F8D2Cu;
inline constexpr unsigned data_008F8D30 = 0x008F8D30u;
inline constexpr unsigned data_008F8D34 = 0x008F8D34u;
inline constexpr unsigned data_008F8D9C = 0x008F8D9Cu;
inline constexpr unsigned data_008F8DC8 = 0x008F8DC8u;
inline constexpr unsigned data_008F8DF4 = 0x008F8DF4u;
inline constexpr unsigned data_008F8E08 = 0x008F8E08u;
inline constexpr unsigned data_008F8EE0 = 0x008F8EE0u;
inline constexpr unsigned data_008F8F30 = 0x008F8F30u;
inline constexpr unsigned data_008F8F44 = 0x008F8F44u;
inline constexpr unsigned data_008F8F58 = 0x008F8F58u;
inline constexpr unsigned data_008F8F6C = 0x008F8F6Cu;
inline constexpr unsigned data_008F8F80 = 0x008F8F80u;
inline constexpr unsigned data_008F8F94 = 0x008F8F94u;
inline constexpr unsigned data_008F8FA8 = 0x008F8FA8u;
inline constexpr unsigned data_008F8FB0 = 0x008F8FB0u;
inline constexpr unsigned data_008F8FD8 = 0x008F8FD8u;
inline constexpr unsigned data_00903550 = 0x00903550u;
inline constexpr unsigned data_009044D8 = 0x009044D8u;
inline constexpr unsigned data_009044DC = 0x009044DCu;
inline constexpr unsigned data_00904930 = 0x00904930u;
inline constexpr unsigned data_00904F38 = 0x00904F38u;
inline constexpr unsigned data_00904F3C = 0x00904F3Cu;
inline constexpr unsigned data_00904F48 = 0x00904F48u;
inline constexpr unsigned data_00904F4C = 0x00904F4Cu;
inline constexpr unsigned data_00904F50 = 0x00904F50u;
inline constexpr unsigned data_00904F58 = 0x00904F58u;
inline constexpr unsigned data_00904F5C = 0x00904F5Cu;
inline constexpr unsigned data_00904F60 = 0x00904F60u;
inline constexpr unsigned data_00904F68 = 0x00904F68u;
inline constexpr unsigned data_00904F6C = 0x00904F6Cu;
inline constexpr unsigned data_00904F70 = 0x00904F70u;
inline constexpr unsigned data_00904F78 = 0x00904F78u;
inline constexpr unsigned data_00904F7C = 0x00904F7Cu;
inline constexpr unsigned data_00904F80 = 0x00904F80u;
inline constexpr unsigned data_009053E0 = 0x009053E0u;
inline constexpr unsigned data_009053E4 = 0x009053E4u;
inline constexpr unsigned data_009053E8 = 0x009053E8u;
inline constexpr unsigned data_009053EC = 0x009053ECu;
inline constexpr unsigned data_009053F0 = 0x009053F0u;
inline constexpr unsigned data_009053F4 = 0x009053F4u;
inline constexpr unsigned data_009053F8 = 0x009053F8u;
inline constexpr unsigned data_009053FC = 0x009053FCu;
inline constexpr unsigned data_00905400 = 0x00905400u;
inline constexpr unsigned data_00905404 = 0x00905404u;
inline constexpr unsigned data_00905408 = 0x00905408u;
inline constexpr unsigned data_0090540C = 0x0090540Cu;
inline constexpr unsigned data_00905410 = 0x00905410u;
inline constexpr unsigned data_00905414 = 0x00905414u;
inline constexpr unsigned data_00905418 = 0x00905418u;
inline constexpr unsigned data_0090541C = 0x0090541Cu;
inline constexpr unsigned data_00905420 = 0x00905420u;
inline constexpr unsigned data_00905424 = 0x00905424u;
inline constexpr unsigned data_00905428 = 0x00905428u;
inline constexpr unsigned data_0090542C = 0x0090542Cu;
inline constexpr unsigned data_00905430 = 0x00905430u;
inline constexpr unsigned data_00905434 = 0x00905434u;
inline constexpr unsigned data_00905438 = 0x00905438u;
inline constexpr unsigned data_0090543C = 0x0090543Cu;
inline constexpr unsigned data_00905440 = 0x00905440u;
inline constexpr unsigned data_00905444 = 0x00905444u;
inline constexpr unsigned data_00905448 = 0x00905448u;
inline constexpr unsigned data_0090544C = 0x0090544Cu;
inline constexpr unsigned data_00905450 = 0x00905450u;
inline constexpr unsigned data_00905454 = 0x00905454u;
inline constexpr unsigned data_00905458 = 0x00905458u;
inline constexpr unsigned data_0090545C = 0x0090545Cu;
inline constexpr unsigned data_00905460 = 0x00905460u;
inline constexpr unsigned data_00905464 = 0x00905464u;
inline constexpr unsigned data_00905468 = 0x00905468u;
inline constexpr unsigned data_0090546C = 0x0090546Cu;
inline constexpr unsigned data_00905470 = 0x00905470u;
inline constexpr unsigned data_00905474 = 0x00905474u;
inline constexpr unsigned data_00905478 = 0x00905478u;
inline constexpr unsigned data_0090547C = 0x0090547Cu;
inline constexpr unsigned data_00905480 = 0x00905480u;
inline constexpr unsigned data_00905484 = 0x00905484u;
inline constexpr unsigned data_00905488 = 0x00905488u;
inline constexpr unsigned data_0090548C = 0x0090548Cu;
inline constexpr unsigned data_00905490 = 0x00905490u;
inline constexpr unsigned data_00905494 = 0x00905494u;
inline constexpr unsigned data_00905498 = 0x00905498u;
inline constexpr unsigned data_0090549C = 0x0090549Cu;
inline constexpr unsigned data_009054A0 = 0x009054A0u;
inline constexpr unsigned data_009054A4 = 0x009054A4u;
inline constexpr unsigned data_009054A8 = 0x009054A8u;
inline constexpr unsigned data_009054AC = 0x009054ACu;
inline constexpr unsigned data_009054B0 = 0x009054B0u;
inline constexpr unsigned data_009054B4 = 0x009054B4u;
inline constexpr unsigned data_009054B8 = 0x009054B8u;
inline constexpr unsigned data_009054BC = 0x009054BCu;
inline constexpr unsigned data_009054C0 = 0x009054C0u;
inline constexpr unsigned data_009054C4 = 0x009054C4u;
inline constexpr unsigned data_009054C8 = 0x009054C8u;
inline constexpr unsigned data_009054CC = 0x009054CCu;
inline constexpr unsigned data_009054D0 = 0x009054D0u;
inline constexpr unsigned data_009054D4 = 0x009054D4u;
inline constexpr unsigned data_009054D8 = 0x009054D8u;
inline constexpr unsigned data_009054DC = 0x009054DCu;
inline constexpr unsigned data_009054E0 = 0x009054E0u;
inline constexpr unsigned data_009054E4 = 0x009054E4u;
inline constexpr unsigned data_009054E8 = 0x009054E8u;
inline constexpr unsigned data_009054EC = 0x009054ECu;
inline constexpr unsigned data_009054F0 = 0x009054F0u;
inline constexpr unsigned data_009054F4 = 0x009054F4u;
inline constexpr unsigned data_009054F8 = 0x009054F8u;
inline constexpr unsigned data_009054FC = 0x009054FCu;
inline constexpr unsigned data_00905500 = 0x00905500u;
inline constexpr unsigned data_00905504 = 0x00905504u;
inline constexpr unsigned data_00905508 = 0x00905508u;
inline constexpr unsigned data_0090550C = 0x0090550Cu;
inline constexpr unsigned data_00905510 = 0x00905510u;
inline constexpr unsigned data_00905514 = 0x00905514u;
inline constexpr unsigned data_00905518 = 0x00905518u;
inline constexpr unsigned data_0090551C = 0x0090551Cu;
inline constexpr unsigned data_00905520 = 0x00905520u;
inline constexpr unsigned data_00905524 = 0x00905524u;
inline constexpr unsigned data_00905528 = 0x00905528u;
inline constexpr unsigned data_0090552C = 0x0090552Cu;
inline constexpr unsigned data_00905530 = 0x00905530u;
inline constexpr unsigned data_00905534 = 0x00905534u;
inline constexpr unsigned data_00905538 = 0x00905538u;
inline constexpr unsigned data_0090553C = 0x0090553Cu;
inline constexpr unsigned data_00905540 = 0x00905540u;
inline constexpr unsigned data_00905544 = 0x00905544u;
inline constexpr unsigned data_00905548 = 0x00905548u;
inline constexpr unsigned data_0090554C = 0x0090554Cu;
inline constexpr unsigned data_00905550 = 0x00905550u;
inline constexpr unsigned data_00905554 = 0x00905554u;
inline constexpr unsigned data_00905558 = 0x00905558u;
inline constexpr unsigned data_0090555C = 0x0090555Cu;
inline constexpr unsigned data_00905560 = 0x00905560u;
inline constexpr unsigned data_00905564 = 0x00905564u;
inline constexpr unsigned data_00905568 = 0x00905568u;
inline constexpr unsigned data_0090556C = 0x0090556Cu;
inline constexpr unsigned data_00905570 = 0x00905570u;
inline constexpr unsigned data_00905574 = 0x00905574u;
inline constexpr unsigned data_00905578 = 0x00905578u;
inline constexpr unsigned data_0090557C = 0x0090557Cu;
inline constexpr unsigned data_00905580 = 0x00905580u;
inline constexpr unsigned data_00905584 = 0x00905584u;
inline constexpr unsigned data_00905588 = 0x00905588u;
inline constexpr unsigned data_0090558C = 0x0090558Cu;
inline constexpr unsigned data_00905590 = 0x00905590u;
inline constexpr unsigned data_00905594 = 0x00905594u;
inline constexpr unsigned data_00905598 = 0x00905598u;
inline constexpr unsigned data_0090559C = 0x0090559Cu;
inline constexpr unsigned data_009055A0 = 0x009055A0u;
inline constexpr unsigned data_009055A4 = 0x009055A4u;
inline constexpr unsigned data_009055A8 = 0x009055A8u;
inline constexpr unsigned data_009055AC = 0x009055ACu;
inline constexpr unsigned data_009055B0 = 0x009055B0u;
inline constexpr unsigned data_009055B4 = 0x009055B4u;
inline constexpr unsigned data_009055B8 = 0x009055B8u;
inline constexpr unsigned data_009055BC = 0x009055BCu;
inline constexpr unsigned data_009055C0 = 0x009055C0u;
inline constexpr unsigned data_009055C4 = 0x009055C4u;
inline constexpr unsigned data_009055C8 = 0x009055C8u;
inline constexpr unsigned data_009055CC = 0x009055CCu;
inline constexpr unsigned data_009055D0 = 0x009055D0u;
inline constexpr unsigned data_009055D4 = 0x009055D4u;
inline constexpr unsigned data_009055D8 = 0x009055D8u;
inline constexpr unsigned data_009055DC = 0x009055DCu;
inline constexpr unsigned data_009055E0 = 0x009055E0u;
inline constexpr unsigned data_009055E4 = 0x009055E4u;
inline constexpr unsigned data_009055E8 = 0x009055E8u;
inline constexpr unsigned data_009055EC = 0x009055ECu;
inline constexpr unsigned data_009055F0 = 0x009055F0u;
inline constexpr unsigned data_009055F4 = 0x009055F4u;
inline constexpr unsigned data_009055F8 = 0x009055F8u;
inline constexpr unsigned data_009055FC = 0x009055FCu;
inline constexpr unsigned data_00905600 = 0x00905600u;
inline constexpr unsigned data_00905604 = 0x00905604u;
inline constexpr unsigned data_00905608 = 0x00905608u;
inline constexpr unsigned data_0090560C = 0x0090560Cu;
inline constexpr unsigned data_00905610 = 0x00905610u;
inline constexpr unsigned data_00905614 = 0x00905614u;
inline constexpr unsigned data_00905618 = 0x00905618u;
inline constexpr unsigned data_0090561C = 0x0090561Cu;
inline constexpr unsigned data_00905620 = 0x00905620u;
inline constexpr unsigned data_00905624 = 0x00905624u;
inline constexpr unsigned data_00905628 = 0x00905628u;
inline constexpr unsigned data_0090562C = 0x0090562Cu;
inline constexpr unsigned data_00905630 = 0x00905630u;
inline constexpr unsigned data_00905634 = 0x00905634u;
inline constexpr unsigned data_00905638 = 0x00905638u;
inline constexpr unsigned data_0090563C = 0x0090563Cu;
inline constexpr unsigned data_00905640 = 0x00905640u;
inline constexpr unsigned data_00905644 = 0x00905644u;
inline constexpr unsigned data_00905648 = 0x00905648u;
inline constexpr unsigned data_0090564C = 0x0090564Cu;
inline constexpr unsigned data_00905650 = 0x00905650u;
inline constexpr unsigned data_00905654 = 0x00905654u;
inline constexpr unsigned data_00905658 = 0x00905658u;
inline constexpr unsigned data_0090565C = 0x0090565Cu;
inline constexpr unsigned data_00905660 = 0x00905660u;
inline constexpr unsigned data_00905664 = 0x00905664u;
inline constexpr unsigned data_00905668 = 0x00905668u;
inline constexpr unsigned data_0090566C = 0x0090566Cu;
inline constexpr unsigned data_00905670 = 0x00905670u;
inline constexpr unsigned data_00905674 = 0x00905674u;
inline constexpr unsigned data_00905678 = 0x00905678u;
inline constexpr unsigned data_0090567C = 0x0090567Cu;
inline constexpr unsigned data_00905680 = 0x00905680u;
inline constexpr unsigned data_00905684 = 0x00905684u;
inline constexpr unsigned data_00905688 = 0x00905688u;
inline constexpr unsigned data_0090568C = 0x0090568Cu;
inline constexpr unsigned data_00905690 = 0x00905690u;
inline constexpr unsigned data_00905694 = 0x00905694u;
inline constexpr unsigned data_00905698 = 0x00905698u;
inline constexpr unsigned data_0090569C = 0x0090569Cu;
inline constexpr unsigned data_009056A0 = 0x009056A0u;
inline constexpr unsigned data_009056A4 = 0x009056A4u;
inline constexpr unsigned data_009056A8 = 0x009056A8u;
inline constexpr unsigned data_009056AC = 0x009056ACu;
inline constexpr unsigned data_009056B0 = 0x009056B0u;
inline constexpr unsigned data_009056B4 = 0x009056B4u;
inline constexpr unsigned data_009056B8 = 0x009056B8u;
inline constexpr unsigned data_009056BC = 0x009056BCu;
inline constexpr unsigned data_009056C0 = 0x009056C0u;
inline constexpr unsigned data_009056C4 = 0x009056C4u;
inline constexpr unsigned data_009056C8 = 0x009056C8u;
inline constexpr unsigned data_009056CC = 0x009056CCu;
inline constexpr unsigned data_009056D0 = 0x009056D0u;
inline constexpr unsigned data_009056D4 = 0x009056D4u;
inline constexpr unsigned data_009056D8 = 0x009056D8u;
inline constexpr unsigned data_009056DC = 0x009056DCu;
inline constexpr unsigned data_009056E0 = 0x009056E0u;
inline constexpr unsigned data_009056E4 = 0x009056E4u;
inline constexpr unsigned data_009056E8 = 0x009056E8u;
inline constexpr unsigned data_009056EC = 0x009056ECu;
inline constexpr unsigned data_009056F0 = 0x009056F0u;
inline constexpr unsigned data_009056F4 = 0x009056F4u;
inline constexpr unsigned data_009056F8 = 0x009056F8u;
inline constexpr unsigned data_009056FC = 0x009056FCu;
inline constexpr unsigned data_00905700 = 0x00905700u;
inline constexpr unsigned data_00905704 = 0x00905704u;
inline constexpr unsigned data_00905708 = 0x00905708u;
inline constexpr unsigned data_0090570C = 0x0090570Cu;
inline constexpr unsigned data_00905710 = 0x00905710u;
inline constexpr unsigned data_00905714 = 0x00905714u;
inline constexpr unsigned data_00905718 = 0x00905718u;
inline constexpr unsigned data_0090571C = 0x0090571Cu;
inline constexpr unsigned data_00905720 = 0x00905720u;
inline constexpr unsigned data_00905724 = 0x00905724u;
inline constexpr unsigned data_00905728 = 0x00905728u;
inline constexpr unsigned data_0090572C = 0x0090572Cu;
inline constexpr unsigned data_00905730 = 0x00905730u;
inline constexpr unsigned data_00905734 = 0x00905734u;
inline constexpr unsigned data_00905738 = 0x00905738u;
inline constexpr unsigned data_0090573C = 0x0090573Cu;
inline constexpr unsigned data_00905740 = 0x00905740u;
inline constexpr unsigned data_00905744 = 0x00905744u;
inline constexpr unsigned data_00905748 = 0x00905748u;
inline constexpr unsigned data_0090574C = 0x0090574Cu;
inline constexpr unsigned data_00905750 = 0x00905750u;
inline constexpr unsigned data_00905754 = 0x00905754u;
inline constexpr unsigned data_00905758 = 0x00905758u;
inline constexpr unsigned data_0090575C = 0x0090575Cu;
inline constexpr unsigned data_00905760 = 0x00905760u;
inline constexpr unsigned data_00905764 = 0x00905764u;
inline constexpr unsigned data_00905768 = 0x00905768u;
inline constexpr unsigned data_0090576C = 0x0090576Cu;
inline constexpr unsigned data_00905770 = 0x00905770u;
inline constexpr unsigned data_00905774 = 0x00905774u;
inline constexpr unsigned data_00905778 = 0x00905778u;
inline constexpr unsigned data_0090577C = 0x0090577Cu;
inline constexpr unsigned data_00905780 = 0x00905780u;
inline constexpr unsigned data_00905784 = 0x00905784u;
inline constexpr unsigned data_00905788 = 0x00905788u;
inline constexpr unsigned data_0090578C = 0x0090578Cu;
inline constexpr unsigned data_00905790 = 0x00905790u;
inline constexpr unsigned data_00905794 = 0x00905794u;
inline constexpr unsigned data_00905798 = 0x00905798u;
inline constexpr unsigned data_0090579C = 0x0090579Cu;
inline constexpr unsigned data_009057A0 = 0x009057A0u;
inline constexpr unsigned data_009057A4 = 0x009057A4u;
inline constexpr unsigned data_009057A8 = 0x009057A8u;
inline constexpr unsigned data_009057AC = 0x009057ACu;
inline constexpr unsigned data_009057B0 = 0x009057B0u;
inline constexpr unsigned data_009057B4 = 0x009057B4u;
inline constexpr unsigned data_009057B8 = 0x009057B8u;
inline constexpr unsigned data_009057BC = 0x009057BCu;
inline constexpr unsigned data_009057C0 = 0x009057C0u;
inline constexpr unsigned data_009057C4 = 0x009057C4u;
inline constexpr unsigned data_009057C8 = 0x009057C8u;
inline constexpr unsigned data_009057CC = 0x009057CCu;
inline constexpr unsigned data_009057D0 = 0x009057D0u;
inline constexpr unsigned data_009057D4 = 0x009057D4u;
inline constexpr unsigned data_009057D8 = 0x009057D8u;
inline constexpr unsigned data_009057DC = 0x009057DCu;
inline constexpr unsigned data_009057E0 = 0x009057E0u;
inline constexpr unsigned data_009057E4 = 0x009057E4u;
inline constexpr unsigned data_009057E8 = 0x009057E8u;
inline constexpr unsigned data_009057EC = 0x009057ECu;
inline constexpr unsigned data_009057F0 = 0x009057F0u;
inline constexpr unsigned data_009057F4 = 0x009057F4u;
inline constexpr unsigned data_009057F8 = 0x009057F8u;
inline constexpr unsigned data_00905960 = 0x00905960u;
inline constexpr unsigned data_00905964 = 0x00905964u;
inline constexpr unsigned data_00905968 = 0x00905968u;
inline constexpr unsigned data_0090596C = 0x0090596Cu;
inline constexpr unsigned data_00905970 = 0x00905970u;
inline constexpr unsigned data_00905978 = 0x00905978u;
inline constexpr unsigned data_00905980 = 0x00905980u;
inline constexpr unsigned data_00905984 = 0x00905984u;
inline constexpr unsigned data_00905988 = 0x00905988u;
inline constexpr unsigned data_0090598C = 0x0090598Cu;
inline constexpr unsigned data_00905990 = 0x00905990u;
inline constexpr unsigned data_00905998 = 0x00905998u;
inline constexpr unsigned data_009059A0 = 0x009059A0u;
inline constexpr unsigned data_009059A4 = 0x009059A4u;
inline constexpr unsigned data_009059A8 = 0x009059A8u;
inline constexpr unsigned data_009059AC = 0x009059ACu;
inline constexpr unsigned data_009059B0 = 0x009059B0u;
inline constexpr unsigned data_009059B8 = 0x009059B8u;
inline constexpr unsigned data_009059C0 = 0x009059C0u;
inline constexpr unsigned data_009059C4 = 0x009059C4u;
inline constexpr unsigned data_009059C8 = 0x009059C8u;
inline constexpr unsigned data_009059CC = 0x009059CCu;
inline constexpr unsigned data_009059D0 = 0x009059D0u;
inline constexpr unsigned data_009059D8 = 0x009059D8u;
inline constexpr unsigned data_009059E0 = 0x009059E0u;
inline constexpr unsigned data_009059E4 = 0x009059E4u;
inline constexpr unsigned data_009059E8 = 0x009059E8u;
inline constexpr unsigned data_009059EC = 0x009059ECu;
inline constexpr unsigned data_009059F0 = 0x009059F0u;
inline constexpr unsigned data_009059F8 = 0x009059F8u;
inline constexpr unsigned data_00905A00 = 0x00905A00u;
inline constexpr unsigned data_00905A04 = 0x00905A04u;
inline constexpr unsigned data_00905A08 = 0x00905A08u;
inline constexpr unsigned data_00905A0C = 0x00905A0Cu;
inline constexpr unsigned data_00905A10 = 0x00905A10u;
inline constexpr unsigned data_00905A18 = 0x00905A18u;
inline constexpr unsigned data_00905A20 = 0x00905A20u;
inline constexpr unsigned data_00905A24 = 0x00905A24u;
inline constexpr unsigned data_00905A28 = 0x00905A28u;
inline constexpr unsigned data_00905A2C = 0x00905A2Cu;
inline constexpr unsigned data_00905A30 = 0x00905A30u;
inline constexpr unsigned data_00905A38 = 0x00905A38u;
inline constexpr unsigned data_00905A40 = 0x00905A40u;
inline constexpr unsigned data_00905A44 = 0x00905A44u;
inline constexpr unsigned data_00905A48 = 0x00905A48u;
inline constexpr unsigned data_00905A4C = 0x00905A4Cu;
inline constexpr unsigned data_00905A50 = 0x00905A50u;
inline constexpr unsigned data_00905A58 = 0x00905A58u;
inline constexpr unsigned data_00905A60 = 0x00905A60u;
inline constexpr unsigned data_00905A64 = 0x00905A64u;
inline constexpr unsigned data_00905A68 = 0x00905A68u;
inline constexpr unsigned data_00905A6C = 0x00905A6Cu;
inline constexpr unsigned data_00905A70 = 0x00905A70u;
inline constexpr unsigned data_00905A78 = 0x00905A78u;
inline constexpr unsigned data_00905A80 = 0x00905A80u;
inline constexpr unsigned data_00905A84 = 0x00905A84u;
inline constexpr unsigned data_00905A88 = 0x00905A88u;
inline constexpr unsigned data_00905A8C = 0x00905A8Cu;
inline constexpr unsigned data_00905A90 = 0x00905A90u;
inline constexpr unsigned data_00905A98 = 0x00905A98u;
inline constexpr unsigned data_00905AA0 = 0x00905AA0u;
inline constexpr unsigned data_00905AA4 = 0x00905AA4u;
inline constexpr unsigned data_00905AA8 = 0x00905AA8u;
inline constexpr unsigned data_00905AAC = 0x00905AACu;
inline constexpr unsigned data_00905AB0 = 0x00905AB0u;
inline constexpr unsigned data_00905AB8 = 0x00905AB8u;
inline constexpr unsigned data_00905AC0 = 0x00905AC0u;
inline constexpr unsigned data_00905AC4 = 0x00905AC4u;
inline constexpr unsigned data_00905AC8 = 0x00905AC8u;
inline constexpr unsigned data_00905ACC = 0x00905ACCu;
inline constexpr unsigned data_00905AD0 = 0x00905AD0u;
inline constexpr unsigned data_00905AD8 = 0x00905AD8u;
inline constexpr unsigned data_00905AE0 = 0x00905AE0u;
inline constexpr unsigned data_00905AE4 = 0x00905AE4u;
inline constexpr unsigned data_00905AE8 = 0x00905AE8u;
inline constexpr unsigned data_00905AEC = 0x00905AECu;
inline constexpr unsigned data_00905AF0 = 0x00905AF0u;
inline constexpr unsigned data_00905AF8 = 0x00905AF8u;
inline constexpr unsigned data_00905B00 = 0x00905B00u;
inline constexpr unsigned data_00905B04 = 0x00905B04u;
inline constexpr unsigned data_00905B08 = 0x00905B08u;
inline constexpr unsigned data_00905B0C = 0x00905B0Cu;
inline constexpr unsigned data_00905B10 = 0x00905B10u;
inline constexpr unsigned data_00905B18 = 0x00905B18u;
inline constexpr unsigned data_00905B20 = 0x00905B20u;
inline constexpr unsigned data_00905B24 = 0x00905B24u;
inline constexpr unsigned data_00905B28 = 0x00905B28u;
inline constexpr unsigned data_00905B2C = 0x00905B2Cu;
inline constexpr unsigned data_00905B30 = 0x00905B30u;
inline constexpr unsigned data_00905B38 = 0x00905B38u;
inline constexpr unsigned data_00905B40 = 0x00905B40u;
inline constexpr unsigned data_00905B44 = 0x00905B44u;
inline constexpr unsigned data_00905B48 = 0x00905B48u;
inline constexpr unsigned data_00905B4C = 0x00905B4Cu;
inline constexpr unsigned data_00905B50 = 0x00905B50u;
inline constexpr unsigned data_00905B58 = 0x00905B58u;
inline constexpr unsigned data_00905B60 = 0x00905B60u;
inline constexpr unsigned data_00905B64 = 0x00905B64u;
inline constexpr unsigned data_00905B68 = 0x00905B68u;
inline constexpr unsigned data_00905B6C = 0x00905B6Cu;
inline constexpr unsigned data_00905B70 = 0x00905B70u;
inline constexpr unsigned data_00905B78 = 0x00905B78u;
inline constexpr unsigned data_00905B80 = 0x00905B80u;
inline constexpr unsigned data_00905B84 = 0x00905B84u;
inline constexpr unsigned data_00905B88 = 0x00905B88u;
inline constexpr unsigned data_00905B8C = 0x00905B8Cu;
inline constexpr unsigned data_00905B90 = 0x00905B90u;
inline constexpr unsigned data_00905B98 = 0x00905B98u;
inline constexpr unsigned data_00905BA0 = 0x00905BA0u;
inline constexpr unsigned data_00905BA4 = 0x00905BA4u;
inline constexpr unsigned data_00905BA8 = 0x00905BA8u;
inline constexpr unsigned data_00905BAC = 0x00905BACu;
inline constexpr unsigned data_00905BB0 = 0x00905BB0u;
inline constexpr unsigned data_00905BB8 = 0x00905BB8u;
inline constexpr unsigned data_00905BC0 = 0x00905BC0u;
inline constexpr unsigned data_00905BC4 = 0x00905BC4u;
inline constexpr unsigned data_00905BC8 = 0x00905BC8u;
inline constexpr unsigned data_00905BCC = 0x00905BCCu;
inline constexpr unsigned data_00905BD0 = 0x00905BD0u;
inline constexpr unsigned data_00905BD8 = 0x00905BD8u;
inline constexpr unsigned data_00905BE0 = 0x00905BE0u;
inline constexpr unsigned data_00905BE4 = 0x00905BE4u;
inline constexpr unsigned data_00905BE8 = 0x00905BE8u;
inline constexpr unsigned data_00905BEC = 0x00905BECu;
inline constexpr unsigned data_00905BF0 = 0x00905BF0u;
inline constexpr unsigned data_00905BF8 = 0x00905BF8u;
inline constexpr unsigned data_00905C00 = 0x00905C00u;
inline constexpr unsigned data_00905C04 = 0x00905C04u;
inline constexpr unsigned data_00905C08 = 0x00905C08u;
inline constexpr unsigned data_00905C0C = 0x00905C0Cu;
inline constexpr unsigned data_00905C10 = 0x00905C10u;
inline constexpr unsigned data_00905CA0 = 0x00905CA0u;
inline constexpr unsigned data_00905CA4 = 0x00905CA4u;
inline constexpr unsigned data_00905CA8 = 0x00905CA8u;
inline constexpr unsigned data_00905CAC = 0x00905CACu;
inline constexpr unsigned data_00905E20 = 0x00905E20u;
inline constexpr unsigned bss_0091132C = 0x0091132Cu;
inline constexpr unsigned bss_00926164 = 0x00926164u;
inline constexpr unsigned bss_00926168 = 0x00926168u;
inline constexpr unsigned bss_0092617C = 0x0092617Cu;
inline constexpr unsigned bss_00926180 = 0x00926180u;
inline constexpr unsigned bss_00926190 = 0x00926190u;
inline constexpr unsigned bss_009261A0 = 0x009261A0u;
inline constexpr unsigned bss_009261A4 = 0x009261A4u;
inline constexpr unsigned bss_009261C0 = 0x009261C0u;
inline constexpr unsigned bss_0092C568 = 0x0092C568u;
inline constexpr unsigned bss_0092C57C = 0x0092C57Cu;
inline constexpr unsigned bss_0092C580 = 0x0092C580u;
inline constexpr unsigned bss_0092C590 = 0x0092C590u;
inline constexpr unsigned bss_0092C618 = 0x0092C618u;
inline constexpr unsigned bss_0092C670 = 0x0092C670u;
inline constexpr unsigned bss_0092C718 = 0x0092C718u;
inline constexpr unsigned bss_00937548 = 0x00937548u;
inline constexpr unsigned bss_009376C8 = 0x009376C8u;
inline constexpr unsigned bss_009377FC = 0x009377FCu;
inline constexpr unsigned bss_00937804 = 0x00937804u;
inline constexpr unsigned bss_00938210 = 0x00938210u;
inline constexpr unsigned bss_00938214 = 0x00938214u;
inline constexpr unsigned bss_0093839C = 0x0093839Cu;
inline constexpr unsigned bss_009383A8 = 0x009383A8u;
inline constexpr unsigned bss_009383B0 = 0x009383B0u;
inline constexpr unsigned bss_009384B0 = 0x009384B0u;
inline constexpr unsigned bss_009AF270 = 0x009AF270u;
inline constexpr unsigned bss_009AF274 = 0x009AF274u;
inline constexpr unsigned bss_009B0910 = 0x009B0910u;
inline constexpr unsigned bss_009B0968 = 0x009B0968u;
inline constexpr unsigned bss_009B098C = 0x009B098Cu;
inline constexpr unsigned bss_009B0990 = 0x009B0990u;
inline constexpr unsigned bss_009B09DC = 0x009B09DCu;
inline constexpr unsigned bss_009B0BD8 = 0x009B0BD8u;
inline constexpr unsigned bss_009B2AC0 = 0x009B2AC0u;
inline constexpr unsigned bss_009B3670 = 0x009B3670u;
inline constexpr unsigned bss_009B3678 = 0x009B3678u;
inline constexpr unsigned bss_009B367C = 0x009B367Cu;
inline constexpr unsigned bss_009B3680 = 0x009B3680u;
inline constexpr unsigned bss_009B3684 = 0x009B3684u;
inline constexpr unsigned bss_009B3688 = 0x009B3688u;
inline constexpr unsigned bss_009B368C = 0x009B368Cu;
inline constexpr unsigned bss_009B3690 = 0x009B3690u;
inline constexpr unsigned bss_009B3694 = 0x009B3694u;
inline constexpr unsigned bss_009B3698 = 0x009B3698u;
inline constexpr unsigned bss_009B369C = 0x009B369Cu;
inline constexpr unsigned bss_009B36A0 = 0x009B36A0u;
inline constexpr unsigned bss_009B36A4 = 0x009B36A4u;
inline constexpr unsigned bss_009B36A8 = 0x009B36A8u;
inline constexpr unsigned bss_009B36AC = 0x009B36ACu;
inline constexpr unsigned bss_009B36B0 = 0x009B36B0u;
inline constexpr unsigned bss_009B36B4 = 0x009B36B4u;
inline constexpr unsigned bss_009B36B8 = 0x009B36B8u;
inline constexpr unsigned bss_009B36BC = 0x009B36BCu;
inline constexpr unsigned bss_009B36C0 = 0x009B36C0u;
inline constexpr unsigned bss_009B36C4 = 0x009B36C4u;
inline constexpr unsigned bss_009B36C8 = 0x009B36C8u;
inline constexpr unsigned bss_009B36CC = 0x009B36CCu;
inline constexpr unsigned bss_009B36D0 = 0x009B36D0u;
inline constexpr unsigned bss_009B36D4 = 0x009B36D4u;
inline constexpr unsigned bss_009B3760 = 0x009B3760u;
inline constexpr unsigned bss_009B3764 = 0x009B3764u;
inline constexpr unsigned bss_009B3768 = 0x009B3768u;
inline constexpr unsigned bss_009B376C = 0x009B376Cu;
inline constexpr unsigned bss_009B9E50 = 0x009B9E50u;
inline constexpr unsigned bss_009B9E54 = 0x009B9E54u;
inline constexpr unsigned rdata_008ABF34 = 0x008ABF34u;
inline constexpr unsigned rdata_008AC448 = 0x008AC448u;
inline constexpr unsigned rdata_008AC788 = 0x008AC788u;
inline constexpr unsigned simpleRigidBodyFactoryName = 0x008AA4CCu;
inline constexpr unsigned physicsObjectInterfaceTables = 0x008AA4DCu;
inline constexpr unsigned registeredRigidBodyInterfaceTables = 0x008AC210u;
inline constexpr unsigned vehicleRenderTurnConstants = 0x008B2B8Cu;
inline constexpr unsigned hugeTrafficResourceName = 0x008B4240u;
inline constexpr unsigned bigTrafficResourceName = 0x008B424Cu;
inline constexpr unsigned trafficAndCopResourceNames = 0x008B4258u;
inline constexpr unsigned racingResourceName = 0x008B4264u;
inline constexpr unsigned rearDefrosterPartName = 0x008B4B88u;
inline constexpr unsigned frontWindowPartName = 0x008B4B98u;
inline constexpr unsigned rearSideCullPartName = 0x008B5390u;
inline constexpr unsigned frontSideCullPartName = 0x008B53ACu;
inline constexpr unsigned leftRearBrakeCullPartName = 0x008B53CCu;
inline constexpr unsigned rightRearBrakeCullPartName = 0x008B53E8u;
inline constexpr unsigned rightFrontBrakeCullPartName = 0x008B5404u;
inline constexpr unsigned leftFrontBrakeCullPartName = 0x008B5420u;
inline constexpr unsigned leftRearTireCullPartName = 0x008B543Cu;
inline constexpr unsigned rightRearTireCullPartName = 0x008B5458u;
inline constexpr unsigned rightFrontTireCullPartName = 0x008B5474u;
inline constexpr unsigned leftFrontTireCullPartName = 0x008B5490u;
}  // namespace at

// Original one-state factory allocation unwind entries and FuncInfo records.
struct __attribute__((packed)) NativeFactoryUnwindInfo {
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
static_assert(sizeof(NativeFactoryUnwindInfo) == 36);
static_assert(offsetof(NativeFactoryUnwindInfo, magic) == 8);
static_assert(offsetof(NativeFactoryUnwindInfo, unwind_map) == 16);
extern NFS_COPY_READONLY NativeFactoryUnwindInfo NFS_COPY_NAME(rdata_008E0CC8);
extern NFS_COPY_READONLY NativeFactoryUnwindInfo NFS_COPY_NAME(rdata_008E1370);

extern NFS_COPY_READONLY NativeFactoryUnwindInfo NFS_COPY_NAME(rdata_008DE76C);
extern NFS_COPY_READONLY NativeFactoryUnwindInfo NFS_COPY_NAME(rdata_008E0274);
extern NFS_COPY_READONLY NativeFactoryUnwindInfo NFS_COPY_NAME(rdata_008E035C);
extern NFS_COPY_READONLY NativeFactoryUnwindInfo NFS_COPY_NAME(rdata_008E057C);
extern NFS_COPY_READONLY NativeFactoryUnwindInfo NFS_COPY_NAME(rdata_008E05C4);
extern NFS_COPY_READONLY NativeFactoryUnwindInfo NFS_COPY_NAME(rdata_008E0864);
extern NFS_COPY_READONLY NativeFactoryUnwindInfo NFS_COPY_NAME(rdata_008E0D7C);
extern NFS_COPY_READONLY NativeFactoryUnwindInfo NFS_COPY_NAME(rdata_008E0DA0);
extern NFS_COPY_READONLY NativeFactoryUnwindInfo NFS_COPY_NAME(rdata_008E0DE8);
extern NFS_COPY_READONLY NativeFactoryUnwindInfo NFS_COPY_NAME(rdata_008E13DC);

// Native DamageVehicle/ DamageRacer construction maps and FuncInfo.
template <unsigned States>
struct __attribute__((packed)) NativeDamageUnwindInfo {
    struct __attribute__((packed)) Entry {
        int32_t next_state;
        NfsCodePtr action;
    } unwind[States];
    uint32_t magic;
    int32_t max_state;
    NfsPtr unwind_map;
    uint32_t try_count;
    NfsPtr try_map;
    uint32_t ip_count;
    NfsPtr ip_map;
};
static_assert(sizeof(NativeDamageUnwindInfo<6>) == 76);
static_assert(offsetof(NativeDamageUnwindInfo<6>, magic) == 48);
static_assert(offsetof(NativeDamageUnwindInfo<6>, unwind_map) == 56);
static_assert(sizeof(NativeDamageUnwindInfo<2>) == 44);
static_assert(offsetof(NativeDamageUnwindInfo<2>, magic) == 16);
static_assert(offsetof(NativeDamageUnwindInfo<2>, unwind_map) == 24);


// Native VehicleBehavior constructor unwind metadata.
static_assert(sizeof(NativeDamageUnwindInfo<1>) == 36);
static_assert(offsetof(NativeDamageUnwindInfo<1>, magic) == 8);
static_assert(offsetof(NativeDamageUnwindInfo<1>, unwind_map) == 16);


// 0x008E0FB4: DamageVehicle six-state destructor map and FuncInfo at +48.


// 0x8e1000: Destroy_6b8a00 one-state destructor map and FuncInfo at +8.

// 0x8e1024: Destroy_6b8b60 one-state destructor map and FuncInfo at +8.

}  // namespace nfs::copy

namespace nfs::car {

inline constexpr auto kSmackableInstanceCount = NFS_COPY_LOCATION(bss_0092616C);
inline constexpr auto kDrawVehiclePartCount = NFS_COPY_LOCATION(bss_00937808);

}  // namespace nfs::car
