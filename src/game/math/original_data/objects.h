// The objects of the copy of the original's data owned by `math`, by
// name: one `extern` declaration per label, of the type its definition has
// in bss.cpp, data.cpp, rdata.cpp, in `nfs::copy`. Code names an object
// here instead of its address in the original: `::nfs::copy::data_008EB1A8`
// for the whole object read with its own type, `NFS_AT(data_008EB290, 0x14)`
// for its address plus an offset (core/original.h). The definitions include
// this header, so a declaration that drifts from its definition does not
// compile. Written by scratchpad/item3/gen_copy.py.
#pragma once

#include "core/original_data/copy.h"
#include "game/math/sampling/tire_lateral_force_tuning.h"

namespace nfs::copy {
struct __attribute__((packed)) ReferenceSlabThicknessRecord {
    float value;
    uint32_t unk_04[5];
};
static_assert(sizeof(ReferenceSlabThicknessRecord) == 0x18);
static_assert(offsetof(ReferenceSlabThicknessRecord, value) == 0);
extern NFS_COPY_READONLY ReferenceSlabThicknessRecord referenceSlabHalfThickness __asm__("referenceSlabHalfThickness");

extern NFS_COPY_READONLY float geometryNegativeTolerance __asm__("geometryNegativeTolerance");

struct __attribute__((packed)) VectorComponentEpsilonRecord {
    float value;
    uint32_t unk_04;
};
static_assert(sizeof(VectorComponentEpsilonRecord) == 0x8);
static_assert(offsetof(VectorComponentEpsilonRecord, value) == 0);
extern NFS_COPY_READONLY VectorComponentEpsilonRecord vectorComponentEpsilon __asm__("vectorComponentEpsilon");

struct __attribute__((packed)) Bss_00911190 {
    uint32_t unk_00;
    uint8_t unk_04[12];
    uint32_t unk_10;
    uint8_t unk_14[60];
};
struct __attribute__((packed)) Bss_00911270 {
    float field_00;
    float field_04;
    float field_08;
    uint8_t unk_0C[4];
};
struct __attribute__((packed)) Bss_00911280 {
    uint32_t field_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Bss_0091CF0C {
    uint32_t unk_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Bss_0091DD54 {
    float field_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Bss_00925974 {
    float field_00;
    uint8_t unk_04[8];
};
struct __attribute__((packed)) Bss_00925F38 {
    float field_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Bss_00926008 {
    float field_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Bss_00982C70 {
    uint8_t unk_00;
    uint8_t unk_01[3];
};
struct __attribute__((packed)) Bss_00988EF8 {
    uint8_t unk_00;
    uint8_t unk_01[19];
};
struct __attribute__((packed)) Bss_009B3548 {
    float field_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Bss_009B3B84 {
    float field_00;
    float field_04;
    float field_08;
    uint8_t unk_0C[4];
    float field_10;
    float field_14;
    float field_18;
    uint8_t unk_1C[4];
    float field_20;
    float field_24;
    float field_28;
    uint8_t field_2C;
    uint8_t unk_2D;
    uint8_t unk_2E[2];
    uint32_t field_30;
    uint32_t unk_34;
    uint32_t unk_38;
};
struct __attribute__((packed)) Bss_009B3BC0 {
    uint8_t field_00;
    uint8_t unk_01[7];
};
struct __attribute__((packed)) Data_008ECD78 {
    uint32_t unk_00[256];
    uint8_t unk_400[8];
    uint16_t unk_408[132];
};
using Data_008ED288 = uint16_t[130];
struct __attribute__((packed)) Data_008EE2A0 {
    NfsPtr field_00;
    int32_t field_04;
    uint8_t unk_08[8];
};
struct __attribute__((packed)) Data_008F5928 {
    uint32_t unk_00;
    uint32_t unk_04;
};
struct __attribute__((packed)) Data_008F816C {
    float field_00;
    uint32_t unk_04[2];
};
struct Data_008F8A94 {
    float field_00;
    ::nfs::math::TireLateralForceTuning lateralForce;
};
static_assert(sizeof(Data_008F8A94) == 0x14);
static_assert(offsetof(Data_008F8A94, lateralForce) == 0x04);
struct __attribute__((packed)) Data_008F8D48 {
    float field_00;
    uint32_t unk_04[20];
};
struct __attribute__((packed)) Data_008F8FC4 {
    uint32_t unk_00;
    float field_04;
    uint32_t unk_08;
    float field_0C;
    NfsPtr field_10;
};
struct __attribute__((packed)) Data_008F8FE4 {
    float field_00;
    uint8_t unk_04[8];
};
struct __attribute__((packed)) Data_008F938C_00 {
    float field_00;
    uint32_t unk_04[7];
};
struct __attribute__((packed)) Data_008F938C {
    Data_008F938C_00 field_00[4];
    float field_80;
    uint32_t unk_84;
};
struct __attribute__((packed)) Data_008F9464 {
    float field_00;
    uint32_t unk_04[2];
};
struct __attribute__((packed)) Data_00904AF4 {
    float field_00;
    uint32_t unk_04[13];
};
struct __attribute__((packed)) Data_00905CF4 {
    float field_00;
};
static_assert(sizeof(Data_00905CF4) == 4);
struct __attribute__((packed)) Rdata_00894158 {
    float field_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Rdata_00894584 {
    float field_00;
    uint32_t unk_04[2];
    NfsPtr field_0C;
};
struct __attribute__((packed)) Rdata_008945FC {
    float field_00;
    uint32_t unk_04;
};
struct __attribute__((packed)) Rdata_00894614 {
    float field_00;
    uint32_t unk_04[12];
};
struct __attribute__((packed)) Rdata_00895064 {
    float field_00;
    char field_04[9];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_00895444 {
    float field_00;
    uint32_t unk_04[2];
};
struct __attribute__((packed)) Rdata_00895504 {
    float field_00;
    uint32_t unk_04[2];
};
struct __attribute__((packed)) Rdata_00895510 {
    float field_00;
    uint32_t unk_04;
};
struct __attribute__((packed)) Rdata_008955A0 {
    float field_00;
    char field_04[35];
    uint8_t unk_27[1];
};
struct __attribute__((packed)) Rdata_0089642C {
    float field_00;
    uint32_t unk_04;
};
struct __attribute__((packed)) Rdata_00897DE4 {
    float field_00;
    uint32_t unk_04;
};
struct __attribute__((packed)) Rdata_0089F704 {
    float field_00;
    uint32_t unk_04[5];
};
struct __attribute__((packed)) Rdata_008A2F9C {
    float field_00;
    uint32_t unk_04[3];
};
struct __attribute__((packed)) Rdata_008A30A8 {
    float field_00;
    uint32_t unk_04[33];
};
struct __attribute__((packed)) Rdata_008A34D8 {
    float field_00;
    NfsCodePtr field_04[2];
};
struct __attribute__((packed)) Rdata_008A8AB4 {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_008A8AC4 {
    char field_00[24];
    NfsCodePtr field_18[2];
};
struct __attribute__((packed)) Rdata_008A8DB8 {
    float field_00;
    char field_04[17];
    uint8_t unk_15[3];
};
struct __attribute__((packed)) Rdata_008AABF4 {
    float field_00;
    uint32_t unk_04[6];
    uint8_t unk_1C[8];
};
struct __attribute__((packed)) Rdata_008AADEC {
    float field_00;
    uint32_t unk_04[4];
    uint8_t unk_14[3];
};
struct __attribute__((packed)) Rdata_008AAE03 {
    uint8_t unk_00;
    float field_01;
    uint32_t unk_05;
};
struct __attribute__((packed)) Group_008AADEC {
    Rdata_008AADEC rdata_008AADEC;
    Rdata_008AAE03 rdata_008AAE03;
};
using Rdata_008AAE0C = float[6];
struct __attribute__((packed)) Rdata_008AAE60 {
    float field_00;
    uint32_t unk_04;
};
struct __attribute__((packed)) Rdata_008AAE68 {
    float field_00;
    uint32_t unk_04[6];
};
struct __attribute__((packed)) Rdata_008ADFA4 {
    float field_00;
    uint32_t unk_04[13];
};
struct __attribute__((packed)) Rdata_008B0488 {
    NfsCodePtr field_00[18];
    uint32_t unk_48;
    uint32_t unk_4C;
    uint32_t unk_50;
    uint32_t unk_54;
    uint8_t unk_58[12];
    uint32_t unk_64;
    uint8_t unk_68[8];
    uint32_t unk_70;
    uint8_t unk_74[12];
    uint32_t unk_80;
    uint8_t unk_84[8];
    uint32_t unk_8C;
};
struct __attribute__((packed)) Rdata_008B276C {
    float field_00;
    uint32_t unk_04;
};
struct __attribute__((packed)) Rdata_008B5CD8 {
    float field_00;
    uint32_t unk_04[29];
};
struct __attribute__((packed)) Rdata_008B9190 {
    double field_00;
    char field_08[26];
    uint8_t unk_22[2];
};
extern NFS_COPY_READONLY float rdata_00891084 __asm__("rdata_00891084");
extern NFS_COPY_READONLY float rdata_00891210 __asm__("rdata_00891210");
extern NFS_COPY_READONLY Rdata_00894158 rdata_00894158 __asm__("rdata_00894158");
extern NFS_COPY_READONLY float rdata_00894204 __asm__("rdata_00894204");
extern NFS_COPY_READONLY float rdata_00894208 __asm__("rdata_00894208");
extern NFS_COPY_READONLY float rdata_0089420C __asm__("rdata_0089420C");
extern NFS_COPY_READONLY float rdata_00894214 __asm__("rdata_00894214");
extern NFS_COPY_READONLY float rdata_00894218 __asm__("rdata_00894218");
extern NFS_COPY_READONLY float rdata_0089421C __asm__("rdata_0089421C");
extern NFS_COPY_READONLY float rdata_00894220 __asm__("rdata_00894220");
extern NFS_COPY_READONLY float rdata_00894224 __asm__("rdata_00894224");
extern NFS_COPY_READONLY float rdata_0089422C __asm__("rdata_0089422C");
extern NFS_COPY_READONLY float rdata_00894230 __asm__("rdata_00894230");
extern NFS_COPY_READONLY float rdata_00894234 __asm__("rdata_00894234");
extern NFS_COPY_READONLY Rdata_00894584 rdata_00894584 __asm__("rdata_00894584");
extern NFS_COPY_READONLY Rdata_008945FC rdata_008945FC __asm__("rdata_008945FC");
extern NFS_COPY_READONLY Rdata_00894614 rdata_00894614 __asm__("rdata_00894614");
extern NFS_COPY_READONLY float rdata_00894C10 __asm__("rdata_00894C10");
extern NFS_COPY_READONLY float rdata_00894C14 __asm__("rdata_00894C14");
extern NFS_COPY_READONLY float rdata_00895058 __asm__("rdata_00895058");
extern NFS_COPY_READONLY float rdata_0089505C __asm__("rdata_0089505C");
extern NFS_COPY_READONLY float rdata_00895060 __asm__("rdata_00895060");
extern NFS_COPY_READONLY Rdata_00895064 rdata_00895064 __asm__("rdata_00895064");
extern NFS_COPY_READONLY float rdata_0089507C __asm__("rdata_0089507C");
extern NFS_COPY_READONLY float rdata_00895080 __asm__("rdata_00895080");
extern NFS_COPY_READONLY Rdata_00895444 rdata_00895444 __asm__("rdata_00895444");
extern NFS_COPY_READONLY Rdata_00895504 rdata_00895504 __asm__("rdata_00895504");
extern NFS_COPY_READONLY Rdata_00895510 rdata_00895510 __asm__("rdata_00895510");
extern NFS_COPY_READONLY float rdata_00895518 __asm__("rdata_00895518");
extern NFS_COPY_READONLY Rdata_008955A0 rdata_008955A0 __asm__("rdata_008955A0");
extern NFS_COPY_READONLY float rdata_008957C4 __asm__("rdata_008957C4");
extern NFS_COPY_READONLY float rdata_00895C44 __asm__("rdata_00895C44");
extern NFS_COPY_READONLY Rdata_0089642C rdata_0089642C __asm__("rdata_0089642C");
extern NFS_COPY_READONLY float rdata_00896434 __asm__("rdata_00896434");
extern NFS_COPY_READONLY float rdata_00896438 __asm__("rdata_00896438");
extern NFS_COPY_READONLY float rdata_00896D68 __asm__("rdata_00896D68");
extern NFS_COPY_READONLY Rdata_00897DE4 rdata_00897DE4 __asm__("rdata_00897DE4");
extern NFS_COPY_READONLY float rdata_00899C90 __asm__("rdata_00899C90");
extern NFS_COPY_READONLY Rdata_0089F704 rdata_0089F704 __asm__("rdata_0089F704");
extern NFS_COPY_READONLY float rdata_008A2F94 __asm__("rdata_008A2F94");
extern NFS_COPY_READONLY float rdata_008A2F98 __asm__("rdata_008A2F98");
extern NFS_COPY_READONLY Rdata_008A2F9C rdata_008A2F9C __asm__("rdata_008A2F9C");
extern NFS_COPY_READONLY Rdata_008A30A8 rdata_008A30A8 __asm__("rdata_008A30A8");
extern NFS_COPY_READONLY Rdata_008A34D8 rdata_008A34D8 __asm__("rdata_008A34D8");
extern NFS_COPY_READONLY float rdata_008A34E4 __asm__("rdata_008A34E4");
extern NFS_COPY_READONLY Rdata_008A8AB4 rdata_008A8AB4 __asm__("rdata_008A8AB4");
extern NFS_COPY_READONLY Rdata_008A8AC4 rdata_008A8AC4 __asm__("rdata_008A8AC4");
extern NFS_COPY_READONLY Rdata_008A8DB8 rdata_008A8DB8 __asm__("rdata_008A8DB8");
extern NFS_COPY_READONLY Rdata_008AABF4 rdata_008AABF4 __asm__("rdata_008AABF4");
extern NFS_COPY_READONLY Rdata_008AADEC rdata_008AADEC __asm__("rdata_008AADEC");
extern NFS_COPY_READONLY Rdata_008AAE03 rdata_008AAE03 __asm__("rdata_008AAE03");
extern NFS_COPY_READONLY Rdata_008AAE0C rdata_008AAE0C __asm__("rdata_008AAE0C");
extern NFS_COPY_READONLY float rdata_008AAE40 __asm__("rdata_008AAE40");
extern NFS_COPY_READONLY Rdata_008AAE60 rdata_008AAE60 __asm__("rdata_008AAE60");
extern NFS_COPY_READONLY Rdata_008AAE68 rdata_008AAE68 __asm__("rdata_008AAE68");
extern NFS_COPY_READONLY float rdata_008AAE84 __asm__("rdata_008AAE84");
extern NFS_COPY_READONLY float rdata_008AB228 __asm__("rdata_008AB228");
extern NFS_COPY_READONLY float rdata_008AB234 __asm__("rdata_008AB234");
extern NFS_COPY_READONLY float rdata_008AB23C __asm__("rdata_008AB23C");
extern NFS_COPY_READONLY float rdata_008AB24C __asm__("rdata_008AB24C");
extern NFS_COPY_READONLY float rdata_008AB37C __asm__("rdata_008AB37C");
extern NFS_COPY_READONLY float rdata_008AB380 __asm__("rdata_008AB380");
extern NFS_COPY_READONLY float rdata_008ADF80 __asm__("rdata_008ADF80");
extern NFS_COPY_READONLY float rdata_008ADFA0 __asm__("rdata_008ADFA0");
extern NFS_COPY_READONLY Rdata_008ADFA4 rdata_008ADFA4 __asm__("rdata_008ADFA4");
extern NFS_COPY_READONLY float rdata_008AE824 __asm__("rdata_008AE824");
extern NFS_COPY_READONLY float rdata_008AE828 __asm__("rdata_008AE828");
extern NFS_COPY_READONLY float rdata_008AE82C __asm__("rdata_008AE82C");
extern NFS_COPY_READONLY float rdata_008B0474 __asm__("rdata_008B0474");
extern NFS_COPY_READONLY Rdata_008B0488 rdata_008B0488 __asm__("rdata_008B0488");
extern NFS_COPY_READONLY float rdata_008B2764 __asm__("rdata_008B2764");
extern NFS_COPY_READONLY float rdata_008B2768 __asm__("rdata_008B2768");
extern NFS_COPY_READONLY Rdata_008B276C rdata_008B276C __asm__("rdata_008B276C");
extern NFS_COPY_READONLY float rdata_008B2A3C __asm__("rdata_008B2A3C");
extern NFS_COPY_READONLY float rdata_008B5B2C __asm__("rdata_008B5B2C");
extern NFS_COPY_READONLY NfsDouble rdata_008B5BF8 __asm__("rdata_008B5BF8");
extern NFS_COPY_READONLY float rdata_008B5C98 __asm__("rdata_008B5C98");
extern NFS_COPY_READONLY float rdata_008B5CD0 __asm__("rdata_008B5CD0");
extern NFS_COPY_READONLY float rdata_008B5CD4 __asm__("rdata_008B5CD4");
extern NFS_COPY_READONLY Rdata_008B5CD8 rdata_008B5CD8 __asm__("rdata_008B5CD8");
extern NFS_COPY_READONLY NfsDouble rdata_008B9188 __asm__("rdata_008B9188");
extern NFS_COPY_READONLY Rdata_008B9190 rdata_008B9190 __asm__("rdata_008B9190");
extern NFS_COPY_READONLY float rdata_008C5DA0 __asm__("rdata_008C5DA0");
extern NFS_COPY_READONLY float rdata_008C5DBC __asm__("rdata_008C5DBC");
extern NFS_COPY_READONLY float rdata_008C5DC0 __asm__("rdata_008C5DC0");
extern NFS_COPY_READONLY float rdata_008C5DC4 __asm__("rdata_008C5DC4");
extern NFS_COPY_READONLY float rdata_008C5DC8 __asm__("rdata_008C5DC8");
extern NFS_COPY_READONLY float rdata_008C5DCC __asm__("rdata_008C5DCC");
extern Data_008ECD78 data_008ECD78 __asm__("data_008ECD78");
extern Data_008ED288 data_008ED288 __asm__("data_008ED288");
extern Data_008EE2A0 data_008EE2A0 __asm__("data_008EE2A0");
extern float data_008EE6A8 __asm__("data_008EE6A8");
extern float data_008EE6AC __asm__("data_008EE6AC");
extern Data_008F5928 data_008F5928 __asm__("data_008F5928");
extern Data_008F816C data_008F816C __asm__("data_008F816C");
extern uint32_t data_008F82F8 __asm__("data_008F82F8");
extern int32_t data_008F82FC __asm__("data_008F82FC");
extern float data_008F8A90 __asm__("data_008F8A90");
extern Data_008F8A94 data_008F8A94 __asm__("data_008F8A94");
extern float data_008F8AAC __asm__("data_008F8AAC");
extern float data_008F8D38 __asm__("data_008F8D38");
extern float data_008F8D3C __asm__("data_008F8D3C");
extern float data_008F8D40 __asm__("data_008F8D40");
extern float data_008F8D44 __asm__("data_008F8D44");
extern Data_008F8D48 data_008F8D48 __asm__("data_008F8D48");
extern Data_008F8FC4 data_008F8FC4 __asm__("data_008F8FC4");
extern float data_008F8FE0 __asm__("data_008F8FE0");
extern Data_008F8FE4 data_008F8FE4 __asm__("data_008F8FE4");
extern uint32_t data_008F9348 __asm__("data_008F9348");
extern float data_008F9370 __asm__("data_008F9370");
extern float data_008F9374 __asm__("data_008F9374");
extern float data_008F9378 __asm__("data_008F9378");
extern float data_008F937C __asm__("data_008F937C");
extern float data_008F9380 __asm__("data_008F9380");
extern float data_008F9384 __asm__("data_008F9384");
extern float data_008F9388 __asm__("data_008F9388");
extern Data_008F938C data_008F938C __asm__("data_008F938C");
extern float data_008F9460 __asm__("data_008F9460");
extern Data_008F9464 data_008F9464 __asm__("data_008F9464");
extern uint32_t data_008F9470 __asm__("data_008F9470");
extern uint32_t data_008F9478 __asm__("data_008F9478");
extern int32_t data_008F947C __asm__("data_008F947C");
extern uint32_t data_008F9480 __asm__("data_008F9480");
extern int32_t data_008F9484 __asm__("data_008F9484");
extern uint32_t data_008F9488 __asm__("data_008F9488");
extern float data_008F9B58 __asm__("data_008F9B58");
extern float data_009018C0 __asm__("data_009018C0");
extern float data_009018E4 __asm__("data_009018E4");
extern float data_009018E8 __asm__("data_009018E8");
extern float data_009018EC __asm__("data_009018EC");
extern float data_009018F0 __asm__("data_009018F0");
extern float data_00904AF0 __asm__("data_00904AF0");
extern Data_00904AF4 data_00904AF4 __asm__("data_00904AF4");
extern uint32_t data_0090580C __asm__("data_0090580C");
extern uint32_t data_00905CE0 __asm__("data_00905CE0");
extern Data_00905CF4 data_00905CF4 __asm__("data_00905CF4");
extern float data_00905D44 __asm__("data_00905D44");
extern Bss_00911190 bss_00911190 __asm__("bss_00911190");
extern uint32_t bss_00911234 __asm__("bss_00911234");
extern Bss_00911270 bss_00911270 __asm__("bss_00911270");
extern Bss_00911280 bss_00911280 __asm__("bss_00911280");
extern float bss_009117FC __asm__("bss_009117FC");
extern float bss_0091C194 __asm__("bss_0091C194");
extern float bss_0091C198 __asm__("bss_0091C198");
extern float bss_0091C19C __asm__("bss_0091C19C");
extern Bss_0091CF0C bss_0091CF0C __asm__("bss_0091CF0C");
extern float bss_0091DD50 __asm__("bss_0091DD50");
extern Bss_0091DD54 bss_0091DD54 __asm__("bss_0091DD54");
extern float bss_00925960 __asm__("bss_00925960");
extern uint32_t bss_0092596C __asm__("bss_0092596C");
extern Bss_00925974 bss_00925974 __asm__("bss_00925974");
extern float bss_00925B10 __asm__("bss_00925B10");
extern float bss_00925E68 __asm__("bss_00925E68");
extern float bss_00925E6C __asm__("bss_00925E6C");
extern Bss_00925F38 bss_00925F38 __asm__("bss_00925F38");
extern float bss_00926000 __asm__("bss_00926000");
extern float bss_00926004 __asm__("bss_00926004");
extern Bss_00926008 bss_00926008 __asm__("bss_00926008");
extern uint32_t bss_00926010 __asm__("bss_00926010");
extern uint32_t bss_00926120 __asm__("bss_00926120");
extern float bss_009377F4 __asm__("bss_009377F4");
extern float bss_009377F8 __asm__("bss_009377F8");
extern float bss_00938298 __asm__("bss_00938298");
extern Bss_00982C70 bss_00982C70 __asm__("bss_00982C70");
extern float bss_00988544 __asm__("bss_00988544");
extern float bss_00988EF4 __asm__("bss_00988EF4");
extern Bss_00988EF8 bss_00988EF8 __asm__("bss_00988EF8");
extern uint32_t bss_00993EFC __asm__("bss_00993EFC");
extern uint32_t bss_00993F00 __asm__("bss_00993F00");
extern uint32_t bss_00993F04 __asm__("bss_00993F04");
extern float bss_009B3544 __asm__("bss_009B3544");
extern Bss_009B3548 bss_009B3548 __asm__("bss_009B3548");
extern float bss_009B378C __asm__("bss_009B378C");
extern float bss_009B3950 __asm__("bss_009B3950");
extern Bss_009B3B84 bss_009B3B84 __asm__("bss_009B3B84");
extern Bss_009B3BC0 bss_009B3BC0 __asm__("bss_009B3BC0");

// The same objects as bytes, for NFS_AT: an address of the object and
// nothing said of its type, as the address was before it had a name.
// A file names an object one way or the other, never both: two
// declarations of one symbol are two objects to GCC.
namespace raw {
extern unsigned char referenceSlabHalfThickness[] __asm__("referenceSlabHalfThickness");
extern unsigned char geometryNegativeTolerance[] __asm__("geometryNegativeTolerance");
extern unsigned char vectorComponentEpsilon[] __asm__("vectorComponentEpsilon");
extern unsigned char rdata_00891084[] __asm__("rdata_00891084");
extern unsigned char rdata_00891210[] __asm__("rdata_00891210");
extern unsigned char rdata_00894158[] __asm__("rdata_00894158");
extern unsigned char rdata_00894204[] __asm__("rdata_00894204");
extern unsigned char rdata_00894208[] __asm__("rdata_00894208");
extern unsigned char rdata_0089420C[] __asm__("rdata_0089420C");
extern unsigned char rdata_00894214[] __asm__("rdata_00894214");
extern unsigned char rdata_00894218[] __asm__("rdata_00894218");
extern unsigned char rdata_0089421C[] __asm__("rdata_0089421C");
extern unsigned char rdata_00894220[] __asm__("rdata_00894220");
extern unsigned char rdata_00894224[] __asm__("rdata_00894224");
extern unsigned char rdata_0089422C[] __asm__("rdata_0089422C");
extern unsigned char rdata_00894230[] __asm__("rdata_00894230");
extern unsigned char rdata_00894234[] __asm__("rdata_00894234");
extern unsigned char rdata_00894584[] __asm__("rdata_00894584");
extern unsigned char rdata_008945FC[] __asm__("rdata_008945FC");
extern unsigned char rdata_00894614[] __asm__("rdata_00894614");
extern unsigned char rdata_00894C10[] __asm__("rdata_00894C10");
extern unsigned char rdata_00894C14[] __asm__("rdata_00894C14");
extern unsigned char rdata_00895058[] __asm__("rdata_00895058");
extern unsigned char rdata_0089505C[] __asm__("rdata_0089505C");
extern unsigned char rdata_00895060[] __asm__("rdata_00895060");
extern unsigned char rdata_00895064[] __asm__("rdata_00895064");
extern unsigned char rdata_0089507C[] __asm__("rdata_0089507C");
extern unsigned char rdata_00895080[] __asm__("rdata_00895080");
extern unsigned char rdata_00895444[] __asm__("rdata_00895444");
extern unsigned char rdata_00895504[] __asm__("rdata_00895504");
extern unsigned char rdata_00895510[] __asm__("rdata_00895510");
extern unsigned char rdata_00895518[] __asm__("rdata_00895518");
extern unsigned char rdata_008955A0[] __asm__("rdata_008955A0");
extern unsigned char rdata_008957C4[] __asm__("rdata_008957C4");
extern unsigned char rdata_00895C44[] __asm__("rdata_00895C44");
extern unsigned char rdata_0089642C[] __asm__("rdata_0089642C");
extern unsigned char rdata_00896434[] __asm__("rdata_00896434");
extern unsigned char rdata_00896438[] __asm__("rdata_00896438");
extern unsigned char rdata_00896D68[] __asm__("rdata_00896D68");
extern unsigned char rdata_00897DE4[] __asm__("rdata_00897DE4");
extern unsigned char rdata_00899C90[] __asm__("rdata_00899C90");
extern unsigned char rdata_0089F704[] __asm__("rdata_0089F704");
extern unsigned char rdata_008A2F94[] __asm__("rdata_008A2F94");
extern unsigned char rdata_008A2F98[] __asm__("rdata_008A2F98");
extern unsigned char rdata_008A2F9C[] __asm__("rdata_008A2F9C");
extern unsigned char rdata_008A30A8[] __asm__("rdata_008A30A8");
extern unsigned char rdata_008A34D8[] __asm__("rdata_008A34D8");
extern unsigned char rdata_008A34E4[] __asm__("rdata_008A34E4");
extern unsigned char rdata_008A8AB4[] __asm__("rdata_008A8AB4");
extern unsigned char rdata_008A8AC4[] __asm__("rdata_008A8AC4");
extern unsigned char rdata_008A8DB8[] __asm__("rdata_008A8DB8");
extern unsigned char rdata_008AABF4[] __asm__("rdata_008AABF4");
extern unsigned char rdata_008AADEC[] __asm__("rdata_008AADEC");
extern unsigned char rdata_008AAE03[] __asm__("rdata_008AAE03");
extern unsigned char rdata_008AAE0C[] __asm__("rdata_008AAE0C");
extern unsigned char rdata_008AAE40[] __asm__("rdata_008AAE40");
extern unsigned char rdata_008AAE60[] __asm__("rdata_008AAE60");
extern unsigned char rdata_008AAE68[] __asm__("rdata_008AAE68");
extern unsigned char rdata_008AAE84[] __asm__("rdata_008AAE84");
extern unsigned char rdata_008AB228[] __asm__("rdata_008AB228");
extern unsigned char rdata_008AB234[] __asm__("rdata_008AB234");
extern unsigned char rdata_008AB23C[] __asm__("rdata_008AB23C");
extern unsigned char rdata_008AB24C[] __asm__("rdata_008AB24C");
extern unsigned char rdata_008AB37C[] __asm__("rdata_008AB37C");
extern unsigned char rdata_008AB380[] __asm__("rdata_008AB380");
extern unsigned char rdata_008ADF80[] __asm__("rdata_008ADF80");
extern unsigned char rdata_008ADFA0[] __asm__("rdata_008ADFA0");
extern unsigned char rdata_008ADFA4[] __asm__("rdata_008ADFA4");
extern unsigned char rdata_008AE824[] __asm__("rdata_008AE824");
extern unsigned char rdata_008AE828[] __asm__("rdata_008AE828");
extern unsigned char rdata_008AE82C[] __asm__("rdata_008AE82C");
extern unsigned char rdata_008B0474[] __asm__("rdata_008B0474");
extern unsigned char rdata_008B0488[] __asm__("rdata_008B0488");
extern unsigned char rdata_008B2764[] __asm__("rdata_008B2764");
extern unsigned char rdata_008B2768[] __asm__("rdata_008B2768");
extern unsigned char rdata_008B276C[] __asm__("rdata_008B276C");
extern unsigned char rdata_008B2A3C[] __asm__("rdata_008B2A3C");
extern unsigned char rdata_008B5B2C[] __asm__("rdata_008B5B2C");
extern unsigned char rdata_008B5BF8[] __asm__("rdata_008B5BF8");
extern unsigned char rdata_008B5C98[] __asm__("rdata_008B5C98");
extern unsigned char rdata_008B5CD0[] __asm__("rdata_008B5CD0");
extern unsigned char rdata_008B5CD4[] __asm__("rdata_008B5CD4");
extern unsigned char rdata_008B5CD8[] __asm__("rdata_008B5CD8");
extern unsigned char rdata_008B9188[] __asm__("rdata_008B9188");
extern unsigned char rdata_008B9190[] __asm__("rdata_008B9190");
extern unsigned char rdata_008C5DA0[] __asm__("rdata_008C5DA0");
extern unsigned char rdata_008C5DBC[] __asm__("rdata_008C5DBC");
extern unsigned char rdata_008C5DC0[] __asm__("rdata_008C5DC0");
extern unsigned char rdata_008C5DC4[] __asm__("rdata_008C5DC4");
extern unsigned char rdata_008C5DC8[] __asm__("rdata_008C5DC8");
extern unsigned char rdata_008C5DCC[] __asm__("rdata_008C5DCC");
extern unsigned char data_008ECD78[] __asm__("data_008ECD78");
extern unsigned char data_008ED288[] __asm__("data_008ED288");
extern unsigned char data_008EE2A0[] __asm__("data_008EE2A0");
extern unsigned char data_008EE6A8[] __asm__("data_008EE6A8");
extern unsigned char data_008EE6AC[] __asm__("data_008EE6AC");
extern unsigned char data_008F5928[] __asm__("data_008F5928");
extern unsigned char data_008F816C[] __asm__("data_008F816C");
extern unsigned char data_008F82F8[] __asm__("data_008F82F8");
extern unsigned char data_008F82FC[] __asm__("data_008F82FC");
extern unsigned char data_008F8A90[] __asm__("data_008F8A90");
extern unsigned char data_008F8A94[] __asm__("data_008F8A94");
extern unsigned char data_008F8AAC[] __asm__("data_008F8AAC");
extern unsigned char data_008F8D38[] __asm__("data_008F8D38");
extern unsigned char data_008F8D3C[] __asm__("data_008F8D3C");
extern unsigned char data_008F8D40[] __asm__("data_008F8D40");
extern unsigned char data_008F8D44[] __asm__("data_008F8D44");
extern unsigned char data_008F8D48[] __asm__("data_008F8D48");
extern unsigned char data_008F8FC4[] __asm__("data_008F8FC4");
extern unsigned char data_008F8FE0[] __asm__("data_008F8FE0");
extern unsigned char data_008F8FE4[] __asm__("data_008F8FE4");
extern unsigned char data_008F9348[] __asm__("data_008F9348");
extern unsigned char data_008F9370[] __asm__("data_008F9370");
extern unsigned char data_008F9374[] __asm__("data_008F9374");
extern unsigned char data_008F9378[] __asm__("data_008F9378");
extern unsigned char data_008F937C[] __asm__("data_008F937C");
extern unsigned char data_008F9380[] __asm__("data_008F9380");
extern unsigned char data_008F9384[] __asm__("data_008F9384");
extern unsigned char data_008F9388[] __asm__("data_008F9388");
extern unsigned char data_008F938C[] __asm__("data_008F938C");
extern unsigned char data_008F9460[] __asm__("data_008F9460");
extern unsigned char data_008F9464[] __asm__("data_008F9464");
extern unsigned char data_008F9470[] __asm__("data_008F9470");
extern unsigned char data_008F9478[] __asm__("data_008F9478");
extern unsigned char data_008F947C[] __asm__("data_008F947C");
extern unsigned char data_008F9480[] __asm__("data_008F9480");
extern unsigned char data_008F9484[] __asm__("data_008F9484");
extern unsigned char data_008F9488[] __asm__("data_008F9488");
extern unsigned char data_008F9B58[] __asm__("data_008F9B58");
extern unsigned char data_009018C0[] __asm__("data_009018C0");
extern unsigned char data_009018E4[] __asm__("data_009018E4");
extern unsigned char data_009018E8[] __asm__("data_009018E8");
extern unsigned char data_009018EC[] __asm__("data_009018EC");
extern unsigned char data_009018F0[] __asm__("data_009018F0");
extern unsigned char data_00904AF0[] __asm__("data_00904AF0");
extern unsigned char data_00904AF4[] __asm__("data_00904AF4");
extern unsigned char data_0090580C[] __asm__("data_0090580C");
extern unsigned char data_00905CE0[] __asm__("data_00905CE0");
extern unsigned char data_00905CF4[] __asm__("data_00905CF4");
extern unsigned char data_00905D44[] __asm__("data_00905D44");
extern unsigned char bss_00911190[] __asm__("bss_00911190");
extern unsigned char bss_00911234[] __asm__("bss_00911234");
extern unsigned char bss_00911270[] __asm__("bss_00911270");
extern unsigned char bss_00911280[] __asm__("bss_00911280");
extern unsigned char bss_009117FC[] __asm__("bss_009117FC");
extern unsigned char bss_0091C194[] __asm__("bss_0091C194");
extern unsigned char bss_0091C198[] __asm__("bss_0091C198");
extern unsigned char bss_0091C19C[] __asm__("bss_0091C19C");
extern unsigned char bss_0091CF0C[] __asm__("bss_0091CF0C");
extern unsigned char bss_0091DD50[] __asm__("bss_0091DD50");
extern unsigned char bss_0091DD54[] __asm__("bss_0091DD54");
extern unsigned char bss_00925960[] __asm__("bss_00925960");
extern unsigned char bss_0092596C[] __asm__("bss_0092596C");
extern unsigned char bss_00925974[] __asm__("bss_00925974");
extern unsigned char bss_00925B10[] __asm__("bss_00925B10");
extern unsigned char bss_00925E68[] __asm__("bss_00925E68");
extern unsigned char bss_00925E6C[] __asm__("bss_00925E6C");
extern unsigned char bss_00925F38[] __asm__("bss_00925F38");
extern unsigned char bss_00926000[] __asm__("bss_00926000");
extern unsigned char bss_00926004[] __asm__("bss_00926004");
extern unsigned char bss_00926008[] __asm__("bss_00926008");
extern unsigned char bss_00926010[] __asm__("bss_00926010");
extern unsigned char bss_00926120[] __asm__("bss_00926120");
extern unsigned char bss_009377F4[] __asm__("bss_009377F4");
extern unsigned char bss_009377F8[] __asm__("bss_009377F8");
extern unsigned char bss_00938298[] __asm__("bss_00938298");
extern unsigned char bss_00982C70[] __asm__("bss_00982C70");
extern unsigned char bss_00988544[] __asm__("bss_00988544");
extern unsigned char bss_00988EF4[] __asm__("bss_00988EF4");
extern unsigned char bss_00988EF8[] __asm__("bss_00988EF8");
extern unsigned char bss_00993EFC[] __asm__("bss_00993EFC");
extern unsigned char bss_00993F00[] __asm__("bss_00993F00");
extern unsigned char bss_00993F04[] __asm__("bss_00993F04");
extern unsigned char bss_009B3544[] __asm__("bss_009B3544");
extern unsigned char bss_009B3548[] __asm__("bss_009B3548");
extern unsigned char bss_009B378C[] __asm__("bss_009B378C");
extern unsigned char bss_009B3950[] __asm__("bss_009B3950");
extern unsigned char bss_009B3B84[] __asm__("bss_009B3B84");
extern unsigned char bss_009B3BC0[] __asm__("bss_009B3BC0");
}  // namespace raw

// The original's address of each label: the label is the address.
namespace at {
inline constexpr unsigned referenceSlabHalfThickness = 0x008B2C18u;
inline constexpr unsigned geometryNegativeTolerance = 0x008A355Cu;
inline constexpr unsigned vectorComponentEpsilon = 0x008A2BE0u;
inline constexpr unsigned rdata_00891084 = 0x00891084u;
inline constexpr unsigned rdata_00891210 = 0x00891210u;
inline constexpr unsigned rdata_00894158 = 0x00894158u;
inline constexpr unsigned rdata_00894204 = 0x00894204u;
inline constexpr unsigned rdata_00894208 = 0x00894208u;
inline constexpr unsigned rdata_0089420C = 0x0089420Cu;
inline constexpr unsigned rdata_00894214 = 0x00894214u;
inline constexpr unsigned rdata_00894218 = 0x00894218u;
inline constexpr unsigned rdata_0089421C = 0x0089421Cu;
inline constexpr unsigned rdata_00894220 = 0x00894220u;
inline constexpr unsigned rdata_00894224 = 0x00894224u;
inline constexpr unsigned rdata_0089422C = 0x0089422Cu;
inline constexpr unsigned rdata_00894230 = 0x00894230u;
inline constexpr unsigned rdata_00894234 = 0x00894234u;
inline constexpr unsigned rdata_00894584 = 0x00894584u;
inline constexpr unsigned rdata_008945FC = 0x008945FCu;
inline constexpr unsigned rdata_00894614 = 0x00894614u;
inline constexpr unsigned rdata_00894C10 = 0x00894C10u;
inline constexpr unsigned rdata_00894C14 = 0x00894C14u;
inline constexpr unsigned rdata_00895058 = 0x00895058u;
inline constexpr unsigned rdata_0089505C = 0x0089505Cu;
inline constexpr unsigned rdata_00895060 = 0x00895060u;
inline constexpr unsigned rdata_00895064 = 0x00895064u;
inline constexpr unsigned rdata_0089507C = 0x0089507Cu;
inline constexpr unsigned rdata_00895080 = 0x00895080u;
inline constexpr unsigned rdata_00895444 = 0x00895444u;
inline constexpr unsigned rdata_00895504 = 0x00895504u;
inline constexpr unsigned rdata_00895510 = 0x00895510u;
inline constexpr unsigned rdata_00895518 = 0x00895518u;
inline constexpr unsigned rdata_008955A0 = 0x008955A0u;
inline constexpr unsigned rdata_008957C4 = 0x008957C4u;
inline constexpr unsigned rdata_00895C44 = 0x00895C44u;
inline constexpr unsigned rdata_0089642C = 0x0089642Cu;
inline constexpr unsigned rdata_00896434 = 0x00896434u;
inline constexpr unsigned rdata_00896438 = 0x00896438u;
inline constexpr unsigned rdata_00896D68 = 0x00896D68u;
inline constexpr unsigned rdata_00897DE4 = 0x00897DE4u;
inline constexpr unsigned rdata_00899C90 = 0x00899C90u;
inline constexpr unsigned rdata_0089F704 = 0x0089F704u;
inline constexpr unsigned rdata_008A2F94 = 0x008A2F94u;
inline constexpr unsigned rdata_008A2F98 = 0x008A2F98u;
inline constexpr unsigned rdata_008A2F9C = 0x008A2F9Cu;
inline constexpr unsigned rdata_008A30A8 = 0x008A30A8u;
inline constexpr unsigned rdata_008A34D8 = 0x008A34D8u;
inline constexpr unsigned rdata_008A34E4 = 0x008A34E4u;
inline constexpr unsigned rdata_008A8AB4 = 0x008A8AB4u;
inline constexpr unsigned rdata_008A8AC4 = 0x008A8AC4u;
inline constexpr unsigned rdata_008A8DB8 = 0x008A8DB8u;
inline constexpr unsigned rdata_008AABF4 = 0x008AABF4u;
inline constexpr unsigned rdata_008AADEC = 0x008AADECu;
inline constexpr unsigned rdata_008AAE03 = 0x008AAE03u;
inline constexpr unsigned rdata_008AAE0C = 0x008AAE0Cu;
inline constexpr unsigned rdata_008AAE40 = 0x008AAE40u;
inline constexpr unsigned rdata_008AAE60 = 0x008AAE60u;
inline constexpr unsigned rdata_008AAE68 = 0x008AAE68u;
inline constexpr unsigned rdata_008AAE84 = 0x008AAE84u;
inline constexpr unsigned rdata_008AB228 = 0x008AB228u;
inline constexpr unsigned rdata_008AB234 = 0x008AB234u;
inline constexpr unsigned rdata_008AB23C = 0x008AB23Cu;
inline constexpr unsigned rdata_008AB24C = 0x008AB24Cu;
inline constexpr unsigned rdata_008AB37C = 0x008AB37Cu;
inline constexpr unsigned rdata_008AB380 = 0x008AB380u;
inline constexpr unsigned rdata_008ADF80 = 0x008ADF80u;
inline constexpr unsigned rdata_008ADFA0 = 0x008ADFA0u;
inline constexpr unsigned rdata_008ADFA4 = 0x008ADFA4u;
inline constexpr unsigned rdata_008AE824 = 0x008AE824u;
inline constexpr unsigned rdata_008AE828 = 0x008AE828u;
inline constexpr unsigned rdata_008AE82C = 0x008AE82Cu;
inline constexpr unsigned rdata_008B0474 = 0x008B0474u;
inline constexpr unsigned rdata_008B0488 = 0x008B0488u;
inline constexpr unsigned rdata_008B2764 = 0x008B2764u;
inline constexpr unsigned rdata_008B2768 = 0x008B2768u;
inline constexpr unsigned rdata_008B276C = 0x008B276Cu;
inline constexpr unsigned rdata_008B2A3C = 0x008B2A3Cu;
inline constexpr unsigned rdata_008B5B2C = 0x008B5B2Cu;
inline constexpr unsigned rdata_008B5BF8 = 0x008B5BF8u;
inline constexpr unsigned rdata_008B5C98 = 0x008B5C98u;
inline constexpr unsigned rdata_008B5CD0 = 0x008B5CD0u;
inline constexpr unsigned rdata_008B5CD4 = 0x008B5CD4u;
inline constexpr unsigned rdata_008B5CD8 = 0x008B5CD8u;
inline constexpr unsigned rdata_008B9188 = 0x008B9188u;
inline constexpr unsigned rdata_008B9190 = 0x008B9190u;
inline constexpr unsigned rdata_008C5DA0 = 0x008C5DA0u;
inline constexpr unsigned rdata_008C5DBC = 0x008C5DBCu;
inline constexpr unsigned rdata_008C5DC0 = 0x008C5DC0u;
inline constexpr unsigned rdata_008C5DC4 = 0x008C5DC4u;
inline constexpr unsigned rdata_008C5DC8 = 0x008C5DC8u;
inline constexpr unsigned rdata_008C5DCC = 0x008C5DCCu;
inline constexpr unsigned data_008ECD78 = 0x008ECD78u;
inline constexpr unsigned data_008ED288 = 0x008ED288u;
inline constexpr unsigned data_008EE2A0 = 0x008EE2A0u;
inline constexpr unsigned data_008EE6A8 = 0x008EE6A8u;
inline constexpr unsigned data_008EE6AC = 0x008EE6ACu;
inline constexpr unsigned data_008F5928 = 0x008F5928u;
inline constexpr unsigned data_008F816C = 0x008F816Cu;
inline constexpr unsigned data_008F82F8 = 0x008F82F8u;
inline constexpr unsigned data_008F82FC = 0x008F82FCu;
inline constexpr unsigned data_008F8A90 = 0x008F8A90u;
inline constexpr unsigned data_008F8A94 = 0x008F8A94u;
inline constexpr unsigned data_008F8AAC = 0x008F8AACu;
inline constexpr unsigned data_008F8D38 = 0x008F8D38u;
inline constexpr unsigned data_008F8D3C = 0x008F8D3Cu;
inline constexpr unsigned data_008F8D40 = 0x008F8D40u;
inline constexpr unsigned data_008F8D44 = 0x008F8D44u;
inline constexpr unsigned data_008F8D48 = 0x008F8D48u;
inline constexpr unsigned data_008F8FC4 = 0x008F8FC4u;
inline constexpr unsigned data_008F8FE0 = 0x008F8FE0u;
inline constexpr unsigned data_008F8FE4 = 0x008F8FE4u;
inline constexpr unsigned data_008F9348 = 0x008F9348u;
inline constexpr unsigned data_008F9370 = 0x008F9370u;
inline constexpr unsigned data_008F9374 = 0x008F9374u;
inline constexpr unsigned data_008F9378 = 0x008F9378u;
inline constexpr unsigned data_008F937C = 0x008F937Cu;
inline constexpr unsigned data_008F9380 = 0x008F9380u;
inline constexpr unsigned data_008F9384 = 0x008F9384u;
inline constexpr unsigned data_008F9388 = 0x008F9388u;
inline constexpr unsigned data_008F938C = 0x008F938Cu;
inline constexpr unsigned data_008F9460 = 0x008F9460u;
inline constexpr unsigned data_008F9464 = 0x008F9464u;
inline constexpr unsigned data_008F9470 = 0x008F9470u;
inline constexpr unsigned data_008F9478 = 0x008F9478u;
inline constexpr unsigned data_008F947C = 0x008F947Cu;
inline constexpr unsigned data_008F9480 = 0x008F9480u;
inline constexpr unsigned data_008F9484 = 0x008F9484u;
inline constexpr unsigned data_008F9488 = 0x008F9488u;
inline constexpr unsigned data_008F9B58 = 0x008F9B58u;
inline constexpr unsigned data_009018C0 = 0x009018C0u;
inline constexpr unsigned data_009018E4 = 0x009018E4u;
inline constexpr unsigned data_009018E8 = 0x009018E8u;
inline constexpr unsigned data_009018EC = 0x009018ECu;
inline constexpr unsigned data_009018F0 = 0x009018F0u;
inline constexpr unsigned data_00904AF0 = 0x00904AF0u;
inline constexpr unsigned data_00904AF4 = 0x00904AF4u;
inline constexpr unsigned data_0090580C = 0x0090580Cu;
inline constexpr unsigned data_00905CE0 = 0x00905CE0u;
inline constexpr unsigned data_00905CF4 = 0x00905CF4u;
inline constexpr unsigned data_00905D44 = 0x00905D44u;
inline constexpr unsigned bss_00911190 = 0x00911190u;
inline constexpr unsigned bss_00911234 = 0x00911234u;
inline constexpr unsigned bss_00911270 = 0x00911270u;
inline constexpr unsigned bss_00911280 = 0x00911280u;
inline constexpr unsigned bss_009117FC = 0x009117FCu;
inline constexpr unsigned bss_0091C194 = 0x0091C194u;
inline constexpr unsigned bss_0091C198 = 0x0091C198u;
inline constexpr unsigned bss_0091C19C = 0x0091C19Cu;
inline constexpr unsigned bss_0091CF0C = 0x0091CF0Cu;
inline constexpr unsigned bss_0091DD50 = 0x0091DD50u;
inline constexpr unsigned bss_0091DD54 = 0x0091DD54u;
inline constexpr unsigned bss_00925960 = 0x00925960u;
inline constexpr unsigned bss_0092596C = 0x0092596Cu;
inline constexpr unsigned bss_00925974 = 0x00925974u;
inline constexpr unsigned bss_00925B10 = 0x00925B10u;
inline constexpr unsigned bss_00925E68 = 0x00925E68u;
inline constexpr unsigned bss_00925E6C = 0x00925E6Cu;
inline constexpr unsigned bss_00925F38 = 0x00925F38u;
inline constexpr unsigned bss_00926000 = 0x00926000u;
inline constexpr unsigned bss_00926004 = 0x00926004u;
inline constexpr unsigned bss_00926008 = 0x00926008u;
inline constexpr unsigned bss_00926010 = 0x00926010u;
inline constexpr unsigned bss_00926120 = 0x00926120u;
inline constexpr unsigned bss_009377F4 = 0x009377F4u;
inline constexpr unsigned bss_009377F8 = 0x009377F8u;
inline constexpr unsigned bss_00938298 = 0x00938298u;
inline constexpr unsigned bss_00982C70 = 0x00982C70u;
inline constexpr unsigned bss_00988544 = 0x00988544u;
inline constexpr unsigned bss_00988EF4 = 0x00988EF4u;
inline constexpr unsigned bss_00988EF8 = 0x00988EF8u;
inline constexpr unsigned bss_00993EFC = 0x00993EFCu;
inline constexpr unsigned bss_00993F00 = 0x00993F00u;
inline constexpr unsigned bss_00993F04 = 0x00993F04u;
inline constexpr unsigned bss_009B3544 = 0x009B3544u;
inline constexpr unsigned bss_009B3548 = 0x009B3548u;
inline constexpr unsigned bss_009B378C = 0x009B378Cu;
inline constexpr unsigned bss_009B3950 = 0x009B3950u;
inline constexpr unsigned bss_009B3B84 = 0x009B3B84u;
inline constexpr unsigned bss_009B3BC0 = 0x009B3BC0u;
}  // namespace at


// 0x008DD438: 0x65c540 native state-0 unwind map and FuncInfo.
struct __attribute__((packed)) Rdata_008DD438 {
    struct Entry { int32_t next_state; NfsCodePtr action; } entries[1];
    uint32_t magic; int32_t max_state; NfsPtr unwind_map;
    uint32_t try_count; NfsPtr try_map; uint32_t ip_count; NfsPtr ip_map;
};
static_assert(sizeof(Rdata_008DD438) == 36);
static_assert(offsetof(Rdata_008DD438, magic) == 8);
static_assert(offsetof(Rdata_008DD438, unwind_map) == 16);
extern NFS_COPY_READONLY Rdata_008DD438 NFS_COPY_NAME(rdata_008DD438);

// 0x008DD384: 0x653a40 native state-0 unwind map and FuncInfo.
struct __attribute__((packed)) Rdata_008DD384 {
    struct Entry { int32_t next_state; NfsCodePtr action; } entries[1];
    uint32_t magic; int32_t max_state; NfsPtr unwind_map;
    uint32_t try_count; NfsPtr try_map; uint32_t ip_count; NfsPtr ip_map;
};
static_assert(sizeof(Rdata_008DD384) == 36);
static_assert(offsetof(Rdata_008DD384, magic) == 8);
static_assert(offsetof(Rdata_008DD384, unwind_map) == 16);
extern NFS_COPY_READONLY Rdata_008DD384 NFS_COPY_NAME(rdata_008DD384);


// 0x008DD45C: AverageWindow native state-0 unwind map and FuncInfo.
struct __attribute__((packed)) Rdata_008DD45C {
    struct Entry { int32_t next_state; NfsCodePtr action; } entries[1];
    uint32_t magic; int32_t max_state; NfsPtr unwind_map;
    uint32_t try_count; NfsPtr try_map; uint32_t ip_count; NfsPtr ip_map;
};
static_assert(sizeof(Rdata_008DD45C) == 36);
static_assert(offsetof(Rdata_008DD45C, magic) == 8);
static_assert(offsetof(Rdata_008DD45C, unwind_map) == 16);
extern NFS_COPY_READONLY Rdata_008DD45C NFS_COPY_NAME(rdata_008DD45C);

}  // namespace nfs::copy
