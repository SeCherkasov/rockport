#include "core/hook.h"
#include "core/original.h"
#include "game/video/original_data/objects.h"

#include <cstddef>
#include <cstdint>

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::sweep44 {
int NFS_THISCALL DecodeRawBitThis_800177(void* self);
}  // namespace nfs::sweep44
namespace nfs::video {
}  // namespace nfs::video



// 0x00800A34 -- the coefficient parser of the VP6 decoder: one block of
// sixty-four coefficients read out of the arithmetic coder.
//
// Which library this is comes from the tree, not from the address. The range
// 0x007FE49D..0x008174EE is the On2/VP6 decoder EA linked into speed.exe (see
// the header of src/game/video/legacy/fillrecord.cpp, where the arithmetic core, the
// bit reader and the reconstruction live). This body stands inside that range,
// calls its range decoder at 0x0080710B and its raw bit reader at 0x00800177,
// and reads the library's own constant tables at 0x008C48D0 and 0x008C4990.
//
// It stays in unknown/ all the same. Knowing which library a body belongs to
// is not knowing which subsystem directory it belongs to, and there is nothing
// here to prove the latter with: the only caller (0x008079C1) is not restored,
// the only restored callee (0x00800177) is itself in unknown/, and neither of
// the two tables is read by anything the tree holds. src/game/video/ would
// look right and be unproven, which is the worse of the two mistakes.
//
// Its one caller, 0x008079C1, hands it five words: the decoder context, the
// sixty-four-entry coefficient block at context+0x04 plus the block index
// shifted seven, the plane type -- one when context+0x78 is not zero --
// and the two flag bytes at context+0xBC and context+0xC0 that carry whether
// the block to the left and the block above had a DC coefficient. The answer
// is one byte: the caller widens it with `movzx eax,al`.
//
// The models. The context holds three families of probability rows, and the
// original reaches them by arithmetic on the context base:
//
//   context + 0x3A4 + plane*0x0B          eleven bytes, the DC value tree;
//   context + (plane*3 + 0x10E + left + above)*5
//                                          five bytes, the DC branch row;
//   context + 0x3BA + plane*0xC6          eighteen rows of eleven bytes, the
//                                          AC rows, indexed (type*6 + group);
//   context + 0x564 + (position >= 6)*0x0E
//                                          fourteen bytes, the run tree.
//
// The DC step reads its branches out of the five-byte row and the value tree
// out of the eleven-byte one -- `[esi+0x4]` against `[ebp+0x8]+0x5` at
// 0x00800BA8 and 0x00800BB9. That is not a misread: the two tables really are
// different there, and in the AC loop below both come from the one row.
//
// The value tree ends in a table walk: the index it settles on, five to ten,
// picks a row of sixteen bytes at 0x008C48D0 -- a base as a word, the number
// of the top extra bit as a signed word, and the probabilities of the extra
// bits, most significant first. 0x008C4990 is the group of each of the
// sixty-four positions.
//
// The destination of an AC coefficient goes through two tables: the scan
// order at context+0x5C0 and the permutation at [[context+0x13C]+0x13C].
//
// cdecl, bare `ret`, five stack words.

namespace nfs::video {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// 0x0080710B -- one bit at a probability out of the given table; cdecl,
// plain ret. Ours, nfs::video::DecodeBool_80710b, reached by address with
// CodeAt: whatever ends up at that address is what the original's `call`
// lands on.
inline int DecodeBit(void* coder, unsigned probability) {
    return ::nfs::CodeAt<int(void*, unsigned)>(0x0080710bu)(coder,
                                                               probability);
}

// 0x00800177 -- ours, nfs::sweep44::DecodeRawBitThis_800177. thiscall, no
// stack word, the bit in eax.
inline int DecodeRawBit(void* coder) {
    return ::nfs::Named<int NFS_THISCALL(void*)>(&::nfs::sweep44::DecodeRawBitThis_800177)(coder);
}

struct CoefficientMagnitudeTree {
    std::uint16_t base;
    std::int16_t topBit;
    std::uint8_t probabilities[12];
};
static_assert(offsetof(CoefficientMagnitudeTree, topBit) == 2);
static_assert(offsetof(CoefficientMagnitudeTree, probabilities) == 4);
static_assert(sizeof(CoefficientMagnitudeTree) == 16);
using CoefficientMagnitudeTrees = CoefficientMagnitudeTree[12];
static_assert(sizeof(CoefficientMagnitudeTrees) == 0xc0);

// 0x008C48D0..0x008C498F: each row owns its base, bit count and probabilities.
constexpr CoefficientMagnitudeTrees kCoefficientMagnitudeTrees{
    { 0, -1, {}},
    { 1,  0, {}},
    { 2,  0, {}},
    { 3,  0, {}},
    { 4,  0, {}},
    { 5,  0, {0x9f}},
    { 7,  1, {0x91, 0xa5}},
    {11,  2, {0x8c, 0x94, 0xad}},
    {19,  3, {0x87, 0x8c, 0x9b, 0xb0}},
    {35,  4, {0x82, 0x86, 0x8d, 0x9d, 0xb4}},
    {67, 10, {0x81, 0x82, 0x85, 0x8c, 0x99, 0xb1, 0xc4, 0xe6, 0xf3, 0xfe, 0xfe}},
    { 0, -1, {}},
};

const CoefficientMagnitudeTree& MagnitudeTree(int index) {
    return kCoefficientMagnitudeTrees[index];
}

constexpr auto kPositionGroups = NFS_DATA_LOCATION(rdata_008C4990);

// The walk down the extra bits of one row. The original writes it twice, once
// for the DC and once for the AC, and both times as a do-while over a counter
// that the row says is never negative for the indices five to ten this is
// reached with.
inline unsigned ReadTreeValue(void* coder, int index) {
    const auto& row = MagnitudeTree(index);
    unsigned value = row.base;
    int bit = row.topBit;
    do {
        value += static_cast<unsigned>(DecodeBit(coder, row.probabilities[bit]))
                 << bit;
        --bit;
    } while (bit >= 0);
    return value;
}

// The three-way magnitude the DC and the AC share, given the row its branches
// come from and the row its value tree comes from. The original keeps them
// apart for the DC and together for the AC.
inline int ReadMagnitude(void* coder, const unsigned char* branches,
                         const unsigned char* tree, int& codeType) {
    if (DecodeBit(coder, branches[2]) == 0) {
        codeType = 1;
        return 1;
    }

    codeType = 2;
    if (DecodeBit(coder, branches[3]) != 0) {
        int index;
        if (DecodeBit(coder, tree[6]) != 0) {
            if (DecodeBit(coder, tree[8]) != 0) {
                index = DecodeBit(coder, tree[10]) + 9;
            } else {
                index = DecodeBit(coder, tree[9]) + 7;
            }
        } else {
            index = DecodeBit(coder, tree[7]) + 5;
        }
        return static_cast<int>(ReadTreeValue(coder, index));
    }

    if (DecodeBit(coder, branches[4]) != 0) {
        return DecodeBit(coder, tree[5]) + 3;
    }
    return 2;
}

// `neg`, `xor`, `add`: the magnitude with the sign bit folded in, which is the
// two's complement of it when the bit is set and the magnitude itself when it
// is not.
inline int ApplySign(int magnitude, int sign) {
    return (magnitude ^ -sign) + sign;
}

}  // namespace

unsigned char ParseBlockCoefficients_800a34(void* self, short* block,
                                            int plane,
                                            unsigned char* leftHasDc,
                                            unsigned char* aboveHasDc) {
    unsigned char* const base = static_cast<unsigned char*>(self);

    unsigned char* const acRows = base + 0x3ba + plane * 0xc6;
    const unsigned* const permutation =
        At<const unsigned*>(At<void*>(self, 0x13c), 0x13c);

    // The coder the block is read from: the second one only while the context
    // has no alternate stream and the byte at +0x19D is set.
    void* const coder =
        (At<unsigned>(self, 0x948) == 0u && At<unsigned char>(self, 0x19d) != 0)
            ? static_cast<void*>(base + 0x150)
            : static_cast<void*>(base + 0x170);

    const unsigned char* const dcTree = base + 0x3a4 + plane * 0xb;
    const unsigned char* const dcBranches =
        base + (static_cast<unsigned>(plane) * 3u + 0x10eu + *leftHasDc +
                *aboveHasDc) * 5u;

    int codeType;
    if (DecodeBit(coder, dcBranches[0]) == 0) {
        *aboveHasDc = 0;
        codeType = 0;
        *leftHasDc = 0;
    } else {
        *aboveHasDc = 1;
        *leftHasDc = 1;
        const int magnitude = ReadMagnitude(coder, dcBranches, dcTree,
                                            codeType);
        const int sign = DecodeRawBit(coder);
        block[0] = static_cast<short>(ApplySign(magnitude, sign));
    }

    unsigned char position = 1;
    for (;;) {
        const unsigned scanAt = position;
        const unsigned group =
            reinterpret_cast<const unsigned*>(NFS_LOCATION_ADDRESS(kPositionGroups))[scanAt];
        const unsigned char* const acRow =
            acRows + (group + static_cast<unsigned>(codeType) * 6u) * 0xbu;

        bool parse;
        if (position > 1 && codeType == 0) {
            parse = true;
        } else if (DecodeBit(coder, acRow[0]) != 0) {
            parse = true;
        } else {
            parse = false;
            if (DecodeBit(coder, acRow[1]) == 0) {
                // End of block: the position still steps on before the answer
                // is taken.
                ++position;
                break;
            }

            const unsigned char* const runRow =
                base + 0x564 + (position >= 6 ? 0xe : 0);
            codeType = 0;

            int run;
            if (DecodeBit(coder, runRow[0]) == 0) {
                if (DecodeBit(coder, runRow[1]) == 0) {
                    run = DecodeBit(coder, runRow[2]) + 1;
                } else {
                    run = DecodeBit(coder, runRow[3]) + 3;
                }
            } else if (DecodeBit(coder, runRow[4]) == 0) {
                if (DecodeBit(coder, runRow[5]) == 0) {
                    run = DecodeBit(coder, runRow[6]) + 5;
                } else {
                    run = DecodeBit(coder, runRow[7]) + 7;
                }
            } else {
                int gathered = DecodeBit(coder, runRow[8]);
                gathered += DecodeBit(coder, runRow[9]) * 2;
                gathered += DecodeBit(coder, runRow[10]) * 4;
                gathered += DecodeBit(coder, runRow[11]) * 8;
                gathered += DecodeBit(coder, runRow[12]) << 4;
                run = gathered + (DecodeBit(coder, runRow[13]) << 5) + 9;
            }
            position = static_cast<unsigned char>(position + run);
        }

        if (parse) {
            const int magnitude = ReadMagnitude(coder, acRow, acRow, codeType);
            const int sign = DecodeRawBit(coder);
            const unsigned scan = base[0x5c0 + scanAt];
            ++position;
            block[permutation[scan]] =
                static_cast<short>(ApplySign(magnitude, sign));
        }

        if (position < 0x40) {
            continue;
        }
        break;
    }

    return base[0x600 + static_cast<unsigned char>(position - 1)];
}

}  // namespace nfs::video

NFS_BIND_CODE(0x00800a34, nfs::video::ParseBlockCoefficients_800a34);
NFS_DIAGNOSTIC_CODE(0x00800a34, nfs::video::ParseBlockCoefficients_800a34);
