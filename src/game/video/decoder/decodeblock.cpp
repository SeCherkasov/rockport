#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/video/decoder/mad_decoder_tables.h"
#include "game/video/decoder/mad_bitstream.h"
#include "game/video/decoder/mad_workspace.h"
#include "game/video/original_data/objects.h"

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
namespace nfs::video::detail {
constinit MadWorkspace madWorkspace{};
}
#endif

// DecodeBlock, EA library unit 15.

namespace nfs::sweep53 {
namespace {
template <typename T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

inline void ZeroDwords(void* dst, unsigned dwords) {
    __asm__ volatile("rep stosl"
                     : "+D"(dst), "+c"(dwords)
                     : "a"(0u)
                     : "memory");
}

}  // namespace
}  // namespace nfs::sweep53

// ---------------------------------------------------------------------------
// The variable-length decoder of one coefficient block.
// ---------------------------------------------------------------------------

namespace nfs::sweep53 {

// 0x007fb750. Reads one block out of the bitstream held in three globals --
// the 16-bit cursor at 0x009c1840, the shift register at 0x009c0a30 and the
// count of live bits at 0x009bfe28 -- and writes the dequantised coefficients
// into 0x00909fcc through the scan table at 0x0090a1d0 and the quantiser at
// 0x009c0230. The answer is how far the scan got.
//
// Three details are the original's and not a simplification: the first length
// test is signed (`cmp dl,9; jle`) while the two after it are not; the shift
// by the length uses the processor's own five-bit mask, so a length of 0x80
// shifts by nothing; and only the low half of each `imul` is kept.
int DecodeBlock_7fb750(void) {
    const unsigned short* cursor = video::MadBitstreamCursor();
    unsigned reg = NFS_OBJ(bss_009C0A30, .field_00);
    int bits = Global<int>(NFS_AT(bss_009BFE28));

    const auto refill = [&cursor, &reg, &bits]() {
        if (bits < 0x10) {
            const unsigned word = *cursor;
            const unsigned shift = static_cast<unsigned>(0x10 - bits);
            ++cursor;
            reg |= word << (shift & 31u);
            bits += 0x10;
        }
    };

    const auto& scales = video::MadBlockWorkspace().coefficientScales;
    Global<int>(NFS_AT(data_00909FCC)) =
        static_cast<int>((static_cast<int>(reg) >> 24) *
                         scales[0]);
    reg <<= 8;
    bits -= 8;
    refill();

    ZeroDwords(::nfs::OpaqueAt<unsigned char>(NFS_AT(data_00909FCC, __builtin_offsetof(::nfs::copy::Data_00909FCC, field_04))), 7u * 9u);

    int scan = 1;
    for (;;) {
        unsigned entry = video::MadDecoderTables::Coefficients()[reg >> 23];
        const int length = static_cast<signed char>(entry & 0xffu);
        if (length > 9) {
            const unsigned kind = entry & 0xffu;
            if (kind >= 0x20u) {
                if (kind >= 0x30u) {
                    reg <<= 2;
                    bits -= 2;
                    refill();
                    break;
                }
                reg <<= 6;
                bits -= 6;
                refill();
                entry = (reg & 0xffff0000u) | 0x10u;
            } else if (kind >= 0x10u) {
                reg <<= 6;
                bits -= 6;
                refill();
                entry = video::MadDecoderTables::CoefficientsAfter6Bits()[reg >> 24];
            } else {
                reg <<= 9;
                bits -= 9;
                refill();
                entry = video::MadDecoderTables::CoefficientsAfter9Bits()[reg >> 24];
            }
        }

        const unsigned run = (entry >> 16) & 0x3fu;
        const unsigned used = entry & 0xffu;
        bits -= static_cast<int>(used);
        scan += static_cast<int>(run);
        reg <<= (used & 31u);
        refill();

        const unsigned slot = Global<unsigned>(NFS_AT(data_0090A1D0) + static_cast<unsigned>(scan) * 4u);
        const int level = static_cast<int>(entry) >> 22;
        ++scan;
        Global<int>(slot + NFS_AT(data_00909FCC)) =
            static_cast<int>(level * scales[slot / sizeof(scales[0])]);
    }

    video::MadBitstreamCursor() = cursor;
    NFS_OBJ(bss_009C0A30, .field_00) = reg;
    Global<int>(NFS_AT(bss_009BFE28)) = bits;
    return scan;
}

}  // namespace nfs::sweep53

NFS_BIND_CODE(0x007fb750, nfs::sweep53::DecodeBlock_7fb750);
NFS_DIAGNOSTIC_CODE(0x007fb750, nfs::sweep53::DecodeBlock_7fb750);
