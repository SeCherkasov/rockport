#pragma once

#include <bit>
#include <cstddef>
#include <cstdint>

namespace nfs::render {

struct FlareGlowParameters {
    float minimumSize;
    float maximumSize;
    float red;
    float green;
    float blue;
    float opacity;
    float facingExponent;
    float eyeOffset;
    float minimumDepthScale;
    float maximumDepthScale;
    std::int32_t textureIndex;
};
static_assert(sizeof(FlareGlowParameters) == 0x2c);
static_assert(offsetof(FlareGlowParameters, facingExponent) == 0x18);
static_assert(offsetof(FlareGlowParameters, textureIndex) == 0x28);

using FlareGlowLayerPair = const volatile FlareGlowParameters*[2];
static_assert(sizeof(FlareGlowLayerPair) == 2 * sizeof(void*));

namespace flare_glow {

inline constexpr unsigned kParameterCount = 22;
inline constexpr unsigned kRefreshedParameterCount = 21;

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
namespace storage {

constexpr float FloatWord(std::uint32_t value) {
    return std::bit_cast<float>(value);
}

constinit inline std::uint32_t refreshPending = 1;
constinit inline FlareGlowParameters parameters[kParameterCount] = {
    {
        FloatWord(0x00000000u), FloatWord(0x42800000u), 100.0f, 120.0f, 170.0f, 80.0f,
        FloatWord(0x3fb9999au), FloatWord(0x3f4ccccdu), FloatWord(0x3c23d70au), FloatWord(0x3d449ba6u), 0x00000000u
    },
    {
        FloatWord(0x41e00000u), FloatWord(0x41e00000u), 100.0f, 120.0f, 140.0f, 20.0f,
        FloatWord(0x40400000u), FloatWord(0x3f4ccccdu), FloatWord(0x3c23d70au), FloatWord(0x3c75c28fu), 0x00000001u
    },
    {
        FloatWord(0x41a00000u), FloatWord(0x41f00000u), 128.0f, 25.0f, 25.0f, 120.0f,
        FloatWord(0x3ee66666u), FloatWord(0x3e4ccccdu), FloatWord(0x3c23d70au), FloatWord(0x3cf5c28fu), 0x00000002u
    },
    {
        FloatWord(0x41a00000u), FloatWord(0x41f00000u), 128.0f, 25.0f, 25.0f, 120.0f,
        FloatWord(0x3ee66666u), FloatWord(0x3e4ccccdu), FloatWord(0x3c23d70au), FloatWord(0x3cf5c28fu), 0x00000002u
    },
    {
        FloatWord(0x41a00000u), FloatWord(0x41a00000u), 255.0f, 255.0f, 255.0f, 128.0f,
        FloatWord(0x3f99999au), FloatWord(0x3e4ccccdu), FloatWord(0x3ba3d70au), FloatWord(0x3c23d70au), 0x00000002u
    },
    {
        FloatWord(0x41a00000u), FloatWord(0x41a00000u), 128.0f, 128.0f, 128.0f, 128.0f,
        FloatWord(0x3f800000u), FloatWord(0x3e4ccccdu), FloatWord(0x3ba3d70au), FloatWord(0x3c23d70au), 0x00000002u
    },
    {
        FloatWord(0x42200000u), FloatWord(0x42480000u), 100.0f, 20.0f, 20.0f, 150.0f,
        FloatWord(0x3f800000u), FloatWord(0x3f800000u), FloatWord(0x3ca3d70au), FloatWord(0x3d23d70au), 0x00000000u
    },
    {
        FloatWord(0x42200000u), FloatWord(0x42480000u), 12.0f, 12.0f, 150.0f, 180.0f,
        FloatWord(0x3f800000u), FloatWord(0x3f800000u), FloatWord(0x3cf5c28fu), FloatWord(0x3d23d70au), 0x00000000u
    },
    {
        FloatWord(0x41f00000u), FloatWord(0x42200000u), 100.0f, 100.0f, 100.0f, 128.0f,
        FloatWord(0x3f800000u), FloatWord(0x3f800000u), FloatWord(0x3c23d70au), FloatWord(0x3ca3d70au), 0x00000000u
    },
    {
        FloatWord(0x42200000u), FloatWord(0x42480000u), 128.0f, 0.0f, 0.0f, 150.0f,
        FloatWord(0x3f800000u), FloatWord(0x3f800000u), FloatWord(0x3c23d70au), FloatWord(0x3ca3d70au), 0x00000000u
    },
    {
        FloatWord(0x42200000u), FloatWord(0x42480000u), 0.0f, 0.0f, 128.0f, 150.0f,
        FloatWord(0x3f800000u), FloatWord(0x3f800000u), FloatWord(0x3c23d70au), FloatWord(0x3ca3d70au), 0x00000000u
    },
    {
        FloatWord(0x41f00000u), FloatWord(0x42200000u), 128.0f, 128.0f, 128.0f, 128.0f,
        FloatWord(0x3f800000u), FloatWord(0x3f800000u), FloatWord(0x3c23d70au), FloatWord(0x3ca3d70au), 0x00000000u
    },
    {
        FloatWord(0x41f00000u), FloatWord(0x41f00000u), 110.0f, 100.0f, 75.0f, 110.0f,
        FloatWord(0x3f800000u), FloatWord(0x40800000u), FloatWord(0x3a83126fu), FloatWord(0x3dcccccdu), 0x00000002u
    },
    {
        FloatWord(0x3f800000u), FloatWord(0x40800000u), 100.0f, 120.0f, 140.0f, 16.0f,
        FloatWord(0x3f800000u), FloatWord(0x00000000u), FloatWord(0x00000000u), FloatWord(0x3dcccccdu), 0x00000001u
    },
    {
        FloatWord(0x41200000u), FloatWord(0x41200000u), 110.0f, 75.0f, 0.0f, 150.0f,
        FloatWord(0x3f800000u), FloatWord(0x402ccccdu), FloatWord(0x3a83126fu), FloatWord(0x3dcccccdu), 0x00000002u
    },
    {
        FloatWord(0x41200000u), FloatWord(0x41200000u), 110.0f, 0.0f, 0.0f, 150.0f,
        FloatWord(0x3f800000u), FloatWord(0x40800000u), FloatWord(0x3a83126fu), FloatWord(0x3dcccccdu), 0x00000002u
    },
    {
        FloatWord(0x41200000u), FloatWord(0x41200000u), 0.0f, 0.0f, 120.0f, 150.0f,
        FloatWord(0x3f800000u), FloatWord(0x40800000u), FloatWord(0x3a83126fu), FloatWord(0x3dcccccdu), 0x00000002u
    },
    {
        FloatWord(0x41f00000u), FloatWord(0x41f00000u), 110.0f, 75.0f, 0.0f, 150.0f,
        FloatWord(0x3f800000u), FloatWord(0x40800000u), FloatWord(0x3a83126fu), FloatWord(0x3dcccccdu), 0x00000002u
    },
    {
        FloatWord(0x41f00000u), FloatWord(0x41f00000u), 110.0f, 10.0f, 0.0f, 150.0f,
        FloatWord(0x3f800000u), FloatWord(0x40800000u), FloatWord(0x3a83126fu), FloatWord(0x3dcccccdu), 0x00000002u
    },
    {
        FloatWord(0x3f800000u), FloatWord(0x41200000u), 0.0f, 100.5f, 20.0f, 70.0f,
        FloatWord(0x3f800000u), FloatWord(0x3f800000u), FloatWord(0x3d8f5c29u), FloatWord(0x3d8f5c29u), 0x00000002u
    },
    {
        FloatWord(0x3f800000u), FloatWord(0x41200000u), 105.0f, 26.5f, 0.0f, 70.0f,
        FloatWord(0x3f800000u), FloatWord(0x3f800000u), FloatWord(0x3d8f5c29u), FloatWord(0x3d8f5c29u), 0x00000002u
    },
    {
        FloatWord(0x3f800000u), FloatWord(0x41a00000u), 255.0f, 255.5f, 255.0f, 255.0f,
        FloatWord(0x3f800000u), FloatWord(0x40a00000u), FloatWord(0x3f4ccccdu), FloatWord(0x3f800000u), 0x00000001u
    }
};

// The flare type chooses a pair of optional layers. Several types share
// the same mutable parameter rows, and the refresh leaves the final row alone.
constinit inline const FlareGlowLayerPair layers[] = {
    {&parameters[0], &parameters[1]},
    {&parameters[2], nullptr},
    {&parameters[3], nullptr},
    {&parameters[4], nullptr},
    {&parameters[5], nullptr},
    {&parameters[6], nullptr},
    {&parameters[7], nullptr},
    {&parameters[8], nullptr},
    {&parameters[0], &parameters[1]},
    {&parameters[0], &parameters[1]},
    {&parameters[9], nullptr},
    {&parameters[10], nullptr},
    {&parameters[11], nullptr},
    {&parameters[12], nullptr},
    {&parameters[14], nullptr},
    {&parameters[15], nullptr},
    {&parameters[16], nullptr},
    {&parameters[17], nullptr},
    {&parameters[18], nullptr},
    {&parameters[19], nullptr},
    {&parameters[20], nullptr},
    {&parameters[21], nullptr},
};

}  // namespace storage
#endif

inline std::uint32_t& RefreshPending() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return storage::refreshPending;
#else
    return *reinterpret_cast<std::uint32_t*>(0x008f2860u);
#endif
}

inline FlareGlowParameters& Parameter(unsigned index) {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return storage::parameters[index];
#else
    return reinterpret_cast<FlareGlowParameters*>(0x008f2498u)[index];
#endif
}

inline const volatile FlareGlowLayerPair* Layers(int flareType) {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    const auto index = static_cast<unsigned>(flareType);
    constexpr auto count = sizeof(storage::layers) / sizeof(FlareGlowLayerPair);
    return index < count ? &storage::layers[index] : nullptr;
#else
    return reinterpret_cast<const volatile FlareGlowLayerPair*>(
        0x008f2868u + static_cast<unsigned>(flareType) * sizeof(FlareGlowLayerPair));
#endif
}

}  // namespace flare_glow
}  // namespace nfs::render
