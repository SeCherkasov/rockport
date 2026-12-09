#include <cstddef>
#include <cstdint>

#include "core/hook.h"
#include "core/original.h"
#include "game/video/decoder/mad_decoder_tables.h"

// The one-time table build of the decoder that lives at the top of the image:
// a saturating byte table, three constant runs, two Huffman fan-outs read out
// of .rdata, and two small tables of flags.

namespace nfs::video {

constinit MadDecoderTables::Storage MadDecoderTables::storage_{};

namespace {

// `rep stos DWORD` written as the string operation the original uses. A loop
// here would be turned into `memset` at -O3 and the original makes no call
// there.
inline void FillWords(void* destination, unsigned value, unsigned count) {
    void* to = destination;
    unsigned left = count;
    __asm__ __volatile__("rep stosl"
                         : "+D"(to), "+c"(left)
                         : "a"(value)
                         : "memory");
}

struct HuffmanCode {
    std::int32_t length;
    std::uint32_t code;
    std::uint32_t reserved;
    std::int32_t marker;
};
static_assert(sizeof(HuffmanCode) == 0x10);
static_assert(offsetof(HuffmanCode, code) == 4);
static_assert(offsetof(HuffmanCode, marker) == 12);

constexpr unsigned kShortCodeCount = 94;
constexpr unsigned kLongCodeCount = 128;

constexpr HuffmanCode kHuffmanCodes[] = {
    // First fan-out pass.
    {3, 0x0001u, 0u, 0xc000},
    {3, 0x03ffu, 0u, 0xe000},
    {4, 0x0401u, 0u, 0x6000},
    {4, 0x07ffu, 0u, 0x7000},
    {5, 0x0002u, 0u, 0x4000},
    {5, 0x03feu, 0u, 0x4800},
    {5, 0x0801u, 0u, 0x5000},
    {5, 0x0bffu, 0u, 0x5800},
    {6, 0x0003u, 0u, 0x2800},
    {6, 0x03fdu, 0u, 0x2c00},
    {6, 0x0c01u, 0u, 0x3800},
    {6, 0x0fffu, 0u, 0x3c00},
    {6, 0x1001u, 0u, 0x3000},
    {6, 0x13ffu, 0u, 0x3400},
    {7, 0x0402u, 0u, 0x1800},
    {7, 0x07feu, 0u, 0x1a00},
    {7, 0x1401u, 0u, 0x1c00},
    {7, 0x17ffu, 0u, 0x1e00},
    {7, 0x1801u, 0u, 0x1400},
    {7, 0x1bffu, 0u, 0x1600},
    {7, 0x1c01u, 0u, 0x1000},
    {7, 0x1fffu, 0u, 0x1200},
    {8, 0x0004u, 0u, 0x0c00},
    {8, 0x03fcu, 0u, 0x0d00},
    {8, 0x0802u, 0u, 0x0800},
    {8, 0x0bfeu, 0u, 0x0900},
    {8, 0x2001u, 0u, 0x0e00},
    {8, 0x23ffu, 0u, 0x0f00},
    {8, 0x2401u, 0u, 0x0a00},
    {8, 0x27ffu, 0u, 0x0b00},
    {9, 0x0005u, 0u, 0x2600},
    {9, 0x03fbu, 0u, 0x2680},
    {9, 0x0006u, 0u, 0x2100},
    {9, 0x03fau, 0u, 0x2180},
    {9, 0x0403u, 0u, 0x2500},
    {9, 0x07fdu, 0u, 0x2580},
    {9, 0x0c02u, 0u, 0x2400},
    {9, 0x0ffeu, 0u, 0x2480},
    {9, 0x2801u, 0u, 0x2700},
    {9, 0x2bffu, 0u, 0x2780},
    {9, 0x2c01u, 0u, 0x2300},
    {9, 0x2fffu, 0u, 0x2380},
    {9, 0x3001u, 0u, 0x2200},
    {9, 0x33ffu, 0u, 0x2280},
    {9, 0x3401u, 0u, 0x2000},
    {9, 0x37ffu, 0u, 0x2080},
    {11, 0x0007u, 0u, 0x0280},
    {11, 0x03f9u, 0u, 0x02a0},
    {11, 0x0404u, 0u, 0x0300},
    {11, 0x07fcu, 0u, 0x0320},
    {11, 0x0803u, 0u, 0x02c0},
    {11, 0x0bfdu, 0u, 0x02e0},
    {11, 0x1002u, 0u, 0x03c0},
    {11, 0x13feu, 0u, 0x03e0},
    {11, 0x1402u, 0u, 0x0240},
    {11, 0x17feu, 0u, 0x0260},
    {11, 0x3801u, 0u, 0x0380},
    {11, 0x3bffu, 0u, 0x03a0},
    {11, 0x3c01u, 0u, 0x0340},
    {11, 0x3fffu, 0u, 0x0360},
    {11, 0x4001u, 0u, 0x0200},
    {11, 0x43ffu, 0u, 0x0220},
    {13, 0x0008u, 0u, 0x01d0},
    {13, 0x03f8u, 0u, 0x01d8},
    {13, 0x0009u, 0u, 0x0180},
    {13, 0x03f7u, 0u, 0x0188},
    {13, 0x000au, 0u, 0x0130},
    {13, 0x03f6u, 0u, 0x0138},
    {13, 0x000bu, 0u, 0x0100},
    {13, 0x03f5u, 0u, 0x0108},
    {13, 0x0405u, 0u, 0x01b0},
    {13, 0x07fbu, 0u, 0x01b8},
    {13, 0x0804u, 0u, 0x0140},
    {13, 0x0bfcu, 0u, 0x0148},
    {13, 0x0c03u, 0u, 0x01c0},
    {13, 0x0ffdu, 0u, 0x01c8},
    {13, 0x1003u, 0u, 0x0120},
    {13, 0x13fdu, 0u, 0x0128},
    {13, 0x1802u, 0u, 0x01e0},
    {13, 0x1bfeu, 0u, 0x01e8},
    {13, 0x1c02u, 0u, 0x0150},
    {13, 0x1ffeu, 0u, 0x0158},
    {13, 0x2002u, 0u, 0x0110},
    {13, 0x23feu, 0u, 0x0118},
    {13, 0x4401u, 0u, 0x01f0},
    {13, 0x47ffu, 0u, 0x01f8},
    {13, 0x4801u, 0u, 0x01a0},
    {13, 0x4bffu, 0u, 0x01a8},
    {13, 0x4c01u, 0u, 0x0190},
    {13, 0x4fffu, 0u, 0x0198},
    {13, 0x5001u, 0u, 0x0170},
    {13, 0x53ffu, 0u, 0x0178},
    {13, 0x5401u, 0u, 0x0160},
    {13, 0x57ffu, 0u, 0x0168},
    // Second fan-out pass.
    {6, 0x000cu, 0u, 0xd000},
    {6, 0x03f4u, 0u, 0xd400},
    {6, 0x000du, 0u, 0xc800},
    {6, 0x03f3u, 0u, 0xcc00},
    {6, 0x000eu, 0u, 0xc000},
    {6, 0x03f2u, 0u, 0xc400},
    {6, 0x000fu, 0u, 0xb800},
    {6, 0x03f1u, 0u, 0xbc00},
    {6, 0x0406u, 0u, 0xb000},
    {6, 0x07fau, 0u, 0xb400},
    {6, 0x0407u, 0u, 0xa800},
    {6, 0x07f9u, 0u, 0xac00},
    {6, 0x0805u, 0u, 0xa000},
    {6, 0x0bfbu, 0u, 0xa400},
    {6, 0x0c04u, 0u, 0x9800},
    {6, 0x0ffcu, 0u, 0x9c00},
    {6, 0x1403u, 0u, 0x9000},
    {6, 0x17fdu, 0u, 0x9400},
    {6, 0x2402u, 0u, 0x8800},
    {6, 0x27feu, 0u, 0x8c00},
    {6, 0x2802u, 0u, 0x8000},
    {6, 0x2bfeu, 0u, 0x8400},
    {6, 0x5801u, 0u, 0xf800},
    {6, 0x5bffu, 0u, 0xfc00},
    {6, 0x5c01u, 0u, 0xf000},
    {6, 0x5fffu, 0u, 0xf400},
    {6, 0x6001u, 0u, 0xe800},
    {6, 0x63ffu, 0u, 0xec00},
    {6, 0x6401u, 0u, 0xe000},
    {6, 0x67ffu, 0u, 0xe400},
    {6, 0x6801u, 0u, 0xd800},
    {6, 0x6bffu, 0u, 0xdc00},
    {7, 0x0010u, 0u, 0x7c00},
    {7, 0x03f0u, 0u, 0x7e00},
    {7, 0x0011u, 0u, 0x7800},
    {7, 0x03efu, 0u, 0x7a00},
    {7, 0x0012u, 0u, 0x7400},
    {7, 0x03eeu, 0u, 0x7600},
    {7, 0x0013u, 0u, 0x7000},
    {7, 0x03edu, 0u, 0x7200},
    {7, 0x0014u, 0u, 0x6c00},
    {7, 0x03ecu, 0u, 0x6e00},
    {7, 0x0015u, 0u, 0x6800},
    {7, 0x03ebu, 0u, 0x6a00},
    {7, 0x0016u, 0u, 0x6400},
    {7, 0x03eau, 0u, 0x6600},
    {7, 0x0017u, 0u, 0x6000},
    {7, 0x03e9u, 0u, 0x6200},
    {7, 0x0018u, 0u, 0x5c00},
    {7, 0x03e8u, 0u, 0x5e00},
    {7, 0x0019u, 0u, 0x5800},
    {7, 0x03e7u, 0u, 0x5a00},
    {7, 0x001au, 0u, 0x5400},
    {7, 0x03e6u, 0u, 0x5600},
    {7, 0x001bu, 0u, 0x5000},
    {7, 0x03e5u, 0u, 0x5200},
    {7, 0x001cu, 0u, 0x4c00},
    {7, 0x03e4u, 0u, 0x4e00},
    {7, 0x001du, 0u, 0x4800},
    {7, 0x03e3u, 0u, 0x4a00},
    {7, 0x001eu, 0u, 0x4400},
    {7, 0x03e2u, 0u, 0x4600},
    {7, 0x001fu, 0u, 0x4000},
    {7, 0x03e1u, 0u, 0x4200},
    {8, 0x0020u, 0u, 0x3000},
    {8, 0x03e0u, 0u, 0x3100},
    {8, 0x0021u, 0u, 0x2e00},
    {8, 0x03dfu, 0u, 0x2f00},
    {8, 0x0022u, 0u, 0x2c00},
    {8, 0x03deu, 0u, 0x2d00},
    {8, 0x0023u, 0u, 0x2a00},
    {8, 0x03ddu, 0u, 0x2b00},
    {8, 0x0024u, 0u, 0x2800},
    {8, 0x03dcu, 0u, 0x2900},
    {8, 0x0025u, 0u, 0x2600},
    {8, 0x03dbu, 0u, 0x2700},
    {8, 0x0026u, 0u, 0x2400},
    {8, 0x03dau, 0u, 0x2500},
    {8, 0x0027u, 0u, 0x2200},
    {8, 0x03d9u, 0u, 0x2300},
    {8, 0x0028u, 0u, 0x2000},
    {8, 0x03d8u, 0u, 0x2100},
    {8, 0x0408u, 0u, 0x3e00},
    {8, 0x07f8u, 0u, 0x3f00},
    {8, 0x0409u, 0u, 0x3c00},
    {8, 0x07f7u, 0u, 0x3d00},
    {8, 0x040au, 0u, 0x3a00},
    {8, 0x07f6u, 0u, 0x3b00},
    {8, 0x040bu, 0u, 0x3800},
    {8, 0x07f5u, 0u, 0x3900},
    {8, 0x040cu, 0u, 0x3600},
    {8, 0x07f4u, 0u, 0x3700},
    {8, 0x040du, 0u, 0x3400},
    {8, 0x07f3u, 0u, 0x3500},
    {8, 0x040eu, 0u, 0x3200},
    {8, 0x07f2u, 0u, 0x3300},
    {9, 0x040fu, 0u, 0x1300},
    {9, 0x07f1u, 0u, 0x1380},
    {9, 0x0410u, 0u, 0x1200},
    {9, 0x07f0u, 0u, 0x1280},
    {9, 0x0411u, 0u, 0x1100},
    {9, 0x07efu, 0u, 0x1180},
    {9, 0x0412u, 0u, 0x1000},
    {9, 0x07eeu, 0u, 0x1080},
    {9, 0x1803u, 0u, 0x1400},
    {9, 0x1bfdu, 0u, 0x1480},
    {9, 0x2c02u, 0u, 0x1a00},
    {9, 0x2ffeu, 0u, 0x1a80},
    {9, 0x3002u, 0u, 0x1900},
    {9, 0x33feu, 0u, 0x1980},
    {9, 0x3402u, 0u, 0x1800},
    {9, 0x37feu, 0u, 0x1880},
    {9, 0x3802u, 0u, 0x1700},
    {9, 0x3bfeu, 0u, 0x1780},
    {9, 0x3c02u, 0u, 0x1600},
    {9, 0x3ffeu, 0u, 0x1680},
    {9, 0x4002u, 0u, 0x1500},
    {9, 0x43feu, 0u, 0x1580},
    {9, 0x6c01u, 0u, 0x1f00},
    {9, 0x6fffu, 0u, 0x1f80},
    {9, 0x7001u, 0u, 0x1e00},
    {9, 0x73ffu, 0u, 0x1e80},
    {9, 0x7401u, 0u, 0x1d00},
    {9, 0x77ffu, 0u, 0x1d80},
    {9, 0x7801u, 0u, 0x1c00},
    {9, 0x7bffu, 0u, 0x1c80},
    {9, 0x7c01u, 0u, 0x1b00},
    {9, 0x7fffu, 0u, 0x1b80},
};
static_assert(sizeof(kHuffmanCodes) ==
              (kShortCodeCount + kLongCodeCount) * sizeof(HuffmanCode));

const HuffmanCode* HuffmanCodes() {
    return kHuffmanCodes;
}

}  // namespace

// 0x007FAB21. cdecl, no arguments, no answer -- its caller overwrites eax with
// its own first argument before reading anything. Everything it does is a write
// to a fixed table, and it is called once.
//
// 1. The saturating table at 0x009C1640. Index is the low nine bits of a
//    signed number from -256 to 254, the byte stored is that number clamped to
//    -128..127 and biased by 0x80. The original writes `add al,0x80` and lets
//    the byte truncate; the same happens here. Index 255 is the one slot the
//    walk never reaches, and the original leaves it as it found it.
//
// 2. Three constant runs: 0xF once at 0x009C0A38, then seven words of 0x1F,
//    then eight of 0x2F, then 0x80 words of 0x3F at 0x009C0E38. The two of them
//    that follow each other in memory are still written as separate runs,
//    because that is what the original does and the values differ.
//
// 3. Two fan-out passes over the code table (94 then 128 entries). Each
//    marker selects a destination table and the shift of its index. The count is
//    `1 << (width - length)` and a count that comes out negative or zero --
//    the shift can reach 31 -- writes nothing at all, which the original tests
//    for explicitly and which is kept here.
//
//    The packed word each slot gets is
//        (((code & 0xFC00) | (code << 16)) << 6) | adjusted_length,
//    where the adjustment is -6 or -9 depending on the branch. The second pass
//    adds eight to the length before it starts, so what lands in the low bits
//    is that sum less six or less nine.
//
// 4. Thirty-two words of 1 at 0x009C0930, and sixteen pairs at 0x009C09B0 and
//    0x009C09F0 counting up by 0x400000 from 0xFC000000 with 6 in the low bits;
//    the entry at the lower address is the same value plus 0x4400000. The loop
//    ends when the counter carries past 0.
//
// 5. The flag at 0x009C1238 is set last: everything above is now built.
void BuildDecoderTables_7fab21() {
    auto* saturate = &MadDecoderTables::Saturation()[0];
    __asm__("" : "+r"(saturate));
    for (int value = -256; value < 0xff; ++value) {
        int clamped = value;
        if (clamped < -128) {
            clamped = -128;
        } else if (clamped > 0x7f) {
            clamped = 0x7f;
        }
        saturate[value & 0x1ff] = static_cast<unsigned char>(clamped + 0x80);
    }

    auto& coefficients = MadDecoderTables::Coefficients();
    auto& coefficientsAfter6Bits = MadDecoderTables::CoefficientsAfter6Bits();
    auto& coefficientsAfter9Bits = MadDecoderTables::CoefficientsAfter9Bits();
    FillWords(coefficients, 0xfu, 1);
    FillWords(coefficients + 1, 0x1fu, 7);
    FillWords(coefficients + 8, 0x2fu, 8);
    FillWords(coefficients + 0x100, 0x3fu, 0x80);

    const unsigned mask = 0xfc00u;

    const auto* const codes = HuffmanCodes();
    for (unsigned index = 0; index < kShortCodeCount; ++index) {
        const auto& entry = codes[index];
        const int length = entry.length;
        const unsigned code = entry.code;
        const int marker = entry.marker;

        std::uint32_t* destination;
        int shift;
        int low;
        if ((static_cast<unsigned>(marker) & mask) != 0) {
            destination = coefficients + static_cast<unsigned>(marker >> 7);
            shift = 9 - length;
            low = length;
        } else {
            destination = coefficientsAfter6Bits + static_cast<unsigned>(marker >> 2);
            shift = 0xe - length;
            low = length - 6;
        }

        const int count = 1 << (shift & 31);
        if (count > 0) {
            const unsigned packed =
                (((code & mask) | (code << 16)) << 6) | static_cast<unsigned>(low);
            FillWords(destination, packed, static_cast<unsigned>(count));
        }
    }

    for (unsigned index = kShortCodeCount; index < kShortCodeCount + kLongCodeCount; ++index) {
        const auto& entry = codes[index];
        const int length = entry.length + 8;
        const unsigned code = entry.code;
        const int marker = entry.marker;

        std::uint32_t* destination;
        int shift;
        int low;
        if ((marker & 0x8000) == 0) {
            destination = coefficientsAfter9Bits + static_cast<unsigned>(marker >> 7);
            shift = 0x11 - length;
            low = length - 9;
        } else {
            destination = coefficientsAfter6Bits + static_cast<unsigned>(marker >> 10);
            shift = 0xe - length;
            low = length - 6;
        }

        const int count = 1 << (shift & 31);
        if (count > 0) {
            const unsigned packed =
                (((code & mask) | (code << 16)) << 6) | static_cast<unsigned>(low);
            FillWords(destination, packed, static_cast<unsigned>(count));
        }
    }

    auto& symbols = MadDecoderTables::Symbols();
    FillWords(symbols, 1u, 0x20);

    auto* slot = symbols + 0x30;
    __asm__("" : "+r"(slot));
    unsigned step = 0xfc000000u;
    do {
        // Without this the first two turns are peeled and their `high` folded
        // into 0x00400006 and 0x00800006. Neither is an address, but both land
        // inside the image, and `make consts` cannot tell one from the other.
        __asm__("" : "+r"(step));
        const unsigned high = (step + 0x4400000u) | 6u;
        const unsigned here = step | 6u;
        __builtin_memcpy(slot - 0x10, &high, sizeof high);
        __builtin_memcpy(slot, &here, sizeof here);
        step += 0x400000u;
        ++slot;
    } while (static_cast<int>(step) < 0);

    MadDecoderTables::ReadyFlag() = 1u;
}

}  // namespace nfs::video

NFS_BIND_CODE(0x007fab21, nfs::video::BuildDecoderTables_7fab21);
NFS_DIAGNOSTIC_CODE(0x007fab21, nfs::video::BuildDecoderTables_7fab21);
