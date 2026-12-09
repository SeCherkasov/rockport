// The objects of the copy of the original's data owned by `race`, by
// name: one `extern` declaration per label, of the type its definition has
// in bss.cpp, data.cpp, rdata.cpp, in `nfs::copy`. Code names an object
// here instead of its address in the original: `::nfs::copy::data_008EB1A8`
// for the whole object read with its own type, `NFS_AT(data_008EB290, 0x14)`
// for its address plus an offset (core/original.h). The definitions include
// this header, so a declaration that drifts from its definition does not
// compile. Written by scratchpad/item3/gen_copy.py.
#pragma once

#include "core/original_data/copy.h"

namespace nfs::copy {
struct __attribute__((packed)) GameplayObjectInterfaceTables {
    NfsCodePtr object[2];
    NfsCodePtr marker[2];
    NfsCodePtr parameters[3];
    NfsCodePtr customRace[3];
    NfsCodePtr characterInterface[7];
    NfsCodePtr character[2];
    NfsCodePtr state[2];
    NfsCodePtr handler[2];
};
static_assert(sizeof(GameplayObjectInterfaceTables) == 0x5c);
static_assert(offsetof(GameplayObjectInterfaceTables, object) == 0x0);
static_assert(offsetof(GameplayObjectInterfaceTables, marker) == 0x8);
static_assert(offsetof(GameplayObjectInterfaceTables, parameters) == 0x10);
static_assert(offsetof(GameplayObjectInterfaceTables, customRace) == 0x1c);
static_assert(offsetof(GameplayObjectInterfaceTables, characterInterface) == 0x28);
static_assert(offsetof(GameplayObjectInterfaceTables, character) == 0x44);
static_assert(offsetof(GameplayObjectInterfaceTables, state) == 0x4c);
static_assert(offsetof(GameplayObjectInterfaceTables, handler) == 0x54);
extern NFS_COPY_READONLY GameplayObjectInterfaceTables gameplayObjectInterfaceTables __asm__("gameplayObjectInterfaceTables");

struct __attribute__((packed)) Bss_0091DFC4 {
    uint32_t field_00;
    uint8_t unk_04[8];
};
struct __attribute__((packed)) Bss_0091DFD0 {
    uint8_t unk_00;
    uint8_t unk_01[15];
};
struct __attribute__((packed)) Bss_0091DFE0 {
    uint8_t unk_00;
    uint8_t unk_01[3];
};
// The checkpoint formatter writes "Checkpoint %d" here and returns this
// shared address. A signed 32-bit %d can use 11 decimal bytes including its
// sign; the 11-byte prefix and terminator give a 23-byte formatted span.
struct __attribute__((packed)) Bss_0091E068_00 {
    char field_00[0x14];
    uint32_t field_14;
};
struct __attribute__((packed)) Bss_0091E068 {
    union {
        char text[0x17];
        Bss_0091E068_00 word_view;
    };
};
static_assert(offsetof(Bss_0091E068, text) == 0x00);
static_assert(offsetof(Bss_0091E068, word_view) == 0x00);
static_assert(offsetof(Bss_0091E068_00, field_00) == 0x00);
static_assert(offsetof(Bss_0091E068_00, field_14) == 0x14);
static_assert(sizeof(Bss_0091E068_00) == 0x18);
static_assert(sizeof(Bss_0091E068) == 0x18);
struct __attribute__((packed)) Data_008EE3AC {
    uint32_t unk_00;
    NfsCodePtr field_04[2];
};
struct __attribute__((packed)) Data_008F59D0 {
    NfsPtr field_00[5];
    uint32_t unk_14[26];
    uint32_t field_7C;
};
struct __attribute__((packed)) Data_008F5B30 {
    float field_00;
    uint32_t unk_04[7];
};
struct __attribute__((packed)) Data_008F5B50 {
    float field_00;
    uint32_t unk_04;
};
struct __attribute__((packed)) Rdata_0089536C {
    char field_00[11];
    uint8_t unk_0B[1];
};
using Rdata_00895378 = char[12];
using Rdata_00895384 = char[8];
struct __attribute__((packed)) Rdata_0089538C {
    char field_00[14];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_0089539C {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_008953A4 {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_008953B4 {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_008953BC {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008953C8 {
    char field_00[12];
    uint32_t unk_0C[6];
};
struct __attribute__((packed)) Rdata_008A3628 {
    float field_00;
    char field_04[6];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_008A3634 {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_008A3640 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008A3648 {
    char field_00[7];
    uint8_t unk_07[1];
};
using Rdata_008A3650 = char[8];
struct __attribute__((packed)) Rdata_008A36E0 {
    NfsCodePtr field_00[4];
    uint32_t unk_10[5];
};
struct __attribute__((packed)) Rdata_008A38EC {
    char field_00[14];
    uint8_t unk_0E[2];
};
using Rdata_008A38FC = char[12];
struct __attribute__((packed)) Rdata_008A3908 {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_008A3914 {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_008A3924 {
    char field_00[14];
    uint8_t unk_0E[2];
};
using Rdata_008A3934 = char[8];
using Rdata_008A397C = NfsCodePtr[5];
using Rdata_008A3A60 = NfsCodePtr[4];
using Rdata_008A3AF8 = char[8];
using Rdata_008A3B00 = char[12];
struct __attribute__((packed)) Rdata_008A3BD0 {
    char field_00[33];
    uint8_t unk_21[3];
};
struct __attribute__((packed)) Rdata_008B0D3C {
    char field_00[6];
    uint8_t field_06;
    uint8_t field_07;
};
struct __attribute__((packed)) Rdata_008B4864 {
    char field_00[7];
    uint8_t unk_07[1];
};
using Rdata_008B486C = char[8];
struct __attribute__((packed)) Rdata_008B4874 {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_008B487C {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_008B4884 {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_008B4890 {
    char field_00[6];
    uint8_t unk_06[2];
};
using Rdata_008B4898 = char[8];
struct __attribute__((packed)) Rdata_008B48A0 {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Group_008D7438 {
    uint8_t removed_00[4];  // с 0x008D7438: снято 1076 байт (removed.txt)
};
extern NFS_COPY_READONLY Rdata_0089536C rdata_0089536C __asm__("rdata_0089536C");
extern NFS_COPY_READONLY Rdata_00895378 rdata_00895378 __asm__("rdata_00895378");
extern NFS_COPY_READONLY Rdata_00895384 rdata_00895384 __asm__("rdata_00895384");
extern NFS_COPY_READONLY Rdata_0089538C rdata_0089538C __asm__("rdata_0089538C");
extern NFS_COPY_READONLY Rdata_0089539C rdata_0089539C __asm__("rdata_0089539C");
extern NFS_COPY_READONLY Rdata_008953A4 rdata_008953A4 __asm__("rdata_008953A4");
extern NFS_COPY_READONLY Rdata_008953B4 rdata_008953B4 __asm__("rdata_008953B4");
extern NFS_COPY_READONLY Rdata_008953BC rdata_008953BC __asm__("rdata_008953BC");
extern NFS_COPY_READONLY Rdata_008953C8 rdata_008953C8 __asm__("rdata_008953C8");
extern NFS_COPY_READONLY Rdata_008A3628 rdata_008A3628 __asm__("rdata_008A3628");
extern NFS_COPY_READONLY Rdata_008A3634 rdata_008A3634 __asm__("rdata_008A3634");
extern NFS_COPY_READONLY Rdata_008A3640 rdata_008A3640 __asm__("rdata_008A3640");
extern NFS_COPY_READONLY Rdata_008A3648 rdata_008A3648 __asm__("rdata_008A3648");
extern NFS_COPY_READONLY Rdata_008A3650 rdata_008A3650 __asm__("rdata_008A3650");
extern NFS_COPY_READONLY Rdata_008A36E0 rdata_008A36E0 __asm__("rdata_008A36E0");
extern NFS_COPY_READONLY Rdata_008A38EC rdata_008A38EC __asm__("rdata_008A38EC");
extern NFS_COPY_READONLY Rdata_008A38FC rdata_008A38FC __asm__("rdata_008A38FC");
extern NFS_COPY_READONLY Rdata_008A3908 rdata_008A3908 __asm__("rdata_008A3908");
extern NFS_COPY_READONLY Rdata_008A3914 rdata_008A3914 __asm__("rdata_008A3914");
extern NFS_COPY_READONLY Rdata_008A3924 rdata_008A3924 __asm__("rdata_008A3924");
extern NFS_COPY_READONLY Rdata_008A3934 rdata_008A3934 __asm__("rdata_008A3934");
extern NFS_COPY_READONLY Rdata_008A397C rdata_008A397C __asm__("rdata_008A397C");
extern NFS_COPY_READONLY Rdata_008A3A60 rdata_008A3A60 __asm__("rdata_008A3A60");
extern NFS_COPY_READONLY Rdata_008A3AF8 rdata_008A3AF8 __asm__("rdata_008A3AF8");
extern NFS_COPY_READONLY Rdata_008A3B00 rdata_008A3B00 __asm__("rdata_008A3B00");
extern NFS_COPY_READONLY Rdata_008A3BD0 rdata_008A3BD0 __asm__("rdata_008A3BD0");
extern NFS_COPY_READONLY Rdata_008B0D3C rdata_008B0D3C __asm__("rdata_008B0D3C");
extern NFS_COPY_READONLY float rdata_008B4748 __asm__("rdata_008B4748");
extern NFS_COPY_READONLY Rdata_008B4864 rdata_008B4864 __asm__("rdata_008B4864");
extern NFS_COPY_READONLY Rdata_008B486C rdata_008B486C __asm__("rdata_008B486C");
extern NFS_COPY_READONLY Rdata_008B4874 rdata_008B4874 __asm__("rdata_008B4874");
extern NFS_COPY_READONLY Rdata_008B487C rdata_008B487C __asm__("rdata_008B487C");
extern NFS_COPY_READONLY Rdata_008B4884 rdata_008B4884 __asm__("rdata_008B4884");
extern NFS_COPY_READONLY Rdata_008B4890 rdata_008B4890 __asm__("rdata_008B4890");
extern NFS_COPY_READONLY Rdata_008B4898 rdata_008B4898 __asm__("rdata_008B4898");
extern NFS_COPY_READONLY Rdata_008B48A0 rdata_008B48A0 __asm__("rdata_008B48A0");
extern Data_008EE3AC data_008EE3AC __asm__("data_008EE3AC");
extern uint32_t data_008EE3B8 __asm__("data_008EE3B8");
extern uint32_t data_008EE3BC __asm__("data_008EE3BC");
extern uint32_t data_008EE3C0 __asm__("data_008EE3C0");
extern uint32_t data_008EE3C4 __asm__("data_008EE3C4");
extern uint32_t data_008EE3C8 __asm__("data_008EE3C8");
extern uint32_t data_008EE3CC __asm__("data_008EE3CC");
extern uint32_t data_008EE3D0 __asm__("data_008EE3D0");
extern uint32_t data_008EE3D4 __asm__("data_008EE3D4");
extern uint32_t data_008EE3D8 __asm__("data_008EE3D8");
extern uint32_t data_008EE3DC __asm__("data_008EE3DC");
extern uint32_t data_008EE3E0 __asm__("data_008EE3E0");
extern uint32_t data_008EE3E4 __asm__("data_008EE3E4");
extern uint32_t data_008EE3E8 __asm__("data_008EE3E8");
extern uint32_t data_008EE3EC __asm__("data_008EE3EC");
extern uint32_t data_008EE3F0 __asm__("data_008EE3F0");
extern uint32_t data_008EE3F4 __asm__("data_008EE3F4");
extern uint32_t data_008EE3F8 __asm__("data_008EE3F8");
extern uint32_t data_008EE3FC __asm__("data_008EE3FC");
extern uint32_t data_008EE400 __asm__("data_008EE400");
extern uint32_t data_008EE404 __asm__("data_008EE404");
extern uint32_t data_008EE408 __asm__("data_008EE408");
extern uint32_t data_008EE40C __asm__("data_008EE40C");
extern uint32_t data_008EE410 __asm__("data_008EE410");
extern uint32_t data_008EE414 __asm__("data_008EE414");
extern uint32_t data_008EE418 __asm__("data_008EE418");
extern uint32_t data_008EE41C __asm__("data_008EE41C");
extern uint32_t data_008EE420 __asm__("data_008EE420");
extern uint32_t data_008EE424 __asm__("data_008EE424");
extern uint32_t data_008EE428 __asm__("data_008EE428");
extern Data_008F59D0 data_008F59D0 __asm__("data_008F59D0");
extern Data_008F5B30 data_008F5B30 __asm__("data_008F5B30");
extern Data_008F5B50 data_008F5B50 __asm__("data_008F5B50");
extern Bss_0091DFC4 bss_0091DFC4 __asm__("bss_0091DFC4");
extern Bss_0091DFD0 bss_0091DFD0 __asm__("bss_0091DFD0");
extern Bss_0091DFE0 bss_0091DFE0 __asm__("bss_0091DFE0");
extern NfsPtr bss_0091DFE8 __asm__("bss_0091DFE8");
extern NfsPtr bss_0091DFF0 __asm__("bss_0091DFF0");
extern uint32_t bss_0091E018 __asm__("bss_0091E018");
extern Bss_0091E068 bss_0091E068 __asm__("bss_0091E068");
extern float bss_0091E0B0 __asm__("bss_0091E0B0");
extern float bss_0091E0B4 __asm__("bss_0091E0B4");
extern uint32_t bss_0091E0B8 __asm__("bss_0091E0B8");
extern uint32_t bss_009B36E0 __asm__("bss_009B36E0");

// The same objects as bytes, for NFS_AT: an address of the object and
// nothing said of its type, as the address was before it had a name.
// A file names an object one way or the other, never both: two
// declarations of one symbol are two objects to GCC.
namespace raw {
extern unsigned char gameplayObjectInterfaceTables[] __asm__("gameplayObjectInterfaceTables");
extern unsigned char rdata_0089536C[] __asm__("rdata_0089536C");
extern unsigned char rdata_00895378[] __asm__("rdata_00895378");
extern unsigned char rdata_00895384[] __asm__("rdata_00895384");
extern unsigned char rdata_0089538C[] __asm__("rdata_0089538C");
extern unsigned char rdata_0089539C[] __asm__("rdata_0089539C");
extern unsigned char rdata_008953A4[] __asm__("rdata_008953A4");
extern unsigned char rdata_008953B4[] __asm__("rdata_008953B4");
extern unsigned char rdata_008953BC[] __asm__("rdata_008953BC");
extern unsigned char rdata_008953C8[] __asm__("rdata_008953C8");
extern unsigned char rdata_008A3628[] __asm__("rdata_008A3628");
extern unsigned char rdata_008A3634[] __asm__("rdata_008A3634");
extern unsigned char rdata_008A3640[] __asm__("rdata_008A3640");
extern unsigned char rdata_008A3648[] __asm__("rdata_008A3648");
extern unsigned char rdata_008A3650[] __asm__("rdata_008A3650");
extern unsigned char rdata_008A36E0[] __asm__("rdata_008A36E0");
extern unsigned char rdata_008A38EC[] __asm__("rdata_008A38EC");
extern unsigned char rdata_008A38FC[] __asm__("rdata_008A38FC");
extern unsigned char rdata_008A3908[] __asm__("rdata_008A3908");
extern unsigned char rdata_008A3914[] __asm__("rdata_008A3914");
extern unsigned char rdata_008A3924[] __asm__("rdata_008A3924");
extern unsigned char rdata_008A3934[] __asm__("rdata_008A3934");
extern unsigned char rdata_008A397C[] __asm__("rdata_008A397C");
extern unsigned char rdata_008A3A60[] __asm__("rdata_008A3A60");
extern unsigned char rdata_008A3AF8[] __asm__("rdata_008A3AF8");
extern unsigned char rdata_008A3B00[] __asm__("rdata_008A3B00");
extern unsigned char rdata_008A3BD0[] __asm__("rdata_008A3BD0");
extern unsigned char rdata_008B0D3C[] __asm__("rdata_008B0D3C");
extern unsigned char rdata_008B4748[] __asm__("rdata_008B4748");
extern unsigned char rdata_008B4864[] __asm__("rdata_008B4864");
extern unsigned char rdata_008B486C[] __asm__("rdata_008B486C");
extern unsigned char rdata_008B4874[] __asm__("rdata_008B4874");
extern unsigned char rdata_008B487C[] __asm__("rdata_008B487C");
extern unsigned char rdata_008B4884[] __asm__("rdata_008B4884");
extern unsigned char rdata_008B4890[] __asm__("rdata_008B4890");
extern unsigned char rdata_008B4898[] __asm__("rdata_008B4898");
extern unsigned char rdata_008B48A0[] __asm__("rdata_008B48A0");
extern unsigned char data_008EE3AC[] __asm__("data_008EE3AC");
extern unsigned char data_008EE3B8[] __asm__("data_008EE3B8");
extern unsigned char data_008EE3BC[] __asm__("data_008EE3BC");
extern unsigned char data_008EE3C0[] __asm__("data_008EE3C0");
extern unsigned char data_008EE3C4[] __asm__("data_008EE3C4");
extern unsigned char data_008EE3C8[] __asm__("data_008EE3C8");
extern unsigned char data_008EE3CC[] __asm__("data_008EE3CC");
extern unsigned char data_008EE3D0[] __asm__("data_008EE3D0");
extern unsigned char data_008EE3D4[] __asm__("data_008EE3D4");
extern unsigned char data_008EE3D8[] __asm__("data_008EE3D8");
extern unsigned char data_008EE3DC[] __asm__("data_008EE3DC");
extern unsigned char data_008EE3E0[] __asm__("data_008EE3E0");
extern unsigned char data_008EE3E4[] __asm__("data_008EE3E4");
extern unsigned char data_008EE3E8[] __asm__("data_008EE3E8");
extern unsigned char data_008EE3EC[] __asm__("data_008EE3EC");
extern unsigned char data_008EE3F0[] __asm__("data_008EE3F0");
extern unsigned char data_008EE3F4[] __asm__("data_008EE3F4");
extern unsigned char data_008EE3F8[] __asm__("data_008EE3F8");
extern unsigned char data_008EE3FC[] __asm__("data_008EE3FC");
extern unsigned char data_008EE400[] __asm__("data_008EE400");
extern unsigned char data_008EE404[] __asm__("data_008EE404");
extern unsigned char data_008EE408[] __asm__("data_008EE408");
extern unsigned char data_008EE40C[] __asm__("data_008EE40C");
extern unsigned char data_008EE410[] __asm__("data_008EE410");
extern unsigned char data_008EE414[] __asm__("data_008EE414");
extern unsigned char data_008EE418[] __asm__("data_008EE418");
extern unsigned char data_008EE41C[] __asm__("data_008EE41C");
extern unsigned char data_008EE420[] __asm__("data_008EE420");
extern unsigned char data_008EE424[] __asm__("data_008EE424");
extern unsigned char data_008EE428[] __asm__("data_008EE428");
extern unsigned char data_008F59D0[] __asm__("data_008F59D0");
extern unsigned char data_008F5B30[] __asm__("data_008F5B30");
extern unsigned char data_008F5B50[] __asm__("data_008F5B50");
extern unsigned char bss_0091DFC4[] __asm__("bss_0091DFC4");
extern unsigned char bss_0091DFD0[] __asm__("bss_0091DFD0");
extern unsigned char bss_0091DFE0[] __asm__("bss_0091DFE0");
extern unsigned char bss_0091DFE8[] __asm__("bss_0091DFE8");
extern unsigned char bss_0091DFF0[] __asm__("bss_0091DFF0");
extern unsigned char bss_0091E018[] __asm__("bss_0091E018");
extern unsigned char bss_0091E068[] __asm__("bss_0091E068");
extern unsigned char bss_0091E0B0[] __asm__("bss_0091E0B0");
extern unsigned char bss_0091E0B4[] __asm__("bss_0091E0B4");
extern unsigned char bss_0091E0B8[] __asm__("bss_0091E0B8");
extern unsigned char bss_009B36E0[] __asm__("bss_009B36E0");
}  // namespace raw

// The original's address of each label: the label is the address.
namespace at {
inline constexpr unsigned gameplayObjectInterfaceTables = 0x008A39A8u;
inline constexpr unsigned rdata_0089536C = 0x0089536Cu;
inline constexpr unsigned rdata_00895378 = 0x00895378u;
inline constexpr unsigned rdata_00895384 = 0x00895384u;
inline constexpr unsigned rdata_0089538C = 0x0089538Cu;
inline constexpr unsigned rdata_0089539C = 0x0089539Cu;
inline constexpr unsigned rdata_008953A4 = 0x008953A4u;
inline constexpr unsigned rdata_008953B4 = 0x008953B4u;
inline constexpr unsigned rdata_008953BC = 0x008953BCu;
inline constexpr unsigned rdata_008953C8 = 0x008953C8u;
inline constexpr unsigned rdata_008A3628 = 0x008A3628u;
inline constexpr unsigned rdata_008A3634 = 0x008A3634u;
inline constexpr unsigned rdata_008A3640 = 0x008A3640u;
inline constexpr unsigned rdata_008A3648 = 0x008A3648u;
inline constexpr unsigned rdata_008A3650 = 0x008A3650u;
inline constexpr unsigned rdata_008A36E0 = 0x008A36E0u;
inline constexpr unsigned rdata_008A38EC = 0x008A38ECu;
inline constexpr unsigned rdata_008A38FC = 0x008A38FCu;
inline constexpr unsigned rdata_008A3908 = 0x008A3908u;
inline constexpr unsigned rdata_008A3914 = 0x008A3914u;
inline constexpr unsigned rdata_008A3924 = 0x008A3924u;
inline constexpr unsigned rdata_008A3934 = 0x008A3934u;
inline constexpr unsigned rdata_008A397C = 0x008A397Cu;
inline constexpr unsigned rdata_008A3A60 = 0x008A3A60u;
inline constexpr unsigned rdata_008A3AF8 = 0x008A3AF8u;
inline constexpr unsigned rdata_008A3B00 = 0x008A3B00u;
inline constexpr unsigned rdata_008A3BD0 = 0x008A3BD0u;
inline constexpr unsigned rdata_008B0D3C = 0x008B0D3Cu;
inline constexpr unsigned rdata_008B4748 = 0x008B4748u;
inline constexpr unsigned rdata_008B4864 = 0x008B4864u;
inline constexpr unsigned rdata_008B486C = 0x008B486Cu;
inline constexpr unsigned rdata_008B4874 = 0x008B4874u;
inline constexpr unsigned rdata_008B487C = 0x008B487Cu;
inline constexpr unsigned rdata_008B4884 = 0x008B4884u;
inline constexpr unsigned rdata_008B4890 = 0x008B4890u;
inline constexpr unsigned rdata_008B4898 = 0x008B4898u;
inline constexpr unsigned rdata_008B48A0 = 0x008B48A0u;
inline constexpr unsigned data_008EE3AC = 0x008EE3ACu;
inline constexpr unsigned data_008EE3B8 = 0x008EE3B8u;
inline constexpr unsigned data_008EE3BC = 0x008EE3BCu;
inline constexpr unsigned data_008EE3C0 = 0x008EE3C0u;
inline constexpr unsigned data_008EE3C4 = 0x008EE3C4u;
inline constexpr unsigned data_008EE3C8 = 0x008EE3C8u;
inline constexpr unsigned data_008EE3CC = 0x008EE3CCu;
inline constexpr unsigned data_008EE3D0 = 0x008EE3D0u;
inline constexpr unsigned data_008EE3D4 = 0x008EE3D4u;
inline constexpr unsigned data_008EE3D8 = 0x008EE3D8u;
inline constexpr unsigned data_008EE3DC = 0x008EE3DCu;
inline constexpr unsigned data_008EE3E0 = 0x008EE3E0u;
inline constexpr unsigned data_008EE3E4 = 0x008EE3E4u;
inline constexpr unsigned data_008EE3E8 = 0x008EE3E8u;
inline constexpr unsigned data_008EE3EC = 0x008EE3ECu;
inline constexpr unsigned data_008EE3F0 = 0x008EE3F0u;
inline constexpr unsigned data_008EE3F4 = 0x008EE3F4u;
inline constexpr unsigned data_008EE3F8 = 0x008EE3F8u;
inline constexpr unsigned data_008EE3FC = 0x008EE3FCu;
inline constexpr unsigned data_008EE400 = 0x008EE400u;
inline constexpr unsigned data_008EE404 = 0x008EE404u;
inline constexpr unsigned data_008EE408 = 0x008EE408u;
inline constexpr unsigned data_008EE40C = 0x008EE40Cu;
inline constexpr unsigned data_008EE410 = 0x008EE410u;
inline constexpr unsigned data_008EE414 = 0x008EE414u;
inline constexpr unsigned data_008EE418 = 0x008EE418u;
inline constexpr unsigned data_008EE41C = 0x008EE41Cu;
inline constexpr unsigned data_008EE420 = 0x008EE420u;
inline constexpr unsigned data_008EE424 = 0x008EE424u;
inline constexpr unsigned data_008EE428 = 0x008EE428u;
inline constexpr unsigned data_008F59D0 = 0x008F59D0u;
inline constexpr unsigned data_008F5B30 = 0x008F5B30u;
inline constexpr unsigned data_008F5B50 = 0x008F5B50u;
inline constexpr unsigned bss_0091DFC4 = 0x0091DFC4u;
inline constexpr unsigned bss_0091DFD0 = 0x0091DFD0u;
inline constexpr unsigned bss_0091DFE0 = 0x0091DFE0u;
inline constexpr unsigned bss_0091DFE8 = 0x0091DFE8u;
inline constexpr unsigned bss_0091DFF0 = 0x0091DFF0u;
inline constexpr unsigned bss_0091E018 = 0x0091E018u;
inline constexpr unsigned bss_0091E068 = 0x0091E068u;
inline constexpr unsigned bss_0091E0B0 = 0x0091E0B0u;
inline constexpr unsigned bss_0091E0B4 = 0x0091E0B4u;
inline constexpr unsigned bss_0091E0B8 = 0x0091E0B8u;
inline constexpr unsigned bss_009B36E0 = 0x009B36E0u;
}  // namespace at


// 0x008D6FCC: list constructor unwind map and FuncInfo at +8.
struct __attribute__((packed)) Rdata_008D6FCC {
    int32_t next_state; NfsCodePtr action;
    uint32_t magic; int32_t max_state; NfsPtr unwind_map;
    uint32_t try_count; NfsPtr try_map; uint32_t ip_count; NfsPtr ip_map;
};
static_assert(sizeof(Rdata_008D6FCC) == 36);
static_assert(offsetof(Rdata_008D6FCC, magic) == 8);
static_assert(offsetof(Rdata_008D6FCC, unwind_map) == 16);
extern NFS_COPY_READONLY Rdata_008D6FCC NFS_COPY_NAME(rdata_008D6FCC);
}  // namespace nfs::copy
