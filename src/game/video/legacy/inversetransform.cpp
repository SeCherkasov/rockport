#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

namespace nfs::video {
void MultiplyIntoBlock_8174ef(const short* left, const short* right, void* block);;
using MultiplyIntoBlock_8174efFn = void(const short* left, const short* right, void* block);;
}  // namespace nfs::video

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::video {
}  // namespace nfs::video



// InverseTransform, EA library unit 19.

// Driver library (unassigned_19.obj): the reduced 4x4 inverse transform.

namespace nfs::audio {
namespace {

// `imul r,r,K` then `sar r,0x10`: the low word of the product, shifted
// arithmetically.
int Scale_8175a4(int value, unsigned factor) {
    return static_cast<int>(static_cast<unsigned>(value) * factor) >> 16;
}

int Wrap_8175a4(unsigned value) {
    return static_cast<int>(value);
}

}  // namespace

// 0x008175A4, 698 bytes. Dequantises a block through 0x008174EF (cdecl,
// three words: the two coefficient tables, pushed second argument first,
// and the 8x8 int block, of which it clears the first four rows) and runs
// the inverse transform on the upper-left four coefficients of each row,
// then down the eight columns, writing 8x8 shorts to `out` (row stride 0x10
// bytes). Cdecl, three stack words, bare `ret`; no caller reads eax (it is
// reached through a table; the database lists no direct callers).
// The row pass (0x008175D2) keeps 16 bits of every output (`movsx r,r16`),
// the column pass (0x00817704) rounds with +8 and shifts by 4; a row or
// column whose four inputs are all zero is left as is, respectively written
// as zeros. Every product is `imul` by a 16.16 constant and `sar 0x10`.
using Dequant8175a4Fn = void(const short* first, const short* second,
                             int* block);

void InverseTransform_8175a4(const short* first, const short* second,
                             short* out) {
    int block[0x40];
    ::nfs::Named<::nfs::video::MultiplyIntoBlock_8174efFn>(&::nfs::video::MultiplyIntoBlock_8174ef)(second, first, block);

    for (int row = 0; row < 4; ++row) {
        int* const r = block + row * 8;
        const int r0 = r[0];
        const int r1 = r[1];
        const int r2 = r[2];
        const int r3 = r[3];
        if ((r0 | r3 | r2 | r1) == 0) {
            continue;
        }
        const int a = Scale_8175a4(r1, 0xfb15u);
        const int b = Scale_8175a4(r1, 0x31f1u);
        const int c = -Scale_8175a4(r3, 0x8e3au);
        const int d = Scale_8175a4(r3, 0xd4dbu);
        const int p = Scale_8175a4(Wrap_8175a4(static_cast<unsigned>(b) -
                                               static_cast<unsigned>(c)),
                                   0xb505u);
        const int q = Scale_8175a4(Wrap_8175a4(static_cast<unsigned>(a) -
                                               static_cast<unsigned>(d)),
                                   0xb505u);
        const unsigned ad = static_cast<unsigned>(a) + static_cast<unsigned>(d);
        const unsigned bc = static_cast<unsigned>(b) + static_cast<unsigned>(c);
        const unsigned e = static_cast<unsigned>(Scale_8175a4(r0, 0xb505u));
        const unsigned f = static_cast<unsigned>(Scale_8175a4(r2, 0x61f8u));
        const unsigned g = static_cast<unsigned>(Scale_8175a4(r2, 0xec83u));
        const unsigned eg = e + g;
        const unsigned eMinusG = e - g;
        const unsigned qe = static_cast<unsigned>(q) + e;
        const unsigned eMinusQ = e - static_cast<unsigned>(q);
        const unsigned fp = f + static_cast<unsigned>(p);
        const unsigned pMinusF = static_cast<unsigned>(p) - f;
        r[7] = static_cast<short>(eg - ad);
        r[0] = static_cast<short>(ad + eg);
        r[2] = static_cast<short>(qe - fp);
        r[1] = static_cast<short>(fp + qe);
        r[4] = static_cast<short>(eMinusG - bc);
        r[3] = static_cast<short>(bc + eMinusG);
        r[5] = static_cast<short>(pMinusF + eMinusQ);
        r[6] = static_cast<short>(eMinusQ - pMinusF);
    }

    for (int column = 0; column < 8; ++column) {
        const int c0 = block[column];
        const int c1 = block[8 + column];
        const int c2 = block[16 + column];
        const int c3 = block[24 + column];
        short* const o = out + column;
        if ((c3 | c0 | c1 | c2) == 0) {
            o[0x00] = 0;
            o[0x38] = 0;
            o[0x08] = 0;
            o[0x10] = 0;
            o[0x18] = 0;
            o[0x20] = 0;
            o[0x28] = 0;
            o[0x30] = 0;
            continue;
        }
        const int a = Scale_8175a4(c1, 0xfb15u);
        const int b = Scale_8175a4(c1, 0x31f1u);
        const int c = -Scale_8175a4(c3, 0x8e3au);
        const int d = Scale_8175a4(c3, 0xd4dbu);
        const int q = Scale_8175a4(Wrap_8175a4(static_cast<unsigned>(a) -
                                               static_cast<unsigned>(d)),
                                   0xb505u);
        const int p = Scale_8175a4(Wrap_8175a4(static_cast<unsigned>(b) -
                                               static_cast<unsigned>(c)),
                                   0xb505u);
        const unsigned ad = static_cast<unsigned>(a) + static_cast<unsigned>(d);
        const unsigned bc = static_cast<unsigned>(b) + static_cast<unsigned>(c);
        const unsigned e = static_cast<unsigned>(Scale_8175a4(c0, 0xb505u));
        const unsigned f = static_cast<unsigned>(Scale_8175a4(c2, 0x61f8u));
        const unsigned g = static_cast<unsigned>(Scale_8175a4(c2, 0xec83u));
        const unsigned pMinusF = static_cast<unsigned>(p) - f;
        const unsigned fp = f + static_cast<unsigned>(p);
        const unsigned qe8 = static_cast<unsigned>(q) + e + 8u;
        const unsigned ge8 = g + e + 8u;
        const unsigned eMinusQ8 = e - static_cast<unsigned>(q) + 8u;
        const unsigned eMinusG8 = e - g + 8u;
        o[0x00] = static_cast<short>(Wrap_8175a4(ge8 + ad) >> 4);
        o[0x38] = static_cast<short>(Wrap_8175a4(ge8 - ad) >> 4);
        o[0x10] = static_cast<short>(Wrap_8175a4(qe8 - fp) >> 4);
        o[0x20] = static_cast<short>(Wrap_8175a4(eMinusG8 - bc) >> 4);
        o[0x08] = static_cast<short>(Wrap_8175a4(fp + qe8) >> 4);
        o[0x18] = static_cast<short>(Wrap_8175a4(eMinusG8 + bc) >> 4);
        o[0x28] = static_cast<short>(Wrap_8175a4(eMinusQ8 + pMinusF) >> 4);
        o[0x30] = static_cast<short>(Wrap_8175a4(eMinusQ8 - pMinusF) >> 4);
    }
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x008175a4, nfs::audio::InverseTransform_8175a4);
NFS_DIAGNOSTIC_CODE(0x008175a4, nfs::audio::InverseTransform_8175a4);
