#pragma once
#include <array>
#include <string>
namespace nfs::attrib {class NativeDrivingAttributes;}
namespace nfs::ai {
// Original 673810 ten-sample acceleration predictor, backed by the installed
// engine/transmission/tire/chassis records rather than a replacement vehicle.
class NativeRacePerformance {
public:
    bool Initialize(const attrib::NativeDrivingAttributes&,std::string& error);
    float Acceleration(float speed) const;
    float MaximumSpeed() const {return peak_;}
    const std::array<float,10>& Samples() const {return samples_;}
private:
    float peak_=0;
    std::array<float,10> samples_{};
};
}
