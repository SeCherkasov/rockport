#include <mmintrin.h>

#include <cstring>

#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/video/original_data/objects.h"
#include "game/video/vp6/vp6_mmx_edge_limits.h"

// The MMX twins of the plain edge filters 0x00803F91, 0x00803FFC,
// 0x0080407B and 0x008040E6 (src/game/video/legacy/filterprediction.cpp). The
// decoder setup (video/decoderroutines.cpp) stores them at 0x009C6AD4,
// 0x009C6A90, 0x009C6AA8 and 0x009C6AB4 when the probe reports MMX.
// All four are cdecl (quantiser, edge, stride) with a bare `ret`. They
// realign esp only to place the two constant rows of four words (4 at
// [ebp-0x30], 1 at [ebp-0x20]) and a 32-byte transposition buffer; they
// use mm0..mm7 and never execute `emms`, so the MMX state is left for the
// caller, as in the original.

namespace nfs::video {

constinit Vp6MmxEdgeLimits detail::vp6MmxEdgeLimits{};

namespace {

// The four limit words of a quantiser: `lea eax,[eax*8+0x9C64E0]`, read
// by `movq mm,[eax]`.
typedef __m64 Unaligned64_8129f2 __attribute__((aligned(1), may_alias));

__attribute__((target("mmx"))) inline __m64 Limit_8129f2(int quantiser) {
    // Keep the table base opaque so this remains one quadword load.
    const auto* table = ::nfs::Opaque(&MmxEdgeLimits());
    return *reinterpret_cast<const Unaligned64_8129f2*>(&table->byQuantiser[quantiser]);
}

// `movd mm,DWORD PTR [p]`: four bytes from any address.
__attribute__((target("mmx"))) inline __m64 LoadDword_8129f2(
    const unsigned char* at) {
    int value;
    std::memcpy(&value, at, 4);
    return _mm_cvtsi32_si64(value);
}

// `movd DWORD PTR [p],mm`.
__attribute__((target("mmx"))) inline void StoreDword_8129f2(
    unsigned char* at, __m64 value) {
    const int word = _mm_cvtsi64_si32(value);
    std::memcpy(at, &word, 4);
}

// `mov WORD PTR [p],ax`.
inline void StoreHalf_8129f2(unsigned char* at, unsigned value) {
    const unsigned short half = static_cast<unsigned short>(value);
    std::memcpy(at, &half, 2);
}

// Four bytes widened to four words (`punpcklbw` with a zero register).
__attribute__((target("mmx"))) inline __m64 Widen_8129f2(__m64 bytes) {
    return _mm_unpacklo_pi8(bytes, _mm_setzero_si64());
}

// The correction of four pixel columns across the edge (p1 p0 | q0 q1,
// four words each):
//   r = (p1 - q1 + 3 (q0 - p0) + 4) >> 3            (psraw 3)
//   step = subs_pu16(L, |L - |r||) * (sign(r) | 1)  (pmullw)
// |x| is `psraw 15; pxor; psubsw`, saturating as in the original.
__attribute__((target("mmx"))) inline __m64 Step_8129f2(
    __m64 p1, __m64 p0, __m64 q0, __m64 q1, __m64 limit) {
    const __m64 four = _mm_set1_pi16(4);
    const __m64 one = _mm_set1_pi16(1);
    const __m64 inner = _mm_sub_pi16(q0, p0);
    __m64 response = _mm_add_pi16(inner, _mm_add_pi16(inner, inner));
    response = _mm_add_pi16(response, four);
    response = _mm_add_pi16(_mm_sub_pi16(p1, q1), response);
    response = _mm_srai_pi16(response, 3);
    const __m64 sign = _mm_srai_pi16(response, 15);
    const __m64 size = _mm_subs_pi16(_mm_xor_si64(response, sign), sign);
    const __m64 unit = _mm_or_si64(sign, one);
    const __m64 room = _mm_sub_pi16(limit, size);
    const __m64 roomSign = _mm_srai_pi16(room, 15);
    const __m64 roomSize =
        _mm_subs_pi16(_mm_xor_si64(room, roomSign), roomSign);
    return _mm_mullo_pi16(_mm_subs_pu16(limit, roomSize), unit);
}

// Two columns (bytes -2,-1 and 0,1) of one row as one word pair:
// `movd [p-4]; psrld 16; movd [p]; punpcklwd`.
__attribute__((target("mmx"))) inline __m64 RowPair_8129f2(
    const unsigned char* row) {
    const __m64 left = _mm_srli_pi32(LoadDword_8129f2(row - 4), 16);
    return _mm_unpacklo_pi16(left, LoadDword_8129f2(row));
}

// Four rows transposed: `outer` holds column -2 (low four bytes) and
// column -1 (high four), `inner` columns 0 and 1.
struct Columns_8129f2 {
    __m64 outer;
    __m64 inner;
};

__attribute__((target("mmx"))) inline Columns_8129f2 LoadRows_8129f2(
    const unsigned char* row, int stride) {
    const __m64 first = _mm_unpacklo_pi8(RowPair_8129f2(row),
                                         RowPair_8129f2(row + stride));
    const __m64 second = _mm_unpacklo_pi8(
        RowPair_8129f2(row + stride * 2), RowPair_8129f2(row + stride * 3));
    Columns_8129f2 columns;
    columns.outer = _mm_unpacklo_pi16(first, second);
    columns.inner = _mm_unpackhi_pi16(first, second);
    return columns;
}

// Filters four transposed rows and writes columns -1 and 0 back, one word
// per row at row-1 (`movd eax,mm3; mov WORD [esi-1],ax; shr eax,16`).
__attribute__((target("mmx"))) inline void FilterRows_8129f2(
    unsigned char* row, int stride, Columns_8129f2 columns, int quantiser) {
    const __m64 p1 = Widen_8129f2(columns.outer);
    const __m64 p0 = Widen_8129f2(_mm_srli_si64(columns.outer, 32));
    const __m64 q0 = Widen_8129f2(columns.inner);
    const __m64 q1 = Widen_8129f2(_mm_srli_si64(columns.inner, 32));
    const __m64 step = Step_8129f2(p1, p0, q0, q1, Limit_8129f2(quantiser));
    const __m64 lowered = _mm_sub_pi16(q0, step);
    const __m64 raised = _mm_add_pi16(p0, step);
    __m64 mixed = _mm_unpacklo_pi8(_mm_packs_pu16(raised, raised),
                                   _mm_packs_pu16(lowered, lowered));
    unsigned pair = static_cast<unsigned>(_mm_cvtsi64_si32(mixed));
    StoreHalf_8129f2(row - 1, pair);
    StoreHalf_8129f2(row + stride - 1, pair >> 16);
    mixed = _mm_srli_si64(mixed, 32);
    pair = static_cast<unsigned>(_mm_cvtsi64_si32(mixed));
    StoreHalf_8129f2(row + stride * 2 - 1, pair);
    StoreHalf_8129f2(row + stride * 3 - 1, pair >> 16);
}

// Four columns at edge+offset across a horizontal edge: loads q0, p0, q1,
// p1 (`movd [esi]`, `[esi-s]`, `[esi+s]`, `[esi-2s]`), then stores q0
// first and p0 second.
__attribute__((target("mmx"))) inline void FilterColumns_812c5f(
    unsigned char* edge, int stride, int quantiser) {
    const __m64 q0 = Widen_8129f2(LoadDword_8129f2(edge));
    const __m64 p0 = Widen_8129f2(LoadDword_8129f2(edge - stride));
    const __m64 q1 = Widen_8129f2(LoadDword_8129f2(edge + stride));
    const __m64 p1 = Widen_8129f2(LoadDword_8129f2(edge - stride * 2));
    const __m64 step = Step_8129f2(p1, p0, q0, q1, Limit_8129f2(quantiser));
    const __m64 lowered = _mm_sub_pi16(q0, step);
    const __m64 raised = _mm_add_pi16(p0, step);
    StoreDword_8129f2(edge, _mm_packs_pu16(lowered, lowered));
    StoreDword_8129f2(edge - stride, _mm_packs_pu16(raised, raised));
}

}  // namespace

// 0x008129F2, 621 bytes. Vertical edge filter over 8 rows, the MMX twin
// of 0x00803F91. All eight rows are read (0x00812A4D..0x00812B1E) before
// the first store (0x00812BD0). cdecl, bare `ret`.
__attribute__((target("mmx"))) void FilterColumnEdge8_8129f2(
    int quantiser, unsigned char* edge, int stride) {
    const Columns_8129f2 top = LoadRows_8129f2(edge, stride);
    unsigned char* const lower = edge + stride * 4;
    const Columns_8129f2 bottom = LoadRows_8129f2(lower, stride);
    FilterRows_8129f2(edge, stride, top, quantiser);
    FilterRows_8129f2(lower, stride, bottom, quantiser);
}

// 0x00812C5F, 352 bytes. Horizontal edge filter over 8 columns, the MMX
// twin of 0x00803FFC: columns 0..3, then columns 4..7 read after the
// first four are stored (0x00812D2F, 0x00812D36). cdecl, bare `ret`.
__attribute__((target("mmx"))) void FilterRowEdge8_812c5f(
    int quantiser, unsigned char* edge, int stride) {
    FilterColumns_812c5f(edge, stride, quantiser);
    FilterColumns_812c5f(edge + 4, stride, quantiser);
}

// 0x00812DBF, 878 bytes. Vertical edge filter over 12 rows, the MMX twin
// of 0x0080407B: rows 0..7 as in 0x008129F2, then rows 8..11 read after
// those stores (0x00813029). cdecl, bare `ret`.
__attribute__((target("mmx"))) void FilterColumnEdge12_812dbf(
    int quantiser, unsigned char* edge, int stride) {
    const Columns_8129f2 top = LoadRows_8129f2(edge, stride);
    unsigned char* const middle = edge + stride * 4;
    const Columns_8129f2 centre = LoadRows_8129f2(middle, stride);
    FilterRows_8129f2(edge, stride, top, quantiser);
    FilterRows_8129f2(middle, stride, centre, quantiser);
    unsigned char* const lower = middle + stride * 4;
    const Columns_8129f2 bottom = LoadRows_8129f2(lower, stride);
    FilterRows_8129f2(lower, stride, bottom, quantiser);
}

// 0x0081312D, 481 bytes. Horizontal edge filter over 12 columns, the MMX
// twin of 0x008040E6: three groups of four columns at offsets 0, 4 and 8,
// each read after the previous group is stored. cdecl, bare `ret`.
__attribute__((target("mmx"))) void FilterRowEdge12_81312d(
    int quantiser, unsigned char* edge, int stride) {
    FilterColumns_812c5f(edge, stride, quantiser);
    FilterColumns_812c5f(edge + 4, stride, quantiser);
    FilterColumns_812c5f(edge + 8, stride, quantiser);
}


namespace {

// 0x009C67EC holds a pointer to the table of limits by quantiser
// (`mov ecx,ds:0x9C67EC; mov eax,[ecx+eax*4]` at 0x00813B2D).
inline int ContextLimit_813b0f(void* context) {
    const int quantiser =
        *reinterpret_cast<int*>(static_cast<unsigned char*>(context) + 0xc);
    return (*reinterpret_cast<const int* const*>(NFS_AT(bss_009C67EC)))[quantiser];
}

// `movq mm,QWORD PTR [p]`: eight bytes from any address.
__attribute__((target("mmx"))) inline __m64 LoadQword_813b0f(
    const unsigned char* at) {
    return *reinterpret_cast<const Unaligned64_8129f2*>(at);
}

// Lanes where the wrapped byte difference a - b is below -1 or above 1:
// `psubb; pcmpgtb` against 0x008C5A10 (-1) and 0x008C5A50 (1), `por`.
__attribute__((target("mmx"))) inline __m64 Spread_813b0f(__m64 a, __m64 b) {
    const __m64 difference = _mm_sub_pi8(a, b);
    const __m64 below = _mm_cmpgt_pi8(_mm_set1_pi8(-1), difference);
    const __m64 above = _mm_cmpgt_pi8(difference, _mm_set1_pi8(1));
    return _mm_or_si64(above, below);
}

// Half of the response lanes: r = (3 (q0 - p0) + ((p1 - q1) & mask) + 4)
// >> 3 (0x008C5A20 is four words of 4), then the step
// subs_pu16(L, |L - |r||) * (sign(r) | 1). |r| is `psraw 15; pxor;
// psubsw`; |L - |r|| is `psubusw` both ways and `por`.
__attribute__((target("mmx"))) inline __m64 HalfStep_813b0f(
    __m64 p1, __m64 p0, __m64 q0, __m64 q1, __m64 mask, __m64 limit) {
    const __m64 inner = _mm_sub_pi16(q0, p0);
    __m64 response = _mm_add_pi16(inner, _mm_add_pi16(inner, inner));
    response = _mm_add_pi16(response, _mm_and_si64(_mm_sub_pi16(p1, q1),
                                                   mask));
    response = _mm_srai_pi16(_mm_add_pi16(response, _mm_set1_pi16(4)), 3);
    const __m64 sign = _mm_srai_pi16(response, 15);
    const __m64 size = _mm_subs_pi16(_mm_xor_si64(response, sign), sign);
    const __m64 unit = _mm_or_si64(sign, _mm_set1_pi16(1));
    const __m64 room =
        _mm_or_si64(_mm_subs_pu16(size, limit), _mm_subs_pu16(limit, size));
    return _mm_mullo_pi16(_mm_subs_pu16(limit, room), unit);
}

}  // namespace

// 0x00813B0F, 674 bytes. The MMX twin of the adaptive vertical-edge filter
// 0x008062E7 over 8 rows, pixels row[0..3] (p1 p0 q0 q1). Stored at
// 0x009C6AA0 by video/decoderroutines.cpp and called through it by
// 0x0080647B with four words (context, row, stride, table). Unlike the
// plain twin it reads the context: the limit is the word at
// [0x009C67EC][context+0x0C]; the fourth word is not read. Where both
// outer spreads are small (the byte mask of 0x00813BEB..0x00813C26 is
// clear) p1 - q1 is left out of the response and p1/q1 move by half the
// step (`psraw 1`, `pandn` at 0x00813D3E). The byte steps are packed
// with signed saturation (`packsswb`) and applied as `paddsb`/`psubsb` on
// pixels biased by 0x80. Loads: `movd` of row[-2..1] and row[2..5]; rows
// 6 and 7 read eight bytes with `movq` (0x00813BA6..0x00813BB3). All eight
// rows are read before row 0 is stored; the stores go rows 0..7, four
// bytes each at row[0]. cdecl, bare `ret`.
__attribute__((target("mmx"))) void FilterColumnEdgeAdaptive_813b0f(
    void* context, unsigned char* row, int stride, const int* table) {
    (void)table;
    const int limitWord = ContextLimit_813b0f(context);
    unsigned char* const row1 = row + stride;
    unsigned char* const row2 = row1 + stride;
    unsigned char* const row3 = row2 + stride;
    unsigned char* const row4 = row3 + stride;
    unsigned char* const row5 = row4 + stride;
    unsigned char* const row6 = row5 + stride;
    unsigned char* const row7 = row6 + stride;

    // Rows 0..3 (0x00813B4B..0x00813B83): columns 0,1 and 2,3.
    __m64 left = _mm_unpacklo_pi8(LoadDword_8129f2(row - 2),
                                  LoadDword_8129f2(row1 - 2));
    __m64 right = _mm_unpacklo_pi8(LoadDword_8129f2(row + 2),
                                   LoadDword_8129f2(row1 + 2));
    __m64 lowerLeft = _mm_unpacklo_pi8(LoadDword_8129f2(row2 - 2),
                                       LoadDword_8129f2(row3 - 2));
    const __m64 topOuter = _mm_unpackhi_pi16(left, lowerLeft);
    __m64 lowerRight = _mm_unpacklo_pi8(LoadDword_8129f2(row2 + 2),
                                        LoadDword_8129f2(row3 + 2));
    const __m64 topInner = _mm_unpacklo_pi16(right, lowerRight);

    // Rows 4..7 (0x00813B89..0x00813BC1).
    left = _mm_unpacklo_pi8(LoadDword_8129f2(row4 - 2),
                            LoadDword_8129f2(row5 - 2));
    right = _mm_unpacklo_pi8(LoadDword_8129f2(row4 + 2),
                             LoadDword_8129f2(row5 + 2));
    lowerLeft = _mm_unpacklo_pi8(LoadDword_8129f2(row6 - 2),
                                 LoadQword_813b0f(row7 - 2));
    const __m64 bottomOuter = _mm_unpackhi_pi16(left, lowerLeft);
    lowerRight = _mm_unpacklo_pi8(LoadQword_813b0f(row6 + 2),
                                  LoadQword_813b0f(row7 + 2));
    const __m64 bottomInner = _mm_unpacklo_pi16(right, lowerRight);

    // One byte per row in each column.
    const __m64 p1 = _mm_unpacklo_pi32(topOuter, bottomOuter);
    const __m64 p0 = _mm_unpackhi_pi32(topOuter, bottomOuter);
    const __m64 q0 = _mm_unpacklo_pi32(topInner, bottomInner);
    const __m64 q1 = _mm_unpackhi_pi32(topInner, bottomInner);

    const __m64 rough = _mm_or_si64(Spread_813b0f(p1, p0),
                                    Spread_813b0f(q0, q1));
    const __m64 zero = _mm_setzero_si64();
    // `punpcklbw zero,mask; psraw 8` widens the byte mask to words.
    const __m64 roughLow = _mm_srai_pi16(_mm_unpacklo_pi8(zero, rough), 8);
    const __m64 roughHigh = _mm_srai_pi16(_mm_unpackhi_pi8(zero, rough), 8);
    __m64 limit = _mm_cvtsi32_si64(limitWord);
    limit = _mm_unpacklo_pi16(limit, limit);
    limit = _mm_unpacklo_pi32(limit, limit);
    const __m64 stepLow = HalfStep_813b0f(
        _mm_unpacklo_pi8(p1, zero), _mm_unpacklo_pi8(p0, zero),
        _mm_unpacklo_pi8(q0, zero), _mm_unpacklo_pi8(q1, zero), roughLow,
        limit);
    const __m64 stepHigh = HalfStep_813b0f(
        _mm_unpackhi_pi8(p1, zero), _mm_unpackhi_pi8(p0, zero),
        _mm_unpackhi_pi8(q0, zero), _mm_unpackhi_pi8(q1, zero), roughHigh,
        limit);

    const __m64 bias = _mm_set1_pi8(static_cast<char>(0x80));
    const __m64 step = _mm_packs_pi16(stepLow, stepHigh);
    const __m64 newP0 =
        _mm_add_pi8(_mm_adds_pi8(_mm_sub_pi8(p0, bias), step), bias);
    const __m64 newQ0 =
        _mm_add_pi8(_mm_subs_pi8(_mm_sub_pi8(q0, bias), step), bias);
    const __m64 half = _mm_andnot_si64(
        rough, _mm_packs_pi16(_mm_srai_pi16(stepLow, 1),
                              _mm_srai_pi16(stepHigh, 1)));
    const __m64 newQ1 =
        _mm_add_pi8(_mm_subs_pi8(_mm_sub_pi8(q1, bias), half), bias);
    const __m64 newP1 =
        _mm_add_pi8(_mm_adds_pi8(half, _mm_sub_pi8(p1, bias)), bias);

    // Back to rows (0x00813D53..0x00813DA4).
    const __m64 outerLow = _mm_unpacklo_pi8(newP1, newP0);
    const __m64 outerHigh = _mm_unpackhi_pi8(newP1, newP0);
    const __m64 innerLow = _mm_unpacklo_pi8(newQ0, newQ1);
    const __m64 innerHigh = _mm_unpackhi_pi8(newQ0, newQ1);
    const __m64 rows01 = _mm_unpacklo_pi16(outerLow, innerLow);
    StoreDword_8129f2(row, rows01);
    const __m64 rows23 = _mm_unpackhi_pi16(outerLow, innerLow);
    StoreDword_8129f2(row1, _mm_srli_si64(rows01, 32));
    const __m64 rows45 = _mm_unpacklo_pi16(outerHigh, innerHigh);
    StoreDword_8129f2(row2, rows23);
    const __m64 rows67 = _mm_unpackhi_pi16(outerHigh, innerHigh);
    StoreDword_8129f2(row3, _mm_srli_si64(rows23, 32));
    StoreDword_8129f2(row4, rows45);
    StoreDword_8129f2(row5, _mm_srli_si64(rows45, 32));
    StoreDword_8129f2(row6, rows67);
    StoreDword_8129f2(row7, _mm_srli_si64(rows67, 32));
}

}  // namespace nfs::video

NFS_BIND_CODE(0x008129f2, nfs::video::FilterColumnEdge8_8129f2);
NFS_DIAGNOSTIC_CODE(0x008129f2, nfs::video::FilterColumnEdge8_8129f2);
NFS_BIND_CODE(0x00812c5f, nfs::video::FilterRowEdge8_812c5f);
NFS_DIAGNOSTIC_CODE(0x00812c5f, nfs::video::FilterRowEdge8_812c5f);
NFS_BIND_CODE(0x00812dbf, nfs::video::FilterColumnEdge12_812dbf);
NFS_DIAGNOSTIC_CODE(0x00812dbf, nfs::video::FilterColumnEdge12_812dbf);
NFS_BIND_CODE(0x0081312d, nfs::video::FilterRowEdge12_81312d);
NFS_DIAGNOSTIC_CODE(0x0081312d, nfs::video::FilterRowEdge12_81312d);
NFS_BIND_CODE(0x00813b0f, nfs::video::FilterColumnEdgeAdaptive_813b0f);
NFS_DIAGNOSTIC_CODE(0x00813b0f, nfs::video::FilterColumnEdgeAdaptive_813b0f);
