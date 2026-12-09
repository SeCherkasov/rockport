#pragma once
#include "game/attrib/images/native_driving_attributes.h"
#include <array>
#include <filesystem>
#include <span>
#include <string>
#include <unordered_map>
namespace nfs::frontend::native {
struct NativePlayerCarRide;
class NativeCarPerformance {
public:
    // PerfStats::Fetch 678CE0: seconds to 100 mph, metres/second, handling.
    static bool Simulate(const attrib::NativeDrivingAttributes&,std::array<float,3>&);
    // RebuildNormalisedSpanLists 683EB0, then JunkmanTuningReadback 67C570.
    bool Load(const std::filesystem::path&,std::string& error);
    bool Read(const NativePlayerCarRide&,std::array<float,3>&,std::string& error);
    // QuickGame6EEE80 -> ApplySlots67C310 keeps each raw blend as well as
    // ceil(maxLevel * blend), the independently stored installed level.
    bool StartupRatePackage(const NativePlayerCarRide&,const std::array<float,3>& rate,
        std::array<unsigned,8>& levels,std::array<float,7>& shares,std::string& error);
    struct Bounds {std::array<float,3> low,high;};
    const Bounds* FindBounds(unsigned key) const {
        const auto it=bounds_.find(key);
        return it==bounds_.end()?nullptr:&it->second;
    }
private:
    attrib::NativeDrivingAttributes data_;
    std::unordered_map<unsigned,Bounds> bounds_;
};
}
