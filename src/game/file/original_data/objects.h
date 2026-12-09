// The objects of the copy of the original's data owned by `file`, by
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
#include "platform/win32/original_data/objects.h"

namespace nfs::file { struct FileSystem; }

namespace nfs::copy {

extern ::nfs::file::FileSystem* bss_009BB13C __asm__("bss_009BB13C");
struct __attribute__((packed)) Bss_00915190 {
    uint32_t field_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Bss_00915FF0 {
    float field_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Bss_009175D0 {
    NfsPtr field_00;
    NfsPtr field_04;
};
struct __attribute__((packed)) Bss_0091C168 {
    uint32_t unk_00;
    NfsPtr field_04;
};
struct __attribute__((packed)) Bss_00925868 {
    float field_00;
    uint8_t unk_04[8];
};
struct __attribute__((packed)) Bss_0092592C {
    uint32_t unk_00;
    uint8_t unk_04[12];
};
struct __attribute__((packed)) Bss_00925994 {
    NfsPtr field_00;
    NfsPtr field_04;
};
struct __attribute__((packed)) Bss_0092599C {
    uint32_t unk_00;
    NfsPtr field_04;
};
struct __attribute__((packed)) Bss_009259B0 {
    NfsPtr field_00;
    NfsPtr field_04;
};
struct __attribute__((packed)) Bss_00925A90 {
    NfsPtr field_00;
    NfsPtr field_04;
};
struct __attribute__((packed)) Bss_00925B28 {
    NfsPtr field_00;
    NfsPtr field_04;
};
struct __attribute__((packed)) Bss_00925F80 {
    char text[128];
};
struct __attribute__((packed)) Bss_009BB138 {
    uint8_t unk_00;
    uint8_t unk_01[3];
};
struct __attribute__((packed)) Data_008EC310 {
    uint32_t unk_00;
    uint32_t unk_04;
};
struct __attribute__((packed)) Data_008F8160 {
    uint8_t unk_00;
    uint8_t unk_01[3];
};
struct __attribute__((packed)) Data_008F945C {
    uint8_t unk_00;
    uint8_t unk_01[3];
};
struct __attribute__((packed)) Data_00905D58 {
    char field_00[11];
    uint8_t unk_0B[53];
};
struct __attribute__((packed)) Data_0090772C {
    uint32_t unk_00;
    uint32_t unk_04;
};
struct __attribute__((packed)) Data_00907738 {
    NfsPtr field_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Rdata_008938A0 {
    char field_00[10];
    uint8_t unk_0A[2];
};
using Rdata_00896C64 = char[24];
struct __attribute__((packed)) Rdata_00899DF0 {
    char field_00[14];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_00899E00 {
    char field_00[15];
    uint8_t unk_0F[1];
};
using Rdata_00899E18 = char[16];
struct __attribute__((packed)) Rdata_00899E28 {
    char field_00[8];
    uint32_t unk_08[13];
};
struct __attribute__((packed)) Rdata_0089B39C {
    char field_00[18];
    uint8_t unk_12[2];
};
struct __attribute__((packed)) Rdata_0089B3B0 {
    char field_00[5];
    uint8_t unk_05[3];
    uint32_t unk_08;
};
struct __attribute__((packed)) Rdata_0089B3BC {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_0089B3C4 {
    char field_00[6];
    uint8_t unk_06[6];
};
struct __attribute__((packed)) Rdata_0089B6B0 {
    char field_00[5];
    uint8_t unk_05[3];
};
using Rdata_0089B6B8 = char[12];
struct __attribute__((packed)) Rdata_0089B6C4 {
    char field_00[16];
    uint32_t unk_10;
};
struct __attribute__((packed)) Rdata_008A0704 {
    char field_00[9];
    uint8_t unk_09[3];
};
using Rdata_008A0710 = char[8];
using Rdata_008A85D8 = char[20];
using Rdata_008A85EC = char[12];
struct __attribute__((packed)) Rdata_008A8920 {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_008A89C8 {
    char field_00[6];
    uint8_t unk_06[2];
};
using Rdata_008A8A24 = NfsCodePtr[14];
struct __attribute__((packed)) Rdata_008A8A5C {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_008A8A64 {
    char field_00[27];
    uint8_t unk_1B[1];
};
struct __attribute__((packed)) Rdata_008A8A80 {
    char field_00[13];
    uint8_t unk_0D[3];
    NfsCodePtr field_10[2];
};
struct __attribute__((packed)) Rdata_008A8C38 {
    char field_00[35];
    uint8_t unk_23[1];
};
struct __attribute__((packed)) Rdata_008A8C5C {
    char field_00[26];
    uint8_t unk_1A[2];
};
struct __attribute__((packed)) Rdata_008A8C78 {
    char field_00[14];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_008A8C88 {
    char field_00[23];
    uint8_t unk_17[1];
};
using Rdata_008A8CA0 = char[12];
struct __attribute__((packed)) Rdata_008A8CAC {
    char field_00[9];
    uint8_t unk_09[3];
};
using Rdata_008A8CB8 = char[8];
using Rdata_008A8CC0 = char[20];
struct __attribute__((packed)) Rdata_008A8CD4 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008A8DD8 {
    char field_00[25];
    uint8_t unk_19[3];
};
struct __attribute__((packed)) Rdata_008A8EE0 {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_008A8EE8 {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_008A8F90 {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_008A8F9C {
    char field_00[13];
    uint8_t unk_0D[3];
};
using Rdata_008AEBB8 = char[8];
struct __attribute__((packed)) Rdata_008AEBC0 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008AF66C {
    char field_00[21];
    uint8_t unk_15[3];
};
struct __attribute__((packed)) Rdata_008AF684 {
    char field_00[27];
    uint8_t unk_1B[1];
};
using Rdata_008C20AC = char[12];
struct __attribute__((packed)) Rdata_008C20C0 {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_008C20D0 {
    char field_00[10];
    uint8_t unk_0A[2];
};
using Rdata_008C20DC = char[12];
struct __attribute__((packed)) Rdata_008C20E8 {
    char field_00[58];
    uint8_t unk_3A[2];
};
struct __attribute__((packed)) Rdata_008C21D0 {
    char field_00[57];
    uint8_t unk_39[3];
};
struct __attribute__((packed)) Rdata_008C81AC {
    char field_00[14];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_008C81BC {
    char field_00[57];
    uint8_t unk_39[3];
};
struct __attribute__((packed)) Rdata_008C81F8 {
    char field_00[10];
    uint8_t unk_0A[2];
};
extern NFS_COPY_READONLY Rdata_008938A0 rdata_008938A0 __asm__("rdata_008938A0");
extern NFS_COPY_READONLY Rdata_00896C64 rdata_00896C64 __asm__("rdata_00896C64");
extern NFS_COPY_READONLY float rdata_00899C58 __asm__("rdata_00899C58");
extern NFS_COPY_READONLY float rdata_00899C5C __asm__("rdata_00899C5C");
extern NFS_COPY_READONLY Rdata_00899DF0 rdata_00899DF0 __asm__("rdata_00899DF0");
extern NFS_COPY_READONLY Rdata_00899E00 rdata_00899E00 __asm__("rdata_00899E00");
extern NFS_COPY_READONLY Rdata_00899E18 rdata_00899E18 __asm__("rdata_00899E18");
extern NFS_COPY_READONLY Rdata_00899E28 rdata_00899E28 __asm__("rdata_00899E28");
extern NFS_COPY_READONLY Rdata_0089B39C rdata_0089B39C __asm__("rdata_0089B39C");
extern NFS_COPY_READONLY Rdata_0089B3B0 rdata_0089B3B0 __asm__("rdata_0089B3B0");
extern NFS_COPY_READONLY Rdata_0089B3BC rdata_0089B3BC __asm__("rdata_0089B3BC");
extern NFS_COPY_READONLY Rdata_0089B3C4 rdata_0089B3C4 __asm__("rdata_0089B3C4");
extern NFS_COPY_READONLY Rdata_0089B6B0 rdata_0089B6B0 __asm__("rdata_0089B6B0");
extern NFS_COPY_READONLY Rdata_0089B6B8 rdata_0089B6B8 __asm__("rdata_0089B6B8");
extern NFS_COPY_READONLY Rdata_0089B6C4 rdata_0089B6C4 __asm__("rdata_0089B6C4");
extern NFS_COPY_READONLY Rdata_008A0704 rdata_008A0704 __asm__("rdata_008A0704");
extern NFS_COPY_READONLY Rdata_008A0710 rdata_008A0710 __asm__("rdata_008A0710");
extern NFS_COPY_READONLY Rdata_008A85D8 rdata_008A85D8 __asm__("rdata_008A85D8");
extern NFS_COPY_READONLY Rdata_008A85EC rdata_008A85EC __asm__("rdata_008A85EC");
extern NFS_COPY_READONLY Rdata_008A8920 rdata_008A8920 __asm__("rdata_008A8920");
extern NFS_COPY_READONLY Rdata_008A89C8 rdata_008A89C8 __asm__("rdata_008A89C8");
extern NFS_COPY_READONLY Rdata_008A8A24 rdata_008A8A24 __asm__("rdata_008A8A24");
extern NFS_COPY_READONLY Rdata_008A8A5C rdata_008A8A5C __asm__("rdata_008A8A5C");
extern NFS_COPY_READONLY Rdata_008A8A64 rdata_008A8A64 __asm__("rdata_008A8A64");
extern NFS_COPY_READONLY Rdata_008A8A80 rdata_008A8A80 __asm__("rdata_008A8A80");
extern NFS_COPY_READONLY Rdata_008A8C38 rdata_008A8C38 __asm__("rdata_008A8C38");
extern NFS_COPY_READONLY Rdata_008A8C5C rdata_008A8C5C __asm__("rdata_008A8C5C");
extern NFS_COPY_READONLY Rdata_008A8C78 rdata_008A8C78 __asm__("rdata_008A8C78");
extern NFS_COPY_READONLY Rdata_008A8C88 rdata_008A8C88 __asm__("rdata_008A8C88");
extern NFS_COPY_READONLY Rdata_008A8CA0 rdata_008A8CA0 __asm__("rdata_008A8CA0");
extern NFS_COPY_READONLY Rdata_008A8CAC rdata_008A8CAC __asm__("rdata_008A8CAC");
extern NFS_COPY_READONLY Rdata_008A8CB8 rdata_008A8CB8 __asm__("rdata_008A8CB8");
extern NFS_COPY_READONLY Rdata_008A8CC0 rdata_008A8CC0 __asm__("rdata_008A8CC0");
extern NFS_COPY_READONLY Rdata_008A8CD4 rdata_008A8CD4 __asm__("rdata_008A8CD4");
extern NFS_COPY_READONLY Rdata_008A8DD8 rdata_008A8DD8 __asm__("rdata_008A8DD8");
extern NFS_COPY_READONLY Rdata_008A8EE0 rdata_008A8EE0 __asm__("rdata_008A8EE0");
extern NFS_COPY_READONLY Rdata_008A8EE8 rdata_008A8EE8 __asm__("rdata_008A8EE8");
extern NFS_COPY_READONLY Rdata_008A8F90 rdata_008A8F90 __asm__("rdata_008A8F90");
extern NFS_COPY_READONLY Rdata_008A8F9C rdata_008A8F9C __asm__("rdata_008A8F9C");
extern NFS_COPY_READONLY uint32_t rdata_008A9260 __asm__("rdata_008A9260");
extern NFS_COPY_READONLY Rdata_008AEBB8 rdata_008AEBB8 __asm__("rdata_008AEBB8");
extern NFS_COPY_READONLY Rdata_008AEBC0 rdata_008AEBC0 __asm__("rdata_008AEBC0");
extern NFS_COPY_READONLY Rdata_008AF66C rdata_008AF66C __asm__("rdata_008AF66C");
extern NFS_COPY_READONLY Rdata_008AF684 rdata_008AF684 __asm__("rdata_008AF684");
extern NFS_COPY_READONLY Rdata_008C20AC rdata_008C20AC __asm__("rdata_008C20AC");
extern NFS_COPY_READONLY Rdata_008C20C0 rdata_008C20C0 __asm__("rdata_008C20C0");
extern NFS_COPY_READONLY Rdata_008C20D0 rdata_008C20D0 __asm__("rdata_008C20D0");
extern NFS_COPY_READONLY Rdata_008C20DC rdata_008C20DC __asm__("rdata_008C20DC");
extern NFS_COPY_READONLY Rdata_008C20E8 rdata_008C20E8 __asm__("rdata_008C20E8");
extern NFS_COPY_READONLY Rdata_008C21D0 rdata_008C21D0 __asm__("rdata_008C21D0");
extern NFS_COPY_READONLY Rdata_008C81AC rdata_008C81AC __asm__("rdata_008C81AC");
extern NFS_COPY_READONLY Rdata_008C81BC rdata_008C81BC __asm__("rdata_008C81BC");
extern NFS_COPY_READONLY Rdata_008C81F8 rdata_008C81F8 __asm__("rdata_008C81F8");
extern Data_008EC310 data_008EC310 __asm__("data_008EC310");
extern uint32_t defaultStreamingPriority __asm__("defaultStreamingPriority");
extern Data_008F8160 data_008F8160 __asm__("data_008F8160");
extern uint32_t data_008F8164 __asm__("data_008F8164");
extern uint32_t data_008F8168 __asm__("data_008F8168");
extern Data_008F945C data_008F945C __asm__("data_008F945C");
extern uint32_t data_009018BC __asm__("data_009018BC");
extern Data_00905D58 data_00905D58 __asm__("data_00905D58");
extern Data_0090772C data_0090772C __asm__("data_0090772C");
extern NfsPtr data_00907734 __asm__("data_00907734");
extern Data_00907738 data_00907738 __asm__("data_00907738");
extern uint32_t data_0090DB38 __asm__("data_0090DB38");
extern uint32_t bss_00913F38 __asm__("bss_00913F38");
extern uint32_t bss_00915184 __asm__("bss_00915184");
extern uint32_t bss_00915188 __asm__("bss_00915188");
extern uint32_t bss_0091518C __asm__("bss_0091518C");
extern Bss_00915190 bss_00915190 __asm__("bss_00915190");
extern uint32_t bss_00915FAC __asm__("bss_00915FAC");
extern float bss_00915FBC __asm__("bss_00915FBC");
extern float bss_00915FC0 __asm__("bss_00915FC0");
extern float bss_00915FC4 __asm__("bss_00915FC4");
extern float bss_00915FC8 __asm__("bss_00915FC8");
extern float bss_00915FCC __asm__("bss_00915FCC");
extern uint32_t bss_00915FD0 __asm__("bss_00915FD0");
extern uint32_t bss_00915FD4 __asm__("bss_00915FD4");
extern Bss_00915FF0 bss_00915FF0 __asm__("bss_00915FF0");
extern Bss_009175D0 bss_009175D0 __asm__("bss_009175D0");
extern Bss_0091C168 bss_0091C168 __asm__("bss_0091C168");
extern float bss_00925864 __asm__("bss_00925864");
extern Bss_00925868 bss_00925868 __asm__("bss_00925868");
extern NfsPtr bss_0092589C __asm__("bss_0092589C");
extern uint32_t bss_009258E8 __asm__("bss_009258E8");
extern uint32_t bss_009258F8 __asm__("bss_009258F8");
extern NfsPtr bss_00925900 __asm__("bss_00925900");
extern uint32_t bss_00925918 __asm__("bss_00925918");
extern NfsPtr bss_0092591C __asm__("bss_0092591C");
extern NfsPtr bss_00925920 __asm__("bss_00925920");
extern uint32_t bss_00925924 __asm__("bss_00925924");
extern Bss_0092592C bss_0092592C __asm__("bss_0092592C");
extern Bss_00925994 bss_00925994 __asm__("bss_00925994");
extern Bss_0092599C bss_0092599C __asm__("bss_0092599C");
extern Bss_009259B0 bss_009259B0 __asm__("bss_009259B0");
extern Bss_00925A90 bss_00925A90 __asm__("bss_00925A90");
extern Bss_00925B28 bss_00925B28 __asm__("bss_00925B28");
extern Bss_00925F80 bss_00925F80 __asm__("bss_00925F80");
extern uint32_t bss_009BB108 __asm__("bss_009BB108");
extern Bss_009BB138 bss_009BB138 __asm__("bss_009BB138");
extern uint32_t bss_009BB140 __asm__("bss_009BB140");

// The same objects as bytes, for NFS_AT: an address of the object and
// nothing said of its type, as the address was before it had a name.
// A file names an object one way or the other, never both: two
// declarations of one symbol are two objects to GCC.
namespace raw {
extern unsigned char rdata_00899D28[] __asm__("rdata_00899D28");
extern unsigned char rdata_008C1FA4[] __asm__("rdata_008C1FA4");
extern unsigned char rdata_008C1FB4[] __asm__("rdata_008C1FB4");
extern unsigned char rdata_008A894C[] __asm__("rdata_008A894C");
extern unsigned char bss_009BB13C[] __asm__("bss_009BB13C");
extern unsigned char rdata_008938A0[] __asm__("rdata_008938A0");
extern unsigned char rdata_00896C64[] __asm__("rdata_00896C64");
extern unsigned char rdata_00899C58[] __asm__("rdata_00899C58");
extern unsigned char rdata_00899C5C[] __asm__("rdata_00899C5C");
extern unsigned char rdata_00899DF0[] __asm__("rdata_00899DF0");
extern unsigned char rdata_00899E00[] __asm__("rdata_00899E00");
extern unsigned char rdata_00899E18[] __asm__("rdata_00899E18");
extern unsigned char rdata_00899E28[] __asm__("rdata_00899E28");
extern unsigned char rdata_0089B39C[] __asm__("rdata_0089B39C");
extern unsigned char rdata_0089B3B0[] __asm__("rdata_0089B3B0");
extern unsigned char rdata_0089B3BC[] __asm__("rdata_0089B3BC");
extern unsigned char rdata_0089B3C4[] __asm__("rdata_0089B3C4");
extern unsigned char rdata_0089B6B0[] __asm__("rdata_0089B6B0");
extern unsigned char rdata_0089B6B8[] __asm__("rdata_0089B6B8");
extern unsigned char rdata_0089B6C4[] __asm__("rdata_0089B6C4");
extern unsigned char rdata_008A0704[] __asm__("rdata_008A0704");
extern unsigned char rdata_008A0710[] __asm__("rdata_008A0710");
extern unsigned char rdata_008A85D8[] __asm__("rdata_008A85D8");
extern unsigned char rdata_008A85EC[] __asm__("rdata_008A85EC");
extern unsigned char rdata_008A8920[] __asm__("rdata_008A8920");
extern unsigned char rdata_008A89C8[] __asm__("rdata_008A89C8");
extern unsigned char rdata_008A8A24[] __asm__("rdata_008A8A24");
extern unsigned char rdata_008A8A5C[] __asm__("rdata_008A8A5C");
extern unsigned char rdata_008A8A64[] __asm__("rdata_008A8A64");
extern unsigned char rdata_008A8A80[] __asm__("rdata_008A8A80");
extern unsigned char rdata_008A8C38[] __asm__("rdata_008A8C38");
extern unsigned char rdata_008A8C5C[] __asm__("rdata_008A8C5C");
extern unsigned char rdata_008A8C78[] __asm__("rdata_008A8C78");
extern unsigned char rdata_008A8C88[] __asm__("rdata_008A8C88");
extern unsigned char rdata_008A8CA0[] __asm__("rdata_008A8CA0");
extern unsigned char rdata_008A8CAC[] __asm__("rdata_008A8CAC");
extern unsigned char rdata_008A8CB8[] __asm__("rdata_008A8CB8");
extern unsigned char rdata_008A8CC0[] __asm__("rdata_008A8CC0");
extern unsigned char rdata_008A8CD4[] __asm__("rdata_008A8CD4");
extern unsigned char rdata_008A8DD8[] __asm__("rdata_008A8DD8");
extern unsigned char rdata_008A8EE0[] __asm__("rdata_008A8EE0");
extern unsigned char rdata_008A8EE8[] __asm__("rdata_008A8EE8");
extern unsigned char rdata_008A8F90[] __asm__("rdata_008A8F90");
extern unsigned char rdata_008A8F9C[] __asm__("rdata_008A8F9C");
extern unsigned char rdata_008A9260[] __asm__("rdata_008A9260");
extern unsigned char rdata_008AEBB8[] __asm__("rdata_008AEBB8");
extern unsigned char rdata_008AEBC0[] __asm__("rdata_008AEBC0");
extern unsigned char rdata_008AF66C[] __asm__("rdata_008AF66C");
extern unsigned char rdata_008AF684[] __asm__("rdata_008AF684");
extern unsigned char rdata_008C20AC[] __asm__("rdata_008C20AC");
extern unsigned char rdata_008C20C0[] __asm__("rdata_008C20C0");
extern unsigned char rdata_008C20D0[] __asm__("rdata_008C20D0");
extern unsigned char rdata_008C20DC[] __asm__("rdata_008C20DC");
extern unsigned char rdata_008C20E8[] __asm__("rdata_008C20E8");
extern unsigned char rdata_008C21D0[] __asm__("rdata_008C21D0");
extern unsigned char rdata_008C81AC[] __asm__("rdata_008C81AC");
extern unsigned char rdata_008C81BC[] __asm__("rdata_008C81BC");
extern unsigned char rdata_008C81F8[] __asm__("rdata_008C81F8");
extern unsigned char data_008EC310[] __asm__("data_008EC310");
extern unsigned char defaultStreamingPriority[] __asm__("defaultStreamingPriority");
extern unsigned char data_008F8160[] __asm__("data_008F8160");
extern unsigned char data_008F8164[] __asm__("data_008F8164");
extern unsigned char data_008F8168[] __asm__("data_008F8168");
extern unsigned char data_008F945C[] __asm__("data_008F945C");
extern unsigned char data_009018BC[] __asm__("data_009018BC");
extern unsigned char data_00905D58[] __asm__("data_00905D58");
extern unsigned char data_0090772C[] __asm__("data_0090772C");
extern unsigned char data_00907734[] __asm__("data_00907734");
extern unsigned char data_00907738[] __asm__("data_00907738");
extern unsigned char data_0090DB38[] __asm__("data_0090DB38");
extern unsigned char bss_00913F38[] __asm__("bss_00913F38");
extern unsigned char bss_00915184[] __asm__("bss_00915184");
extern unsigned char bss_00915188[] __asm__("bss_00915188");
extern unsigned char bss_0091518C[] __asm__("bss_0091518C");
extern unsigned char bss_00915190[] __asm__("bss_00915190");
extern unsigned char bss_00915FAC[] __asm__("bss_00915FAC");
extern unsigned char bss_00915FBC[] __asm__("bss_00915FBC");
extern unsigned char bss_00915FC0[] __asm__("bss_00915FC0");
extern unsigned char bss_00915FC4[] __asm__("bss_00915FC4");
extern unsigned char bss_00915FC8[] __asm__("bss_00915FC8");
extern unsigned char bss_00915FCC[] __asm__("bss_00915FCC");
extern unsigned char bss_00915FD0[] __asm__("bss_00915FD0");
extern unsigned char bss_00915FD4[] __asm__("bss_00915FD4");
extern unsigned char bss_00915FF0[] __asm__("bss_00915FF0");
extern unsigned char bss_009175D0[] __asm__("bss_009175D0");
extern unsigned char bss_0091C168[] __asm__("bss_0091C168");
extern unsigned char bss_00925864[] __asm__("bss_00925864");
extern unsigned char bss_00925868[] __asm__("bss_00925868");
extern unsigned char bss_0092589C[] __asm__("bss_0092589C");
extern unsigned char bss_009258E8[] __asm__("bss_009258E8");
extern unsigned char bss_009258F8[] __asm__("bss_009258F8");
extern unsigned char bss_00925900[] __asm__("bss_00925900");
extern unsigned char bss_00925918[] __asm__("bss_00925918");
extern unsigned char bss_0092591C[] __asm__("bss_0092591C");
extern unsigned char bss_00925920[] __asm__("bss_00925920");
extern unsigned char bss_00925924[] __asm__("bss_00925924");
extern unsigned char bss_0092592C[] __asm__("bss_0092592C");
extern unsigned char bss_00925994[] __asm__("bss_00925994");
extern unsigned char bss_0092599C[] __asm__("bss_0092599C");
extern unsigned char bss_009259B0[] __asm__("bss_009259B0");
extern unsigned char bss_00925A90[] __asm__("bss_00925A90");
extern unsigned char bss_00925B28[] __asm__("bss_00925B28");
extern unsigned char bss_00925F80[] __asm__("bss_00925F80");
extern unsigned char bss_009BB108[] __asm__("bss_009BB108");
extern unsigned char bss_009BB138[] __asm__("bss_009BB138");
extern unsigned char bss_009BB140[] __asm__("bss_009BB140");
}  // namespace raw

// The original's address of each label: the label is the address.
namespace at {
inline constexpr unsigned rdata_00899D28 = 0x00899D28u;
inline constexpr unsigned rdata_008C1FA4 = 0x008C1FA4u;
inline constexpr unsigned rdata_008C1FB4 = 0x008C1FB4u;
inline constexpr unsigned rdata_008A894C = 0x008A894Cu;
inline constexpr unsigned bss_009BB13C = 0x009BB13Cu;
inline constexpr unsigned rdata_008938A0 = 0x008938A0u;
inline constexpr unsigned rdata_00896C64 = 0x00896C64u;
inline constexpr unsigned rdata_00899C58 = 0x00899C58u;
inline constexpr unsigned rdata_00899C5C = 0x00899C5Cu;
inline constexpr unsigned rdata_00899DF0 = 0x00899DF0u;
inline constexpr unsigned rdata_00899E00 = 0x00899E00u;
inline constexpr unsigned rdata_00899E18 = 0x00899E18u;
inline constexpr unsigned rdata_00899E28 = 0x00899E28u;
inline constexpr unsigned rdata_0089B39C = 0x0089B39Cu;
inline constexpr unsigned rdata_0089B3B0 = 0x0089B3B0u;
inline constexpr unsigned rdata_0089B3BC = 0x0089B3BCu;
inline constexpr unsigned rdata_0089B3C4 = 0x0089B3C4u;
inline constexpr unsigned rdata_0089B6B0 = 0x0089B6B0u;
inline constexpr unsigned rdata_0089B6B8 = 0x0089B6B8u;
inline constexpr unsigned rdata_0089B6C4 = 0x0089B6C4u;
inline constexpr unsigned rdata_008A0704 = 0x008A0704u;
inline constexpr unsigned rdata_008A0710 = 0x008A0710u;
inline constexpr unsigned rdata_008A85D8 = 0x008A85D8u;
inline constexpr unsigned rdata_008A85EC = 0x008A85ECu;
inline constexpr unsigned rdata_008A8920 = 0x008A8920u;
inline constexpr unsigned rdata_008A89C8 = 0x008A89C8u;
inline constexpr unsigned rdata_008A8A24 = 0x008A8A24u;
inline constexpr unsigned rdata_008A8A5C = 0x008A8A5Cu;
inline constexpr unsigned rdata_008A8A64 = 0x008A8A64u;
inline constexpr unsigned rdata_008A8A80 = 0x008A8A80u;
inline constexpr unsigned rdata_008A8C38 = 0x008A8C38u;
inline constexpr unsigned rdata_008A8C5C = 0x008A8C5Cu;
inline constexpr unsigned rdata_008A8C78 = 0x008A8C78u;
inline constexpr unsigned rdata_008A8C88 = 0x008A8C88u;
inline constexpr unsigned rdata_008A8CA0 = 0x008A8CA0u;
inline constexpr unsigned rdata_008A8CAC = 0x008A8CACu;
inline constexpr unsigned rdata_008A8CB8 = 0x008A8CB8u;
inline constexpr unsigned rdata_008A8CC0 = 0x008A8CC0u;
inline constexpr unsigned rdata_008A8CD4 = 0x008A8CD4u;
inline constexpr unsigned rdata_008A8DD8 = 0x008A8DD8u;
inline constexpr unsigned rdata_008A8EE0 = 0x008A8EE0u;
inline constexpr unsigned rdata_008A8EE8 = 0x008A8EE8u;
inline constexpr unsigned rdata_008A8F90 = 0x008A8F90u;
inline constexpr unsigned rdata_008A8F9C = 0x008A8F9Cu;
inline constexpr unsigned rdata_008A9260 = 0x008A9260u;
inline constexpr unsigned rdata_008AEBB8 = 0x008AEBB8u;
inline constexpr unsigned rdata_008AEBC0 = 0x008AEBC0u;
inline constexpr unsigned rdata_008AF66C = 0x008AF66Cu;
inline constexpr unsigned rdata_008AF684 = 0x008AF684u;
inline constexpr unsigned rdata_008C20AC = 0x008C20ACu;
inline constexpr unsigned rdata_008C20C0 = 0x008C20C0u;
inline constexpr unsigned rdata_008C20D0 = 0x008C20D0u;
inline constexpr unsigned rdata_008C20DC = 0x008C20DCu;
inline constexpr unsigned rdata_008C20E8 = 0x008C20E8u;
inline constexpr unsigned rdata_008C21D0 = 0x008C21D0u;
inline constexpr unsigned rdata_008C81AC = 0x008C81ACu;
inline constexpr unsigned rdata_008C81BC = 0x008C81BCu;
inline constexpr unsigned rdata_008C81F8 = 0x008C81F8u;
inline constexpr unsigned data_008EC310 = 0x008EC310u;
inline constexpr unsigned defaultStreamingPriority = 0x008F815Cu;
inline constexpr unsigned data_008F8160 = 0x008F8160u;
inline constexpr unsigned data_008F8164 = 0x008F8164u;
inline constexpr unsigned data_008F8168 = 0x008F8168u;
inline constexpr unsigned data_008F945C = 0x008F945Cu;
inline constexpr unsigned data_009018BC = 0x009018BCu;
inline constexpr unsigned data_00905D58 = 0x00905D58u;
inline constexpr unsigned data_0090772C = 0x0090772Cu;
inline constexpr unsigned data_00907734 = 0x00907734u;
inline constexpr unsigned data_00907738 = 0x00907738u;
inline constexpr unsigned data_0090DB38 = 0x0090DB38u;
inline constexpr unsigned bss_00913F38 = 0x00913F38u;
inline constexpr unsigned bss_00915184 = 0x00915184u;
inline constexpr unsigned bss_00915188 = 0x00915188u;
inline constexpr unsigned bss_0091518C = 0x0091518Cu;
inline constexpr unsigned bss_00915190 = 0x00915190u;
inline constexpr unsigned bss_00915FAC = 0x00915FACu;
inline constexpr unsigned bss_00915FBC = 0x00915FBCu;
inline constexpr unsigned bss_00915FC0 = 0x00915FC0u;
inline constexpr unsigned bss_00915FC4 = 0x00915FC4u;
inline constexpr unsigned bss_00915FC8 = 0x00915FC8u;
inline constexpr unsigned bss_00915FCC = 0x00915FCCu;
inline constexpr unsigned bss_00915FD0 = 0x00915FD0u;
inline constexpr unsigned bss_00915FD4 = 0x00915FD4u;
inline constexpr unsigned bss_00915FF0 = 0x00915FF0u;
inline constexpr unsigned bss_009175D0 = 0x009175D0u;
inline constexpr unsigned bss_0091C168 = 0x0091C168u;
inline constexpr unsigned bss_00925864 = 0x00925864u;
inline constexpr unsigned bss_00925868 = 0x00925868u;
inline constexpr unsigned bss_0092589C = 0x0092589Cu;
inline constexpr unsigned bss_009258E8 = 0x009258E8u;
inline constexpr unsigned bss_009258F8 = 0x009258F8u;
inline constexpr unsigned bss_00925900 = 0x00925900u;
inline constexpr unsigned bss_00925918 = 0x00925918u;
inline constexpr unsigned bss_0092591C = 0x0092591Cu;
inline constexpr unsigned bss_00925920 = 0x00925920u;
inline constexpr unsigned bss_00925924 = 0x00925924u;
inline constexpr unsigned bss_0092592C = 0x0092592Cu;
inline constexpr unsigned bss_00925994 = 0x00925994u;
inline constexpr unsigned bss_0092599C = 0x0092599Cu;
inline constexpr unsigned bss_009259B0 = 0x009259B0u;
inline constexpr unsigned bss_00925A90 = 0x00925A90u;
inline constexpr unsigned bss_00925B28 = 0x00925B28u;
inline constexpr unsigned bss_00925F80 = 0x00925F80u;
inline constexpr unsigned bss_009BB108 = 0x009BB108u;
inline constexpr unsigned bss_009BB138 = 0x009BB138u;
inline constexpr unsigned bss_009BB140 = 0x009BB140u;
}  // namespace at

}  // namespace nfs::copy

namespace nfs::file {

inline constexpr auto kCurrentFileSystem = NFS_COPY_LOCATION(bss_009BB13C);
inline constexpr auto kFileSystemInitialized = NFS_COPY_LOCATION(bss_009BB138);
inline constexpr auto kFileSystemAllocation = NFS_COPY_LOCATION(bss_009BB140);

}  // namespace nfs::file
