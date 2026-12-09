#pragma once
#include <cstdint>
#include <filesystem>
#include <span>
#include <string>
#include <vector>
namespace nfs::audio {
// Serialized ABKC/BNKl sample ownership. Compiled IA-32 module functions are
// retained as data; this reader never executes resource bytes on the host.
class NativeAbkBank {
public:
    struct Sample {
        unsigned rate=22050,channels=1,loopBegin=0,loopEnd=0;
        std::vector<std::int16_t> pcm;
    };
    bool Load(const std::filesystem::path&,std::string& error,
              std::span<const unsigned> requested={});
    std::span<const Sample> Samples() const{return samples_;}
private:
    std::vector<Sample> samples_;
};
}
