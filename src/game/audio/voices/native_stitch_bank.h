#pragma once
#include <array>
#include <cstdint>
#include <filesystem>
#include <span>
#include <string>
#include <vector>
namespace nfs::audio {
// Serialized LoaderSoundStichs4C42F0 records. Host pointers are not written
// into the package, and insertion order is retained for GetStitch4BA760.
class NativeStitchBank final {
public:
    struct Sample {
        std::uint8_t sample=0;
        std::int8_t kind=0;
        std::uint16_t volume=0,pitch=0,delay=0,pan=0,volumeSpread=0;
        std::int16_t pitchSpread=0;
        std::uint8_t rank=0,unk_0f=0;
    };
    struct Stitch {
        std::array<unsigned,2> header{};
        std::array<std::uint8_t,6> unk_0a{};
        std::vector<Sample> samples;
    };
    bool Load(const std::filesystem::path&,std::string& error);
    bool Decode(std::span<const std::uint8_t>,std::string& error);
    const Stitch& Get(unsigned category,unsigned index) const;
    std::span<const Stitch> Category(unsigned) const;
private:
    std::array<std::vector<Stitch>,3> categories_;
};
}
