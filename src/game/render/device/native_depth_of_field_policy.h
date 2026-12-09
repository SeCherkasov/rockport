#pragma once
#include <bit>
namespace nfs::render {
struct NativeDepthOfFieldPolicy {
    // ResetTierValues and DetectDeviceLimits, respectively.
    static constexpr unsigned TierDefault(int tier){return tier>2?1u:0u;}
    // ResetTierValues clears this field again after its tier branches.
    static constexpr unsigned FinalTierValue(unsigned){return 0;}
    static constexpr int DetectedLimit(){return 0;}
    static constexpr unsigned Clamp(unsigned requested,int limit){
        return limit<std::bit_cast<int>(requested)?static_cast<unsigned>(limit):requested;
    }
    static constexpr unsigned Stock(int tier){return Clamp(FinalTierValue(TierDefault(tier)),DetectedLimit());}
};
}
