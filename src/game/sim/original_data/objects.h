// The objects of the copy of the original's data owned by `sim`, by
// name: one `extern` declaration per label, of the type its definition has
// in bss.cpp, data.cpp, rdata.cpp, in `nfs::copy`. Code names an object
// here instead of its address in the original: `::nfs::copy::data_008EB1A8`
// for the whole object read with its own type, `NFS_AT(data_008EB290, 0x14)`
// for its address plus an offset (core/original.h). The definitions include
// this header, so a declaration that drifts from its definition does not
// compile. Written by scratchpad/item3/gen_copy.py.
#pragma once

#include "core/original_data/copy.h"
#include "core/original_data/shared/objects.h"

namespace nfs::copy {
struct __attribute__((packed)) SimPublishedInterfaceTables {
    NfsCodePtr cinematic[26];
    NfsCodePtr gameState[3];
};
static_assert(sizeof(SimPublishedInterfaceTables) == 0x74);
static_assert(offsetof(SimPublishedInterfaceTables, cinematic) == 0x0);
static_assert(offsetof(SimPublishedInterfaceTables, gameState) == 0x68);
extern NFS_COPY_READONLY SimPublishedInterfaceTables simPublishedInterfaceTables __asm__("simPublishedInterfaceTables");

extern NFS_COPY_READONLY float speedingInfractionSpeed __asm__("speedingInfractionSpeed");

// The retired SceneryModel hook's name slot, followed by four padding bytes.
struct __attribute__((packed)) SceneryModelNameSlotImage {
    NfsPtr name;
    uint8_t padding[4];
};
static_assert(sizeof(SceneryModelNameSlotImage) == 8);
static_assert(offsetof(SceneryModelNameSlotImage, name) == 0);
static_assert(offsetof(SceneryModelNameSlotImage, padding) == 4);
extern SceneryModelNameSlotImage data_008F8920 __asm__("data_008F8920");

struct __attribute__((packed)) Bss_00988DF4 {
    uint32_t unk_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Bss_00988E1E {
    uint8_t unk_00;
    uint8_t unk_01[1];
};
struct __attribute__((packed)) Group_00988E1C {
    uint8_t bss_00988E1C;
    uint8_t bss_00988E1D;
    Bss_00988E1E bss_00988E1E;
};
struct __attribute__((packed)) Bss_00988F0C {
    uint32_t field_00;
    uint32_t unk_04;
    uint32_t unk_08;
    uint32_t field_0C;
};
struct __attribute__((packed)) Rdata_008B01A4 {
    float field_00;
    uint32_t unk_04[4];
};
struct __attribute__((packed)) Rdata_008B01B8 {
    float field_00;
    uint32_t unk_04;
};
using Rdata_008B043C = NfsCodePtr[6];
struct __attribute__((packed)) Rdata_008B0608 {
    char field_00[11];
    uint8_t field_0B;
};
using Rdata_008B0614 = char[12];
struct __attribute__((packed)) Rdata_008B06C8 {
    char field_00[19];
    uint8_t unk_13;
};
struct __attribute__((packed)) Rdata_008B0798 {
    NfsCodePtr field_00[71];
    uint8_t unk_11C[4];
};
struct __attribute__((packed)) Rdata_008B0B10 {
    NfsCodePtr field_00[91];
    uint8_t unk_16C[4];
};
using Rdata_008B0C80 = NfsCodePtr[47];
struct __attribute__((packed)) Group_008E1DD8 {
    uint8_t removed_00[4];  // с 0x008E1DD8: снято 36 байт (removed.txt)
};
extern NFS_COPY_READONLY float rdata_008A3810 __asm__("rdata_008A3810");
extern NFS_COPY_READONLY float rdata_008A3814 __asm__("rdata_008A3814");
extern NFS_COPY_READONLY Rdata_008B01A4 rdata_008B01A4 __asm__("rdata_008B01A4");
extern NFS_COPY_READONLY Rdata_008B01B8 rdata_008B01B8 __asm__("rdata_008B01B8");
extern NFS_COPY_READONLY float rdata_008B01C0 __asm__("rdata_008B01C0");
extern NFS_COPY_READONLY Rdata_008B043C rdata_008B043C __asm__("rdata_008B043C");
extern NFS_COPY_READONLY Rdata_008B0608 rdata_008B0608 __asm__("rdata_008B0608");
extern NFS_COPY_READONLY Rdata_008B0614 rdata_008B0614 __asm__("rdata_008B0614");
extern NFS_COPY_READONLY Rdata_008B06C8 rdata_008B06C8 __asm__("rdata_008B06C8");
extern NFS_COPY_READONLY Rdata_008B0798 rdata_008B0798 __asm__("rdata_008B0798");
extern NFS_COPY_READONLY Rdata_008B0B10 rdata_008B0B10 __asm__("rdata_008B0B10");
extern NFS_COPY_READONLY Rdata_008B0C80 rdata_008B0C80 __asm__("rdata_008B0C80");
extern uint32_t data_008F86E0 __asm__("data_008F86E0");
extern uint32_t data_00901AE0 __asm__("data_00901AE0");
extern float data_00901AE4 __asm__("data_00901AE4");
extern float data_00901AE8 __asm__("data_00901AE8");
extern uint32_t bss_00926078 __asm__("bss_00926078");
extern uint32_t bss_009885D4 __asm__("bss_009885D4");
extern uint32_t bss_009885DC __asm__("bss_009885DC");
extern float bss_009885E4 __asm__("bss_009885E4");
extern uint32_t bss_00988DE8 __asm__("bss_00988DE8");
extern float bss_00988DEC __asm__("bss_00988DEC");
extern uint32_t bss_00988DF0 __asm__("bss_00988DF0");
extern Bss_00988DF4 bss_00988DF4 __asm__("bss_00988DF4");
extern uint8_t bss_00988E1C __asm__("bss_00988E1C");
extern uint8_t bss_00988E1D __asm__("bss_00988E1D");
extern Bss_00988E1E bss_00988E1E __asm__("bss_00988E1E");
extern uint32_t bss_00988EB8 __asm__("bss_00988EB8");
extern NfsPtr bss_00988EBC __asm__("bss_00988EBC");
extern NfsPtr bss_00988EC0 __asm__("bss_00988EC0");
extern uint32_t bss_00988EC8 __asm__("bss_00988EC8");
extern Bss_00988F0C bss_00988F0C __asm__("bss_00988F0C");
extern uint32_t bss_00988F1C __asm__("bss_00988F1C");

// The same objects as bytes, for NFS_AT: an address of the object and
// nothing said of its type, as the address was before it had a name.
// A file names an object one way or the other, never both: two
// declarations of one symbol are two objects to GCC.
namespace raw {
extern unsigned char simPublishedInterfaceTables[] __asm__("simPublishedInterfaceTables");
extern unsigned char speedingInfractionSpeed[] __asm__("speedingInfractionSpeed");
extern unsigned char data_008F8920[] __asm__("data_008F8920");
extern unsigned char rdata_008A3810[] __asm__("rdata_008A3810");
extern unsigned char rdata_008A3814[] __asm__("rdata_008A3814");
extern unsigned char rdata_008B01A4[] __asm__("rdata_008B01A4");
extern unsigned char rdata_008B01B8[] __asm__("rdata_008B01B8");
extern unsigned char rdata_008B01C0[] __asm__("rdata_008B01C0");
extern unsigned char rdata_008B043C[] __asm__("rdata_008B043C");
extern unsigned char rdata_008B0608[] __asm__("rdata_008B0608");
extern unsigned char rdata_008B0614[] __asm__("rdata_008B0614");
extern unsigned char rdata_008B06C8[] __asm__("rdata_008B06C8");
extern unsigned char rdata_008B0798[] __asm__("rdata_008B0798");
extern unsigned char rdata_008B0B10[] __asm__("rdata_008B0B10");
extern unsigned char rdata_008B0C80[] __asm__("rdata_008B0C80");
extern unsigned char data_008F86E0[] __asm__("data_008F86E0");
extern unsigned char data_00901AE0[] __asm__("data_00901AE0");
extern unsigned char data_00901AE4[] __asm__("data_00901AE4");
extern unsigned char data_00901AE8[] __asm__("data_00901AE8");
extern unsigned char bss_00926078[] __asm__("bss_00926078");
extern unsigned char bss_009885D4[] __asm__("bss_009885D4");
extern unsigned char bss_009885DC[] __asm__("bss_009885DC");
extern unsigned char bss_009885E4[] __asm__("bss_009885E4");
extern unsigned char bss_00988DE8[] __asm__("bss_00988DE8");
extern unsigned char bss_00988DEC[] __asm__("bss_00988DEC");
extern unsigned char bss_00988DF0[] __asm__("bss_00988DF0");
extern unsigned char bss_00988DF4[] __asm__("bss_00988DF4");
extern unsigned char bss_00988E1C[] __asm__("bss_00988E1C");
extern unsigned char bss_00988E1D[] __asm__("bss_00988E1D");
extern unsigned char bss_00988E1E[] __asm__("bss_00988E1E");
extern unsigned char bss_00988EB8[] __asm__("bss_00988EB8");
extern unsigned char bss_00988EBC[] __asm__("bss_00988EBC");
extern unsigned char bss_00988EC0[] __asm__("bss_00988EC0");
extern unsigned char bss_00988EC8[] __asm__("bss_00988EC8");
extern unsigned char bss_00988F0C[] __asm__("bss_00988F0C");
extern unsigned char bss_00988F1C[] __asm__("bss_00988F1C");
}  // namespace raw

// The original's address of each label: the label is the address.
namespace at {
inline constexpr unsigned simPublishedInterfaceTables = 0x008B0518u;
inline constexpr unsigned speedingInfractionSpeed = 0x008A380Cu;
inline constexpr unsigned data_008F8920 = 0x008F8920u;
inline constexpr unsigned rdata_008A3810 = 0x008A3810u;
inline constexpr unsigned rdata_008A3814 = 0x008A3814u;
inline constexpr unsigned rdata_008B01A4 = 0x008B01A4u;
inline constexpr unsigned rdata_008B01B8 = 0x008B01B8u;
inline constexpr unsigned rdata_008B01C0 = 0x008B01C0u;
inline constexpr unsigned rdata_008B043C = 0x008B043Cu;
inline constexpr unsigned rdata_008B0608 = 0x008B0608u;
inline constexpr unsigned rdata_008B0614 = 0x008B0614u;
inline constexpr unsigned rdata_008B06C8 = 0x008B06C8u;
inline constexpr unsigned rdata_008B0798 = 0x008B0798u;
inline constexpr unsigned rdata_008B0B10 = 0x008B0B10u;
inline constexpr unsigned rdata_008B0C80 = 0x008B0C80u;
inline constexpr unsigned data_008F86E0 = 0x008F86E0u;
inline constexpr unsigned data_00901AE0 = 0x00901AE0u;
inline constexpr unsigned data_00901AE4 = 0x00901AE4u;
inline constexpr unsigned data_00901AE8 = 0x00901AE8u;
inline constexpr unsigned bss_00926078 = 0x00926078u;
inline constexpr unsigned bss_009885D4 = 0x009885D4u;
inline constexpr unsigned bss_009885DC = 0x009885DCu;
inline constexpr unsigned bss_009885E4 = 0x009885E4u;
inline constexpr unsigned bss_00988DE8 = 0x00988DE8u;
inline constexpr unsigned bss_00988DEC = 0x00988DECu;
inline constexpr unsigned bss_00988DF0 = 0x00988DF0u;
inline constexpr unsigned bss_00988DF4 = 0x00988DF4u;
inline constexpr unsigned bss_00988E1C = 0x00988E1Cu;
inline constexpr unsigned bss_00988E1D = 0x00988E1Du;
inline constexpr unsigned bss_00988E1E = 0x00988E1Eu;
inline constexpr unsigned bss_00988EB8 = 0x00988EB8u;
inline constexpr unsigned bss_00988EBC = 0x00988EBCu;
inline constexpr unsigned bss_00988EC0 = 0x00988EC0u;
inline constexpr unsigned bss_00988EC8 = 0x00988EC8u;
inline constexpr unsigned bss_00988F0C = 0x00988F0Cu;
inline constexpr unsigned bss_00988F1C = 0x00988F1Cu;
}  // namespace at


// 0x008E1E78: Sim::Object two-state unwind map and FuncInfo at +16.

// 0x008E1EA4: Sim::Object two-state unwind map and FuncInfo at +16.
}  // namespace nfs::copy
