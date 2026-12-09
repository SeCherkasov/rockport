#include <mmintrin.h>

#include "core/hook.h"
#include "core/original.h"
#include "game/video/original_data/objects.h"

// The MMX column scalers of the movie decoder: each rebuilds, in place, a
// band of rows 1..4 below `pixels` from the rows around it, eight columns
// a turn. 0x00801939 (video/decoderroutines.cpp) stores them in the slots
// 0x009C6A98, 0x009C6A94, 0x009C6AC4 and 0x009C6AAC; the plain forms of
// the same slots are 0x007FE9FD (video/filterrowedgeadaptive.cpp) and
// 0x007FEAA0, 0x007FECFE, 0x007FEDAA (video/upsamplecolumn.cpp). Belongs next
// to video/planescalersimd.cpp, the MMX row scalers of the same set.
//
// Every output row is (a * wa + b * wb + 0x80) >> 8 per byte: both rows
// widened with zero (`punpcklbw`/`punpckhbw`), multiplied by the words at
// 0x008C5960 (0x33), 0x008C5970 (0x66), 0x008C5980 (0x9A) or 0x008C5990
// (0xCD) (`pmullw`, low halves), added (`paddw`, wrapping), the words of
// 0x80 at 0x008C59A0 added, shifted right logically by 8 (`psrlw`) and
// packed with unsigned saturation (`packuswb`, low half first).
//
// All four take (pixels, stride, width), cdecl, three words, bare `ret`;
// the loop runs at least once and while the width, lowered by 8 each
// turn, stays above zero (`sub edx,8; jg`, signed). None executes `emms`.

namespace nfs::video {
namespace {

__attribute__((target("mmx"))) inline __m64 Constant_8134c0(
    unsigned address) {
    return *reinterpret_cast<const __m64*>(address);
}

__attribute__((target("mmx"))) inline __m64 Load_8134c0(
    const unsigned char* at) {
    return *reinterpret_cast<const __m64*>(at);
}

__attribute__((target("mmx"))) inline void Store_8134c0(unsigned char* at,
                                                         __m64 value) {
    *reinterpret_cast<__m64*>(at) = value;
}

// (a * wa + b * wb + 0x80) >> 8 over eight bytes, as described above.
__attribute__((target("mmx"))) inline __m64 Weigh_8134c0(__m64 a, __m64 b,
                                                          unsigned wa,
                                                          unsigned wb) {
    const __m64 zero = _mm_setzero_si64();
    const __m64 round = Constant_8134c0(NFS_AT(rdata_008C59A0));
    const __m64 aWeight = Constant_8134c0(wa);
    const __m64 bWeight = Constant_8134c0(wb);
    __m64 low = _mm_mullo_pi16(_mm_unpacklo_pi8(a, zero), aWeight);
    __m64 high = _mm_mullo_pi16(_mm_unpackhi_pi8(a, zero), aWeight);
    low = _mm_add_pi16(low, _mm_mullo_pi16(_mm_unpacklo_pi8(b, zero),
                                           bWeight));
    high = _mm_add_pi16(high, _mm_mullo_pi16(_mm_unpackhi_pi8(b, zero),
                                             bWeight));
    low = _mm_add_pi16(low, round);
    high = _mm_add_pi16(high, round);
    low = _mm_srli_pi16(low, 0x8);
    high = _mm_srli_pi16(high, 0x8);
    return _mm_packs_pu16(low, high);
}

constexpr auto kW33_8134c0 = NFS_DATA_LOCATION(rdata_008C5960);
constexpr auto kW66_8134c0 = NFS_DATA_LOCATION(rdata_008C5970);
constexpr auto kW9a_8134c0 = NFS_DATA_LOCATION(rdata_008C5980);
constexpr auto kWcd_8134c0 = NFS_DATA_LOCATION(rdata_008C5990);

}  // namespace

// 0x008134C0, 358 bytes. Five rows to four (MMX form of 0x007FE9FD): row 1
// = r0*0x33 + r1*0xCD, row 2 = r1*0x66 + r2*0x9A, row 3 = r2*0x9A +
// r3*0x66, row 4 = r5*0x33 + r3*0xCD, where r0..r5 are the rows as they
// were (each read before the row before it is overwritten would matter:
// r1 is kept in registers, r2, r3 and r5 are read after the stores of
// rows 1, 2 and 3, in that order).
__attribute__((target("mmx"))) void StretchColumns_8134c0(
    unsigned char* pixels, int stride, int width) {
    unsigned char* lower = pixels + stride * 2 + stride;
    do {
        const __m64 r0 = Load_8134c0(pixels);
        const __m64 r1 = Load_8134c0(pixels + stride);
        Store_8134c0(pixels + stride,
                     Weigh_8134c0(r0, r1, NFS_LOCATION_ADDRESS(kW33_8134c0), NFS_LOCATION_ADDRESS(kWcd_8134c0)));
        const __m64 r2 = Load_8134c0(pixels + stride * 2);
        Store_8134c0(pixels + stride * 2,
                     Weigh_8134c0(r1, r2, NFS_LOCATION_ADDRESS(kW66_8134c0), NFS_LOCATION_ADDRESS(kW9a_8134c0)));
        const __m64 r3 = Load_8134c0(lower);
        Store_8134c0(lower, Weigh_8134c0(r2, r3, NFS_LOCATION_ADDRESS(kW9a_8134c0), NFS_LOCATION_ADDRESS(kW66_8134c0)));
        const __m64 r5 = Load_8134c0(lower + stride * 2);
        Store_8134c0(lower + stride,
                     Weigh_8134c0(r3, r5, NFS_LOCATION_ADDRESS(kWcd_8134c0), NFS_LOCATION_ADDRESS(kW33_8134c0)));
        lower += 8;
        pixels += 8;
        width -= 8;
    } while (width > 0);
}

// 0x00813626, 288 bytes. Four rows to five (MMX form of 0x007FEAA0): row 1
// = r0*0x33 + r1*0xCD, row 2 = r1*0x66 + r2*0x9A; then r3 is copied down
// to row 4 (0x008136EB) before row 3 = r2*0x9A + r3*0x66 is stored.
__attribute__((target("mmx"))) void StretchColumns_813626(
    unsigned char* pixels, int stride, int width) {
    unsigned char* lower = pixels + stride * 2 + stride;
    do {
        const __m64 r0 = Load_8134c0(pixels);
        const __m64 r1 = Load_8134c0(pixels + stride);
        Store_8134c0(pixels + stride,
                     Weigh_8134c0(r0, r1, NFS_LOCATION_ADDRESS(kW33_8134c0), NFS_LOCATION_ADDRESS(kWcd_8134c0)));
        const __m64 r2 = Load_8134c0(pixels + stride * 2);
        Store_8134c0(pixels + stride * 2,
                     Weigh_8134c0(r1, r2, NFS_LOCATION_ADDRESS(kW66_8134c0), NFS_LOCATION_ADDRESS(kW9a_8134c0)));
        const __m64 r3 = Load_8134c0(lower);
        Store_8134c0(lower + stride, r3);
        Store_8134c0(lower, Weigh_8134c0(r2, r3, NFS_LOCATION_ADDRESS(kW9a_8134c0), NFS_LOCATION_ADDRESS(kW66_8134c0)));
        lower += 8;
        pixels += 8;
        width -= 8;
    } while (width > 0);
}

// 0x00813746, 366 bytes. Row 1 = r0*0x66 + r1*0x9A, row 2 = r1*0xCD +
// r2*0x33, row 3 = r1*0x33 + r2*0xCD (stored after row 2), row 4 = r2*0x9A
// + r5*0x66, r5 read after the store of row 3.
__attribute__((target("mmx"))) void StretchColumns_813746(
    unsigned char* pixels, int stride, int width) {
    unsigned char* lower = pixels + stride * 2 + stride;
    do {
        const __m64 r0 = Load_8134c0(pixels);
        const __m64 r1 = Load_8134c0(pixels + stride);
        Store_8134c0(pixels + stride,
                     Weigh_8134c0(r0, r1, NFS_LOCATION_ADDRESS(kW66_8134c0), NFS_LOCATION_ADDRESS(kW9a_8134c0)));
        const __m64 r2 = Load_8134c0(pixels + stride * 2);
        Store_8134c0(pixels + stride * 2,
                     Weigh_8134c0(r1, r2, NFS_LOCATION_ADDRESS(kWcd_8134c0), NFS_LOCATION_ADDRESS(kW33_8134c0)));
        Store_8134c0(lower, Weigh_8134c0(r1, r2, NFS_LOCATION_ADDRESS(kW33_8134c0), NFS_LOCATION_ADDRESS(kWcd_8134c0)));
        const __m64 r5 = Load_8134c0(lower + stride * 2);
        Store_8134c0(lower + stride,
                     Weigh_8134c0(r2, r5, NFS_LOCATION_ADDRESS(kW9a_8134c0), NFS_LOCATION_ADDRESS(kW66_8134c0)));
        lower += 8;
        pixels += 8;
        width -= 8;
    } while (width > 0);
}

// 0x008138B4, 293 bytes. Row 1 = r0*0x66 + r1*0x9A; r2 is copied down to
// row 4 (0x00813934) as soon as it is read; row 2 = r1*0xCD + r2*0x33,
// row 3 = r1*0x33 + r2*0xCD, stored in that order.
__attribute__((target("mmx"))) void StretchColumns_8138b4(
    unsigned char* pixels, int stride, int width) {
    unsigned char* lower = pixels + stride * 2 + stride;
    do {
        const __m64 r0 = Load_8134c0(pixels);
        const __m64 r1 = Load_8134c0(pixels + stride);
        Store_8134c0(pixels + stride,
                     Weigh_8134c0(r0, r1, NFS_LOCATION_ADDRESS(kW66_8134c0), NFS_LOCATION_ADDRESS(kW9a_8134c0)));
        const __m64 r2 = Load_8134c0(pixels + stride * 2);
        Store_8134c0(lower + stride, r2);
        Store_8134c0(pixels + stride * 2,
                     Weigh_8134c0(r1, r2, NFS_LOCATION_ADDRESS(kWcd_8134c0), NFS_LOCATION_ADDRESS(kW33_8134c0)));
        Store_8134c0(lower, Weigh_8134c0(r1, r2, NFS_LOCATION_ADDRESS(kW33_8134c0), NFS_LOCATION_ADDRESS(kWcd_8134c0)));
        lower += 8;
        pixels += 8;
        width -= 8;
    } while (width > 0);
}

}  // namespace nfs::video

NFS_BIND_CODE(0x008134c0, nfs::video::StretchColumns_8134c0);
NFS_DIAGNOSTIC_CODE(0x008134c0, nfs::video::StretchColumns_8134c0);
NFS_BIND_CODE(0x00813626, nfs::video::StretchColumns_813626);
NFS_DIAGNOSTIC_CODE(0x00813626, nfs::video::StretchColumns_813626);
NFS_BIND_CODE(0x00813746, nfs::video::StretchColumns_813746);
NFS_DIAGNOSTIC_CODE(0x00813746, nfs::video::StretchColumns_813746);
NFS_BIND_CODE(0x008138b4, nfs::video::StretchColumns_8138b4);
NFS_DIAGNOSTIC_CODE(0x008138b4, nfs::video::StretchColumns_8138b4);
