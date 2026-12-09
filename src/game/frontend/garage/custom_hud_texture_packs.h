#pragma once

#include <cstddef>
#include <cstdint>

namespace nfs::frontend {

struct CustomHudPackFlags {
    std::uint32_t firstFour;
    std::uint32_t nextFour;
    std::uint16_t nextTwo;
    std::uint8_t last;
    std::uint8_t padding;

    std::uint8_t& operator[](unsigned index) {
        return reinterpret_cast<std::uint8_t*>(this)[index];
    }

    volatile std::uint8_t& operator[](unsigned index) volatile {
        return reinterpret_cast<volatile std::uint8_t*>(this)[index];
    }

    void Reset() volatile {
        firstFour = 0;
        nextFour = 0;
        nextTwo = 0;
        last = 0;
    }
};
static_assert(sizeof(CustomHudPackFlags) == 0x0c);
static_assert(offsetof(CustomHudPackFlags, last) == 0x0a);

struct CustomHudTexturePacks {
    static constexpr unsigned kPackCount = 11;
    static constexpr unsigned kTexturesPerPack = 5;

    CustomHudPackFlags loaded;
    volatile std::uint32_t attributeTableIndex;
    unsigned textures[kPackCount][kTexturesPerPack];

    static CustomHudTexturePacks& Instance() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return storage_;
#else
        return *reinterpret_cast<CustomHudTexturePacks*>(0x009b9d50u);
#endif
    }

    void ResetLoadedTextures() volatile {
        for (auto& pack : textures) {
            for (auto& texture : pack) {
                texture = 0;
            }
        }
        loaded.Reset();
    }

private:
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    static CustomHudTexturePacks storage_;
#endif
};

static_assert(offsetof(CustomHudTexturePacks, loaded) == 0);
static_assert(offsetof(CustomHudTexturePacks, attributeTableIndex) == 0x0c);
static_assert(offsetof(CustomHudTexturePacks, textures) == 0x10);
static_assert(sizeof(CustomHudTexturePacks) == 0xec);

}  // namespace nfs::frontend
