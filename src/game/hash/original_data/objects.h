// The objects of the copy of the original's data owned by `hash`, by
// name: one `extern` declaration per label, of the type its definition has
// in bss.cpp, rdata.cpp, in `nfs::copy`. Code names an object
// here instead of its address in the original: `::nfs::copy::data_008EB1A8`
// for the whole object read with its own type, `NFS_AT(data_008EB290, 0x14)`
// for its address plus an offset (core/original.h). The definitions include
// this header, so a declaration that drifts from its definition does not
// compile. Written by scratchpad/item3/gen_copy.py.
#pragma once

#include "core/original_data/copy.h"

namespace nfs::copy {
using Rdata_00897994 = char[12];
using Rdata_008979A0 = char[12];
struct __attribute__((packed)) Rdata_008979AC {
    char field_00[11];
    uint8_t field_0B;
};
struct __attribute__((packed)) Rdata_008979B8 {
    char field_00[11];
    uint8_t field_0B;
};
struct __attribute__((packed)) Rdata_008979C4 {
    char field_00[11];
    uint8_t field_0B;
};
struct __attribute__((packed)) Rdata_008979D0 {
    char field_00[9];
    uint8_t field_09;
    uint8_t field_0A;
    uint8_t field_0B;
};
struct __attribute__((packed)) Rdata_008979DC {
    char field_00[11];
    uint8_t field_0B;
};
struct __attribute__((packed)) Rdata_008979E8 {
    char field_00[13];
    uint8_t field_0D;
    uint8_t field_0E;
    uint8_t field_0F;
};
struct __attribute__((packed)) Rdata_008979F8 {
    char field_00[10];
    uint8_t field_0A;
    uint8_t field_0B;
};
struct __attribute__((packed)) Rdata_00897A0C {
    char field_00[11];
    uint8_t field_0B;
};
struct __attribute__((packed)) Rdata_00897A18 {
    char field_00[14];
    uint8_t field_0E;
    uint8_t field_0F;
};
struct __attribute__((packed)) Rdata_00897A28 {
    char field_00[6];
    uint8_t field_06;
    uint8_t field_07;
};
struct __attribute__((packed)) Rdata_008AAA90 {
    char field_00[9];
    uint8_t field_09;
    uint8_t field_0A;
    uint8_t field_0B;
};
struct __attribute__((packed)) Rdata_008AAA9C {
    char field_00[5];
    uint8_t field_05;
    uint8_t field_06;
    uint8_t field_07;
};
struct __attribute__((packed)) Rdata_008AAAA4 {
    char field_00[5];
    uint8_t field_05;
    uint8_t field_06;
    uint8_t field_07;
};
struct __attribute__((packed)) Rdata_008AAABC {
    char field_00[21];
    uint8_t field_15;
    uint8_t field_16;
    uint8_t field_17;
};
using Rdata_008AAAD4 = char[28];
using Rdata_008AAAF0 = char[24];
struct __attribute__((packed)) Rdata_008AAB08 {
    char field_00[29];
    uint8_t field_1D;
    uint8_t field_1E;
    uint8_t field_1F;
};
struct __attribute__((packed)) Rdata_008AAB28 {
    char field_00[25];
    uint8_t field_19;
    uint8_t field_1A;
    uint8_t field_1B;
};
struct __attribute__((packed)) Rdata_008AAB44 {
    char field_00[25];
    uint8_t field_19;
    uint8_t field_1A;
    uint8_t field_1B;
};
struct __attribute__((packed)) Rdata_008AAB60 {
    char field_00[23];
    uint8_t field_17;
};
using Rdata_008AAB78 = char[24];
struct __attribute__((packed)) Rdata_008AAB90 {
    char field_00[26];
    uint8_t field_1A;
    uint8_t field_1B;
};
using Rdata_008AABAC = char[24];
extern NFS_COPY_READONLY Rdata_00897994 rdata_00897994 __asm__("rdata_00897994");
extern NFS_COPY_READONLY Rdata_008979A0 rdata_008979A0 __asm__("rdata_008979A0");
extern NFS_COPY_READONLY Rdata_008979AC rdata_008979AC __asm__("rdata_008979AC");
extern NFS_COPY_READONLY Rdata_008979B8 rdata_008979B8 __asm__("rdata_008979B8");
extern NFS_COPY_READONLY Rdata_008979C4 rdata_008979C4 __asm__("rdata_008979C4");
extern NFS_COPY_READONLY Rdata_008979D0 rdata_008979D0 __asm__("rdata_008979D0");
extern NFS_COPY_READONLY Rdata_008979DC rdata_008979DC __asm__("rdata_008979DC");
extern NFS_COPY_READONLY Rdata_008979E8 rdata_008979E8 __asm__("rdata_008979E8");
extern NFS_COPY_READONLY Rdata_008979F8 rdata_008979F8 __asm__("rdata_008979F8");
extern NFS_COPY_READONLY Rdata_00897A0C rdata_00897A0C __asm__("rdata_00897A0C");
extern NFS_COPY_READONLY Rdata_00897A18 rdata_00897A18 __asm__("rdata_00897A18");
extern NFS_COPY_READONLY Rdata_00897A28 rdata_00897A28 __asm__("rdata_00897A28");
extern NFS_COPY_READONLY Rdata_008AAA90 rdata_008AAA90 __asm__("rdata_008AAA90");
extern NFS_COPY_READONLY Rdata_008AAA9C rdata_008AAA9C __asm__("rdata_008AAA9C");
extern NFS_COPY_READONLY Rdata_008AAAA4 rdata_008AAAA4 __asm__("rdata_008AAAA4");
extern NFS_COPY_READONLY Rdata_008AAABC rdata_008AAABC __asm__("rdata_008AAABC");
extern NFS_COPY_READONLY Rdata_008AAAD4 rdata_008AAAD4 __asm__("rdata_008AAAD4");
extern NFS_COPY_READONLY Rdata_008AAAF0 rdata_008AAAF0 __asm__("rdata_008AAAF0");
extern NFS_COPY_READONLY Rdata_008AAB08 rdata_008AAB08 __asm__("rdata_008AAB08");
extern NFS_COPY_READONLY Rdata_008AAB28 rdata_008AAB28 __asm__("rdata_008AAB28");
extern NFS_COPY_READONLY Rdata_008AAB44 rdata_008AAB44 __asm__("rdata_008AAB44");
extern NFS_COPY_READONLY Rdata_008AAB60 rdata_008AAB60 __asm__("rdata_008AAB60");
extern NFS_COPY_READONLY Rdata_008AAB78 rdata_008AAB78 __asm__("rdata_008AAB78");
extern NFS_COPY_READONLY Rdata_008AAB90 rdata_008AAB90 __asm__("rdata_008AAB90");
extern NFS_COPY_READONLY Rdata_008AABAC rdata_008AABAC __asm__("rdata_008AABAC");
extern uint32_t bss_009121F0 __asm__("bss_009121F0");
extern uint32_t bss_009121F4 __asm__("bss_009121F4");
extern uint32_t bss_009121F8 __asm__("bss_009121F8");
extern uint32_t bss_009121FC __asm__("bss_009121FC");
extern uint32_t bss_00912200 __asm__("bss_00912200");
extern uint32_t bss_00912204 __asm__("bss_00912204");
extern uint32_t bss_00912208 __asm__("bss_00912208");
extern uint32_t bss_0091220C __asm__("bss_0091220C");
extern uint32_t bss_00912210 __asm__("bss_00912210");
extern uint32_t bss_00912214 __asm__("bss_00912214");
extern uint32_t bss_00912218 __asm__("bss_00912218");
extern uint32_t bss_0091221C __asm__("bss_0091221C");
extern uint32_t bss_00912220 __asm__("bss_00912220");
extern uint32_t bss_00912224 __asm__("bss_00912224");
extern uint32_t bss_00912228 __asm__("bss_00912228");
extern uint32_t bss_0091222C __asm__("bss_0091222C");
extern uint32_t bss_00912230 __asm__("bss_00912230");
extern uint32_t bss_00912234 __asm__("bss_00912234");
extern uint32_t bss_00912238 __asm__("bss_00912238");
extern uint32_t bss_0091223C __asm__("bss_0091223C");
extern uint32_t bss_00912240 __asm__("bss_00912240");
extern uint32_t bss_00912244 __asm__("bss_00912244");
extern uint32_t bss_00912248 __asm__("bss_00912248");
extern uint32_t bss_0091224C __asm__("bss_0091224C");
extern uint32_t bss_00912250 __asm__("bss_00912250");
extern uint32_t bss_00912254 __asm__("bss_00912254");
extern uint32_t bss_00912258 __asm__("bss_00912258");
extern uint32_t bss_0091225C __asm__("bss_0091225C");
extern uint32_t bss_00912260 __asm__("bss_00912260");
extern uint32_t bss_00912264 __asm__("bss_00912264");
extern uint32_t bss_00912268 __asm__("bss_00912268");
extern uint32_t bss_0091226C __asm__("bss_0091226C");
extern uint32_t bss_00912388 __asm__("bss_00912388");
extern uint32_t bss_0091238C __asm__("bss_0091238C");
extern uint32_t bss_00912390 __asm__("bss_00912390");
extern uint32_t bss_00912394 __asm__("bss_00912394");
extern uint32_t bss_009123A0 __asm__("bss_009123A0");
extern uint32_t bss_009123A4 __asm__("bss_009123A4");
extern uint32_t bss_009123A8 __asm__("bss_009123A8");
extern uint32_t bss_009123AC __asm__("bss_009123AC");
extern uint32_t bss_009123B0 __asm__("bss_009123B0");
extern uint32_t bss_009123B4 __asm__("bss_009123B4");
extern uint32_t bss_009123B8 __asm__("bss_009123B8");
extern uint32_t bss_009123BC __asm__("bss_009123BC");
extern uint32_t bss_00912818 __asm__("bss_00912818");
extern uint32_t bss_0091281C __asm__("bss_0091281C");
extern uint32_t bss_00912820 __asm__("bss_00912820");
extern uint32_t bss_00912830 __asm__("bss_00912830");
extern uint32_t bss_00912834 __asm__("bss_00912834");
extern uint32_t bss_00912838 __asm__("bss_00912838");
extern uint32_t bss_0091283C __asm__("bss_0091283C");
extern uint32_t bss_00926194 __asm__("bss_00926194");
extern uint32_t bss_009261BC __asm__("bss_009261BC");
extern uint32_t bss_0092C518 __asm__("bss_0092C518");
extern uint32_t bss_0092C51C __asm__("bss_0092C51C");
extern uint32_t bss_0092C520 __asm__("bss_0092C520");
extern uint32_t bss_0092C524 __asm__("bss_0092C524");
extern uint32_t bss_0092C540 __asm__("bss_0092C540");
extern uint32_t bss_0092C544 __asm__("bss_0092C544");
extern uint32_t bss_0092C548 __asm__("bss_0092C548");
extern uint32_t bss_0092C54C __asm__("bss_0092C54C");
extern uint32_t bss_0092C550 __asm__("bss_0092C550");
extern uint32_t bss_0092C554 __asm__("bss_0092C554");
extern uint32_t bss_0092C558 __asm__("bss_0092C558");
extern uint32_t bss_0092C55C __asm__("bss_0092C55C");
extern uint32_t bss_0092C56C __asm__("bss_0092C56C");
extern uint32_t bss_0092C58C __asm__("bss_0092C58C");
extern uint32_t bss_0092C594 __asm__("bss_0092C594");
extern uint32_t bss_0092C5A4 __asm__("bss_0092C5A4");
extern uint32_t bss_0092C5D4 __asm__("bss_0092C5D4");
extern uint32_t bss_0092C5E4 __asm__("bss_0092C5E4");
extern uint32_t bss_0092C5F4 __asm__("bss_0092C5F4");
extern uint32_t bss_0092C61C __asm__("bss_0092C61C");
extern uint32_t bss_0092C628 __asm__("bss_0092C628");
extern uint32_t bss_0092C62C __asm__("bss_0092C62C");
extern uint32_t bss_0092C630 __asm__("bss_0092C630");
extern uint32_t bss_0092C634 __asm__("bss_0092C634");
extern uint32_t bss_0092C65C __asm__("bss_0092C65C");

// The same objects as bytes, for NFS_AT: an address of the object and
// nothing said of its type, as the address was before it had a name.
// A file names an object one way or the other, never both: two
// declarations of one symbol are two objects to GCC.
namespace raw {
extern unsigned char rdata_00897994[] __asm__("rdata_00897994");
extern unsigned char rdata_008979A0[] __asm__("rdata_008979A0");
extern unsigned char rdata_008979AC[] __asm__("rdata_008979AC");
extern unsigned char rdata_008979B8[] __asm__("rdata_008979B8");
extern unsigned char rdata_008979C4[] __asm__("rdata_008979C4");
extern unsigned char rdata_008979D0[] __asm__("rdata_008979D0");
extern unsigned char rdata_008979DC[] __asm__("rdata_008979DC");
extern unsigned char rdata_008979E8[] __asm__("rdata_008979E8");
extern unsigned char rdata_008979F8[] __asm__("rdata_008979F8");
extern unsigned char rdata_00897A0C[] __asm__("rdata_00897A0C");
extern unsigned char rdata_00897A18[] __asm__("rdata_00897A18");
extern unsigned char rdata_00897A28[] __asm__("rdata_00897A28");
extern unsigned char rdata_008AAA90[] __asm__("rdata_008AAA90");
extern unsigned char rdata_008AAA9C[] __asm__("rdata_008AAA9C");
extern unsigned char rdata_008AAAA4[] __asm__("rdata_008AAAA4");
extern unsigned char rdata_008AAABC[] __asm__("rdata_008AAABC");
extern unsigned char rdata_008AAAD4[] __asm__("rdata_008AAAD4");
extern unsigned char rdata_008AAAF0[] __asm__("rdata_008AAAF0");
extern unsigned char rdata_008AAB08[] __asm__("rdata_008AAB08");
extern unsigned char rdata_008AAB28[] __asm__("rdata_008AAB28");
extern unsigned char rdata_008AAB44[] __asm__("rdata_008AAB44");
extern unsigned char rdata_008AAB60[] __asm__("rdata_008AAB60");
extern unsigned char rdata_008AAB78[] __asm__("rdata_008AAB78");
extern unsigned char rdata_008AAB90[] __asm__("rdata_008AAB90");
extern unsigned char rdata_008AABAC[] __asm__("rdata_008AABAC");
extern unsigned char bss_009121F0[] __asm__("bss_009121F0");
extern unsigned char bss_009121F4[] __asm__("bss_009121F4");
extern unsigned char bss_009121F8[] __asm__("bss_009121F8");
extern unsigned char bss_009121FC[] __asm__("bss_009121FC");
extern unsigned char bss_00912200[] __asm__("bss_00912200");
extern unsigned char bss_00912204[] __asm__("bss_00912204");
extern unsigned char bss_00912208[] __asm__("bss_00912208");
extern unsigned char bss_0091220C[] __asm__("bss_0091220C");
extern unsigned char bss_00912210[] __asm__("bss_00912210");
extern unsigned char bss_00912214[] __asm__("bss_00912214");
extern unsigned char bss_00912218[] __asm__("bss_00912218");
extern unsigned char bss_0091221C[] __asm__("bss_0091221C");
extern unsigned char bss_00912220[] __asm__("bss_00912220");
extern unsigned char bss_00912224[] __asm__("bss_00912224");
extern unsigned char bss_00912228[] __asm__("bss_00912228");
extern unsigned char bss_0091222C[] __asm__("bss_0091222C");
extern unsigned char bss_00912230[] __asm__("bss_00912230");
extern unsigned char bss_00912234[] __asm__("bss_00912234");
extern unsigned char bss_00912238[] __asm__("bss_00912238");
extern unsigned char bss_0091223C[] __asm__("bss_0091223C");
extern unsigned char bss_00912240[] __asm__("bss_00912240");
extern unsigned char bss_00912244[] __asm__("bss_00912244");
extern unsigned char bss_00912248[] __asm__("bss_00912248");
extern unsigned char bss_0091224C[] __asm__("bss_0091224C");
extern unsigned char bss_00912250[] __asm__("bss_00912250");
extern unsigned char bss_00912254[] __asm__("bss_00912254");
extern unsigned char bss_00912258[] __asm__("bss_00912258");
extern unsigned char bss_0091225C[] __asm__("bss_0091225C");
extern unsigned char bss_00912260[] __asm__("bss_00912260");
extern unsigned char bss_00912264[] __asm__("bss_00912264");
extern unsigned char bss_00912268[] __asm__("bss_00912268");
extern unsigned char bss_0091226C[] __asm__("bss_0091226C");
extern unsigned char bss_00912388[] __asm__("bss_00912388");
extern unsigned char bss_0091238C[] __asm__("bss_0091238C");
extern unsigned char bss_00912390[] __asm__("bss_00912390");
extern unsigned char bss_00912394[] __asm__("bss_00912394");
extern unsigned char bss_009123A0[] __asm__("bss_009123A0");
extern unsigned char bss_009123A4[] __asm__("bss_009123A4");
extern unsigned char bss_009123A8[] __asm__("bss_009123A8");
extern unsigned char bss_009123AC[] __asm__("bss_009123AC");
extern unsigned char bss_009123B0[] __asm__("bss_009123B0");
extern unsigned char bss_009123B4[] __asm__("bss_009123B4");
extern unsigned char bss_009123B8[] __asm__("bss_009123B8");
extern unsigned char bss_009123BC[] __asm__("bss_009123BC");
extern unsigned char bss_00912818[] __asm__("bss_00912818");
extern unsigned char bss_0091281C[] __asm__("bss_0091281C");
extern unsigned char bss_00912820[] __asm__("bss_00912820");
extern unsigned char bss_00912830[] __asm__("bss_00912830");
extern unsigned char bss_00912834[] __asm__("bss_00912834");
extern unsigned char bss_00912838[] __asm__("bss_00912838");
extern unsigned char bss_0091283C[] __asm__("bss_0091283C");
extern unsigned char bss_00926194[] __asm__("bss_00926194");
extern unsigned char bss_009261BC[] __asm__("bss_009261BC");
extern unsigned char bss_0092C518[] __asm__("bss_0092C518");
extern unsigned char bss_0092C51C[] __asm__("bss_0092C51C");
extern unsigned char bss_0092C520[] __asm__("bss_0092C520");
extern unsigned char bss_0092C524[] __asm__("bss_0092C524");
extern unsigned char bss_0092C540[] __asm__("bss_0092C540");
extern unsigned char bss_0092C544[] __asm__("bss_0092C544");
extern unsigned char bss_0092C548[] __asm__("bss_0092C548");
extern unsigned char bss_0092C54C[] __asm__("bss_0092C54C");
extern unsigned char bss_0092C550[] __asm__("bss_0092C550");
extern unsigned char bss_0092C554[] __asm__("bss_0092C554");
extern unsigned char bss_0092C558[] __asm__("bss_0092C558");
extern unsigned char bss_0092C55C[] __asm__("bss_0092C55C");
extern unsigned char bss_0092C56C[] __asm__("bss_0092C56C");
extern unsigned char bss_0092C58C[] __asm__("bss_0092C58C");
extern unsigned char bss_0092C594[] __asm__("bss_0092C594");
extern unsigned char bss_0092C5A4[] __asm__("bss_0092C5A4");
extern unsigned char bss_0092C5D4[] __asm__("bss_0092C5D4");
extern unsigned char bss_0092C5E4[] __asm__("bss_0092C5E4");
extern unsigned char bss_0092C5F4[] __asm__("bss_0092C5F4");
extern unsigned char bss_0092C61C[] __asm__("bss_0092C61C");
extern unsigned char bss_0092C628[] __asm__("bss_0092C628");
extern unsigned char bss_0092C62C[] __asm__("bss_0092C62C");
extern unsigned char bss_0092C630[] __asm__("bss_0092C630");
extern unsigned char bss_0092C634[] __asm__("bss_0092C634");
extern unsigned char bss_0092C65C[] __asm__("bss_0092C65C");
}  // namespace raw

// The original's address of each label: the label is the address.
namespace at {
inline constexpr unsigned rdata_00897994 = 0x00897994u;
inline constexpr unsigned rdata_008979A0 = 0x008979A0u;
inline constexpr unsigned rdata_008979AC = 0x008979ACu;
inline constexpr unsigned rdata_008979B8 = 0x008979B8u;
inline constexpr unsigned rdata_008979C4 = 0x008979C4u;
inline constexpr unsigned rdata_008979D0 = 0x008979D0u;
inline constexpr unsigned rdata_008979DC = 0x008979DCu;
inline constexpr unsigned rdata_008979E8 = 0x008979E8u;
inline constexpr unsigned rdata_008979F8 = 0x008979F8u;
inline constexpr unsigned rdata_00897A0C = 0x00897A0Cu;
inline constexpr unsigned rdata_00897A18 = 0x00897A18u;
inline constexpr unsigned rdata_00897A28 = 0x00897A28u;
inline constexpr unsigned rdata_008AAA90 = 0x008AAA90u;
inline constexpr unsigned rdata_008AAA9C = 0x008AAA9Cu;
inline constexpr unsigned rdata_008AAAA4 = 0x008AAAA4u;
inline constexpr unsigned rdata_008AAABC = 0x008AAABCu;
inline constexpr unsigned rdata_008AAAD4 = 0x008AAAD4u;
inline constexpr unsigned rdata_008AAAF0 = 0x008AAAF0u;
inline constexpr unsigned rdata_008AAB08 = 0x008AAB08u;
inline constexpr unsigned rdata_008AAB28 = 0x008AAB28u;
inline constexpr unsigned rdata_008AAB44 = 0x008AAB44u;
inline constexpr unsigned rdata_008AAB60 = 0x008AAB60u;
inline constexpr unsigned rdata_008AAB78 = 0x008AAB78u;
inline constexpr unsigned rdata_008AAB90 = 0x008AAB90u;
inline constexpr unsigned rdata_008AABAC = 0x008AABACu;
inline constexpr unsigned bss_009121F0 = 0x009121F0u;
inline constexpr unsigned bss_009121F4 = 0x009121F4u;
inline constexpr unsigned bss_009121F8 = 0x009121F8u;
inline constexpr unsigned bss_009121FC = 0x009121FCu;
inline constexpr unsigned bss_00912200 = 0x00912200u;
inline constexpr unsigned bss_00912204 = 0x00912204u;
inline constexpr unsigned bss_00912208 = 0x00912208u;
inline constexpr unsigned bss_0091220C = 0x0091220Cu;
inline constexpr unsigned bss_00912210 = 0x00912210u;
inline constexpr unsigned bss_00912214 = 0x00912214u;
inline constexpr unsigned bss_00912218 = 0x00912218u;
inline constexpr unsigned bss_0091221C = 0x0091221Cu;
inline constexpr unsigned bss_00912220 = 0x00912220u;
inline constexpr unsigned bss_00912224 = 0x00912224u;
inline constexpr unsigned bss_00912228 = 0x00912228u;
inline constexpr unsigned bss_0091222C = 0x0091222Cu;
inline constexpr unsigned bss_00912230 = 0x00912230u;
inline constexpr unsigned bss_00912234 = 0x00912234u;
inline constexpr unsigned bss_00912238 = 0x00912238u;
inline constexpr unsigned bss_0091223C = 0x0091223Cu;
inline constexpr unsigned bss_00912240 = 0x00912240u;
inline constexpr unsigned bss_00912244 = 0x00912244u;
inline constexpr unsigned bss_00912248 = 0x00912248u;
inline constexpr unsigned bss_0091224C = 0x0091224Cu;
inline constexpr unsigned bss_00912250 = 0x00912250u;
inline constexpr unsigned bss_00912254 = 0x00912254u;
inline constexpr unsigned bss_00912258 = 0x00912258u;
inline constexpr unsigned bss_0091225C = 0x0091225Cu;
inline constexpr unsigned bss_00912260 = 0x00912260u;
inline constexpr unsigned bss_00912264 = 0x00912264u;
inline constexpr unsigned bss_00912268 = 0x00912268u;
inline constexpr unsigned bss_0091226C = 0x0091226Cu;
inline constexpr unsigned bss_00912388 = 0x00912388u;
inline constexpr unsigned bss_0091238C = 0x0091238Cu;
inline constexpr unsigned bss_00912390 = 0x00912390u;
inline constexpr unsigned bss_00912394 = 0x00912394u;
inline constexpr unsigned bss_009123A0 = 0x009123A0u;
inline constexpr unsigned bss_009123A4 = 0x009123A4u;
inline constexpr unsigned bss_009123A8 = 0x009123A8u;
inline constexpr unsigned bss_009123AC = 0x009123ACu;
inline constexpr unsigned bss_009123B0 = 0x009123B0u;
inline constexpr unsigned bss_009123B4 = 0x009123B4u;
inline constexpr unsigned bss_009123B8 = 0x009123B8u;
inline constexpr unsigned bss_009123BC = 0x009123BCu;
inline constexpr unsigned bss_00912818 = 0x00912818u;
inline constexpr unsigned bss_0091281C = 0x0091281Cu;
inline constexpr unsigned bss_00912820 = 0x00912820u;
inline constexpr unsigned bss_00912830 = 0x00912830u;
inline constexpr unsigned bss_00912834 = 0x00912834u;
inline constexpr unsigned bss_00912838 = 0x00912838u;
inline constexpr unsigned bss_0091283C = 0x0091283Cu;
inline constexpr unsigned bss_00926194 = 0x00926194u;
inline constexpr unsigned bss_009261BC = 0x009261BCu;
inline constexpr unsigned bss_0092C518 = 0x0092C518u;
inline constexpr unsigned bss_0092C51C = 0x0092C51Cu;
inline constexpr unsigned bss_0092C520 = 0x0092C520u;
inline constexpr unsigned bss_0092C524 = 0x0092C524u;
inline constexpr unsigned bss_0092C540 = 0x0092C540u;
inline constexpr unsigned bss_0092C544 = 0x0092C544u;
inline constexpr unsigned bss_0092C548 = 0x0092C548u;
inline constexpr unsigned bss_0092C54C = 0x0092C54Cu;
inline constexpr unsigned bss_0092C550 = 0x0092C550u;
inline constexpr unsigned bss_0092C554 = 0x0092C554u;
inline constexpr unsigned bss_0092C558 = 0x0092C558u;
inline constexpr unsigned bss_0092C55C = 0x0092C55Cu;
inline constexpr unsigned bss_0092C56C = 0x0092C56Cu;
inline constexpr unsigned bss_0092C58C = 0x0092C58Cu;
inline constexpr unsigned bss_0092C594 = 0x0092C594u;
inline constexpr unsigned bss_0092C5A4 = 0x0092C5A4u;
inline constexpr unsigned bss_0092C5D4 = 0x0092C5D4u;
inline constexpr unsigned bss_0092C5E4 = 0x0092C5E4u;
inline constexpr unsigned bss_0092C5F4 = 0x0092C5F4u;
inline constexpr unsigned bss_0092C61C = 0x0092C61Cu;
inline constexpr unsigned bss_0092C628 = 0x0092C628u;
inline constexpr unsigned bss_0092C62C = 0x0092C62Cu;
inline constexpr unsigned bss_0092C630 = 0x0092C630u;
inline constexpr unsigned bss_0092C634 = 0x0092C634u;
inline constexpr unsigned bss_0092C65C = 0x0092C65Cu;
}  // namespace at

}  // namespace nfs::copy
