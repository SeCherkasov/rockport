#pragma once
#include <array>
#include <cstdint>
namespace nfs::audio {
// SetUpSpeakerLayout81FED2 -> BuildPanTables81FB87 -> ScaleLevels81FE64.
// The existing native device is stereo; channel weights stay byte quantized.
class NativeSirenStereo final {
public:
    NativeSirenStereo();
    std::array<float,2> Levels(unsigned angle) const;
    const std::array<std::array<std::uint8_t,256>,2>& Rows()const{return rows_;}
private:
    std::array<std::array<std::uint8_t,256>,2> rows_{};
};
}
