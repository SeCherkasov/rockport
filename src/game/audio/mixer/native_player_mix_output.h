#pragma once
#include <array>
#include <filesystem>
#include <functional>
#include <optional>
#include <span>
#include <string>
#include <vector>
namespace nfs::audio {
//4E3BE0/4E9960/4E9B30: only real published numeric/spatial inputs can be
// consumed. Missing producers leave the previous complete packet untouched.
class NativePlayerMixOutput final {
public:
    struct Spatial {unsigned angle=0;int decibels=0,pitch=0;};
    using NumericQuery=std::function<std::optional<int>(unsigned)>;
    using SpatialQuery=std::function<std::optional<Spatial>(unsigned)>;
    bool Load(const std::filesystem::path&,unsigned soundObjectKey,std::string&);
    std::vector<unsigned> NumericInputs() const;
    std::vector<unsigned> SpatialInputs() const;
    // The independently authored kind1 output can be published while other
    // NOS components still await their real producers. No gain is synthesized.
    bool LoadPitch(const std::filesystem::path&,unsigned soundObjectKey,std::string&);
    bool Update(bool enabled,const NumericQuery&,const SpatialQuery&,std::string&);
    std::span<const unsigned,16> Packed() const{return packed_;}
private:
    bool LoadKinds(const std::filesystem::path&,unsigned owner,unsigned kinds,std::string&);
    struct Record {
        unsigned kind=0;
        int seed=0;
        std::vector<unsigned> numeric,spatial,outputs;
    };
    std::vector<Record> records_;
    std::array<unsigned,16> packed_{};
};
}
