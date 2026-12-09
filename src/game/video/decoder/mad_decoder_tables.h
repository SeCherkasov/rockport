#pragma once

#include <cstdint>

namespace nfs::video {

// Lookups built once by the MAD decoder and reused by each block.
class MadDecoderTables final {
    using Lookup9 = std::uint32_t[512];
    using Lookup8 = std::uint32_t[256];
    using Lookup6 = std::int32_t[64];
    using SaturationTable = std::uint8_t[512];

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    struct Storage {
        Lookup9 coefficients;
        Lookup8 coefficientsAfter6Bits;
        Lookup8 coefficientsAfter9Bits;
        Lookup6 symbols;
        SaturationTable saturation;
        std::uint32_t ready;
    };
    static_assert(sizeof(Storage) == 0x1304);
    static constinit Storage storage_;
#else
    template <typename T>
    static T& Original(unsigned address) {
        return *reinterpret_cast<T*>(address);
    }
#endif

public:
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    static Lookup9& Coefficients() { return storage_.coefficients; }
    static Lookup8& CoefficientsAfter6Bits() { return storage_.coefficientsAfter6Bits; }
    static Lookup8& CoefficientsAfter9Bits() { return storage_.coefficientsAfter9Bits; }
    static Lookup6& Symbols() { return storage_.symbols; }
    static SaturationTable& Saturation() { return storage_.saturation; }
    static std::uint32_t& ReadyFlag() { return storage_.ready; }
#else
    static Lookup9& Coefficients() { return Original<Lookup9>(0x009c0a38u); }
    static Lookup8& CoefficientsAfter6Bits() { return Original<Lookup8>(0x009c1240u); }
    static Lookup8& CoefficientsAfter9Bits() { return Original<Lookup8>(0x009c0530u); }
    static Lookup6& Symbols() { return Original<Lookup6>(0x009c0930u); }
    static SaturationTable& Saturation() { return Original<SaturationTable>(0x009c1640u); }
    static std::uint32_t& ReadyFlag() { return Original<std::uint32_t>(0x009c1238u); }
#endif
};

}  // namespace nfs::video
