#include "game/video/vp6/vp6_saturation_table.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/video/original_data/objects.h"

namespace nfs::video {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x007FD57A, 164 bytes. Average two 8x8 byte blocks (rows `stride` apart)
// into 64 shorts: out = (first + second) >> 1. cdecl, bare `ret`.
void AverageBlocks_7fd57a(const unsigned char* first,
                          const unsigned char* second, short* out,
                          int stride) {
    for (int row = 0; row < 8; ++row) {
        for (int column = 0; column < 8; ++column) {
            out[column] = static_cast<short>(
                (static_cast<int>(first[column]) + second[column]) >> 1);
        }
        first += stride;
        second += stride;
        out += 8;
    }
}

// 0x007FD67D, 126 bytes. Turn 64 shorts into the difference against an
// 8x8 byte block, in place: out = pixel - out (`sub si,WORD PTR [eax]`).
// cdecl, bare `ret`.
void SubtractFromBlock_7fd67d(const unsigned char* pixels, short* inout,
                              int stride) {
    for (int row = 0; row < 8; ++row) {
        for (int column = 0; column < 8; ++column) {
            inout[column] = static_cast<short>(
                static_cast<unsigned short>(pixels[column]) -
                static_cast<unsigned short>(inout[column]));
        }
        pixels += stride;
        inout += 8;
    }
}

// 0x007FE913, 234 bytes. Stretch a byte row by 5/4: every four source
// bytes s0..s3 (plus the next group's s0 as s4) give five outputs with
// weights 0x33/0xCD and 0x66/0x9A and +0x80 rounding. The last group is
// done outside the loop and copies s3 as its fifth output. `length` is the
// source length, at least four. cdecl, bare `ret`; eax is left pointing at
// the last output group.
unsigned char* Stretch5to4_7fe913(const unsigned char* source,
                                  unsigned length, unsigned char* out) {
    unsigned remaining = length - 4;
    if (remaining != 0) {
        unsigned groups = ((remaining - 1) >> 2) + 1;
        do {
            const unsigned s0 = source[0];
            const unsigned s1 = source[1];
            out[0] = static_cast<unsigned char>(s0);
            out[1] = static_cast<unsigned char>(
                (s1 * 0xcdu + s0 * 0x33u + 0x80u) >> 8);
            const unsigned s2 = source[2];
            const unsigned s3 = source[3];
            out[2] = static_cast<unsigned char>(
                (s1 * 0x66u + s2 * 0x9au + 0x80u) >> 8);
            out[3] = static_cast<unsigned char>(
                (s3 * 0x66u + s2 * 0x9au + 0x80u) >> 8);
            source += 4;
            out[4] = static_cast<unsigned char>(
                (source[0] * 0x33u + s3 * 0xcdu + 0x80u) >> 8);
            out += 5;
        } while (--groups != 0);
    }
    const unsigned s0 = source[0];
    const unsigned s1 = source[1];
    out[0] = static_cast<unsigned char>(s0);
    out[1] = static_cast<unsigned char>(
        (s1 * 0xcdu + s0 * 0x33u + 0x80u) >> 8);
    const unsigned s2 = source[2];
    const unsigned s3 = source[3];
    out[2] = static_cast<unsigned char>(
        (s1 * 0x66u + s2 * 0x9au + 0x80u) >> 8);
    out[3] = static_cast<unsigned char>(
        (s3 * 0x66u + s2 * 0x9au + 0x80u) >> 8);
    out[4] = static_cast<unsigned char>(s3);
    return out;
}

// 0x007FE9FD, 163 bytes. The vertical form of 0x007FE913, in place, over
// `columns` columns: rows 1..4 are rebuilt from the original rows 0..3
// and 5 with weights 0x33/0xCD and 0x66/0x9A. Row 1 is written before
// row 2 reads it, so row 2 takes the original row 1 (held in a register).
// cdecl, bare `ret`.
void StretchColumns5to4_7fe9fd(unsigned char* pixels, int stride,
                               unsigned columns) {
    if (columns == 0) {
        return;
    }
    do {
        const unsigned r1 = pixels[stride];
        const unsigned r0 = pixels[0];
        pixels[stride] = static_cast<unsigned char>(
            (r0 * 0x33u + r1 * 0xcdu + 0x80u) >> 8);
        const unsigned r2 = pixels[stride * 2];
        const unsigned r3 = pixels[stride * 3];
        pixels[stride * 2] = static_cast<unsigned char>(
            (r1 * 0x66u + r2 * 0x9au + 0x80u) >> 8);
        pixels[stride * 3] = static_cast<unsigned char>(
            (r3 * 0x66u + r2 * 0x9au + 0x80u) >> 8);
        const unsigned r5 = pixels[stride * 5];
        pixels[stride * 4] = static_cast<unsigned char>(
            (r5 * 0x33u + r3 * 0xcdu + 0x80u) >> 8);
        ++pixels;
    } while (--columns != 0);
}

// 0x007FEF9C, 143 bytes. Linear resampler along one line: output sample
// n (at out + n*outStride, while below outStride*count) blends the current
// pair of source samples by the fraction `frac`/`denominator`, rounded by
// denominator/2 and divided unsigned. `frac` grows by `step`; while it
// exceeds the denominator (strictly, `ja` at 0x007FF017) the pair advances
// by `sourceStride`. cdecl, bare `ret`; the fourth word is not read.
void ResampleLine_7fef9c(const unsigned char* source, int sourceStride,
                         unsigned step, unsigned unused,
                         unsigned char* out, unsigned outStride,
                         unsigned denominator, unsigned count) {
    (void)unused;
    unsigned char previous = source[0];
    const unsigned char* cursor = source + sourceStride;
    unsigned char next = *cursor;
    const unsigned end = outStride * count;
    const unsigned half = denominator >> 1;
    unsigned frac = 0;
    unsigned weight = denominator;
    for (unsigned position = 0; position < end; position += outStride) {
        const unsigned sum = next * frac + half + previous * weight;
        out[position] = static_cast<unsigned char>(sum / denominator);
        frac += step;
        while (frac > denominator) {
            previous = *cursor;
            frac -= denominator;
            cursor += sourceStride;
            next = *cursor;
        }
        weight = denominator - frac;
    }
}

// 0x007FF02B, 102 bytes. Halve a line with a (3,10,3)/16 filter: the first
// output copies the first sample, output n (from outStride on, while below
// outStride*count) taps the source at 2*(n-1), 2n and 2(n+1) strides.
// cdecl, bare `ret`; words three, four and seven are not read.
void HalveLine_7ff02b(const unsigned char* source, int sourceStride,
                      unsigned unused2, unsigned unused3,
                      unsigned char* out, unsigned outStride,
                      unsigned unused6, unsigned count) {
    (void)unused2;
    (void)unused3;
    (void)unused6;
    out[0] = source[0];
    const int step = sourceStride * 2;
    const unsigned end = outStride * count;
    const unsigned char* back = source;
    const unsigned char* middle = source + step;
    for (unsigned position = outStride; position < end;
         position += outStride) {
        const unsigned outer = back[0];
        back += step;
        const unsigned char* front = middle + step;
        const unsigned sum = (outer + front[0]) * 3u + middle[0] * 10u + 8u;
        out[position] = static_cast<unsigned char>(sum >> 4);
        middle = front;
    }
}

// The VP6 saturation table at 0x009C6C00 (built in video/vp6.cpp), read
// with a signed index exactly as `mov al,[reg+0x9c6c00]` does.
static inline unsigned char Saturate803e34(int index) {
    return ::nfs::video::Vp6SaturationCenter()[index];
}

// The edge response the loop filters share: taps p1 (two before the
// edge), p0, q0 and q1 (one past), `(3*(q0-p0) - q1 + p1 + 4) >> 3`.
static inline int EdgeResponse803e34(int p1, int p0, int q0, int q1) {
    return ((q0 - p0) * 3 - q1 + p1 + 4) >> 3;
}

// 0x00803F29, 104 bytes. Horizontal 8-pixel edge filter through a
// response table (`mov eax,[ebx+eax*4]` with the fourth word as table).
// The first word is not read. cdecl, bare `ret`.
void FilterRowEdgeTable_803f29(void* unused, unsigned char* edge, int stride,
                               const int* table) {
    (void)unused;
    unsigned char* above = edge - stride;
    const unsigned char* farAbove = edge - stride * 2;
    for (int count = 8; count != 0; --count) {
        const int p0 = *above;
        const int response =
            EdgeResponse803e34(*farAbove, p0, *edge, edge[stride]);
        const int delta = table[response];
        *above = Saturate803e34(p0 + delta);
        *edge = Saturate803e34(*edge - delta);
        ++edge;
        ++farAbove;
        ++above;
    }
}

// Magnitude of a pixel difference the way the adaptive filters take it
// (`test r,r; jle` and the reversed subtraction on the other side).
static inline int Spread806206(int first, int second) {
    const int difference = first - second;
    return difference > 0 ? difference : second - first;
}

// 0x00806206, 225 bytes. Adaptive filter across a horizontal edge over 8
// columns through a response table: where both outer differences |p1-p0|
// and |q0-q1| are at most one, the response is 3*(q0-p0) and the outer
// pair also moves by half of it; otherwise p1-q1 joins the response and
// only p0/q0 move. The first word is not read. cdecl, bare `ret`.
[[gnu::always_inline]] static inline void FilterRowEdgeAdaptive806206(
    unsigned char* edge, int stride, const int* table) {
    unsigned char* farAbove = edge - stride * 2;
    for (int count = 8; count != 0; --count) {
        unsigned char* above = farAbove + stride;
        const int p1 = *farAbove;
        const int p0 = *above;
        const int q0 = *edge;
        const int q1 = edge[stride];
        int response = (q0 - p0) * 3;
        bool smooth = false;
        if (Spread806206(p1, p0) > 1 || Spread806206(q0, q1) > 1) {
            response += p1 - q1;
        } else {
            smooth = true;
        }
        const int delta = table[(response + 4) >> 3];
        *above = Saturate803e34(p0 + delta);
        *edge = Saturate803e34(q0 - delta);
        if (smooth) {
            const int half = delta >> 1;
            *farAbove = Saturate803e34(p1 + half);
            edge[stride] = Saturate803e34(q1 - half);
        }
        ++edge;
        ++farAbove;
    }
}

void FilterRowEdgeAdaptive_806206(void* unused, unsigned char* edge,
                                  int stride, const int* table) {
    (void)unused;
    FilterRowEdgeAdaptive806206(edge, stride, table);
}

// 0x0080639A, 225 bytes. A byte-for-byte twin of 0x00806206. cdecl, bare
// `ret`; the first word is not read.
void FilterRowEdgeAdaptive_80639a(void* unused, unsigned char* edge,
                                  int stride, const int* table) {
    (void)unused;
    FilterRowEdgeAdaptive806206(edge, stride, table);
}

// 0x008062E7, 179 bytes. The same adaptive filter across a vertical edge
// over 8 rows (pixels row[0..3]). cdecl, bare `ret`; the first word is
// not read.
void FilterColumnEdgeAdaptive_8062e7(void* unused, unsigned char* row,
                                     int stride, const int* table) {
    (void)unused;
    for (int count = 8; count != 0; --count) {
        const int p1 = row[0];
        const int q0 = row[2];
        const int p0 = row[1];
        int response = (q0 - p0) * 3;
        const int q1 = row[3];
        bool smooth = false;
        if (Spread806206(p1, p0) > 1 || Spread806206(q0, q1) > 1) {
            response += p1 - q1;
        } else {
            smooth = true;
        }
        const int delta = table[(response + 4) >> 3];
        row[1] = Saturate803e34(p0 + delta);
        row[2] = Saturate803e34(q0 - delta);
        if (smooth) {
            const int half = delta >> 1;
            row[0] = Saturate803e34(p1 + half);
            row[3] = Saturate803e34(q1 - half);
        }
        row += stride;
    }
}

// 0x00808DAE, 173 bytes. Clamp a frame into [low, 0xFF-high] through a
// 256-byte table on the stack: entries below `low` take its low byte,
// entries above 0xFF-high take 0xFF minus the low byte of `high` (both
// compares signed). The frame geometry comes from `context`: +0x78 the
// plane offset added to both buffers, +0x90/+0x94 the size in 8-pixel
// blocks, +0x98 the stride. cdecl, bare `ret`.
void ClampFrame_808dae(unsigned char* context, int low, int high,
                       unsigned char* out, const unsigned char* source) {
    const int offset = At<int>(context, 0x78);
    const int rows = At<int>(context, 0x94) << 3;
    const int columns = At<int>(context, 0x90) << 3;
    const int stride = At<int>(context, 0x98);
    unsigned char* line = out + offset;
    const unsigned char* from = source + offset;
    unsigned char table[0x100];
    const int top = 0xff - high;
    for (int i = 0; i < 0x100; ++i) {
        table[i] = static_cast<unsigned char>(i);
        if (i < low) {
            table[i] = static_cast<unsigned char>(low);
        }
        if (i > top) {
            table[i] = static_cast<unsigned char>(
                0xffu - static_cast<unsigned char>(high));
        }
    }
    if (rows <= 0) {
        return;
    }
    for (int row = rows; row != 0; --row) {
        if (columns > 0) {
            for (int column = 0; column < columns; ++column) {
                line[column] = table[from[column]];
            }
        }
        from += stride;
        line += stride;
    }
}

// 0x00808E5B, 172 bytes. Copy a block of `rows` lines with a vertical
// (1,2,1)/4 smoothing of every line but the first and the last, which are
// copied as is (dword run then byte tail, `rep movsd`/`rep movsb`). With
// fewer than three rows only the first two lines are copied. cdecl, bare
// `ret`.
void SmoothBlockVertical_808e5b(const unsigned char* source,
                                unsigned char* out, int width, int rows,
                                int stride) {
    ::nfs::CopyBlock(out, source, static_cast<unsigned>(width));
    const unsigned char* current = source;
    unsigned char* line = out;
    if (rows - 1 > 1) {
        for (int left = rows - 2; left != 0; --left) {
            line += stride;
            const unsigned char* previous = current;
            current += stride;
            const unsigned char* next = current + stride;
            if (width > 0) {
                for (int x = 0; x < width; ++x) {
                    line[x] = static_cast<unsigned char>(
                        (previous[x] + current[x] * 2u + 2u + next[x]) >> 2);
                }
            }
        }
    }
    ::nfs::CopyBlock(line + stride, current + stride,
                     static_cast<unsigned>(width));
}

}  // namespace nfs::video

NFS_BIND_CODE(0x007fd57a, nfs::video::AverageBlocks_7fd57a);
NFS_DIAGNOSTIC_CODE(0x007fd57a, nfs::video::AverageBlocks_7fd57a);
NFS_BIND_CODE(0x007fd67d, nfs::video::SubtractFromBlock_7fd67d);
NFS_DIAGNOSTIC_CODE(0x007fd67d, nfs::video::SubtractFromBlock_7fd67d);
NFS_BIND_CODE(0x007fe913, nfs::video::Stretch5to4_7fe913);
NFS_DIAGNOSTIC_CODE(0x007fe913, nfs::video::Stretch5to4_7fe913);
NFS_BIND_CODE(0x007fe9fd, nfs::video::StretchColumns5to4_7fe9fd);
NFS_DIAGNOSTIC_CODE(0x007fe9fd, nfs::video::StretchColumns5to4_7fe9fd);
NFS_BIND_CODE(0x007fef9c, nfs::video::ResampleLine_7fef9c);
NFS_DIAGNOSTIC_CODE(0x007fef9c, nfs::video::ResampleLine_7fef9c);
NFS_BIND_CODE(0x007ff02b, nfs::video::HalveLine_7ff02b);
NFS_DIAGNOSTIC_CODE(0x007ff02b, nfs::video::HalveLine_7ff02b);
NFS_BIND_CODE(0x00803f29, nfs::video::FilterRowEdgeTable_803f29);
NFS_DIAGNOSTIC_CODE(0x00803f29, nfs::video::FilterRowEdgeTable_803f29);
NFS_BIND_CODE(0x00806206, nfs::video::FilterRowEdgeAdaptive_806206);
NFS_DIAGNOSTIC_CODE(0x00806206, nfs::video::FilterRowEdgeAdaptive_806206);
NFS_BIND_CODE(0x008062e7, nfs::video::FilterColumnEdgeAdaptive_8062e7);
NFS_DIAGNOSTIC_CODE(0x008062e7, nfs::video::FilterColumnEdgeAdaptive_8062e7);
NFS_BIND_CODE(0x0080639a, nfs::video::FilterRowEdgeAdaptive_80639a);
NFS_DIAGNOSTIC_CODE(0x0080639a, nfs::video::FilterRowEdgeAdaptive_80639a);
NFS_BIND_CODE(0x00808dae, nfs::video::ClampFrame_808dae);
NFS_DIAGNOSTIC_CODE(0x00808dae, nfs::video::ClampFrame_808dae);
NFS_BIND_CODE(0x00808e5b, nfs::video::SmoothBlockVertical_808e5b);
NFS_DIAGNOSTIC_CODE(0x00808e5b, nfs::video::SmoothBlockVertical_808e5b);
